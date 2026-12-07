#include "campanha/lobo.hpp"
#include "i18n/idioma.hpp"
#include "i18n/identificadores.hpp"

#include <algorithm>
#include <array>
#include <numeric>
#include <random>
#include <vector>

namespace {
enum Variante { carnivoro, semCadastro, invisivel, faminto, noturno, crachaRoubado, contraditorio };

struct Frase {
    std::string_view pt, en;
    std::string_view agora() const { return texto(pt, en); }
};

struct TextoVariante {
    Frase nome;
    Frase conceito;
    Frase fala;
    Frase licao;
    Frase objetivo;
    Frase dica;
    std::string_view solucao; // em português e sem ';'
};

// Em ordem de dificuldade: filtro, anti-join, NULL, subconsulta escalar, HAVING,
// duplicatas com desempate e, por fim, a linha mais recente de cada grupo.
const std::array<TextoVariante, variantesDoLobo> variantes{{
    {{"Lobo carnívoro", "The carnivorous wolf"},
     {"Investigação / filtro e DISTINCT", "Investigation / filters and DISTINCT"},
     {"Oito fareja o cocho. «Ovelha come feno, trevo e capim. Alguém anda pedindo outra coisa.»",
      "Oito sniffs the trough. “Sheep eat hay, clover and grass. Somebody has been ordering something else.”"},
     {"A alimentação guarda uma linha por refeição, então a mesma ovelha pode aparecer várias vezes. Filtre pelo alimento suspeito e use DISTINCT para devolver cada id uma vez só.",
      "The feeding log keeps one row per meal, so the same sheep can appear several times. Filter by the suspicious food and use DISTINCT to return each id once."},
     {"Retorne apenas o id da entidade que comeu carne. Uma linha, uma coluna.",
      "Return only the id of the entity that ate meat. One row, one column."},
     {"Filtre alimentacao por alimento = 'carne'. DISTINCT ovelha_id evita repetir o id.",
      "Filter feeding by food = 'meat'. DISTINCT sheep_id avoids repeating the id."},
     "SELECT DISTINCT ovelha_id AS id FROM alimentacao WHERE alimento = 'carne'"},
    {{"Lobo sem cadastro", "The unregistered wolf"},
     {"Investigação / NOT EXISTS e integridade referencial", "Investigation / NOT EXISTS and referential integrity"},
     {"Íris folheia o livro de registros. «Toda ovelha nasce com registro genético. Esta chegou sem passar pelo cartório.»",
      "Íris leafs through the register. “Every sheep is born with a genetic record. This one arrived without ever seeing the registry.”"},
     {"As tabelas do rebanho não têm chave estrangeira: nada impede uma entidade sem registro. NOT EXISTS (SELECT ... WHERE r.ovelha_id = o.id) mantém só as linhas de ovelhas sem correspondência. LEFT JOIN com IS NULL chega ao mesmo lugar.",
      "The flock's tables have no foreign keys, so nothing stops an entity without a record. NOT EXISTS (SELECT ... WHERE r.sheep_id = o.id) keeps only the sheep rows with no match. LEFT JOIN with IS NULL gets to the same place."},
     {"Retorne apenas o id da entidade de ovelhas que não tem nenhuma linha em registros_geneticos.",
      "Return only the id of the entity in sheep that has no row in genetic_records."},
     {"Use NOT EXISTS com uma subconsulta que procure o registro pelo ovelha_id, ou LEFT JOIN e IS NULL.",
      "Use NOT EXISTS with a subquery that looks up the record by sheep_id, or LEFT JOIN and IS NULL."},
     "SELECT o.id FROM ovelhas o WHERE NOT EXISTS (SELECT FROM registros_geneticos r WHERE r.ovelha_id = o.id)"},
    {{"Lobo invisível", "The invisible wolf"},
     {"Investigação / NULL e lógica de três valores", "Investigation / NULL and three-valued logic"},
     {"Nuvem aperta os olhos. «Ele tem registro, sim. Só que a espécie ficou em branco.»",
      "Nuvem squints. “It does have a record. The species was just left blank.”"},
     {"Comparar NULL com qualquer valor dá NULL, nunca verdadeiro. Por isso especie <> 'ovis aries' não encontra uma espécie em branco, e ainda traz quem tem outro valor preenchido. Para achar o vazio, use IS NULL.",
      "Comparing NULL with any value yields NULL, never true. So species <> 'ovis aries' misses a blank species and still returns anyone with a different value. To find the blank, use IS NULL."},
     {"Retorne apenas o id da entidade cuja espécie não foi informada no registro genético.",
      "Return only the id of the entity whose species was not filled in on its genetic record."},
     {"Uma espécie não informada é NULL. especie <> '...' não a encontra; use especie IS NULL.",
      "A missing species is NULL. species <> '...' won't find it; use species IS NULL."},
     "SELECT ovelha_id AS id FROM registros_geneticos WHERE especie IS NULL"},
    {{"Lobo faminto", "The hungry wolf"},
     {"Investigação / subconsulta escalar e AVG", "Investigation / scalar subquery and AVG"},
     {"Cobre aponta o medidor. «Nenhuma ovelha passa do dobro da média do rebanho. Uma delas está puxando energia como um gerador.»",
      "Cobre points at the meter. “No sheep goes past twice the flock's average. One of them is drawing power like a generator.”"},
     {"Uma subconsulta entre parênteses que devolve um único valor pode entrar numa comparação: energia > 2 * (SELECT avg(energia) FROM ovelhas). A média inclui o próprio lobo, e mesmo assim ele passa do dobro.",
      "A parenthesized subquery that returns a single value can be used in a comparison: energy > 2 * (SELECT avg(energy) FROM sheep). The average includes the wolf itself, and it still goes past double."},
     {"Retorne apenas o id de quem tem energia maior que o dobro da média de energia do rebanho.",
      "Return only the id of whoever has energy greater than twice the flock's average energy."},
     {"Calcule a média numa subconsulta escalar: (SELECT avg(energia) FROM ovelhas).",
      "Compute the average in a scalar subquery: (SELECT avg(energy) FROM sheep)."},
     "SELECT id FROM ovelhas WHERE energia > 2 * (SELECT avg(energia) FROM ovelhas)"},
    {{"Lobo noturno", "The night-prowling wolf"},
     {"Investigação / GROUP BY, HAVING e bordas", "Investigation / GROUP BY, HAVING and boundaries"},
     {"Duna boceja. «Ovelha dorme de madrugada. Quem se mexeu duas vezes antes das cinco não estava sonhando.»",
      "Duna yawns. “Sheep sleep through the small hours. Whoever moved twice before five wasn't dreaming.”"},
     {"WHERE filtra as linhas antes do agrupamento, e HAVING filtra os grupos depois. Conte só as movimentações da madrugada e guarde quem tem duas ou mais. Atenção à borda: 05:00 já não é madrugada.",
      "WHERE filters rows before grouping, and HAVING filters groups afterwards. Count only the small-hours movements and keep whoever has two or more. Mind the boundary: 05:00 is no longer night."},
     {"Retorne apenas o id de quem tem duas ou mais movimentações com horario entre 00:00 e 04:59.",
      "Return only the id of whoever has two or more movements with moved_at between 00:00 and 04:59."},
     {"Filtre horario < '05:00', agrupe por ovelha_id e use HAVING count(*) >= 2.",
      "Filter moved_at < '05:00', group by sheep_id and use HAVING count(*) >= 2."},
     "SELECT ovelha_id AS id FROM movimentacoes WHERE horario < '05:00' GROUP BY ovelha_id HAVING count(*) >= 2"},
    {{"Lobo com crachá roubado", "The wolf with a stolen badge"},
     {"Investigação / duplicatas e desempate", "Investigation / duplicates and tie-breaking"},
     {"Pixel ergue dois crachás idênticos. «O verdadeiro foi emitido primeiro. A cópia veio depois.»",
      "Pixel holds up two identical badges. “The real one was issued first. The copy came later.”"},
     {"GROUP BY codigo com HAVING count(*) > 1 encontra o código repetido. Entre os dois portadores, a cópia é a emitida por último: ordene por emitido_em DESC e pegue a primeira linha.",
      "GROUP BY code with HAVING count(*) > 1 finds the repeated code. Of the two holders, the copy is the one issued last: sort by issued_at DESC and take the first row."},
     {"Retorne apenas o id do portador do crachá duplicado que foi emitido por último.",
      "Return only the id of the holder of the duplicated badge that was issued last."},
     {"Ache o codigo repetido com GROUP BY e HAVING count(*) > 1. Depois ordene os portadores por emitido_em DESC e use LIMIT 1.",
      "Find the repeated code with GROUP BY and HAVING count(*) > 1. Then sort its holders by issued_at DESC and use LIMIT 1."},
     "SELECT ovelha_id AS id FROM crachas WHERE codigo IN (SELECT codigo FROM crachas GROUP BY codigo HAVING count(*) > 1) ORDER BY emitido_em DESC LIMIT 1"},
    {{"Lobo contraditório", "The contradictory wolf"},
     {"Investigação / a linha mais recente de cada grupo", "Investigation / the latest row in each group"},
     {"Íris compara duas folhas. «O cadastro diz uma baia; a última movimentação dele diz outra. Ovelha honesta sempre termina onde o cadastro diz.»",
      "Íris compares two sheets. “The register says one pen; its last movement says another. An honest sheep always ends up where the register says.”"},
     {"Para comparar só a movimentação mais recente de cada ovelha, escolha uma linha por grupo. JOIN LATERAL (... ORDER BY horario DESC LIMIT 1) faz isso para cada ovelha; DISTINCT ON (ovelha_id) ... ORDER BY ovelha_id, horario DESC é outra forma. Comparar todas as movimentações acusa inocentes que só passaram por outra baia.",
      "To compare only each sheep's latest movement, pick one row per group. JOIN LATERAL (... ORDER BY moved_at DESC LIMIT 1) does that for each sheep; DISTINCT ON (sheep_id) ... ORDER BY sheep_id, moved_at DESC is another way. Comparing every movement accuses innocent sheep that merely passed through another pen."},
     {"Retorne apenas o id de quem tem a última movimentação (maior horario) com destino diferente da baia registrada em ovelhas.",
      "Return only the id of whoever's last movement (latest moved_at) has a destination different from the pen recorded in sheep."},
     {"Para cada ovelha, pegue só a movimentação mais recente: JOIN LATERAL com ORDER BY horario DESC LIMIT 1, ou DISTINCT ON (ovelha_id).",
      "For each sheep, take only the latest movement: JOIN LATERAL with ORDER BY moved_at DESC LIMIT 1, or DISTINCT ON (sheep_id)."},
     "SELECT o.id FROM ovelhas o JOIN LATERAL (SELECT m.destino FROM movimentacoes m WHERE m.ovelha_id = o.id ORDER BY m.horario DESC LIMIT 1) ultima ON true WHERE ultima.destino <> o.baia"},
}};

constexpr AliasSql nomesEmIngles[] = {
    {"QUARENTENA", "QUARANTINE"}, {"alimentacao", "feeding"}, {"alimento", "food"}, {"baia", "pen"},
    {"capim", "grass"}, {"carne", "meat"}, {"censo", "census"}, {"codigo", "code"}, {"crachas", "badges"},
    {"destino", "destination"}, {"emitido_em", "issued_at"}, {"energia", "energy"}, {"especie", "species"},
    {"feno", "hay"}, {"horario", "moved_at"}, {"movimentacoes", "movements"}, {"nome", "name"},
    {"origem", "origin"}, {"ovelha_id", "sheep_id"}, {"ovelhas", "sheep"}, {"quantidade", "amount"},
    {"racao", "feed"}, {"registros_geneticos", "genetic_records"}, {"trevo", "clover"}, {"ultima", "latest"},
};

std::string localizar(std::string_view sql) {
    return idiomaAtual() == Idioma::ingles ? trocarNomes(sql, nomesEmIngles) : std::string(sql);
}

constexpr std::array<std::string_view, 24> nomes{
    "Oito", "Nuvem", "Pixel", "Faísca", "Lua", "Duna", "Fio", "Neon", "Eco", "Renda", "Sal", "Vaga",
    "Bela", "Brisa", "Garoa", "Trigo", "Orvalho", "Lã", "Maré", "Pólen", "Zinco", "Seda", "Bruma", "Vento",
};
constexpr int tamanhoDoRebanho = static_cast<int>(nomes.size());
constexpr std::array<std::string_view, 3> pastos{"feno", "trevo", "capim"};

std::string hora(int h, int m) {
    std::string s(5, '0');
    s[0] = static_cast<char>('0' + h / 10);
    s[1] = static_cast<char>('0' + h % 10);
    s[2] = ':';
    s[3] = static_cast<char>('0' + m / 10);
    s[4] = static_cast<char>('0' + m % 10);
    return s;
}

std::string aspas(std::string_view valor) {
    return "'" + std::string(valor) + "'";
}

struct Movimento {
    int ovelha;
    char origem;
    char destino;
    std::string horario;
};

std::string esquema(bool comCrachas) {
    std::string sql = R"SQL(
CREATE TABLE ovelhas(id integer PRIMARY KEY, nome text NOT NULL, baia text NOT NULL, energia integer NOT NULL);
CREATE TABLE registros_geneticos(ovelha_id integer NOT NULL, especie text);
CREATE TABLE movimentacoes(ovelha_id integer NOT NULL, origem text NOT NULL, destino text NOT NULL, horario time NOT NULL);
CREATE TABLE alimentacao(ovelha_id integer NOT NULL, alimento text NOT NULL, quantidade integer NOT NULL);
)SQL";
    if (comCrachas) {
        sql += "CREATE TABLE crachas(ovelha_id integer NOT NULL, codigo text NOT NULL, emitido_em date NOT NULL);\n";
    }
    return sql;
}

