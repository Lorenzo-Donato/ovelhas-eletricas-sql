#include "motor/arquivo.hpp"
#include "i18n/idioma.hpp"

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

Jornada lerJornada(std::istream& entrada) {
    std::string versao;
    exigir(static_cast<bool>(entrada >> versao));
    if (versao == "ovelhas-1") {
        return lerLegado(entrada);
    }
    const bool temChefes = versao == "ovelhas-8";
    const bool temVersaoProcedural = temChefes || versao == "ovelhas-7";
    const bool temRevisao = temVersaoProcedural || versao == "ovelhas-6";
    const bool temDificuldade = temRevisao || versao == "ovelhas-5";
    exigir(temDificuldade || versao == "ovelhas-4" || versao == "ovelhas-3" || versao == "ovelhas-2");
    const int consultasNoSave = temDificuldade || versao == "ovelhas-4" ? totalQueries
                             : versao == "ovelhas-3" ? totalQueriesOriginais : 0;
    Jornada jornada;
    int sala = 0, grau = 0, final = 0;
    exigir(static_cast<bool>(entrada >> sala >> grau >> jornada.dentroDeSala >> jornada.viuPrefacio >> final));
    exigir(sala >= 0 && sala < totalSalas + consultasNoSave
        && grau >= 0 && grau < totalGraus && (!fazParteDeQueries(sala) || grau == 0) && final >= 0 && final <= 2);
    jornada.selecao = {sala, static_cast<Grau>(grau)};
    jornada.final = static_cast<Final>(final);
    if (temDificuldade) {
        int dificuldade = 0;
        exigir(static_cast<bool>(entrada >> dificuldade)
            && dificuldade >= static_cast<int>(Dificuldade::normal)
            && dificuldade <= static_cast<int>(temRevisao ? Dificuldade::pesadelo : Dificuldade::dificil));
        jornada.dificuldade = static_cast<Dificuldade>(dificuldade);
    }
    if (temRevisao) {
        exigir(static_cast<bool>(entrada >> jornada.semente));
    }
    if (temVersaoProcedural) {
        int gerador = 0;
        exigir(static_cast<bool>(entrada >> gerador)
            && (gerador == static_cast<int>(VersaoProcedural::inicial)
                || gerador == static_cast<int>(VersaoProcedural::ajustada)));
        jornada.versaoProcedural = static_cast<VersaoProcedural>(gerador);
    } else if (jornada.dificuldade == Dificuldade::pesadelo) {
        jornada.versaoProcedural = VersaoProcedural::inicial;
    }
    if (temChefes) {
        int abrigo = 0;
        exigir(static_cast<bool>(entrada >> jornada.dentroDeChefe >> jornada.distritosLegados >> abrigo)
            && jornada.dentroDeChefe >= -1 && jornada.dentroDeChefe < totalDistritos
            && jornada.distritosLegados >= 0 && jornada.distritosLegados <= totalDistritos
            && abrigo >= static_cast<int>(Abrigo::nenhum) && abrigo <= static_cast<int>(Abrigo::tunel));
        jornada.abrigoDoFarol = static_cast<Abrigo>(abrigo);
        for (int i = 0; i < totalDistritos; ++i) {
            exigir(static_cast<bool>(entrada >> jornada.etapasVencidas[i])
                && jornada.etapasVencidas[i] >= 0 && jornada.etapasVencidas[i] <= etapasPorChefe[i]);
        }
    }
    for (int i = 0; i < totalSalas; ++i) {
        for (int j = 0; j < totalGraus; ++j) {
            const LicaoId id{i, static_cast<Grau>(j)};
            lerDados(entrada, jornada.stats(id), jornada.bancada(id), temRevisao);
        }
    }
    if (!temChefes) {
        jornada.distritosLegados = jornada.historia() / salasPorDistrito;
    }
    exigir(jornada.distritosLegados <= jornada.historia() / salasPorDistrito);
    exigir((jornada.etapasVencidas.back() > 0) == (jornada.abrigoDoFarol != Abrigo::nenhum));
    for (int i = 0; i < totalDistritos; ++i) {
        exigir(jornada.etapasVencidas[i] == 0 || jornada.chefeLiberado(i));
    }
    if (const int chefe = jornada.dentroDeChefe; chefe >= 0) {
        exigir(!jornada.dentroDeSala && sala == (chefe + 1) * salasPorDistrito - 1 && grau == 0
            && jornada.chefeLiberado(chefe) && !jornada.venceuChefe(chefe));
    }
    for (int i = 0; i < totalSalas; ++i) {
        for (int j = 0; j < totalGraus; ++j) {
            const LicaoId id{i, static_cast<Grau>(j)};
            exigir(!jornada.resolveu(id) || jornada.liberada(id));
        }
    }
    for (int i = totalSalas; i < totalSalas + consultasNoSave; ++i) {
        const LicaoId id{i, Grau::vigilia};
        lerDados(entrada, jornada.stats(id), jornada.bancada(id), temRevisao);
        exigir(!jornada.resolveu(id) || jornada.liberada(id));
    }
    exigir((!jornada.dentroDeSala && !fazParteDeQueries(sala)) || jornada.liberada(jornada.selecao));
    exigir(jornada.final == Final::nenhum || jornada.concluiuVigilia());
    entrada >> std::ws;
    exigir(entrada.eof());
    return jornada;
}

void escreverJornada(std::ostream& saida, const Jornada& jornada) {
    saida << "ovelhas-8\n" << jornada.selecao.sala << ' ' << static_cast<int>(jornada.selecao.grau)
          << ' ' << jornada.dentroDeSala << ' ' << jornada.viuPrefacio << ' '
          << static_cast<int>(jornada.final) << ' ' << static_cast<int>(jornada.dificuldade) << ' ' << jornada.semente
          << ' ' << static_cast<int>(jornada.versaoProcedural) << ' ' << jornada.dentroDeChefe
          << ' ' << jornada.distritosLegados << ' ' << static_cast<int>(jornada.abrigoDoFarol);
    for (const int etapas : jornada.etapasVencidas) {
        saida << ' ' << etapas;
    }
    saida << '\n';
    for (int i = 0; i < totalSalas; ++i) {
        for (int j = 0; j < totalGraus; ++j) {
            const LicaoId id{i, static_cast<Grau>(j)};
            escreverDados(saida, jornada.stats(id), jornada.bancada(id));
        }
    }
    for (int i = totalSalas; i < totalSalas + totalQueries; ++i) {
        const LicaoId id{i, Grau::vigilia};
        escreverDados(saida, jornada.stats(id), jornada.bancada(id));
    }
}
