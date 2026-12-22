#include "campanha/praticas_interno.hpp"
#include "campanha/dados.hpp"
#include "campanha/ingles/textos.hpp"

#include <algorithm>
#include <array>
#include <random>

namespace praticas_interno {
const std::array<Pratica, 18>& praticasInicio() {
    static constexpr std::array<Pratica, 18> lista{{
        // A Faísca
        {Banco::rebanho, false,
         {"SELECT *", "SELECT *"},
         {"O terminal de Oito", "Oito's terminal"},
         {"Leia todas as colunas de todas as ovelhas.",
          "Read every column of every sheep."},
         {"Em SQL, SELECT define o que será lido e FROM indica de qual tabela os registros vêm.",
          "In SQL, SELECT defines what to read and FROM names the table holding the records."},
         {"Para inspecionar a tabela inteira sem listar coluna por coluna, peça todas as colunas com o curinga * e aponte para a tabela do rebanho.",
          "To inspect the whole table without listing columns one by one, ask for all columns with * and point to the flock table."},
         {"Use a tabela ovelhas após FROM e selecione todas as colunas com *.",
          "Use the sheep table after FROM and select all columns with *."},
         {"SELECT * FROM ovelhas lê todas as linhas e todas as colunas cadastradas na tabela ovelhas, sem aplicar filtros nem ordenação.",
          "SELECT * FROM sheep reads every row and column stored in sheep without filtering or sorting."},
         {"A lâmpada do portão se acende! Oito abana a orelha e seis crachás brilham no pasto escuro.",
          "The gate lamp flickers on! Oito flicks her ear and six glowing tags light up across the dark pasture."},
         "SELECT * FROM ovelhas;"},

        // A Pulso
        {Banco::rebanho, false,
         {"SELECT coluna", "SELECT / projection"},
         {"Chamada no pasto", "Pasture roll call"},
         {"Mostre apenas os nomes das ovelhas, uma linha por ovelha.",
          "Show only the sheep names, one row per sheep."},
         {"Projeção é escolher exatamente quais colunas aparecem no resultado, evitando trazer dados desnecessários.",
          "Projection means picking only the columns you need in the output instead of returning everything."},
         {"Em vez de pedir todas as colunas com *, informe somente o atributo que identifica o nome de cada animal.",
          "Instead of requesting every column with *, specify only the attribute holding each animal's name."},
         {"Projete a coluna nome a partir da tabela ovelhas.",
          "Project the name column from the sheep table."},
         {"SELECT nome FROM ovelhas projeta apenas a coluna nome mantendo todas as linhas da tabela original.",
          "SELECT name FROM sheep projects only the name column while keeping every row from the table."},
         {"Uma orelha se levanta a cada nome na chamada.",
          "An ear perks up at every name on the roll."},
         "SELECT nome FROM ovelhas;"},

        // B Faísca (Beecrowd 2603 — filtragem simples com limite inclusivo)
        {Banco::rebanho, false,
         {"WHERE", "WHERE"},
         {"Passe da ponte", "Bridge pass"},
         {"Mostre nome e carga de todas as ovelhas com pelo menos 80 de carga.",
          "Show name and charge for every sheep with at least 80 charge."},
         {"A cláusula WHERE avalia uma condição linha por linha e mantém somente as linhas em que ela é verdadeira.",
          "The WHERE clause evaluates a condition row by row and keeps only rows where it is true."},
         {"Projete as duas colunas pedidas e teste o limite de forma inclusiva: quem tem exatamente 80 também entra.",
          "Project the two requested columns and test the boundary inclusively: a sheep with exactly 80 also qualifies."},
         {"Leia nome e carga de ovelhas com WHERE carga >= 80.",
          "Read name and charge from sheep with WHERE charge >= 80."},
         {"WHERE carga >= 80 inclui o valor de fronteira 80 e descarta qualquer carga menor (como 79).",
          "WHERE charge >= 80 includes the exact boundary 80 and drops any lower charge (such as 79)."},
         {"Oito entrega um passe a cada bateria pronta.",
          "Oito hands a pass to every charged battery."},
         "SELECT nome, carga FROM ovelhas WHERE carga >= 80;"},

        // B Pulso (Beecrowd 2743 — LENGTH + ORDER BY com desempate)
        {Banco::rebanho, true,
         {"ORDER BY / LENGTH", "ORDER BY / LENGTH"},
         {"O tear de nomes", "The name loom"},
         {"Liste os nomes do mais curto ao mais longo. Para comprimentos iguais, use ordem alfabética.",
          "List names from shortest to longest. Break ties alphabetically."},
         {"ORDER BY organiza o resultado final e aceita expressões calculadas, além de múltiplas chaves de desempate separadas por vírgula.",
          "ORDER BY sorts the final result and accepts computed expressions as well as comma-separated tie-breaker keys."},
         {"Primeiro ordene pelo número de caracteres de cada nome; em seguida, inclua o próprio nome como segundo critério para resolver empates.",
          "First sort by each name's character count; then add the name itself as the second key to break ties."},
         {"Em ovelhas, projete nome e use ORDER BY LENGTH(nome), nome.",
          "From sheep, project name and use ORDER BY LENGTH(name), name."},
         {"LENGTH(nome) mede o comprimento do texto; quando dois nomes têm o mesmo tamanho, o segundo critério (nome) decide a ordem alfabética.",
          "LENGTH(name) measures text length; whenever two names tie in length, the second key (name) orders them alphabetically."},
         {"As etiquetas curtas cabem na primeira fileira do tear.",
          "The short labels fit in the first row of the loom."},
         "SELECT nome FROM ovelhas ORDER BY LENGTH(nome), nome;"},

        // C Faísca
        {Banco::rebanho, false,
         {"IS NULL", "IS NULL"},
         {"Crachás em branco", "Blank tags"},
         {"Liste os nomes das ovelhas cujo sonho está ausente.",
          "List the names of sheep whose dream is missing."},
         {"NULL representa ausência de valor — não é texto vazio nem espaço. Comparar com = NULL resulta em desconhecido, nunca em verdadeiro.",
          "NULL represents a missing value—not an empty string or spaces. Comparing with = NULL yields unknown, never true."},
         {"Filtre apenas as linhas em que o campo de sonho não possui valor registrado, sem confundir com strings vazias.",
          "Filter only rows where the dream field has no recorded value, without confusing it with empty strings."},
         {"Selecione nome de ovelhas usando WHERE sonho IS NULL.",
          "Select name from sheep using WHERE dream IS NULL."},
         {"IS NULL testa diretamente a ausência de valor, preservando a diferença entre NULL, '' e espaços em branco.",
          "IS NULL directly tests for a missing value, preserving the distinction between NULL, '' and whitespace."},
         {"Nuvem reserva uma página para cada sonho que falta.",
          "Nuvem sets aside a page for each missing dream."},
         "SELECT nome FROM ovelhas WHERE sonho IS NULL;"},

        // C Pulso (Beecrowd 2741 — concatenação + filtro + COALESCE)
        {Banco::rebanho, false,
         {"COALESCE / concatenação", "COALESCE / concatenation"},
         {"Bilhetes ao despertar", "Wake-up notes"},
         {"Para cada ovelha acordada, mostre uma mensagem com nome, um espaço e o sonho. Use '?' quando o sonho estiver ausente.",
          "For every awake sheep, show one message with its name, a space and its dream. Use '?' for a missing dream."},
         {"Concatenar qualquer texto com NULL produz NULL inteiro. COALESCE substitui um valor ausente por um padrão antes da junção.",
          "Concatenating any string with NULL yields NULL for the whole expression. COALESCE supplies a fallback before joining text."},
         {"Primeiro filtre quem está acordada; na projeção, envolva o sonho com COALESCE antes de juntá-lo ao nome separado por um espaço.",
          "First filter for awake sheep; in the projection, wrap dream in COALESCE before concatenating it to name with a space."},
         {"Use nome || ' ' || COALESCE(sonho, '?') em ovelhas com WHERE acordada.",
          "Use name || ' ' || COALESCE(dream, '?') from sheep with WHERE awake."},
         {"WHERE acordada restringe o conjunto às ovelhas despertas, e COALESCE(sonho, '?') impede que o operador || anule a mensagem inteira.",
          "WHERE awake limits the rows to awake sheep, and COALESCE(dream, '?') prevents || from turning the whole message into NULL."},
         {"Os bilhetes de Nuvem chegam com a assinatura legível.",
          "Nuvem's notes arrive with legible signatures."},
         "SELECT nome || ' ' || COALESCE(sonho, '?') FROM ovelhas WHERE acordada;"},

        // D Faísca (Beecrowd 2617 — JOIN com filtro por fornecedor)
        {Banco::oficina, false,
         {"JOIN / fornecedor", "JOIN / supplier"},
         {"Caixas da fundição", "Foundry boxes"},
         {"Liste os códigos das peças do fornecedor Lume.",
          "List the part codes supplied by Lume."},
         {"Chaves estrangeiras guardam apenas o identificador numérico; para filtrar pelo nome da entidade relacionada, é preciso ligar as duas tabelas via JOIN.",
          "Foreign keys store only a numeric identifier; to filter by the related entity's name, connect both tables with a JOIN."},
         {"Não confie no id visível do fornecedor, pois ele pode mudar em outros conjuntos. Relacione cada peça ao seu fornecedor e filtre pelo nome 'Lume'.",
          "Do not rely on the supplier's visible id, as it can change across datasets. Match each part to its supplier and filter by name 'Lume'."},
         {"Junte pecas p com fornecedores f em f.id = p.fornecedor_id, filtre WHERE f.nome = 'Lume' e projete p.codigo.",
          "Join parts p with suppliers f on f.id = p.supplier_id, filter WHERE f.name = 'Lume' and project p.code."},
         {"O INNER JOIN liga p.fornecedor_id a f.id de forma independente dos números de id, garantindo que apenas peças da Lume sejam retornadas.",
          "INNER JOIN links p.supplier_id to f.id independently of numeric IDs, ensuring only Lume's parts are returned."},
         {"Íris carimba as caixas que chegaram da Lume.",
          "Íris stamps the boxes that came from Lume."},
         "SELECT p.codigo FROM pecas p JOIN fornecedores f ON f.id=p.fornecedor_id WHERE f.nome='Lume';"},

        // D Pulso (Beecrowd 2611 — JOIN com filtro por categoria)
        {Banco::oficina, false,
         {"JOIN / categoria", "JOIN / category"},
         {"Sinos e bobinas", "Bells and coils"},
         {"Liste os códigos das peças cuja categoria se chama RX.",
          "List the part codes whose category is named RX."},
         {"Assim como fornecedores, categorias ficam em uma tabela própria ligada por chave estrangeira; o nome da categoria só existe nessa tabela.",
          "Just like suppliers, categories live in their own table linked by a foreign key; the category name only exists there."},
         {"Conecte cada peça à sua linha correspondente na tabela de categorias pela chave de relacionamento e filtre pelo nome 'RX'.",
          "Link each part to its matching row in the categories table via the foreign key and filter by the name 'RX'."},
         {"Use pecas p JOIN categorias c ON c.id = p.categoria_id com WHERE c.nome = 'RX' e retorne p.codigo.",
          "Use parts p JOIN categories c ON c.id = p.category_id with WHERE c.name = 'RX' and return p.code."},
         {"O JOIN resolve p.categoria_id para o nome real em categorias, funcionando mesmo quando o id numérico de RX muda.",
          "The JOIN resolves p.category_id to the real name in categories, working even when RX's numeric id changes."},
         {"A prateleira RX ganha etiquetas próprias.",
          "The RX shelf gets its own labels."},
         "SELECT p.codigo FROM pecas p JOIN categorias c ON c.id=p.categoria_id WHERE c.nome='RX';"},

        // E Faísca (Beecrowd 2618 — múltiplos JOINs + dois filtros)
        {Banco::oficina, false,
         {"JOIN / dois filtros", "JOIN / two filters"},
         {"Uma caixa para a antena", "A box for the antenna"},
         {"Mostre os códigos de peças RX fornecidas pela Lume.",
          "Show codes for RX parts supplied by Lume."},
         {"Uma mesma consulta pode encadear vários JOINs a partir de uma tabela central para cruzar atributos de múltiplas tabelas relacionadas.",
          "A single query can chain multiple JOINs from a central table to combine attributes from several related tables."},
         {"Parta da tabela de peças, conecte primeiro a tabela de categorias e depois a de fornecedores, e só então combine os dois filtros com AND.",
          "Start from parts, connect categories and suppliers via their respective keys, and then combine both name filters with AND."},
         {"Faça JOIN de pecas p com categorias c (c.id = p.categoria_id) e fornecedores f (f.id = p.fornecedor_id), filtrando c.nome = 'RX' AND f.nome = 'Lume'.",
          "JOIN parts p with categories c (c.id = p.category_id) and suppliers f (f.id = p.supplier_id), filtering c.name = 'RX' AND f.name = 'Lume'."},
         {"Os dois JOINs resolvem tanto a categoria quanto o fornecedor pelos nomes reais; AND exige que ambas as condições sejam satisfeitas na mesma peça.",
          "Both JOINs resolve category and supplier by their real names; AND requires both conditions to hold for the same part."},
         {"A antena recebe exatamente as caixas que pediu.",
          "The antenna receives exactly the boxes it requested."},
         "SELECT p.codigo FROM pecas p JOIN categorias c ON c.id=p.categoria_id JOIN fornecedores f ON f.id=p.fornecedor_id WHERE c.nome='RX' AND f.nome='Lume';"},

        // E Pulso (LEFT JOIN preservando setores vazios)
        {Banco::rebanho, false,
         {"LEFT JOIN", "LEFT JOIN"},
         {"Setores silenciosos", "Silent sectors"},
         {"Liste cada setor e os nomes das ovelhas nele, inclusive setores vazios com nome de ovelha NULL.",
          "List each sector name and its sheep names, including empty sectors with a NULL sheep name."},
         {"Diferente do INNER JOIN, o LEFT JOIN preserva todas as linhas da tabela à esquerda mesmo quando não há correspondência à direita.",
          "Unlike INNER JOIN, LEFT JOIN keeps every row from the left table even when there is no match on the right."},
         {"Coloque a tabela que não pode perder linhas à esquerda do LEFT JOIN; setores sem ovelhas aparecerão automaticamente com NULL no lado direito.",
          "Place the table that must keep all rows on the left of LEFT JOIN; empty sectors will automatically show NULL on the right."},
         {"Comece por setores s LEFT JOIN ovelhas o ON o.setor_id = s.id e projete s.nome, o.nome.",
          "Start with sectors s LEFT JOIN sheep o ON o.sector_id = s.id and project s.name, o.name."},
         {"Como setores está à esquerda do LEFT JOIN, setores desocupados permanecem no resultado com o.nome igual a NULL.",
          "Because sectors is on the left side of LEFT JOIN, unoccupied sectors stay in the output with o.name as NULL."},
         {"O mapa passa a mostrar até os currais vazios.",
          "Even the empty pens now appear on the map."},
         "SELECT s.nome, o.nome FROM setores s LEFT JOIN ovelhas o ON o.setor_id=s.id;"},

        // F Faísca (GROUP BY / granularidade incluindo NULL)
        {Banco::rebanho, false,
         {"COUNT / granularidade", "COUNT / granularity"},
         {"Quantas vozes por setor", "Voices per sector"},
         {"Para cada setor_id presente em ovelhas, incluindo NULL, mostre setor_id e a quantidade de ovelhas.",
          "For every sector_id in sheep, including NULL, show sector_id and the sheep count."},
         {"GROUP BY define a granularidade da resposta: cada linha de saída representa um grupo único. Pergunte-se: cada linha deve representar um setor ou uma ovelha?",
          "GROUP BY defines the output granularity: each output row represents one unique group. Ask yourself: should each row represent one sector or one sheep?"},
         {"Agrupe somente pela coluna do setor (sem incluir id da ovelha) e use COUNT(*) para contar também as linhas cujo setor_id é NULL.",
          "Group solely by the sector column (never adding the sheep id) and use COUNT(*) so rows with NULL sector_id are counted too."},
         {"Em ovelhas, selecione setor_id, COUNT(*) com GROUP BY setor_id.",
          "From sheep, select sector_id, COUNT(*) with GROUP BY sector_id."},
         {"GROUP BY setor_id reúne NULL em um grupo próprio e COUNT(*) conta cada linha desse grupo, ao contrário de COUNT(setor_id) que retornaria 0 para NULL.",
          "GROUP BY sector_id places NULL in its own group and COUNT(*) counts every row in it, unlike COUNT(sector_id) which returns 0 for NULL."},
         {"Oito desenha um traço por setor na fita do rádio. As ovelhas respondem em coro, setor por setor.",
          "Oito draws one mark per sector on the radio tape. The sheep answer in chorus, sector by sector."},
         "SELECT setor_id, COUNT(*) FROM ovelhas GROUP BY setor_id;"},

        // F Pulso (HAVING / COUNT incluindo grupo NULL)
        {Banco::rebanho, false,
         {"HAVING / COUNT", "HAVING / COUNT"},
         {"Coros na estação", "Station choirs"},
         {"Mostre setor_id e a contagem somente dos grupos de duas ou mais ovelhas. Inclua o grupo NULL se ele alcançar duas.",
          "Show sector_id and the count only for groups of at least two sheep. Include the NULL group if it reaches two."},
         {"WHERE filtra linhas individuais antes do agrupamento; HAVING filtra grupos inteiros depois que as agregações como COUNT(*) já foram calculadas.",
          "WHERE filters individual rows before grouping; HAVING filters whole groups after aggregates like COUNT(*) have been computed."},
         {"Agrupe por setor_id sem descartar NULL no WHERE, conte todas as linhas com COUNT(*) e aplique a condição de tamanho mínimo no HAVING.",
          "Group by sector_id without dropping NULL in WHERE, count all rows with COUNT(*), and apply the minimum-size filter in HAVING."},
         {"Use SELECT setor_id, COUNT(*) FROM ovelhas GROUP BY setor_id HAVING COUNT(*) >= 2.",
          "Use SELECT sector_id, COUNT(*) FROM sheep GROUP BY sector_id HAVING COUNT(*) >= 2."},
         {"HAVING COUNT(*) >= 2 mantém todos os grupos com duas ou mais ovelhas, inclusive o grupo sem setor quando há pelo menos duas linhas com setor_id NULL.",
          "HAVING COUNT(*) >= 2 keeps every group with two or more sheep, including the NULL group whenever at least two rows have NULL sector_id."},
         {"Os coros com duas vozes ou mais ensaiam juntos.",
          "Choirs with two or more voices rehearse together."},
         "SELECT setor_id, COUNT(*) FROM ovelhas GROUP BY setor_id HAVING COUNT(*) >= 2;"},

        // G Faísca (Beecrowd 2610 — AVG + ROUND)
        {Banco::rebanho, false,
         {"AVG / ROUND", "AVG / ROUND"},
         {"A régua do carregador", "Charger gauge"},
         {"Mostre a carga média de todo o rebanho arredondada a duas casas decimais.",
          "Show the flock's average charge rounded to two decimal places."},
         {"Funções agregadas sem GROUP BY resumem a tabela inteira em uma única linha; AVG calcula a média e ROUND arredonda um valor numeric.",
          "Aggregate functions without GROUP BY summarize the entire table into one row; AVG computes the mean and ROUND rounds a numeric value."},
         {"Calcule a média da coluna de carga sobre todo o rebanho e passe esse resultado para ROUND com 2 casas decimais.",
          "Compute the mean of the charge column across the entire flock and pass that result to ROUND with 2 decimal places."},
         {"Em ovelhas, projete ROUND(AVG(carga), 2).",
          "From sheep, project ROUND(AVG(charge), 2)."},
         {"No PostgreSQL, AVG sobre integer já retorna numeric, permitindo arredondar diretamente para 2 casas decimais com ROUND(..., 2).",
          "In PostgreSQL, AVG over integer already returns numeric, so ROUND(..., 2) rounds directly to 2 decimal places."},
         {"Íris marca a média no mostrador de cobre.",
          "Íris marks the mean on the copper gauge."},
         "SELECT ROUND(AVG(carga), 2) FROM ovelhas;"},

        // G Pulso (Beecrowd 2745 — porcentagem + divisão decimal + ROUND)
        {Banco::oficina, false,
         {"Porcentagem / ROUND", "Percentage / ROUND"},
         {"Perda no enrolamento", "Winding loss"},
         {"Para cada peça mostre o código e a perda percentual entre entrada e saída, arredondada a uma casa.",
          "For each part show its code and the percentage lost between input and output, rounded to one decimal."},
         {"Dividir dois inteiros no PostgreSQL trunca a parte decimal. Multiplicar por um decimal como 100.0 (ou converter para numeric) preserva as frações.",
          "Dividing two integers in PostgreSQL truncates the fractional part. Multiplying by a decimal like 100.0 (or casting to numeric) preserves fractions."},
         {"Calcule a diferença (entrada menos saída), multiplique por 100.0 antes de dividir pela entrada original e arredonde para 1 casa decimal.",
          "Compute the difference (input minus output), multiply by 100.0 before dividing by the original input, and round to 1 decimal place."},
         {"Em pecas, selecione codigo e ROUND(100.0 * (entrada_w - saida_w) / entrada_w, 1).",
          "From parts, select code and ROUND(100.0 * (input_w - output_w) / input_w, 1)."},
         {"O literal 100.0 promove a expressão para numeric antes da divisão por entrada_w, evitando o truncamento inteiro e gerando a porcentagem exata.",
          "The literal 100.0 promotes the expression to numeric before dividing by input_w, avoiding integer truncation and yielding the exact percentage."},
         {"A peça de maior perda ganha uma fita para revisão. Agora que você já leu e mediu a tabela pecas (que protege entrada_w com CHECK > 0), na Vigília você vai criar a estrutura de baias com CREATE TABLE e validar com /checar.",
          "The part with the greatest loss gets a service ribbon. Now that you have read and measured parts (which guards input_w with CHECK > 0), in Vigil you will create the pens table with CREATE TABLE and verify with /check."},
         "SELECT codigo, ROUND(100.0 * (entrada_w-saida_w)/entrada_w,1) FROM pecas;"},

        // H Faísca (Beecrowd 2609 — SUM + GROUP BY por categoria)
        {Banco::oficina, false,
         {"SUM / categorias", "SUM / categories"},
         {"Peso das prateleiras", "Shelf weights"},
         {"Para cada categoria com peças, mostre o nome e a soma das quantidades em estoque.",
          "For each category containing parts show its name and the sum of stock quantities."},
         {"Quando combinamos JOIN e GROUP BY, cada linha do resultado deve corresponder à unidade do agrupamento (aqui, uma categoria), nunca a uma peça individual.",
          "When combining JOIN and GROUP BY, each output row must correspond to the grouping unit (here, one category), never an individual part."},
         {"Ligue categorias a pecas com INNER JOIN (deixando de fora categorias vazias), agrupe pela categoria e some as quantidades.",
          "Join categories to parts with INNER JOIN (excluding empty categories), group by category, and sum the quantities."},
         {"Junte categorias c e pecas p em p.categoria_id = c.id, agrupe por c.id, c.nome e projete c.nome, SUM(p.quantidade).",
          "Join categories c and parts p on p.category_id = c.id, group by c.id, c.name, and project c.name, SUM(p.quantity)."},
         {"O INNER JOIN descarta categorias sem peças e GROUP BY c.id, c.nome garante uma linha por categoria com o total correto de unidades.",
          "INNER JOIN drops categories without parts and GROUP BY c.id, c.name guarantees one row per category with the exact unit total."},
         {"O livro de estoque passa a fechar por prateleira.",
          "The stock ledger now balances shelf by shelf."},
         "SELECT c.nome, SUM(p.quantidade) FROM categorias c JOIN pecas p ON p.categoria_id=c.id GROUP BY c.id, c.nome;"},

        // H Pulso (Beecrowd 2738 — média ponderada)
        {Banco::oficina, false,
         {"Média ponderada", "Weighted average"},
         {"Estabilidade dos lotes", "Batch stability"},
         {"Mostre a média de saida_w ponderada pela quantidade de cada peça, arredondada a duas casas.",
          "Show the average output_w weighted by each part's quantity, rounded to two places."},
         {"Na média ponderada, cada valor contribui proporcionalmente ao seu peso: dividimos a soma de (valor × peso) pela soma dos pesos.",
          "In a weighted average, each value contributes proportionally to its weight: divide the sum of (value * weight) by the sum of weights."},
         {"Multiplique saida_w por quantidade dentro do primeiro SUM, converta para numeric para evitar divisão inteira, divida por SUM(quantidade) e arredonde.",
          "Multiply output_w by quantity inside the first SUM, cast to numeric to avoid integer division, divide by SUM(quantity), and round."},
         {"Em pecas, calcule ROUND(SUM(saida_w * quantidade)::numeric / SUM(quantidade), 2).",
          "From parts, compute ROUND(SUM(output_w * quantity)::numeric / SUM(quantity), 2)."},
         {"A conversão ::numeric impede que SUM(...)/SUM(...) faça divisão inteira, e ROUND(..., 2) formata a média ponderada com duas casas decimais.",
          "Casting with ::numeric prevents SUM(...)/SUM(...) from doing integer division, and ROUND(..., 2) formats the weighted mean to two decimals."},
         {"O ponteiro para de oscilar quando os lotes maiores entram na conta. Nas duas etapas anteriores você consultou relações por categoria_id; na Vigília você passa a impor essa integridade com ALTER TABLE, UNIQUE e FOREIGN KEY.",
          "The needle settles when the larger batches are counted. In the last two steps you queried links via category_id; in Vigil you enforce that integrity with ALTER TABLE, UNIQUE and FOREIGN KEY."},
         "SELECT ROUND(SUM(saida_w * quantidade)::numeric / SUM(quantidade), 2) FROM pecas;"},

        // I Faísca (DML / INSERT — preparação direta para I Vigília)
        {Banco::estoqueInsert, false,
         {"DML / INSERT", "DML / INSERT"},
         {"A primeira entrega no estoque", "First stock delivery"},
         {"Cadastre o código 'TX' com 2 unidades na tabela estoque, preservando os registros já guardados. Use /checar.",
          "Insert code 'TX' with 2 units into stock while preserving existing records. Use /check."},
         {"INSERT INTO acrescenta novas linhas a uma tabela existente sem apagar nem alterar o que já estava gravado.",
          "INSERT INTO adds new rows to an existing table without deleting or modifying what was already stored."},
         {"Informe a tabela de destino, liste as colunas entre parênteses e passe os valores correspondentes em VALUES na mesma ordem; depois rode /checar.",
          "Name the target table, list the columns in parentheses, supply the matching values in VALUES in the same order, then run /check."},
         {"Em estoque(codigo, quantidade), insira ('TX', 2) com INSERT INTO e confirme com /checar.",
          "In stock(code, quantity), insert ('TX', 2) with INSERT INTO and verify with /check."},
         {"INSERT INTO estoque(codigo, quantidade) VALUES ('TX', 2) cria a nova linha 'TX' mantendo 'RX' e 'ZZ' intocados.",
          "INSERT INTO stock(code, quantity) VALUES ('TX', 2) creates the new 'TX' row while keeping 'RX' and 'ZZ' untouched."},
         {"Íris anota a nova caixa no livro sem riscar nenhuma linha antiga.",
          "Íris logs the new box without crossing out any older entry."},
         "INSERT INTO estoque(codigo, quantidade) VALUES ('TX', 2);"},

        // I Pulso (DML / UPDATE e DELETE — preparação direta para I Vigília)
        {Banco::estoqueUpdateDelete, false,
         {"DML / UPDATE / DELETE", "DML / UPDATE / DELETE"},
         {"Acerto de prateleira", "Shelf reconciliation"},
         {"Em estoque, atualize 'RX' para 5 unidades e remova o item 'ZZ'. Preserve 'TX'. Use /checar.",
          "In stock, update 'RX' to 5 units and remove item 'ZZ'. Preserve 'TX'. Use /check."},
         {"UPDATE modifica linhas existentes e DELETE remove linhas inteiras. Em ambos, WHERE limita exatamente quais registros serão afetados.",
          "UPDATE modifies existing rows and DELETE removes whole rows. In both, WHERE restricts exactly which records are affected."},
         {"Use um comando UPDATE com WHERE para ajustar 'RX' e um comando DELETE com WHERE para apagar apenas 'ZZ', mantendo 'TX' intacto.",
          "Run an UPDATE with WHERE to adjust 'RX' and a DELETE with WHERE to remove only 'ZZ', leaving 'TX' intact."},
         {"Altere quantidade = 5 onde codigo = 'RX' e apague onde codigo = 'ZZ' na tabela estoque; depois use /checar.",
          "Set quantity = 5 where code = 'RX' and delete where code = 'ZZ' in stock; then run /check."},
         {"Separar UPDATE e DELETE com condições WHERE precisas garante que 'TX' nunca seja alterado ou removido por acidente.",
          "Using separate UPDATE and DELETE statements with precise WHERE clauses ensures 'TX' is never modified or removed by accident."},
         {"A prateleira da Oficina fecha a contagem antes do turno começar.",
          "The Workshop shelf balances cleanly before the shift starts."},
         "UPDATE estoque SET quantidade = 5 WHERE codigo = 'RX';\nDELETE FROM estoque WHERE codigo = 'ZZ';"},
    }};
    return lista;
}
}

