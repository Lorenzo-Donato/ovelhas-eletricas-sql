#include "banco.hpp"
#include "campanha.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#ifdef _WIN32
#include <io.h>
#define NOMINMAX
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif

namespace {
constexpr std::size_t maxSql = 65536;
constexpr int salasPorDistrito = 3;

constexpr auto abertura = R"ART(
             .              .                 _
                   _  _                    .-' )
                 _( \/ )_         .        '--'
                (  ~~~   o>
                 '-m---m-'

          OVELHAS ELÉTRICAS SONHAM COM SQL?
          =================================
)ART";

constexpr auto encerramento = R"ART(
                 .   .   .
           _  _              _  _
         _( \/ )_          _( \/ )_
        (       o>        <o       )
         '-m-m-'            '-m-m-'
   ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
)ART";

bool terminal() {
#ifdef _WIN32
    return _isatty(_fileno(stdout)) != 0;
#else
    return isatty(STDOUT_FILENO) != 0;
#endif
}

const bool cor = terminal() && !std::getenv("NO_COLOR");

std::string colorir(std::string_view v, std::string_view estilo) {
    if (!cor) {
        return std::string(v);
    }
    return "\033[" + std::string(estilo) + "m" + std::string(v) + "\033[0m";
}

std::string ambiente(const char* nome, std::string_view padrao) {
    if (const char* v = std::getenv(nome); v && *v) {
        return v;
    }
    return std::string(padrao);
}

std::string aparar(std::string_view v) {
    const auto inicio = v.find_first_not_of(" \t\r\n");
    if (inicio == v.npos) {
        return {};
    }
    return std::string(v.substr(inicio, v.find_last_not_of(" \t\r\n") - inicio + 1));
}

