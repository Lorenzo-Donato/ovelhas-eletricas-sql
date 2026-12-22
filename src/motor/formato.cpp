#include "motor/arquivo.hpp"
#include "campanha/apoteose.hpp"
#include "campanha/genesis.hpp"
#include "campanha/leviata.hpp"
#include "i18n/idioma.hpp"
#include "motor/horizonte.hpp"
#include "sql/cronos.hpp"
#include "sql/desempenho.hpp"

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iterator>
#include <stdexcept>

namespace {
void exigir(bool condicao) {
    if (!condicao) {
        throw std::runtime_error(mensagem("O progresso contém dados inválidos ou usa uma versão desconhecida. Use OVE_SAVE para abrir outra jornada.", "The save contains invalid data or uses an unknown format. Set OVE_SAVE to open another journey."));
    }
}

std::string lerTextoSql(std::istream& entrada, std::size_t limite = limiteSql) {
    entrada >> std::ws;
    std::string sql;
    // A leitura anterior também aceitava um campo simples sem aspas.
    if (entrada.peek() != '"') {
        exigir(static_cast<bool>(entrada >> std::setw(static_cast<int>(limite + 1)) >> sql));
        exigir(sql.size() <= limite && sql.find('\0') == sql.npos);
        return sql;
    }
    entrada.get();
    for (int caractere = entrada.get(); caractere != '"'; caractere = entrada.get()) {
        if (caractere == '\\') {
            caractere = entrada.get();
        }
        exigir(caractere != std::char_traits<char>::eof() && caractere != '\0' && sql.size() < limite);
        sql += static_cast<char>(caractere);
    }
    return sql;
}

Jornada lerLegado(std::istream& entrada) {
    int salas = -1;
    std::string final;
    exigir(static_cast<bool>(entrada >> salas >> final) && salas >= 0 && salas <= totalSalas);
    exigir(final == "-" || (salas == totalSalas && (final == "acordar" || final == "escutar")));
    exigir((entrada >> std::ws).eof());
    Jornada jornada;
    jornada.viuPrefacio = salas > 0;
    for (int i = 0; i < salas; ++i) {
        jornada.stats({i, Grau::vigilia}).acertos = 1;
    }
    if (final != "-") {
        jornada.final = final == "acordar" ? Final::acordar : Final::escutar;
    }
    jornada.distritosLegados = salas / salasPorDistrito;
    jornada.dispensarLobosSoltos();
    jornada.irParaProxima();
    return jornada;
}

void lerDados(std::istream& entrada, Estatistica& s, Rascunho& r, bool temRevisao) {
    std::size_t n = 0;
    exigir(static_cast<bool>(entrada >> s.envios >> s.tentativas >> s.acertos >> s.primeiroAcerto
        >> s.errosSql >> s.dicas));
    if (temRevisao) {
        using namespace std::chrono;
        constexpr auto ultimaData = sys_days{year{9999}/12/31}.time_since_epoch().count();
        exigir(static_cast<bool>(entrada >> s.revisarEm >> s.etapaRevisao)
            && s.revisarEm >= 0 && s.revisarEm <= ultimaData && s.etapaRevisao < diasEntreRevisoes.size()
            && (s.revisarEm > 0 || s.etapaRevisao == 0));
    } else if (s.tentativas > s.acertos) {
        s.revisarEm = diaAtual();
    }
    r.texto = lerTextoSql(entrada);
    r.ultimoEnvio = lerTextoSql(entrada);
    r.idioma = IdiomaBancada::legado;
    exigir(static_cast<bool>(entrada >> n) && s.primeiroAcerto <= s.tentativas
        && s.errosSql <= s.envios && n <= limiteComandos);
    for (std::size_t i = 0; i < n; ++i) {
        auto sql = lerTextoSql(entrada);
        exigir(r.cabeNoHistorico(sql));
        r.comandos.push_back(std::move(sql));
    }
}

void escreverDados(std::ostream& saida, const Estatistica& s, const Rascunho& r) {
    saida << s.envios << ' ' << s.tentativas << ' ' << s.acertos << ' ' << s.primeiroAcerto
          << ' ' << s.errosSql << ' ' << s.dicas << ' ' << s.revisarEm << ' ' << s.etapaRevisao << '\n'
          << std::quoted(r.texto) << '\n' << std::quoted(r.ultimoEnvio) << '\n' << r.comandos.size() << '\n';
    for (const auto& sql : r.comandos) {
        saida << std::quoted(sql) << '\n';
    }
}
}

