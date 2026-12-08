#include "motor/horizonte.hpp"

#include <algorithm>
#include <stdexcept>

TresReplicas::TresReplicas(int carga) {
    registros_.fill({versaoConfirmada_, carga});
}

void TresReplicas::conectar(std::size_t replica, bool disponivel) {
    conectadas_.at(replica) = disponivel;
}

bool TresReplicas::escrever(int carga, std::size_t quorum) {
    if (quorum == 0 || quorum > registros_.size()) {
        throw std::invalid_argument("Quorum must fit the replica count");
    }
    if (std::ranges::count(conectadas_, true) < static_cast<int>(quorum)) {
        return false;
    }
    const RegistroReplicado novo{++versaoConfirmada_, carga};
    for (std::size_t i = 0; i < registros_.size(); ++i) {
        if (conectadas_[i]) {
            registros_[i] = novo;
        }
    }
    return true;
}

std::optional<RegistroReplicado> TresReplicas::ler(std::initializer_list<std::size_t> replicas) const {
    std::optional<RegistroReplicado> maisRecente;
    for (const auto i : replicas) {
        if (!conectadas_.at(i)) {
            return std::nullopt;
        }
        const auto registro = registros_[i];
        if (!maisRecente || registro.versao > maisRecente->versao) {
            maisRecente = registro;
        }
    }
    return maisRecente;
}

bool TresReplicas::sincronizar(std::size_t fonte, std::size_t destino) {
    if (!conectadas_.at(fonte) || !conectadas_.at(destino)) {
        return false;
    }
    if (registros_[fonte].versao > registros_[destino].versao) {
        registros_[destino] = registros_[fonte];
    }
    return true;
}

std::size_t particaoDe(std::size_t chave, std::size_t particoes) {
    if (particoes == 0) {
        throw std::invalid_argument("Partition count must be positive");
    }
    return chave % particoes;
}

CargaConcorrente escreverCarga(std::span<const CargaConcorrente> lidas, std::size_t escritor, int carga) {
    CargaConcorrente nova{{}, carga};
    for (const auto& registro : lidas) {
        for (std::size_t i = 0; i < nova.conhecida.size(); ++i) {
            nova.conhecida[i] = std::max(nova.conhecida[i], registro.conhecida[i]);
        }
    }
    ++nova.conhecida.at(escritor);
    return nova;
}

std::vector<CargaConcorrente> reconciliarCargas(std::span<const CargaConcorrente> recebidas) {
    std::vector<CargaConcorrente> atuais;
    for (const auto& registro : recebidas) {
        const bool superado = std::ranges::any_of(recebidas, [&](const auto& outro) {
            return outro.conhecida != registro.conhecida
                && outro.conhecida[0] >= registro.conhecida[0] && outro.conhecida[1] >= registro.conhecida[1];
        });
        if (!superado && std::ranges::find(atuais, registro) == atuais.end()) {
            atuais.push_back(registro);
        }
    }
    std::ranges::sort(atuais);
    return atuais;
}
