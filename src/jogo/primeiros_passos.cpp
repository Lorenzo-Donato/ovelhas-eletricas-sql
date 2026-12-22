#include "jogo/partida.hpp"
#include "campanha/arte.hpp"
#include "i18n/idioma.hpp"
#include "sql/laboratorio.hpp"
#include "terminal/resultado.hpp"

#include <iostream>
#include <string>
#include <string_view>

namespace {
bool querSair(std::string_view cmd) {
    return cmd == "pular" || cmd == "skip" || cmd == "voltar" || cmd == "back"
        || cmd == "/voltar" || cmd == "/back" || cmd == "sair" || cmd == "quit";
}

bool avancarLeitura(Terminal& t, int etapa, int total, std::string_view titulo, std::string_view corpo) {
    t.titulo(std::to_string(etapa) + "/" + std::to_string(total) + " · " + std::string(titulo));
    t.paragrafo(corpo);
    std::cout << t.cor(texto("  Enter continua · pular volta ao menu\n",
                             "  Enter continues · skip returns to menu\n"), "2");
    const auto linha = t.ler(texto("passos> ", "steps> "), Canal::campo);
    return linha && !querSair(minusculas(aparar(*linha)));
}

Missao missaoPrologo(std::string_view exemplo) {
    Missao m{};
    m.consulta = true;
    if (idiomaAtual() == Idioma::ingles) {
        m.seed = "CREATE TABLE sheep(id integer PRIMARY KEY, name text NOT NULL, charge integer NOT NULL);"
                 "INSERT INTO sheep VALUES (1,'Oito',92),(2,'Nuvem',41),(3,'Duna',96);";
        m.seedAlternativo = "CREATE TABLE sheep(id integer PRIMARY KEY, name text NOT NULL, charge integer NOT NULL);"
                            "INSERT INTO sheep VALUES (10,'Fio',78),(11,'Iris',81),(12,'Bela',94),(13,'Eco',40);";
        m.dados = "sheep(id, name, charge)";
    } else {
        m.seed = "CREATE TABLE ovelhas(id integer PRIMARY KEY, nome text NOT NULL, carga integer NOT NULL);"
                 "INSERT INTO ovelhas VALUES (1,'Oito',92),(2,'Nuvem',41),(3,'Duna',96);";
        m.seedAlternativo = "CREATE TABLE ovelhas(id integer PRIMARY KEY, nome text NOT NULL, carga integer NOT NULL);"
                            "INSERT INTO ovelhas VALUES (10,'Fio',78),(11,'Iris',81),(12,'Bela',94),(13,'Eco',40);";
        m.dados = "ovelhas(id, nome, carga)";
    }
    m.exemplo = exemplo;
    return m;
}

bool pedirComandoSimples(Terminal& t, int etapa, int total) {
    t.titulo(std::to_string(etapa) + "/" + std::to_string(total) + " · "
             + std::string(texto("Como enviar comandos e ler o prompt", "How to send commands and read the prompt")));
    t.paragrafo(texto("O texto antes do cursor (como passos>, estação>, mapa> ou sql>) é o prompt: ele diz onde você está. "
                      "Digite um comando e aperte Enter para enviar. Experimente agora: escreva oi e aperte Enter.",
                      "The label before your cursor (such as steps>, station>, map>, or sql>) is the prompt: it tells you where you are. "
                      "Type a command and press Enter to submit. Try it now: type hi and press Enter."));
    while (const auto linha = t.ler(texto("passos> ", "steps> "), Canal::campo)) {
        const auto cmd = minusculas(aparar(*linha));
        if (querSair(cmd)) {
            return false;
        }
        if (cmd.empty()) {
            std::cout << texto("  Escreva algo como oi e aperte Enter.\n", "  Type something like hi and press Enter.\n");
            continue;
        }
        std::cout << "  " << t.cor("Oito", "1;93") << ": "
                  << texto("«Recebi '" + limpo(cmd) + "'! Você já sabe conversar com o terminal.»\n",
                           "“I got '" + limpo(cmd) + "'! You already know how to talk to the terminal.”\n");
        return true;
    }
    return false;
}

bool pedirComandoDados(Partida& p, Laboratorio& lab, int etapa, int total) {
    auto& t = p.terminal;
    t.titulo(std::to_string(etapa) + "/" + std::to_string(total) + " · "
             + std::string(texto("Comandos do jogo (/dados) vs instruções SQL", "Game commands (/data) vs SQL statements")));
    t.paragrafo(texto("Dentro de uma sala (prompt sql>), tudo que começa com / é um comando do jogo — como /dados, /esquema, /tabelas, /voltar e /salvar. "
                      "Tudo que NÃO começa com / vai para o PostgreSQL como SQL. Digite /dados agora para espiar a tabela ovelhas.",
                      "Inside a room (sql> prompt), anything starting with / is a game command—such as /data, /schema, /tables, /back, and /save. "
                      "Anything NOT starting with / goes to PostgreSQL as SQL. Type /data now to inspect the sheep table."));
    std::cout << "  " << t.cor(texto("ovelhas(id, nome, carga)", "sheep(id, name, charge)"), "1;96") << '\n';
    while (const auto linha = t.ler("sql> ", Canal::sql)) {
        const auto cmd = minusculas(aparar(*linha));
        if (querSair(cmd)) {
            return false;
        }
        if (cmd == "/dados" || cmd == "/data" || cmd.starts_with("/dados ") || cmd.starts_with("/data ")) {
            const auto nome = idiomaAtual() == Idioma::ingles ? "sheep" : "ovelhas";
            tabela(t, lab.amostra(nome));
            std::cout << "  " << t.cor(texto("Perfeito! /dados, /esquema e /tabelas funcionam em qualquer sala e em todas as dificuldades.",
                                             "Great! /data, /schema, and /tables work in every room across all difficulties."), "1;92") << '\n';
            return true;
        }
        std::cout << texto("  Digite /dados (com a barra na frente) e aperte Enter.\n",
                           "  Type /data (with the leading slash) and press Enter.\n");
    }
    return false;
}

struct ExercicioPrologo {
    int etapa;
    int total;
    std::string_view titulo;
    std::string_view instrucao;
    std::string_view dica;
    std::string_view exemplo;
};

bool praticarConsulta(Partida& p, const ExercicioPrologo& ex) {
    auto& t = p.terminal;
    const auto missao = missaoPrologo(ex.exemplo);
    Laboratorio lab(p.conexao, missao, true);
    t.titulo(std::to_string(ex.etapa) + "/" + std::to_string(ex.total) + " · " + std::string(ex.titulo));
    t.paragrafo(ex.instrucao);
    std::cout << "  " << t.cor(missao.dados, "1;96") << '\n'
              << t.cor("  " + std::string(ex.dica) + '\n', "2");
    while (const auto linha = t.ler("sql> ", Canal::sql)) {
        const auto entrada = aparar(*linha);
        const auto baixo = minusculas(entrada);
        if (querSair(baixo)) {
            return false;
        }
        if (baixo == "/dados" || baixo == "/data") {
            tabela(t, lab.amostra(idiomaAtual() == Idioma::ingles ? "sheep" : "ovelhas"));
            continue;
        }
        if (entrada.empty()) {
            continue;
        }
        const auto tentativa = lab.executar(entrada);
        mostrarTentativa(t, tentativa);
        if (tentativa.venceu) {
            return true;
        }
        std::cout << t.cor("  " + std::string(ex.dica) + '\n', "2");
    }
    return false;
}

bool praticarCorrecaoDeErro(Partida& p, int etapa, int total) {
    auto& t = p.terminal;
    const auto exemplo = texto("SELECT nome FROM ovelhas;", "SELECT name FROM sheep;");
    const auto errada = texto("SELECT nomes FROM ovelhas;", "SELECT names FROM sheep;");
    const auto missao = missaoPrologo(exemplo);
    Laboratorio lab(p.conexao, missao, true);
    t.titulo(std::to_string(etapa) + "/" + std::to_string(total) + " · "
             + std::string(texto("Como corrigir um erro de SQL", "How to fix a SQL error")));
    t.paragrafo(texto("Errar o nome de uma coluna é completamente normal! Veja o que o PostgreSQL responde quando escrevemos '" + std::string(errada) + "':",
                      "Misspelling a column name is completely normal! Look at how PostgreSQL responds to '" + std::string(errada) + "':"));
    mostrarTentativa(t, lab.executar(errada));
    t.paragrafo(texto("O banco aponta exatamente o que não encontrou e sugere o nome parecido. Agora envie a consulta corrigida.",
                      "The database points right at what it couldn't find and suggests the closest match. Now send the fixed query."));
    return praticarConsulta(p, {etapa, total,
        texto("Corrigindo o nome da coluna", "Fixing the column name"),
        texto("Troque o nome errado pela coluna que existe em ovelhas.", "Replace the misspelled name with the column that exists in sheep."),
        texto("Tente: SELECT nome FROM ovelhas;", "Try: SELECT name FROM sheep;"),
        exemplo});
}

int perguntarPerfil(Terminal& t) {
    t.titulo(texto("Antes do Primeiro Sonho · como você prefere começar?",
                   "Before the First Dream · how would you like to start?"));
    std::cout << "  [1] " << texto("Nunca usei um terminal.\n", "I have never used a terminal.\n")
              << "  [2] " << texto("Conheço terminal, mas nunca estudei SQL.\n", "I know terminals, but I have never studied SQL.\n")
              << "  [3] " << texto("Já conheço SQL.\n", "I already know SQL.\n");
    std::cout << t.cor(texto("  Você pode pular ou repetir este tutorial depois digitando passos no menu.\n",
                             "  You can skip or replay this tutorial anytime by typing steps in the menu.\n"), "2");
    while (const auto linha = t.ler(texto("perfil> ", "profile> "), Canal::campo)) {
        const auto cmd = minusculas(aparar(*linha));
        if (cmd.empty() || cmd == "3" || querSair(cmd)) {
            return 3;
        }
        if (cmd == "1") {
            return 1;
        }
        if (cmd == "2") {
            return 2;
        }
        std::cout << texto("  Escolha 1, 2 ou 3.\n", "  Choose 1, 2, or 3.\n");
    }
    return 3;
}

bool etapaNavegacaoESave(Terminal& t, int etapa, int total) {
    return avancarLeitura(t, etapa, total,
        texto("Voltar ao mapa, salvar e continuar depois", "Returning to the map, saving and continuing later"),
        texto("Dentro de qualquer sala, digite /voltar para retornar ao mapa e /salvar para gravar seu progresso na hora "
              "(o jogo também salva automaticamente a cada vitória). Quando abrir o jogo novamente, escolha [1] Continuar no menu para retomar exatamente de onde parou.",
              "Inside any room, type /back to return to the map and /save to record your progress immediately "
              "(the game also saves automatically on every clear). Next time you open the game, pick [1] Continue in the menu to resume right where you left off."));
}
bool executarEtapasSqlPrologo(Partida& p, bool comTerminal, int& passo, int total) {
    auto& t = p.terminal;
    if (!praticarConsulta(p, {passo++, total,
            texto("Como executar e encerrar um SELECT", "How to run and end a SELECT"),
            texto("SELECT escolhe o que mostrar, * pede todas as colunas e FROM indica a tabela. O ponto e vírgula ; marca o fim da instrução SQL (em uma linha completa, Enter também envia). Envie sua primeira consulta!",
                  "SELECT chooses what to show, * asks for all columns, and FROM names the table. A semicolon ; marks the end of a SQL statement (on a single complete line, Enter also submits). Send your first query!"),
            texto("Digite: SELECT * FROM ovelhas;", "Type: SELECT * FROM sheep;"),
            texto("SELECT * FROM ovelhas;", "SELECT * FROM sheep;")})) {
        return false;
    }
    if (!praticarConsulta(p, {passo++, total,
            texto("Como escolher uma coluna específica", "How to pick a specific column"),
            texto("Em vez de *, você pode pedir apenas a coluna que interessa. Mostre somente os nomes das ovelhas.",
                  "Instead of *, you can ask for only the column you care about. Show only the sheep names."),
            texto("Digite: SELECT nome FROM ovelhas;", "Type: SELECT name FROM sheep;"),
            texto("SELECT nome FROM ovelhas;", "SELECT name FROM sheep;")})) {
        return false;
    }
    if (comTerminal && !avancarLeitura(t, passo++, total,
            texto("Como ler o resultado", "How to read the result"),
            texto("O topo da grade mostra os nomes das colunas. Abaixo ficam os registros encontrados e, no rodapé, o total de linhas e o tempo da consulta no PostgreSQL.",
                  "The top of the grid shows column names. Below are the matching records, and the footer reports the row count and PostgreSQL runtime."))) {
        return false;
    }
    if (!praticarCorrecaoDeErro(p, passo++, total)) {
        return false;
    }
    if (!etapaNavegacaoESave(t, passo++, total)) {
        return false;
    }
    return praticarConsulta(p, {passo, total,
        texto("Primeira missão independente", "First independent mission"),
        texto("Agora é com você! Mostre o nome e a carga de todas as ovelhas, separados por vírgula. Se quiser lembrar as colunas, digite /dados.",
              "Now it's your turn! Show the name and charge of all sheep, separated by a comma. If you want to check the columns, type /data."),
        texto("Dica: SELECT coluna1, coluna2 FROM tabela;", "Hint: SELECT column1, column2 FROM table;"),
        texto("SELECT nome, carga FROM ovelhas;", "SELECT name, charge FROM sheep;")});
}
}

