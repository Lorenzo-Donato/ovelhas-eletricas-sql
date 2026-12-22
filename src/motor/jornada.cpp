#include "motor/jornada.hpp"

#include <algorithm>
#include <chrono>
#include <ctime>
#include <numeric>

DiaDeRevisao diaAtual() {
    using namespace std::chrono;
    const auto agora = std::time(nullptr);
    if (const auto* local = std::localtime(&agora)) {
        const auto data = year(local->tm_year + 1900) / (local->tm_mon + 1) / local->tm_mday;
        return sys_days(data).time_since_epoch().count();
    }
    return floor<days>(system_clock::now()).time_since_epoch().count();
}

void Estatistica::conferir(bool aceito, DiaDeRevisao hoje) {
    ++tentativas;
    if (!aceito) {
        etapaRevisao = 0;
        revisarEm = hoje + diasEntreRevisoes.front();
        return;
    }
    if (acertos == 0) {
        primeiroAcerto = tentativas;
    }
    ++acertos;
    if (revisarEm > 0 && revisarEm <= hoje) {
        if (etapaRevisao + 1 == diasEntreRevisoes.size()) {
            etapaRevisao = 0;
            revisarEm = 0;
        } else {
            revisarEm = hoje + diasEntreRevisoes[++etapaRevisao];
        }
    }
}

bool Rascunho::cabeNoHistorico(std::string_view sql) const {
    const auto bytes = std::accumulate(comandos.begin(), comandos.end(), sql.size(),
                                      [](auto soma, const auto& comando) { return soma + comando.size(); });
    return comandos.size() < limiteComandos && bytes <= limiteHistorico;
}

bool Rascunho::vazio() const {
    return texto.empty() && ultimoEnvio.empty() && comandos.empty();
}

namespace {
bool salaDaCampanhaAberta(const Jornada& j, int sala) {
    if (sala == 0) {
        return true;
    }
    const int distrito = sala / salasPorDistrito;
    const bool chefeOk = sala % salasPorDistrito != 0 || distrito <= j.distritosLegados || j.venceuChefe(distrito - 1);
    return j.resolveu({sala - 1, Grau::vigilia}) && chefeOk;
}
}

bool Jornada::liberada(LicaoId id) const {
    if (fazParteDoCtf(id.sala)) {
        // Um CTF é um quadro aberto: qualquer bandeira pode ser atacada em qualquer ordem.
        return id.grau == Grau::vigilia && concluiuVigilia();
    }
    if (fazParteDeQueries(id.sala)) {
        const bool inicioDeTrilha = id.sala == totalSalas || id.sala == totalSalas + totalQueriesOriginais;
        return id.grau == Grau::vigilia && concluiuVigilia() && (inicioDeTrilha || resolveu({id.sala - 1, Grau::vigilia}));
    }
    if (id.grau == Grau::pulso) {
        return resolveu({id.sala, Grau::faisca}) || resolveu({id.sala, Grau::vigilia});
    }
    if (id.grau == Grau::vigilia || id.grau == Grau::faisca) {
        return salaDaCampanhaAberta(*this, id.sala);
    }
    return resolveu({id.sala, static_cast<Grau>(static_cast<int>(id.grau) - 1)});
}

bool Jornada::resolveu(LicaoId id) const {
    return stats(id).acertos > 0;
}

int Jornada::historia() const {
    int sala = 0;
    while (sala < totalSalas && resolveu({sala, Grau::vigilia})) {
        ++sala;
    }
    return sala;
}

bool Jornada::concluiuVigilia() const {
    return historia() == totalSalas && (distritosLegados == totalDistritos || venceuChefe(totalDistritos - 1));
}

bool Jornada::chefeLiberado(int distrito) const {
    return historia() >= (distrito + 1) * salasPorDistrito;
}

bool Jornada::venceuChefe(int distrito) const {
    return etapasVencidas.at(distrito) == etapasPorChefe.at(distrito);
}

int Jornada::chefesVencidos() const {
    int vencidos = 0;
    for (int distrito = 0; distrito < totalDistritos; ++distrito) {
        vencidos += venceuChefe(distrito);
    }
    return vencidos;
}

std::optional<int> Jornada::chefeQueBloqueia() const {
    const int salas = historia();
    const int completos = salas / salasPorDistrito;
    if (salas % salasPorDistrito == 0 && completos > distritosLegados && !venceuChefe(completos - 1)) {
        return completos - 1;
    }
    return std::nullopt;
}

bool Jornada::loboLiberado(int lobo) const {
    return historia() >= salasParaLobo(lobo);
}

bool Jornada::pegouLobo(int lobo) const {
    return etapasDosLobos.at(lobo) == etapasPorLobo.at(lobo);
}

int Jornada::lobosPegos() const {
    int pegos = 0;
    for (int lobo = 0; lobo < totalLobos; ++lobo) {
        pegos += pegouLobo(lobo);
    }
    return pegos;
}

void Jornada::dispensarLobosSoltos() {
    while (lobosLegados < totalLobos && loboLiberado(lobosLegados)) {
        ++lobosLegados;
    }
}

std::optional<int> Jornada::loboSolto() const {
    for (int lobo = lobosLegados; lobo < totalLobos; ++lobo) {
        if (loboLiberado(lobo) && !pegouLobo(lobo)) {
            return lobo;
        }
    }
    return std::nullopt;
}