// Acrescenta "INSERT INTO tabela VALUES (...),(...);" quando há linhas.
void inserir(std::string& sql, std::string_view tabela, const std::vector<std::string>& linhas) {
    if (linhas.empty()) {
        return;
    }
    sql += "INSERT INTO ";
    sql += tabela;
    sql += " VALUES\n";
    for (std::size_t i = 0; i < linhas.size(); ++i) {
        sql += (i == 0 ? " (" : ",(") + linhas[i] + ')';
        sql += (i + 1) % 6 == 0 ? "\n" : "";
    }
    sql += ";\n";
}
} // namespace

RebanhoDoLobo gerarRebanhoDoLobo(int variante, std::uint32_t chave) {
    std::mt19937 rng(chave);
    const auto sortear = [&](int de, int ate) { return std::uniform_int_distribution<int>(de, ate)(rng); };
    const auto outraBaia = [&](char baia) {
        char outra = baia;
        while (outra == baia) {
            outra = static_cast<char>('A' + sortear(0, 3));
        }
        return outra;
    };

    std::array<int, tamanhoDoRebanho> ordem{};
    std::iota(ordem.begin(), ordem.end(), 0);
    std::ranges::shuffle(ordem, rng);
    // O lobo, uma isca que quase cumpre a pista e, no lobo noturno, uma ovelha na borda das 05:00.
    std::vector<int> sorteio(ordem.begin(), ordem.end());
    const int lobo = sorteio[0] + 1;
    const int isca = sorteio[1] + 1;
    const int limite = sorteio[2] + 1;
    std::ranges::shuffle(ordem, rng);

    std::vector<char> baia(tamanhoDoRebanho + 1);
    std::vector<int> energia(tamanhoDoRebanho + 1);
    std::vector<std::string> ovelhas, registros, refeicoes, crachas;
    std::vector<Movimento> movimentos;
    for (int id = 1; id <= tamanhoDoRebanho; ++id) {
        baia[id] = static_cast<char>('A' + (id - 1) / 6);
        energia[id] = sortear(40, 70);
    }
    if (variante == faminto) {
        energia[lobo] = sortear(280, 320);
        energia[isca] = sortear(90, 100);
    }
    for (int id = 1; id <= tamanhoDoRebanho; ++id) {
        ovelhas.push_back(std::to_string(id) + ',' + aspas(nomes[ordem[id - 1]]) + ",'" + baia[id] + "',"
                          + std::to_string(energia[id]));

        if (!(variante == semCadastro && id == lobo)) {
            const auto especie = variante == invisivel && id == lobo ? std::string("NULL")
                : variante == invisivel && id == isca ? aspas("ovis aries musimon") : aspas("ovis aries");
            registros.push_back(std::to_string(id) + ',' + especie);
            if (variante == semCadastro && id == isca) {
                registros.push_back(std::to_string(id) + ',' + especie); // cadastro em dobro, mas ovelha
            }
        }

        const int primeiro = sortear(0, 2);
        const int refeicoesDoDia = sortear(1, 2);
        for (int r = 0; r < refeicoesDoDia; ++r) {
            refeicoes.push_back(std::to_string(id) + ',' + aspas(pastos[(primeiro + r) % 3]) + ','
                                + std::to_string(sortear(2, 5)));
        }
        if (variante == carnivoro && (id == lobo || id == isca)) {
            refeicoes.push_back(std::to_string(id) + ',' + aspas(id == lobo ? "carne" : "racao") + ','
                                + std::to_string(sortear(3, 6)));
        }

        // Movimentações do dia, em horas distintas; a última sempre termina na baia do cadastro.
        int quantas = sortear(1, 3);
        if (variante == contraditorio && id == isca) {
            quantas = std::max(quantas, 2);
        }
        std::vector<int> horas(16);
        std::iota(horas.begin(), horas.end(), 6);
        std::ranges::shuffle(horas, rng);
        horas.resize(static_cast<std::size_t>(quantas));
        std::ranges::sort(horas);
        char onde = outraBaia(baia[id]);
        for (int m = 0; m < quantas; ++m) {
            const bool ultima = m + 1 == quantas;
            char destino = ultima ? baia[id] : outraBaia(onde);
            if (ultima && variante == contraditorio && id == lobo) {
                destino = outraBaia(baia[id]);
            }
            if (!ultima && m == 0 && variante == contraditorio && id == isca) {
                destino = outraBaia(baia[id]); // passou por outra baia, mas voltou
            }
            if (destino == onde) {
                onde = outraBaia(destino);
            }
            movimentos.push_back({id, onde, destino, hora(horas[static_cast<std::size_t>(m)], sortear(0, 59))});
            onde = destino;
        }
        if (variante == noturno) {
            if (id == lobo) {
                movimentos.push_back({id, baia[id], outraBaia(baia[id]), hora(sortear(0, 1), sortear(0, 59))});
                movimentos.push_back({id, outraBaia(baia[id]), baia[id], hora(sortear(2, 4), sortear(0, 59))});
            } else if (id == isca) {
                movimentos.push_back({id, baia[id], outraBaia(baia[id]), hora(sortear(0, 4), sortear(0, 59))});
            } else if (id == limite) {
                movimentos.push_back({id, baia[id], outraBaia(baia[id]), hora(4, sortear(0, 59))});
                movimentos.push_back({id, outraBaia(baia[id]), baia[id], "05:00"});
            }
        }
    }
    if (variante == crachaRoubado) {
        std::vector<int> codigos(900);
        std::iota(codigos.begin(), codigos.end(), 100);
        std::ranges::shuffle(codigos, rng);
        std::vector<int> emissao(tamanhoDoRebanho + 1);
        for (int id = 1; id <= tamanhoDoRebanho; ++id) {
            emissao[id] = sortear(0, 150);
        }
        codigos[static_cast<std::size_t>(lobo)] = codigos[static_cast<std::size_t>(isca)];
        emissao[lobo] = emissao[isca] + sortear(5, 40);
        for (int id = 1; id <= tamanhoDoRebanho; ++id) {
            crachas.push_back(std::to_string(id) + ",'CR-" + std::to_string(codigos[static_cast<std::size_t>(id)])
                              + "',date '2026-01-01' + " + std::to_string(emissao[id]));
        }
    }

    // A ordem de inserção não entrega o lobo.
    std::ranges::shuffle(registros, rng);
    std::ranges::shuffle(refeicoes, rng);
    std::ranges::shuffle(movimentos, rng);
    std::ranges::shuffle(crachas, rng);
    std::vector<std::string> linhasDeMovimento;
    for (const auto& m : movimentos) {
        linhasDeMovimento.push_back(std::to_string(m.ovelha) + ",'" + m.origem + "','" + m.destino + "',"
                                    + aspas(m.horario));
    }

    RebanhoDoLobo rebanho;
    rebanho.lobo = lobo;
    rebanho.sql = esquema(variante == crachaRoubado);
    inserir(rebanho.sql, "ovelhas", ovelhas);
    inserir(rebanho.sql, "registros_geneticos", registros);
    inserir(rebanho.sql, "movimentacoes", linhasDeMovimento);
    inserir(rebanho.sql, "alimentacao", refeicoes);
    inserir(rebanho.sql, "crachas", crachas);
    rebanho.sql = localizar(rebanho.sql);
    return rebanho;
}

