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

bool Jornada::liberada(LicaoId id) const {
    if (fazParteDeQueries(id.sala)) {
        return id.grau == Grau::vigilia && concluiuVigilia()
            && (id.sala == totalSalas || resolveu({id.sala - 1, Grau::vigilia}));
    }
    if (id.grau == Grau::vigilia) {
        if (id.sala == 0) {
            return true;
        }
        const int distrito = id.sala / salasPorDistrito;
        return resolveu({id.sala - 1, Grau::vigilia})
            && (id.sala % salasPorDistrito != 0 || distrito <= distritosLegados || venceuChefe(distrito - 1));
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
    const int distritos = salas / salasPorDistrito;
    if (salas % salasPorDistrito == 0 && distritos > distritosLegados && !venceuChefe(distritos - 1)) {
        return distritos - 1;
    }
    return std::nullopt;
}

int Jornada::sinais() const {
    int total = 0;
    for (const auto& sala : estatisticas_) {
        total += static_cast<int>(std::ranges::count_if(sala, [](const auto& s) { return s.acertos > 0; }));
    }
    return total;
}

int Jornada::consultasResolvidas() const {
    return static_cast<int>(std::ranges::count_if(estatisticasQueries_, [](const auto& s) { return s.acertos > 0; }));
}

std::vector<LicaoId> Jornada::revisoes() const {
    std::vector<LicaoId> lista;
    for (int sala = 0; sala < totalSalas + totalQueries; ++sala) {
        const int graus = fazParteDeQueries(sala) ? 1 : totalGraus;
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

Estatistica& Jornada::stats(LicaoId id) {
    return fazParteDeQueries(id.sala) ? estatisticasQueries_.at(id.sala - totalSalas)
                                     : estatisticas_.at(id.sala).at(static_cast<int>(id.grau));
}

const Estatistica& Jornada::stats(LicaoId id) const {
    return fazParteDeQueries(id.sala) ? estatisticasQueries_.at(id.sala - totalSalas)
                                     : estatisticas_.at(id.sala).at(static_cast<int>(id.grau));
}

Rascunho& Jornada::bancada(LicaoId id) {
    return fazParteDeQueries(id.sala) ? bancadasQueries_.at(id.sala - totalSalas)
                                     : bancadas_.at(id.sala).at(static_cast<int>(id.grau));
}

const Rascunho& Jornada::bancada(LicaoId id) const {
    return fazParteDeQueries(id.sala) ? bancadasQueries_.at(id.sala - totalSalas)
                                     : bancadas_.at(id.sala).at(static_cast<int>(id.grau));
}