void oferecerBoasVindasIniciais(Partida& p) {
    if (p.ofereceuBoasVindas) {
        return;
    }
    p.ofereceuBoasVindas = true;
    const int perfil = perguntarPerfil(p.terminal);
    p.jornada.perfilInicial = perfil;
    if (perfil == 1 || perfil == 2) {
        primeirosPassos(p, perfil);
    }
}

void primeirosPassos(Partida& p, int perfil) {
    auto& t = p.terminal;
    if (perfil < 1 || perfil > 3) {
        perfil = perguntarPerfil(t);
    }
    p.jornada.perfilInicial = perfil;
    if (perfil == 3) {
        t.paragrafo(texto("Ótimo! Você pode começar direto por Novo jogo no menu — os graus Vigília, Eco e Aurora já estarão acessíveis pela trilha principal.",
                          "Great! You can jump straight into New game from the menu—Vigil, Echo, and Dawn tiers are ready along the main path."));
        if (p.saves.atual().existe()) {
            p.salvar();
        }
        return;
    }

    const bool comTerminal = perfil == 1;
    const int total = comTerminal ? 10 : 7;
    int passo = 1;
    t.titulo(texto("Antes do Primeiro Sonho · Primeiros Passos", "Before the First Dream · First Steps"));
    t.paragrafo(comTerminal
        ? texto("Trilha completa (10 passos) para quem está conhecendo terminal e SQL agora. Digite pular a qualquer momento.",
                "Full path (10 steps) for newcomers to both terminals and SQL. Type skip at any time.")
        : texto("Trilha direta ao SQL (7 passos) para quem já conhece terminal. Digite pular a qualquer momento.",
                "Direct SQL path (7 steps) for players already comfortable with terminals. Type skip at any time."));

    if (comTerminal) {
        if (!avancarLeitura(t, passo++, total,
                texto("O que é um terminal", "What is a terminal"),
                texto("Este espaço de texto é um terminal. Em vez de procurar menus escondidos, você conversa diretamente com o computador escrevendo instruções curtas e apertando Enter.",
                      "This text screen is a terminal. Instead of hunting through hidden menus, you talk directly to the computer with short typed instructions and Enter."))) {
            return;
        }
        if (!pedirComandoSimples(t, passo++, total)) {
            return;
        }
    }
    if (!avancarLeitura(t, passo++, total,
            texto("Bancos de dados, tabelas, linhas e colunas", "Databases, tables, rows and columns"),
            texto("O Pasto guarda o cadastro das ovelhas num PostgreSQL real. Uma tabela funciona como uma planilha: cada linha é uma ovelha (Oito, Nuvem, Duna) e cada coluna é um atributo (id, nome, carga).",
                  "The Pasture keeps the flock in a real PostgreSQL database. A table works like a spreadsheet: each row is a sheep (Oito, Nuvem, Duna) and each column is an attribute (id, name, charge)."))) {
        return;
    }
    {
        const auto mDados = missaoPrologo(texto("SELECT * FROM ovelhas;", "SELECT * FROM sheep;"));
        Laboratorio labDados(p.conexao, mDados, true);
        if (!pedirComandoDados(p, labDados, passo++, total)) {
            return;
        }
    }
    if (!executarEtapasSqlPrologo(p, comTerminal, passo, total)) {
        return;
    }
    p.jornada.concluiuPrologo = true;
    if (p.saves.atual().existe()) {
        p.salvar();
    }
    t.animar(ovelhaComemorando(), 110, "1;92");
    t.pulso(texto("Antes do Primeiro Sonho concluído!", "Before the First Dream complete!"));
    t.paragrafo(texto("Oito abana a orelha. «Você já lê tabelas, escreve SELECT, corrige erros e sabe voltar ao mapa e salvar. Escolha Novo jogo no menu para acordar o Pasto de Espera!»",
                      "Oito flicks her ear. “You can read tables, write SELECT, fix errors, return to the map, and save. Choose New game in the menu to wake the Holding Pasture!”"));
}
