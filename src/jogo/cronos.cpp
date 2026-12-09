#include "campanha/genesis.hpp"
#include "jogo/partida.hpp"
#include "sql/cronos.hpp"
#include "terminal/resultado.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <initializer_list>
#include <utility>
#include <iostream>

namespace {
struct LicaoCronos {
    std::string_view titulo;
    std::string_view cenario;
    std::string_view opcoes;
    std::string_view conclusao;
    char resposta;
};

constexpr std::array<LicaoCronos, etapasDeCronos> pt{{
    {"O turno que voltou", "A reserva começa com carga 20. A abre uma transação e muda a carga para 35. B lê antes de A executar ROLLBACK. Depois do ROLLBACK, B lê de novo. Quais valores B vai observar?",
     "[1] 35 e 20\n[2] 20 e 20\n[3] 35 e 35",
     "O rollback desfaz a alteração inteira. Antes dele, a própria sessão A já vê a mudança, mas B só vê o valor confirmado.", '2'},
    {"Pastor de Duas Realidades", "A inicia REPEATABLE READ e lê carga 20. B confirma carga 35. A lê novamente dentro da mesma transação e depois abre uma leitura nova após COMMIT. Quais valores A vai observar?",
     "[1] 20 e 35\n[2] 35 e 35\n[3] 20 e 20",
     "Com MVCC, o PostgreSQL mantém versões das linhas. Em REPEATABLE READ a sessão A conserva o recorte da primeira leitura. Uma nova transação já pode ver a versão confirmada por B.", '1'},
    {"A ordem no portão", "A muda uma linha e mantém a transação aberta. B tenta mudar a mesma linha com lock_timeout de 150 ms. A desfaz sua alteração depois da primeira tentativa de B. O que ocorre com a tentativa inicial?",
     "[1] B sempre modifica a linha imediatamente\n[2] B derruba a sessão A\n[3] B recebe um erro de bloqueio ao atingir o prazo",
     "O bloqueio da linha pertence à transação A. O SQLSTATE 55P03 indica que B não conseguiu o bloqueio no tempo disponível. Depois do rollback de A, B consegue escrever.", '3'},
    {"Gêmeos do Impasse", "A atualiza a estação 1, e B atualiza a estação 2. Sem confirmar, A pede a linha de B e B pede a de A. Nenhuma sessão pode liberar sua primeira linha enquanto espera. Como o PostgreSQL resolve esse ciclo?",
     "[1] As duas alterações cruzadas são confirmadas\n[2] Uma transação é abortada com 40P01\n[3] As sessões sempre esperam até alguém intervir",
     "O PostgreSQL quebra o ciclo abortando uma transação. A vítima pode variar. Adquirir bloqueios na mesma ordem evita este ciclo, e aplicações podem precisar repetir uma transação abortada.", '2'},
    {"Quatro níveis, duas leituras", "Em cada nível, A lê carga 20 enquanto B ainda prepara a alteração para 35. B confirma, e A repete a leitura sem encerrar sua própria transação. Em quais níveis a segunda leitura vê 35?",
     "[1] READ UNCOMMITTED e READ COMMITTED\n[2] REPEATABLE READ e SERIALIZABLE\n[3] Todos os quatro níveis",
     "No PostgreSQL, READ UNCOMMITTED funciona como READ COMMITTED. Os dois usam um snapshot por instrução. REPEATABLE READ e SERIALIZABLE mantêm o snapshot da transação neste experimento.", '1'},
    {"Uma reserva precisa ficar", "A regra exige que pelo menos uma estação permaneça ativa. Em transações SERIALIZABLE, A e B contam duas estações. Cada sessão tenta desligar uma estação diferente. A confirma primeiro. O que B deve fazer se receber SQLSTATE 40001?",
     "[1] Reenviar apenas COMMIT\n[2] Reenviar apenas UPDATE\n[3] Abrir nova transação, contar de novo e decidir com o estado atualizado",
     "O PostgreSQL detecta que as duas decisões juntas não correspondem a uma execução em série. A repetição refaz a leitura e mantém a última estação ativa.", '3'},
    {"Recuperação parcial na transação", "A abre uma transação, muda a carga da estação 1 para 35, cria SAVEPOINT antes_da_falha e tenta inserir outra estação 1 (erro 23505). Depois de falhar com 25P02 ao tentar ler, A executa ROLLBACK TO SAVEPOINT antes_da_falha e COMMIT. Qual carga B vê na estação 1?",
     "[1] 20 (toda a transação foi perdida)\n[2] 35 (a alteração antes do savepoint sobreviveu e foi confirmada)\n[3] 99 (o INSERT duplicado foi aplicado)",
     "Em erro dentro de transação, o PostgreSQL entra em estado abortado (25P02). ROLLBACK TO SAVEPOINT desfaz apenas o trecho posterior ao marcador, preservando o trabalho anterior até o COMMIT.", '2'},
    {"Queda antes e depois do COMMIT", "As estações começam com carga 20 (estação 1) e 40 (estação 2). A confirma carga 35 na estação 1 com COMMIT. Em seguida, A abre nova transação, muda a estação 2 para 90, mas a sessão A é encerrada abruptamente antes do COMMIT. Quais cargas B lê nas estações 1 e 2 após a recuperação?",
     "[1] 35 e 40 (o COMMIT sobrevive; a transação interrompida é desfeita)\n[2] 20 e 40 (a queda desfaz também o COMMIT anterior)\n[3] 35 e 90 (as duas alterações ficam gravadas)",
     "Durabilidade garante que o COMMIT confirmado sobreviva à queda da sessão. Atomicidade garante que a transação aberta sem COMMIT seja automaticamente desfeita pelo PostgreSQL.", '1'},
}};

constexpr std::array<LicaoCronos, pt.size()> en{{
    {"The shift undone", "The reserve starts at charge 20. A starts a transaction and changes it to 35. B reads before A runs ROLLBACK, then reads again after it. Which values will B observe?",
     "[1] 35 and 20\n[2] 20 and 20\n[3] 35 and 35",
     "Rollback undoes the change. Before it, A can already see its own write, while B sees the committed value.", '2'},
    {"The shepherd of two realities", "A starts REPEATABLE READ and reads charge 20. B commits charge 35. A reads again inside the same transaction and once more after COMMIT. Which values will A observe?",
     "[1] 20 and 35\n[2] 35 and 35\n[3] 20 and 20",
     "With MVCC, PostgreSQL keeps versions of each row. In REPEATABLE READ, A keeps the snapshot of its first read. A new transaction can see the version committed by B.", '1'},
    {"The order at the gate", "A updates a row and keeps the transaction open. B tries to update that same row with a lock_timeout of 150 ms. A rolls back after B's first attempt. What happens on that attempt?",
     "[1] B always updates immediately\n[2] B disconnects session A\n[3] B receives a locking error when the timeout expires",
     "A holds the row lock. SQLSTATE 55P03 means B could not acquire the lock in time. After A rolls back, B can write.", '3'},
    {"The deadlocked twins", "A updates station 1 and B updates station 2. Before committing, A asks for B's row and B asks for A's row. Neither can release its first row while it waits. How does PostgreSQL break this cycle?",
     "[1] Both crossed updates commit\n[2] One transaction is aborted with 40P01\n[3] Both sessions always wait for manual intervention",
     "PostgreSQL breaks the cycle by aborting one transaction. The victim can vary. Taking locks in the same order avoids this cycle, and applications may need to retry a rolled-back transaction.", '2'},
    {"Four levels, two reads", "At each isolation level, A reads charge 20 while B is preparing the change to 35. B commits, then A reads again without ending its transaction. At which levels does the second read show 35?",
     "[1] READ UNCOMMITTED and READ COMMITTED\n[2] REPEATABLE READ and SERIALIZABLE\n[3] All four levels",
     "In PostgreSQL, READ UNCOMMITTED behaves like READ COMMITTED. Both take a snapshot per statement. REPEATABLE READ and SERIALIZABLE keep the transaction snapshot in this experiment.", '1'},
    {"Keep one reserve online", "At least one station must stay active. In SERIALIZABLE transactions, A and B both count two stations. They try to shut down different stations. A commits first. What should B do if it receives SQLSTATE 40001?",
     "[1] Retry only COMMIT\n[2] Retry only UPDATE\n[3] Open a new transaction, count again, and decide using the current state",
     "PostgreSQL detects that the two decisions cannot both succeed in any serial order. The retry reads again and keeps the last station online.", '3'},
    {"Partial recovery inside a transaction", "A starts a transaction, sets station 1 charge to 35, creates SAVEPOINT antes_da_falha, and tries to insert a duplicate station 1 (23505). After a read fails with 25P02, A runs ROLLBACK TO SAVEPOINT antes_da_falha and COMMIT. What charge does B read for station 1?",
     "[1] 20 (the whole transaction was lost)\n[2] 35 (the change before the savepoint survived and committed)\n[3] 99 (the duplicate INSERT was applied)",
     "After an error inside a transaction, PostgreSQL enters the aborted state (25P02). ROLLBACK TO SAVEPOINT undoes only the work after the savepoint, preserving earlier changes for COMMIT.", '2'},
    {"Crash before and after COMMIT", "Stations start at charge 20 (station 1) and 40 (station 2). A commits charge 35 on station 1. Next, A opens a new transaction and changes station 2 to 90, but session A is terminated abruptly before COMMIT. What charges does B read for stations 1 and 2 after recovery?",
     "[1] 35 and 40 (the COMMIT survives; the interrupted transaction is rolled back)\n[2] 20 and 40 (the crash also undoes the earlier COMMIT)\n[3] 35 and 90 (both updates remain stored)",
     "Durability ensures the committed update survives the session crash. Atomicity ensures the uncommitted transaction is automatically rolled back by PostgreSQL.", '1'},
}};
void mostrarReceitasCronos(Terminal& terminal) {
    terminal.titulo(texto("Receitas rápidas para testar em A e B", "Quick recipes to test across A and B"));
    std::cout << texto(
        "  1) MVCC (REPEATABLE READ):\n"
        "     a: BEGIN ISOLATION LEVEL REPEATABLE READ; SELECT * FROM reserves ORDER BY station;\n"
        "     b: UPDATE reserves SET charge = 35 WHERE station = 1;\n"
        "     a: SELECT * FROM reserves ORDER BY station;   (ainda vê 20!)\n"
        "     a: COMMIT; SELECT * FROM reserves ORDER BY station;   (agora vê 35)\n\n"
        "  2) Bloqueio de linha e lock_timeout (55P03):\n"
        "     a: BEGIN; UPDATE reserves SET charge = 35 WHERE station = 1;\n"
        "     b: SET lock_timeout = '300ms'; UPDATE reserves SET charge = 50 WHERE station = 1;\n"
        "     a: ROLLBACK;\n\n"
        "  3) SAVEPOINT e transação abortada (25P02):\n"
        "     a: BEGIN; UPDATE reserves SET charge = 35 WHERE station = 1; SAVEPOINT p1;\n"
        "     a: INSERT INTO reserves VALUES (1, 99);   (erro 23505)\n"
        "     a: SELECT * FROM reserves;                (erro 25P02 — transação abortada)\n"
        "     a: ROLLBACK TO SAVEPOINT p1; COMMIT;\n\n"
        "  4) Write skew em SERIALIZABLE (40001):\n"
        "     a: BEGIN ISOLATION LEVEL SERIALIZABLE; SELECT COUNT(*) FROM reserves WHERE charge > 0;\n"
        "     b: BEGIN ISOLATION LEVEL SERIALIZABLE; SELECT COUNT(*) FROM reserves WHERE charge > 0;\n"
        "     a: UPDATE reserves SET charge = 0 WHERE station = 1; COMMIT;\n"
        "     b: UPDATE reserves SET charge = 0 WHERE station = 2; COMMIT;\n\n"
        "  5) Provocar um DEADLOCK real (40P01) de forma assíncrona:\n"
        "     a: BEGIN; UPDATE reserves SET charge = 35 WHERE station = 1;\n"
        "     b: BEGIN; UPDATE reserves SET charge = 50 WHERE station = 2;\n"
        "     a: UPDATE reserves SET charge = 45 WHERE station = 2;   (A entra em espera!)\n"
        "     /locks                                                   (veja A bloqueada por B)\n"
        "     b: UPDATE reserves SET charge = 25 WHERE station = 1;   (deadlock 40P01 real!)\n",
        "  1) MVCC (REPEATABLE READ):\n"
        "     a: BEGIN ISOLATION LEVEL REPEATABLE READ; SELECT * FROM reserves ORDER BY station;\n"
        "     b: UPDATE reserves SET charge = 35 WHERE station = 1;\n"
        "     a: SELECT * FROM reserves ORDER BY station;   (still sees 20!)\n"
        "     a: COMMIT; SELECT * FROM reserves ORDER BY station;   (now sees 35)\n\n"
        "  2) Row lock and lock_timeout (55P03):\n"
        "     a: BEGIN; UPDATE reserves SET charge = 35 WHERE station = 1;\n"
        "     b: SET lock_timeout = '300ms'; UPDATE reserves SET charge = 50 WHERE station = 1;\n"
        "     a: ROLLBACK;\n\n"
        "  3) SAVEPOINT and aborted transaction (25P02):\n"
        "     a: BEGIN; UPDATE reserves SET charge = 35 WHERE station = 1; SAVEPOINT p1;\n"
        "     a: INSERT INTO reserves VALUES (1, 99);   (error 23505)\n"
        "     a: SELECT * FROM reserves;                (error 25P02 — transaction aborted)\n"
        "     a: ROLLBACK TO SAVEPOINT p1; COMMIT;\n\n"
        "  4) SERIALIZABLE write skew (40001):\n"
        "     a: BEGIN ISOLATION LEVEL SERIALIZABLE; SELECT COUNT(*) FROM reserves WHERE charge > 0;\n"
        "     b: BEGIN ISOLATION LEVEL SERIALIZABLE; SELECT COUNT(*) FROM reserves WHERE charge > 0;\n"
        "     a: UPDATE reserves SET charge = 0 WHERE station = 1; COMMIT;\n"
        "     b: UPDATE reserves SET charge = 0 WHERE station = 2; COMMIT;\n\n"
        "  5) Provoke a live DEADLOCK (40P01) asynchronously:\n"
        "     a: BEGIN; UPDATE reserves SET charge = 35 WHERE station = 1;\n"
        "     b: BEGIN; UPDATE reserves SET charge = 50 WHERE station = 2;\n"
        "     a: UPDATE reserves SET charge = 45 WHERE station = 2;   (A waits on lock!)\n"
        "     /locks                                                   (inspect A blocked by B)\n"
        "     b: UPDATE reserves SET charge = 25 WHERE station = 1;   (real 40P01 deadlock!)\n");
}

void explicarCodigoCronos(Terminal& terminal, std::string_view codigo) {
    if (codigo == "55P03") {
        terminal.paragrafo(texto("  [Cronos] 55P03: a outra sessão segura o bloqueio da linha e o lock_timeout expirou.",
                                 "  [Cronos] 55P03: the other session holds the row lock and lock_timeout expired."));
    } else if (codigo == "25P02") {
        terminal.paragrafo(texto("  [Cronos] 25P02: transação abortada após um erro. Use ROLLBACK ou ROLLBACK TO SAVEPOINT.",
                                 "  [Cronos] 25P02: transaction aborted after an error. Use ROLLBACK or ROLLBACK TO SAVEPOINT."));
    } else if (codigo == "40001") {
        terminal.paragrafo(texto("  [Cronos] 40001: conflito de serialização. Execute ROLLBACK e repita a transação do início.",
                                 "  [Cronos] 40001: serialization failure. Run ROLLBACK and retry the transaction from the start."));
    } else if (codigo == "40P01") {
        terminal.paragrafo(texto("  [Cronos] 40P01: deadlock detectado e encerrado pelo PostgreSQL. Faça ROLLBACK.",
                                 "  [Cronos] 40P01: deadlock detected and broken by PostgreSQL. Run ROLLBACK."));
    }
}

const char* rotuloDaSessao(SessaoCronos s) { return s == SessaoCronos::a ? "A" : "B"; }

// Divide "a: SQL" ou "b: SQL" em sessão e comando. Sem prefixo, vale a sessão ativa.
std::pair<SessaoCronos, std::string_view> separarPrefixoDaSessao(std::string_view linha, SessaoCronos ativa) {
    if (linha.size() < 2 || linha[1] != ':') {
        return {ativa, linha};
    }
    const char c = static_cast<char>(std::tolower(static_cast<unsigned char>(linha[0])));
    if (c != 'a' && c != 'b') {
        return {ativa, linha};
    }
    auto sql = linha.substr(2);
    while (!sql.empty() && (sql.front() == ' ' || sql.front() == '\t')) {
        sql.remove_prefix(1);
    }
    return {c == 'a' ? SessaoCronos::a : SessaoCronos::b, sql};
}

enum class Fluxo { seguir, voltar, naoEraComando };

bool umDe(std::string_view s, std::initializer_list<std::string_view> opcoes) {
    return std::ranges::find(opcoes, s) != opcoes.end();
}

// A bancada livre do Cronos: duas sessões reais e um laço de comandos.
class ConsoleCronos {
public:
    explicit ConsoleCronos(Partida& p) : p_(p), bancada_(p.conexao) {}

