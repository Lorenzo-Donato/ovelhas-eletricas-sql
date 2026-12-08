#include "servidor_embutido.hpp"
#include "i18n/idioma.hpp"

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

#include <atomic>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <random>
#include <stdexcept>
#include <vector>

namespace fs = std::filesystem;

namespace {
fs::path pastaDoExecutavel() {
    std::wstring caminho(MAX_PATH, L'\0');
    while (true) {
        const DWORD n = GetModuleFileNameW(nullptr, caminho.data(), static_cast<DWORD>(caminho.size()));
        if (n < caminho.size()) {
            caminho.resize(n);
            return fs::path(caminho).parent_path();
        }
        caminho.resize(caminho.size() * 2);
    }
}

std::wstring entreAspas(const std::wstring& arg) {
    if (!arg.empty() && arg.find_first_of(L" \t\"") == std::wstring::npos) {
        return arg;
    }
    std::wstring resultado = L"\"";
    std::size_t barras = 0;
    for (const wchar_t c : arg) {
        if (c == L'\\') {
            ++barras;
            continue;
        }
        resultado.append(c == L'"' ? barras * 2 + 1 : barras, L'\\');
        barras = 0;
        resultado += c;
    }
    resultado.append(barras * 2, L'\\');
    return resultado + L"\"";
}

// Roda um programa do PostgreSQL sem janela própria, com a saída no registro, e devolve o
// código de saída. Sem console compartilhado, um Ctrl-C no jogo nunca chega ao servidor.
int rodar(const fs::path& programa, const std::vector<std::wstring>& args, const fs::path& registro,
          const wchar_t* senha = nullptr) {
    std::wstring linha = entreAspas(programa.wstring());
    for (const auto& arg : args) {
        linha += L' ' + entreAspas(arg);
    }
    SECURITY_ATTRIBUTES herdavel{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
    const HANDLE log = CreateFileW(registro.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, &herdavel,
                                   OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    const HANDLE nulo = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &herdavel, OPEN_EXISTING, 0, nullptr);
    STARTUPINFOW inicio{};
    inicio.cb = sizeof(inicio);
    inicio.dwFlags = STARTF_USESTDHANDLES;
    inicio.hStdInput = nulo;
    inicio.hStdOutput = log;
    inicio.hStdError = log;
    if (senha) {
        SetEnvironmentVariableW(L"PGPASSWORD", senha);
    }
    PROCESS_INFORMATION processo{};
    const BOOL ok = CreateProcessW(nullptr, linha.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, nullptr,
                                   &inicio, &processo);
    if (senha) {
        SetEnvironmentVariableW(L"PGPASSWORD", nullptr);
    }
    CloseHandle(log);
    CloseHandle(nulo);
    if (!ok) {
        return -1;
    }
    WaitForSingleObject(processo.hProcess, INFINITE);
    DWORD codigo = 1;
    GetExitCodeProcess(processo.hProcess, &codigo);
    CloseHandle(processo.hThread);
    CloseHandle(processo.hProcess);
    return static_cast<int>(codigo);
}

int portaLivre() {
    WSADATA wsa{};
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        return 54329;
    }
    int porta = 54329;
    const SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s != INVALID_SOCKET) {
        sockaddr_in endereco{};
        endereco.sin_family = AF_INET;
        endereco.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        int tamanho = sizeof(endereco);
        if (bind(s, reinterpret_cast<sockaddr*>(&endereco), sizeof(endereco)) == 0 &&
            getsockname(s, reinterpret_cast<sockaddr*>(&endereco), &tamanho) == 0) {
            porta = ntohs(endereco.sin_port);
        }
        closesocket(s);
    }
    WSACleanup();
    return porta;
}

std::string asciiDeWstring(const std::wstring& w) {
    std::string out;
    out.reserve(w.size());
    for (wchar_t c : w) {
        out.push_back(static_cast<char>(c));
    }
    return out;
}

std::wstring senhaAleatoria() {
    std::random_device fonte;
    std::wstring senha;
    constexpr std::wstring_view alfabeto = L"abcdefghijkmnpqrstuvwxyzABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    for (int i = 0; i < 24; ++i) {
        senha += alfabeto[fonte() % alfabeto.size()];
    }
    return senha;
}

