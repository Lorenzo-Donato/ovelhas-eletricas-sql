#pragma once

#include <array>
#include <cstddef>
#include <initializer_list>
#include <optional>

inline constexpr int etapasDeHorizonte = 3;

struct RegistroReplicado {
    int versao;
    int carga;
    bool operator==(const RegistroReplicado&) const = default;
};

// Simulação de um único escritor. Uma escrita recusada deixa as réplicas como estavam.
class TresReplicas {
public:
    explicit TresReplicas(int carga);
    void conectar(std::size_t replica, bool disponivel);
    bool escrever(int carga, std::size_t quorum);
    std::optional<RegistroReplicado> ler(std::initializer_list<std::size_t> replicas) const;
    bool sincronizar(std::size_t fonte, std::size_t destino);

private:
    std::array<RegistroReplicado, 3> registros_;
    std::array<bool, 3> conectadas_{true, true, true};
    int versaoConfirmada_ = 1;
};

std::size_t particaoDe(std::size_t chave, std::size_t particoes);
