#include "jogo/partida.hpp"
#include "campanha/guia.hpp"
#include "jogo/sala_console.hpp"
#include "motor/pasto_livre.hpp"
#include "sql/laboratorio.hpp"
#include "terminal/completar.hpp"
#include "terminal/resultado.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

namespace {
constexpr std::string_view seedExemplo = R"SQL(
CREATE TABLE setores (
    id integer PRIMARY KEY,
    nome text NOT NULL
);
CREATE TABLE ovelhas (
    id integer PRIMARY KEY,
    nome text NOT NULL,
    setor_id integer NOT NULL REFERENCES setores(id),
    carga integer NOT NULL CHECK (carga >= 0)
);
INSERT INTO setores VALUES (1, 'Norte'), (2, 'Sul'), (3, 'Farol');
INSERT INTO ovelhas VALUES
    (1, 'Oito', 3, 92),
    (2, 'Nuvem', 1, 78),
    (3, 'Lume', 2, 45),
    (4, 'Garoa', 1, 12);
)SQL";

std::optional<std::string> lerBlocoMultilinha(Terminal& terminal, std::string_view rotulo) {
    std::cout << "  " << rotulo << '\n'
              << texto("  (Digite uma ou mais linhas; envie . ou /fim em uma linha vazia para concluir, ou /cancelar.)\n",
                       "  (Enter one or more lines; type . or /end on a separate line to finish, or /cancel.)\n");
    std::string acumulado;
    while (const auto linha = terminal.ler("  | ", Canal::editor, nullptr, false)) {
        const auto aparada = aparar(*linha);
        const auto baixa = minusculas(aparada);
        if (baixa == "/cancelar" || baixa == "/cancel") {
            return std::nullopt;
        }
        if (aparada == "." || baixa == "/fim" || baixa == "/end") {
            break;
        }
        if (!acumulado.empty()) {
            acumulado += '\n';
        }
        acumulado += *linha;
    }
    return acumulado;
}

void mostrarRelacoesLivres(Partida& p, Laboratorio& lab, std::string_view argumento, bool amostra) {
    const auto relacoes = lab.relacoes();
    if (relacoes.empty()) {
        p.terminal.paragrafo(texto("Nenhuma tabela criada ainda. Use CREATE TABLE ou /modelo para carregar um exemplo.",
                                   "No tables created yet. Use CREATE TABLE or /template to load a sample schema."));
        return;
    }
    const auto alvo = minusculas(std::string(argumento));
    for (const auto& rel : relacoes) {
        if (!alvo.empty() && minusculas(rel.nome) != alvo) {
            continue;
        }
        std::cout << "\n  [" << texto("TABELA", "TABLE") << "] " << limpo(rel.nome) << '\n';
        if (!amostra) {
            const auto [colunas, chaves] = lab.esquemaDaRelacao(rel.nome);
            tabela(p.terminal, colunas);
            if (!chaves.linhas.empty()) {
                tabela(p.terminal, chaves);
            }
        } else {
            tabela(p.terminal, lab.amostra(rel.nome));
        }
    }
}

// A bancada guarda o laboratório e o estado da sessão; cada comando de barra vira um método
// curto, e a tabela de rotas liga os nomes (pt e en) a eles.
class BancadaLivre {
public:
    explicit BancadaLivre(Partida& p) : p_(p) {
        base_.titulo = texto("Pasto Livre · Bancada SQL", "Free Pasture · SQL Workbench");
        base_.consulta = false;
        base_.perfil = PerfilLaboratorio::modelagem;
        lab_ = criarLab();
    }

