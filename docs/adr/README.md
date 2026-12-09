# Registros de decisão de arquitetura (ADR)

Cada arquivo registra uma decisão: o contexto, o que foi decidido, as alternativas e as consequências. O formato está em [0000-modelo.md](0000-modelo.md) e o processo em [0001](0001-registrar-decisoes.md).

| Nº | Decisão | Status |
|---|---|---|
| [0001](0001-registrar-decisoes.md) | Registrar decisões de arquitetura em ADRs | aceito |
| [0002](0002-cpp20-libpq-libedit.md) | C++20 com libpq e libedit, sem framework | aceito |
| [0003](0003-camadas-de-bibliotecas.md) | Separar o código em bibliotecas por camada | aceito |
| [0004](0004-bancada-isolada.md) | Uma bancada isolada por missão, com papel de privilégio mínimo | substituído por 0016 |
| [0005](0005-validacao-multiplos-conjuntos.md) | Validar consultas contra mais de um conjunto de dados | aceito |
| [0006](0006-missoes-de-estado-checar.md) | Missões de estado verificadas por SQL booleano | aceito |
| [0007](0007-save-texto-versionado.md) | Save em texto, versionado e compatível com versões anteriores | aceito |
| [0008](0008-conteudo-bilingue.md) | Conteúdo bilíngue com dicionário de identificadores | aceito |
| [0009](0009-tabelas-de-comandos-por-cena.md) | Uma tabela de comandos por cena | aceito |
| [0010](0010-dificuldade-por-jornada.md) | Dificuldade gravada por jornada e Pesadelo com semente | aceito |
| [0011](0011-docker-compose-com-limites.md) | Docker Compose com limites de recursos e capacidades mínimas | aceito |
| [0012](0012-encontros-com-checkpoint.md) | Chefes e lobos compartilham um motor de encontros com checkpoint | aceito |
| [0013](0013-ctf-em-bancos-descartaveis.md) | A expansão CTF roda só em bancos descartáveis e reaproveita a lista de QUERIES | aceito |
| [0014](0014-pacotes-windows-linux.md) | Pacotes prontos para Windows e Linux, publicados por tag | aceito |
| [0015](0015-conquistas-derivadas-e-coliseu.md) | Conquistas derivadas do save e coliseu com graus por chefe | aceito |
| [0016](0016-modelo-de-confianca-do-laboratorio-local.md) | Registrar a fronteira real do laboratório local | complementado por 0018 |
| [0017](0017-prazo-e-cancelamento-da-bancada.md) | Limitar a espera e reconstruir bancadas interrompidas | aceito |
| [0018](0018-separacao-de-papeis-e-isolamento-de-bancadas.md) | Separação de identidades entre preparador, executor e validador | aceito |
| [0019](0019-nucleo-e-fitness-tests.md) | Separar o vocabulário comum em `src/nucleo` e vigiar a arquitetura com fitness tests | proposto |
| [0020](0020-android-na-main.md) | Manter o app Android na main | proposto |
| [0021](0021-eventos-do-motor-para-o-app.md) | Avisar o app Android pelo motor, não pelo texto da tela | proposto |

## Como propor um novo

1. Copie `0000-modelo.md` para o próximo número livre.
2. Preencha com status `proposto` e abra o PR junto com a mudança (ou antes dela).
3. Ao aceitar, mude o status. Para revogar uma decisão, escreva um ADR novo e marque o antigo como `substituído por`.
