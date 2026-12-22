#include "sql/laboratorio.hpp"
#include "i18n/idioma.hpp"

#include <algorithm>
#include <utility>

using namespace pg;

namespace {
void anexarChaves(Conexao& conexao, std::string_view esquema, std::string_view papel,
                  std::vector<TabelaCatalogo>& saida) {
    const std::string_view params[] = {esquema, papel};
    const auto r = consultarParametros(conexao, R"SQL(
SELECT c.relname::text, a.attname::text, k.contype::text, COALESCE(alvo.relname::text, '')
FROM pg_catalog.pg_constraint k
JOIN pg_catalog.pg_class c ON c.oid = k.conrelid
JOIN pg_catalog.pg_namespace n ON n.oid = c.relnamespace
JOIN pg_catalog.pg_attribute a ON a.attrelid = c.oid AND a.attnum = ANY(k.conkey)
LEFT JOIN pg_catalog.pg_class alvo ON alvo.oid = k.confrelid
WHERE n.nspname = $1 AND c.relkind IN ('r','p')
  AND pg_catalog.has_table_privilege($2::name, c.oid, 'SELECT')
  AND (k.contype = 'p' OR (k.contype = 'f' AND alvo.relnamespace = n.oid
       AND pg_catalog.has_table_privilege($2::name, alvo.oid, 'SELECT')))
ORDER BY c.relname, k.contype, a.attnum;
)SQL", params);
    for (const auto& linha : r.linhas) {
        if (!linha[0] || !linha[1] || !linha[2]) {
            continue;
        }
        auto it = std::ranges::find(saida, *linha[0], &TabelaCatalogo::nome);
        if (it == saida.end()) {
            continue;
        }
        if (*linha[2] == "p") {
            if (std::ranges::find(it->chavesPrimarias, *linha[1]) == it->chavesPrimarias.end()) {
                it->chavesPrimarias.push_back(*linha[1]);
            }
        } else if (*linha[2] == "f" && linha[3] && !linha[3]->empty()) {
            const std::pair par{*linha[1], *linha[3]};
            if (std::ranges::find(it->chavesEstrangeiras, par) == it->chavesEstrangeiras.end()) {
                it->chavesEstrangeiras.push_back(par);
            }
        }
    }
}
}

std::vector<TabelaCatalogo> Laboratorio::lerCatalogo(Conexao& conexao) {
    const std::string_view params[] = {esquema_, papelExecutor_};
    const auto r = consultarParametros(conexao,
        "SELECT c.relname::text, a.attname::text, c.relkind::text"
        " FROM pg_catalog.pg_class c"
        " JOIN pg_catalog.pg_namespace n ON n.oid = c.relnamespace"
        " LEFT JOIN pg_catalog.pg_attribute a"
        "   ON a.attrelid = c.oid AND a.attnum > 0 AND NOT a.attisdropped"
        " WHERE n.nspname = $1 AND c.relkind IN ('r','v','m','p')"
        "   AND pg_catalog.has_table_privilege($2::name, c.oid, 'SELECT')"
        " ORDER BY c.relname, a.attnum;",
        params);
    std::vector<TabelaCatalogo> saida;
    for (const auto& linha : r.linhas) {
        if (!linha[0]) {
            continue;
        }
        if (saida.empty() || saida.back().nome != *linha[0]) {
            saida.push_back(TabelaCatalogo{*linha[0], {}, linha[2]->front(), {}, {}});
        }
        if (linha[1]) {
            saida.back().colunas.push_back(*linha[1]);
        }
    }
    if (!saida.empty()) {
        anexarChaves(conexao, esquema_, papelExecutor_, saida);
    }
    return saida;
}

std::pair<Resultado, Resultado> Laboratorio::esquemaDaRelacao(std::string_view nome) {
    const std::string_view params[] = {esquema_, nome, papelExecutor_};
    auto& conexao = conexaoDeInspecao();
    auto colunas = consultarParametros(conexao, R"SQL(
SELECT a.attname::text, pg_catalog.format_type(a.atttypid, a.atttypmod),
       CASE WHEN a.attnotnull THEN 'NOT NULL' ELSE 'NULL' END,
       CASE WHEN a.attgenerated = '' AND a.attidentity = '' THEN pg_catalog.pg_get_expr(d.adbin, d.adrelid) END,
       CASE WHEN a.attgenerated <> '' THEN pg_catalog.pg_get_expr(d.adbin, d.adrelid)
            WHEN a.attidentity = 'a' THEN 'IDENTITY ALWAYS'
            WHEN a.attidentity = 'd' THEN 'IDENTITY BY DEFAULT' END
FROM pg_catalog.pg_class c
JOIN pg_catalog.pg_namespace n ON n.oid = c.relnamespace
JOIN pg_catalog.pg_attribute a ON a.attrelid = c.oid AND a.attnum > 0 AND NOT a.attisdropped
LEFT JOIN pg_catalog.pg_attrdef d ON d.adrelid = a.attrelid AND d.adnum = a.attnum
WHERE n.nspname = $1 AND c.relname = $2 AND c.relkind IN ('r','v','m','p')
  AND pg_catalog.has_table_privilege($3::name, c.oid, 'SELECT')
ORDER BY a.attnum;
)SQL", params);
    auto chaves = consultarParametros(conexao, R"SQL(
SELECT k.conname::text, pg_catalog.pg_get_constraintdef(k.oid)
FROM pg_catalog.pg_constraint k
JOIN pg_catalog.pg_class c ON c.oid = k.conrelid
JOIN pg_catalog.pg_namespace n ON n.oid = c.relnamespace
LEFT JOIN pg_catalog.pg_class alvo ON alvo.oid = k.confrelid
WHERE n.nspname = $1 AND c.relname = $2 AND c.relkind IN ('r','v','m','p')
  AND pg_catalog.has_table_privilege($3::name, c.oid, 'SELECT')
  AND (k.contype IN ('p','u') OR (k.contype = 'f' AND alvo.relnamespace = n.oid
       AND pg_catalog.has_table_privilege($3::name, alvo.oid, 'SELECT')))
ORDER BY k.contype, k.conname;
)SQL", params);
    if (colunas.erro.empty()) {
        colunas.colunas = {mensagem("Coluna", "Column"), mensagem("Tipo", "Type"),
                           mensagem("Nulabilidade", "Nullability"), mensagem("Padrão", "Default"),
                           mensagem("Gerada", "Generated")};
    }
    if (chaves.erro.empty()) {
        chaves.colunas = {mensagem("Chave", "Key"), mensagem("Definição", "Definition")};
    }
    return {std::move(colunas), std::move(chaves)};
}

Resultado Laboratorio::amostra(const std::string& tabela) {
    if (!conectado()) {
        return converter(nullptr, execConn_.get());
    }
    JanelaSeguranca janela(*this);
    const auto esquemaId = identificadorSql(execConn_, esquema_);
    const auto tabelaId = identificadorSql(execConn_, tabela);
    auto r = consultar(execConn_, "SELECT * FROM " + esquemaId + "." + tabelaId + " LIMIT 8;");
    if (r.erro.empty()) {
        r.comando = tabela + mensagem(" (até oito linhas)", " (up to eight rows)");
    }
    return r;
}