namespace {
// O que cada versão do save grava. Saves antigos continuam abrindo: o que eles não
// têm recebe o valor padrão da jornada.
struct FormatoDoSave {
    std::string_view versao;
    int consultas;
    bool dificuldade;
    bool revisao;
    bool versaoProcedural;
    bool chefes;
    bool lobos;
    int ctf;
    bool coliseu;
    enum class Genesis { ausente, jardim, marcos } genesis = Genesis::ausente;
    bool devorador = false;
    bool idiomaBancada = false;
    bool praticas = false;
    bool exploracao = false;
    bool solucoesAprovadas = false;
};

constexpr FormatoDoSave formatos[] = {
    {"ovelhas-2", 0, false, false, false, false, false, 0, false},
    {"ovelhas-3", totalQueriesOriginais, false, false, false, false, false, 0, false},
    {"ovelhas-4", totalQueries, false, false, false, false, false, 0, false},
    {"ovelhas-5", totalQueries, true, false, false, false, false, 0, false},
    {"ovelhas-6", totalQueries, true, true, false, false, false, 0, false},
    {"ovelhas-7", totalQueries, true, true, true, false, false, 0, false},
    {"ovelhas-8", totalQueries, true, true, true, true, false, 0, false},
    {"ovelhas-9", totalQueries, true, true, true, true, true, totalCtf, false},
    {"ovelhas-10", totalQueries, true, true, true, true, true, totalCtf, true},
    {"ovelhas-11", totalQueries, true, true, true, true, true, totalCtf, true, FormatoDoSave::Genesis::jardim},
    {"ovelhas-12", totalQueries, true, true, true, true, true, totalCtf, true, FormatoDoSave::Genesis::marcos},
    {"ovelhas-13", totalQueries, true, true, true, true, true, totalCtf, true, FormatoDoSave::Genesis::marcos, true},
    {"ovelhas-14", totalQueries, true, true, true, true, true, totalCtf, true, FormatoDoSave::Genesis::marcos, true, true},
    {"ovelhas-15", totalQueries, true, true, true, true, true, totalCtf, true, FormatoDoSave::Genesis::marcos, true, true, true},
    {"ovelhas-16", totalQueries, true, true, true, true, true, totalCtf, true, FormatoDoSave::Genesis::marcos, true, true, true, true},
    {"ovelhas-17", totalQueries, true, true, true, true, true, totalCtf, true, FormatoDoSave::Genesis::marcos, true, true, true, true, true},
};
constexpr std::string_view versaoAtual = formatos[std::size(formatos) - 1].versao;

template <typename Enum>
Enum lerEnum(std::istream& entrada, Enum minimo, Enum maximo) {
    int valor = 0;
    exigir(static_cast<bool>(entrada >> valor)
        && valor >= static_cast<int>(minimo) && valor <= static_cast<int>(maximo));
    return static_cast<Enum>(valor);
}

bool selecaoValida(int sala, int grau, int final, const FormatoDoSave& f) {
    const bool salaOk = sala >= 0 && (sala < totalSalas + f.consultas || (fazParteDoCtf(sala) && sala < inicioCtf + f.ctf));
    const int limiteGrau = f.praticas ? totalGraus : grausOriginais;
    const bool grauOk = grau >= 0 && grau < limiteGrau && (!fazParteDeExpansao(sala) || grau == 0);
    return salaOk && grauOk && final >= 0 && final <= 2;
}

void lerCabecalho(std::istream& entrada, const FormatoDoSave& f, Jornada& j) {
    int sala = 0, grau = 0, final = 0;
    exigir(static_cast<bool>(entrada >> sala >> grau >> j.dentroDeSala >> j.viuPrefacio >> final));
    exigir(selecaoValida(sala, grau, final, f));
    j.selecao = {sala, static_cast<Grau>(grau)};
    j.final = static_cast<Final>(final);
    if (f.dificuldade) {
        j.dificuldade = lerEnum(entrada, Dificuldade::normal, f.revisao ? Dificuldade::pesadelo : Dificuldade::dificil);
    }
    if (f.revisao) {
        exigir(static_cast<bool>(entrada >> j.semente));
    }
    if (f.versaoProcedural) {
        j.versaoProcedural = lerEnum(entrada, VersaoProcedural::inicial, VersaoProcedural::ajustada);
    } else if (j.dificuldade == Dificuldade::pesadelo) {
        j.versaoProcedural = VersaoProcedural::inicial;
    }
}

void lerChefes(std::istream& entrada, Jornada& j) {
    exigir(static_cast<bool>(entrada >> j.dentroDeChefe >> j.distritosLegados)
        && j.dentroDeChefe >= -1 && j.dentroDeChefe < totalDistritos
        && j.distritosLegados >= 0 && j.distritosLegados <= totalDistritos);
    j.abrigoDoFarol = lerEnum(entrada, Abrigo::nenhum, Abrigo::tunel);
    for (int i = 0; i < totalDistritos; ++i) {
        exigir(static_cast<bool>(entrada >> j.etapasVencidas[i])
            && j.etapasVencidas[i] >= 0 && j.etapasVencidas[i] <= etapasPorChefe[i]);
    }
}

void lerLobos(std::istream& entrada, Jornada& j) {
    exigir(static_cast<bool>(entrada >> j.dentroDeLobo >> j.lobosLegados) && j.dentroDeLobo >= -1
        && j.dentroDeLobo < totalLobos && j.lobosLegados >= 0 && j.lobosLegados <= totalLobos);
    for (int i = 0; i < totalLobos; ++i) {
        exigir(static_cast<bool>(entrada >> j.etapasDosLobos[i])
            && j.etapasDosLobos[i] >= 0 && j.etapasDosLobos[i] <= etapasPorLobo[i]);
    }
}

void lerColiseu(std::istream& entrada, Jornada& j) {
    for (auto& grau : j.coliseu) {
        exigir(static_cast<bool>(entrada >> grau) && grau >= 0 && grau <= grausDoColiseu);
    }
}

void lerGenesis(std::istream& entrada, Jornada& j, FormatoDoSave::Genesis formato) {
    std::string id;
    if (formato == FormatoDoSave::Genesis::jardim) {
        exigir(static_cast<bool>(entrada >> id >> j.etapasDeGenesisVencidas) && id == "jardim"
            && j.etapasDeGenesisVencidas >= 0 && j.etapasDeGenesisVencidas <= etapasDoJardim);
    } else if (formato == FormatoDoSave::Genesis::marcos) {
        std::string marco;
        exigir(static_cast<bool>(entrada >> id >> marco) && id == "genesis");
        const auto encontrado = std::ranges::find(marcosDeGenesis, marco);
        exigir(encontrado != marcosDeGenesis.end());
        j.etapasDeGenesisVencidas = static_cast<int>(encontrado - marcosDeGenesis.begin());
        exigir(static_cast<bool>(entrada >> id >> j.etapasDeCronosVencidas) && id == "cronos"
            && j.etapasDeCronosVencidas >= 0 && j.etapasDeCronosVencidas <= etapasDeCronos
            && (j.etapasDeCronosVencidas == 0 || j.etapasDeGenesisVencidas >= etapasFundamentaisGenesis));
        exigir(static_cast<bool>(entrada >> id >> j.etapasDeLeviataVencidas) && id == "leviata"
            && j.etapasDeLeviataVencidas >= 0 && j.etapasDeLeviataVencidas <= etapasDeLeviata
            && (j.etapasDeLeviataVencidas == 0 || j.etapasDeCronosVencidas >= etapasFundamentaisCronos));
        exigir(static_cast<bool>(entrada >> id >> j.etapasDeHorizonteVencidas) && id == "horizonte"
            && j.etapasDeHorizonteVencidas >= 0 && j.etapasDeHorizonteVencidas <= etapasDeHorizonte
            && (j.etapasDeHorizonteVencidas == 0 || j.etapasDeLeviataVencidas >= etapasFundamentaisLeviata));
        exigir(static_cast<bool>(entrada >> id >> j.etapasDaApoteoseVencidas) && id == "apoteose"
            && j.etapasDaApoteoseVencidas >= 0 && j.etapasDaApoteoseVencidas <= etapasDaApoteose
            && (j.etapasDaApoteoseVencidas == 0 || j.etapasDeHorizonteVencidas >= etapasFundamentaisHorizonte));
    }
}

// Um save editado à mão ou corrompido não pode abrir uma jornada impossível.
void validarCampanha(const Jornada& j) {
    exigir(j.distritosLegados <= j.historia() / salasPorDistrito);
    exigir((j.etapasVencidas.back() > 0) == (j.abrigoDoFarol != Abrigo::nenhum));
    for (int i = 0; i < totalDistritos; ++i) {
        exigir(j.etapasVencidas[i] == 0 || j.chefeLiberado(i));
    }
    if (const int chefe = j.dentroDeChefe; chefe >= 0) {
        exigir(!j.dentroDeSala && j.selecao == LicaoId{(chefe + 1) * salasPorDistrito - 1, Grau::vigilia}
            && j.chefeLiberado(chefe) && !j.venceuChefe(chefe));
    }
    for (int i = 0; i < totalLobos; ++i) {
        exigir(j.etapasDosLobos[i] == 0 || (j.loboLiberado(i) && i >= j.lobosLegados));
    }
    exigir(j.lobosLegados == 0 || j.loboLiberado(j.lobosLegados - 1));
    if (const int lobo = j.dentroDeLobo; lobo >= 0) {
        exigir(!j.dentroDeSala && j.dentroDeChefe < 0 && j.loboSolto() == lobo);
    }
    for (int i = 0; i < totalSalas; ++i) {
        for (int g = 0; g < totalGraus; ++g) {
            const LicaoId id{i, static_cast<Grau>(g)};
            exigir(!j.resolveu(id) || j.liberada(id));
        }
    }
}
void lerDevorador(std::istream& entrada, Jornada& j) {
    std::string id;
    int limpo = 0;
    exigir(static_cast<bool>(entrada >> id >> j.etapasDoDevoradorVencidas >> limpo)
        && id == "devorador"
        && j.etapasDoDevoradorVencidas >= 0
        && j.etapasDoDevoradorVencidas <= etapasDoDevorador
        && (limpo == 0 || limpo == 1)
        && (limpo == 0 || j.etapasDoDevoradorVencidas == etapasDoDevorador));
    j.devoradorSemForcaBruta = limpo == 1;
}

void lerIdiomasBancada(std::istream& entrada, Jornada& j) {
    std::string marcador;
    exigir(static_cast<bool>(entrada >> marcador) && marcador == "idiomas");
    for (int i = 0; i < totalSalas; ++i) {
        for (int g = 0; g < grausOriginais; ++g) {
            j.bancada({i, static_cast<Grau>(g)}).idioma =
                lerEnum(entrada, IdiomaBancada::legado, IdiomaBancada::ingles);
        }
    }
    for (int i = totalSalas; i < inicioCtf + totalCtf; ++i) {
        j.bancada({i, Grau::vigilia}).idioma =
            lerEnum(entrada, IdiomaBancada::legado, IdiomaBancada::ingles);
    }
}

void lerPraticas(std::istream& entrada, Jornada& j) {
    std::string marcador;
    exigir(static_cast<bool>(entrada >> marcador) && marcador == "praticas");
    for (int sala = 0; sala < totalSalas; ++sala) {
        for (auto grau : {Grau::faisca, Grau::pulso}) {
            const LicaoId id{sala, grau};
            auto& r = j.bancada(id);
            lerDados(entrada, j.stats(id), r, true);
            r.idioma = lerEnum(entrada, IdiomaBancada::legado, IdiomaBancada::ingles);
        }
    }
}

void lerExploracao(std::istream& entrada, Jornada& j) {
    std::string marcador;
    int perfil = 0, prologo = 0;
    exigir(static_cast<bool>(entrada >> marcador >> perfil >> prologo)
        && marcador == "exploracao" && perfil >= 0 && perfil <= 3 && (prologo == 0 || prologo == 1));
    j.perfilInicial = perfil;
    j.concluiuPrologo = prologo == 1;
    for (auto& concluido : j.contratosConcluidos) {
        int bit = 0;
        exigir(static_cast<bool>(entrada >> bit) && (bit == 0 || bit == 1));
        concluido = bit == 1;
    }
}

void lerSolucoesAprovadas(std::istream& entrada, const FormatoDoSave& f, Jornada& j) {
    // O histórico contabiliza os envios antes de uni-los com uma quebra de linha entre cada par.
    constexpr std::size_t limiteRoteiro = limiteHistorico + limiteComandos - 1;
    std::string marcador;
    std::size_t n = 0;
    constexpr std::size_t maximo = totalSalas * totalGraus + totalQueries + totalCtf;
    exigir(static_cast<bool>(entrada >> marcador >> n) && marcador == "solucoes" && n <= maximo);
    for (std::size_t i = 0; i < n; ++i) {
        int sala = 0, grau = 0;
        exigir(static_cast<bool>(entrada >> sala >> grau) && selecaoValida(sala, grau, 0, f));
        const LicaoId id{sala, static_cast<Grau>(grau)};
        auto sql = lerTextoSql(entrada, limiteRoteiro);
        exigir(!sql.empty() && j.resolveu(id));
        j.bancada(id).solucaoAprovada = std::move(sql);
    }
}

void lerSufixos(std::istream& entrada, const FormatoDoSave& f, Jornada& j) {
    if (f.idiomaBancada) {
        lerIdiomasBancada(entrada, j);
    }
    if (f.praticas) {
        lerPraticas(entrada, j);
    }
    if (f.exploracao) {
        lerExploracao(entrada, j);
    }
    if (f.solucoesAprovadas) {
        lerSolucoesAprovadas(entrada, f, j);
    }
}

void escreverSolucoesAprovadas(std::ostream& saida, const Jornada& jornada) {
    std::vector<LicaoId> ids;
    for (int sala = 0; sala < totalSalas; ++sala) {
        for (int g = 0; g < totalGraus; ++g) {
            const LicaoId id{sala, static_cast<Grau>(g)};
            if (jornada.resolveu(id) && !jornada.bancada(id).solucaoAprovada.empty()) {
                ids.push_back(id);
            }
        }
    }
    for (int sala = totalSalas; sala < inicioCtf + totalCtf; ++sala) {
        const LicaoId id{sala, Grau::vigilia};
        if (jornada.resolveu(id) && !jornada.bancada(id).solucaoAprovada.empty()) {
            ids.push_back(id);
        }
    }
    saida << "solucoes " << ids.size() << '\n';
    for (const auto id : ids) {
        saida << id.sala << ' ' << static_cast<int>(id.grau) << ' '
              << std::quoted(jornada.bancada(id).solucaoAprovada) << '\n';
    }
}

void escreverSufixos(std::ostream& saida, const Jornada& jornada) {
    saida << "idiomas";
    for (int i = 0; i < totalSalas; ++i) {
        for (int j = 0; j < grausOriginais; ++j) {
            saida << ' ' << static_cast<int>(jornada.bancada({i, static_cast<Grau>(j)}).idioma);
        }
    }
    for (int i = totalSalas; i < inicioCtf + totalCtf; ++i) {
        saida << ' ' << static_cast<int>(jornada.bancada({i, Grau::vigilia}).idioma);
    }
    saida << "\npraticas\n";
    for (int sala = 0; sala < totalSalas; ++sala) {
        for (auto grau : {Grau::faisca, Grau::pulso}) {
            const LicaoId id{sala, grau};
            const auto& r = jornada.bancada(id);
            escreverDados(saida, jornada.stats(id), r);
            saida << static_cast<int>(r.idioma) << '\n';
        }
    }
    saida << "exploracao " << jornada.perfilInicial << ' ' << (jornada.concluiuPrologo ? 1 : 0);
    for (const bool concluido : jornada.contratosConcluidos) {
        saida << ' ' << (concluido ? 1 : 0);
    }
    saida << '\n';
    escreverSolucoesAprovadas(saida, jornada);
}

void lerExpansao(std::istream& entrada, Jornada& j, int inicio, int quantas, bool revisao) {
    for (int i = inicio; i < inicio + quantas; ++i) {
        const LicaoId id{i, Grau::vigilia};
        lerDados(entrada, j.stats(id), j.bancada(id), revisao);
        exigir(!j.resolveu(id) || j.liberada(id));
    }
}
}

