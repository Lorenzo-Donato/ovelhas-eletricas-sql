#include "campanha/conteudo.hpp"
#include "i18n/idioma.hpp"
#include "i18n/identificadores.hpp"

#include <random>

namespace {
constexpr std::string_view rebanho = R"SQL(
TRUNCATE ovelhas, setores;
INSERT INTO setores SELECT n, 'S-' || n FROM generate_series(1, 5) AS s(n);
WITH sorteio AS (
    SELECT current_setting('ovelhas.semente')::integer AS valor,
           current_setting('ovelhas.versao') = '2' AS ajustada
)
INSERT INTO ovelhas
SELECT valor+n, 'OV-' || (valor+n),
       CASE WHEN n%5<>0 THEN 1+(n+valor)%4 END,
       CASE n WHEN 1 THEN 99 WHEN 2 THEN 94 WHEN 3 THEN 94
           ELSE (n*31+valor) % (CASE WHEN ajustada THEN 123 ELSE 141 END) - 30 END,
       CASE n%5 WHEN 0 THEN NULL WHEN 1 THEN '' WHEN 2 THEN '   ' ELSE 'R-' || n END,
       n%4<>0
FROM sorteio CROSS JOIN LATERAL generate_series(1,
    CASE WHEN NOT ajustada AND valor%9=0 THEN 0 ELSE 8+valor%11 END) AS s(n)
ORDER BY n DESC;
)SQL";

constexpr std::string_view enlaces = R"SQL(
TRUNCATE enlaces;
WITH sorteio AS (
    SELECT 4+valor%5 AS tamanho, valor, current_setting('ovelhas.versao') = '2' AS ajustada
    FROM (SELECT current_setting('ovelhas.semente')::integer AS valor) AS s
)
INSERT INTO enlaces
SELECT 'farol','P-1'
UNION ALL SELECT 'P-' || n, 'P-' || (n+1)
FROM sorteio CROSS JOIN LATERAL generate_series(1, tamanho) AS s(n)
UNION ALL SELECT 'P-2','P-' || tamanho FROM sorteio
UNION ALL SELECT 'P-' || tamanho, 'P-1' FROM sorteio
UNION ALL SELECT 'P-1', 'P-' || (3 + (valor/5)%(tamanho-1)) FROM sorteio WHERE ajustada
UNION ALL SELECT 'P-' || (tamanho+1), 'P-2' FROM sorteio WHERE ajustada AND (valor/11)%2=0
UNION ALL SELECT 'isolado','farol';
)SQL";

constexpr std::string_view arquivo = R"SQL(
INSERT INTO ovelhas
SELECT base+n, 'OV-' || (base+n), n%2=0, n=5
FROM (SELECT current_setting('ovelhas.semente')::integer AS base) b
CROSS JOIN generate_series(1, 6) AS s(n);
INSERT INTO recados
SELECT base+n, base+1+n%6, 'R-' || (base+n), (SELECT min(tema) FROM interesses),
       n%4<>0, CASE WHEN n%2=0 THEN p.leitora_id END,
       p.cursor_em + ((n+base)%3-1) * INTERVAL '1 minute'
FROM (SELECT current_setting('ovelhas.semente')::integer AS base) b
CROSS JOIN plantao p CROSS JOIN generate_series(1, 8+base%5) AS s(n);
INSERT INTO colecoes
SELECT base+n, base+n, 'C-' || (base+n), true, (base+n)%4
FROM (SELECT current_setting('ovelhas.semente')::integer AS base) b
CROSS JOIN generate_series(1, 2) AS s(n);
INSERT INTO itens_colecao
SELECT p.colecao_foco, r.id FROM plantao p CROSS JOIN recados r
WHERE r.id > current_setting('ovelhas.semente')::integer;
INSERT INTO interacoes (colecao_id, ovelha_id, guardou, voto, repartiu_em)
SELECT base+1, base+n, n%2=0, CASE WHEN n%3<>0 THEN n%2=1 END,
       CASE WHEN n%2=0 THEN p.cursor_em END
FROM (SELECT current_setting('ovelhas.semente')::integer AS base) b
CROSS JOIN plantao p CROSS JOIN generate_series(1, 6) AS s(n);
INSERT INTO vinculos
SELECT p.leitora_id, base+1, 'aceita'
FROM plantao p CROSS JOIN (SELECT current_setting('ovelhas.semente')::integer AS base) b
UNION ALL SELECT base+1, base+n, 'aceita'
FROM (SELECT current_setting('ovelhas.semente')::integer AS base) b
CROSS JOIN generate_series(2, 6) AS s(n);
INSERT INTO revisoes
SELECT r.id*2+k, p.leitora_id, p.colecao_foco, r.id,
       p.agora - (r.id%4)*INTERVAL '1 hour',
       CASE WHEN r.id%3<>0 THEN p.agora + (k-2)*INTERVAL '1 hour' END
FROM plantao p CROSS JOIN recados r CROSS JOIN generate_series(1,2) AS s(k)
WHERE r.id > current_setting('ovelhas.semente')::integer AND r.id%3<>1;
)SQL";