    bool rodar() {
        apresentar();
        while (true) {
            drenar(20);
            const auto entrada = p_.terminal.ler(prompt(), Canal::sql);
            if (!entrada) {
                return false;
            }
            const auto linha = aparar(*entrada);
            if (linha.empty()) {
                drenar(50);
                continue;
            }
            const auto fluxo = comando(minusculas(linha));
            if (fluxo == Fluxo::voltar) {
                return true;
            }
            if (fluxo == Fluxo::naoEraComando) {
                executar(linha);
            }
        }
    }

private:
    void titulo() const {
        p_.terminal.titulo(texto("Cronos · Bancada livre (Sessões A e B)", "Cronos · Free console (Sessions A and B)"));
    }

    void apresentar() const {
        p_.terminal.evento("retrato", "cronos");
        titulo();
        p_.terminal.paragrafo(texto(
            "Duas sessões reais e assíncronas do PostgreSQL compartilham reserves(station, charge) inicializada com (1, 20) e (2, 40). "
            "Digite SQL na sessão ativa ou prefixe com `a: ...` / `b: ...`. Se uma sessão ficar aguardando bloqueio, você continua livre para operar a outra ou provocar um deadlock real! "
            "Comandos: /a, /b, /locks, /cancelar a|b, /receitas, /reset, /voltar.",
            "Two live asynchronous PostgreSQL sessions share reserves(station, charge) initialized with (1, 20) and (2, 40). "
            "Type SQL in the active session or prefix with `a: ...` / `b: ...`. If one session blocks on a lock, you can keep running commands in the other or trigger a real deadlock! "
            "Commands: /a, /b, /locks, /cancel a|b, /recipes, /reset, /back."));
    }

