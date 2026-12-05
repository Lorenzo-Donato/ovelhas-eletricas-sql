#pragma once

#include "campanha.hpp"

#include <libpq-fe.h>

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using Celula = std::optional<std::string>;
using Linha = std::vector<Celula>;

struct Resultado {
    std::string comando;
    std::string erro;
    std::string codigo;
    std::vector<std::string> colunas;
    std::vector<Oid> tipos;
    std::vector<Linha> linhas;
    int total = 0;
};

struct Tentativa {
    std::vector<Resultado> resultados;
    std::vector<std::string> pendencias;
    bool venceu = false;
};

void verificarConexao(std::string_view conexao);

class Laboratorio {
public:
    Laboratorio(std::string_view conexao, const Missao& missao);
    ~Laboratorio();
    Laboratorio(const Laboratorio&) = delete;
    Laboratorio& operator=(const Laboratorio&) = delete;

    Tentativa executar(std::string_view sql);
    Tentativa checar();
    std::vector<Resultado> amostras();
    std::optional<std::pair<Resultado, Tentativa>> plano();
    std::string statusTransacao() const;

private:
    void criarEsquema(const std::string& esquema, std::string_view seed);
    void limpar() noexcept;
    static void receberAviso(void* contexto, const PGresult* aviso) noexcept;
    Resultado consulta(std::string_view sql, const std::string& esquema);
    std::vector<Resultado> script(std::string_view sql);

    const Missao& missao_;
    std::unique_ptr<PGconn, decltype(&PQfinish)> conn_;
    std::string esquema_, alternativo_;
    Resultado esperado_, esperadoAlternativo_;
    std::string sqlPlano_;
    std::optional<Resultado> planoOriginal_;
    std::vector<std::string> comandos_, avisosDoPainel_;
    std::vector<std::string_view> termosVistos_;
};
