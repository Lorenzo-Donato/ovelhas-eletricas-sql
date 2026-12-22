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

bool avancarLeitura(Terminal& t, int etapa, std::string_view titulo, std::string_view corpo) {
    t.titulo(std::to_string(etapa) + "/10 · " + std::string(titulo));
    t.paragrafo(corpo);
    std::cout << t.cor(texto("  Enter continua · pular sai para o menu\n",
                             "  Enter continues · skip returns to menu\n"), "2");
    const auto linha = t.ler(texto("passos> ", "steps> "), Canal::campo);
    return linha && !querSair(minusculas(aparar(*linha)));
}

Missao missaoPrologo(std::string_view exemplo) {
    Missao m{};
    m.consulta = true;
    m.seed = idiomaAtual() == Idioma::ingles
        ? "CREATE TABLE sheep(id integer PRIMARY KEY, name text NOT NULL, charge integer NOT NULL);"
          "INSERT INTO sheep VALUES (1,'Oito',92),(2,'Nuvem',41),(3,'Duna',96);"
        : "CREATE TABLE ovelhas(id integer PRIMARY KEY, nome text NOT NULL, carga integer NOT NULL);"
          "INSERT INTO ovelhas VALUES (1,'Oito',92),(2,'Nuvem',41),(3,'Duna',96);";
    m.seedAlternativo = m.seed;
    m.dados = idiomaAtual() == Idioma::ingles
        ? "sheep(id, name, charge)"
        : "ovelhas(id, nome, carga)";
    m.exemplo = exemplo;
    return m;
}

bool pedirComandoSimples(Terminal& t) {
    t.titulo(texto("2/10 · Como digitar e executar comandos", "2/10 · How to type and run commands"));
    t.paragrafo(texto("No terminal você escreve um comando e aperta Enter para enviar. Experimente agora: digite oi (ou qualquer palavra) e aperte Enter.",
                      "In a terminal you type a command and press Enter to send it. Try it now: type hi (or any word) and press Enter."));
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

bool pedirComandoDados(Partida& p, Laboratorio& lab) {
    auto& t = p.terminal;
    t.titulo(texto("5/10 · Como usar /dados", "5/10 · How to use /data"));
    t.paragrafo(texto("Antes de escrever SQL, você sempre pode espiar as tabelas da sala. Comandos que começam com / são controles do jogo. Digite /dados agora para ver a tabela ovelhas.",
                      "Before writing SQL, you can always peek at the room's tables. Commands starting with / are game controls. Type /data now to inspect the sheep table."));
    std::cout << "  " << t.cor(texto("ovelhas(id, nome, carga)", "sheep(id, name, charge)"), "1;96") << '\n';
    while (const auto linha = t.ler("sql> ", Canal::sql)) {
        const auto cmd = minusculas(aparar(*linha));
        if (querSair(cmd)) {
            return false;
        }
        if (cmd == "/dados" || cmd == "/data" || cmd.starts_with("/dados ") || cmd.starts_with("/data ")) {
            const auto nome = idiomaAtual() == Idioma::ingles ? "sheep" : "ovelhas";
            tabela(t, lab.amostra(nome));
            std::cout << "  " << t.cor(texto("Perfeito! /dados funciona em qualquer sala do jogo.",
                                             "Great! /data works in every room of the game."), "1;92") << '\n';
            return true;
        }
        std::cout << texto("  Digite /dados (com a barra na frente) e aperte Enter.\n",
                           "  Type /data (with the leading slash) and press Enter.\n");
    }
    return false;
}

bool praticarConsulta(Partida& p, int etapa, std::string_view titulo, std::string_view instrucao,
                      std::string_view dica, std::string_view exemplo) {
    auto& t = p.terminal;
    const auto missao = missaoPrologo(exemplo);
    Laboratorio lab(p.conexao, missao, true);
    t.titulo(std::to_string(etapa) + "/10 · " + std::string(titulo));
    t.paragrafo(instrucao);
    std::cout << "  " << t.cor(missao.dados, "1;96") << '\n'
              << t.cor("  " + std::string(dica) + '\n', "2");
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
        std::cout << t.cor("  " + std::string(dica) + '\n', "2");
    }
    return false;
}

bool praticarCorrecaoDeErro(Partida& p) {
    auto& t = p.terminal;
    const auto exemplo = texto("SELECT nome FROM ovelhas;", "SELECT name FROM sheep;");
    const auto errada = texto("SELECT nomes FROM ovelhas;", "SELECT names FROM sheep;");
    const auto missao = missaoPrologo(exemplo);
    Laboratorio lab(p.conexao, missao, true);
    t.titulo(texto("9/10 · Como corrigir um erro", "9/10 · How to fix an error"));
    t.paragrafo(texto("Errar o nome de uma coluna é completamente normal! Veja o que o PostgreSQL responde quando escrevemos '" + std::string(errada) + "':",
                      "Misspelling a column name is completely normal! Look at how PostgreSQL responds to '" + std::string(errada) + "':"));
    mostrarTentativa(t, lab.executar(errada));
    t.paragrafo(texto("O banco aponta exatamente o que não encontrou. Agora envie a consulta corrigida com a coluna certa.",
                      "The database points right at what it couldn't find. Now send the fixed query with the right column."));
    return praticarConsulta(p, 9,
        texto("Corrigindo o nome da coluna", "Fixing the column name"),
        texto("Troque o nome errado pela coluna que existe em ovelhas.", "Replace the misspelled name with the column that exists in sheep."),
        texto("Tente: SELECT nome FROM ovelhas;", "Try: SELECT name FROM sheep;"),
        exemplo);
}
}

