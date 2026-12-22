#include "jogo/partida.hpp"
#include "campanha/arte.hpp"
#include "campanha/dados.hpp"
#include "i18n/identificadores.hpp"
#include "i18n/idioma.hpp"
#include "sql/laboratorio.hpp"
#include "terminal/resultado.hpp"

#include <array>
#include <charconv>
#include <iostream>
#include <string>
#include <string_view>

namespace {
struct Par { std::string_view pt, en; };

struct Contrato {
    int distrito;
    Par personagem;
    Par titulo;
    Par fala;
    Par objetivo;
    Par dica;
    Par segredo;
    Par reacao;
    Par seed;
    Par seedAlt;
    Par exemplo;
    bool ordenada;
};

constexpr std::array<Contrato, totalDistritos> contratos{{
    {0,
     {"Nuvem", "Nuvem"},
     {"A ovelha que conta estrelas", "The star-counting sheep"},
     {"«Enquanto o sino não toca, uma de nós nunca fecha os olhos quando chove. Você acha quem é?»",
      "“While the bell stays quiet, one of us never closes her eyes when it rains. Can you find who?”"},
     {"Encontre os nomes das ovelhas acordadas que têm carga acima de 70 e um sonho registrado (não NULL), em ordem alfabética.",
      "Find the names of awake sheep with charge above 70 and a recorded (non-NULL) dream, in alphabetical order."},
     {"Combine acordada, carga > 70 e sonho IS NOT NULL, e ordene por nome.",
      "Combine awake, charge > 70, and dream IS NOT NULL, then order by name."},
     {"Nuvem sorri e aponta o teto do galpão: «Oito riscou a altura da chuva atrás da porta. Ela acorda antes de todo mundo só para conferir se ninguém ficou fora do caderno.»",
      "Nuvem smiles and points at the shed roof: “Oito scratched the rain gauge behind the door. She wakes up before everyone else just to check nobody fell out of the ledger.”"},
     {"Nuvem acena do galpão: «Desde que você achou as marcas da chuva, a lanterna do Pasto nunca mais apagou.»",
      "Nuvem waves from the shed: “Ever since you found the rain marks, the Pasture lantern hasn't gone out once.”"},
     {dados::rebanho, ""},
     {dados::outroRebanho, ""},
     {"SELECT nome FROM ovelhas WHERE acordada AND carga > 70 AND sonho IS NOT NULL ORDER BY nome;",
      "SELECT name FROM sheep WHERE awake AND charge > 70 AND dream IS NOT NULL ORDER BY name;"},
     true},
    {1,
     {"Duna", "Duna"},
     {"O bilhete esquecido na plataforma", "The forgotten platform ticket"},
     {"«Entre um trem e outro, qual setor guarda a maior carga média do rebanho?»",
      "“Between trains, which sector holds the highest average charge in the flock?”"},
     {"Mostre o nome do setor com a maior carga média de ovelhas. Em caso de empate, use o nome do setor em ordem alfabética.",
      "Show the name of the sector with the highest average sheep charge. Break ties alphabetically by sector name."},
     {"Junte setores e ovelhas, agrupe por setor, ordene por AVG(carga) DESC, s.nome ASC e pegue 1 linha.",
      "Join sectors and sheep, group by sector, order by AVG(charge) DESC, s.name ASC and limit to 1 row."},
     {"Duna puxa um bilhete antigo do banco da estação: «O primeiro trem nunca partiu vazio — levou uma cópia do banco para o outro lado da ponte.»",
      "Duna pulls an old ticket from the station bench: “The first train never left empty—it carried a copy of the database across the bridge.”"},
     {"Duna guarda o bilhete antigo no bolso: «Os trilhos da Estação agora piscam em verde quando o rebanho passa.»",
      "Duna tucks the old ticket away: “The Station rails blink green now whenever the flock crosses.”"},
     {dados::rebanho, ""},
     {dados::outroRebanho, ""},
     {"SELECT s.nome FROM setores s JOIN ovelhas o ON o.setor_id = s.id GROUP BY s.id, s.nome ORDER BY AVG(o.carga) DESC, s.nome ASC LIMIT 1;",
      "SELECT s.name FROM sectors s JOIN sheep o ON o.sector_id = s.id GROUP BY s.id, s.name ORDER BY AVG(o.charge) DESC, s.name ASC LIMIT 1;"},
     false},
    {2,
     {"Íris", "Íris"},
     {"A bobina silenciosa", "The silent coil"},
     {"«Três lotes chegaram hoje na Oficina. Qual peça perde menos watts entre entrada e saída?»",
      "“Three batches arrived at the Workshop today. Which part loses the fewest watts between input and output?”"},
     {"Mostre o código da peça com a menor perda absoluta (entrada_w - saida_w). Em empate, menor código primeiro.",
      "Show the code of the part with the smallest absolute loss (input_w - output_w). Break ties by smallest code."},
     {"Ordene por (entrada_w - saida_w) ASC, codigo ASC e limite a 1 linha.",
      "Order by (input_w - output_w) ASC, code ASC and limit to 1 row."},
     {"Íris vira a bobina contra a luz: «Olha a gravação interna: 'OITO-05h00'. Alguém calibrava o sino antes mesmo da primeira queda.»",
      "Íris tilts the coil toward the light: “Look at the inner stamp: 'OITO-05:00'. Someone calibrated the bell before the very first blackout.”"},
     {"Íris pendurou a bobina calibrada na parede da Oficina: «Com ela ligada, o zumbido ficou afinado.»",
      "Íris hung the calibrated coil on the Workshop wall: “With it wired in, the hum is finally in tune.”"},
     {"CREATE TABLE pecas(codigo text PRIMARY KEY, entrada_w integer NOT NULL, saida_w integer NOT NULL);"
      "INSERT INTO pecas VALUES ('B-10',120,92),('B-14',100,88),('B-21',140,110);",
      "CREATE TABLE parts(code text PRIMARY KEY, input_w integer NOT NULL, output_w integer NOT NULL);"
      "INSERT INTO parts VALUES ('B-10',120,92),('B-14',100,88),('B-21',140,110);"},
     {"CREATE TABLE pecas(codigo text PRIMARY KEY, entrada_w integer NOT NULL, saida_w integer NOT NULL);"
      "INSERT INTO pecas VALUES ('C-01',100,95),('C-02',90,70);",
      "CREATE TABLE parts(code text PRIMARY KEY, input_w integer NOT NULL, output_w integer NOT NULL);"
      "INSERT INTO parts VALUES ('C-01',100,95),('C-02',90,70);"},
     {"SELECT codigo FROM pecas ORDER BY entrada_w - saida_w ASC, codigo ASC LIMIT 1;",
      "SELECT code FROM parts ORDER BY input_w - output_w ASC, code ASC LIMIT 1;"},
     false},
    {3,
     {"Cobre", "Cobre"},
     {"A fita invertida", "The reversed tape"},
     {"«Algumas etiquetas foram gravadas duas vezes no mesmo rolo. Descubra quais prefixos se repetem.»",
      "“Some tags were recorded twice on the same reel. Find which prefixes repeat.”"},
     {"Mostre os prefixos de duas letras (os dois primeiros caracteres de codigo) que aparecem mais de uma vez em etiquetas, ordenados alfabeticamente.",
      "Show the two-letter prefixes (first two characters of code) that appear more than once in tags, ordered alphabetically."},
     {"Use SUBSTRING(codigo FROM 1 FOR 2) com GROUP BY e HAVING COUNT(*) > 1.",
      "Use SUBSTRING(code FROM 1 FOR 2) with GROUP BY and HAVING COUNT(*) > 1."},
     {"Cobre junta os dois pedaços da fita: «Os prefixos repetidos formam o horário exato do segundo toque do sino.»",
      "Cobre splices both pieces of tape: “The repeated prefixes spell the exact timestamp of the second bell strike.”"},
     {"Cobre aponta o rolo restaurado no Arquivo: «Guardei a fita emendada no Diário — ninguém mais perde o segundo toque.»",
      "Cobre points at the restored reel in the Archive: “I filed the spliced tape in the Journal—nobody will miss the second chime again.”"},
     {"CREATE TABLE etiquetas(id integer PRIMARY KEY, codigo text NOT NULL);"
      "INSERT INTO etiquetas VALUES (1,'RX-01'),(2,'TX-09'),(3,'RX-42'),(4,'ZZ-03'),(5,'TX-11');",
      "CREATE TABLE tags(id integer PRIMARY KEY, code text NOT NULL);"
      "INSERT INTO tags VALUES (1,'RX-01'),(2,'TX-09'),(3,'RX-42'),(4,'ZZ-03'),(5,'TX-11');"},
     {"CREATE TABLE etiquetas(id integer PRIMARY KEY, codigo text NOT NULL);"
      "INSERT INTO etiquetas VALUES (1,'AA-1'),(2,'BB-2'),(3,'AA-3');",
      "CREATE TABLE tags(id integer PRIMARY KEY, code text NOT NULL);"
      "INSERT INTO tags VALUES (1,'AA-1'),(2,'BB-2'),(3,'AA-3');"},
     {"SELECT SUBSTRING(codigo FROM 1 FOR 2) AS prefixo FROM etiquetas GROUP BY 1 HAVING COUNT(*) > 1 ORDER BY 1;",
      "SELECT SUBSTRING(code FROM 1 FOR 2) AS prefix FROM tags GROUP BY 1 HAVING COUNT(*) > 1 ORDER BY 1;"},
     true},
    {4,
     {"Faísca", "Faísca"},
     {"O minuto que sobrou", "The spare minute"},
     {"«O pêndulo pulou uma batida no Subsolo. Qual leitura tem carga menor que a leitura imediatamente anterior?»",
      "“The pendulum skipped a beat in the Basement. Which reading has a smaller charge than the immediately preceding one?”"},
     {"Mostre os ids das leituras cuja carga é menor que a carga da leitura anterior (ordenada por id), em ordem crescente de id.",
      "Show the ids of readings whose charge is lower than the previous reading's charge (ordered by id), in ascending id order."},
     {"Use LAG(carga) OVER (ORDER BY id) numa CTE ou subconsulta e compare carga < anterior.",
      "Use LAG(charge) OVER (ORDER BY id) in a CTE or subquery and compare charge < previous."},
     {"Faísca marca o degrau com giz: «Toda vez que a carga cai no meio da subida, o relógio está tentando voltar um segundo no passado.»",
      "Faísca marks the step with chalk: “Every time the charge drops mid-climb, the clock is trying to step one second back into the past.”"},
     {"Faísca sorri perto do pêndulo: «Depois que você encontrou o minuto que sobrou, o Subsolo bate certo até de madrugada.»",
      "Faísca grins beside the pendulum: “Since you found that spare minute, the Basement clock keeps steady time past midnight.”"},
     {"CREATE TABLE leituras(id integer PRIMARY KEY, carga integer NOT NULL);"
      "INSERT INTO leituras VALUES (1,40),(2,55),(3,48),(4,62),(5,59);",
      "CREATE TABLE readings(id integer PRIMARY KEY, charge integer NOT NULL);"
      "INSERT INTO readings VALUES (1,40),(2,55),(3,48),(4,62),(5,59);"},
     {"CREATE TABLE leituras(id integer PRIMARY KEY, carga integer NOT NULL);"
      "INSERT INTO leituras VALUES (1,10),(2,20),(3,15);",
      "CREATE TABLE readings(id integer PRIMARY KEY, charge integer NOT NULL);"
      "INSERT INTO readings VALUES (1,10),(2,20),(3,15);"},
     {"WITH passos AS (SELECT id, carga, LAG(carga) OVER (ORDER BY id) AS anterior FROM leituras) SELECT id FROM passos WHERE carga < anterior ORDER BY id;",
      "WITH steps AS (SELECT id, charge, LAG(charge) OVER (ORDER BY id) AS prev FROM readings) SELECT id FROM steps WHERE charge < prev ORDER BY id;"},
     true},
    {5,
     {"Oito", "Oito"},
     {"A frequência secreta do Farol", "The Lighthouse's secret frequency"},
     {"«No topo da torre, um único nó retransmite para mais destinos do que qualquer outro. Qual é ele?»",
      "“At the top of the tower, one node relays to more destinations than any other. Which one is it?”"},
     {"Mostre a origem na tabela enlaces que possui a maior quantidade de destinos distintos. Em empate, ordem alfabética.",
      "Show the origin in links that has the largest number of distinct destinations. Break ties alphabetically."},
     {"Agrupe por origem, conte COUNT(DISTINCT destino) e ordene de forma decrescente.",
      "Group by origin, count COUNT(DISTINCT destination), and order descending."},
     {"Oito gira o dial até o nó descoberto. No meio da estática, uma voz distante responde: «Cidade dos Sonhos na escuta. O rebanho chegou acordado.»",
      "Oito turns the dial to the discovered node. Through the static, a distant voice answers: “City of Dreams receiving. The flock arrived awake.”"},
     {"Oito deixa o rádio sintonizado no topo do Farol: «A Cidade dos Sonhos ainda responde quando o vento sopra do norte.»",
      "Oito leaves the radio tuned atop the Lighthouse: “The City of Dreams still answers whenever the north wind blows.”"},
     {dados::rede, ""},
     {dados::outraRede, ""},
     {"SELECT origem FROM enlaces GROUP BY origem ORDER BY COUNT(DISTINCT destino) DESC, origem ASC LIMIT 1;",
      "SELECT origin FROM links GROUP BY origin ORDER BY COUNT(DISTINCT destination) DESC, origin ASC LIMIT 1;"},
     false},
}};

std::string_view em(Par par) {
    return idiomaAtual() == Idioma::ingles ? par.en : par.pt;
}

Missao prepararMissao(const Contrato& c) {
    Missao m{};
    m.consulta = true;
    m.ordemImporta = c.ordenada;
    m.personagem = em(c.personagem);
    m.titulo = em(c.titulo);
    m.fala = em(c.fala);
    m.objetivo = em(c.objetivo);
    m.dica = em(c.dica);
    m.recompensa = em(c.segredo);
    m.exemplo = em(c.exemplo);
    if (c.seed.en.empty()) {
        m.seed = idiomaAtual() == Idioma::ingles ? sqlEmIngles(c.seed.pt) : std::string(c.seed.pt);
        m.seedAlternativo = idiomaAtual() == Idioma::ingles ? sqlEmIngles(c.seedAlt.pt) : std::string(c.seedAlt.pt);
    } else {
        m.seed = em(c.seed);
        m.seedAlternativo = em(c.seedAlt);
    }
    return m;
}

void mostrarEsquemaContrato(const Terminal& t, const std::vector<TabelaCatalogo>& catalogo) {
    std::cout << '\n' << t.cor(texto("Banco deste contrato", "Contract schema"), "1;96") << '\n';
    for (const auto& tab : catalogo) {
        std::cout << "  " << t.cor(limpo(tab.nome), "1;96") << '(';
        for (std::size_t i = 0; i < tab.colunas.size(); ++i) {
            std::cout << (i ? ", " : "") << limpo(tab.colunas[i]);
        }
        std::cout << ")\n";
    }
    std::cout << t.cor(texto("  /dados <tabela> inspeciona · /dica ajuda · /voltar sai\n",
                             "  /data <table> inspects · /hint helps · /back returns\n"), "2");
}

void inspecionarContrato(const Terminal& t, Laboratorio& lab, std::string_view entrada) {
    const auto pos = entrada.find(' ');
    const auto alvo = pos == entrada.npos ? std::string{} : minusculas(aparar(entrada.substr(pos + 1)));
    for (const auto& tab : lab.catalogo()) {
        if (alvo.empty() || alvo == tab.nome) {
            const auto r = lab.amostra(tab.nome);
            std::cout << '\n' << limpo(r.comando) << '\n';
            tabela(t, r);
        }
    }
}

bool comandoDoContrato(Partida& p, Laboratorio& lab, const Missao& missao, std::string_view entrada) {
    const auto baixo = minusculas(std::string(entrada));
    if (baixo == "/dica" || baixo == "/hint") {
        if (p.dificuldade() == Dificuldade::pesadelo) {
            avisarSemAjuda(p);
        } else {
            p.terminal.paragrafo(missao.dica);
        }
        return true;
    }
    if (baixo == "/dados" || baixo == "/data" || baixo.starts_with("/dados ") || baixo.starts_with("/data ")) {
        inspecionarContrato(p.terminal, lab, entrada);
        return true;
    }
    return false;
}

void jogarContrato(Partida& p, const Contrato& c) {
    auto& t = p.terminal;
    const auto missao = prepararMissao(c);
    Laboratorio lab(p.conexao, missao, !p.semAjudas());
    t.titulo(std::string(distrito(c.distrito).nome) + " · " + std::string(missao.titulo));
    std::cout << t.cor(missao.personagem, "1;93") << '\n';
    t.paragrafo(missao.fala);
    std::cout << '\n' << t.cor(texto("Contrato opcional", "Optional contract"), "1;97") << '\n';
    t.paragrafo(missao.objetivo);
    mostrarEsquemaContrato(t, lab.catalogo());
    while (const auto linha = t.ler("sql> ", Canal::sql)) {
        const auto entrada = aparar(*linha);
        const auto baixo = minusculas(entrada);
        if (baixo == "/voltar" || baixo == "/back" || baixo == "voltar" || baixo == "back") {
            return;
        }
        if (entrada.empty() || comandoDoContrato(p, lab, missao, entrada)) {
            continue;
        }
        const auto tentativa = lab.executar(entrada);
        mostrarTentativa(t, tentativa);
        if (tentativa.venceu) {
            const bool novo = p.jornada.registrarContrato(c.distrito);
            p.salvar();
            t.animar(ovelhaComemorando(), 110, "1;92");
            if (novo) {
                t.pulso(mensagem("Segredo do pasto descoberto! (", "Pasture secret uncovered! (")
                        + std::to_string(p.jornada.segredosDescobertos()) + "/" + std::to_string(totalDistritos) + ")");
            } else {
                t.pulso(texto("Contrato revisitado · segredo já registrado no Diário.",
                              "Contract replayed · secret already recorded in your Journal."));
            }
            t.paragrafo(missao.recompensa);
            return;
        }
    }
}
}