    std::string prompt() {
        return "cronos [A:" + bancada_.estado(SessaoCronos::a) + " | B:" + bancada_.estado(SessaoCronos::b) + "] "
            + rotuloDaSessao(ativa_) + "> ";
    }

    void exibir(SessaoCronos s, const Resultado& res) const {
        const auto* rotulo = rotuloDaSessao(s);
        if (!res.erro.empty()) {
            std::cout << "  [" << rotulo << "] " << p_.terminal.cor(limpo(res.erro), "1;91") << '\n';
            explicarCodigoCronos(p_.terminal, res.codigo);
        } else if (!res.colunas.empty()) {
            std::cout << "  [" << rotulo << "]\n";
            tabela(p_.terminal, res);
        } else if (!res.comando.empty()) {
            std::cout << "  [" << rotulo << "] " << p_.terminal.cor(res.comando, "1;92") << '\n';
        }
    }

    void drenar(int esperaMs) {
        for (const auto s : {SessaoCronos::a, SessaoCronos::b}) {
            if (auto pronto = bancada_.tentarColetar(s, esperaMs)) {
                exibir(s, *pronto);
            }
        }
    }

    void erro(const std::exception& e) const {
        std::cout << "  " << p_.terminal.cor(limpo(e.what()), "1;91") << '\n';
    }

