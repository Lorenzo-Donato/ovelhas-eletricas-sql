# 0019. Núcleo compartilhado e fitness tests de arquitetura

- **Status:** aceito
- **Data:** 2026-12-08

## Contexto

A [ADR 0003](0003-camadas-de-bibliotecas.md) diz que `terminal_sql` só depende de `idioma`, mas 13 inclusões de `src/terminal` apontavam para `src/sql` (`lexico.hpp`, `resposta.hpp`, `limites.hpp`, `interrupcao.hpp`) e uma para `campanha/modelo.hpp`. `src/i18n/identificadores.cpp` incluía `sql/lexico.hpp`, o que fechava um ciclo `i18n ↔ sql`. Tudo compilava porque esses cabeçalhos não têm `.cpp` e o executável liga todas as bibliotecas, mas a regra da ADR 0003 já não valia. Nada no build avisaria se ela fosse quebrada de novo.

## Decisão

1. Os cinco cabeçalhos usados por mais de uma camada, que são só cabeçalho e só incluem a biblioteca padrão, passaram para `src/nucleo/`: `modelo.hpp` (Missao e afins), `lexico.hpp`, `resposta.hpp`, `limites.hpp` e `interrupcao.hpp`. Todas as camadas podem incluir o `nucleo`. O `nucleo` não inclui nenhuma delas.
2. `tools/arquitetura.py` mede o código e roda no `ctest` como `arquitetura`, falhando quando:
   - alguma inclusão vai no sentido proibido pelas camadas;
   - aparece um ciclo entre módulos;
   - surge uma função nova com mais de 80 linhas e CC ≥ 6, ou com CC > 20 em qualquer tamanho;
   - uma função antiga desse tipo cresce;
   - um arquivo passa de 900 linhas, ou do próprio teto se já passava.
3. As funções e os arquivos que já passavam do limite ficam numa catraca (`tools/arquitetura-limites.json`): podem encolher, nunca crescer. Depois de uma refatoração, `python3 tools/arquitetura.py --catraca` baixa os tetos.
4. O mesmo script gera `docs/arquitetura.html`, com complexidade ciclomática, tamanho, acoplamento aferente e eferente, instabilidade, god classes e conascência de posição e de valor. O CI publica esse painel como artefato.

```
nucleo           modelo, léxico SQL, resposta, limites, interrupção (só std)
idioma           textos PT/EN                                     (nucleo)
  ├── campanha       missões e conteúdo                           (idioma)
  ├── laboratorio_sql bancada e validação                         (idioma)
  └── terminal_sql   entrada, saída e editor                      (idioma)
motor            jornada, save e bancada        (campanha + laboratorio_sql)
ovelhas          cenas em src/jogo                    (motor + terminal_sql)
```

## Alternativas consideradas

- **Ajustar a ADR 0003 para permitir `terminal → sql`:** legaliza um acoplamento acidental. O terminal passaria a depender de uma biblioteca que fala com o PostgreSQL só para usar um tokenizador.
- **Ferramenta externa (lizard, cppdepend):** mais precisa, mas é mais uma dependência no CI e no ambiente de quem contribui. O script usa só a biblioteca padrão do Python e mede o bastante para as regras acima.

## Consequências

- Uma inclusão no sentido errado agora quebra o `ctest`, não só a revisão.
- O analisador é heurístico: não faz parsing completo de C++ nem de Kotlin. Lambdas no escopo de namespace (as tabelas de comandos) aparecem como `lambda@linha`. Funções longas de conteúdo, com CC baixa, ficam fora do radar de propósito.