    void rodarSessao() {
        desenharCabecalho();
        EscopoCatalogo escopo(p_.terminal, [&] { return lab_->catalogo(); }, [&] { return lab_->stringsConformes(); });
        while (const auto entrada = lerInstrucaoSql(p_.terminal, p_.envioSql, true, lab_->statusTransacao(), lab_->stringsConformes())) {
            const auto linha = aparar(*entrada);
            if (linha.empty()) {
                continue;
            }
            const auto corte = linha.find_first_of(" \t");
            const auto cmd = minusculas(linha.substr(0, corte));
            const auto arg = corte == linha.npos ? std::string{} : aparar(linha.substr(corte + 1));
            if (cmd == "/voltar" || cmd == "/back" || cmd == "/sair" || cmd == "/quit") {
                return;
            }
            if (!despachar(cmd, arg)) {
                executarLivre(linha);
            }
        }
    }

private:
    using Acao = void (BancadaLivre::*)(const std::string&);
    struct Rota {
        std::string_view nome;
        Acao acao;
    };

    std::unique_ptr<Laboratorio> criarLab() { return std::make_unique<Laboratorio>(p_.conexao, base_); }

    bool despachar(const std::string& cmd, const std::string& arg) {
        static constexpr std::array rotas{
            Rota{"/limpar", &BancadaLivre::limpar},      Rota{"/clear", &BancadaLivre::limpar},
            Rota{"/reset", &BancadaLivre::reiniciar},    Rota{"/reiniciar", &BancadaLivre::reiniciar},
            Rota{"/modelo", &BancadaLivre::modelo},      Rota{"/template", &BancadaLivre::modelo},
            Rota{"/tempo", &BancadaLivre::tempo},        Rota{"/timing", &BancadaLivre::tempo},
            Rota{"/conjunto", &BancadaLivre::conjunto},  Rota{"/dataset", &BancadaLivre::conjunto},
            Rota{"/explicar", &BancadaLivre::explicar},  Rota{"/explain", &BancadaLivre::explicar},
            Rota{"/dados", &BancadaLivre::dados},        Rota{"/data", &BancadaLivre::dados},
            Rota{"/esquema", &BancadaLivre::esquema},    Rota{"/schema", &BancadaLivre::esquema},
            Rota{"/relacoes", &BancadaLivre::esquema},   Rota{"/relations", &BancadaLivre::esquema},
            Rota{"/ajuda", &BancadaLivre::ajuda},        Rota{"/comandos", &BancadaLivre::ajuda},
            Rota{"/help", &BancadaLivre::ajuda},
        };
        const auto rota = std::ranges::find(rotas, std::string_view(cmd), &Rota::nome);
        if (rota == rotas.end()) {
            return false;
        }
        (this->*(rota->acao))(arg);
        return true;
    }

    void desenharCabecalho() {
        p_.terminal.titulo(texto("Pasto Livre · Bancada SQL (Não oficial)", "Free Pasture · SQL Workbench (Unofficial)"));
        p_.terminal.paragrafo(texto(
            "Laboratório PostgreSQL isolado (cota de 64 MiB e 64 objetos). Crie suas tabelas, índices, views e consultas livremente. "
            "Comandos: /modelo (cria exemplo), /conjunto (cenários do Caderno, com versão alternativa), "
            "/explicar <consulta> (plano real com EXPLAIN ANALYZE), /tempo (cronômetro), /dados, /esquema, /limpar, /reset, /voltar.",
            "Isolated PostgreSQL workbench (64 MiB and 64-object quota). Create tables, indexes, views, and queries freely. "
            "Commands: /template (load sample), /dataset (Notebook scenarios, with an alternate version), "
            "/explain <query> (real plan with EXPLAIN ANALYZE), /timing (stopwatch), /data, /schema, /clear, /reset, /back."));
    }

    void mostrarTempo(double ms) {
        const auto decimos = static_cast<long long>(ms * 10);
        std::cout << "  " << p_.terminal.cor(std::string(texto("Tempo: ", "Time: ")) + std::to_string(decimos / 10) + '.'
                                                 + std::to_string(decimos % 10) + " ms", "2")
                  << '\n';
    }

