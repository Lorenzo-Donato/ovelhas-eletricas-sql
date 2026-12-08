#include "terminal/terminal.hpp"
#include "nucleo/interrupcao.hpp"
#include "nucleo/limites.hpp"
#include "terminal/completar.hpp"
#include "i18n/idioma.hpp"

#include <windows.h>

#include <algorithm>
#include <array>
#include <cstdlib>
#include <iostream>
#include <vector>

// Versão Windows da entrada. Não há libedit no Windows: um editor de linha pequeno, sobre a
// API do console, oferece o essencial do jogo (setas, histórico por canal, Tab, Ctrl-C).
namespace {
constexpr std::size_t tamanhoHistorico = 160;

bool console(DWORD qual) {
    DWORD modo = 0;
    return GetConsoleMode(GetStdHandle(qual), &modo) != 0;
}

std::wstring largo(std::string_view texto) {
    if (texto.empty()) {
        return {};
    }
    const int n = MultiByteToWideChar(CP_UTF8, 0, texto.data(), static_cast<int>(texto.size()), nullptr, 0);
    if (n <= 0) {
        return {};
    }
    std::wstring resultado(static_cast<std::size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, texto.data(), static_cast<int>(texto.size()), resultado.data(), n);
    return resultado;
}

std::string estreito(std::wstring_view texto) {
    if (texto.empty()) {
        return {};
    }
    const int n = WideCharToMultiByte(CP_UTF8, 0, texto.data(), static_cast<int>(texto.size()), nullptr, 0, nullptr, nullptr);
    if (n <= 0) {
        return {};
    }
    std::string resultado(static_cast<std::size_t>(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, texto.data(), static_cast<int>(texto.size()), resultado.data(), n, nullptr, nullptr);
    return resultado;
}

std::wstring paraExibicao(std::wstring texto) {
    std::ranges::replace(texto, L'\n', L'\u21B5');
    std::ranges::replace(texto, L'\r', L'\u21B5');
    return largo(limpo(estreito(texto)));
}

long celulas(std::wstring_view texto) {
    return static_cast<long>(largura(estreito(texto)));
}

BOOL WINAPI sinalizarCtrlC(DWORD evento) {
    if (evento == CTRL_C_EVENT || evento == CTRL_BREAK_EVENT) {
        pg::pedirInterrupcao();
        return TRUE;
    }
    return FALSE;
}

enum class Fim { linha, cancelada, entrada };
}

struct Terminal::Edicao {
    HANDLE entrada = GetStdHandle(STD_INPUT_HANDLE);
    HANDLE saida = GetStdHandle(STD_OUTPUT_HANDLE);
    std::array<std::vector<std::string>, 4> historicos;
    ProvedorCatalogo catalogo;
    ProvedorStringsConformes stringsConformes;

    std::vector<std::string>& historico(Canal canal) {
        return historicos.at(static_cast<std::size_t>(canal));
    }

    void escrever(std::wstring_view texto) const {
        DWORD escritos = 0;
        WriteConsoleW(saida, texto.data(), static_cast<DWORD>(texto.size()), &escritos, nullptr);
    }

    int largura() const {
        CONSOLE_SCREEN_BUFFER_INFO info{};
        if (!GetConsoleScreenBufferInfo(saida, &info) || info.dwSize.X < 2) {
            return 80;
        }
        return info.dwSize.X;
    }

    int coluna() const {
        CONSOLE_SCREEN_BUFFER_INFO info{};
        return GetConsoleScreenBufferInfo(saida, &info) ? info.dwCursorPosition.X : 0;
    }

