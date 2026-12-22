#include "sql/sugestao.hpp"
#include "i18n/identificadores.hpp"
#include "i18n/idioma.hpp"

#include <algorithm>
#include <cctype>
#include <numeric>

namespace {
std::size_t distancia(std::string_view a, std::string_view b) {
    std::vector<std::size_t> linha(b.size() + 1);
    std::iota(linha.begin(), linha.end(), 0);
    for (std::size_t i = 1; i <= a.size(); ++i) {
        auto diagonal = linha[0];
        linha[0] = i;
        for (std::size_t j = 1; j <= b.size(); ++j) {
            const auto acima = linha[j];
            linha[j] = std::min({linha[j] + 1, linha[j - 1] + 1, diagonal + (a[i - 1] == b[j - 1] ? 0 : 1)});
            diagonal = acima;
        }
    }
    return linha[b.size()];
}

std::string entreAspas(std::string_view texto, std::size_t de) {
    const auto abre = texto.find('"', de);
    const auto fecha = abre == texto.npos ? texto.npos : texto.find('"', abre + 1);
    return fecha == texto.npos ? std::string{} : std::string(texto.substr(abre + 1, fecha - abre - 1));
}
}

namespace {
// O engano mais provável depois de trocar de idioma: usar o nome do outro esquema.
std::string nomeDoOutroIdioma(const std::string& minusculo) {
    if (idiomaAtual() == Idioma::ingles && identificadorPortugues(minusculo)) {
        return "In English mode, " + minusculo + " is called " + std::string(identificadorEmIngles(minusculo)) + ".";
    }
    if (idiomaAtual() == Idioma::portugues) {
        if (const auto pt = identificadorEmPortugues(minusculo); !pt.empty()) {
            return "No modo português, " + minusculo + " se chama " + std::string(pt) + ".";
        }
    }
    return {};
}

// Só um nome entre aspas chega ao erro com maiúsculas: sem aspas, o PostgreSQL já teria convertido.
std::string caixaEntreAspas(const std::string& nome, const std::string& minusculo, const std::vector<std::string>& candidatos) {
    if (nome == minusculo || std::ranges::find(candidatos, minusculo) == candidatos.end()) {
        return {};
    }
    return mensagem("Entre aspas duplas, o PostgreSQL respeita maiúsculas e minúsculas: \"" + nome + "\" não é " + minusculo
                        + ". Sem aspas, " + nome + " e " + minusculo + " são o mesmo nome. Tire as aspas ou escreva " + minusculo + ".",
                    "Inside double quotes, PostgreSQL keeps upper and lower case: \"" + nome + "\" is not " + minusculo
                        + ". Without quotes, " + nome + " and " + minusculo + " are the same name. Drop the quotes or write " + minusculo + ".");
}

const std::string* maisParecido(const std::string& nome, const std::vector<std::string>& candidatos) {
    const std::string* melhor = nullptr;
    std::size_t menor = 0;
    for (const auto& candidato : candidatos) {
        const auto d = distancia(nome, candidato);
        if (d > 0 && (!melhor || d < menor)) {
            melhor = &candidato;
            menor = d;
        }
    }
    return melhor && menor <= std::max<std::size_t>(1, nome.size() / 3) ? melhor : nullptr;
}
}

std::string nomeDesconhecido(std::string_view erro) {
    if (const auto relacao = erro.find("relation \""); relacao != erro.npos) {
        if (const auto coluna = erro.find("column "); coluna == erro.npos || coluna > relacao) {
            return entreAspas(erro, relacao);
        }
    }
    const auto coluna = erro.find("column ");
    if (coluna == erro.npos) {
        return {};
    }
    auto inicio = coluna + 7;
    if (inicio < erro.size() && erro[inicio] == '"') {
        return entreAspas(erro, coluna);
    }
    auto fim = inicio;
    while (fim < erro.size() && !std::isspace(static_cast<unsigned char>(erro[fim]))) {
        ++fim;
    }
    auto nome = erro.substr(inicio, fim - inicio);
    if (const auto ponto = nome.rfind('.'); ponto != nome.npos) {
        nome.remove_prefix(ponto + 1); // o.nomee -> nomee
    }
    return std::string(nome);
}

std::string sugerirNome(std::string_view erro, std::string_view codigo,
                        const std::vector<std::string>& tabelas,
                        const std::vector<std::string>& colunas) {
    if (codigo != "42P01" && codigo != "42703") {
        return {};
    }
    if (erro.find("missing FROM-clause entry") != erro.npos) {
        return mensagem("Todo apelido usado como apelido.coluna precisa aparecer no FROM ou num JOIN (FROM ovelhas AS o).",
                        "Every alias used as alias.column must appear in FROM or a JOIN (FROM sheep AS s).");
    }
    const auto nome = nomeDesconhecido(erro);
    if (nome.empty()) {
        return {};
    }
    std::string minusculo(nome);
    std::ranges::transform(minusculo, minusculo.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    const auto& candidatos = codigo == "42P01" ? tabelas : colunas;
    for (auto dica : {nomeDoOutroIdioma(minusculo), caixaEntreAspas(nome, minusculo, candidatos)}) {
        if (!dica.empty()) {
            return dica;
        }
    }
    // Em inglês o PostgreSQL já sugere colunas parecidas na linha HINT; em português
    // traduzimos o palpite para evitar que a dica fique escondida em inglês.
    if (erro.find("HINT:") != erro.npos && idiomaAtual() != Idioma::portugues) {
        return {};
    }
    const auto* melhor = maisParecido(minusculo, candidatos);
    return melhor ? mensagem("Você quis dizer ", "Did you mean ") + *melhor + "?" : std::string{};
}

std::string avisoDeRebanho(const std::vector<std::string>& tabelas, bool emTransacao) {
    std::string nomes;
    for (std::size_t i = 0; i < tabelas.size(); ++i) {
        if (i > 0) {
            nomes += i + 1 == tabelas.size() ? mensagem(" e ", " and ") : ", ";
        }
        nomes += tabelas[i];
    }
    const bool varias = tabelas.size() > 1;
    std::string aviso = varias
        ? mensagem("O rebanho se dispersou: as tabelas " + nomes + " saíram do pasto, e o desafio precisa delas. ",
                   "The flock scattered: tables " + nomes + " left the pasture, and the challenge needs them. ")
        : mensagem("O rebanho se dispersou: a tabela " + nomes + " saiu do pasto, e o desafio precisa dela. ",
                   "The flock scattered: table " + nomes + " left the pasture, and the challenge needs it. ");
    if (emTransacao) {
        aviso += mensagem("A transação ainda está aberta: ROLLBACK desfaz a queda. Ou use",
                          "The transaction is still open: ROLLBACK undoes the drop. Or use");
    } else {
        aviso += mensagem("Use", "Use");
    }
    return aviso + mensagem(" /reiniciar para recomeçar com os dados iniciais (num chefe, o início do objetivo)."
                            " Seu rascunho fica guardado.",
                            " /reset to start over with the original data (in a boss fight, the start of the objective)."
                            " Your draft stays saved.");
}

std::string tabelaPerdida(std::string_view erro, const std::vector<std::string>& perdidas) {
    const auto nome = nomeDesconhecido(erro);
    if (nome.empty() || std::ranges::find(perdidas, nome) == perdidas.end()) {
        return {};
    }
    return mensagem("A tabela " + nome + " foi derrubada nesta bancada. /reiniciar traz o rebanho de volta.",
                    "Table " + nome + " was dropped in this console. /reset brings the flock back.");
}