    void rodar(const std::string& sql) {
        const auto inicio = std::chrono::steady_clock::now();
        const auto tentativa = lab_->executar(sql);
        const auto ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - inicio).count();
        for (const auto& r : tentativa.resultados) {
            OpcoesGrade op;
            op.explicar = true;
            op.expandido = p_.modoExpandido;
            tabela(p_.terminal, r, op);
        }
        for (const auto& alerta : tentativa.alertas) {
            std::cout << "  " << p_.terminal.cor(limpo(alerta), "1;93") << '\n';
        }
        if (cronometro_) {
            mostrarTempo(ms);
        }
    }

    void rodarComAviso(const std::string& sql) {
        try {
            rodar(sql);
        } catch (const std::exception& e) {
            std::cerr << "  " << limpo(e.what()) << '\n';
        }
    }

    void executarLivre(const std::string& linha) {
        try {
            rodar(linha);
        } catch (const std::exception& e) {
            std::cerr << "  " << limpo(e.what()) << '\n';
            if (!lab_->conectado()) {
                lab_ = criarLab();
                std::cout << texto("  Bancada recriada após interrupção.\n", "  Workbench recreated after interruption.\n");
            }
        }
    }

    void limpar(const std::string&) {
        p_.terminal.limpar();
        desenharCabecalho();
    }

    void ajuda(const std::string&) { desenharCabecalho(); }

    void reiniciar(const std::string&) {
        lab_ = criarLab();
        std::cout << texto("  Bancada reiniciada (esquema limpo).\n", "  Workbench reset (clean schema).\n");
    }

    void modelo(const std::string&) {
        const auto res = lab_->executar(seedExemplo);
        for (const auto& r : res.resultados) {
            if (!r.erro.empty()) {
                tabela(p_.terminal, r, true);
            }
        }
        std::cout << texto("  Tabelas de exemplo setores(id, nome) e ovelhas(id, nome, setor_id, carga) criadas.\n",
                           "  Sample tables setores(id, nome) and ovelhas(id, nome, setor_id, carga) created.\n");
    }

    void tempo(const std::string&) {
        cronometro_ = !cronometro_;
        std::cout << (cronometro_ ? texto("  Cronômetro ligado: cada comando mostra quanto levou.\n", "  Timing on: each statement shows how long it took.\n")
                                  : texto("  Cronômetro desligado.\n", "  Timing off.\n"));
    }

    void listarConjuntos() {
        std::cout << texto("  Cenários do Caderno SQL (digite /conjunto <nome>, ou /conjunto <nome> alt para a versão alternativa):\n",
                           "  SQL Notebook scenarios (type /dataset <name>, or /dataset <name> alt for the alternate version):\n");
        for (const auto& c : conjuntosSql()) {
            std::cout << "    " << p_.terminal.cor(std::string(c.nome), "1;96") << "  " << c.descricao << '\n';
        }
    }

    void conjunto(const std::string& arg) {
        const auto conjuntos = conjuntosSql();
        const auto nome = minusculas(arg.substr(0, arg.find(' ')));
        const bool alternativo = arg.find(" alt") != std::string::npos || arg.find(" 2") != std::string::npos;
        const auto achado = std::ranges::find(conjuntos, nome, &ConjuntoSql::nome);
        if (achado == conjuntos.end()) {
            listarConjuntos();
            return;
        }
        // Recomeça do zero: dois cenários com a mesma tabela (stations) não se misturam.
        lab_ = criarLab();
        try {
            rodar(std::string(achado->dados.esquema) + std::string(alternativo ? achado->dados.alternativo : achado->dados.original));
            std::cout << texto("  Cenário carregado em uma bancada limpa", "  Scenario loaded into a clean workbench")
                      << " (" << achado->nome << (alternativo ? texto(", versão alternativa", ", alternate version") : "")
                      << texto("). Use /esquema para ver as tabelas.\n", "). Use /schema to see the tables.\n");
        } catch (const std::exception& e) {
            std::cerr << "  " << limpo(e.what()) << '\n';
        }
    }

    void explicar(const std::string& arg) {
        if (arg.empty()) {
            std::cout << texto("  Uso: /explicar SELECT ... (mostra o plano real que o PostgreSQL escolheu, com tempos).\n",
                               "  Usage: /explain SELECT ... (shows the real plan PostgreSQL picked, with timings).\n");
            return;
        }
        // ANALYZE executa de verdade: só consultas de leitura ganham tempos reais; um comando
        // que altera dados mostra apenas o plano estimado, sem rodar.
        const auto primeira = minusculas(arg.substr(0, arg.find_first_of(" \t\n(")));
        const bool leitura = primeira == "select" || primeira == "values" || primeira == "table";
        rodarComAviso(std::string(leitura ? "EXPLAIN (ANALYZE, BUFFERS) " : "EXPLAIN ") + arg);
    }

    void dados(const std::string& arg) { mostrarRelacoesLivres(p_, *lab_, arg, true); }
    void esquema(const std::string& arg) { mostrarRelacoesLivres(p_, *lab_, arg, false); }

    Partida& p_;
    Missao base_;
    std::unique_ptr<Laboratorio> lab_;
    bool cronometro_ = false;
};