std::runtime_error falha(std::string_view pt, std::string_view en, const fs::path& registro) {
    return std::runtime_error(mensagem(pt, en) + mensagem(" Veja ", " See ") + registro.string());
}

// Fechar a janela do console encerra o processo em poucos segundos, sem destrutores: o
// servidor é parado aqui, para não ficar rodando sozinho.
std::atomic<const ServidorEmbutido*> ativo{nullptr};
fs::path binParaFechar;
fs::path dadosParaFechar;
fs::path registroParaFechar;

BOOL WINAPI aoFechar(DWORD evento) {
    if ((evento == CTRL_CLOSE_EVENT || evento == CTRL_LOGOFF_EVENT || evento == CTRL_SHUTDOWN_EVENT) && ativo.load()) {
        rodar(binParaFechar / "pg_ctl.exe", {L"stop", L"-D", dadosParaFechar.wstring(), L"-m", L"immediate", L"-w"},
              registroParaFechar);
    }
    return FALSE;
}
}

bool executavelEmPacote() {
    return fs::exists(pastaDoExecutavel() / "postgresql" / "bin" / "pg_ctl.exe");
}

fs::path pastaDoUsuario() {
    const char* local = std::getenv("LOCALAPPDATA");
    return fs::path(local && *local ? fs::path(local) : fs::temp_directory_path()) / "OvelhasEletricas";
}

