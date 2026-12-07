#include "terminal/terminal.hpp"

#include <algorithm>
#include <chrono>
#include <cctype>
#include <iostream>
#include <thread>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <sys/ioctl.h>
#include <unistd.h>
#endif

std::string aparar(std::string_view v) {
    const auto inicio = v.find_first_not_of(" \t\r\n");
    if (inicio == v.npos) {
        return {};
    }
    return std::string(v.substr(inicio, v.find_last_not_of(" \t\r\n") - inicio + 1));
}

std::string minusculas(std::string v) {
    // ASCII e as maiúsculas acentuadas do Latin-1 em UTF-8 (À a Þ, menos ×): "REVISÃO" vira "revisão".
    for (std::size_t i = 0; i < v.size(); ++i) {
        const auto c = static_cast<unsigned char>(v[i]);
        if (c >= 'A' && c <= 'Z') {
            v[i] = static_cast<char>(c + ('a' - 'A'));
        } else if (c == 0xC3 && i + 1 < v.size()) {
            const auto prox = static_cast<unsigned char>(v[i + 1]);
            if (prox >= 0x80 && prox <= 0x9E && prox != 0x97) {
                v[i + 1] = static_cast<char>(prox + 0x20);
            }
            ++i;
        }
    }
    return v;
}

std::string limpo(std::string_view v) {
    std::string saida;
    for (unsigned char c : v) {
        switch (c) {
            case '\n': saida += "\\n"; break;
            case '\r': saida += "\\r"; break;
            case '\t': saida += "\\t"; break;
            default: saida += (c < 32 || c == 127) ? '?' : static_cast<char>(c);
        }
    }
    return saida;
}

std::size_t largura(std::string_view v) {
    return std::ranges::count_if(v, [](unsigned char c) { return (c & 0xc0) != 0x80; });
}

std::string cortar(std::string_view v, std::size_t max) {
    if (largura(v) <= max) {
        return std::string(v);
    }
    if (max < 4) {
        return std::string(max, '.');
    }
    std::size_t caracteres = 0;
    std::size_t fim = 0;
    while (fim < v.size()) {
        if ((static_cast<unsigned char>(v[fim]) & 0xc0) != 0x80 && caracteres++ == max - 3) {
            break;
        }
        ++fim;
    }
    return std::string(v.substr(0, fim)) + "...";
}

int Terminal::colunas() const {
#ifndef _WIN32
    winsize dimensoes{};
    if (interativo_ && ioctl(STDOUT_FILENO, TIOCGWINSZ, &dimensoes) == 0 && dimensoes.ws_col > 0) {
        return std::clamp<int>(dimensoes.ws_col, 25, 110);
    }
#else
    CONSOLE_SCREEN_BUFFER_INFO tela{};
    if (interativo_ && GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &tela)) {
        return std::clamp<int>(tela.srWindow.Right - tela.srWindow.Left + 1, 25, 110);
    }
#endif
    return 78;
}

std::string Terminal::cor(std::string_view texto, std::string_view estilo) const {
    if (!cores_) {
        return std::string(texto);
    }
    return "\033[" + std::string(estilo) + "m" + std::string(texto) + "\033[0m";
}

void Terminal::titulo(std::string_view texto) const {
    std::cout << '\n' << cor(texto, "1;96") << '\n';
}

void Terminal::paragrafo(std::string_view texto, std::size_t recuo) const {
    const auto margem = std::string(recuo, ' ');
    const auto max = static_cast<std::size_t>(colunas() - 2) - std::min<std::size_t>(recuo, 12);
    while (!texto.empty()) {
        std::cout << margem;
        if (largura(texto) <= max) {
            std::cout << texto << '\n';
            break;
        }
        auto fim = texto.find(' ');
        while (fim != texto.npos) {
            const auto seguinte = texto.find(' ', fim + 1);
            if (seguinte == texto.npos || largura(texto.substr(0, seguinte)) > max) {
                break;
            }
            fim = seguinte;
        }
        if (fim == texto.npos) {
            std::cout << texto << '\n';
            break;
        }
        std::cout << texto.substr(0, fim) << '\n';
        texto.remove_prefix(fim + 1);
    }
}

void Terminal::pulso(std::string_view texto) const {
    if (animar_) {
        using namespace std::chrono_literals;
        for (const auto* quadro : {"[.  ]", "[.. ]", "[...]", "[ * ]"}) {
            std::cout << '\r' << quadro << ' ' << texto << std::flush;
            std::this_thread::sleep_for(55ms);
        }
        std::cout << '\r';
    }
    std::cout << cor("[ * ]", "1;92") << ' ' << texto << '\n';
}

void Terminal::animar(std::span<const std::string> quadros, int intervaloMs, std::string_view estilo) const {
    // Cada linha apaga o resto da linha anterior (\033[K), para quadros de larguras diferentes.
    const auto desenhar = [&](std::string_view quadro, bool limpar) {
        std::size_t linhas = 0;
        while (true) {
            const auto fim = quadro.find('\n');
            const auto linha = quadro.substr(0, fim);
            std::cout << (estilo.empty() ? std::string(linha) : cor(linha, estilo)) << (limpar ? "\033[K\n" : "\n");
            ++linhas;
            if (fim == quadro.npos) {
                return linhas;
            }
            quadro.remove_prefix(fim + 1);
        }
    };
    if (quadros.empty()) {
        return;
    }
    if (!animar_) {
        desenhar(quadros.back(), false);
        return;
    }
    std::size_t anteriores = 0;
    for (const auto& quadro : quadros) {
        if (anteriores > 0) {
            std::cout << "\033[" << anteriores << "A\r";
        }
        anteriores = desenhar(quadro, true);
        std::cout << std::flush;
        std::this_thread::sleep_for(std::chrono::milliseconds(intervaloMs));
    }
}