    void limparTela() const {
        p_.terminal.limpar();
        titulo();
        std::cout << texto("  reserves(station, charge) · /a · /b · /locks · /cancelar a|b · /receitas · /reset · /voltar\n",
                           "  reserves(station, charge) · /a · /b · /locks · /cancel a|b · /recipes · /reset · /back\n");
    }

    void bloqueios() {
        try {
            tabela(p_.terminal, bancada_.inspecionarBloqueios());
        } catch (const std::exception& e) {
            erro(e);
        }
    }

    void cancelar(SessaoCronos alvo) {
        const bool ok = bancada_.cancelar(alvo);
        std::cout << "  " << (ok ? texto("Cancelamento enviado à sessão.", "Cancel request sent to session.")
                                 : texto("Nenhuma operação ativa para cancelar.", "No active operation to cancel.")) << '\n';
        drenar(150);
    }

    void reiniciar() {
        bancada_.reiniciar();
        p_.terminal.pulso(texto("Esquema, dados, configurações e sessões A/B restaurados do zero",
                                "Schema, data, settings, and sessions A/B restored from scratch"));
    }

    Fluxo comando(const std::string& baixa) {
        if (umDe(baixa, {"/voltar", "/back", "/sair", "/quit"})) {
            return Fluxo::voltar;
        }
        if (umDe(baixa, {"/limpar", "/clear"})) {
            limparTela();
        } else if (umDe(baixa, {"/a", "/b"})) {
            ativa_ = baixa == "/a" ? SessaoCronos::a : SessaoCronos::b;
        } else if (umDe(baixa, {"/locks", "/bloqueios"})) {
            bloqueios();
        } else if (umDe(baixa, {"/cancelar a", "/cancel a", "/cancelar b", "/cancel b"})) {
            cancelar(baixa.back() == 'a' ? SessaoCronos::a : SessaoCronos::b);
        } else if (umDe(baixa, {"/receitas", "/recipes", "/ajuda", "/help"})) {
            mostrarReceitasCronos(p_.terminal);
        } else if (baixa == "/reset") {
            reiniciar();
        } else {
            return Fluxo::naoEraComando;
        }
        return Fluxo::seguir;
    }