namespace {
std::uint32_t chave(int numero, std::uint32_t semente, std::uint32_t conjunto) {
    return semente * 2654435761u ^ (static_cast<std::uint32_t>(numero) + 1u) * 40503u ^ conjunto * 2246822519u;
}

int varianteDo(int numero) {
    return numero % variantesDoLobo;
}

// O SQL que depende só da variante e do idioma fica guardado aqui, para que as missões
// possam apontar para ele com string_view.
struct SqlDaVariante {
    std::string dados, dadosQuarentena, solucao, quarentena, verificacao;
};

const SqlDaVariante& sqlDaVariante(int variante) {
    const auto montar = [](int v) {
        const auto& t = variantes.at(static_cast<std::size_t>(v));
        std::string dados = "ovelhas(id, nome, baia, energia)\nregistros_geneticos(ovelha_id, especie)\n"
                            "movimentacoes(ovelha_id, origem, destino, horario)\nalimentacao(ovelha_id, alimento, quantidade)";
        if (v == crachaRoubado) {
            dados += "\ncrachas(ovelha_id, codigo, emitido_em)";
        }
        const std::string sol(t.solucao);
        SqlDaVariante s;
        s.dados = localizar(dados);
        s.dadosQuarentena = localizar(dados + "\ncenso(id, baia)");
        s.solucao = localizar(sol + ";");
        s.quarentena = localizar("UPDATE ovelhas SET baia = 'QUARENTENA' WHERE id = (" + sol + ");");
        const auto rotulo = [](std::string_view pt, std::string_view en) {
            return " AS \"" + std::string(texto(pt, en)) + "\"";
        };
        s.verificacao = localizar("SELECT\n  COALESCE((SELECT baia FROM ovelhas WHERE id = (" + sol + ")) = 'QUARENTENA', false)"
            + rotulo("Leve o infiltrado para a baia QUARENTENA", "Move the infiltrator to the QUARANTINE pen") + ",\n"
            + "  NOT EXISTS (SELECT FROM ovelhas o JOIN censo c USING (id) WHERE o.id <> (" + sol
            + ") AND o.baia IS DISTINCT FROM c.baia) AND (SELECT count(*) FROM ovelhas) = 24"
            + rotulo("Deixe as outras 23 ovelhas onde estavam", "Leave the other 23 sheep where they were") + ";");
        return s;
    };
    // Cada idioma monta a sua lista na primeira vez em que é pedido.
    const auto lista = [&] {
        std::array<SqlDaVariante, variantesDoLobo> sqls;
        for (int v = 0; v < variantesDoLobo; ++v) {
            sqls[static_cast<std::size_t>(v)] = montar(v);
        }
        return sqls;
    };
    if (idiomaAtual() == Idioma::portugues) {
        static const auto pt = lista();
        return pt.at(static_cast<std::size_t>(variante));
    }
    static const auto en = lista();
    return en.at(static_cast<std::size_t>(variante));
}
} // namespace

