#include "motor/pasto_livre.hpp"
#include "i18n/idioma.hpp"
#include "sql/laboratorio.hpp"
#include "nucleo/limites.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace {
constexpr std::string_view cabecalhoFormato = "ovelhas-custom-1";
constexpr std::size_t limiteArquivoCustom = limiteArquivoDesafioCustom;

bool slugValido(std::string_view s) {
    if (s.empty() || s.size() > 64) {
        return false;
    }
    return std::ranges::all_of(s, [](unsigned char c) {
        return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_';
    });
}

void escreverBloco(std::ostringstream& out, std::string_view chave, std::string_view valor) {
    out << chave << ' ' << valor.size() << '\n';
    out.write(valor.data(), static_cast<std::streamsize>(valor.size()));
    out << '\n';
}

bool lerBloco(std::string_view texto, std::size_t& pos, std::string& chave, std::string& valor) {
    while (pos < texto.size() && (texto[pos] == '\n' || texto[pos] == '\r')) {
        ++pos;
    }
    if (pos >= texto.size()) {
        return false;
    }
    const auto fimLinha = texto.find('\n', pos);
    if (fimLinha == texto.npos) {
        throw std::runtime_error(mensagem("Arquivo de desafio customizado truncado.",
                                          "Truncated custom challenge file."));
    }
    std::string_view linha = texto.substr(pos, fimLinha - pos);
    if (!linha.empty() && linha.back() == '\r') {
        linha.remove_suffix(1);
    }
    pos = fimLinha + 1;
    const auto espaco = linha.find(' ');
    if (espaco == linha.npos) {
        throw std::runtime_error(mensagem("Cabeçalho de bloco inválido no desafio customizado.",
                                          "Invalid block header in custom challenge."));
    }
    chave = std::string(linha.substr(0, espaco));
    std::size_t tamanho = 0;
    try {
        tamanho = std::stoull(std::string(linha.substr(espaco + 1)));
    } catch (...) {
        throw std::runtime_error(mensagem("Tamanho de bloco inválido no desafio customizado.",
                                          "Invalid block size in custom challenge."));
    }
    if (tamanho > limiteArquivoCustom || pos + tamanho > texto.size()) {
        throw std::runtime_error(mensagem("Bloco de desafio customizado excede o arquivo.",
                                          "Custom challenge block exceeds file bounds."));
    }
    valor.assign(texto.substr(pos, tamanho));
    pos += tamanho;
    if (pos < texto.size() && texto[pos] == '\r') {
        ++pos;
    }
    if (pos < texto.size() && texto[pos] == '\n') {
        ++pos;
    }
    return true;
}
}

std::string slugDesafioCustom(std::string_view titulo) {
    std::string slug;
    slug.reserve(titulo.size());
    bool ultimoTraco = true;
    for (unsigned char c : titulo) {
        if (c >= 'A' && c <= 'Z') {
            slug.push_back(static_cast<char>(c - 'A' + 'a'));
            ultimoTraco = false;
        } else if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_') {
            slug.push_back(static_cast<char>(c));
            ultimoTraco = false;
        } else if (!ultimoTraco && slug.size() < 48) {
            slug.push_back('-');
            ultimoTraco = true;
        }
        if (slug.size() >= 48) {
            break;
        }
    }
    while (!slug.empty() && slug.back() == '-') {
        slug.pop_back();
    }
    return slug.empty() ? "desafio" : slug;
}

Missao missaoDeDesafioCustom(const DesafioCustom& desafio) {
    Missao m;
    m.titulo = desafio.titulo;
    m.tema = texto("Pasto Livre · Não oficial", "Free Pasture · Unofficial");
    m.personagem = texto("Bancada Criativa", "Creative Workbench");
    m.fala = texto("«Desafio não oficial criado no Pasto Livre. O progresso oficial não é alterado.»",
                   "“Unofficial challenge created in Free Pasture. Official progress is not modified.”");
    m.licao = texto("Use /dados e /esquema para inspecionar as tabelas definidas pelo autor deste desafio.",
                    "Use /data and /schema to inspect the tables defined by this challenge's author.");
    m.objetivo = desafio.objetivo;
    m.dados = texto("  [Não oficial] Use /dados ou /esquema para ver as tabelas do desafio.",
                    "  [Unofficial] Use /data or /schema to view the challenge tables.");
    m.dica = desafio.dica.empty()
        ? texto("Inspecione os dados com /dados e compare com o objetivo pedido.",
                "Inspect the data with /data and compare against the stated goal.")
        : desafio.dica;
    m.exemplo = desafio.solucao;
    m.seed = desafio.seed;
    m.seedAlternativo = {};
    m.recompensa = texto("Desafio não oficial concluído no Pasto Livre!",
                         "Unofficial challenge cleared in Free Pasture!");
    m.consulta = true;
    m.ordemImporta = desafio.ordemImporta;
    m.perfil = PerfilLaboratorio::consulta;
    m.naoConfiavel = true;
    return m;
}

