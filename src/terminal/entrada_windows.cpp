// Entrada do terminal no Windows. A versão POSIX (entrada.cpp) usa a libedit, que não
// existe no Windows; aqui o próprio console edita a linha (setas, ↑/↓ e F7 para o
// histórico) e a leitura usa ReadConsoleW, para que acentos cheguem certos em UTF-8.
#include "terminal/terminal.hpp"
#include "i18n/idioma.hpp"

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <iostream>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <io.h>
#include <windows.h>

namespace {
std::atomic<bool> ctrlC{false};

BOOL WINAPI aoCtrlC(DWORD evento) {
    // Como no psql, Ctrl-C descarta a linha em vez de encerrar o jogo.
    if (evento == CTRL_C_EVENT) {
        ctrlC = true;
        return TRUE;
    }
    return FALSE;
}

std::string paraUtf8(std::wstring_view texto) {
    if (texto.empty()) {
        return {};
    }
    const int tamanho = WideCharToMultiByte(CP_UTF8, 0, texto.data(), static_cast<int>(texto.size()),
                                            nullptr, 0, nullptr, nullptr);
    std::string saida(static_cast<std::size_t>(tamanho), '\0');
    WideCharToMultiByte(CP_UTF8, 0, texto.data(), static_cast<int>(texto.size()), saida.data(), tamanho,
                        nullptr, nullptr);
    return saida;
}

// Liga as sequências ANSI (cores e movimento de cursor) no console do Windows 10 e 11.
bool ligarSequenciasAnsi() {
    const HANDLE saida = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD modo = 0;
    return GetConsoleMode(saida, &modo)
        && SetConsoleMode(saida, modo | ENABLE_VIRTUAL_TERMINAL_PROCESSING | ENABLE_PROCESSED_OUTPUT);
}
}

struct Terminal::Edicao {
    HANDLE entrada = GetStdHandle(STD_INPUT_HANDLE);

    // nullopt no fim da entrada; 'cancelou' indica Ctrl-C no meio da linha.
    std::optional<std::string> lerLinha(bool& cancelou, bool& vazia) {
        std::wstring linha;
        wchar_t bloco[512];
        cancelou = false;
        ctrlC = false;
        while (true) {
            DWORD lidos = 0;
            const BOOL ok = ReadConsoleW(entrada, bloco, static_cast<DWORD>(std::size(bloco)), &lidos, nullptr);
            if (ctrlC || (!ok && GetLastError() == ERROR_OPERATION_ABORTED)) {
                cancelou = true;
                vazia = linha.empty();
                std::fputs("^C\n", stdout);
                return std::string{};
            }
            if (!ok || lidos == 0) {
                return std::nullopt;
            }
            linha.append(bloco, lidos);
            if (const auto fim = linha.find(L'\n'); fim != linha.npos) {
                linha.erase(fim);
                if (!linha.empty() && linha.back() == L'\r') {
                    linha.pop_back();
                }
                // Ctrl-Z seguido de Enter é o fim de entrada no console do Windows.
                if (linha == L"\x1a") {
                    return std::nullopt;
                }
                return paraUtf8(linha);
            }
        }
    }
};

Terminal::Terminal(bool animar)
    : interativo_(_isatty(_fileno(stdin)) && _isatty(_fileno(stdout))),
      cores_(interativo_ && !std::getenv("NO_COLOR")), animar_(interativo_ && animar) {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    if (interativo_) {
        if (!ligarSequenciasAnsi()) {
            // Consoles antigos mostrariam os códigos ANSI como texto.
            cores_ = false;
            animar_ = false;
        }
        edicao_ = std::make_unique<Edicao>();
        SetConsoleCtrlHandler(aoCtrlC, TRUE);
    }
}

Terminal::~Terminal() = default;

// O console do Windows não tem modo vi; a edição de linha é a do próprio console.
void Terminal::modoVi(bool) {}

std::optional<std::string> Terminal::ler(std::string_view prompt, Canal, bool* cancelado, bool) {
    if (cancelado) {
        *cancelado = false;
    }
    std::cout << prompt << std::flush;
    if (!edicao_) {
        std::string linha;
        if (!std::getline(std::cin, linha)) {
            return std::nullopt;
        }
        if (!linha.empty() && linha.back() == '\r') {
            linha.pop_back();
        }
        return linha;
    }
    while (true) {
        bool cancelou = false;
        bool vazia = false;
        auto linha = edicao_->lerLinha(cancelou, vazia);
        if (!cancelou) {
            return linha;
        }
        if (cancelado) {
            *cancelado = true;
            return std::string{};
        }
        if (vazia) {
            std::cout << texto("  (Ctrl-C limpa a linha. Para encerrar o jogo, use sair ou /sair.)\n",
                               "  (Ctrl-C clears the line. To exit the game, use quit or /quit.)\n");
        }
        std::cout << prompt << std::flush;
    }
}

// O histórico de ↑/↓ é o do próprio console.
void Terminal::lembrar(Canal, std::string_view) {}

void Terminal::esquecer() {}
