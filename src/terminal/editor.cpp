#include "terminal/editor.hpp"
#include "i18n/idioma.hpp"

#include "campanha/modelo.hpp"
#include "sql/limites.hpp"

#include <iostream>

std::optional<EdicaoSql> editarEmLinhas(Terminal& terminal, std::string_view inicial) {
    std::string sql(inicial);
    terminal.titulo(texto("Editor de rascunho SQL", "Built-in SQL Editor"));
    std::cout << texto("  Escreva ou cole o roteiro. Separe as instruções com ponto e vírgula.\n"
                       "  /rodar executa · /guardar salva o rascunho · /limpar esvazia · /cancelar descarta a edição\n",
                       "  Type or paste your script. Separate statements with semicolons.\n"
                       "  /run runs the script · /keep saves the draft · /clear empties it · /cancel discards edits\n");
    if (!sql.empty()) {
        std::cout << sql << '\n';
    }
    while (const auto linha = terminal.ler(texto("rascunho> ", "draft> "), Canal::editor)) {
        const auto comando = minusculas(aparar(*linha));
        if (comando == "/rodar" || comando == "/guardar" || comando == "/run" || comando == "/keep") {
            return EdicaoSql{std::move(sql), comando == "/rodar" || comando == "/run"};
        }
        if (comando == "/cancelar" || comando == "/cancel") {
            return std::nullopt;
        }
        if (comando == "/limpar" || comando == "/clear") {
            sql.clear();
            continue;
        }
        if (sql.size() + linha->size() + 1 > limiteSql) {
            std::cout << texto("  O rascunho chegou ao limite de 64 KiB. Use /guardar, /limpar ou /cancelar.\n", "  The draft reached 64 KiB. Use /keep, /clear, or /cancel.\n");
            continue;
        }
        if (!sql.empty() && sql.back() != '\n') {
            sql += '\n';
        }
        sql += *linha + '\n';
    }
    return EdicaoSql{std::move(sql), false};
}

std::optional<std::string> preencher(Terminal& terminal, const Preencher& modelo) {
    std::string sql;
    std::cout << '\n';
    for (std::size_t i = 0; i < modelo.campos.size(); ++i) {
        std::cout << modelo.partes[i] << '[' << modelo.campos[i] << ']';
    }
    std::cout << modelo.partes.back() << "\n\n";
    for (std::size_t i = 0; i < modelo.campos.size(); ++i) {
        const auto resposta = terminal.ler(std::string(modelo.campos[i]) + " > ", Canal::campo);
        if (!resposta || minusculas(aparar(*resposta)) == "/cancelar" || minusculas(aparar(*resposta)) == "/cancel") {
            return std::nullopt;
        }
        if (aparar(*resposta).empty()) {
            std::cout << texto("  O campo ficou vazio. Use /preencher para tentar novamente.\n", "  The field is empty. Use /fill to try again.\n");
            return std::nullopt;
        }
        sql += std::string(modelo.partes[i]) + aparar(*resposta);
    }
    sql += modelo.partes.back();
    std::cout << "\n" << sql << '\n';
    return sql;
}
