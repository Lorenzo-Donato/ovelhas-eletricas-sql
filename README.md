# Ovelhas Elétricas Sonham com SQL?

O sino das cinco congelou na primeira batida. Um pasto inteiro caiu no mesmo sonho, e Oito acordou com o som do sino preso na lã. Você assume o turno da manhã e segue Oito até o Farol. Nas tabelas estão a ordem original, os caminhos entre os setores e os pedidos de quem quer acordar.

Um RPG de terminal em português, com arte ASCII, escrito em C++20. São **18 missões em seis distritos**. Cada sala tem um diálogo, uma minilição e um desafio executado em PostgreSQL.

## Jogar

Para baixar o código do repositório:

```sh
git clone https://github.com/Lorenzo-Donato/ovelhas-eletricas-sql.git
cd ovelhas-eletricas-sql
```

### Docker Compose

Na pasta que contém `compose.yaml`:

```sh
docker compose run --build --rm jogo
```

O Compose inicia o PostgreSQL 17 na rede do projeto e salva o progresso no volume `progresso`. Para parar o banco ao terminar a sessão, use `docker compose down`.

### PostgreSQL local

Com Bash, CMake, um compilador C++20, os headers da libpq e os binários do PostgreSQL 17 ou superior, rode:

```sh
./jogar.sh
```

O script compila o jogo, inicia um banco exclusivo em um socket Unix privado e encerra o servidor ao sair. Execute como usuário comum. Se necessário, aponte `OVE_PG_BIN` para a pasta que contém `initdb`, `pg_ctl` e `psql`. O progresso fica em `.ovelhas-save`. Defina `OVE_SAVE` para usar outro arquivo.

### Pacote Linux pré-compilado

Se você recebeu o arquivo `ovelhas-eletricas-linux-x86_64.tar.gz`, extraia o conteúdo e rode `./jogar.sh` na pasta extraída. Essa versão já inclui o executável e o PostgreSQL 17.12. Requer Linux x86-64 com glibc 2.44 ou superior e zlib.

## Comandos

- No mapa, digite **w/a/s/d** e pressione Enter para dar um passo. A coluna central liga os distritos. **e** ou Enter abre a sala. **proxima** leva à próxima missão, e **atlas** abre o caderno de lições.
- Na sala, digite SQL diretamente. **/preencher** abre campos guiados nas três primeiras missões. **/editor** abre um rascunho de várias linhas. Digite **/rodar** para enviá-lo.
- **/dados** lista as tabelas e mostra uma amostra. **/dica** orienta a próxima tentativa, **/licao** repete a explicação e **/modelo** mostra uma solução completa.
- O jogo confere o resultado das consultas com dois conjuntos de dados. Para missões que mudam o banco, use **/checar** depois dos comandos. Nas salas de índices, **/plano** compara o plano original da consulta com o plano atual.
- **/reiniciar** repõe os dados iniciais da sala. **/voltar** retorna ao mapa. Você pode repetir qualquer sala liberada e retomar a campanha em outra sessão.

## A rota até o Farol

| Distrito | O que você pratica |
| --- | --- |
| Pasto de Espera | `SELECT`, filtros, ordenação, limites, `NULL` e `COALESCE` |
| Estação das Pontes | `JOIN`, `LEFT JOIN`, agrupamento, agregação e `HAVING` |
| Oficina de Lã | DDL, chaves primárias e estrangeiras, `NOT NULL`, `CHECK`, `UNIQUE` e primeiros comandos DML |
| Arquivo do Vigia | `INSERT ... ON CONFLICT`, DCL com `GRANT` e `REVOKE`, transações com `BEGIN`, `COMMIT` e `ROLLBACK` |
| Subsolo da Hora | TCL com `SAVEPOINT` e `ROLLBACK TO`, CTEs e funções de janela |
| Farol dos Sonhos | Índice composto B-tree, índice parcial por expressão, `EXPLAIN` e CTE recursiva em uma rede com ciclos |

O PostgreSQL empacotado é distribuído sob a [PostgreSQL License](https://www.postgresql.org/about/licence/). O texto da licença acompanha o runtime.