void executarBancadaLivre(Partida& p) {
    BancadaLivre bancada(p);
    bancada.rodarSessao();
}

void criarDesafioAssistente(Partida& p) {
    p.terminal.titulo(texto("Criar desafio não oficial", "Create unofficial challenge"));
    p.terminal.paragrafo(texto(
        "Defina o enunciado, o SQL de preparo (tabelas/dados) e a consulta-solução. "
        "O jogo testa tudo no PostgreSQL real antes de salvar e marca o desafio como [Não oficial].",
        "Define the prompt, setup SQL (tables/data), and reference query. "
        "The game verifies everything against real PostgreSQL before saving and tags it as [Unofficial]."));

    const auto titulo = p.terminal.ler(texto("  Título do desafio > ", "  Challenge title > "), Canal::campo, nullptr, false);
    if (!titulo || aparar(*titulo).empty()) {
        std::cout << texto("  Criação cancelada.\n", "  Creation cancelled.\n");
        return;
    }
    const auto objetivo = p.terminal.ler(texto("  Enunciado / objetivo > ", "  Objective / prompt > "), Canal::campo, nullptr, false);
    if (!objetivo || aparar(*objetivo).empty()) {
        std::cout << texto("  Criação cancelada.\n", "  Creation cancelled.\n");
        return;
    }
    const auto seed = lerBlocoMultilinha(p.terminal, texto(
        "SQL de preparo (CREATE TABLE / INSERT):",
        "Setup SQL (CREATE TABLE / INSERT):"));
    if (!seed) {
        std::cout << texto("  Criação cancelada.\n", "  Creation cancelled.\n");
        return;
    }
    const auto solucao = lerBlocoMultilinha(p.terminal, texto(
        "Consulta-solução de referência (SELECT / WITH):",
        "Reference solution query (SELECT / WITH):"));
    if (!solucao || aparar(*solucao).empty()) {
        std::cout << texto("  Criação cancelada.\n", "  Creation cancelled.\n");
        return;
    }
    const auto dica = p.terminal.ler(texto("  Dica opcional (Enter pula) > ", "  Optional hint (Enter skips) > "), Canal::campo, nullptr, false);
    const auto ordem = p.terminal.ler(texto("  A ordem das linhas importa? (s/N) > ", "  Does row order matter? (y/N) > "), Canal::campo, nullptr, false);

    DesafioCustom desafio;
    desafio.titulo = aparar(*titulo);
    desafio.objetivo = aparar(*objetivo);
    desafio.seed = aparar(*seed);
    desafio.solucao = aparar(*solucao);
    desafio.dica = dica ? aparar(*dica) : std::string{};
    const auto ord = ordem ? minusculas(aparar(*ordem)) : std::string{};
    desafio.ordemImporta = (ord == "s" || ord == "sim" || ord == "y" || ord == "yes");

    std::cout << texto("\n  Validando seed e solução no PostgreSQL...\n", "\n  Validating setup and solution in PostgreSQL...\n");
    const auto validacao = validarDesafioCustom(p.conexao, desafio);
    if (!validacao.valido) {
        std::cout << "  " << p.terminal.cor(limpo(validacao.erro), "1;91") << '\n';
        return;
    }
    std::cout << texto("  Prévia do resultado esperado:\n", "  Preview of expected result:\n");
    tabela(p.terminal, validacao.previa);
    p.terminal.paragrafo(texto(
        "Nota: desafios personalizados validam apenas contra um único conjunto de dados (o seed informado); "
        "consultas que acertem esse conjunto por coincidência também serão aceitas.",
        "Note: custom challenges validate against a single dataset (the provided seed); "
        "queries that happen to match that dataset coincidentally will also pass."), 2);
    const auto arquivo = salvarDesafioCustom(p.saves.pastaBase(), desafio);
    p.terminal.pulso(mensagem("[Não oficial] Desafio salvo: ", "[Unofficial] Challenge saved: ") + limpo(desafio.titulo));
    std::cout << "  " << limpo(arquivo.string()) << '\n';
}

