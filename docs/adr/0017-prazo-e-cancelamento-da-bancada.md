# 0017. Limitar a espera e reconstruir bancadas interrompidas

- **Status:** aceito
- **Data:** 2026-12-07

## Contexto

O `statement_timeout` do PostgreSQL vale por instrução e é uma configuração da sessão. Um roteiro com vários comandos pode ultrapassar a duração esperada. O cliente também precisa responder quando a conexão deixa de entregar resultados. O terminal já tratava Ctrl+C durante a edição, com sinais separados do acesso à libpq.

## Decisão

Usar envio e leitura assíncronos na libpq, com um prazo monotônico de 12 segundos por operação. Um roteiro enviado pelo protocolo simples compartilha o prazo entre seus comandos. As verificações da campanha continuam usando o protocolo estendido para uma consulta por conjunto. O teto de linhas e bytes da resposta continua valendo.

O terminal registra Ctrl+C no indicador de interrupção. O laço que possui a conexão processa o pedido. Com libpq 17 ou posterior, ele solicita o cancelamento e reserva até 750 ms para concluir a comunicação de cancelamento e drenar a resposta. Se a sessão ficar utilizável, a bancada tenta revertê-la e remover seus esquemas. Se o cancelamento não responder, se a sessão estiver em `COPY` ou se a libpq só fornecer a API bloqueante, o cliente encerra a conexão.

Uma interrupção invalida a bancada em curso. Um roteiro pode ter executado `COMMIT` antes da interrupção. Retomar em um esquema novo a partir dos envios registrados evita tratar esse estado parcial como parte da jornada. A interrupção fica fora das estatísticas e do replay.

## Alternativas consideradas

- Usar apenas `statement_timeout`. O limite pertence ao servidor e a cada instrução.
- Cancelar por uma chamada bloqueante fora do laço. A operação teria uma segunda espera difícil de limitar.
- Continuar na bancada após cancelar. Um erro de cancelamento informa o estado da transação atual, enquanto comandos confirmados antes dele continuam aplicados no esquema.

## Consequências

O prazo cobre cada operação da libpq. A validação em mais de um dataset, a abertura de conexão e a limpeza têm operações próprias. Fechar a conexão libera o cliente. A parada do código no servidor e a remoção do esquema dependem de o PostgreSQL responder ou de uma limpeza posterior. A fronteira de identidades continua descrita na [ADR 0016](0016-modelo-de-confianca-do-laboratorio-local.md). [Execução assíncrona da libpq](https://www.postgresql.org/docs/17/libpq-async.html) · [Cancelamento pela libpq](https://www.postgresql.org/docs/17/libpq-cancel.html).