IncidenteLobo incidenteDoLobo(int numero, std::uint32_t semente) {
    const int v = varianteDo(numero);
    const auto& t = variantes.at(static_cast<std::size_t>(v));
    const auto& sql = sqlDaVariante(v);
    const auto mostrado = gerarRebanhoDoLobo(v, chave(numero, semente, 0));

    IncidenteLobo incidente{t.nome.agora(), t.conceito.agora(), {}, {}};
    auto& achar = incidente.investigacao;
    achar.titulo = texto("Investigação", "Investigation");
    achar.tema = t.conceito.agora();
    achar.personagem = "Oito";
    achar.fala = t.fala.agora();
    achar.licao = t.licao.agora();
    achar.objetivo = t.objetivo.agora();
    achar.dados = sql.dados;
    achar.dica = t.dica.agora();
    achar.exemplo = sql.solucao;
    achar.seed = mostrado.sql;
    achar.seedAlternativo = gerarRebanhoDoLobo(v, chave(numero, semente, 1)).sql;
    achar.recompensa = texto("Oito circula o id no painel. «É ele. Agora isola antes que ele perceba.»",
                             "Oito circles the id on the board. “That's the one. Now isolate it before it notices.”");
    achar.consulta = true;

    auto& isolar = incidente.quarentena;
    isolar.titulo = texto("Isolamento", "Isolation");
    isolar.tema = texto("DML / UPDATE com subconsulta", "DML / UPDATE with a subquery");
    isolar.personagem = "Oito";
    isolar.fala = texto("«A baia de quarentena está aberta. Só ele entra; o resto do rebanho fica onde está.»",
                        "“The quarantine pen is open. Only it goes in; the rest of the flock stays put.”");
    isolar.licao = texto("UPDATE ... SET ... WHERE muda só as linhas que o WHERE escolhe. O WHERE pode usar uma subconsulta: WHERE id = (SELECT ...) reaproveita a investigação e não depende de você copiar o número certo. censo guarda as baias de antes, para conferir que ninguém mais saiu do lugar.",
                         "UPDATE ... SET ... WHERE changes only the rows WHERE picks. WHERE can use a subquery: WHERE id = (SELECT ...) reuses the investigation, so you don't have to copy the right number by hand. census keeps the pens from before, so the check can confirm nobody else moved.");
    isolar.objetivo = texto("Mova o infiltrado para a baia 'QUARENTENA' com UPDATE, sem mexer nas outras 23 ovelhas. Rode /checar.",
                            "Move the infiltrator to the 'QUARANTINE' pen with UPDATE, without touching the other 23 sheep. Run /check.");
    isolar.dados = sql.dadosQuarentena;
    isolar.dica = texto("UPDATE ovelhas SET baia = 'QUARENTENA' WHERE id = ... Use o id que você achou ou a própria consulta numa subconsulta.",
                        "UPDATE sheep SET pen = 'QUARANTINE' WHERE id = ... Use the id you found or put your query in a subquery.");
    isolar.exemplo = sql.quarentena;
    isolar.seed = mostrado.sql + localizar("CREATE TABLE censo AS SELECT id, baia FROM ovelhas;\n");
    isolar.verificacao = sql.verificacao;
    isolar.recompensa = texto("A porta da quarentena fecha com um estalo. Do outro lado, a lã começa a soltar faíscas.",
                              "The quarantine gate shuts with a click. On the other side, the wool starts throwing sparks.");
    isolar.passos = {"UPDATE"};
    return incidente;
}

std::string rebanhoProceduralDoLobo(int numero, std::uint32_t semente) {
    return gerarRebanhoDoLobo(varianteDo(numero), chave(numero, semente, 2)).sql;
}
