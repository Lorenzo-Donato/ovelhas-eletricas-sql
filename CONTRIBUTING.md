# Contribuindo com Ovelhas Elétricas Sonham com SQL?

Obrigado pelo interesse em contribuir! Este projeto é open source sob a [Licença MIT](LICENSE).

## Fluxo de contribuição

A branch `main` guarda o desktop, o motor compartilhado e o app Android offline (`android/`, ADR 0020). As branches `main` e `mobile` são protegidas contra pushes diretos e exclusão. Toda alteração entra via **Pull Request**:

1. Faça fork do repositório ou crie uma branch descritiva a partir de `main` (ex.: `feat/nova-ficha-guia`, `fix/parser-cte`).
2. Mantenha commits pequenos, coesos e em português ou inglês claros.
3. Compile sem warnings (`-Wall -Wextra -Wpedantic`) e garanta que toda a suíte de testes passe.
4. Abra um Pull Request preenchendo o template padrão e aguarde os checks de CI (`testes`, `sanitizers`, `recuperacao-wal`, e pacotes quando aplicável).

## Ambiente de desenvolvimento

### Com Docker (recomendado)

```sh
docker compose run --build --rm jogo
```

### Compilação local (Linux / macOS / WSL)

Requisitos: C++20 (`g++` ou `clang++`), CMake 3.18+, headers de `libpq` e `libedit`, e binários do PostgreSQL 17+.

```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

Para executar a suíte completa contra um PostgreSQL descartável preparado com `bootstrap.sql`:

```sh
OVE_TEST_DB="host=127.0.0.1 port=5432 dbname=sonhos_sql user=pastor" \
  ctest --test-dir build --output-on-failure
```

## Padrões do projeto

- **C++20**: compile com `-Wall -Wextra -Wpedantic` sem warnings.
- **Bilinguismo (PT/EN)**: toda mensagem voltada ao jogador deve usar `mensagem("...", "...")` em `src/i18n`.
- **Segurança do laboratório**: nunca execute SQL fornecido pelo jogador ou por arquivos `.ovdesafio` com a conexão privilegiada (`pastor`). Consulte [docs/seguranca.md](docs/seguranca.md).
- **Arquitetura**: o teste `arquitetura` do ctest roda os fitness tests do [ADR 0019](docs/adr/0019-nucleo-e-fitness-tests.md) (camadas, ciclos e catraca de complexidade; requer `python3 -m pip install lizard`). Regenere o painel com `python3 ferramentas/painel/gerar.py` e abra `docs/painel/arquitetura.html` e `docs/painel/ovelhas.html`.
- **Estilo SQL**: siga o guia em [docs/boas-praticas-sql.md](docs/boas-praticas-sql.md) nos exemplos, modelos e seeds.

## Relatando vulnerabilidades

Se encontrar uma falha de isolamento de papéis, escape de sandbox ou problema de segurança, abra uma issue privada ou utilize o recurso **Security Advisories** do GitHub em vez de divulgar detalhes exploráveis publicamente antes da correção.
