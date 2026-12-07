# 0016. Registrar a fronteira real do laboratório local

- **Status:** aceito
- **Data:** 2026-12-07

## Contexto

A implementação prepara bancadas e executa SQL do jogador com a conexão `pastor`. As consultas usam uma transação de leitura, e os exercícios de estado podem interagir com os papéis de treino. A ADR 0004 descrevia identidades distintas durante a execução, embora o código atual compartilhe o login e o proprietário dos esquemas.

## Decisão

Classificar o motor atual como laboratório local de uma jornada confiada ao ambiente que o executa. Validar a configuração com o `search_path` da checagem fixado em `pg_catalog`. Aceitar apenas as associações esperadas do jogo e papéis sem atributos administrativos. Manter a topologia atual de conexão para preservar os exercícios e os pacotes existentes enquanto se projeta a separação de identidades.

## Alternativas consideradas

- Uma identidade obtida com `SET ROLE` na mesma conexão. A identidade autenticada continuaria sendo a do preparador.
- Credenciais distintas, provisionadas por um componente de confiança. Essa topologia exige autenticação por bancada, ACLs por conjunto de dados, revisão de DDL e DCL e verificação de limpeza nos três launchers.

## Consequências

Instalações com papéis adicionais para `pastor`, `vigia` ou `guard` precisam de uma instância de treino configurada com o bootstrap do jogo. A proteção entre esquemas segue dependendo de propriedade e privilégios, e a configuração atual usa um proprietário comum. A fronteira multiusuário e o ciclo de vida das credenciais estão no [plano 3.0](../roadmap-3.0.md). O [modelo de ameaças](../seguranca.md) descreve as garantias dos ambientes existentes.