ValidacaoDesafioCustom validarDesafioCustom(std::string_view conexao, const DesafioCustom& desafio) {
    ValidacaoDesafioCustom out;
    if (desafio.titulo.empty() || desafio.objetivo.empty() || desafio.solucao.empty()) {
        out.erro = mensagem("Título, enunciado e consulta-solução são obrigatórios.",
                            "Title, objective, and reference query are required.");
        return out;
    }
    if (desafio.seed.size() > limiteSql || desafio.solucao.size() > limiteSql) {
        out.erro = mensagem("O SQL do desafio excede o limite de 64 KiB.",
                            "Challenge SQL exceeds the 64 KiB limit.");
        return out;
    }
    DesafioCustom copia = desafio;
    if (copia.id.empty()) {
        copia.id = slugDesafioCustom(copia.titulo);
    }
    if (serializarDesafioCustom(copia).size() > limiteArquivoDesafioCustom) {
        out.erro = mensagem("O arquivo completo do desafio excede o limite de 128 KiB.",
                            "The serialized challenge file exceeds the 128 KiB limit.");
        return out;
    }
    try {
        const Missao m = missaoDeDesafioCustom(desafio);
        Laboratorio lab(conexao, m);
        const auto tentativa = lab.executar(desafio.solucao);
        if (tentativa.resultados.empty()) {
            out.erro = mensagem("A consulta-solução não produziu resultado. Verifique se há apenas uma consulta SELECT/WITH.",
                                "Reference query produced no result. Ensure it is a single SELECT/WITH query.");
            return out;
        }
        const auto& res = tentativa.resultados.back();
        if (!res.erro.empty()) {
            out.erro = res.erro;
            return out;
        }
        if (!tentativa.venceu) {
            out.erro = tentativa.pendencias.empty()
                ? mensagem("A consulta-solução não passou na autoverificação.",
                           "Reference query did not pass self-verification.")
                : tentativa.pendencias.front();
            return out;
        }
        out.valido = true;
        out.previa = res;
    } catch (const std::exception& e) {
        out.erro = e.what();
    }
    return out;
}

std::string serializarDesafioCustom(const DesafioCustom& desafio) {
    std::ostringstream out;
    out << cabecalhoFormato << '\n';
    escreverBloco(out, "id", desafio.id);
    escreverBloco(out, "titulo", desafio.titulo);
    escreverBloco(out, "objetivo", desafio.objetivo);
    escreverBloco(out, "seed", desafio.seed);
    escreverBloco(out, "solucao", desafio.solucao);
    escreverBloco(out, "dica", desafio.dica);
    escreverBloco(out, "ordem", desafio.ordemImporta ? "1" : "0");
    return out.str();
}

