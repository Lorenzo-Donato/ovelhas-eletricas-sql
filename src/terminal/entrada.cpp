#include "terminal/terminal.hpp"
#include "i18n/idioma.hpp"

#include <histedit.h>

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <iostream>

#ifdef _WIN32
#include <io.h>
#else
#include <csignal>
#include <signal.h>
#include <unistd.h>
#endif

namespace {
bool tty() {
#ifdef _WIN32
    return _isatty(_fileno(stdin)) && _isatty(_fileno(stdout));
#else
    return isatty(STDIN_FILENO) && isatty(STDOUT_FILENO);
#endif
}

constexpr std::array atalhosPt{
    "/editor", "/editar", "/rodar", "/rascunho", "/dados", "/dica", "/licao", "/conversar", "/modelo",
    "/preencher", "/checar", "/plano", "/reiniciar", "/voltar", "/salvar", "/comandos", "/sair", "/guia",
};
constexpr std::array atalhosEn{
    "/editor", "/edit", "/run", "/draft", "/data", "/hint", "/lesson", "/talk", "/solution",
    "/fill", "/check", "/plan", "/reset", "/back", "/save", "/help", "/quit", "/guide",
};
constexpr std::array termosSql{
    "SELECT", "FROM", "WHERE", "JOIN", "ORDER BY", "GROUP BY", "HAVING", "LIMIT", "WITH",
    "CREATE", "ALTER", "INSERT", "UPDATE", "DELETE", "EXPLAIN", "BEGIN", "COMMIT", "ROLLBACK"
};

unsigned char completar(EditLine* el, int) {
    const auto* linha = el_line(el);
    const std::string_view prefixo(linha->buffer, static_cast<std::size_t>(linha->cursor - linha->buffer));
    const auto espaco = prefixo.find_last_of(" \t\n");
    const auto palavra = prefixo.substr(espaco == prefixo.npos ? 0 : espaco + 1);
    if (palavra.empty()) {
        return CC_REFRESH_BEEP;
    }
    const auto chave = minusculas(std::string(palavra));
    std::string complemento;
    unsigned int coincidencias = 0;
    const auto comparar = [&](std::string_view candidato) {
        if (!minusculas(std::string(candidato)).starts_with(chave)) {
            return;
        }
        const auto sufixo = candidato.substr(palavra.size());
        if (coincidencias++ == 0) {
            complemento = sufixo;
        } else {
            const auto fim = std::mismatch(complemento.begin(), complemento.end(), sufixo.begin(), sufixo.end());
            complemento.erase(fim.first, complemento.end());
        }
    };
    if (palavra.starts_with('/')) {
        std::ranges::for_each(idiomaAtual() == Idioma::ingles ? atalhosEn : atalhosPt, comparar);
    } else {
        std::ranges::for_each(termosSql, comparar);
    }
    if (coincidencias == 1) {
        complemento += ' ';
    }
    if (complemento.empty()) {
        return CC_REFRESH_BEEP;
    }
    return el_insertstr(el, complemento.c_str()) == 0 ? CC_REFRESH : CC_ERROR;
}
}

struct Terminal::Edicao {
    using Historico = std::unique_ptr<History, decltype(&history_end)>;
    std::array<Historico, 4> historicos{{
        {history_init(), history_end}, {history_init(), history_end},
        {history_init(), history_end}, {history_init(), history_end}
    }};
    std::unique_ptr<EditLine, decltype(&el_end)> editor{el_init("ovelhas", stdin, stdout, stderr), el_end};
    std::string prompt;
    bool cancelado = false;
    bool canceladoVazio = false;
    bool podeCompletar = true;

    Edicao() {
        if (!editor || std::ranges::any_of(historicos, [](const auto& h) { return !h; })) {
            editor.reset();
            return;
        }
        for (auto& h : historicos) {
            HistEvent evento{};
            history(h.get(), &evento, H_SETSIZE, 160);
            history(h.get(), &evento, H_SETUNIQUE, 1);
        }
        el_set(editor.get(), EL_CLIENTDATA, this);
        el_set(editor.get(), EL_PROMPT, +[](EditLine* el) -> const char* {
            void* eu = nullptr;
            el_get(el, EL_CLIENTDATA, &eu);
            return static_cast<Edicao*>(eu)->prompt.c_str();
        });
        el_set(editor.get(), EL_SIGNAL, 1);
        el_set(editor.get(), EL_ADDFN, "completar-sql", texto("Completar SQL ou comando da sala", "Complete SQL or a room command").data(),
               +[](EditLine* el, int tecla) -> unsigned char {
                   void* eu = nullptr;
                   el_get(el, EL_CLIENTDATA, &eu);
                   return static_cast<Edicao*>(eu)->podeCompletar ? completar(el, tecla) : CC_NORM;
               });
        // Como no psql, Ctrl-C descarta a linha em vez de encerrar o jogo. Durante a edição
        // o terminal não gera SIGINT; a tecla chega como caractere e cai nesta função.
        el_set(editor.get(), EL_SETTY, "-d", "-isig", nullptr);
        el_set(editor.get(), EL_ADDFN, "cancelar-linha", texto("Descartar a linha", "Discard the line").data(),
               +[](EditLine* el, int) -> unsigned char {
                   void* eu = nullptr;
                   el_get(el, EL_CLIENTDATA, &eu);
                   auto& edicao = *static_cast<Edicao*>(eu);
                   const auto* linha = el_line(el);
                   edicao.cancelado = true;
                   edicao.canceladoVazio = linha->lastchar == linha->buffer;
                   std::fputs("^C", stdout);
                   return CC_NEWLINE;
               });
    }