std::unique_ptr<ServidorEmbutido> ServidorEmbutido::iniciarSePossivel() {
    if (!executavelEmPacote()) {
        return nullptr;
    }
    const auto raiz = pastaDoExecutavel();
    const auto bin = raiz / "postgresql" / "bin";

    std::unique_ptr<ServidorEmbutido> servidor(new ServidorEmbutido());
    servidor->bin_ = bin;
    servidor->base_ = pastaDoUsuario();
    fs::create_directories(servidor->base_);
    servidor->dados_ = servidor->base_ / "servidor";

    const auto trava = servidor->base_ / "servidor.lock";
    servidor->trava_ = CreateFileW(trava.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (servidor->trava_ == INVALID_HANDLE_VALUE) {
        servidor->trava_ = nullptr;
        throw std::runtime_error(mensagem("O jogo já está aberto em outra janela.", "The game is already open in another window."));
    }

    const auto registro = servidor->base_ / "servidor.log";
    std::error_code erro;
    fs::remove(registro, erro);
    if (fs::exists(servidor->dados_ / "postmaster.pid")) {
        servidor->parar(true); // sobra de uma sessão que terminou sem parar o servidor
    }
    fs::remove_all(servidor->dados_, erro);

    std::cout << texto("  Preparando o banco da vigília...\n", "  Preparing the vigil database...\n") << std::flush;
    const auto senha = senhaAleatoria();
    const auto senhaPastorW = senhaAleatoria();
    const auto senhaExecW = senhaAleatoria();
    const auto arquivoSenha = servidor->base_ / "senha.tmp";
    {
        std::wofstream saida(arquivoSenha);
        saida << senha << L'\n';
    }
    servidor->diretorioCriado_ = true;
    const int initdb = rodar(bin / "initdb.exe", {L"-D", servidor->dados_.wstring(), L"-U", L"postgres", L"-E", L"UTF8",
                                                  L"--no-locale", L"--auth=scram-sha-256", L"--pwfile=" + arquivoSenha.wstring()},
                             registro);
    fs::remove(arquivoSenha, erro);
    if (initdb != 0) {
        throw falha("Não foi possível criar o banco temporário.", "Could not create the temporary database.", registro);
    }

    const int porta = portaLivre();
    {
        std::ofstream conf(servidor->dados_ / "postgresql.conf", std::ios::app);
        conf << "\nlisten_addresses = '127.0.0.1'\nport = " << porta << "\n";
    }
    binParaFechar = bin;
    dadosParaFechar = servidor->dados_;
    registroParaFechar = registro;
    // Marca como iniciado antes do pg_ctl start para garantir encerramento e limpeza no destrutor
    // mesmo em caso de falha parcial durante a inicialização ou no bootstrap.
    servidor->iniciado_ = true;
    ativo = servidor.get();
    SetConsoleCtrlHandler(aoFechar, TRUE);
    if (rodar(bin / "pg_ctl.exe", {L"start", L"-D", servidor->dados_.wstring(), L"-l", (servidor->base_ / "postgres.log").wstring(),
                                   L"-w", L"-t", L"60"}, registro) != 0) {
        throw falha("Não foi possível iniciar o PostgreSQL.", "Could not start PostgreSQL.", servidor->base_ / "postgres.log");
    }

    // No pacote, o jogo fica em runtime\ e o bootstrap.sql na pasta de cima, junto do jogar.cmd.
    auto bootstrap = raiz / "bootstrap.sql";
    if (!fs::exists(bootstrap)) {
        bootstrap = raiz.parent_path() / "bootstrap.sql";
    }
    if (rodar(bin / "psql.exe", {L"-X", L"-q", L"-h", L"127.0.0.1", L"-p", std::to_wstring(porta), L"-U", L"postgres",
                                 L"-d", L"postgres", L"-f", bootstrap.wstring()},
              registro, senha.c_str()) != 0) {
        throw falha("Não foi possível preparar o banco do jogo.", "Could not prepare the game database.", registro);
    }

    // Credenciais aleatórias exclusivas desta sessão para pastor e todos os papéis de bancada.
    const std::wstring rotacaoSql =
        L"ALTER ROLE pastor WITH PASSWORD '" + senhaPastorW + L"'; "
        L"DO $$ DECLARE r text; BEGIN "
        L"FOR r IN SELECT rolname FROM pg_roles "
        L"WHERE rolname LIKE 'ovelhas_exec_%' OR rolname LIKE 'ovelhas_val_%' OR rolname LIKE 'ovelhas_sec_%' "
        L"LOOP EXECUTE format('ALTER ROLE %I WITH PASSWORD %L', r, '" + senhaExecW + L"'); END LOOP; END $$;";
    if (rodar(bin / "psql.exe", {L"-X", L"-q", L"-v", L"ON_ERROR_STOP=1", L"-h", L"127.0.0.1", L"-p", std::to_wstring(porta),
                                 L"-U", L"postgres", L"-d", L"sonhos_sql", L"-c", rotacaoSql},
              registro, senha.c_str()) != 0) {
        throw falha("Não foi possível configurar credenciais temporárias da sessão.",
                    "Could not configure temporary session credentials.", registro);
    }
    _wputenv_s(L"OVE_EXEC_PASSWORD", senhaExecW.c_str());
    SetEnvironmentVariableW(L"OVE_EXEC_PASSWORD", senhaExecW.c_str());
    servidor->conexao_ = "host=127.0.0.1 port=" + std::to_string(porta)
        + " dbname=sonhos_sql user=pastor password=" + asciiDeWstring(senhaPastorW);
    return servidor;
}

void ServidorEmbutido::parar(bool imediato) const {
    rodar(bin_ / "pg_ctl.exe", {L"stop", L"-D", dados_.wstring(), L"-m", imediato ? L"immediate" : L"fast", L"-w"},
          base_ / "servidor.log");
}

ServidorEmbutido::~ServidorEmbutido() {
    if (ativo.load() == this) {
        ativo = nullptr;
        SetConsoleCtrlHandler(aoFechar, FALSE);
    }
    if (iniciado_) {
        std::error_code erro;
        if (fs::exists(dados_ / "postmaster.pid", erro)) {
            parar(false);
            if (fs::exists(dados_ / "postmaster.pid", erro)) {
                parar(true);
            }
        }
    }
    if (diretorioCriado_) {
        std::error_code erro;
        fs::remove(base_ / "senha.tmp", erro);
        fs::remove_all(dados_, erro);
    }
    _wputenv_s(L"OVE_EXEC_PASSWORD", L"");
    SetEnvironmentVariableW(L"OVE_EXEC_PASSWORD", nullptr);
    if (trava_) {
        CloseHandle(trava_);
    }
}
