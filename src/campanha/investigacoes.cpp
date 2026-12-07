#include "campanha/conteudo.hpp"
#include "campanha/dados.hpp"
#include "campanha/roteiro.hpp"
#include "i18n/identificadores.hpp"

#include <algorithm>
#include <deque>
#include <utility>

namespace {
using encontro::Frase;

constexpr AliasSql aliases[] = {
    {"autorizacoes", "authorizations"}, {"aprovada", "approved"}, {"confirmada", "confirmed"},
    {"credenciais", "credentials"}, {"credencial_id", "credential_id"}, {"depoimentos", "statements"},
    {"entrada", "is_entry"}, {"entradas", "entries"}, {"fim", "ends_at"}, {"horario", "recorded_at"}, {"inicio", "starts_at"},
    {"ocorrencia_id", "incident_id"}, {"ordem", "position"}, {"passagens", "passages"}, {"relatos", "ranked"},
    {"retratado", "retracted"}, {"testemunha", "witness"},
    {"valida_ate", "valid_until"}, {"valida_desde", "valid_from"}
};

constexpr std::string_view dossie = R"SQL(
CREATE TABLE credenciais (
    id integer PRIMARY KEY, ovelha_id integer NOT NULL REFERENCES ovelhas,
    codigo text UNIQUE NOT NULL, valida_desde timestamp NOT NULL, valida_ate timestamp NOT NULL
);
CREATE TABLE ocorrencias (
    id integer PRIMARY KEY, setor_id integer NOT NULL REFERENCES setores,
    codigo text UNIQUE NOT NULL, inicio timestamp NOT NULL, fim timestamp NOT NULL, confirmada boolean NOT NULL
);
CREATE TABLE passagens (
    id integer PRIMARY KEY, credencial_id integer NOT NULL REFERENCES credenciais,
    setor_id integer NOT NULL REFERENCES setores, horario timestamp NOT NULL, entrada boolean NOT NULL
);
CREATE TABLE depoimentos (
    id integer PRIMARY KEY, ocorrencia_id integer NOT NULL REFERENCES ocorrencias,
    ovelha_id integer NOT NULL REFERENCES ovelhas, horario timestamptz NOT NULL, retratado boolean NOT NULL
);
CREATE TABLE autorizacoes (
    id integer PRIMARY KEY, credencial_id integer NOT NULL REFERENCES credenciais,
    setor_id integer NOT NULL REFERENCES setores, inicio timestamp NOT NULL, fim timestamp NOT NULL, aprovada boolean NOT NULL
);

-- Os dossiês fixos usam números em sequência. No procedural, o módulo primo 23
-- muda a ordem das chaves sem repetir identificadores na mesma tabela.
CREATE VIEW chaves_dossie AS
SELECT perfil, DATE '2142-05-18' + perfil%11 AS dia, ARRAY(
           SELECT 100 + perfil * 100 + CASE WHEN perfil<2 THEN n
               ELSE 1 + ((n-1)*(1+perfil/23%22)+perfil)%23 END
           FROM generate_series(1,13) AS s(n) ORDER BY n
       ) AS chaves,
       ARRAY(SELECT id FROM ovelhas ORDER BY id) AS membros,
       ARRAY(SELECT id FROM setores ORDER BY id) AS locais
FROM (SELECT current_setting('case_data.profile')::integer AS perfil) AS p;

INSERT INTO credenciais
SELECT chaves[n], membros[1+(n-1+perfil)%cardinality(membros)], 'CR-' || chaves[n],
       dia + CASE WHEN n=6 THEN time '04:06' ELSE time '03:00' END,
       dia + CASE WHEN n=4 THEN time '04:00' ELSE time '22:00' END
FROM chaves_dossie CROSS JOIN generate_series(1,6) AS s(n);

INSERT INTO ocorrencias
SELECT chaves[n], locais[local], 'OC-' || chaves[n], dia + de, dia + ate, confirmada
FROM chaves_dossie CROSS JOIN (VALUES
 (1,1,time '04:00',time '04:10',true), (2,2,time '04:20',time '04:30',true),
 (3,3,time '04:00',time '04:10',false), (4,1,time '21:00',time '21:10',true)
) AS v(n,local,de,ate,confirmada);

-- Os registros limítrofes, repetidos e fora do setor ajudam a separar pistas falsas.
INSERT INTO passagens
SELECT chaves[n], chaves[c], locais[local], dia + hora, entrada
FROM chaves_dossie CROSS JOIN (VALUES
 (1,1,1,time '04:00',true), (2,1,1,time '04:02',true), (3,2,1,time '04:10',true),
 (4,3,2,time '04:21',true), (5,4,1,time '04:05',true), (6,5,1,time '04:03',false),
 (7,6,1,time '04:05',true), (8,6,3,time '04:07',true), (9,3,1,time '21:05',true),
 (10,2,1,time '21:01',true)
) AS v(n,c,local,hora,entrada)
WHERE n<>10 OR perfil%2=1;

INSERT INTO depoimentos
SELECT chaves[n], chaves[oc], membros[1+(pessoa-1+perfil)%cardinality(membros)],
       (dia + hora) AT TIME ZONE fuso,
       retratado OR (n=9 AND perfil%2=0)
FROM chaves_dossie CROSS JOIN (VALUES
 (1,1,1,interval '04:11','America/Sao_Paulo',false), (2,1,1,interval '07:13','UTC',false),
 (3,1,2,interval '16:13','Asia/Tokyo',false), (4,1,3,interval '07:18','UTC',true),
 (5,1,4,interval '16:20','Asia/Tokyo',false), (6,1,5,interval '04:09','America/Sao_Paulo',false),
 (7,2,3,interval '07:33','UTC',false), (8,2,3,interval '16:34','Asia/Tokyo',false),
 (9,2,4,interval '04:35','America/Sao_Paulo',false), (10,3,1,interval '07:11','UTC',false),
 (11,3,2,interval '16:12','Asia/Tokyo',false), (12,4,2,interval '21:10','America/Sao_Paulo',false),
 (13,4,1,interval '1 day 00:14','UTC',false)
) AS v(n,oc,pessoa,hora,fuso,retratado);

INSERT INTO autorizacoes
SELECT chaves[n], chaves[c], locais[local], dia + de, dia + ate, aprovada AND (n<>6 OR perfil%2=1)
FROM chaves_dossie CROSS JOIN (VALUES
 (1,1,1,time '03:50',time '04:10',true), (2,3,2,time '04:15',time '04:40',false),
 (3,3,3,time '04:15',time '04:40',true), (4,3,2,time '04:00',time '04:21',true),
 (5,2,1,time '21:00',time '21:15',true), (6,3,1,time '21:00',time '21:30',true)
) AS v(n,c,local,de,ate,aprovada);
DROP VIEW chaves_dossie;
)SQL";

