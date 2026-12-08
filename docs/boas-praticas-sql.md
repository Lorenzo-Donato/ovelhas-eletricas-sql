# Boas Práticas SQL · SQL Best Practices

> Este guia acompanha a seção **`[B] Boas Práticas SQL`** do Caderno SQL de Bolso dentro do jogo (`guia b` / `guide b`).

---

## Português

SQL é uma linguagem declarativa e insensível a maiúsculas/minúsculas em palavras-chave e identificadores sem aspas. Mesmo assim, adotar convenções consistentes transforma consultas difíceis de manter em código fácil de ler, depurar e revisar em equipe.

### 1. Por que palavras-chave em CAIXA ALTA e nomes em `snake_case`?

- **Contraste visual imediato:** escrever `SELECT`, `FROM`, `WHERE`, `JOIN`, `GROUP BY`, `HAVING`, `ORDER BY` em **CAIXA ALTA** separa visualmente a *estrutura da linguagem* dos *nomes do domínio* (`ovelhas`, `setor_id`, `carga_atual`) — mesmo em logs, terminais sem cores ou e-mails.
- **Comportamento real do PostgreSQL:** todo identificador **sem aspas duplas** é dobrado para **minúsculas** pelo PostgreSQL (`SetorId` vira `setorid`). Usar `snake_case` em minúsculas (`setor_id`) evita ter de cercar nomes com `"SetorId"` em todas as consultas.
- **Consistência semântica:** reserve `UPPERCASE` para palavras-chave e funções SQL, `snake_case` minúsculo para tabelas/colunas/índices e aspas simples (`'texto'`) exclusivamente para valores literais.

### 2. Por que e como quebrar linhas?

Quebrar linhas não altera o plano de execução, mas muda drasticamente a clareza:

- **Uma cláusula principal por linha:** comece `WITH`, `SELECT`, `FROM`, `JOIN`, `WHERE`, `GROUP BY`, `HAVING`, `ORDER BY` e `LIMIT` na margem esquerda.
- **Uma coluna ou filtro por linha em consultas maiores:** alinhar `AND` / `OR` torna trivial comentar uma condição durante depuração e deixa *diffs* no Git limpos (alterar 1 filtro muda apenas 1 linha).
- **CTEs (`WITH`) de cima para baixo:** em consultas com várias etapas (filtrar → pré-agregar → ranquear → juntar), use CTEs nomeadas para que a leitura siga a ordem lógica do raciocínio.

```sql
-- Difícil de escanear:
select o.nome,s.nome,o.carga from ovelhas o join setores s on s.id=o.setor_id where o.carga<10 and s.ativo=true order by o.carga,o.nome;

-- Claro, revisável e legível em qualquer terminal:
SELECT o.nome AS ovelha,
       s.nome AS setor,
       o.carga
FROM ovelhas AS o
JOIN setores AS s
  ON s.id = o.setor_id
WHERE o.carga < 10
  AND s.ativo IS TRUE
ORDER BY o.carga ASC,
         o.nome ASC;
```

### 3. Apelidos, qualificação e terminação

- **Qualifique colunas em `JOIN`s:** use `o.nome` e `s.nome` em vez de `nome` solto para evitar ambiguidade se novas colunas forem adicionadas no futuro.
- **Evite `SELECT *` em consultas definitivas:** listar colunas explícitas protege a aplicação contra mudanças de esquema e permite *Index Only Scans*.
- **Use `AS` descritivos** (`COUNT(*) AS total_ovelhas`) e termine cada instrução com ponto e vírgula (`;`).

### 4. Boas práticas que também protegem corretude e desempenho

- **Prefira `NOT EXISTS` ou `LEFT JOIN ... IS NULL` a `NOT IN (SELECT ...)`:** um único `NULL` na subconsulta faz `NOT IN` devolver zero linhas silenciosamente.
- **Intervalos semi-abertos para datas e timestamps:** prefira `instante >= '2142-05-18 00:00' AND instante < '2142-05-19 00:00'` em vez de `BETWEEN` (que pode errar frações de segundo ou incluir a meia-noite seguinte).
- **Mantenha colunas indexadas "limpas" no `WHERE`:** escreva `carga < 10` em vez de `carga + 1 < 11` (expressões sobre a coluna impedem o uso de um B-tree simples).
- **Use `UNION ALL` quando os conjuntos forem disjuntos:** evita o custo extra de deduplicação do `UNION`.

---

## English

SQL is a declarative language that is case-insensitive for keywords and unquoted identifiers. Adopting consistent formatting conventions turns dense queries into code that is effortless to read, debug, and review.

### 1. Why UPPERCASE keywords and lowercase `snake_case` identifiers?

- **Instant visual contrast:** writing `SELECT`, `FROM`, `WHERE`, `JOIN`, `GROUP BY`, `HAVING`, `ORDER BY` in **UPPERCASE** separates *language structure* from *domain identifiers* (`sheep`, `sector_id`, `current_charge`) — even in plain logs or monochrome terminals.
- **PostgreSQL folding rule:** PostgreSQL folds every **unquoted** identifier to **lowercase** (`SectorId` becomes `sectorid`). Using lowercase `snake_case` (`sector_id`) avoids having to double-quote `"SectorId"` in every query.
- **Clear separation:** use `UPPERCASE` for SQL keywords/functions, lowercase `snake_case` for tables/columns/indexes, and single quotes (`'text'`) strictly for string literals.

### 2. Why and how to break lines?

- **One major clause per line:** start `WITH`, `SELECT`, `FROM`, `JOIN`, `WHERE`, `GROUP BY`, `HAVING`, `ORDER BY`, and `LIMIT` on their own lines.
- **One column or predicate per line on non-trivial queries:** aligning `AND` / `OR` makes commenting out a single predicate trivial while debugging and keeps Git diffs clean.
- **Top-to-bottom CTEs (`WITH`):** break multi-step queries (filter → pre-aggregate → rank → join) into clearly named CTEs so readers follow your reasoning linearly.

```sql
-- Hard to scan:
select s.name,d.name,s.charge from sheep s join sectors d on d.id=s.sector_id where s.charge<10 and d.active=true order by s.charge,s.name;

-- Clean & readable:
SELECT s.name AS sheep,
       d.name AS sector,
       s.charge
FROM sheep AS s
JOIN sectors AS d
  ON d.id = s.sector_id
WHERE s.charge < 10
  AND d.active IS TRUE
ORDER BY s.charge ASC,
         s.name ASC;
```

### 3. Aliases, qualification & semicolons

- **Qualify columns in `JOIN`s** (`s.name`, `d.name`) so future schema additions never introduce ambiguity.
- **Avoid `SELECT *` in production queries:** explicit column lists protect callers from schema changes and unlock *Index Only Scans*.
- **Use descriptive `AS` aliases** and terminate statements with `;`.

### 4. Habits that also improve correctness and performance

- **Prefer `NOT EXISTS` or `LEFT JOIN ... IS NULL` over `NOT IN (SELECT ...)`:** a single `NULL` in the subquery makes `NOT IN` silently return zero rows.
- **Use half-open intervals for timestamps:** `recorded_at >= '2142-05-18 00:00' AND recorded_at < '2142-05-19 00:00'` avoids edge bugs around fractional seconds and midnight boundaries.
- **Keep indexed columns bare in `WHERE`:** write `charge < 10` instead of `charge + 1 < 11` so plain B-tree indexes remain usable.
- **Use `UNION ALL` when inputs are disjoint** to avoid unnecessary sort/hash deduplication.