bool Jornada::loboBloqueiaChefe(int distrito) const {
    const auto lobo = loboSolto();
    return lobo && salasParaLobo(*lobo) <= (distrito + 1) * salasPorDistrito && !venceuChefe(distrito);
}

bool Jornada::loboBloqueiaSala(LicaoId id) const {
    return id.grau == Grau::vigilia && !fazParteDeExpansao(id.sala) && !resolveu(id) && loboSolto().has_value();
}

int Jornada::sinais() const {
    int total = 0;
    for (const auto& sala : estatisticas_) {
        total += static_cast<int>(std::ranges::count_if(sala, [](const auto& s) { return s.acertos > 0; }));
    }
    return total;
}

int Jornada::resolvidosNoDistrito(int distrito, Grau grau) const {
    int total = 0;
    for (int sala = distrito * salasPorDistrito; sala < (distrito + 1) * salasPorDistrito; ++sala) {
        total += resolveu({sala, grau});
    }
    return total;
}

bool Jornada::coliseuAberto() const {
    return concluiuVigilia();
}

bool Jornada::devoradorLiberado() const {
    constexpr int farol = totalDistritos - 1;
    return venceuChefe(farol)
        && resolvidosNoDistrito(farol, Grau::vigilia) == salasPorDistrito
        && resolvidosNoDistrito(farol, Grau::eco) == salasPorDistrito
        && resolvidosNoDistrito(farol, Grau::aurora) == salasPorDistrito;
}

bool Jornada::grauDoColiseuLiberado(int distrito, int grau) const {
    if (!coliseuAberto() || grau < 1 || grau > grausDoColiseu) {
        return false;
    }
    const int anterior = coliseu.at(distrito);
    switch (grau) {
        case 1: return true;
        case 2: return anterior >= 1 && resolvidosNoDistrito(distrito, Grau::eco) == salasPorDistrito;
        default: return anterior >= 2 && resolvidosNoDistrito(distrito, Grau::aurora) == salasPorDistrito;
    }
}

int Jornada::vitoriasNoColiseu(int grau) const {
    return static_cast<int>(std::ranges::count_if(coliseu, [&](int g) { return g >= grau; }));
}

int Jornada::consultasResolvidas() const {
    return static_cast<int>(std::ranges::count_if(estatisticasQueries_, [](const auto& s) { return s.acertos > 0; }));
}

int Jornada::bandeirasResolvidas() const {
    return static_cast<int>(std::ranges::count_if(estatisticasCtf_, [](const auto& s) { return s.acertos > 0; }));
}

int Jornada::segredosDescobertos() const {
    return static_cast<int>(std::ranges::count(contratosConcluidos, true));
}

bool Jornada::concluiuContrato(int distrito) const {
    return distrito >= 0 && distrito < totalDistritos
        && contratosConcluidos[static_cast<std::size_t>(distrito)];
}

bool Jornada::registrarContrato(int distrito) {
    if (distrito < 0 || distrito >= totalDistritos) {
        return false;
    }
    auto& slot = contratosConcluidos[static_cast<std::size_t>(distrito)];
    if (slot) {
        return false;
    }
    slot = true;
    return true;
}

std::vector<LicaoId> Jornada::revisoes() const {
    std::vector<LicaoId> lista;
    for (int sala = 0; sala < inicioCtf + totalCtf; ++sala) {
        const int graus = fazParteDeExpansao(sala) ? 1 : totalGraus;
        for (int grau = 0; grau < graus; ++grau) {
            const LicaoId id{sala, static_cast<Grau>(grau)};
            if (stats(id).revisarEm > 0 && liberada(id)) {
                lista.push_back(id);
            }
        }
    }
    std::ranges::stable_sort(lista, {}, [&](LicaoId id) { return stats(id).revisarEm; });
    return lista;
}

void Jornada::irParaProxima() {
    const auto pendente = chefeQueBloqueia();
    const int sala = pendente ? (*pendente + 1) * salasPorDistrito - 1 : std::min(historia(), totalSalas - 1);
    selecao = {sala, Grau::vigilia};
    dentroDeSala = false;
}

namespace {
// As três faixas guardam estatísticas e rascunhos em arrays próprios; este é o único
// lugar que sabe qual array corresponde a cada id.
template <typename Campanha, typename Queries, typename Ctf>
auto& escolher(LicaoId id, Campanha& campanha, Queries& queries, Ctf& ctf) {
    if (fazParteDoCtf(id.sala)) {
        return ctf.at(static_cast<std::size_t>(id.sala - inicioCtf));
    }
    if (fazParteDeQueries(id.sala)) {
        return queries.at(static_cast<std::size_t>(id.sala - totalSalas));
    }
    return campanha.at(static_cast<std::size_t>(id.sala)).at(static_cast<std::size_t>(id.grau));
}
}

Estatistica& Jornada::stats(LicaoId id) {
    return escolher(id, estatisticas_, estatisticasQueries_, estatisticasCtf_);
}

const Estatistica& Jornada::stats(LicaoId id) const {
    return escolher(id, estatisticas_, estatisticasQueries_, estatisticasCtf_);
}

Rascunho& Jornada::bancada(LicaoId id) {
    return escolher(id, bancadas_, bancadasQueries_, bancadasCtf_);
}

const Rascunho& Jornada::bancada(LicaoId id) const {
    return escolher(id, bancadas_, bancadasQueries_, bancadasCtf_);
}