namespace {
using namespace praticas_interno;

std::string rebanhoAlternativo() {
    // Conjunto adversarial: IDs não sequenciais, setor vazio (21), limites exatos (39, 40, 49, 50,
    // 79, 80, 81, 90, 99), múltiplos NULL em setor_id (4 linhas, sendo o maior grupo e com 2 acordadas),
    // empates em carga (94 em id=6 'Sal' e id=8 'Bela') e em comprimento de nome, strings '' e '   '.
    return R"SQL(
CREATE TABLE setores(id integer PRIMARY KEY, nome text NOT NULL);
INSERT INTO setores VALUES (10,'Torre'),(12,'Jardim'),(17,'Garagem'),(21,'Doca'),(29,'Farolito');
CREATE TABLE ovelhas (
    id integer PRIMARY KEY, nome text NOT NULL, setor_id integer REFERENCES setores,
    carga integer NOT NULL, sonho text, acordada boolean NOT NULL
);
INSERT INTO ovelhas VALUES
    (1,'Fio',10,78,NULL,true),
    (2,'Iris',12,80,'lua',true),
    (3,'Neon',10,99,NULL,true),
    (4,'Eco',17,40,NULL,false),
    (5,'Renda',12,39,'noite',false),
    (6,'Sal',NULL,94,'duna',true),
    (7,'Vaga',10,81,'',true),
    (8,'Bela',12,94,'   ',true),
    (9,'Garoa',NULL,49,NULL,true),
    (10,'Bruma',NULL,50,NULL,false),
    (11,'Cora',NULL,90,NULL,false),
    (12,'Tino',17,79,'sino',true),
    (13,'Pingo',29,71,'vento',true);
)SQL";
}

