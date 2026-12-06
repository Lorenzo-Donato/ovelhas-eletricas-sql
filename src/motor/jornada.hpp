#pragma once

#include "campanha/catalogo.hpp"
#include "sql/limites.hpp"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

constexpr std::size_t limiteHistorico = 384 * 1024;
constexpr std::size_t limiteComandos = 256;

enum class Dificuldade { normal, dificil, pesadelo };

enum class Final { nenhum, acordar, escutar };

using DiaDeRevisao = std::int64_t;
inline constexpr std::array diasEntreRevisoes{1, 3, 7, 14, 30};
DiaDeRevisao diaAtual();

struct Estatistica {
    std::uint32_t envios = 0;
    std::uint32_t tentativas = 0;
    std::uint32_t acertos = 0;
    std::uint32_t primeiroAcerto = 0;
    std::uint32_t errosSql = 0;
    std::uint32_t dicas = 0;
    DiaDeRevisao revisarEm = 0;
    std::size_t etapaRevisao = 0;

    void conferir(bool aceito, DiaDeRevisao hoje = diaAtual());
};

struct Rascunho {
    std::string texto;
    std::string ultimoEnvio;
    std::vector<std::string> comandos;

    bool cabeNoHistorico(std::string_view sql) const;
    bool vazio() const;
};

class Jornada {
public:
    LicaoId selecao{};
    bool dentroDeSala = false;
    bool viuPrefacio = false;
    Final final = Final::nenhum;
    Dificuldade dificuldade = Dificuldade::normal;
    std::uint32_t semente = 0;
    VersaoProcedural versaoProcedural = VersaoProcedural::ajustada;

    bool dificil() const { return dificuldade != Dificuldade::normal; }

    bool liberada(LicaoId id) const;
    bool resolveu(LicaoId id) const;
    int historia() const;
    int sinais() const;
    int consultasResolvidas() const;
    std::vector<LicaoId> revisoes() const;
    void irParaProxima();
    Estatistica& stats(LicaoId id);
    const Estatistica& stats(LicaoId id) const;
    Rascunho& bancada(LicaoId id);
    const Rascunho& bancada(LicaoId id) const;

private:
    std::array<std::array<Estatistica, totalGraus>, totalSalas> estatisticas_{};
    std::array<std::array<Rascunho, totalGraus>, totalSalas> bancadas_{};
    std::array<Estatistica, totalQueries> estatisticasQueries_{};
    std::array<Rascunho, totalQueries> bancadasQueries_{};
};