void jogarDesafioCustom(Partida& p, const DesafioCustom& desafio) {
    const Missao m = missaoDeDesafioCustom(desafio);
    Laboratorio lab(p.conexao, m);

    const auto cabecalho = [&] {
        p.terminal.titulo(mensagem("[Não oficial] ", "[Unofficial] ") + limpo(desafio.titulo));
        p.terminal.paragrafo(limpo(desafio.objetivo, true));
        std::cout << "  " << p.terminal.cor(
            texto("Validação em 1 conjunto de dados (seed único — soluções coincidentemente corretas neste conjunto passam).",
                  "Validated on 1 dataset (single seed — solutions that coincide on this dataset pass)."), "2") << '\n';
        std::cout << texto("  Comandos: /dados · /esquema · /dica · /modelo · /limpar · /voltar\n",
                           "  Commands: /data · /schema · /hint · /solution · /clear · /back\n");
    };
    cabecalho();

    EscopoCatalogo escopo(p.terminal, [&] { return lab.catalogo(); }, [&] { return lab.stringsConformes(); });
    while (const auto entrada = lerInstrucaoSql(p.terminal, p.envioSql, true, lab.statusTransacao(), lab.stringsConformes())) {
        const auto linha = aparar(*entrada);
        if (linha.empty()) {
            continue;
        }
        const auto corte = linha.find_first_of(" \t");
        const auto cmd = minusculas(linha.substr(0, corte));
        const auto arg = corte == linha.npos ? std::string{} : aparar(linha.substr(corte + 1));

        if (cmd == "/voltar" || cmd == "/back" || cmd == "/sair" || cmd == "/quit") {
            return;
        }
        if (cmd == "/limpar" || cmd == "/clear") {
            p.terminal.limpar();
            cabecalho();
            continue;
        }
        if (cmd == "/dados" || cmd == "/data") {
            mostrarRelacoesLivres(p, lab, arg, true);
            continue;
        }
        if (cmd == "/esquema" || cmd == "/schema" || cmd == "/relacoes" || cmd == "/relations") {
            mostrarRelacoesLivres(p, lab, arg, false);
            continue;
        }
        if (cmd == "/dica" || cmd == "/hint") {
            p.terminal.paragrafo(limpo(m.dica, true));
            continue;
        }
        if (cmd == "/modelo" || cmd == "/solution") {
            std::cout << '\n' << limpo(desafio.solucao, true) << '\n';
            continue;
        }
        try {
            const auto tentativa = lab.executar(linha);
            for (const auto& r : tentativa.resultados) {
                OpcoesGrade op;
                op.explicar = true;
                op.expandido = p.modoExpandido;
                tabela(p.terminal, r, op);
            }
            for (const auto& pend : tentativa.pendencias) {
                std::cout << "  " << limpo(pend) << '\n';
            }
            if (tentativa.venceu) {
                p.terminal.pulso(texto("[Não oficial] Desafio customizado concluído!",
                                       "[Unofficial] Custom challenge cleared!"));
                return;
            }
        } catch (const std::exception& e) {
            std::cerr << "  " << limpo(e.what()) << '\n';
        }
    }
}

