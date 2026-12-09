#include "terminal/terminal.hpp"
#include "nucleo/interrupcao.hpp"
#include "i18n/idioma.hpp"

#include <cerrno>
#include <csignal>
#include <cstdlib>
#include <iostream>
#include <string>

#include <poll.h>
#include <signal.h>
#include <unistd.h>

// Versão Android: dispensa libedit e lê linhas UTF-8 direto do PTY gerenciado pelo app.
namespace {
bool tty() {
    return isatty(STDIN_FILENO) && isatty(STDOUT_FILENO);
}
}

struct Terminal::Edicao {
    std::string pendente;
};

Terminal::Terminal(bool animar)
    : edicao_(std::make_unique<Edicao>()),
      interativo_(tty()),
      cores_(interativo_ && !std::getenv("NO_COLOR")),
      animar_(interativo_ && animar) {
    if (interativo_) {
        // Sem SA_RESTART para que Ctrl-C acorde tanto o poll da libpq quanto a leitura do prompt.
        struct sigaction acao{};
        acao.sa_handler = +[](int) { pg::pedirInterrupcao(); };
        sigemptyset(&acao.sa_mask);
        acao.sa_flags = 0;
        sigaction(SIGINT, &acao, nullptr);
    }
}

Terminal::~Terminal() = default;

void Terminal::modoVi(bool) {}

void Terminal::definirCatalogo(ProvedorCatalogo, ProvedorStringsConformes) {}

bool Terminal::entradaPendente() const {
    if (!interativo_) {
        return false;
    }
    if (edicao_ && !edicao_->pendente.empty()) {
        return true;
    }
    pollfd teclado{STDIN_FILENO, POLLIN, 0};
    return poll(&teclado, 1, 0) > 0 && (teclado.revents & POLLIN) != 0;
}

namespace {
std::string_view nomeDoCanal(Canal canal) {
    switch (canal) {
        case Canal::mapa: return "mapa";
        case Canal::sql: return "sql";
        case Canal::campo: return "campo";
        case Canal::editor: return "editor";
    }
    return "mapa";
}
}

std::optional<std::string> Terminal::ler(std::string_view prompt, Canal canal, bool* cancelado, bool) {
    pg::consumirInterrupcao();
    if (cancelado) {
        *cancelado = false;
    }
    if (!interativo_) {
        std::string linha;
        if (!(std::cout << prompt << std::flush && std::getline(std::cin, linha))) {
            return std::nullopt;
        }
        if (!linha.empty() && linha.back() == '\r') {
            linha.pop_back();
        }
        return linha;
    }

    auto& buf = edicao_->pendente;
    // O app troca a bancada tátil conforme o tipo de entrada: SQL, escolha ou comando do mapa.
    evento("prompt", nomeDoCanal(canal));
    std::cout << prompt << std::flush;
    while (true) {
        if (const auto quebra = buf.find('\n'); quebra != buf.npos) {
            std::string linha = buf.substr(0, quebra);
            buf.erase(0, quebra + 1);
            if (!linha.empty() && linha.back() == '\r') {
                linha.pop_back();
            }
            return linha;
        }

        char bloco[1024];
        const ssize_t lidos = read(STDIN_FILENO, bloco, sizeof(bloco));
        if (lidos > 0) {
            buf.append(bloco, static_cast<std::size_t>(lidos));
            continue;
        }
        if (lidos == 0) {
            if (!buf.empty()) {
                std::string linha = std::move(buf);
                buf.clear();
                if (!linha.empty() && linha.back() == '\r') {
                    linha.pop_back();
                }
                return linha;
            }
            return std::nullopt;
        }
        if (errno == EINTR) {
            if (pg::consumirInterrupcao()) {
                const bool vazio = buf.empty();
                buf.clear();
                std::cout << "^C\n" << std::flush;
                if (cancelado) {
                    *cancelado = true;
                    return std::string{};
                }
                if (vazio) {
                    std::cout << texto("  (Ctrl-C limpa a linha. Para encerrar o jogo, use sair ou /sair.)\n",
                                       "  (Ctrl-C clears the line. To exit the game, use quit or /quit.)\n");
                }
                std::cout << prompt << std::flush;
            }
            continue;
        }
        return std::nullopt;
    }
}

void Terminal::lembrar(Canal, std::string_view) {}

void Terminal::esquecer() {}
