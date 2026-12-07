# 0015. Conquistas derivadas do save e coliseu com graus por chefe

- **Status:** aceito
- **Data:** 2026-12-07

## Contexto

Os graus Eco e Aurora não davam nada além do registro nas estatísticas, e depois do sexto chefe o jogo não oferecia motivo para revisitar os confrontos. Faltava recompensa para quem vai além da Vigília, sem pesar o save nem quebrar jornadas antigas.

## Decisão

- As conquistas (`src/motor/conquistas.cpp`) são funções puras da `Jornada`: cada uma calcula progresso e meta a partir do que o save já guarda. Nenhuma conquista é gravada.
- `Partida::salvar()` compara a máscara de conquistas obtidas com a última anunciada e anuncia só as novas.
- O coliseu abre ao concluir a Vigília e reaproveita o motor de encontros da ADR 0012. O grau I usa a dificuldade da jornada; o II, a do modo difícil; o III, a do Pesadelo, sem checkpoint e com 3 vidas.
- O grau da luta vive em `Partida::dificuldadeDoDesafio` durante o encontro e não altera a dificuldade gravada da jornada (ADR 0010). As ajudas consultam `Partida::semAjudas()`.
- O grau II exige os 3 Ecos do distrito e o III, as 3 Auroras, para ligar o coliseu ao conteúdo opcional de cada distrito.
- O save passa a `ovelhas-10`, com uma linha de seis inteiros (0 a 3) depois da linha dos lobos. Saves anteriores leem o coliseu como zerado.

## Alternativas consideradas

- **Gravar as conquistas no save:** permitiria conquistas de eventos efêmeros, mas duplicaria o estado e exigiria migração a cada conquista nova.
- **Um modo coliseu com dados fixos:** mais simples, mas permitiria decorar a resposta; os dados procedurais obrigam a consulta a funcionar.

## Consequências

- Uma conquista nova é só uma entrada em `conquistas.cpp`, desde que dependa de dados já gravados. Se precisar de algo novo, o save muda de versão.
- A ordem das conquistas define os bits da máscara de anúncio; acrescente sempre no fim.
- Os testes de save precisam conhecer a linha do coliseu ao fatiar formatos antigos.