std::string minusculas(std::string v) {
    std::ranges::transform(v, v.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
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

void paragrafo(std::string_view texto) {
    constexpr std::size_t max = 76;
    while (!texto.empty()) {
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

void cabecalho(std::string_view v) {
    std::cout << '\n' << colorir(v, "1;96") << '\n';
}

void tabela(const Resultado& r) {
    if (!r.erro.empty()) {
        std::cout << colorir("O PostgreSQL respondeu", "1;91") << '\n';
        std::string_view msg(r.erro);
        while (!msg.empty()) {
            const auto fim = msg.find('\n');
            std::cout << "  " << limpo(msg.substr(0, fim)) << '\n';
            if (fim == msg.npos) {
                break;
            }
            msg.remove_prefix(fim + 1);
        }
        if (r.codigo == "42601") {
            std::cout << "  Confira vírgulas, parênteses e a ordem das cláusulas. Para várias linhas, use /editor.\n";
        } else if (r.codigo == "42P01" || r.codigo == "42703") {
            std::cout << "  /dados mostra os nomes e as colunas disponíveis.\n";
        } else if (r.codigo == "25P02") {
            std::cout << "  Use ROLLBACK ou volte a um SAVEPOINT antes de seguir.\n";
        } else if (r.codigo == "57014") {
            std::cout << "  O relógio interrompeu a instrução. Em uma recursão, confira a condição de parada.\n";
        }
        return;
    }
    if (r.colunas.empty()) {
        if (!r.comando.empty()) {
            std::cout << "  " << colorir(limpo(r.comando), "92") << '\n';
        }
        return;
    }
    if (r.colunas.size() == 1 && r.colunas[0] == "QUERY PLAN") {
        for (const auto& linha : r.linhas) {
            std::cout << "  " << limpo(linha.front().value_or("NULL")) << '\n';
        }
        return;
    }

    constexpr std::size_t maxColunas = 10;
    constexpr std::size_t maxLinhas = 12;
    constexpr std::size_t maxCelula = 26;
    const auto ncols = std::min(r.colunas.size(), maxColunas);
    const auto nlinhas = std::min(r.linhas.size(), maxLinhas);
    std::vector<std::string> rotulos;
    std::vector<std::size_t> larguras;
    std::vector<std::vector<std::string>> linhas(nlinhas);
    for (std::size_t i = 0; i < ncols; ++i) {
        rotulos.push_back(cortar(limpo(r.colunas[i]), maxCelula));
        larguras.push_back(largura(rotulos.back()));
        for (std::size_t j = 0; j < nlinhas; ++j) {
            linhas[j].push_back(cortar(limpo(r.linhas[j][i].value_or("<NULL>")), maxCelula));
            larguras.back() = std::max(larguras.back(), largura(linhas[j].back()));
        }
    }
    const auto imprimir = [&](const auto& linha) {
        for (std::size_t i = 0; i < ncols; ++i) {
            std::cout << "| " << linha[i] << std::string(larguras[i] - largura(linha[i]), ' ') << ' ';
        }
        std::cout << "|\n";
    };
    imprimir(rotulos);
    for (const auto l : larguras) {
        std::cout << '+' << std::string(l + 2, '-');
    }
    std::cout << "+\n";
    for (const auto& linha : linhas) {
        imprimir(linha);
    }
    std::cout << "  " << r.total << (r.total == 1 ? " linha" : " linhas");
    if (nlinhas < static_cast<std::size_t>(r.total) || ncols < r.colunas.size()) {
        std::cout << " (prévia)";
    }
    std::cout << '\n';
}

class BloqueioProgresso {
public:
    explicit BloqueioProgresso(std::filesystem::path arquivo) {
        arquivo += ".lock";
#ifdef _WIN32
        trava_ = CreateFileW(arquivo.c_str(), GENERIC_READ | GENERIC_WRITE, 0,
                             nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (trava_ != INVALID_HANDLE_VALUE) {
            return;
        }
#else
        trava_ = open(arquivo.c_str(), O_CREAT | O_RDWR | O_CLOEXEC, 0600);
        if (trava_ >= 0) {
            if (flock(trava_, LOCK_EX | LOCK_NB) == 0) {
                return;
            }
            close(trava_);
        }
#endif
        throw std::runtime_error("O progresso está em uso ou a pasta não permite gravação. "
                                 "Feche a outra sessão ou escolha outro arquivo com OVE_SAVE.");
    }

    ~BloqueioProgresso() {
#ifdef _WIN32
        CloseHandle(trava_);
#else
        close(trava_);
#endif
    }

    BloqueioProgresso(const BloqueioProgresso&) = delete;
    BloqueioProgresso& operator=(const BloqueioProgresso&) = delete;

private:
#ifdef _WIN32
    HANDLE trava_;
#else
    int trava_;
#endif
};

struct Progresso {
    int salas = 0;
    std::string epilogo = "-";
};

Progresso carregar(const std::filesystem::path& arquivo) {
    std::ifstream entrada(arquivo);
    if (!entrada) {
        return {};
    }
    std::string versao, final;
    int salas;
    if (entrada >> versao >> salas >> final && versao == "ovelhas-1" && salas >= 0
        && salas <= static_cast<int>(missoes.size())
        && (final == "-" || ((final == "acordar" || final == "escutar")
                            && salas == static_cast<int>(missoes.size())))) {
        return {salas, final};
    }
    throw std::runtime_error("O arquivo de progresso não pôde ser lido: " + arquivo.string()
                             + ". Use outro caminho em OVE_SAVE para uma nova partida.");
}

bool salvar(const std::filesystem::path& arquivo, const Progresso& progresso) {
    auto temporario = arquivo;
    temporario += ".tmp";
    {
        std::ofstream saida(temporario, std::ios::trunc);
        saida << "ovelhas-1\n" << progresso.salas << '\n' << progresso.epilogo << '\n';
        saida.close();
        if (!saida) {
            return false;
        }
    }
    std::error_code erro;
    std::filesystem::rename(temporario, arquivo, erro);
    return !erro;
}

void ajuda() {
    std::cout << R"TXT(
  w / a / s / d  Caminhar um passo. A coluna central liga os distritos.
  e ou Enter     Entrar na sala em que você está.
  ir A           Ir direto a uma sala liberada, de A a R.
  proxima        Ir à próxima missão da história.
  mapa / atlas   Ver a posição ou rever a lista de lições.
  epilogo        Voltar ao rádio depois de restaurar o Farol.
  sair           Encerrar a sessão. As salas resolvidas ficam salvas.
)TXT";
}

void comandosDaSala(const Missao& missao, bool resumido = false) {
    std::cout << "\n  " << (missao.consulta ? "Envie SQL para conferir a saída." : "Envie SQL e use /checar quando terminar.")
              << "\n  /licao  /dados  /dica  /editor  /voltar";
    if (missao.preencher) {
        std::cout << "  /preencher";
    }
    if (missao.exemplo.starts_with("EXPLAIN ")) {
        std::cout << "  /plano";
    }
    std::cout << "\n  /comandos para ver todas as opções.\n";
    if (!resumido) {
        std::cout << "  /modelo mostra uma solução completa. /reiniciar restaura o laboratório.\n"
                     "  /editor aceita várias linhas. /rodar envia tudo, /cancelar descarta o rascunho.\n";
    }
}

std::string mostrarEditor() {
    std::cout << "\n  Editor SQL · escreva várias linhas. Use /rodar ou /cancelar em uma linha separada.\n";
    std::string sql, linha;
    while (std::cout << "  ... " && std::getline(std::cin, linha)) {
        const auto comando = minusculas(aparar(linha));
        if (comando == "/rodar") {
            return sql;
        }
        if (comando == "/cancelar") {
            return {};
        }
        if (sql.size() + linha.size() + 1 > maxSql) {
            std::cout << "  O rascunho ultrapassou 64 KiB. Abra o editor novamente.\n";
            return {};
        }
        sql += linha + '\n';
    }
    return {};
}

std::string preencher(const Preencher& modelo) {
    std::string sql;
    std::cout << '\n';
    for (std::size_t i = 0; i < modelo.campos.size(); ++i) {
        std::cout << modelo.partes[i] << '[' << modelo.campos[i] << ']';
    }
    std::cout << modelo.partes.back() << "\n\n";
    for (std::size_t i = 0; i < modelo.campos.size(); ++i) {
        std::string resposta;
        std::cout << "  " << modelo.campos[i] << " > ";
        if (!std::getline(std::cin, resposta) || minusculas(aparar(resposta)) == "/cancelar") {
            return {};
        }
        if (aparar(resposta).empty()) {
            std::cout << "  O campo ficou vazio. Use /preencher para tentar novamente.\n";
            return {};
        }
        sql += std::string(modelo.partes[i]) + aparar(resposta);
    }
    sql += modelo.partes.back();
    std::cout << "\n" << sql << '\n';
    return sql;
}

void apresentar(const Missao& missao) {
    std::cout << colorir(missao.personagem, "1;93") << '\n';
    paragrafo(missao.fala);
    cabecalho(missao.tema);
    paragrafo(missao.licao);
    std::cout << "\n" << colorir("Seu objetivo", "1;97") << '\n';
    paragrafo(missao.objetivo);
}

bool sala(std::string_view conexao, int posicao) {
    const auto& missao = missoes.at(posicao);
    const auto& distrito = distritos.at(posicao / salasPorDistrito);
    std::cout << colorir(distrito.arte, "36");
    cabecalho(std::string(1, static_cast<char>('A' + posicao)) + "  " + std::string(missao.titulo));
    apresentar(missao);
    auto lab = std::make_unique<Laboratorio>(conexao, missao);
    comandosDaSala(missao, true);
    std::string linha;
    while (std::cout << '\n' << lab->statusTransacao() << colorir("sql> ", "1;96")
           && std::getline(std::cin, linha)) {
        Tentativa t;
        auto sql = aparar(linha);
        const auto comando = minusculas(sql);
        if (comando.empty()) {
            continue;
        }
        if (comando == "/voltar" || comando == "/mapa") {
            return false;
        }
        if (comando == "/comandos" || comando == "/ajuda") {
            comandosDaSala(missao);
        } else if (comando == "/licao") {
            apresentar(missao);
        } else if (comando == "/dica") {
            paragrafo(missao.dica);
        } else if (comando == "/modelo") {
            std::cout << "\n" << missao.exemplo << '\n';
        } else if (comando == "/dados") {
            std::cout << "\n" << missao.dados << '\n';
            for (const auto& r : lab->amostras()) {
                if (!r.comando.empty()) {
                    std::cout << '\n' << r.comando << '\n';
                }
                tabela(r);
            }
        } else if (comando == "/reiniciar") {
            lab = std::make_unique<Laboratorio>(conexao, missao);
            std::cout << "  O laboratório voltou ao começo da missão.\n";
        } else if (comando == "/checar") {
            t = lab->checar();
        } else if (comando == "/plano") {
            if (auto p = lab->plano()) {
                cabecalho("Plano original");
                tabela(p->first);
                cabecalho("Plano com as mudanças atuais");
                for (const auto& r : p->second.resultados) {
                    tabela(r);
                }
            } else {
                std::cout << "  /plano está disponível nas salas de índices.\n";
            }
        } else {
            if (comando == "/editor") {
                sql = mostrarEditor();
            } else if (comando == "/preencher" && missao.preencher) {
                sql = preencher(*missao.preencher);
            } else if (comando.starts_with('/')) {
                std::cout << "  Comando de sala desconhecido. Veja /comandos.\n";
                continue;
            }
            if (sql.size() > maxSql) {
                std::cout << "  Use até 64 KiB de SQL por envio.\n";
            } else if (!sql.empty()) {
                t = lab->executar(sql);
            }
        }
        for (const auto& resultado : t.resultados) {
            tabela(resultado);
        }
        for (const auto& pendencia : t.pendencias) {
            std::cout << "  " << colorir("» ", "93") << pendencia << '\n';
        }
        if (t.venceu) {
            if (missao.consulta) {
                std::cout << "  A consulta funcionou com o rebanho do mapa e com os dados do eco.\n";
            }
            cabecalho("Sinal restaurado");
            paragrafo(missao.recompensa);
            return true;
        }
    }
    return false;
}

void atlas(int liberadas) {
    cabecalho("Caderno da patrulha");
    for (std::size_t i = 0; i < missoes.size(); ++i) {
        if (i % salasPorDistrito == 0) {
            cabecalho(distritos[i / salasPorDistrito].nome);
        }
        const auto nr = static_cast<int>(i);
        const char selo = nr < liberadas ? '+' : nr == liberadas ? '>' : '#';
        std::cout << "  " << selo << ' ' << static_cast<char>('A' + i) << "  " << missoes[i].titulo
                  << " · " << missoes[i].tema << '\n';
    }
}

void mapa(int posicao, int liberadas) {
    cabecalho("Mapa da vigília");
    std::cout << "             . . . . . . . . .\n";
    for (std::size_t d = 0; d < distritos.size(); ++d) {
        std::cout << "             ";
        for (int c = 0; c < salasPorDistrito; ++c) {
            const auto i = static_cast<int>(d) * salasPorDistrito + c;
            const auto letra = static_cast<char>('A' + i);
            std::string v;
            v += posicao == i ? '@' : i < liberadas ? '+' : i == liberadas ? '>' : '#';
            v += letra;
            std::cout << colorir("[" + v + "]", posicao == i ? "1;96" : i < liberadas ? "92" : i == liberadas ? "1;93" : "2");
            if (c + 1 < salasPorDistrito) {
                std::cout << "--";
            }
        }
        std::cout << "   " << distritos[d].nome << '\n';
        if (d + 1 < distritos.size()) {
            std::cout << "                    ||\n";
        }
    }
    std::cout << "             . . . . . . . . .\n";
    std::cout << "  @ você   + resolvida   > próxima   # fechada\n";
    std::cout << "  " << liberadas << '/' << missoes.size() << " sinais restaurados  ·  "
              << distritos[posicao / salasPorDistrito].subtitulo << "\n"
              << "  w/a/s/d andar   e entrar   proxima avançar   ajuda ver comandos\n";
}

void epilogo(Progresso& p) {
    cabecalho("O rádio às 05h01");
    std::cout << "O controlador espera uma resposta. Oito tira a pata do interruptor e passa o microfone.\n"
                 "Os pedidos de despertar já têm endereço. O restante do rebanho continua sonhando.\n\n";
    if (p.epilogo == "-") {
        std::cout << "  [1] Acordar as ovelhas que pediram, com um toque baixo.\n"
                     "  [2] Abrir o canal e deixar cada ovelha avisar quando estiver pronta.\n";
        std::string escolha;
        while (std::cout << "  escolha > " && std::getline(std::cin, escolha)) {
            escolha = minusculas(aparar(escolha));
            if (escolha == "1" || escolha == "acordar") {
                p.epilogo = "acordar";
                break;
            }
            if (escolha == "2" || escolha == "escutar") {
                p.epilogo = "escutar";
                break;
            }
            if (escolha == "voltar") {
                return;
            }
            std::cout << "  Escolha 1, 2 ou voltar.\n";
        }
    }
    if (p.epilogo == "-") {
        return;
    }
    std::cout << colorir(encerramento, "36");
    if (p.epilogo == "acordar") {
        std::cout << "Duna é a primeira a se levantar. Ela atende o rádio antes de abrir os olhos.\n"
                     "«Ainda estou sonhando um pouquinho. Posso levar isso comigo?»\n";
    } else {
        std::cout << "O rádio passa alguns segundos em silêncio. Nuvem aperta o botão do outro lado.\n"
                     "«Quando eu acordar, alguém me ajuda a escrever o que eu vi?»\n";
    }
    std::cout << "\nOito boceja. Desta vez, consegue esperar pela resposta.\n";
}

int jogar(std::string_view conexao, const std::filesystem::path& arquivo) {
    const BloqueioProgresso bloqueio(arquivo);
    auto p = carregar(arquivo);
    const auto total = static_cast<int>(missoes.size());
    auto posicao = std::min(p.salas, total - 1);
    const auto gravar = [&] {
        if (!salvar(arquivo, p)) {
            std::cerr << "  Não foi possível salvar em " << arquivo.string() << ".\n";
        }
    };
    std::cout << colorir(abertura, "1;96");
    if (p.salas == 0) {
        std::cout << "O sino das cinco congelou no meio da primeira batida. Um pasto inteiro de ovelhas\n"
                     "elétricas entrou no mesmo sonho. Oito acordou primeiro, com o som do sino preso na lã.\n\n"
                     "Você chega para o turno da manhã. Oito aponta para os terminais apagados.\n"
                     "«Eu lembro do caminho até o Farol. O que aconteceu, só as tabelas lembram.»\n";
    } else {
        std::cout << "Oito reconhece seus passos. «O Farol guardou os sinais que você restaurou.»\n";
    }
    mapa(posicao, p.salas);

    std::string linha;
    while (std::cout << '\n' << colorir("pasto> ", "1;96") && std::getline(std::cin, linha)) {
        const auto cmd = minusculas(aparar(linha));
        const auto coluna = posicao % salasPorDistrito;
        if (cmd == "sair" || cmd == "q") {
            break;
        }
        if (cmd == "ajuda" || cmd == "?") {
            ajuda();
        } else if (cmd == "atlas") {
            atlas(p.salas);
        } else if (cmd == "epilogo") {
            if (p.salas == total) {
                epilogo(p);
                gravar();
            } else {
                std::cout << "  O rádio do epílogo abre quando os 18 sinais voltarem.\n";
            }
        } else if (cmd == "e" || cmd.empty()) {
            if (posicao > p.salas) {
                std::cout << "  Terminal apagado. Volte à sala " << static_cast<char>('A' + p.salas)
                          << " ou use proxima.\n";
                continue;
            }
            try {
                if (sala(conexao, posicao) && posicao == p.salas) {
                    ++p.salas;
                    gravar();
                    if (p.salas == total) {
                        epilogo(p);
                        gravar();
                    } else if (p.salas % salasPorDistrito == 0) {
                        cabecalho("Entre distritos");
                        paragrafo(distritos[(p.salas - 1) / salasPorDistrito].interludio);
                    }
                }
            } catch (const std::exception& e) {
                std::cerr << "  O laboratório perdeu o sinal. " << limpo(e.what()) << '\n';
            }
            if (std::cin) {
                mapa(posicao, p.salas);
            }
        } else if (cmd == "mapa") {
            mapa(posicao, p.salas);
        } else if (cmd == "proxima") {
            posicao = std::min(p.salas, total - 1);
            mapa(posicao, p.salas);
        } else if (cmd.starts_with("ir ") && cmd.size() == 4 && cmd[3] >= 'a' && cmd[3] < 'a' + total) {
            const int destino = cmd[3] - 'a';
            if (destino <= p.salas) {
                posicao = destino;
                mapa(posicao, p.salas);
            } else {
                std::cout << "  Essa sala ainda está sem sinal. Veja atlas ou use proxima.\n";
            }
        } else if (cmd == "w" || cmd == "a" || cmd == "s" || cmd == "d") {
            const auto antes = posicao;
            if (cmd == "w" && coluna == 1 && posicao >= salasPorDistrito) {
                posicao -= salasPorDistrito;
            } else if (cmd == "s" && coluna == 1 && posicao + salasPorDistrito < total) {
                posicao += salasPorDistrito;
            } else if (cmd == "a" && coluna > 0) {
                --posicao;
            } else if (cmd == "d" && coluna + 1 < salasPorDistrito) {
                ++posicao;
            }
            if (posicao == antes) {
                std::cout << "  Há uma cerca aqui. O corredor entre distritos fica no meio.\n";
            } else {
                mapa(posicao, p.salas);
            }
        } else {
            std::cout << "  Use ajuda para ver os comandos do mapa.\n";
        }
    }
    std::cout << "\n  Oito deixa uma lâmpada acesa para a próxima vigília.\n";
    return 0;
}
}

int main(int argc, char* argv[]) {
    if (argc > 1) {
        if (argc == 2 && (std::string_view(argv[1]) == "--help" || std::string_view(argv[1]) == "-h")) {
            std::cout << abertura << "Use OVE_DB para configurar o PostgreSQL e OVE_SAVE para o arquivo de progresso.\n";
            ajuda();
            return 0;
        }
        std::cerr << "Opção desconhecida. Use --help.\n";
        return 2;
    }
    const auto conexao = ambiente("OVE_DB", "dbname=sonhos_sql user=pastor");
    const std::filesystem::path arquivo(ambiente("OVE_SAVE", ".ovelhas-save"));
    try {
        verificarConexao(conexao);
        return jogar(conexao, arquivo);
    } catch (const std::exception& e) {
        std::cerr << "Não foi possível abrir a vigília. " << limpo(e.what()) << '\n';
        return 1;
    }
}
