#include "terminal/terminal.hpp"

#include <algorithm>
#include <chrono>
#include <cctype>
#include <cstdint>
#include <cstdlib>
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

namespace {
// Retorna o comprimento apenas para codificações UTF-8 canônicas de valores escalares.
std::size_t lerUtf8(std::string_view v, std::uint32_t& ponto) {
    const auto primeiro = static_cast<unsigned char>(v.front());
    const std::size_t n = primeiro < 0x80 ? 1 : primeiro < 0xc2 ? 0
        : primeiro < 0xe0 ? 2 : primeiro < 0xf0 ? 3 : primeiro <= 0xf4 ? 4 : 0;
    if (n == 0 || n > v.size()) {
        return 0;
    }
    ponto = n == 1 ? primeiro : primeiro & (0x7fu >> n);
    for (std::size_t i = 1; i < n; ++i) {
        const auto byte = static_cast<unsigned char>(v[i]);
        if ((byte & 0xc0) != 0x80) {
            return 0;
        }
        ponto = (ponto << 6) | (byte & 0x3f);
    }
    constexpr std::uint32_t minimo[] = {0, 0, 0x80, 0x800, 0x10000};
    return ponto < minimo[n] || ponto > 0x10ffff || (ponto >= 0xd800 && ponto <= 0xdfff) ? 0 : n;
}

bool controleDeSaida(std::uint32_t ponto) {
    return ponto < 0x20 || (ponto >= 0x7f && ponto <= 0x9f)
        || ponto == 0x061c || ponto == 0x200b || ponto == 0x200e || ponto == 0x200f
        || (ponto >= 0x2028 && ponto <= 0x202e) || (ponto >= 0x2060 && ponto <= 0x206f)
        || ponto == 0xfeff || (ponto >= 0xe0000 && ponto <= 0xe007f);
}

std::size_t larguraPonto(std::uint32_t ponto) {
    if (ponto == 0 || controleDeSaida(ponto) || (ponto >= 0x0300 && ponto <= 0x036f)
        || (ponto >= 0xfe00 && ponto <= 0xfe0f)) {
        return 0;
    }
    if ((ponto >= 0x1100 && ponto <= 0x115f) || (ponto >= 0x2e80 && ponto <= 0xa4cf && ponto != 0x303f)
        || (ponto >= 0xac00 && ponto <= 0xd7a3) || (ponto >= 0xf900 && ponto <= 0xfaff)
        || (ponto >= 0xfe10 && ponto <= 0xfe6f) || (ponto >= 0xff01 && ponto <= 0xff60)
        || (ponto >= 0x1f300 && ponto <= 0x1faff)) {
        return 2;
    }
    return 1;
}
}

std::string limpo(std::string_view v, bool multilinha) {
    std::string saida;
    saida.reserve(v.size());
    while (!v.empty()) {
        std::uint32_t ponto = 0;
        const auto n = lerUtf8(v, ponto);
        if (n == 0) {
            saida += "�";
            v.remove_prefix(1);
            continue;
        }
        if (ponto == '\r') {
            saida += "\\r";
        } else if (!multilinha && (ponto == '\n' || ponto == '\t')) {
            saida += ponto == '\n' ? "\\n" : "\\t";
        } else if (controleDeSaida(ponto) && ponto != '\n' && ponto != '\t') {
            saida += '?';
        } else {
            saida.append(v.substr(0, n));
        }
        v.remove_prefix(n);
    }
    return saida;
}

std::size_t largura(std::string_view v) {
    std::size_t colunas = 0;
    while (!v.empty()) {
        std::uint32_t ponto = 0;
        const auto n = lerUtf8(v, ponto);
        if (n == 0) {
            ++colunas;
            v.remove_prefix(1);
        } else {
            colunas += larguraPonto(ponto);
            v.remove_prefix(n);
        }
    }
    return colunas;
}

std::string cortar(std::string_view v, std::size_t max) {
    if (largura(v) <= max) {
        return std::string(v);
    }
    if (max < 4) {
        return std::string(max, '.');
    }
    std::size_t colunas = 0;
    std::size_t fim = 0;
    while (fim < v.size()) {
        std::uint32_t ponto = 0;
        const auto n = lerUtf8(v.substr(fim), ponto);
        const auto passo = n == 0 ? 1 : n;
        const auto w = n == 0 ? 1 : larguraPonto(ponto);
        if (colunas + w > max - 3) {
            break;
        }
        colunas += w;
        fim += passo;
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
    // Cada linha do texto é um parágrafo próprio: uma quebra explícita nunca vira "palavra".
    if (const auto quebra = texto.find('\n'); quebra != texto.npos) {
        if (quebra == 0) {
            std::cout << '\n';
        } else {
            paragrafo(texto.substr(0, quebra), recuo);
        }
        paragrafo(texto.substr(quebra + 1), recuo);
        return;
    }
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

void Terminal::limpar() const {
    if (interativo_) {
        std::cout << "\033[2J\033[H" << std::flush;
    } else {
        std::cout << "\n---\n";
    }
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

namespace {
bool eventosLigados() {
    static const bool ligados = [] {
        const char* valor = std::getenv("OVE_EVENTOS");
        return valor && std::string_view(valor) == "1";
    }();
    return ligados;
}
}

void Terminal::evento(std::string_view chave, std::string_view valor) const {
    if (!interativo_ || !eventosLigados()) {
        return;
    }
    std::string seguro;
    seguro.reserve(valor.size());
    for (const char c : valor) {
        if (c == '\n' || c == '\r' || c == '\t') {
            seguro += ' ';
        } else if (c != '\a' && c != '\033') {
            seguro += c;
        }
    }
    std::cout << "\033]7770;" << chave << '=' << seguro << '\a' << std::flush;
}
