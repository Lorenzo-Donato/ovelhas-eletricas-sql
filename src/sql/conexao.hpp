#pragma once

#include "sql/resposta.hpp"

#include <libpq-fe.h>

#include <memory>
#include <string_view>

namespace pg {
using Conexao = std::unique_ptr<PGconn, decltype(&PQfinish)>;
using Resposta = std::unique_ptr<PGresult, decltype(&PQclear)>;

Conexao conectar(std::string_view dsn);
Resultado converter(PGresult* res, PGconn* conn);
Resultado fixo(PGconn* conn, std::string_view sql);
Resultado exigir(PGconn* conn, std::string_view sql);
Resultado consultar(PGconn* conn, std::string_view sql);

class LeitorResultados {
public:
    explicit LeitorResultados(PGconn* conn, bool cancelarAoExceder = false);
    std::optional<Resultado> proximo();

private:
    PGconn* conn_;
    bool cancelarAoExceder_;
    bool limiteAtingido_ = false;
    std::size_t linhas_ = 0;
    std::size_t bytes_ = 0;
};
}