constexpr std::string_view dadosCredenciais = "credenciais(id, ovelha_id, codigo, valida_desde, valida_ate)";
constexpr std::string_view dadosOcorrencias = "ocorrencias(id, setor_id, codigo, inicio, fim, confirmada)";
constexpr std::string_view dadosPassagens = "passagens(id, credencial_id, setor_id, horario, entrada)";
constexpr std::string_view dadosDepoimentos = "depoimentos(id, ocorrencia_id, ovelha_id, horario, retratado)";

struct Caso {
    int sala;
    Frase titulo;
    Frase personagem;
    Frase fala;
    Frase tema;
    Frase licao;
    Frase objetivo;
    Frase dica;
    Frase recompensa;
    std::array<std::string_view, 4> tabelas;
    std::string_view exemplo;
    std::array<std::string_view, 3> termos;
};

// As quatro Auroras investigam o mesmo blecaute, em ordem: a credencial que entrou sem
// autorização (Estação E), as vozes independentes (Estação F), quem esteve mesmo no setor
// (Subsolo N) e o último relato (Subsolo O). Cada caso cobra a técnica da sua sala.
constexpr std::array casos{
    Caso{'E' - 'A', {"Passagem sem autorização", "Passage without clearance"}, {"Duna", "Duna"},
        {"Duna espalha as permissões do blecaute no chão da plataforma. «Ter um crachá que abre o portão não é a mesma coisa que ter autorização pra entrar.»",
         "Duna spreads the blackout permits across the platform. “Having a badge that opens the gate isn't the same thing as having clearance to enter.”"},
        {"LEFT JOIN / anti-join com janelas de tempo", "LEFT JOIN / anti-join with time windows"},
        {"LEFT JOIN conserva uma entrada mesmo quando não encontra autorização. Coloque aprovação, setor e vigência no ON, para que uma autorização vencida "
         "também conte como ausência. Depois, IS NULL na chave da autorização encontra as entradas sem par. Use >= no início e < no fim de cada janela.",
         "LEFT JOIN keeps an entry even when there is no authorization. Put approval, sector and validity in ON so an expired authorization also counts "
         "as missing. Then IS NULL on the authorization key finds unmatched entries. Use >= at the start and < at the end of each window."},
        {"Para cada ocorrência confirmada, liste o código da ocorrência e o código da credencial que registrou pelo menos uma entrada no setor "
         "sem autorização aprovada e vigente para aquela credencial e setor. Considere só entradas durante a ocorrência com credencial válida "
         "naquele instante. Todos os intervalos incluem o início e excluem o fim. Retorne cada par uma vez.",
         "For each confirmed incident, return the incident code and credential code for each badge that recorded at least one entry to the sector "
         "without approved clearance in force for that badge and sector. Consider only entries during the incident made with a credential valid "
         "at the time. Every interval includes its start and excludes its end. Return each pair once."},
        {"Ligue ocorrencias a passagens por setor_id e pelos limites de horário, e passagens a credenciais pela validade. Acrescente autorizacoes "
         "com LEFT JOIN e todas as condições de vigência no ON. Por fim, mantenha só as linhas em que a.id IS NULL.",
         "Join incidents to passages by sector_id and the time boundaries, and passages to credentials by validity. Add authorizations with LEFT JOIN "
         "and every validity condition in ON. Then keep the rows where a.id IS NULL."},
        {"Duna circula as entradas sem autorização. «A Faísca vai querer ouvir quem estava por perto nessas horas.»",
         "Duna circles the entries without clearance. “Spark will want to hear who was nearby at those times.”"},
        {dadosOcorrencias, dadosPassagens, dadosCredenciais,
         "autorizacoes(id, credencial_id, setor_id, inicio, fim, aprovada)"}, R"SQL(
SELECT DISTINCT i.codigo, c.codigo
FROM ocorrencias i
JOIN passagens p ON p.setor_id=i.setor_id AND p.horario>=i.inicio AND p.horario<i.fim
JOIN credenciais c ON c.id=p.credencial_id AND p.horario>=c.valida_desde AND p.horario<c.valida_ate
LEFT JOIN autorizacoes a ON a.credencial_id=c.id AND a.setor_id=i.setor_id AND a.aprovada
    AND p.horario>=a.inicio AND p.horario<a.fim
WHERE i.confirmada AND p.entrada AND a.id IS NULL;
)SQL", {"LEFT"}},
    Caso{'F' - 'A', {"Vozes independentes", "Independent voices"}, {"Faísca", "Spark"},
        {"Faísca baixa o volume do rádio. «A mesma voz voltou três vezes. Quero saber onde mais de uma ovelha ouviu alguma coisa.»",
         "Spark turns down the radio. “The same voice came back three times. I want to know where more than one sheep heard something.”"},
        {"JOIN / testemunhas distintas", "JOIN / distinct witnesses"},
        {"Filtre ocorrências e depoimentos antes de agrupar. COUNT(DISTINCT ...) conta testemunhas diferentes dentro do grupo. "
         "HAVING filtra os setores pelo total que você acabou de calcular.",
         "Filter incidents and statements before grouping. COUNT(DISTINCT ...) counts different witnesses within each group. "
         "HAVING filters sectors by the total you just computed."},
        {"Retorne o nome do setor e o número de testemunhas diferentes que deram depoimentos não retratados sobre ocorrências confirmadas "
         "naquele setor. Conte cada ovelha uma vez por setor, mesmo que tenha falado sobre várias ocorrências. Inclua só setores com pelo menos "
         "duas testemunhas.",
         "Return the sector name and the number of distinct witnesses with unretracted statements about confirmed incidents in that sector. "
         "Count each sheep once per sector, even if it reported several incidents. Include only sectors with at least two witnesses."},
        {"Parta de setores, ligue ocorrencias pelo setor e depoimentos pela ocorrência. Agrupe pelo setor e conte ovelha_id distintos. "
         "Aplique o mesmo total em HAVING para exigir duas testemunhas.",
         "Start with sectors, join incidents by sector, then join statements by incident. Group by sector and count distinct sheep_id values. "
         "Use the same count in HAVING to require two witnesses."},
        {"Faísca prende as anotações lado a lado. «Agora sei quais vozes conferir no Subsolo.»",
         "Spark pins the notes side by side. “Now I know which voices to check in the Basement.”"},
        {"setores(id, nome)", dadosOcorrencias, dadosDepoimentos, {}}, R"SQL(
SELECT s.nome, COUNT(DISTINCT d.ovelha_id)
FROM setores s
JOIN ocorrencias i ON i.setor_id=s.id AND i.confirmada
JOIN depoimentos d ON d.ocorrencia_id=i.id AND NOT d.retratado
GROUP BY s.id, s.nome
HAVING COUNT(DISTINCT d.ovelha_id)>=2;
)SQL", {"COUNT", "DISTINCT", "HAVING"}},
    Caso{'N' - 'A', {"Quem estava no setor", "Who was in the sector"}, {"Cobre", "Cobre"},
        {"Cobre desce com o registro do portão. «Tem saída marcada como passagem e tem crachá vencido na lista. Vamos escavar uma camada de cada vez.»",
         "Cobre comes down with the gate log. “The log includes exits and expired badges. Let's dig one layer at a time.”"},
        {"CTE / camadas de evidência", "CTE / layers of evidence"},
        {"Uma CTE dá nome a uma camada da consulta. Na primeira camada, guarde só as entradas feitas com credencial válida naquele instante. "
         "A consulta principal cruza essa camada com as ocorrências pelo setor e pela janela de tempo. Use >= no início e < no fim. "
         "DISTINCT reúne passagens repetidas quando a saída pede uma linha por par.",
         "A CTE names one layer of the query. In the first layer, keep only entries made with a credential valid at that moment. "
         "The main query matches that layer to the incidents by sector and time window. Use >= at the start and < at the end. "
         "DISTINCT combines repeated passages when the result needs one row per pair."},
        {"Para cada ocorrência confirmada, retorne o código da ocorrência e o nome de quem entrou no mesmo setor durante o incidente "
         "com uma credencial válida naquele momento. Tanto a janela da ocorrência quanto a validade da credencial incluem o início "
         "e excluem o fim. Monte as entradas válidas numa CTE e retorne cada par uma vez.",
         "For each confirmed incident, return its code and the name of each sheep that entered the same sector during the incident "
         "with a credential valid at the time. Both the incident window and credential validity include the start and exclude the end. "
         "Build the valid entries in a CTE and return each pair once."},
        {"Em WITH entradas AS (...), junte passagens a credenciais pela validade e mantenha p.entrada, com setor_id, horario e ovelha_id. "
         "Depois ligue ocorrencias a entradas pelo setor e pelos limites de horário, e entradas a ovelhas.",
         "In WITH entries AS (...), join passages to credentials by validity and keep p.is_entry, with sector_id, recorded_at and sheep_id. "
         "Then match incidents to entries by sector and time boundaries, and entries to sheep."},
        {"Cobre cola a lista na parede do Subsolo. «Agora temos nomes pra confrontar com os relatos.»",
         "Cobre pins the list to the Basement wall. “Now we have names to compare with the statements.”"},
        {dadosOcorrencias, dadosPassagens, dadosCredenciais, "ovelhas(id, nome, setor_id)"}, R"SQL(
WITH entradas AS (
    SELECT p.setor_id, p.horario, c.ovelha_id
    FROM passagens p
    JOIN credenciais c ON c.id=p.credencial_id AND p.horario>=c.valida_desde AND p.horario<c.valida_ate
    WHERE p.entrada
)
SELECT DISTINCT i.codigo, o.nome
FROM ocorrencias i
JOIN entradas e ON e.setor_id=i.setor_id AND e.horario>=i.inicio AND e.horario<i.fim
JOIN ovelhas o ON o.id=e.ovelha_id
WHERE i.confirmada;
)SQL", {"WITH"}},
    Caso{'O' - 'A', {"O último relato", "The last statement"}, {"Nuvem", "Nuvem"},
        {"Nuvem volta com fitas de três relógios. «Um deles já marcou a meia-noite. Quero saber qual relato chegou por último de verdade.»",
         "Nuvem returns with tapes from three clocks. “One of them already crossed midnight. I want to know which statement actually came in last.”"},
        {"ROW_NUMBER / TIMESTAMPTZ / desempate", "ROW_NUMBER / TIMESTAMPTZ / tie-breaking"},
        {"AT TIME ZONE dá um fuso ao TIMESTAMP do relógio local e produz um TIMESTAMPTZ. Compare os instantes e só então numere os relatos de cada "
         "ocorrência com ROW_NUMBER() OVER (PARTITION BY ... ORDER BY ...). O número 1 é o primeiro da ordem que você escolher.",
         "AT TIME ZONE interprets the wall-clock TIMESTAMP in a zone and produces a TIMESTAMPTZ. Compare instants first, then number each incident's "
         "statements with ROW_NUMBER() OVER (PARTITION BY ... ORDER BY ...). Number 1 is the first row in the order you choose."},
        {"Para cada ocorrência confirmada, retorne seu código, o nome da testemunha e o nome do setor dela no depoimento elegível mais recente. "
         "O relato não pode estar retratado e a testemunha precisa ter setor cadastrado. O fim da ocorrência é um TIMESTAMP no relógio de "
         "America/Sao_Paulo. Compare o instante do depoimento (TIMESTAMPTZ) com esse fim, inclusive, e o limite de dez minutos depois, exclusive. "
         "Em empate de instante, escolha o menor ID do depoimento. Omita ocorrências sem relato elegível.",
         "For each confirmed incident, return its code, the witness's name, and their home sector for the most recent eligible statement. Exclude "
         "retracted statements and witnesses without a registered sector. The incident end is a TIMESTAMP on the America/Sao_Paulo clock. Compare "
         "the statement instant (TIMESTAMPTZ) against that end, inclusive, and the ten-minute mark, exclusive. Break ties by lowest statement ID. "
         "Omit incidents with no eligible statement."},
        {"Numa subconsulta, filtre com i.fim AT TIME ZONE 'America/Sao_Paulo' e INTERVAL '10 minutes' e calcule ROW_NUMBER() OVER "
         "(PARTITION BY i.id ORDER BY d.horario DESC, d.id). Fora dela, fique com a linha número 1.",
         "In a subquery, filter with i.ends_at AT TIME ZONE 'America/Sao_Paulo' and INTERVAL '10 minutes' and compute ROW_NUMBER() OVER "
         "(PARTITION BY i.id ORDER BY d.recorded_at DESC, d.id). Outside it, keep row number 1."},
        {"Nuvem escreve o nome de cada testemunha na caixa da fita. «Se alguém precisar ouvir de novo, vai saber onde procurar.»",
         "Nuvem writes each witness's name on the tape box. “If anyone needs to hear it again, they'll know where to look.”"},
        {dadosOcorrencias, dadosDepoimentos, "ovelhas(id, nome, setor_id)", "setores(id, nome)"}, R"SQL(
SELECT codigo, testemunha, setor
FROM (
    SELECT i.codigo, o.nome AS testemunha, s.nome AS setor,
           ROW_NUMBER() OVER (PARTITION BY i.id ORDER BY d.horario DESC, d.id) AS ordem
    FROM ocorrencias i
    JOIN depoimentos d ON d.ocorrencia_id=i.id
    JOIN ovelhas o ON o.id=d.ovelha_id
    JOIN setores s ON s.id=o.setor_id
    WHERE i.confirmada AND NOT d.retratado
      AND d.horario >= (i.fim AT TIME ZONE 'America/Sao_Paulo')
      AND d.horario < (i.fim AT TIME ZONE 'America/Sao_Paulo') + INTERVAL '10 minutes'
) AS relatos
WHERE ordem = 1;
)SQL", {"ROW_NUMBER", "OVER"}}
};

