#include "motor/arquivo.hpp"
#include "i18n/idioma.hpp"

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <stdexcept>

namespace {
void exigir(bool condicao) {
    if (!condicao) {
        throw std::runtime_error(mensagem("O progresso contém dados inválidos ou usa uma versão desconhecida. Use OVE_SAVE para abrir outra jornada.", "The save contains invalid data or uses an unknown format. Set OVE_SAVE to open another journey."));
    }
}

Jornada lerLegado(std::istream& entrada) {
    int salas = -1;
    std::string final;
    exigir(static_cast<bool>(entrada >> salas >> final) && salas >= 0 && salas <= totalSalas);
    exigir(final == "-" || (salas == totalSalas && (final == "acordar" || final == "escutar")));
    Jornada jornada;
    jornada.viuPrefacio = salas > 0;
    for (int i = 0; i < salas; ++i) {
        jornada.stats({i, Grau::vigilia}).acertos = 1;
    }
    if (final != "-") {
        jornada.final = final == "acordar" ? Final::acordar : Final::escutar;
    }
    jornada.distritosLegados = salas / salasPorDistrito;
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
    exigir(static_cast<bool>(entrada >> std::quoted(r.texto) >> std::quoted(r.ultimoEnvio) >> n));
    exigir(s.primeiroAcerto <= s.tentativas && s.errosSql <= s.envios && n <= limiteComandos
        && r.texto.size() <= limiteSql && r.ultimoEnvio.size() <= limiteSql);
    for (std::size_t i = 0; i < n; ++i) {
        std::string sql;
        exigir(static_cast<bool>(entrada >> std::quoted(sql)) && sql.size() <= limiteSql
            && r.cabeNoHistorico(sql));
        r.comandos.push_back(std::move(sql));
    }
}

void escreverDados(std::ostream& saida, const Estatistica& s, const Rascunho& r) {
    saida << s.envios << ' ' << s.tentativas << ' ' << s.acertos << ' ' << s.primeiroAcerto
          << ' ' << s.errosSql << ' ' << s.dicas << ' ' << s.revisarEm << ' ' << s.etapaRevisao << '\n'
          << std::quoted(r.texto) << '\n' << std::quoted(r.ultimoEnvio) << '\n'
          << r.comandos.size() << '\n';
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
    int ctf = 0;
    bool lobos = false;
};

constexpr FormatoDoSave formatos[] = {
    {"ovelhas-2", 0, false, false, false, false},
    {"ovelhas-3", totalQueriesOriginais, false, false, false, false},
    {"ovelhas-4", totalQueries, false, false, false, false},
    {"ovelhas-5", totalQueries, true, false, false, false},
    {"ovelhas-6", totalQueries, true, true, false, false},
    {"ovelhas-7", totalQueries, true, true, true, false},
    {"ovelhas-8", totalQueries, true, true, true, true},
    {"ovelhas-9", totalQueries, true, true, true, true, totalCtf, true},
};
constexpr std::string_view versaoAtual = "ovelhas-9";

template <typename Enum>
Enum lerEnum(std::istream& entrada, Enum minimo, Enum maximo) {
    int valor = 0;
    exigir(static_cast<bool>(entrada >> valor)
        && valor >= static_cast<int>(minimo) && valor <= static_cast<int>(maximo));
    return static_cast<Enum>(valor);
}

void lerCabecalho(std::istream& entrada, const FormatoDoSave& f, Jornada& j) {
    int sala = 0, grau = 0, final = 0;
    exigir(static_cast<bool>(entrada >> sala >> grau >> j.dentroDeSala >> j.viuPrefacio >> final));
    exigir(sala >= 0 && sala < totalSalas + f.consultas + f.ctf
        && grau >= 0 && grau < totalGraus && (!fazParteDeExpansao(sala) || grau == 0) && final >= 0 && final <= 2);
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

void lerExpansoes(std::istream& entrada, const FormatoDoSave& f, Jornada& j) {
    const auto ler = [&](int inicio, int quantos) {
        for (int i = inicio; i < inicio + quantos; ++i) {
            const LicaoId id{i, Grau::vigilia};
            lerDados(entrada, j.stats(id), j.bancada(id), f.revisao);
            exigir(!j.resolveu(id) || j.liberada(id));
        }
    };
    ler(totalSalas, f.consultas);
    ler(inicioCtf, f.ctf);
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
    for (int i = 0; i < totalSalas; ++i) {
        for (int g = 0; g < totalGraus; ++g) {
            const LicaoId id{i, static_cast<Grau>(g)};
            exigir(!j.resolveu(id) || j.liberada(id));
        }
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
        exigir(static_cast<bool>(entrada >> jornada.lobosCapturados) && jornada.lobosCapturados >= 0);
    }
    for (int i = 0; i < totalSalas; ++i) {
        for (int g = 0; g < totalGraus; ++g) {
            const LicaoId id{i, static_cast<Grau>(g)};
            lerDados(entrada, jornada.stats(id), jornada.bancada(id), f.revisao);
        }
    }
    if (!f.chefes) {
        jornada.distritosLegados = jornada.historia() / salasPorDistrito;
    }
    validarCampanha(jornada);
    lerExpansoes(entrada, f, jornada);
    if (f.lobos) {
        exigir(jornada.lobosCapturados <= jornada.lobosDevidos());
    } else {
        // O lobo chegou depois deste save: a caçada começa agora, sem uma fila de lobos atrasados.
        jornada.lobosCapturados = jornada.lobosDevidos();
    }
    exigir((!jornada.dentroDeSala && !fazParteDeExpansao(jornada.selecao.sala)) || jornada.liberada(jornada.selecao));
    exigir(jornada.final == Final::nenhum || jornada.concluiuVigilia());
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
    saida << ' ' << jornada.lobosCapturados << '\n';
    for (int i = 0; i < totalSalas; ++i) {
        for (int j = 0; j < totalGraus; ++j) {
            const LicaoId id{i, static_cast<Grau>(j)};
            escreverDados(saida, jornada.stats(id), jornada.bancada(id));
        }
    }
    for (int i = totalSalas; i < inicioCtf + totalCtf; ++i) {
        const LicaoId id{i, Grau::vigilia};
        escreverDados(saida, jornada.stats(id), jornada.bancada(id));
    }
}
