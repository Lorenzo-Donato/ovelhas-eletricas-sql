#pragma once

#include <array>
#include <compare>
#include <cstddef>
#include <initializer_list>
#include <optional>
#include <span>
#include <vector>

inline constexpr int etapasFundamentaisHorizonte = 3;
inline constexpr int etapasDeSimulacaoHorizonte = etapasFundamentaisHorizonte + 1;
inline constexpr int etapasDeHorizonte = etapasDeSimulacaoHorizonte + 2;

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

// Dois escritores, A e B. Cada posição conta as escritas conhecidas daquele escritor.
struct CargaConcorrente {
    std::array<unsigned, 2> conhecida{};
    int carga;
    auto operator<=>(const CargaConcorrente&) const = default;
};

CargaConcorrente escreverCarga(std::span<const CargaConcorrente> lidas, std::size_t escritor, int carga);
std::vector<CargaConcorrente> reconciliarCargas(std::span<const CargaConcorrente> recebidas);
