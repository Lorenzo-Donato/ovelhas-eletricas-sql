#include "campanha/dados.hpp"
#include "campanha/ingles/textos.hpp"

namespace {
enum class Banco { rebanho, oficina, estoque, painel, indice, rede };
struct Par { std::string_view pt, en; };
struct Pratica {
    Banco banco;
    bool ordenada;
    Par tema, titulo, objetivo, dica, recompensa;
    std::string_view exemplo;
};

constexpr Pratica praticas[] = {
    // A Faísca
    {Banco::rebanho, false,
     {"SELECT *",
      "SELECT *"},
     {"O terminal de Oito",
      "Oito's terminal"},
     {"Leia todas as colunas de todas as ovelhas.",
      "Read every column of every sheep."},
     {"SELECT escolhe o que aparece; * pede todas as colunas. FROM indica a tabela. Exemplo: SELECT * FROM ovelhas;",
      "SELECT chooses what appears; * asks for every column. FROM names the table. Example: SELECT * FROM sheep;"},
     {"A lâmpada do portão se acende! Oito abana a orelha e seis crachás brilham no pasto escuro.",
      "The gate lamp flickers on! Oito flicks her ear and six glowing tags light up across the dark pasture."},
     "SELECT * FROM ovelhas;"},
    // A Pulso
    {Banco::rebanho, false,
     {"SELECT coluna",
      "SELECT / projection"},
     {"Chamada no pasto",
      "Pasture roll call"},
     {"Mostre apenas os nomes das ovelhas, uma linha por ovelha.",
      "Show only the sheep names, one row per sheep."},
     {"Troque o asterisco pelo nome da coluna que quer ler.",
      "Replace the star with the column you want to read."},
     {"Uma orelha se levanta a cada nome na chamada.",
      "An ear perks up at every name on the roll."},
     "SELECT nome FROM ovelhas;"},
    // B Faísca
    {Banco::rebanho, false,
     {"WHERE",
      "WHERE"},
     {"Passe da ponte",
      "Bridge pass"},
     {"Mostre nome e carga de todas as ovelhas com pelo menos 80 de carga.",
      "Show name and charge for every sheep with at least 80 charge."},
     {"Pelo menos inclui o valor 80.",
      "At least includes the value 80."},
     {"Oito entrega um passe a cada bateria pronta.",
      "Oito hands a pass to every charged battery."},
     "SELECT nome, carga FROM ovelhas WHERE carga >= 80;"},
    // B Pulso
    {Banco::rebanho, true,
     {"ORDER BY / LENGTH",
      "ORDER BY / LENGTH"},
     {"O tear de nomes",
      "The name loom"},
     {"Liste os nomes do mais curto ao mais longo. Para comprimentos iguais, use ordem alfabética.",
      "List names from shortest to longest. Break ties alphabetically."},
     {"LENGTH conta caracteres. Em ORDER BY, a segunda expressão desempata a primeira.",
      "LENGTH counts characters. The second ORDER BY expression breaks ties on the first."},
     {"As etiquetas curtas cabem na primeira fileira do tear.",
      "The short labels fit in the first row of the loom."},
     "SELECT nome FROM ovelhas ORDER BY LENGTH(nome), nome;"},
    // C Faísca
    {Banco::rebanho, false,
     {"IS NULL",
      "IS NULL"},
     {"Crachás em branco",
      "Blank tags"},
     {"Liste os nomes das ovelhas cujo sonho está ausente.",
      "List the names of sheep whose dream is missing."},
     {"IS NULL identifica um valor desconhecido na coluna.",
      "IS NULL tests for a missing value in a column."},
     {"Nuvem reserva uma página para cada sonho que falta.",
      "Nuvem sets aside a page for each missing dream."},
     "SELECT nome FROM ovelhas WHERE sonho IS NULL;"},
    // C Pulso
    {Banco::rebanho, false,
     {"COALESCE / concatenação",
      "COALESCE / concatenation"},
     {"Bilhetes ao despertar",
      "Wake-up notes"},
     {"Para cada ovelha acordada, mostre uma mensagem com nome, um espaço e o sonho. Use '?' quando o sonho estiver ausente.",
      "For every awake sheep, show one message with its name, a space and its dream. Use '?' for a missing dream."},
     {"O operador || junta textos. COALESCE dá um texto ao espaço vazio antes da junção.",
      "The || operator joins text. COALESCE supplies text for a missing dream before concatenation."},
     {"Os bilhetes de Nuvem chegam com a assinatura legível.",
      "Nuvem's notes arrive with legible signatures."},
     "SELECT nome || ' ' || COALESCE(sonho, '?') FROM ovelhas WHERE acordada;"},
    // D Faísca
    {Banco::oficina, false,
     {"JOIN / fornecedor",
      "JOIN / supplier"},
     {"Caixas da fundição",
      "Foundry boxes"},
     {"Liste os códigos das peças do fornecedor Lume.",
      "List the part codes supplied by Lume."},
     {"O número do fornecedor liga cada peça a um nome na outra tabela.",
      "The supplier number links each part to a name in the other table."},
     {"Íris carimba as caixas que chegaram da Lume.",
      "Íris stamps the boxes that came from Lume."},
     "SELECT p.codigo FROM pecas p JOIN fornecedores f ON f.id=p.fornecedor_id WHERE f.nome='Lume';"},
    // D Pulso
    {Banco::oficina, false,
     {"JOIN / categoria",
      "JOIN / category"},
     {"Sinos e bobinas",
      "Bells and coils"},
     {"Liste os códigos das peças cuja categoria se chama RX.",
      "List the part codes whose category is named RX."},
     {"A categoria da peça é uma referência. Leia o nome na tabela de categorias.",
      "A part's category is a reference. Read its name in the category table."},
     {"A prateleira RX ganha etiquetas próprias.",
      "The RX shelf gets its own labels."},
     "SELECT p.codigo FROM pecas p JOIN categorias c ON c.id=p.categoria_id WHERE c.nome='RX';"},
    // E Faísca
    {Banco::rebanho, false,
     {"LEFT JOIN",
      "LEFT JOIN"},
     {"Setores silenciosos",
      "Silent sectors"},
     {"Liste cada setor e os nomes das ovelhas nele, inclusive setores vazios com nome de ovelha NULL.",
      "List each sector name and its sheep names, including empty sectors with a NULL sheep name."},
     {"Comece pelos setores. LEFT JOIN conserva cada linha da tabela à esquerda.",
      "Start with sectors. LEFT JOIN keeps every row from the table on the left."},
     {"O mapa passa a mostrar até os currais vazios.",
      "Even the empty pens now appear on the map."},
     "SELECT s.nome, o.nome FROM setores s LEFT JOIN ovelhas o ON o.setor_id=s.id;"},
    // E Pulso
    {Banco::oficina, false,
     {"JOIN / dois filtros",
      "JOIN / two filters"},
     {"Uma caixa para a antena",
      "A box for the antenna"},
     {"Mostre os códigos de peças RX fornecidas pela Lume.",
      "Show codes for RX parts supplied by Lume."},
     {"Ligue as peças aos fornecedores e às categorias antes de testar os dois nomes.",
      "Join parts to suppliers and categories before testing both names."},
     {"A antena recebe exatamente as caixas que pediu.",
      "The antenna receives exactly the boxes it requested."},
     "SELECT p.codigo FROM pecas p JOIN categorias c ON c.id=p.categoria_id JOIN fornecedores f ON f.id=p.fornecedor_id WHERE c.nome='RX' AND f.nome='Lume';"},
    // F Faísca
    {Banco::rebanho, false,
     {"COUNT / granularidade",
      "COUNT / granularity"},
     {"Quantas vozes por setor",
      "Voices per sector"},
     {"Para cada setor_id presente em ovelhas, incluindo NULL, mostre setor_id e a quantidade de ovelhas.",
      "For every sector_id in sheep, including NULL, show sector_id and the sheep count."},
     {"Pergunte-se: cada linha do resultado deve representar o quê? Uma ovelha, um setor ou os dois? Aqui cada linha representa um setor; incluir o id da ovelha no GROUP BY separaria o grupo outra vez.",
      "Ask yourself: what should each output row represent—one sheep, one sector, or both? Here each row represents one sector; adding the sheep id to GROUP BY would split the group again."},
     {"Oito desenha um traço por setor na fita do rádio. As ovelhas respondem em coro, setor por setor.",
      "Oito draws one mark per sector on the radio tape. The sheep answer in chorus, sector by sector."},
     "SELECT setor_id, COUNT(*) FROM ovelhas GROUP BY setor_id;"},
    // F Pulso
    {Banco::rebanho, false,
     {"HAVING / COUNT",
      "HAVING / COUNT"},
     {"Coros na estação",
      "Station choirs"},
     {"Mostre setor_id e a contagem somente dos grupos de duas ou mais ovelhas. Inclua o grupo NULL se ele alcançar duas.",
      "Show sector_id and the count only for groups of at least two sheep. Include the NULL group if it reaches two."},
     {"WHERE filtra ovelhas antes da contagem. HAVING filtra os grupos já contados.",
      "WHERE filters sheep before counting. HAVING filters groups after counting."},
     {"Os coros com duas vozes ou mais ensaiam juntos.",
      "Choirs with two or more voices rehearse together."},
     "SELECT setor_id, COUNT(*) FROM ovelhas GROUP BY setor_id HAVING COUNT(*) >= 2;"},
    // G Faísca
    {Banco::rebanho, false,
     {"AVG / ROUND",
      "AVG / ROUND"},
     {"A régua do carregador",
      "Charger gauge"},
     {"Mostre a carga média de todo o rebanho arredondada a duas casas decimais.",
      "Show the flock's average charge rounded to two decimal places."},
     {"AVG calcula a média; ROUND aceita a quantidade de casas decimais no segundo argumento.",
      "AVG computes the mean; ROUND takes the number of decimal places as its second argument."},
     {"Íris marca a média no mostrador de cobre.",
      "Íris marks the mean on the copper gauge."},
     "SELECT ROUND(AVG(carga), 2) FROM ovelhas;"},
    // G Pulso
    {Banco::oficina, false,
     {"Porcentagem / ROUND",
      "Percentage / ROUND"},
     {"Perda no enrolamento",
      "Winding loss"},
     {"Para cada peça mostre o código e a perda percentual entre entrada e saída, arredondada a uma casa.",
      "For each part show its code and the percentage lost between input and output, rounded to one decimal."},
     {"Divida a diferença pela entrada original. Um fator 100.0 preserva a parte fracionária.",
      "Divide the difference by the original input. A factor of 100.0 preserves fractions."},
     {"A peça de maior perda ganha uma fita para revisão.",
      "The part with the greatest loss gets a service ribbon."},
     "SELECT codigo, ROUND(100.0 * (entrada_w-saida_w)/entrada_w,1) FROM pecas;"},
    // H Faísca
    {Banco::oficina, false,
     {"DISTINCT / registros",
      "DISTINCT / records"},
     {"Um crachá por entrega",
      "One tag per delivery"},
     {"Liste uma vez cada fornecedor_id presente nas peças.",
      "List each supplier_id present in the parts exactly once."},
     {"DISTINCT compara todas as colunas projetadas. Escolha somente a que identifica o fornecedor.",
      "DISTINCT compares every projected column. Select just the one identifying the supplier."},
     {"O entregador guarda uma via de cada recibo.",
      "The courier keeps one copy of each receipt."},
     "SELECT DISTINCT fornecedor_id FROM pecas;"},
    // H Pulso
    {Banco::oficina, false,
     {"Média ponderada",
      "Weighted average"},
     {"Estabilidade dos lotes",
      "Batch stability"},
     {"Mostre a média de saida_w ponderada pela quantidade de cada peça, arredondada a duas casas.",
      "Show the average output_w weighted by each part's quantity, rounded to two places."},
     {"Some os produtos valor × peso e divida pela soma dos pesos usando divisão decimal.",
      "Sum value times weight, then divide by the sum of weights using decimal division."},
     {"O ponteiro para de oscilar quando os lotes maiores entram na conta.",
      "The needle settles when the larger batches are counted."},
     "SELECT ROUND(SUM(saida_w * quantidade)::numeric / SUM(quantidade), 2) FROM pecas;"},
    // I Faísca
    {Banco::rebanho, false,
     {"AND / OR",
      "AND / OR"},
     {"Plantão de resgate",
      "Rescue shift"},
     {"Liste os nomes das ovelhas acordadas que têm carga abaixo de 50 ou estão sem setor.",
      "List names of awake sheep that either have charge below 50 or have no sector."},
     {"Agrupe as duas alternativas entre parênteses antes de exigir que a ovelha esteja acordada.",
      "Group the two alternatives in parentheses before requiring the sheep to be awake."},
     {"A lista de resgate vai para o bolso da vigia.",
      "The rescue list goes into the guard's pocket."},
     "SELECT nome FROM ovelhas WHERE acordada AND (carga < 50 OR setor_id IS NULL);"},
    // I Pulso
    {Banco::estoque, false,
     {"INSERT / ON CONFLICT",
      "INSERT / ON CONFLICT"},
     {"A peça que voltou",
      "The returning part"},
     {"Registre RX com duas unidades e TX com uma. Se já existir, some as unidades à quantidade guardada. Preserve os outros códigos. Use /checar.",
      "Record two RX units and one TX unit. If a code exists, add to its stock. Preserve the other codes. Use /check."},
     {"Em ON CONFLICT, EXCLUDED carrega a quantidade que chegaria na nova linha.",
      "In ON CONFLICT, EXCLUDED carries the quantity from the proposed row."},
     {"Íris fecha a caixa sem contar a mesma entrega duas vezes.",
      "Íris closes the box with the delivery counted exactly once."},
     "INSERT INTO estoque VALUES ('RX',2),('TX',1) ON CONFLICT (codigo) DO UPDATE SET quantidade=estoque.quantidade+EXCLUDED.quantidade;"},
    // J Faísca
    {Banco::oficina, false,
     {"SUBSTRING / etiquetas",
      "SUBSTRING / tags"},
     {"A marca do implante",
      "Implant imprint"},
     {"Para cada código de peça, mostre os dois primeiros caracteres, um hífen e os caracteres a partir do terceiro.",
      "For each part code show its first two characters, a hyphen, and its characters from the third onward, as one string."},
     {"Em SUBSTRING, a primeira posição é 1. FROM marca o início e FOR limita o comprimento.",
      "SUBSTRING starts counting at 1. FROM gives a starting position and FOR limits the length."},
     {"Cobre encaixa a nova etiqueta no leitor de implantes.",
      "Cobre fits the new label into the implant reader."},
     "SELECT SUBSTRING(codigo FROM 1 FOR 2) || '-' || SUBSTRING(codigo FROM 3) FROM pecas;"},
    // J Pulso
    {Banco::rebanho, false,
     {"CASE / faixas",
      "CASE / bands"},
     {"Lâmpadas de vigília",
      "Vigil lamps"},
     {"Mostre nome e faixa: 'A' a partir de 80 de carga, 'B' a partir de 40 e 'C' abaixo disso.",
      "Show name and band: 'A' at 80 charge or more, 'B' at 40 or more, and 'C' below that."},
     {"CASE para na primeira condição verdadeira. Teste o limite maior primeiro.",
      "CASE stops at the first true condition. Test the higher boundary first."},
     {"Três cores de lâmpada se acendem no Arquivo.",
      "Three lamp colors light up in the Archive."},
     "SELECT nome, CASE WHEN carga >= 80 THEN 'A' WHEN carga >= 40 THEN 'B' ELSE 'C' END FROM ovelhas;"},
    // K Faísca
    {Banco::oficina, false,
     {"SUM / categorias",
      "SUM / categories"},
     {"Peso das prateleiras",
      "Shelf weights"},
     {"Para cada categoria com peças, mostre o nome e a soma das quantidades em estoque.",
      "For each category containing parts show its name and the sum of stock quantities."},
     {"A unidade do grupo é a categoria, mesmo quando várias peças têm o mesmo fornecedor.",
      "A group represents a category even if several parts share a supplier."},
     {"O livro de estoque passa a fechar por prateleira.",
      "The stock ledger now balances shelf by shelf."},
     "SELECT c.nome, SUM(p.quantidade) FROM categorias c JOIN pecas p ON p.categoria_id=c.id GROUP BY c.id, c.nome;"},
    // K Pulso
    {Banco::rebanho, false,
     {"WHERE / setor",
      "WHERE / sector"},
     {"A ronda do pasto",
      "Pasture patrol"},
     {"Liste os nomes das ovelhas do setor de id 1. Uma ronda sem ovelhas devolve zero linhas.",
      "List names of sheep in sector id 1. A patrol without sheep returns zero rows."},
     {"Compare o valor da referência setor_id com o id solicitado.",
      "Compare the sector_id reference with the requested id."},
     {"A patrulha fecha o primeiro portão do roteiro.",
      "The patrol closes the first gate on its route."},
     "SELECT nome FROM ovelhas WHERE setor_id=1;"},
    // L Faísca
    {Banco::painel, false,
     {"BEGIN / ROLLBACK",
      "BEGIN / ROLLBACK"},
     {"Ensaio do sino",
      "Bell rehearsal"},
     {"Teste 99 de carga no sino dentro de uma transação. Desfaça o teste e confira com /checar.",
      "Test a charge of 99 on the bell inside a transaction. Roll it back and verify with /check."},
     {"BEGIN abre o bloco. ROLLBACK descarta a mudança feita desde a abertura.",
      "BEGIN opens the block. ROLLBACK discards the change made since it opened."},
     {"O sino ensaia uma badalada e volta ao repouso.",
      "The bell rehearses a chime and returns to rest."},
     "BEGIN; UPDATE painel SET carga=99 WHERE circuito='sino'; ROLLBACK;"},
    // L Pulso
    {Banco::rebanho, false,
     {"WHERE / HAVING",
      "WHERE / HAVING"},
     {"Duplas de plantão",
      "Shift partners"},
     {"Conte as ovelhas acordadas por setor_id. Mostre setor_id e contagem só quando houver pelo menos duas acordadas.",
      "Count awake sheep by sector_id. Show sector_id and count only when at least two are awake."},
     {"Primeiro retire as que dormem. Depois agrupe e filtre os grupos pelo tamanho.",
      "First remove the sleepers, then group and filter the groups by size."},
     {"Cada posto com uma dupla recebe um rádio de reserva.",
      "Every paired station gets a spare radio."},
     "SELECT setor_id, COUNT(*) FROM ovelhas WHERE acordada GROUP BY setor_id HAVING COUNT(*) >= 2;"},
    // M Faísca
    {Banco::rebanho, false,
     {"GROUP BY / dois campos",
      "GROUP BY / two fields"},
     {"Ecos repetidos",
      "Repeated echoes"},
     {"Agrupe as leituras das ovelhas por setor_id e acordada. Mostre ambos e a contagem, somente para combinações repetidas.",
      "Group sheep readings by sector_id and awake. Show both fields and the count only for repeated combinations."},
     {"Cada linha de saída descreve um par setor e estado. COUNT(*) conta também registros sem setor.",
      "Each output row describes a sector and state pair. COUNT(*) also counts records without a sector."},
     {"O gravador separa os ecos que vieram do mesmo posto e estado.",
      "The recorder separates echoes from the same station and state."},
     "SELECT setor_id, acordada, COUNT(*) FROM ovelhas GROUP BY setor_id, acordada HAVING COUNT(*) > 1;"},
    // M Pulso
    {Banco::rebanho, false,
     {"Subconsulta / média",
      "Subquery / mean"},
     {"Acima do pulso médio",
      "Above the mean pulse"},
     {"Liste os nomes das ovelhas com carga estritamente maior que a média do rebanho.",
      "List names of sheep with charge strictly above the flock average."},
     {"Uma subconsulta com AVG retorna um único valor para comparar com cada carga.",
      "A subquery with AVG returns one value to compare with every charge."},
     {"As baterias acima da média alimentam o relógio de reserva.",
      "Above-average batteries power the spare clock."},
     "SELECT nome FROM ovelhas WHERE carga > (SELECT AVG(carga) FROM ovelhas);"},
    // N Faísca
    {Banco::rebanho, false,
     {"WITH / filtro",
      "WITH / filter"},
     {"A primeira caixa de memória",
      "The first memory box"},
     {"Use uma CTE para guardar as ovelhas acordadas. A partir dela, mostre só seus nomes.",
      "Use a CTE to hold the awake sheep. From it, show only their names."},
     {"O SELECT depois do WITH pode ler a etapa nomeada como uma tabela.",
      "The SELECT after WITH can read the named step like a table."},
     {"Oito recupera da primeira caixa apenas quem ouviu o sino.",
      "Oito recovers only those who heard the bell from the first box."},
     "WITH turno AS (SELECT nome FROM ovelhas WHERE acordada) SELECT nome FROM turno;"},
    // N Pulso
    {Banco::rebanho, false,
     {"WITH / agregação",
      "WITH / aggregation"},
     {"Caixas numeradas",
      "Numbered boxes"},
     {"Use uma CTE para contar ovelhas por setor_id. Mostre a maior dessas contagens, incluindo o grupo sem setor.",
      "Use a CTE to count sheep by sector_id. Show the largest of these counts, including the unassigned group."},
     {"Conte no SELECT interno. O externo pode aplicar MAX à coluna de contagens.",
      "Count in the inner SELECT. The outer one can apply MAX to the count column."},
     {"Cobre coloca a caixa mais cheia ao alcance da mão.",
      "Cobre places the fullest box within reach."},
     "WITH grupos AS (SELECT COUNT(*) AS n FROM ovelhas GROUP BY setor_id) SELECT MAX(n) FROM grupos;"},
    // O Faísca
    {Banco::rebanho, true,
     {"ORDER BY / desempate",
      "ORDER BY / tie-break"},
     {"Fila única",
      "Single file"},
     {"Mostre nome e carga de todas as ovelhas por carga decrescente. Em empate, use o menor id primeiro.",
      "Show name and charge of every sheep by decreasing charge. Break ties with the smaller id first."},
     {"Uma segunda chave dá uma posição estável a cada crachá empatado.",
      "A second key gives each tied tag a stable position."},
     {"As ovelhas empatadas encontram suas marcas no chão.",
      "The tied sheep find their marks on the floor."},
     "SELECT nome, carga FROM ovelhas ORDER BY carga DESC, id;"},
    // O Pulso
    {Banco::rebanho, false,
     {"ROW_NUMBER / posição",
      "ROW_NUMBER / position"},
     {"Senha de chamada",
      "Queue ticket"},
     {"Mostre o nome de cada ovelha e sua posição na fila de maior carga primeiro, menor id em empate.",
      "Show each sheep's name and its position in a queue ordered by highest charge, then smallest id."},
     {"ROW_NUMBER() OVER (ORDER BY ...) numera sem juntar as linhas.",
      "ROW_NUMBER() OVER (ORDER BY ...) numbers rows without merging them."},
     {"A máquina imprime uma senha diferente para cada ovelha.",
      "The machine prints a different ticket for each sheep."},
     "SELECT nome, ROW_NUMBER() OVER (ORDER BY carga DESC, id) FROM ovelhas;"},
    // P Faísca
    {Banco::rebanho, false,
     {"WHERE / intervalo",
      "WHERE / range"},
     {"Janela do transmissor",
      "Transmitter window"},
     {"Liste os ids das ovelhas com carga entre 40 e 80, incluindo as duas pontas.",
      "List sheep ids with charge between 40 and 80, including both endpoints."},
     {"BETWEEN inclui os valores nas duas extremidades do intervalo.",
      "BETWEEN includes the values at both ends of the interval."},
     {"O transmissor reserva uma janela para as baterias intermediárias.",
      "The transmitter reserves a window for midrange batteries."},
     "SELECT id FROM ovelhas WHERE carga BETWEEN 40 AND 80;"},
    // P Pulso
    {Banco::indice, false,
     {"CREATE INDEX / chave",
      "CREATE INDEX / key"},
     {"O índice do setor",
      "Sector index"},
     {"Crie um índice B-tree simples, sem filtro, sobre setor na tabela pulsos. Use /checar.",
      "Create a single-column unfiltered B-tree index on sector in pulses. Use /check."},
     {"A coluna entre parênteses em CREATE INDEX é a chave de busca.",
      "The column in parentheses in CREATE INDEX is the search key."},
     {"Íris consegue abrir diretamente a gaveta do setor.",
      "Íris can open the sector drawer directly."},
     "CREATE INDEX busca_setor ON pulsos(setor);"},
    // Q Faísca
    {Banco::rebanho, false,
     {"LEFT JOIN / ausência",
      "LEFT JOIN / missing rows"},
     {"Postos à espera",
      "Waiting stations"},
     {"Liste somente os nomes dos setores sem nenhuma ovelha.",
      "List only the names of sectors without any sheep."},
     {"Depois do LEFT JOIN, teste a chave primária do lado das ovelhas com IS NULL.",
      "After the LEFT JOIN, test the sheep-side primary key with IS NULL."},
     {"Íris deixa uma lanterna em cada posto desocupado.",
      "Íris leaves a lantern at every empty station."},
     "SELECT s.nome FROM setores s LEFT JOIN ovelhas o ON o.setor_id=s.id WHERE o.id IS NULL;"},
    // Q Pulso
    {Banco::rebanho, false,
     {"OR / precedência",
      "OR / precedence"},
     {"Lucernas de reserva",
      "Reserve lamps"},
     {"Mostre os nomes das ovelhas sem sonho e com carga menor que 50 ou maior que 90. A ausência de sonho vale para ambas as faixas.",
      "Show names of sheep missing a dream with charge below 50 or above 90. The missing-dream condition applies to both ranges."},
     {"Coloque as faixas alternativas no mesmo par de parênteses.",
      "Put the alternative ranges in the same pair of parentheses."},
     {"As lucernas alcançam os dois extremos da escala.",
      "The lamps reach both ends of the scale."},
     "SELECT nome FROM ovelhas WHERE sonho IS NULL AND (carga < 50 OR carga > 90);"},
    // R Faísca
    {Banco::oficina, false,
     {"JOIN / SUM / bônus",
      "JOIN / SUM / bonus"},
     {"O pagamento da ronda",
      "Patrol pay"},
     {"Para cada fornecedor com peças, mostre seu nome e o pagamento total. Cada unidade rende a tarifa da categoria mais um bônus de 2 quando a saída é pelo menos 80 W.",
      "For each supplier with parts show its name and total pay. Each unit earns its category rate plus a bonus of 2 when output is at least 80 W."},
     {"Calcule a remuneração de cada lote com quantidade × (tarifa + bônus) antes de somar por fornecedor.",
      "Calculate each batch's pay as quantity times (rate plus bonus) before summing by supplier."},
     {"Os créditos da ronda chegam com o bônus de cada lote.",
      "Patrol credits arrive with every batch bonus accounted for."},
     "SELECT f.nome, SUM(p.quantidade * (c.tarifa + CASE WHEN p.saida_w >= 80 THEN 2 ELSE 0 END)) FROM pecas p JOIN categorias c ON c.id=p.categoria_id JOIN fornecedores f ON f.id=p.fornecedor_id GROUP BY f.id,f.nome;"},
    // R Pulso
    {Banco::rede, false,
     {"JOIN / dois saltos",
      "JOIN / two hops"},
     {"A segunda torre",
      "The second tower"},
     {"Partindo do farol, mostre cada destino alcançável em exatamente dois saltos uma única vez.",
      "Starting at the lighthouse, show each destination reachable in exactly two hops once."},
     {"O destino do primeiro enlace deve ser a origem do segundo.",
      "The first link's destination must be the second link's source."},
     {"A segunda torre devolve o sinal antes do amanhecer.",
      "The second tower returns the signal before dawn."},
     "SELECT DISTINCT b.destino FROM enlaces a JOIN enlaces b ON b.origem=a.destino WHERE a.origem='farol';"},
};
static_assert(std::size(praticas) == totalSalas * 2);

constexpr auto estruturaOficina = R"SQL(
CREATE TABLE fornecedores(id integer PRIMARY KEY, nome text NOT NULL);
CREATE TABLE categorias(id integer PRIMARY KEY, nome text NOT NULL, tarifa integer NOT NULL);
CREATE TABLE pecas(codigo text PRIMARY KEY, fornecedor_id integer REFERENCES fornecedores,
    categoria_id integer REFERENCES categorias, quantidade integer NOT NULL,
    entrada_w integer NOT NULL CHECK (entrada_w > 0), saida_w integer NOT NULL);
INSERT INTO fornecedores VALUES (1,'Lume'),(2,'Cobre');
INSERT INTO categorias VALUES (1,'RX',3),(2,'TX',5);
)SQL";