constexpr auto estruturaOficina = R"SQL(
CREATE TABLE fornecedores(id integer PRIMARY KEY, nome text NOT NULL);
CREATE TABLE categorias(id integer PRIMARY KEY, nome text NOT NULL, tarifa integer NOT NULL);
CREATE TABLE pecas(codigo text PRIMARY KEY, fornecedor_id integer REFERENCES fornecedores,
    categoria_id integer REFERENCES categorias, quantidade integer NOT NULL,
    entrada_w integer NOT NULL CHECK (entrada_w > 0), saida_w integer NOT NULL);
)SQL";

std::string oficinaPrincipal() {
    return std::string(estruturaOficina)
        + "INSERT INTO fornecedores VALUES (1,'Lume'),(2,'Cobre'),(3,'Brisa');"
          "INSERT INTO categorias VALUES (1,'RX',3),(2,'TX',5),(3,'AUX',4);"
          "INSERT INTO pecas VALUES ('RX001',1,1,2,120,80),('TX014',1,2,1,100,75),"
          "('RX025',2,1,4,150,110),('RX101',1,1,2,90,60),('AX040',3,3,3,110,79);";
}

std::string oficinaAlternativa() {
    // IDs embaralhados e não sequenciais: fornecedor_id=1 é Brisa (não Lume!), categoria_id=1 é TX (não RX!).
    // Quebra a correlação entre prefixo do código e categoria: RX909/RX404 pertencem a TX, enquanto KP208X/MD412/LT305
    // pertencem a RX. Inclui fornecedor e categoria sem peças, fronteiras 79/80/81 em saida_w, divisão não exata e 6 chars.
    // Brisa também fornece RX, portanto excluir Cobre não seleciona apenas Lume.
    return std::string(estruturaOficina)
        + "INSERT INTO fornecedores VALUES (1,'Brisa'),(17,'Cobre'),(43,'Lume'),(59,'Norte');"
          "INSERT INTO categorias VALUES (1,'TX',6),(2,'AUX',3),(31,'RX',6),(44,'VAZIA',7);"
          "INSERT INTO pecas VALUES "
          "('KP208X',43,31,3,130,80),"
          "('MD412',43,31,2,115,92),"
          "('RX909',43,1,2,110,79),"
          "('LT305',17,31,5,150,111),"
          "('BR618',1,31,2,125,87),"
          "('AX077',1,2,4,90,81),"
          "('RX404',17,1,1,120,60);";
}