void primeirosPassos(Partida& p) {
    auto& t = p.terminal;
    t.titulo(texto("Antes do Primeiro Sonho · Primeiros Passos", "Before the First Dream · First Steps"));
    t.paragrafo(texto("Um aquecimento opcional em 10 passos curtos para quem nunca usou terminal ou SQL. Você pode digitar pular a qualquer momento.",
                      "An optional 10-step warm-up for anyone new to terminals or SQL. You can type skip at any time."));

    if (!avancarLeitura(t, 1,
            texto("O que é um terminal", "What is a terminal"),
            texto("Este espaço de texto é um terminal. Em vez de clicar em menus escondidos, você conversa diretamente com o computador escrevendo instruções curtas.",
                  "This text screen is a terminal. Instead of hunting through hidden menus, you talk directly to the computer with short typed instructions."))) {
        return;
    }
    if (!pedirComandoSimples(t)) {
        return;
    }
    if (!avancarLeitura(t, 3,
            texto("O que é um banco de dados", "What is a database"),
            texto("O Pasto guarda o cadastro das ovelhas num banco de dados PostgreSQL real. Cada consulta que você escrever vai perguntar diretamente a esse banco.",
                  "The Pasture keeps the flock's records in a real PostgreSQL database. Every query you write asks that database directly."))) {
        return;
    }
    if (!avancarLeitura(t, 4,
            texto("Tabelas, linhas e colunas", "Tables, rows and columns"),
            texto("Um banco organiza dados em tabelas, como planilhas. Cada linha é um registro (uma ovelha: Oito, Nuvem, Duna). Cada coluna é um atributo (id, nome, carga).",
                  "A database organizes data into tables, like spreadsheets. Each row is one record (a sheep: Oito, Nuvem, Duna). Each column is one attribute (id, name, charge)."))) {
        return;
    }
    {
        const auto mDados = missaoPrologo(texto("SELECT * FROM ovelhas;", "SELECT * FROM sheep;"));
        Laboratorio labDados(p.conexao, mDados, true);
        if (!pedirComandoDados(p, labDados)) {
            return;
        }
    }
    if (!praticarConsulta(p, 6,
            texto("Como executar um SELECT", "How to run a SELECT"),
            texto("SELECT escolhe o que mostrar, * pede todas as colunas, e FROM diz de qual tabela ler. Envie sua primeira consulta SQL!",
                  "SELECT chooses what to show, * asks for all columns, and FROM names the table. Send your first SQL query!"),
            texto("Digite: SELECT * FROM ovelhas;", "Type: SELECT * FROM sheep;"),
            texto("SELECT * FROM ovelhas;", "SELECT * FROM sheep;"))) {
        return;
    }
    if (!praticarConsulta(p, 7,
            texto("Como escolher uma coluna", "How to choose a column"),
            texto("Em vez de *, você pode pedir apenas a coluna que interessa. Mostre somente os nomes das ovelhas.",
                  "Instead of *, you can ask for only the column you care about. Show only the sheep names."),
            texto("Digite: SELECT nome FROM ovelhas;", "Type: SELECT name FROM sheep;"),
            texto("SELECT nome FROM ovelhas;", "SELECT name FROM sheep;"))) {
        return;
    }
    if (!avancarLeitura(t, 8,
            texto("Como interpretar o resultado", "How to read the result"),
            texto("A primeira linha da grade mostra o nome de cada coluna. Abaixo ficam os registros encontrados, e no rodapé aparece quantas linhas voltaram (3 linhas).",
                  "The top row of the grid shows each column's name. Below are the matching records, and the footer tells you how many rows came back (3 rows)."))) {
        return;
    }
    if (!praticarCorrecaoDeErro(p)) {
        return;
    }
    if (!praticarConsulta(p, 10,
            texto("Primeira missão independente", "First independent mission"),
            texto("Agora é com você! Mostre o nome e a carga de todas as ovelhas, separados por vírgula. Se precisar lembrar das colunas, digite /dados.",
                  "Now it's your turn! Show the name and charge of all sheep, separated by a comma. If you need to check the columns, type /data."),
            texto("Dica: SELECT coluna1, coluna2 FROM tabela;", "Hint: SELECT column1, column2 FROM table;"),
            texto("SELECT nome, carga FROM ovelhas;", "SELECT name, charge FROM sheep;"))) {
        return;
    }
    t.pulso(texto("Antes do Primeiro Sonho concluído!", "Before the First Dream complete!"));
    t.paragrafo(texto("Oito abana a orelha. «Você já lê tabelas, escreve SELECT e corrige erros. Escolha Novo jogo no menu para acordar o Pasto de Espera!»",
                      "Oito flicks her ear. “You already read tables, write SELECT and fix errors. Choose New game in the menu to wake the Holding Pasture!”"));
}