Jornada lerJornada(std::istream& entrada) {
    std::string versao;
    exigir(static_cast<bool>(entrada >> versao));
    if (versao == "ovelhas-1") {
        return lerLegado(entrada);
    }
    const auto formato = std::ranges::find(formatos, versao, &FormatoDoSave::versao);
    exigir(formato != std::end(formatos));
    const auto& f = *formato;

    Jornada jornada;
    lerCabecalho(entrada, f, jornada);
    if (f.chefes) {
        lerChefes(entrada, jornada);
    }
    if (f.lobos) {
        lerLobos(entrada, jornada);
    }
    if (f.coliseu) {
        lerColiseu(entrada, jornada);
    }
    lerGenesis(entrada, jornada, f.genesis);
    if (f.devorador) {
        lerDevorador(entrada, jornada);
    }
    for (int i = 0; i < totalSalas; ++i) {
        for (int g = 0; g < grausOriginais; ++g) {
            const LicaoId id{i, static_cast<Grau>(g)};
            lerDados(entrada, jornada.stats(id), jornada.bancada(id), f.revisao);
        }
    }
    if (!f.chefes) {
        jornada.distritosLegados = jornada.historia() / salasPorDistrito;
    }
    if (!f.lobos) {
        jornada.dispensarLobosSoltos();
    }

    lerExpansao(entrada, jornada, totalSalas, f.consultas, f.revisao);
    lerExpansao(entrada, jornada, inicioCtf, f.ctf, f.revisao);
    lerSufixos(entrada, f, jornada);
    validarCampanha(jornada);
    exigir((!jornada.dentroDeSala && !fazParteDeExpansao(jornada.selecao.sala)) || jornada.liberada(jornada.selecao));
    exigir(jornada.final == Final::nenhum || jornada.concluiuVigilia());
    exigir(jornada.coliseuAberto() || jornada.vitoriasNoColiseu(1) == 0);
    exigir(jornada.etapasDeGenesisVencidas == 0 || jornada.concluiuVigilia());
    exigir(jornada.etapasDoDevoradorVencidas == 0 || jornada.devoradorLiberado());
    entrada >> std::ws;
    exigir(entrada.eof());
    return jornada;
}