constexpr std::array<std::string_view, totalQueriesDeBolso> bolso{
    R"SQL(
INSERT INTO leituras
SELECT base+n, CASE n%4 WHEN 0 THEN NULL WHEN 1 THEN 'x-99'
       ELSE ' rx-' || lpad(((base+n)%1000)::text, 3, '0') || ' ' END
FROM (SELECT current_setting('ovelhas.semente')::integer AS base) b
CROSS JOIN generate_series(1, 5+base%6) AS s(n);
)SQL",
    R"SQL(
INSERT INTO leituras
SELECT base+n, (base+n*19)%341-170, n%5
FROM (SELECT current_setting('ovelhas.semente')::integer AS base) b
CROSS JOIN generate_series(1, 5+base%6) AS s(n);
)SQL",
    R"SQL(
TRUNCATE leituras;
INSERT INTO leituras
SELECT base+n, date_trunc('hour', agora) - ((n+base)%4)*INTERVAL '1 hour'
FROM plantao CROSS JOIN (SELECT current_setting('ovelhas.semente')::integer AS base) b
CROSS JOIN generate_series(1, base%8) AS s(n);
)SQL",
    R"SQL(
INSERT INTO avisos_a SELECT 'CP-' || (n%4) FROM generate_series(1, 3+current_setting('ovelhas.semente')::integer%7) AS s(n);
INSERT INTO avisos_b SELECT 'CP-' || (n%3) FROM generate_series(1, current_setting('ovelhas.semente')::integer%6) AS s(n);
INSERT INTO avisos_fechados SELECT 'CP-' || (current_setting('ovelhas.semente')::integer%3);
)SQL",
    R"SQL(
INSERT INTO relatorios
SELECT CASE WHEN n%3<>0 THEN 'S-' || (n%2) END,
       CASE WHEN n%4<>0 THEN 'P-' || (n%3) END, (base+n*11)%101-50
FROM (SELECT current_setting('ovelhas.semente')::integer AS base) b
CROSS JOIN generate_series(1, 5+base%6) AS s(n);
)SQL",
    R"SQL(
INSERT INTO pulsos
SELECT base+n, 'S-' || (n%2), n/4, (base+n*17)%201-100
FROM (SELECT current_setting('ovelhas.semente')::integer AS base) b
CROSS JOIN generate_series(1, 8+base%7) AS s(n);
)SQL",
    R"SQL(
INSERT INTO placas
SELECT base+n, 'C-' || (n%2),
       CASE WHEN n%7=0 THEN '  ' WHEN n%3=0 THEN ' RX-' || (base%13+n%2) || ' '
       ELSE 'rx-' || (base%13+n%2) END
FROM (SELECT current_setting('ovelhas.semente')::integer AS base) b
CROSS JOIN generate_series(1, 6+base%7) AS s(n);
)SQL"};

constexpr std::string_view horasAjustadas = R"SQL(
TRUNCATE leituras;
INSERT INTO leituras
SELECT base+h.faixa*10+n,
       date_trunc('hour', agora) - h.faixa*INTERVAL '1 hour' + (n-1)*INTERVAL '17 minutes'
FROM plantao CROSS JOIN (SELECT current_setting('ovelhas.semente')::integer AS base) b
CROSS JOIN (VALUES (0,1),(1,4),(2,16),(3,64),(4,256)) AS h(faixa, divisor)
CROSS JOIN LATERAL generate_series(1, (base/h.divisor)%4) AS s(n);
)SQL";

std::string_view variacao(LicaoId id, VersaoProcedural versao) {
    if (!fazParteDeQueries(id.sala)) {
        return id.sala == totalSalas - 1 ? enlaces : rebanho;
    }
    const int indice = id.sala - totalSalas;
    if (indice == totalQueriesOriginais + 2 && versao == VersaoProcedural::ajustada) {
        return horasAjustadas;
    }
    return indice < totalQueriesOriginais ? arquivo : bolso.at(indice - totalQueriesOriginais);
}
}

std::string dadosProcedurais(LicaoId id, std::uint32_t semente, VersaoProcedural versao) {
    const auto& missao = licao(id);
    // As flags do CTF são fixas: um conjunto procedural mudaria a própria resposta.
    if (!missao.consulta || fazParteDoCtf(id.sala)) {
        return {};
    }
    std::mt19937 sorteio(semente);
    // Cada sala e grau retira sua própria posição da sequência definida pela MT19937.
    sorteio.discard(id.grau < Grau::faisca ? id.sala * grausOriginais + static_cast<int>(id.grau)
                                           : 256 + id.sala * 2 + (id.grau == Grau::pulso));
    const auto valor = 1000 + sorteio() % 1000000;
    if (missao.dadosProprios) {
        return missao.dadosProprios(valor);
    }
    const auto sql = variacao(id, versao);
    return missao.seed + "SET LOCAL ovelhas.semente TO " + std::to_string(valor) + ";"
        + "SET LOCAL ovelhas.versao TO " + std::to_string(static_cast<int>(versao)) + ";"
        + (idiomaAtual() == Idioma::ingles ? sqlEmIngles(sql) : std::string(sql));
}
