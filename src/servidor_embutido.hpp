#pragma once

#include <filesystem>
#include <memory>
#include <string>

// Pacote do Windows: com a pasta postgresql ao lado do executável e sem OVE_DB, o jogo sobe
// um PostgreSQL temporário só para a sessão, como o jogar.sh faz no Linux.

// Verdadeiro quando o executável está num pacote (há postgresql\bin ao lado dele).
bool executavelEmPacote();
// Pasta do usuário para o save e os registros do pacote (%LOCALAPPDATA%\OvelhasEletricas).
std::filesystem::path pastaDoUsuario();

class ServidorEmbutido {
public:
    // nullptr quando o executável não está num pacote.
    static std::unique_ptr<ServidorEmbutido> iniciarSePossivel();
    ~ServidorEmbutido();
    ServidorEmbutido(const ServidorEmbutido&) = delete;
    ServidorEmbutido& operator=(const ServidorEmbutido&) = delete;

    const std::string& conexao() const { return conexao_; }

private:
    ServidorEmbutido() = default;
    void parar(bool imediato) const;

    std::filesystem::path bin_;
    std::filesystem::path base_;
    std::filesystem::path dados_;
    std::string conexao_;
    void* trava_ = nullptr;
    bool diretorioCriado_ = false;
    bool iniciado_ = false;
};
