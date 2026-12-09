#include "terminal/editor.hpp"
#include "i18n/idioma.hpp"

#include "nucleo/modelo.hpp"
#include "nucleo/lexico.hpp"
#include "nucleo/limites.hpp"

#include <iostream>

std::optional<EdicaoSql> editarEmLinhas(Terminal& terminal, std::string_view inicial,
                                      bool (*comandoDaSala)(std::string_view), bool stringsConformes) {
    std::string sql(inicial);
    terminal.titulo(texto("Editor de rascunho SQL", "Built-in SQL Editor"));
    std::cout << texto("  Escreva ou cole o roteiro. Separe as instruções com ponto e vírgula.\n"
                       "  /rodar executa · /guardar salva · /limpar esvazia · /cancelar ou Ctrl-C descarta a edição\n",
                       "  Type or paste your script. Separate statements with semicolons.\n"
                       "  /run runs the script · /keep saves · /clear empties it · /cancel or Ctrl-C discards edits\n");
    if (!sql.empty()) {
        std::cout << texto("  Rascunho existente. Use /limpar antes de colar outro roteiro.\n",
                           "  Existing draft. Use /clear before pasting a replacement.\n");
        std::cout << limpo(sql, true) << '\n';
    }
    bool cancelado = false;
    while (const auto linha = terminal.ler(texto("rascunho> ", "draft> "), Canal::editor, &cancelado)) {
        if (cancelado) {
            return std::nullopt;
        }
        terminal.lembrar(Canal::editor, *linha);
        const auto comando = minusculas(aparar(*linha));
        if (comando.starts_with('/') && lexico::saldoDeParenteses(sql, stringsConformes)) {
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
            if (comandoDaSala(comando)) {
                std::cout << texto("  Use /guardar ou /cancelar para voltar ao prompt sql>.\n",
                                   "  Use /keep or /cancel to return to the sql> prompt.\n");
                continue;
            }
        }
        const bool separar = !sql.empty() && sql.back() != '\n';
        if (sql.size() + linha->size() + 1 + separar > limiteSql) {
            std::cout << texto("  O rascunho chegou ao limite de 64 KiB. Use /guardar, /limpar ou /cancelar.\n", "  The draft reached 64 KiB. Use /keep, /clear, or /cancel.\n");
            continue;
        }
        if (separar) {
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
        // No celular, o campo é um pedaço de SQL: o app abre a bancada com o começo da consulta.
        terminal.evento("fragmento", sql + std::string(modelo.partes[i]));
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
    std::cout << "\n" << limpo(sql, true) << '\n';
    return sql;
}