std::string oficinaProcedural(std::uint32_t semente) {
    std::mt19937 rng(semente);
    std::array<int, 4> fIds{
        static_cast<int>(10 + rng() % 19),
        static_cast<int>(31 + rng() % 19),
        static_cast<int>(53 + rng() % 19),
        static_cast<int>(77 + rng() % 19),
    };
    std::array<int, 4> cIds{
        static_cast<int>(11 + rng() % 17),
        static_cast<int>(29 + rng() % 17),
        static_cast<int>(49 + rng() % 17),
        static_cast<int>(71 + rng() % 17),
    };
    std::shuffle(fIds.begin(), fIds.end(), rng);
    std::shuffle(cIds.begin(), cIds.end(), rng);
    const int fBrisa = fIds[0], fLume = fIds[1], fCobre = fIds[2], fNorte = fIds[3];
    const int cTx = cIds[0], cRx = cIds[1], cAux = cIds[2], cVazia = cIds[3];
    const int q1 = 2 + static_cast<int>(rng() % 5);
    const int q2 = 1 + static_cast<int>(rng() % 4);
    const int q3 = 3 + static_cast<int>(rng() % 6);
    const int q4 = 2 + static_cast<int>(rng() % 5);
    const int q5 = 2 + static_cast<int>(rng() % 3);
    const int ent1 = 125 + static_cast<int>(rng() % 17);
    const int ent2 = 107 + static_cast<int>(rng() % 19);
    const int n1 = 200 + static_cast<int>(rng() % 300);
    const int n2 = 500 + static_cast<int>(rng() % 300);
    const int n3 = 100 + static_cast<int>(rng() % 300);
    const int n4 = 400 + static_cast<int>(rng() % 300);
    const int n5 = 700 + static_cast<int>(rng() % 200);
    // Lume fornece tanto RX quanto TX. A tarifa compartilhada não identifica a categoria.
    const auto tarifaRxTx = std::to_string(4 + rng() % 6);
    const auto tarifaAux = std::to_string(1 + rng() % 3);
    std::string sql = std::string(estruturaOficina)
        + "INSERT INTO fornecedores VALUES (" + std::to_string(fBrisa) + ",'Brisa'),("
        + std::to_string(fLume) + ",'Lume'),(" + std::to_string(fCobre) + ",'Cobre'),("
        + std::to_string(fNorte) + ",'Norte');"
        + "INSERT INTO categorias VALUES (" + std::to_string(cTx) + ",'TX'," + tarifaRxTx + "),("
        + std::to_string(cRx) + ",'RX'," + tarifaRxTx + "),("
        + std::to_string(cAux) + ",'AUX'," + tarifaAux + "),("
        + std::to_string(cVazia) + ",'VAZIA',7);"
        + "INSERT INTO pecas VALUES "
        + "('KP" + std::to_string(n1) + "X'," + std::to_string(fLume) + "," + std::to_string(cRx) + "," + std::to_string(q1) + "," + std::to_string(ent1) + ",80),"
        + "('MD" + std::to_string(n2) + "'," + std::to_string(fLume) + "," + std::to_string(cRx) + "," + std::to_string(q5) + ",115,92),"
        + "('RX" + std::to_string(n3) + "'," + std::to_string(fLume) + "," + std::to_string(cTx) + "," + std::to_string(q2) + "," + std::to_string(ent2) + ",79),"
        + "('LT" + std::to_string(n4) + "'," + std::to_string(fCobre) + "," + std::to_string(cRx) + "," + std::to_string(q3) + ",150,111),"
        + "('BR" + std::to_string(n2) + "'," + std::to_string(fBrisa) + "," + std::to_string(cRx) + ",2,125,87),"
        + "('AX" + std::to_string(n5) + "'," + std::to_string(fBrisa) + "," + std::to_string(cAux) + "," + std::to_string(q4) + ",95,81),"
        + "('RX" + std::to_string(n5 + 17) + "'," + std::to_string(fCobre) + "," + std::to_string(cTx) + ",1,120,60);";
    return idiomaAtual() == Idioma::ingles ? sqlEmIngles(sql) : sql;
}

