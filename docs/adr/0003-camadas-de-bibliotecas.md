# 0003. Separar o código em bibliotecas por camada

- **Status:** aceito
- **Data:** 2026-12-06 (registro retroativo)

## Contexto

Conteúdo (missões, textos), regras de progresso, acesso ao banco e interface de terminal mudam por motivos diferentes e em ritmos diferentes. Os testes de jornada e de campanha precisam exercitar as regras sem abrir um terminal.

## Decisão

O `CMakeLists.txt` define bibliotecas estáticas com dependências em um só sentido:

```
idioma           textos PT/EN, dicionário de identificadores
  ├── campanha       missões, chefes, QUERIES, Caderno (só dados)
  ├── laboratorio_sql conexão, bancada, validação, sugestões
  └── terminal_sql   entrada, saída, editor (libedit)
motor            jornada, save, bancada   (campanha + laboratorio_sql)
ovelhas          executável: cenas em src/jogo  (motor + terminal_sql)
```

`campanha` não conhece o banco; `motor` não conhece o terminal; só o executável junta tudo.

## Alternativas consideradas

- **Um único alvo:** compila mais rápido no início, mas os testes passariam a arrastar `libedit` e as cenas.

## Consequências

Os testes `teste_jornada`, `teste_campanha`, `teste_chefes` e `teste_pesadelo` ligam só o que precisam. Uma inclusão que inverta o sentido (por exemplo, `campanha` incluindo cabeçalho de `src/jogo`) é um erro de arquitetura, mesmo que compile. Desde a [ADR 0019](0019-nucleo-compartilhado-e-fitness-tests.md), os cabeçalhos compartilhados ficam em `src/nucleo` e o teste `arquitetura` do `ctest` barra essas inversões.
