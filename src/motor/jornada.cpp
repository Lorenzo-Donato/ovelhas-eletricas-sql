#include "motor/jornada.hpp"

#include <algorithm>
#include <numeric>

void Estatistica::conferir(bool aceito) {
    ++tentativas;
    if (aceito) {
        if (acertos == 0) {
            primeiroAcerto = tentativas;
        }
        ++acertos;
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
    if (id.grau == Grau::vigilia) {
        return id.sala == 0 || resolveu({id.sala - 1, Grau::vigilia});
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

int Jornada::sinais() const {
    int total = 0;
    for (const auto& sala : estatisticas_) {
        total += static_cast<int>(std::ranges::count_if(sala, [](const auto& s) { return s.acertos > 0; }));
    }
    return total;
}

void Jornada::irParaProxima() {
    selecao = {std::min(historia(), totalSalas - 1), Grau::vigilia};
    dentroDeSala = false;
}

Estatistica& Jornada::stats(LicaoId id) {
    return estatisticas_.at(id.sala).at(static_cast<int>(id.grau));
}

const Estatistica& Jornada::stats(LicaoId id) const {
    return estatisticas_.at(id.sala).at(static_cast<int>(id.grau));
}

Rascunho& Jornada::bancada(LicaoId id) {
    return bancadas_.at(id.sala).at(static_cast<int>(id.grau));
}

const Rascunho& Jornada::bancada(LicaoId id) const {
    return bancadas_.at(id.sala).at(static_cast<int>(id.grau));
}
