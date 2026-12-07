# 0002. C++20 com libpq e libedit, sem framework

- **Status:** aceito
- **Data:** 2026-12-06 (registro retroativo)

## Contexto

O jogo roda num terminal, conversa com um PostgreSQL real e precisa de edição de linha confortável (histórico, setas, edição de consultas de várias linhas). Deve compilar em Linux, dentro de Docker, com dependências que qualquer distribuição oferece.

## Decisão

- Linguagem: C++20 (`std::string_view`, `std::optional`, `std::span`, `constexpr` em tabelas de dados).
- Banco: `libpq`, a biblioteca cliente oficial do PostgreSQL, usada diretamente e encapsulada em `src/sql/conexao.cpp`.
- Terminal: `libedit` para a linha de comando, com cores ANSI escritas à mão em `src/terminal/`.
- Build: CMake; testes com CTest.

## Alternativas consideradas

- **libpqxx:** API mais agradável, mas é mais uma dependência a empacotar, e o projeto usa um conjunto pequeno de chamadas.
- **GNU readline:** licença GPL; `libedit` cumpre o mesmo papel com licença BSD.
- **ncurses / TUI completa:** a interface é uma conversa de linha a linha; uma TUI complicaria testes por `pexpect` e o uso em terminais simples.

## Consequências

O código lida com `PGresult*` e `PGconn*` por meio de *wrappers* RAII próprios. A interface depende de ANSI; terminais sem cor recebem saída sem escapes quando `NO_COLOR` está definido ou a saída não é um TTY.
