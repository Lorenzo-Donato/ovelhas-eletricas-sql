# 0021. Avisar o app Android pelo motor, não pelo texto da tela

- **Status:** proposto
- **Data:** 2026-12-09

## Contexto

O app Android decidia o que mostrar na bancada tátil lendo o texto do terminal: o prompt da última linha, títulos de cena e o nome do chefe nas últimas 12 linhas. Isso falhava em três lugares. O sprite do chefe sumia depois de algumas consultas, quando o nome dele saía da tela. Os campos do `/preencher` pediam pedaços de SQL, mas para o app pareciam um campo de texto qualquer. E as telas de escolha (`[1] [2] [3]`, `s/N`, `Digite APAGAR`) só se distinguiam de uma tabela de resultado por palpite.

## Decisão

O motor manda eventos estruturados como sequências OSC `ESC ] 7770 ; chave=valor BEL`, só quando a variável `OVE_EVENTOS=1` está definida e a saída é interativa. O `PostgresRuntime` do app define essa variável. No desktop ela não existe, e o terminal não recebe nada (o teste `terminal_pty` confere isso).

| Chave | Valores | Quem emite |
|---|---|---|
| `prompt` | `sql`, `campo`, `mapa`, `editor` | `entrada_android.cpp`, antes de cada leitura |
| `fragmento` | começo da consulta até o campo | `editor.cpp` (`/preencher`) |
| `cena` | `menu`, `mapa`, `sala`, `chefe`, `lobo`, `coliseu` | laço de `partida.cpp` |
| `retrato` | sprite do chefe ou entidade; vazio limpa | chefes, lobos, coliseu, Devorador, Cronos, Leviatã, Horizonte, Apoteose |

O `AnsiTerminalBuffer` consome a sequência sem desenhá-la e repassa o par a `EngineEvents`. O `TerminalContextParser` dá prioridade ao evento e volta à heurística do texto quando o motor nunca mandou nada.

## Alternativas consideradas

- **Canal separado (socket ou arquivo):** exige sincronizar dois fluxos. A sequência OSC chega na mesma ordem do texto, então o evento e a tela nunca se desencontram.
- **Marcadores no texto visível:** apareceriam no desktop e nos logs.
- **Melhorar só a heurística:** resolve o sprite com uma janela maior, mas não diferencia um campo de SQL de um campo de texto.

## Consequências

- Uma cena nova que mostre chefe ou entidade deve emitir `retrato` ao começar e limpá-lo ao terminar.
- Os valores são saneados: quebras de linha viram espaço, e BEL e ESC são removidos. O app limita o payload a 4096 caracteres.
- A heurística de texto continua viva para motores antigos e para telas que ainda não emitem eventos.
