# 0001. Registrar decisões de arquitetura em ADRs

- **Status:** aceito
- **Data:** 2026-12-06

## Contexto

O projeto acumulou decisões que não se leem no código: por que cada bancada tem um esquema descartável, por que o save é texto, por que as consultas rodam em transação somente leitura. Quem chega (inclusive outra pessoa ou outro assistente) tende a desfazer uma decisão sem saber o que ela protegia.

## Decisão

Cada decisão de arquitetura relevante ganha um arquivo numerado em `docs/adr/`, no formato de `0000-modelo.md`: contexto, decisão, alternativas e consequências. Os registros são escritos em português, no impessoal. Um registro aceito não é reescrito; quando a decisão muda, um registro novo o substitui e o antigo passa a `substituído por`.

## Alternativas consideradas

- **Comentários no código:** bons para o *como*, ruins para o *porquê* que atravessa vários arquivos.
- **Seção no README:** o README é para jogar e compilar; misturar história de decisões o deixa longo.

## Consequências

Uma mudança que contraria um ADR aceito precisa de um ADR novo. Os registros 0002 em diante foram escritos depois do fato, reconstruindo decisões já presentes na `main` em `175f421`.