    void avisarEspera(SessaoCronos alvo) const {
        const std::string nome = rotuloDaSessao(alvo);
        const std::string outra = alvo == SessaoCronos::a ? "B" : "A";
        std::cout << "  " << p_.terminal.cor(
            mensagem("[" + nome + "] Aguardando bloqueio em segundo plano... opere a sessão " + outra
                     + ", inspecione com /locks ou cancele com /cancelar " + minusculas(nome) + ".",
                     "[" + nome + "] Waiting on lock in background... use session " + outra
                     + ", inspect with /locks, or cancel with /cancel " + minusculas(nome) + "."),
            "1;93") << '\n';
    }

    void executar(std::string_view linha) {
        const auto [alvo, sql] = separarPrefixoDaSessao(linha, ativa_);
        if (sql.empty()) {
            return;
        }
        try {
            if (const auto res = bancada_.executarOuAguardar(alvo, sql, 450)) {
                exibir(alvo, *res);
            } else {
                avisarEspera(alvo);
            }
            drenar(150);
        } catch (const std::exception& e) {
            erro(e);
        }
    }

    Partida& p_;
    BancadaCronos bancada_;
    SessaoCronos ativa_ = SessaoCronos::a;
};

bool abrirBancadaLivreCronos(Partida& p) {
    try {
        ConsoleCronos console(p);
        return console.rodar();
    } catch (const std::exception& erro) {
        std::cerr << "  " << limpo(erro.what()) << '\n';
        return true;
    }
}
}