std::string_view reacaoSegredoDistrito(int d) {
    if (d < 0 || d >= totalDistritos) {
        return {};
    }
    return em(contratos[static_cast<std::size_t>(d)].reacao);
}

void diarioDeSegredos(const Partida& p) {
    auto& t = p.terminal;
    const int total = p.jornada.segredosDescobertos();
    t.titulo(mensagem("Diário de Segredos · ", "Secrets Journal · ")
             + std::to_string(total) + "/" + std::to_string(totalDistritos));
    if (total == 0) {
        t.paragrafo(texto("Nenhum segredo registrado ainda. Digite explorar no mapa para investigar contratos opcionais dos distritos.",
                          "No secrets recorded yet. Type explore on the map to investigate optional district contracts."));
        return;
    }
    for (const auto& c : contratos) {
        if (!p.jornada.concluiuContrato(c.distrito)) {
            continue;
        }
        std::cout << "\n  " << t.cor("★ " + std::string(distrito(c.distrito).nome) + " · " + std::string(em(c.titulo)), "1;93")
                  << " (" << em(c.personagem) << ")\n";
        t.paragrafo(em(c.segredo), 4);
    }
    if (total == totalDistritos) {
        std::cout << '\n' << t.cor(texto("  Todos os 6 segredos do Pasto foram descobertos! O rádio do Farol brilha inteiro.\n",
                                         "  All 6 Pasture secrets uncovered! The Lighthouse radio glows in full.\n"), "1;92");
    }
}

