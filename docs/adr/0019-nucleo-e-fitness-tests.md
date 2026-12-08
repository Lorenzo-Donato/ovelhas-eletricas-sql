# 0019. Separar o vocabulário comum em `src/nucleo` e vigiar a arquitetura com fitness tests

- **Status:** proposto
- **Data:** 2026-12-08

## Contexto

O ADR 0003 diz que `idioma` é a base e que `campanha`, `laboratorio_sql` e `terminal_sql` só dependem dela. Ao medir o grafo de `#include`, apareceram 16 inclusões que contrariam esse desenho e dois ciclos entre módulos (`idioma → laboratorio_sql → idioma` e `campanha → idioma → laboratorio_sql → campanha`). Todas eram cabeçalhos sem `.cpp`, que só dependem da biblioteca padrão: `lexico.hpp`, `limites.hpp`, `resposta.hpp`, `interrupcao.hpp` e `modelo.hpp`. Compilava porque nenhum deles traz símbolo de outra biblioteca, mas o desenho em camadas não era mais verdade, e nada impedia a próxima inclusão real no sentido errado.

## Decisão

Esses cinco cabeçalhos foram movidos para `src/nucleo/`, a camada mais baixa. `nucleo` só pode incluir a biblioteca padrão. Todas as outras camadas podem incluí-lo.

```
nucleo           tipos de vocabulário: Missao, Resposta, léxico SQL, limites, interrupção
  └── idioma
        ├── campanha
        ├── laboratorio_sql
        └── terminal_sql
motor            campanha + laboratorio_sql
ovelhas          motor + terminal_sql
```

O desenho passa a ser verificado no CI pelo teste `arquitetura` do ctest, que roda `ferramentas/painel/gerar.py --checar`. Os fitness tests verificam:

- as camadas acima;
- a ausência de ciclos entre módulos;
- o princípio das dependências estáveis;
- uma catraca de complexidade ciclomática (≤ 15), de tamanho de função (≤ 80 linhas, exceto tabelas de dados), de parâmetros (≤ 6) e de tamanho de arquivo (≤ 800 linhas).

O que já passava desses limites fica registrado em `docs/painel/catraca.json` com o valor atual. Esse valor pode diminuir, nunca crescer, e nenhum excesso novo entra. O mesmo script gera `docs/painel/arquitetura.html` e `docs/painel/ovelhas.html`.

## Alternativas consideradas

- **Liberar as exceções no ADR 0003:** manteria os ciclos e deixaria o desenho só no papel.
- **Uma biblioteca `INTERFACE` no CMake para `nucleo`:** não muda nada no link, porque os cabeçalhos já são achados por `src/`. Fica para quando `nucleo` tiver um `.cpp`.
- **Ferramentas pagas ou servidores de métricas:** o `lizard` roda offline, em Python, e já cobre C++ e Kotlin.

## Consequências

- Um cabeçalho novo, só com biblioteca padrão e usado por várias camadas, vai para `src/nucleo/`.
- Um PR que aumente a complexidade de uma função já grande, ou crie uma função nova acima dos limites, quebra o CI. A saída é dividir a função ou, num caso justificado, mudar o limite neste ADR.
- Depois de reduzir um excesso, rode `python3 ferramentas/painel/gerar.py --apertar-catraca` para a catraca acompanhar.