std::optional<Cena> abrirCronos(Partida& p) {
    if (p.jornada.etapasDeGenesisVencidas < etapasFundamentaisGenesis) {
        p.terminal.paragrafo(texto("Conclua Gênesis para abrir Cronos.", "Complete Genesis to unlock Cronos."));
        return std::nullopt;
    }
    auto& etapas = p.jornada.etapasDeCronosVencidas;
    const auto& licoes = idiomaAtual() == Idioma::portugues ? pt : en;
    if (etapas == static_cast<int>(licoes.size())) {
        p.terminal.paragrafo(texto("Cronos já foi concluído nesta jornada. Você pode abrir a bancada livre A/B para testar SQL concorrente manualmente.",
                                   "Cronos has been completed in this journey. You can open the free A/B console to test concurrent SQL manually."));
        const auto escolha = p.terminal.ler(texto("Digite lab para bancada livre A/B (Enter volta)> ",
                                                  "Type lab for the free A/B console (Enter goes back)> "));
        if (!escolha) {
            return Cena::sair;
        }
        const auto cmd = minusculas(aparar(*escolha));
        if (cmd == "lab" || cmd == "livre" || cmd == "free" || cmd == "ab" || cmd == "1") {
            return abrirBancadaLivreCronos(p) ? Cena::mapa : Cena::sair;
        }
        return std::nullopt;
    }
    while (etapas < static_cast<int>(licoes.size())) {
        const auto& licao = licoes.at(etapas);
        p.terminal.titulo(licao.titulo);
        p.terminal.paragrafo(licao.cenario);
        std::cout << licao.opcoes << '\n';
        const auto entrada = p.terminal.ler(texto("Preveja o resultado (1–3, lab abre bancada A/B, Enter volta)> ",
                                                  "Predict the result (1–3, lab opens A/B console, Enter goes back)> "));
        if (!entrada) {
            return Cena::sair;
        }
        const auto resposta = aparar(*entrada);
        if (resposta.empty()) {
            return Cena::mapa;
        }
        const auto baixa = minusculas(resposta);
        if (baixa == "lab" || baixa == "livre" || baixa == "free" || baixa == "ab") {
            if (!abrirBancadaLivreCronos(p)) {
                return Cena::sair;
            }
            continue;
        }
        if (resposta.size() != 1 || resposta.front() < '1' || resposta.front() > '3') {
            continue;
        }
        try {
            tabela(p.terminal, executarExperimentoCronos(p.conexao, static_cast<ExperimentoCronos>(etapas)));
        } catch (const std::exception& erro) {
            std::cerr << "  " << limpo(erro.what()) << '\n';
            return Cena::mapa;
        }
        p.terminal.paragrafo(licao.conclusao);
        if (resposta.front() == licao.resposta) {
            ++etapas;
            p.salvar();
            p.terminal.pulso(texto("Previsão confirmada", "Prediction confirmed"));
            if (etapas == etapasFundamentaisCronos) {
                p.terminal.paragrafo(texto("Leviatã disponível. Você pode continuar com os experimentos avançados ou voltar ao mapa.",
                                          "Leviathan is available. Continue with the advanced experiments or return to the map."));
            }
        } else {
            p.terminal.paragrafo(texto("Use a observação das duas sessões e tente novamente.", "Use what you observed in the two sessions and try again."));
        }
    }
    p.terminal.pulso(texto("Cronos concluído", "Cronos complete"));
    return Cena::mapa;
}
