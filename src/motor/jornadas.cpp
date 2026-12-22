#include "motor/jornadas.hpp"
#include "i18n/idioma.hpp"

#include <algorithm>
#include <charconv>
#include <chrono>
#include <ctime>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string_view>

namespace {
int numeroDoArquivo(const std::filesystem::path& caminho) {
    if (caminho.extension() != ".save") {
        return 0;
    }
    const auto nome = caminho.stem().string();
    int numero = 0;
    const auto resultado = std::from_chars(nome.data(), nome.data() + nome.size(), numero);
    if (resultado.ec != std::errc{} || resultado.ptr != nome.data() + nome.size()
        || numero < 2 || std::to_string(numero) != nome) {
        return 0;
    }
    return numero;
}

bool arquivoDeJornadaValido(const std::filesystem::path& caminho) {
    try {
        if (!std::filesystem::is_regular_file(caminho)) {
            return false;
        }
        constexpr std::uintmax_t limiteArquivo = 64 * 1024 * 1024;
        if (std::filesystem::file_size(caminho) > limiteArquivo) {
            return false;
        }
        std::ifstream entrada(caminho, std::ios::binary);
        if (!entrada) {
            return false;
        }
        (void)lerJornada(entrada);
        return true;
    } catch (...) {
        return false;
    }
}

void preservarIndiceCorrompido(const std::filesystem::path& indice, const std::filesystem::path& pasta) {
    std::error_code ec;
    for (int n = 1; n < 1000; ++n) {
        auto destino = pasta / (n == 1 ? std::string("atual.corrompido")
                                       : "atual.corrompido-" + std::to_string(n));
        if (!std::filesystem::exists(destino, ec)) {
            std::filesystem::rename(indice, destino, ec);
            return;
        }
    }
}

std::string formatarUltimaSessao(const std::filesystem::path& caminho) {
    std::error_code ec;
    const auto tempo = std::filesystem::last_write_time(caminho, ec);
    if (ec) {
        return {};
    }
    const auto instante = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
        tempo - std::filesystem::file_time_type::clock::now() + std::chrono::system_clock::now());
    const std::time_t raw = std::chrono::system_clock::to_time_t(instante);
    std::tm local{};
#if defined(_WIN32)
    if (localtime_s(&local, &raw) != 0) {
        return {};
    }
#else
    if (!localtime_r(&raw, &local)) {
        return {};
    }
#endif
    char buffer[32]{};
    if (std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M", &local) == 0) {
        return {};
    }
    return buffer;
}
}

Jornadas::Jornadas(const std::filesystem::path& caminho)
    : principal_(caminho), pasta_(caminho) {
    pasta_ += ".jornadas";
    const auto indice = pasta_ / "atual";
    if (!std::filesystem::exists(indice)) {
        return;
    }
    int numero = 0;
    bool valido = false;
    {
        std::ifstream entrada(indice);
        valido = static_cast<bool>(entrada >> numero) && numero >= 1 && (entrada >> std::ws).eof();
    }
    if (valido && numero > 1 && !std::filesystem::exists(caminhoDe(numero))) {
        valido = false;
    }
    if (!valido) {
        // Preserva o índice corrompido (sem sobrescrever backups anteriores) e seleciona
        // automaticamente a jornada candidata mais recente que passe na validação integral.
        preservarIndiceCorrompido(indice, pasta_);
        const auto disponiveis = listar();
        int escolhida = 0;
        int ignoradasCorrompidas = 0;
        for (auto it = disponiveis.rbegin(); it != disponiveis.rend(); ++it) {
            const int candidato = *it;
            const auto arquivo = candidato == 1 ? principal_.caminho() : caminhoDe(candidato);
            if (arquivoDeJornadaValido(arquivo)) {
                escolhida = candidato;
                break;
            }
            ++ignoradasCorrompidas;
        }
        numero = escolhida > 0 ? escolhida : 1;
        if (numero > 1) {
            outra_ = std::make_unique<ArquivoDeJornada>(caminhoDe(numero));
            try { marcarAtiva(numero); } catch (...) {}
        }
        numero_ = numero;
        avisoRecuperacao_ = mensagem(
            "O índice da jornada ativa estava corrompido (preservado em atual.corrompido) e foi recuperado para a Jornada "
                + std::to_string(numero_)
                + (ignoradasCorrompidas > 0
                    ? " (" + std::to_string(ignoradasCorrompidas) + " save(s) corrompido(s) preservado(s) em disco sem exclusão)."
                    : "."),
            "The active journey index was corrupted (preserved as atual.corrompido) and recovered to Journey "
                + std::to_string(numero_)
                + (ignoradasCorrompidas > 0
                    ? " (" + std::to_string(ignoradasCorrompidas) + " corrupted save(s) preserved on disk)."
                    : "."));
        return;
    }
    if (numero > 1) {
        outra_ = std::make_unique<ArquivoDeJornada>(caminhoDe(numero));
    }
    numero_ = numero;
}