std::optional<std::size_t> escolherDesafio(Partida& p, const std::vector<DesafioCustom>& lista, std::string_view acao) {
    if (lista.empty()) {
        p.terminal.paragrafo(texto("Ainda não há desafios não oficiais salvos. Use a opção [2] para criar o primeiro.",
                                   "No unofficial challenges saved yet. Use option [2] to create your first one."));
        return std::nullopt;
    }
    p.terminal.titulo(acao);
    for (std::size_t i = 0; i < lista.size(); ++i) {
        std::cout << "  [" << (i + 1) << "] [Não oficial] " << limpo(lista[i].titulo) << '\n';
    }
    const auto resp = p.terminal.ler(texto("  Número (Enter volta) > ", "  Number (Enter goes back) > "), Canal::campo, nullptr, false);
    if (!resp || aparar(*resp).empty()) {
        return std::nullopt;
    }
    const auto txt = aparar(*resp);
    std::size_t n = 0;
    const auto res = std::from_chars(txt.data(), txt.data() + txt.size(), n);
    if (res.ec != std::errc{} || res.ptr != txt.data() + txt.size() || n == 0 || n > lista.size()) {
        std::cout << texto("  Número inválido.\n", "  Invalid number.\n");
        return std::nullopt;
    }
    return n - 1;
}
}

std::optional<Cena> abrirPastoLivre(Partida& p) {
    while (true) {
        const auto desafios = carregarDesafiosCustom(p.saves.pastaBase());
        p.terminal.titulo(texto("Pasto Livre · Modo Criativo", "Free Pasture · Creative Mode"));
        std::cout << texto("  [1] Bancada livre SQL (crie suas próprias tabelas e consultas)\n"
                           "  [2] Criar desafio não oficial (enunciado + seed + solução validada)\n"
                           "  [3] Jogar desafio não oficial (",
                           "  [1] Free SQL workbench (create your own tables and queries)\n"
                           "  [2] Create unofficial challenge (prompt + seed + validated solution)\n"
                           "  [3] Play unofficial challenge (")
                  << desafios.size() << ")\n"
                  << texto("  [4] Remover desafio não oficial\n"
                           "  [5] Voltar\n",
                           "  [4] Remove unofficial challenge\n"
                           "  [5] Back\n");

        const auto linha = p.terminal.ler(texto("criativo> ", "creative> "), Canal::campo, nullptr, false);
        if (!linha) {
            return Cena::sair;
        }
        const auto cmd = minusculas(aparar(*linha));
        if (cmd.empty() || cmd == "5" || cmd == "voltar" || cmd == "back" || cmd == "/voltar" || cmd == "/back") {
            return std::nullopt;
        }
        if (cmd == "limpar" || cmd == "/limpar" || cmd == "clear" || cmd == "/clear") {
            p.terminal.limpar();
            continue;
        }
        try {
            if (cmd == "1" || cmd == "bancada" || cmd == "workbench") {
                executarBancadaLivre(p);
            } else if (cmd == "2" || cmd == "criar" || cmd == "create") {
                criarDesafioAssistente(p);
            } else if (cmd == "3" || cmd == "jogar" || cmd == "play") {
                if (const auto idx = escolherDesafio(p, desafios, texto("Jogar desafio não oficial", "Play unofficial challenge"))) {
                    jogarDesafioCustom(p, desafios[*idx]);
                }
            } else if (cmd == "4" || cmd == "remover" || cmd == "remove") {
                if (const auto idx = escolherDesafio(p, desafios, texto("Remover desafio não oficial", "Remove unofficial challenge"))) {
                    if (removerDesafioCustom(p.saves.pastaBase(), desafios[*idx].id)) {
                        std::cout << texto("  Desafio removido.\n", "  Challenge removed.\n");
                    }
                }
            } else {
                std::cout << texto("  Escolha uma opção de 1 a 5.\n", "  Choose an option from 1 to 5.\n");
            }
        } catch (const std::exception& e) {
            std::cerr << "  " << limpo(e.what()) << '\n';
        }
    }
}