void escreverJornada(std::ostream& saida, const Jornada& jornada) {
    saida << versaoAtual << '\n' << jornada.selecao.sala << ' ' << static_cast<int>(jornada.selecao.grau)
          << ' ' << jornada.dentroDeSala << ' ' << jornada.viuPrefacio << ' '
          << static_cast<int>(jornada.final) << ' ' << static_cast<int>(jornada.dificuldade) << ' ' << jornada.semente
          << ' ' << static_cast<int>(jornada.versaoProcedural) << ' ' << jornada.dentroDeChefe
          << ' ' << jornada.distritosLegados << ' ' << static_cast<int>(jornada.abrigoDoFarol);
    for (const int etapas : jornada.etapasVencidas) {
        saida << ' ' << etapas;
    }
    saida << '\n' << jornada.dentroDeLobo << ' ' << jornada.lobosLegados;
    for (const int etapas : jornada.etapasDosLobos) {
        saida << ' ' << etapas;
    }
    saida << '\n';
    for (std::size_t i = 0; i < jornada.coliseu.size(); ++i) {
        saida << (i ? " " : "") << jornada.coliseu[i];
    }
    saida << "\ngenesis " << marcosDeGenesis.at(jornada.etapasDeGenesisVencidas)
          << " cronos " << jornada.etapasDeCronosVencidas << " leviata " << jornada.etapasDeLeviataVencidas
          << " horizonte " << jornada.etapasDeHorizonteVencidas << " apoteose " << jornada.etapasDaApoteoseVencidas
          << " devorador " << jornada.etapasDoDevoradorVencidas << ' ' << (jornada.devoradorSemForcaBruta ? 1 : 0) << '\n';
    for (int i = 0; i < totalSalas; ++i) {
        for (int j = 0; j < grausOriginais; ++j) {
            const LicaoId id{i, static_cast<Grau>(j)};
            escreverDados(saida, jornada.stats(id), jornada.bancada(id));
        }
    }
    for (int i = totalSalas; i < inicioCtf + totalCtf; ++i) {
        const LicaoId id{i, Grau::vigilia};
        escreverDados(saida, jornada.stats(id), jornada.bancada(id));
    }
    escreverSufixos(saida, jornada);
}
