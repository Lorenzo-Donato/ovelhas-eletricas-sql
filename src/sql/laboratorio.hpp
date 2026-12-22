#pragma once

#include "nucleo/modelo.hpp"
#include "sql/conexao.hpp"

#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

void verificarConexao(std::string_view conexao);
PerfilLaboratorio perfilDaMissao(const Missao& missao);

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
    std::vector<TabelaCatalogo> catalogo();
    std::vector<TabelaCatalogo> relacoes();
    std::pair<Resultado, Resultado> esquemaDaRelacao(std::string_view nome);
    Resultado amostra(const std::string& tabela, std::size_t pagina = 1);
    Resultado previaConsulta(std::string_view sql);
    std::optional<std::pair<Resultado, Tentativa>> plano();
    std::string_view sqlDoPlano() const { return sqlPlano_; }
    PerfilLaboratorio perfil() const { return perfil_; }
    std::string_view esquemaPrincipal() const { return esquema_; }
    std::string_view papelExecutor() const { return papelExecutor_; }
    pg::Conexao abrirSessaoDaBancada() const;
    void conferirLimites(pg::Conexao& sessao);
    bool conectado() const;
    bool stringsConformes() const;
    PGTransactionStatusType estadoDaTransacao() const;
    std::string statusTransacao() const;

private:
    class JanelaSeguranca {
    public:
        explicit JanelaSeguranca(Laboratorio& lab);
        ~JanelaSeguranca();
        JanelaSeguranca(const JanelaSeguranca&) = delete;
        JanelaSeguranca& operator=(const JanelaSeguranca&) = delete;

    private:
        Laboratorio& lab_;
        bool ativa_ = false;
    };

    Tentativa julgarConsulta(std::string_view sql, const std::vector<std::string>& tokens);
    Tentativa julgarScript(std::string_view sql, const std::vector<std::string>& tokens);
    std::vector<std::string_view> passosRestantes() const;
    void reservarSlot();
    void recolherEsquemasOrfaos() noexcept;
    void criarEsquemaPrincipal(std::string_view seed);
    void criarEsquemaValidacao(const std::string& esquema, std::string_view seed);
    void limpar() noexcept;
    static void receberAviso(void* contexto, const PGresult* aviso) noexcept;
    Resultado consultaReferencia(std::string_view sql, const std::string& esquema);
    Resultado consultaExecutor(std::string_view sql);
    Resultado consultaValidacao(std::string_view sql, const std::string& esquema);
    pg::Conexao& conexaoValidacao();
    pg::Conexao abrirConexaoChecagem() const;
    pg::Conexao& conexaoDeInspecao();
    std::vector<TabelaCatalogo> lerCatalogo(pg::Conexao& conexao);
    std::pair<std::vector<std::string>, std::vector<std::string>> nomesDoEsquema();
    std::size_t contarObjetosNoEsquema();
    void conferirArmazenamento(pg::Conexao& conexao);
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

    std::string dsn_;
    const Missao& missao_;
    PerfilLaboratorio perfil_;
    bool errosDetalhados_ = true;
    pg::Conexao prepConn_;
    pg::Conexao execConn_;
    pg::Conexao valConn_;
    int slot_ = 0;
    int prepPid_ = 0;
    int execPid_ = 0;
    int valPid_ = 0;
    std::string papelExecutor_;
    std::string papelValidador_;
    std::string esquema_;
    std::vector<Conjunto> conjuntos_;
    std::string sqlPlano_;
    std::optional<Resultado> planoOriginal_;
    bool usarPainel_ = false;
    std::size_t avisosRecebidos_ = 0;
    std::size_t eventosDoPainelRecebidos_ = 0;
    std::vector<std::string> comandos_, avisosDoPainel_, avisos_;
    std::vector<std::string_view> termosVistos_;
    // Tabelas e colunas do início, para sugerir nomes quando a transação está abortada.
    std::pair<std::vector<std::string>, std::vector<std::string>> nomesIniciais_;
    std::vector<TabelaCatalogo> catalogoInicial_;
    std::vector<std::string> tabelasPerdidas_;
};