std::string prepararDossie(std::uint32_t perfil, Idioma idioma) {
    const auto base = perfil % 2 == 0 ? dados::rebanho : dados::outroRebanho;
    std::string sql = idioma == Idioma::portugues ? std::string(base) : sqlEmIngles(base);
    sql += "SET LOCAL case_data.profile TO " + std::to_string(perfil) + ";\n";
    sql += idioma == Idioma::portugues ? std::string(dossie) : sqlEmIngles(dossie, aliases);
    return sql;
}

struct CatalogoDeCasos {
    std::deque<std::string> textos;
    std::array<Missao, casos.size()> missoes;

    explicit CatalogoDeCasos(Idioma idioma) {
        const auto seed = prepararDossie(0, idioma);
        const auto alternativo = prepararDossie(1, idioma);
        for (std::size_t i = 0; i < casos.size(); ++i) {
            const auto& caso = casos[i];
            auto& m = missoes[i];
            m.titulo = caso.titulo.em(idioma);
            m.personagem = caso.personagem.em(idioma);
            m.fala = caso.fala.em(idioma);
            m.tema = caso.tema.em(idioma);
            m.licao = caso.licao.em(idioma);
            m.objetivo = caso.objetivo.em(idioma);
            m.dica = caso.dica.em(idioma);
            m.recompensa = caso.recompensa.em(idioma);
            m.seed = seed;
            m.seedAlternativo = alternativo;
            m.dadosProprios = idioma == Idioma::portugues
                ? +[](std::uint32_t perfil) { return prepararDossie(perfil, Idioma::portugues); }
                : +[](std::uint32_t perfil) { return prepararDossie(perfil, Idioma::ingles); };
            m.consulta = true;
            for (const auto termo : caso.termos) {
                if (!termo.empty()) {
                    m.termos.push_back(termo);
                }
            }
            m.exemplo = idioma == Idioma::portugues ? caso.exemplo : textos.emplace_back(sqlEmIngles(caso.exemplo, aliases));
            std::string tabelas;
            for (const auto tabela : caso.tabelas) {
                if (!tabela.empty()) {
                    tabelas += std::string(tabela) + '\n';
                }
            }
            m.dados = textos.emplace_back(idioma == Idioma::portugues ? std::move(tabelas) : sqlEmIngles(tabelas, aliases));
        }
    }
};
}

const Missao* investigacao(int sala, Idioma idioma) {
    const auto caso = std::ranges::find(casos, sala, &Caso::sala);
    if (caso == casos.end()) {
        return nullptr;
    }
    const auto i = static_cast<std::size_t>(caso - casos.begin());
    if (idioma == Idioma::portugues) {
        static const CatalogoDeCasos catalogo(Idioma::portugues);
        return &catalogo.missoes[i];
    }
    static const CatalogoDeCasos catalogo(Idioma::ingles);
    return &catalogo.missoes[i];
}