    History* historico(Canal canal) {
        return historicos.at(static_cast<std::size_t>(canal)).get();
    }
};

Terminal::Terminal(bool animar)
    : interativo_(tty()), cores_(interativo_ && !std::getenv("NO_COLOR")),
      animar_(interativo_ && animar) {
    if (interativo_) {
        edicao_ = std::make_unique<Edicao>();
        if (!edicao_->editor) {
            edicao_.reset();
        }
    }
#ifndef _WIN32
    if (edicao_) {
        // Fora do prompt (enquanto o PostgreSQL responde), Ctrl-C é ignorado: o statement_timeout
        // de 4 s já encerra consultas longas, e o jogo não perde a sessão.
        struct sigaction acao{};
        acao.sa_handler = +[](int) {};
        sigemptyset(&acao.sa_mask);
        acao.sa_flags = SA_RESTART;
        sigaction(SIGINT, &acao, nullptr);
    }
#endif
    const char* modo = std::getenv("OVE_MODO");
    modoVi(modo && std::string_view(modo) == "vi");
}

Terminal::~Terminal() = default;

void Terminal::modoVi(bool ativo) {
    if (!edicao_) {
        return;
    }
    auto* el = edicao_->editor.get();
    el_set(el, EL_EDITOR, ativo ? "vi" : "emacs");
    el_set(el, EL_BIND, "-k", "up", "ed-prev-history", nullptr);
    el_set(el, EL_BIND, "-k", "down", "ed-next-history", nullptr);
    el_set(el, EL_BIND, "^I", "completar-sql", nullptr);
    el_set(el, EL_BIND, "^C", "cancelar-linha", nullptr);
    el_set(el, EL_BIND, "-a", "^C", "cancelar-linha", nullptr);
}

std::optional<std::string> Terminal::ler(std::string_view prompt, Canal canal, bool* cancelado, bool completar) {
    std::string linha;
    if (cancelado) {
        *cancelado = false;
    }
    if (edicao_) {
        std::cout.flush();
        edicao_->prompt = prompt;
        edicao_->podeCompletar = completar && (canal == Canal::sql || canal == Canal::editor);
        auto* el = edicao_->editor.get();
        el_set(el, EL_HIST, history, edicao_->historico(canal));
        int bytes = 0;
        const char* lido = nullptr;
        while (true) {
            edicao_->cancelado = false;
            lido = el_gets(el, &bytes);
            // Uma linha vazia cancelada volta como NULL/0 bytes: só é fim de entrada sem o Ctrl-C.
            if (!edicao_->cancelado) {
                if (!lido || bytes <= 0) {
                    return std::nullopt;
                }
                break;
            }
            if (cancelado) {
                *cancelado = true;
                return std::string{};
            }
            if (edicao_->canceladoVazio) {
                std::cout << texto("  (Ctrl-C limpa a linha. Para encerrar o jogo, use sair ou /sair.)\n",
                                   "  (Ctrl-C clears the line. To exit the game, use quit or /quit.)\n") << std::flush;
            }
        }
        linha.assign(lido, static_cast<std::size_t>(bytes));
        if (!linha.empty() && linha.back() == '\n') {
            linha.pop_back();
        }
        if (!cancelado) {
            lembrar(canal, linha); // com 'cancelado', quem chama guarda a instrução inteira
        }
    } else if (!(std::cout << prompt && std::getline(std::cin, linha))) {
        return std::nullopt;
    }
    return linha;
}

void Terminal::lembrar(Canal canal, std::string_view linha) {
    if (edicao_ && !aparar(linha).empty()) {
        const auto historico = std::string(linha) + '\n';
        HistEvent evento{};
        history(edicao_->historico(canal), &evento, H_ENTER, historico.c_str());
    }
}

void Terminal::esquecer() {
    if (edicao_) {
        for (const auto& h : edicao_->historicos) {
            HistEvent evento{};
            history(h.get(), &evento, H_CLEAR);
        }
    }
}
