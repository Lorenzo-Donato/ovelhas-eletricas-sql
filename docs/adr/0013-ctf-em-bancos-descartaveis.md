# 0013. A expansão CTF roda só em bancos descartáveis e reaproveita a lista de QUERIES

- **Status:** aceito
- **Data:** 2026-12-07

## Contexto

Ovelhas Elétricas CTF traz desafios de segurança: injeção de SQL numa função vulnerável, crachá clonado, trilha de auditoria adulterada, privilégio mínimo e row level security. Alguns exigem criar funções, papéis e políticas, coisas que nunca devem tocar o banco do jogo nem persistir entre tentativas.

## Decisão

- Cada desafio de CTF é uma missão comum (`src/campanha/ctf.cpp`), executada na bancada isolada da ADR 0004: esquema temporário, papel de privilégio mínimo e transação desfeita ao sair. Nada do CTF é gravado fora do save.
- Seis desafios escondem uma `FLAG{...}` que o jogador encontra investigando o banco; três (Defesa do Rebanho) são missões de estado que fecham a falha explorada antes (ADR 0006).
- O CTF abre ao concluir a Vigília, como QUERIES, e é um quadro aberto: qualquer bandeira pode ser atacada em qualquer ordem.
- A lista de QUERIES e a de CTF são a mesma cena (`src/jogo/mapa_expansao.cpp`); uma `Faixa` descreve o que muda entre elas (letra, título, seções, se a ordem é obrigatória).
- Os conjuntos de dados do CTF não são procedurais: as flags falsas e verdadeiras fazem parte do enigma.

## Alternativas consideradas

- **Um contêiner PostgreSQL separado para o CTF:** isola mais, mas dobra a configuração para quem joga e não acrescenta nada à bancada já descartável.
- **Uma cena de lista nova para o CTF:** repetiria quase todo o código da lista de QUERIES.

## Consequências

- Um desafio de CTF novo precisa de um `Caso` em `ctf.cpp`, nas duas línguas, e entra na validação de `tests/campanha_postgres.cpp`.
- Qualquer recurso de segurança que precise de privilégio acima do papel da bancada (criar papéis de verdade, por exemplo) deve ser simulado dentro do esquema, nunca concedido.