    // Lê uma linha já com o prompt na tela. Redesenha com sequências VT relativas, que
    // continuam certas quando a linha quebra ou a tela rola.
    Fim ler(std::wstring& buffer, std::vector<std::string>& lista, Canal canal, bool podeCompletar) {
        DWORD modoOriginal = 0;
        GetConsoleMode(entrada, &modoOriginal);
        SetConsoleMode(entrada, (modoOriginal | ENABLE_EXTENDED_FLAGS) &
                                    ~(ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT | ENABLE_PROCESSED_INPUT | ENABLE_VIRTUAL_TERMINAL_INPUT));
        const long inicio = coluna();
        std::size_t cursor = 0;
        long linhaDoCursor = 0;
        std::size_t posicaoHistorico = lista.size();
        std::wstring rascunho;

        const auto desenhar = [&] {
            const long w = largura();
            std::wstring saidaVt;
            if (linhaDoCursor > 0) {
                saidaVt += L"\x1b[" + std::to_wstring(linhaDoCursor) + L"A";
            }
            saidaVt += L"\r";
            if (inicio > 0) {
                saidaVt += L"\x1b[" + std::to_wstring(inicio) + L"C";
            }
            const auto visivel = paraExibicao(buffer);
            saidaVt += visivel;
            saidaVt += L"\x1b[J";
            const long fim = inicio + celulas(visivel);
            if (fim > 0 && fim % w == 0) {
                saidaVt += L"\r\n"; // sai da quebra pendente na última coluna
            }
            const long alvo = inicio + celulas(paraExibicao(buffer.substr(0, cursor)));
            const long linhaFim = fim / w;
            linhaDoCursor = alvo / w;
            if (linhaFim > linhaDoCursor) {
                saidaVt += L"\x1b[" + std::to_wstring(linhaFim - linhaDoCursor) + L"A";
            }
            saidaVt += L"\r";
            if (alvo % w > 0) {
                saidaVt += L"\x1b[" + std::to_wstring(alvo % w) + L"C";
            }
            escrever(saidaVt);
        };

        Fim fim = Fim::entrada;
        bool sujo = false;
        while (true) {
            // Numa colagem chegam muitas teclas de uma vez: redesenha só quando a fila esvazia.
            DWORD pendentes = 0;
            if (sujo && (!GetNumberOfConsoleInputEvents(entrada, &pendentes) || pendentes == 0)) {
                desenhar();
                sujo = false;
            }
            INPUT_RECORD registro{};
            DWORD lidos = 0;
            if (!ReadConsoleInputW(entrada, &registro, 1, &lidos) || lidos == 0) {
                fim = Fim::entrada;
                break;
            }
            if (registro.EventType != KEY_EVENT || !registro.Event.KeyEvent.bKeyDown) {
                continue;
            }
            const auto& tecla = registro.Event.KeyEvent;
            const wchar_t c = tecla.uChar.UnicodeChar;
            const bool ctrl = (tecla.dwControlKeyState & (LEFT_CTRL_PRESSED | RIGHT_CTRL_PRESSED)) != 0;
            const int repeticoes = std::max<int>(1, tecla.wRepeatCount);
            if (tecla.wVirtualKeyCode == VK_RETURN || c == L'\r' || c == L'\n') {
                cursor = buffer.size();
                desenhar();
                escrever(L"\r\n");
                fim = Fim::linha;
                break;
            }
            if (c == 3) { // Ctrl-C
                cursor = buffer.size();
                desenhar();
                escrever(L"^C\r\n");
                fim = Fim::cancelada;
                break;
            }
            if ((c == 4 || c == 26) && buffer.empty()) { // Ctrl-D ou Ctrl-Z numa linha vazia
                escrever(L"\r\n");
                fim = Fim::entrada;
                break;
            }
            for (int r = 0; r < repeticoes; ++r) {
                switch (tecla.wVirtualKeyCode) {
                case VK_LEFT:
                    if (cursor > 0) {
                        --cursor;
                        if (cursor > 0 && buffer[cursor] >= 0xDC00 && buffer[cursor] <= 0xDFFF) {
                            --cursor;
                        }
                    }
                    break;
                case VK_RIGHT:
                    if (cursor < buffer.size()) {
                        ++cursor;
                        if (cursor < buffer.size() && buffer[cursor] >= 0xDC00 && buffer[cursor] <= 0xDFFF) {
                            ++cursor;
                        }
                    }
                    break;
                case VK_HOME: cursor = 0; break;
                case VK_END: cursor = buffer.size(); break;
                case VK_BACK:
                    if (cursor > 0) {
                        std::size_t de = cursor - 1;
                        if (de > 0 && buffer[de] >= 0xDC00 && buffer[de] <= 0xDFFF) {
                            --de;
                        }
                        buffer.erase(de, cursor - de);
                        cursor = de;
                    }
                    break;
                case VK_DELETE:
                    if (cursor < buffer.size()) {
                        std::size_t ate = cursor + 1;
                        if (ate < buffer.size() && buffer[ate] >= 0xDC00 && buffer[ate] <= 0xDFFF) {
                            ++ate;
                        }
                        buffer.erase(cursor, ate - cursor);
                    }
                    break;
                case VK_ESCAPE:
                    buffer.clear();
                    cursor = 0;
                    break;
                case VK_UP:
                    if (posicaoHistorico > 0) {
                        if (posicaoHistorico == lista.size()) {
                            rascunho = buffer;
                        }
                        --posicaoHistorico;
                        buffer = largo(lista[posicaoHistorico]);
                        cursor = buffer.size();
                    }
                    break;
                case VK_DOWN:
                    if (posicaoHistorico < lista.size()) {
                        ++posicaoHistorico;
                        buffer = posicaoHistorico == lista.size() ? rascunho : largo(lista[posicaoHistorico]);
                        cursor = buffer.size();
                    }
                    break;
                case VK_TAB:
                    if (podeCompletar) {
                        const auto atual = catalogo ? catalogo() : std::vector<TabelaCatalogo>{};
                        const bool conformes = stringsConformes ? stringsConformes() : true;
                        const auto resto = complemento(estreito(std::wstring_view(buffer).substr(0, cursor)),
                                                       canal, atual, conformes);
                        if (resto.empty()) {
                            escrever(L"\a");
                        } else {
                            const auto inserido = largo(resto);
                            if (buffer.size() + inserido.size() <= limiteSql) {
                                buffer.insert(cursor, inserido);
                                cursor += inserido.size();
                            }
                        }
                    }
                    break;
                default:
                    if (ctrl && (c == 1 || c == 5)) { // Ctrl-A / Ctrl-E, como no terminal
                        cursor = c == 1 ? 0 : buffer.size();
                    } else if (ctrl && c == 11) { // Ctrl-K apaga até o fim da linha
                        buffer.erase(cursor);
                    } else if (ctrl && c == 21) { // Ctrl-U apaga até o começo
                        buffer.erase(0, cursor);
                        cursor = 0;
                    } else if (ctrl && c == 23) { // Ctrl-W apaga a palavra anterior
                        std::size_t de = cursor;
                        while (de > 0 && (buffer[de - 1] == L' ' || buffer[de - 1] == L'\t')) {
                            --de;
                        }
                        while (de > 0 && buffer[de - 1] != L' ' && buffer[de - 1] != L'\t') {
                            --de;
                        }
                        buffer.erase(de, cursor - de);
                        cursor = de;
                    } else if ((c >= 32 || c == L'\t') && buffer.size() < limiteSql) {
                        buffer.insert(cursor, 1, c);
                        ++cursor;
                    }
                    break;
                }
            }
            sujo = true;
        }
        SetConsoleMode(entrada, modoOriginal);
        return fim;
    }
};

Terminal::Terminal(bool animar) : interativo_(console(STD_INPUT_HANDLE) && console(STD_OUTPUT_HANDLE)), cores_(false), animar_(false) {
    if (console(STD_OUTPUT_HANDLE)) {
        SetConsoleOutputCP(CP_UTF8);
    }
    if (interativo_) {
        SetConsoleCP(CP_UTF8);
        const HANDLE saida = GetStdHandle(STD_OUTPUT_HANDLE);
        DWORD modo = 0;
        GetConsoleMode(saida, &modo);
        // Sem VT (Windows 10 anterior à versão 1607), o jogo segue sem cores nem animação.
        const bool vt = SetConsoleMode(saida, modo | ENABLE_PROCESSED_OUTPUT | ENABLE_VIRTUAL_TERMINAL_PROCESSING) != 0;
        cores_ = vt && !std::getenv("NO_COLOR");
        animar_ = vt && animar;
        if (vt) {
            edicao_ = std::make_unique<Edicao>();
            SetConsoleCtrlHandler(sinalizarCtrlC, TRUE);
        }
    }
}

Terminal::~Terminal() {
    if (edicao_) {
        SetConsoleCtrlHandler(sinalizarCtrlC, FALSE);
    }
}

void Terminal::modoVi(bool) {
    // O editor de linha do Windows tem um só modo de edição.
}

void Terminal::definirCatalogo(ProvedorCatalogo catalogo, ProvedorStringsConformes stringsConformes) {
    if (edicao_) {
        edicao_->catalogo = std::move(catalogo);
        edicao_->stringsConformes = std::move(stringsConformes);
    }
}

bool Terminal::entradaPendente() const {
    if (!interativo_) {
        return false;
    }
    // Só conta tecla pressionada com caractere: o soltar do Enter que acabou de chegar não vale.
    std::array<INPUT_RECORD, 64> registros{};
    DWORD lidos = 0;
    if (!PeekConsoleInputW(GetStdHandle(STD_INPUT_HANDLE), registros.data(), static_cast<DWORD>(registros.size()), &lidos)) {
        return false;
    }
    return std::any_of(registros.begin(), registros.begin() + lidos, [](const INPUT_RECORD& r) {
        return r.EventType == KEY_EVENT && r.Event.KeyEvent.bKeyDown && r.Event.KeyEvent.uChar.UnicodeChar != 0;
    });
}

std::optional<std::string> Terminal::ler(std::string_view prompt, Canal canal, bool* cancelado, bool completar) {
    pg::consumirInterrupcao();
    if (cancelado) {
        *cancelado = false;
    }
    if (!edicao_) {
        std::string linha;
        if (!(std::cout << prompt && std::getline(std::cin, linha))) {
            return std::nullopt;
        }
        if (!linha.empty() && linha.back() == '\r') {
            linha.pop_back();
        }
        return linha;
    }
    auto& lista = edicao_->historico(canal);
    const bool podeCompletar = completar && (canal == Canal::sql || canal == Canal::editor);
    while (true) {
        std::cout << prompt << std::flush;
        std::wstring buffer;
        const auto fim = edicao_->ler(buffer, lista, canal, podeCompletar);
        if (fim == Fim::entrada) {
            return std::nullopt;
        }
        if (fim == Fim::cancelada) {
            if (cancelado) {
                *cancelado = true;
                return std::string{};
            }
            if (buffer.empty()) {
                std::cout << texto("  (Ctrl-C limpa a linha. Para encerrar o jogo, use sair ou /sair.)\n",
                                   "  (Ctrl-C clears the line. To exit the game, use quit or /quit.)\n") << std::flush;
            }
            continue;
        }
        auto linha = estreito(buffer);
        if (!cancelado) {
            lembrar(canal, linha); // com 'cancelado', quem chama guarda a instrução inteira
        }
        return linha;
    }
}

void Terminal::lembrar(Canal canal, std::string_view linha) {
    if (!edicao_ || linha.size() > limiteSql || aparar(linha).empty() || limpo(linha, true) != linha) {
        return;
    }
    auto& lista = edicao_->historico(canal);
    if (!lista.empty() && lista.back() == linha) {
        return;
    }
    lista.emplace_back(linha);
    if (lista.size() > tamanhoHistorico) {
        lista.erase(lista.begin());
    }
}

void Terminal::esquecer() {
    if (edicao_) {
        for (auto& lista : edicao_->historicos) {
            lista.clear();
        }
    }
}
