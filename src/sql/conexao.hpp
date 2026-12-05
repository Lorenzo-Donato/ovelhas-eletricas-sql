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
}
