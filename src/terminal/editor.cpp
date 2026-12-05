#include "terminal/editor.hpp"

#include "campanha/modelo.hpp"
#include "sql/limites.hpp"

#include <iostream>

std::optional<EdicaoSql> editarEmLinhas(Terminal& terminal, std::string_view inicial) {
    std::string sql(inicial);
    std::cout << "\n  /rodar executa · /guardar deixa no rascunho · /limpar esvazia · /cancelar descarta a edição\n";
    if (!sql.empty()) {
        std::cout << sql << '\n';
    }
    while (const auto linha = terminal.ler("  ... ", Canal::editor)) {
        const auto comando = minusculas(aparar(*linha));
        if (comando == "/rodar" || comando == "/guardar") {
            return EdicaoSql{std::move(sql), comando == "/rodar"};
        }
        if (comando == "/cancelar") {
            return std::nullopt;
        }
        if (comando == "/limpar") {
            sql.clear();
            continue;
        }
        if (sql.size() + linha->size() + 1 > limiteSql) {
            std::cout << "  O rascunho chegou ao limite de 64 KiB. Use /guardar, /limpar ou /cancelar.\n";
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
        if (!resposta || minusculas(aparar(*resposta)) == "/cancelar") {
            return std::nullopt;
        }
        if (aparar(*resposta).empty()) {
            std::cout << "  O campo ficou vazio. Use /preencher para tentar novamente.\n";
            return std::nullopt;
        }
        sql += std::string(modelo.partes[i]) + aparar(*resposta);
    }
    sql += modelo.partes.back();
    std::cout << "\n" << sql << '\n';
    return sql;
}