std::string lotes(std::uint32_t lote) {
    return std::string(estruturaOficina) +
        "INSERT INTO pecas VALUES ('RX001',1,1,2,120,80),('TX014',1,2,1,100,75),"
        "('RX025',2,1,4,150,110),('RX101',1,1," + std::to_string(1 + lote % 13) + ",90,60);";
}

std::string oficinaProcedural(std::uint32_t semente) {
    auto seed = lotes(semente) + "UPDATE pecas SET saida_w = saida_w + " + std::to_string(semente % 21) + ";";
    return idiomaAtual() == Idioma::ingles ? sqlEmIngles(seed) : seed;
}

void prepararDados(Missao& m, Banco banco) {
    switch (banco) {
        case Banco::rebanho:
            m.seed = dados::rebanho;
            m.seedAlternativo = std::string(dados::outroRebanho)
                + "UPDATE ovelhas SET carga=80 WHERE id=1; UPDATE ovelhas SET sonho=NULL WHERE id=3;";
            m.dados = "ovelhas(id, nome, setor_id, carga, sonho, acordada)\nsetores(id, nome)";
            break;
        case Banco::oficina:
            m.seed = lotes(1);
            m.seedAlternativo = lotes(8) + "UPDATE pecas SET fornecedor_id=2 WHERE codigo='RX001';"
                "UPDATE pecas SET categoria_id=2, saida_w=80 WHERE codigo='RX025';";
            m.dadosProprios = oficinaProcedural;
            m.dados = "pecas(codigo, fornecedor_id, categoria_id, quantidade, entrada_w, saida_w)\n"
                      "fornecedores(id, nome)\ncategorias(id, nome, tarifa)";
            break;
        case Banco::estoque:
            m.seed = "CREATE TABLE estoque(codigo text PRIMARY KEY, quantidade integer NOT NULL);"
                     "INSERT INTO estoque VALUES ('RX',3),('ZZ',9);";
            m.dados = "estoque(codigo, quantidade)";
            m.verificacao = "SELECT array_agg(codigo || ':' || quantidade ORDER BY codigo) = ARRAY['RX:5','TX:1','ZZ:9'] AS ok FROM estoque;";
            m.passos = {"INSERT"};
            m.termos = {"ON CONFLICT"};
            break;
        case Banco::painel:
            m.seed = dados::painel;
            m.dados = "painel(circuito, carga)";
            m.verificacao = "SELECT COUNT(*)=2 AND COUNT(*) FILTER (WHERE circuito='ponte' AND carga=20)=1 AND COUNT(*) FILTER (WHERE circuito='sino' AND carga=10)=1 AS ok FROM painel;";
            m.passos = {"BEGIN", "sino=99", "ROLLBACK"};
            m.passosEmOrdem = true;
            m.painel = PainelPedagogico::circuitos;
            break;
        case Banco::indice:
            m.seed = dados::pulsos;
            m.dados = "pulsos(id, setor, hora, origem, estado)";
            m.passos = {"CREATE INDEX"};
            m.verificacao = R"SQL(SELECT EXISTS (
                SELECT FROM pg_index i JOIN pg_class c ON c.oid=i.indexrelid
                JOIN pg_am a ON a.oid=c.relam
                WHERE i.indrelid='pulsos'::regclass AND a.amname='btree' AND i.indisvalid
                  AND i.indpred IS NULL AND i.indnatts=1 AND pg_get_indexdef(i.indexrelid,1,false)='setor') AS ok;)SQL";
            break;
        case Banco::rede:
            m.seed = dados::rede;
            m.seedAlternativo = dados::outraRede;
            m.dados = "enlaces(origem, destino)";
            break;
    }
    m.consulta = m.verificacao.empty();
}
}

