#pragma once

#include "campanha/modelo.hpp"
#include "sql/conexao.hpp"

#include <optional>
#include <utility>

void verificarConexao(std::string_view conexao);

class Laboratorio {
public:
    Laboratorio(std::string_view conexao, const Missao& missao, bool errosDetalhados = true,
                std::string_view dadosProcedurais = {});
    ~Laboratorio();
    Laboratorio(const Laboratorio&) = delete;
    Laboratorio& operator=(const Laboratorio&) = delete;

    Tentativa executar(std::string_view sql);
    Tentativa checar();
    std::vector<std::string> tabelas();
    Resultado amostra(const std::string& tabela);
    std::optional<std::pair<Resultado, Tentativa>> plano();
    std::string_view sqlDoPlano() const { return sqlPlano_; }
    std::string statusTransacao() const;

private:
    Tentativa julgarConsulta(std::string_view sql, const std::vector<std::string>& tokens);
    Tentativa julgarScript(std::string_view sql, const std::vector<std::string>& tokens);
    std::vector<std::string_view> passosRestantes() const;
    void criarEsquema(const std::string& esquema, std::string_view seed);
    void limpar() noexcept;
    static void receberAviso(void* contexto, const PGresult* aviso) noexcept;
    Resultado consulta(std::string_view sql, const std::string& esquema);
    std::pair<std::vector<std::string>, std::vector<std::string>> nomesDoEsquema();
    void sugerir(Resultado& r);
    std::vector<Resultado> script(std::string_view sql);
    // Tabelas do início que o jogador derrubou ou renomeou; devolve só as que sumiram agora.
    std::vector<std::string> conferirRebanho();

    // Um conjunto de dados onde a consulta do jogador é conferida contra a referência.
    // O primeiro é o que o jogador vê; os outros pegam soluções presas a valores fixos.
    struct Conjunto {
        std::string esquema;
        Resultado esperado;
        std::string falha;
    };
    void prepararConjunto(std::string esquema, std::string_view seed, std::string falha);

    const Missao& missao_;
    pg::Conexao conn_;
    std::string esquema_;
    std::vector<Conjunto> conjuntos_;
    std::string sqlPlano_;
    std::optional<Resultado> planoOriginal_;
    bool usarPainel_ = false;
    std::vector<std::string> comandos_, avisosDoPainel_, avisos_;
    std::vector<std::string_view> termosVistos_;
    // Tabelas e colunas do início, para sugerir nomes quando a transação está abortada.
    std::pair<std::vector<std::string>, std::vector<std::string>> nomesIniciais_;
    std::vector<std::string> tabelasPerdidas_;
};