void prepararEstoque(Missao& m, Banco banco) {
    m.dados = "estoque(codigo, quantidade)";
    if (banco == Banco::estoqueInsert) {
        m.seed = "CREATE TABLE estoque(codigo text PRIMARY KEY, quantidade integer NOT NULL);"
                 "INSERT INTO estoque VALUES ('RX',3),('ZZ',9);";
        m.verificacao = "SELECT EXISTS (SELECT FROM estoque WHERE codigo='TX' AND quantidade=2) "
                        "AS \"Cadastre TX com 2 unidades\", "
                        "EXISTS (SELECT FROM estoque WHERE codigo='RX' AND quantidade=3) "
                        "AND EXISTS (SELECT FROM estoque WHERE codigo='ZZ' AND quantidade=9) "
                        "AND (SELECT count(*) FROM estoque)=3 AS \"Preserve RX e ZZ no estoque\";";
        m.passos = {"INSERT"};
    } else if (banco == Banco::estoqueUpdateDelete) {
        m.seed = "CREATE TABLE estoque(codigo text PRIMARY KEY, quantidade integer NOT NULL);"
                 "INSERT INTO estoque VALUES ('RX',3),('TX',1),('ZZ',9);";
        m.verificacao = "SELECT EXISTS (SELECT FROM estoque WHERE codigo='RX' AND quantidade=5) "
                        "AS \"Atualize RX para 5 unidades\", "
                        "NOT EXISTS (SELECT FROM estoque WHERE codigo='ZZ') AS \"Remova ZZ do estoque\", "
                        "EXISTS (SELECT FROM estoque WHERE codigo='TX' AND quantidade=1) "
                        "AND (SELECT count(*) FROM estoque)=2 AS \"Preserve TX com 1 unidade\";";
        m.passos = {"UPDATE", "DELETE"};
    } else {
        m.seed = "CREATE TABLE estoque(codigo text PRIMARY KEY, quantidade integer NOT NULL);"
                 "INSERT INTO estoque VALUES ('RX',3),('ZZ',9);";
        m.verificacao = "SELECT EXISTS (SELECT FROM estoque WHERE codigo='RX' AND quantidade=3) "
                        "AS \"Mantenha RX com 3 unidades\", "
                        "EXISTS (SELECT FROM estoque WHERE codigo='TX' AND quantidade=1) "
                        "AS \"Cadastre TX com 1 unidade\", "
                        "EXISTS (SELECT FROM estoque WHERE codigo='ZZ' AND quantidade=9) "
                        "AND (SELECT count(*) FROM estoque)=3 AS \"Preserve ZZ no estoque\";";
        m.passos = {"INSERT"};
        m.termos = {"ON CONFLICT"};
    }
}