DesafioCustom desserializarDesafioCustom(std::string_view conteudo, std::string_view idFallback) {
    if (conteudo.size() > limiteArquivoDesafioCustom) {
        throw std::runtime_error(mensagem("Arquivo de desafio customizado excede o limite de 128 KiB.",
                                          "Custom challenge file exceeds the 128 KiB limit."));
    }
    const auto fimCab = conteudo.find('\n');
    if (fimCab == conteudo.npos) {
        throw std::runtime_error(mensagem("Arquivo de desafio customizado inválido.",
                                          "Invalid custom challenge file."));
    }
    std::string_view cab = conteudo.substr(0, fimCab);
    if (!cab.empty() && cab.back() == '\r') {
        cab.remove_suffix(1);
    }
    if (cab != cabecalhoFormato) {
        throw std::runtime_error(mensagem("Versão de desafio customizado não suportada.",
                                          "Unsupported custom challenge format version."));
    }
    DesafioCustom d;
    std::size_t pos = fimCab + 1;
    std::string chave, valor;
    while (lerBloco(conteudo, pos, chave, valor)) {
        if (chave == "id") d.id = std::move(valor);
        else if (chave == "titulo") d.titulo = std::move(valor);
        else if (chave == "objetivo") d.objetivo = std::move(valor);
        else if (chave == "seed") d.seed = std::move(valor);
        else if (chave == "solucao") d.solucao = std::move(valor);
        else if (chave == "dica") d.dica = std::move(valor);
        else if (chave == "ordem") d.ordemImporta = (valor == "1");
    }
    if (d.id.empty()) {
        d.id = slugDesafioCustom(idFallback.empty() ? d.titulo : idFallback);
    }
    if (!slugValido(d.id) || d.titulo.empty() || d.objetivo.empty() || d.solucao.empty()) {
        throw std::runtime_error(mensagem("Campos obrigatórios ausentes no desafio customizado.",
                                          "Required fields missing in custom challenge."));
    }
    return d;
}

std::filesystem::path pastaDesafiosCustom(const std::filesystem::path& pastaBase) {
    return pastaBase / "desafios-custom";
}

std::filesystem::path salvarDesafioCustom(const std::filesystem::path& pastaBase, DesafioCustom& desafio) {
    const auto pasta = pastaDesafiosCustom(pastaBase);
    std::filesystem::create_directories(pasta);
    std::string base = desafio.id.empty() ? slugDesafioCustom(desafio.titulo) : slugDesafioCustom(desafio.id);
    std::string escolhido = base;
    for (int sufixo = 2; std::filesystem::exists(pasta / (escolhido + ".ovdesafio")) && desafio.id.empty(); ++sufixo) {
        escolhido = base + "-" + std::to_string(sufixo);
    }
    desafio.id = escolhido;
    const auto texto = serializarDesafioCustom(desafio);
    if (texto.size() > limiteArquivoDesafioCustom) {
        throw std::runtime_error(mensagem("O arquivo completo do desafio excede o limite de 128 KiB.",
                                          "The serialized challenge file exceeds the 128 KiB limit."));
    }
    const auto destino = pasta / (desafio.id + ".ovdesafio");
    const auto temp = pasta / (desafio.id + ".ovdesafio.tmp");
    std::ofstream out(temp, std::ios::binary | std::ios::trunc);
    out.write(texto.data(), static_cast<std::streamsize>(texto.size()));
    out.close();
    if (!out) {
        std::error_code ec;
        std::filesystem::remove(temp, ec);
        throw std::runtime_error(mensagem("Não foi possível salvar o desafio customizado.",
                                          "Could not save custom challenge."));
    }
    std::filesystem::rename(temp, destino);
    return destino;
}

std::vector<DesafioCustom> carregarDesafiosCustom(const std::filesystem::path& pastaBase) {
    std::vector<DesafioCustom> lista;
    const auto pasta = pastaDesafiosCustom(pastaBase);
    if (!std::filesystem::exists(pasta)) {
        return lista;
    }
    for (const auto& entry : std::filesystem::directory_iterator(pasta)) {
        if (!entry.is_regular_file() || entry.path().extension() != ".ovdesafio") {
            continue;
        }
        std::error_code ec;
        const auto sz = entry.file_size(ec);
        if (ec || sz == 0 || sz > limiteArquivoCustom) {
            continue;
        }
        try {
            std::ifstream in(entry.path(), std::ios::binary);
            std::ostringstream buf;
            buf << in.rdbuf();
            lista.push_back(desserializarDesafioCustom(buf.str(), entry.path().stem().string()));
        } catch (...) {
        }
    }
    std::ranges::sort(lista, {}, &DesafioCustom::titulo);
    return lista;
}

bool removerDesafioCustom(const std::filesystem::path& pastaBase, std::string_view id) {
    if (!slugValido(id)) {
        return false;
    }
    const auto caminho = pastaDesafiosCustom(pastaBase) / (std::string(id) + ".ovdesafio");
    std::error_code ec;
    return std::filesystem::remove(caminho, ec);
}