Missao praticaDaSala(int sala, Grau grau, Idioma idioma) {
    const auto& pratica = praticas[2 * sala + (grau == Grau::pulso)];
    const auto& [banco, ordenada, tema, titulo, objetivo, dica, recompensa, exemplo] = pratica;
    constexpr std::array personagens{"Oito", "Duna", "Íris", "Cobre", "Nuvem", "Oito"};
    constexpr std::array<Par, totalDistritos> falas{{
        {"«A luz se apagou, mas o caderno ainda acende. Vamos ouvir quem está acordada no Pasto antes de tocar o sino.»",
         "“The lights went out, but the ledger still glows. Let's see who is awake in the Pasture before ringing the bell.”"},
        {"«Os trilhos da Estação ligam uma tabela à outra. Se a ponte casar as chaves certas, nenhuma ovelha se perde no caminho.»",
         "“The Station rails connect one table to the next. If the bridge matches the right keys, no sheep gets lost on the crossing.”"},
        {"«A Oficina mede cada bobina antes de soldar. Confira os números devagar e deixe a lã descansar entre os testes.»",
         "“The Workshop measures every coil before soldering. Check the numbers carefully and let the wool settle between tests.”"},
        {"«No Arquivo do Vigia cada etiqueta conta uma história. Vamos organizar as fichas antes que o carretel gire de novo.»",
         "“In the Guard's Archive every tag tells a story. Let's sort the cards before the tape reel spins again.”"},
        {"«Aqui no Subsolo da Hora o relógio repete os pulsos. Separe o que é eco e o que é registro de verdade.»",
         "“Down here in the Clock Basement the clock repeats its pulses. Separate what is an echo from what is a real record.”"},
        {"«Lá no alto do Farol todas as rotas se encontram. Uma consulta limpa acende o facho inteiro.»",
         "“Up in the Lighthouse every route meets. One clean query lights the whole beam.”"},
    }};
    const int distrito = sala / salasPorDistrito;
    Missao m{};
    m.personagem = personagens[distrito];
    m.tema = tema.pt;
    m.titulo = titulo.pt;
    m.fala = falas[distrito].pt;
    m.objetivo = objetivo.pt;
    m.dica = dica.pt;
    m.licao = dica.pt;
    m.recompensa = recompensa.pt;
    m.exemplo = exemplo;
    m.ordemImporta = ordenada;
    prepararDados(m, banco);
    if (sala == 13) m.termos = {"WITH"};
    if (idioma == Idioma::ingles) {
        traduzirMissao(m, {titulo.en, falas[distrito].en, dica.en, objetivo.en, dica.en, recompensa.en, {}, tema.en});
    }
    return m;
}