void prepararIndices(Missao& m, Banco banco) {
    m.seed = dados::pulsos;
    m.dados = "pulsos(id, setor, hora, origem, estado)";
    m.passos = {"CREATE INDEX"};
    if (banco == Banco::indiceSimples) {
        m.verificacao = R"SQL(SELECT EXISTS (
            SELECT FROM pg_index i JOIN pg_class c ON c.oid=i.indexrelid
            JOIN pg_am a ON a.oid=c.relam
            WHERE i.indrelid='pulsos'::regclass AND a.amname='btree' AND i.indisvalid
              AND i.indpred IS NULL AND i.indnatts=1 AND pg_get_indexdef(i.indexrelid,1,false)='setor')
            AS "Crie um índice B-tree simples em setor";)SQL";
    } else {
        m.verificacao = R"SQL(SELECT EXISTS (
            SELECT FROM pg_index i JOIN pg_class c ON c.oid=i.indexrelid
            JOIN pg_am a ON a.oid=c.relam
            WHERE i.indrelid='pulsos'::regclass AND a.amname='btree' AND i.indisvalid
              AND i.indnatts=1 AND pg_get_indexdef(i.indexrelid,1,false)='setor'
              AND pg_get_expr(i.indpred, i.indrelid) IN
                  ('(estado = ''pendente''::text)', '(''pendente''::text = estado)'))
            AS "Crie um índice B-tree parcial em setor onde estado = 'pendente'";)SQL";
    }
}