const ArquivoDeJornada& Jornadas::atual() const {
    return outra_ ? *outra_ : principal_;
}

std::vector<int> Jornadas::listar() const {
    std::vector<int> numeros;
    if (principal_.existe()) {
        numeros.push_back(1);
    }
    if (std::filesystem::exists(pasta_)) {
        for (const auto& entrada : std::filesystem::directory_iterator(pasta_)) {
            if (entrada.is_regular_file()) {
                if (const int numero = numeroDoArquivo(entrada.path()); numero > 1) {
                    numeros.push_back(numero);
                }
            }
        }
    }
    std::ranges::sort(numeros);
    return numeros;
}

std::vector<ResumoJornada> Jornadas::resumos() const {
    std::vector<ResumoJornada> saida;
    for (const int numero : listar()) {
        const auto arquivo = numero == 1 ? principal_.caminho() : caminhoDe(numero);
        ResumoJornada item;
        item.numero = numero;
        item.ativa = numero == numero_;
        item.ultimaSessao = formatarUltimaSessao(arquivo);
        try {
            std::ifstream entrada(arquivo, std::ios::binary);
            if (entrada) {
                const auto j = lerJornada(entrada);
                item.valida = true;
                item.historia = j.historia();
                item.sinais = j.sinais();
                item.dificuldade = j.dificuldade;
                item.selecao = j.selecao;
            }
        } catch (...) {
        }
        saida.push_back(std::move(item));
    }
    return saida;
}

std::filesystem::path Jornadas::pastaBase() const {
    auto dir = principal_.caminho().parent_path();
    return dir.empty() ? std::filesystem::path{"."} : dir;
}

std::optional<int> Jornadas::jornadaComVigiliaConcluida() const {
    for (const int n : listar()) {
        try {
            const auto arquivo = n == 1 ? principal_.caminho() : caminhoDe(n);
            std::ifstream entrada(arquivo);
            if (!entrada) {
                continue;
            }
            if (lerJornada(entrada).concluiuVigilia()) {
                return n;
            }
        } catch (...) {
        }
    }
    return std::nullopt;
}

void Jornadas::criar(const Jornada& inicial) {
    if (!atual().existe()) {
        atual().salvar(inicial);
        return;
    }
    const auto numeros = listar();
    const int ultimo = std::max(numero_, numeros.empty() ? 0 : numeros.back());
    if (ultimo == std::numeric_limits<int>::max()) {
        throw std::runtime_error(mensagem("Não há outro número de jornada disponível.", "There are no more journey numbers available."));
    }
    const int novo = ultimo + 1;
    std::filesystem::create_directories(pasta_);
    auto destino = std::make_unique<ArquivoDeJornada>(caminhoDe(novo));
    destino->salvar(inicial);
    try {
        marcarAtiva(novo);
    } catch (...) {
        std::error_code erro;
        std::filesystem::remove(caminhoDe(novo), erro);
        throw;
    }
    outra_ = std::move(destino);
    numero_ = novo;
}

Jornada Jornadas::abrir(int numero) {
    const auto numeros = listar();
    if (std::ranges::find(numeros, numero) == numeros.end()) {
        throw std::runtime_error(mensagem("Essa jornada não tem um save.", "That journey has no save file."));
    }
    if (numero == numero_) {
        return atual().carregar();
    }
    auto destino = numero == 1 ? nullptr : std::make_unique<ArquivoDeJornada>(caminhoDe(numero));
    auto jornada = (destino ? *destino : principal_).carregar();
    marcarAtiva(numero);
    outra_ = std::move(destino);
    numero_ = numero;
    return jornada;
}

std::filesystem::path Jornadas::caminhoDe(int numero) const {
    return pasta_ / (std::to_string(numero) + ".save");
}

void Jornadas::marcarAtiva(int numero) {
    const auto temporario = pasta_ / "atual.tmp";
    std::ofstream saida(temporario, std::ios::trunc);
    saida << numero << '\n';
    saida.close();
    if (!saida) {
        throw std::runtime_error(mensagem("Não foi possível registrar a jornada ativa.", "Could not record the active journey."));
    }
    std::filesystem::rename(temporario, pasta_ / "atual");
}
