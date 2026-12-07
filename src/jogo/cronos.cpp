#include "campanha/genesis.hpp"
#include "jogo/partida.hpp"
#include "sql/cronos.hpp"
#include "terminal/resultado.hpp"

#include <array>
#include <iostream>

namespace {
struct LicaoCronos {
    std::string_view titulo;
    std::string_view cenario;
    std::string_view opcoes;
    std::string_view conclusao;
    char resposta;
};

constexpr std::array<LicaoCronos, 4> pt{{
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
}};
}

std::optional<Cena> abrirCronos(Partida& p) {
    if (p.jornada.etapasDeGenesisVencidas != etapasDeGenesis) {
        p.terminal.paragrafo(texto("Conclua Gênesis para abrir Cronos.", "Complete Genesis to unlock Cronos."));
        return std::nullopt;
    }
    auto& etapas = p.jornada.etapasDeCronosVencidas;
    const auto& licoes = idiomaAtual() == Idioma::portugues ? pt : en;
    if (etapas == static_cast<int>(licoes.size())) {
        p.terminal.paragrafo(texto("Cronos já foi concluído nesta jornada.", "Cronos has been completed in this journey."));
        return std::nullopt;
    }
    while (etapas < static_cast<int>(licoes.size())) {
        const auto& licao = licoes.at(etapas);
        p.terminal.titulo(licao.titulo);
        p.terminal.paragrafo(licao.cenario);
        std::cout << licao.opcoes << '\n';
        const auto entrada = p.terminal.ler(texto("Preveja o resultado (1–3, Enter volta)> ", "Predict the result (1–3, Enter goes back)> "));
        if (!entrada) {
            return Cena::sair;
        }
        const auto resposta = aparar(*entrada);
        if (resposta.empty()) {
            return Cena::mapa;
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
        } else {
            p.terminal.paragrafo(texto("Use a observação das duas sessões e tente novamente.", "Use what you observed in the two sessions and try again."));
        }
    }
    p.terminal.pulso(texto("Cronos concluído", "Cronos complete"));
    return Cena::mapa;
}
