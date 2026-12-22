#pragma once

#include "campanha/chefes.hpp"
#include "campanha/lobos.hpp"
#include "nucleo/limites.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

constexpr std::size_t limiteHistorico = 384 * 1024;
constexpr std::size_t limiteComandos = 256;

enum class Dificuldade { normal, dificil, pesadelo };

enum class Final { nenhum, acordar, escutar };

// Depois da Vigília, o coliseu repete cada chefe em três graus: Revanche (dados novos,
// sem checkpoint), Sem rede (sem ajudas) e Três vidas (sem ajudas, três erros encerram a
// luta). O grau II pede os Ecos do distrito e o III, as Auroras.
inline constexpr int grausDoColiseu = 3;
inline constexpr int vidasNoColiseu = 3;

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

enum class IdiomaBancada { legado = 0, portugues = 1, ingles = 2 };

struct Rascunho {
    std::string texto;
    std::string ultimoEnvio;
    std::string solucaoAprovada;
    std::vector<std::string> comandos;
    IdiomaBancada idioma = IdiomaBancada::legado;

    bool cabeNoHistorico(std::string_view sql) const;
    bool vazio() const;
};

class Jornada {
public:
    LicaoId selecao{};
    bool dentroDeSala = false;
    int dentroDeChefe = -1;
    std::array<int, totalDistritos> etapasVencidas{};
    int distritosLegados = 0;
    Abrigo abrigoDoFarol = Abrigo::nenhum;
    int dentroDeLobo = -1;
    std::array<int, totalLobos> etapasDosLobos{};
    // Lobos que já estariam soltos quando um save anterior ao v9 foi aberto: eles não
    // aparecem, assim como distritosLegados dispensa chefes de saves antigos.
    int lobosLegados = 0;
    // Maior grau do coliseu vencido contra cada chefe (0 = nenhum).
    std::array<int, totalDistritos> coliseu{};
    int etapasDeGenesisVencidas = 0;
    int etapasDeCronosVencidas = 0;
    int etapasDeLeviataVencidas = 0;
    int etapasDeHorizonteVencidas = 0;
    int etapasDaApoteoseVencidas = 0;
    int etapasDoDevoradorVencidas = 0;
    bool devoradorSemForcaBruta = false;
    std::array<bool, totalDistritos> contratosConcluidos{};
    int perfilInicial = 0;
    bool concluiuPrologo = false;
    bool viuPrefacio = false;
    Final final = Final::nenhum;
    Dificuldade dificuldade = Dificuldade::normal;
    std::uint32_t semente = 0;
    VersaoProcedural versaoProcedural = VersaoProcedural::ajustada;

    bool dificil() const { return dificuldade != Dificuldade::normal; }

    bool liberada(LicaoId id) const;
    bool resolveu(LicaoId id) const;
    int historia() const;
    bool concluiuVigilia() const;
    bool chefeLiberado(int distrito) const;
    bool venceuChefe(int distrito) const;
    int chefesVencidos() const;
    std::optional<int> chefeQueBloqueia() const;
    bool loboLiberado(int lobo) const;
    bool pegouLobo(int lobo) const;
    int lobosPegos() const;
    std::optional<int> loboSolto() const;
    bool loboBloqueiaChefe(int distrito) const;
    // Com um lobo solto, nenhuma sala nova da história abre; as já restauradas e os graus
    // Eco e Aurora continuam livres.
    bool loboBloqueiaSala(LicaoId id) const;
    void dispensarLobosSoltos();
    int sinais() const;
    int resolvidosNoDistrito(int distrito, Grau grau) const;
    bool coliseuAberto() const;
    bool devoradorLiberado() const;
    bool grauDoColiseuLiberado(int distrito, int grau) const;
    int vitoriasNoColiseu(int grau) const;
    int consultasResolvidas() const;
    int bandeirasResolvidas() const;
    int segredosDescobertos() const;
    bool concluiuContrato(int distrito) const;
    bool registrarContrato(int distrito);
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
    std::array<Estatistica, totalCtf> estatisticasCtf_{};
    std::array<Rascunho, totalCtf> bancadasCtf_{};
};