void prepararDados(Missao& m, Banco banco) {
    switch (banco) {
        case Banco::rebanho:
            m.seed = dados::rebanho;
            m.seedAlternativo = rebanhoAlternativo();
            m.dados = "ovelhas(id, nome, setor_id, carga, sonho, acordada)\nsetores(id, nome)";
            break;
        case Banco::oficina:
            m.seed = oficinaPrincipal();
            m.seedAlternativo = oficinaAlternativa();
            m.dadosProprios = oficinaProcedural;
            m.dados = "pecas(codigo, fornecedor_id, categoria_id, quantidade, entrada_w, saida_w)\n"
                      "fornecedores(id, nome)\ncategorias(id, nome, tarifa)";
            break;
        case Banco::estoqueInsert:
        case Banco::estoqueUpdateDelete:
        case Banco::estoqueOnConflict:
            prepararEstoque(m, banco);
            break;
        case Banco::ocorrenciasGrant:
            m.seed = "CREATE TABLE ocorrencias(id integer PRIMARY KEY, mensagem text NOT NULL);"
                     "INSERT INTO ocorrencias VALUES (1,'Oito conferiu os sensores antes do amanhecer.');";
            m.dados = "ocorrencias(id, mensagem)\nO papel vigia já existe e pode acessar o esquema.";
            m.perfil = PerfilLaboratorio::seguranca;
            m.passos = {"GRANT"};
            m.termos = {"GRANT"};
            m.verificacao = R"SQL(SELECT
                has_table_privilege('vigia','ocorrencias','SELECT') AS "Conceda SELECT a vigia",
                NOT has_table_privilege('vigia','ocorrencias','INSERT, UPDATE, DELETE, TRUNCATE')
                  AND NOT has_any_column_privilege('vigia','ocorrencias','INSERT, UPDATE')
                  AS "Mantenha a tabela sem privilégios de escrita",
                EXISTS (SELECT FROM ocorrencias WHERE id=1) AND (SELECT count(*) FROM ocorrencias)=1
                  AS "Preserve o registro de ocorrência";)SQL";
            break;
        case Banco::painel:
            m.seed = dados::painel;
            m.dados = "painel(circuito, carga)";
            m.verificacao = "SELECT COUNT(*)=2 AND COUNT(*) FILTER (WHERE circuito='ponte' AND carga=20)=1 "
                            "AND COUNT(*) FILTER (WHERE circuito='sino' AND carga=10)=1 AS \"Preserve os dois circuitos\" FROM painel;";
            m.passos = {"BEGIN", "sino=99", "ROLLBACK"};
            m.passosEmOrdem = true;
            m.painel = PainelPedagogico::circuitos;
            break;
        case Banco::indiceSimples:
        case Banco::indiceParcial:
            prepararIndices(m, banco);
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
    const int indice = 2 * sala + (grau == Grau::pulso);
    const auto& pratica = indice < 18 ? praticasInicio()[static_cast<std::size_t>(indice)]
                                      : praticasFinais()[static_cast<std::size_t>(indice - 18)];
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
    m.tema = pratica.tema.pt;
    m.titulo = pratica.titulo.pt;
    m.fala = falas[distrito].pt;
    m.licao = pratica.conceito.pt;
    m.objetivo = pratica.objetivo.pt;
    m.exemploDidatico = pratica.estrategia.pt;
    m.dica = pratica.estrutura.pt;
    m.explicacaoDoModelo = pratica.explicacao.pt;
    m.recompensa = pratica.recompensa.pt;
    m.exemplo = pratica.exemplo;
    m.ordemImporta = pratica.ordenada;
    prepararDados(m, pratica.banco);
    if (sala == 12 && grau == Grau::pulso) {
        // Garante média exata 73.0 igual à carga de Pingo (id=13), barrando >= AVG e carga > 69.
        m.seedAlternativo += "UPDATE ovelhas SET carga = 73 WHERE id = 13;"
                             "INSERT INTO ovelhas VALUES (14,'Lino',29,76,'nevoa',true);";
    }
    if (sala == 13) {
        m.termos = {"WITH"};
    }
    if (idioma == Idioma::ingles) {
        traduzirMissao(m, {pratica.titulo.en, falas[distrito].en, pratica.conceito.en, pratica.objetivo.en,
                           pratica.estrutura.en, pratica.recompensa.en, {}, pratica.tema.en,
                           pratica.estrategia.en, pratica.explicacao.en});
    }
    return m;
}