bool contratoAberto(const Jornada& j, int d) {
    return d == 0 || j.historia() >= d * salasPorDistrito;
}

bool ehComandoDiario(std::string_view cmd) {
    return cmd == "diario" || cmd == "diário" || cmd == "segredos" || cmd == "journal" || cmd == "secrets";
}

void listarContratos(const Partida& p) {
    p.terminal.titulo(mensagem("Exploração do Pasto · Contratos e Segredos (",
                               "Pasture Exploration · Contracts & Secrets (")
                      + std::to_string(p.jornada.segredosDescobertos()) + "/" + std::to_string(totalDistritos) + ")");
    p.terminal.paragrafo(texto("Contratos opcionais fora da trilha principal. Investigue os bancos livremente para destravar diálogos, marcas no mapa e segredos permanentes.",
                               "Optional contracts off the main path. Investigate databases freely to unlock extra dialogues, map landmarks, and permanent secrets."));
    for (const auto& c : contratos) {
        const bool feito = p.jornada.concluiuContrato(c.distrito);
        const auto marca = feito ? p.terminal.cor("[✓] ", "1;92") : std::string("[ ] ");
        std::cout << "  " << marca << "[" << c.distrito + 1 << "] " << distrito(c.distrito).nome << " · "
                  << (contratoAberto(p.jornada, c.distrito) ? em(c.titulo)
                                                            : std::string_view(texto("(alcance este distrito)", "(reach this district)")))
                  << '\n';
    }
    std::cout << texto("  Digite o número do contrato (1–6), diario para reler segredos, ou Enter para voltar ao mapa.\n",
                       "  Enter a contract number (1–6), journal to revisit secrets, or press Enter to return to the map.\n");
}

void explorarPasto(Partida& p) {
    listarContratos(p);
    while (const auto linha = p.terminal.ler(texto("explorar> ", "explore> "), Canal::campo)) {
        const auto cmd = minusculas(aparar(*linha));
        if (cmd.empty() || cmd == "voltar" || cmd == "back") {
            return;
        }
        if (ehComandoDiario(cmd)) {
            diarioDeSegredos(p);
            listarContratos(p);
            continue;
        }
        int numero = 0;
        const auto conv = std::from_chars(cmd.data(), cmd.data() + cmd.size(), numero);
        if (conv.ec != std::errc{} || conv.ptr != cmd.data() + cmd.size() || numero < 1 || numero > totalDistritos) {
            std::cout << texto("  Escolha um número de 1 a 6 ou digite diario.\n", "  Choose a number from 1 to 6 or type journal.\n");
            continue;
        }
        if (!contratoAberto(p.jornada, numero - 1)) {
            std::cout << texto("  Avance na Vigília até esse distrito para liberar este contrato.\n",
                               "  Advance in the Vigil to reach that district and unlock this contract.\n");
            continue;
        }
        jogarContrato(p, contratos[static_cast<std::size_t>(numero - 1)]);
        listarContratos(p);
    }
}
