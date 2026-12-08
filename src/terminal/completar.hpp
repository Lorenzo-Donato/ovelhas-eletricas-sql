#pragma once

#include "nucleo/resposta.hpp"
#include "terminal/terminal.hpp"

#include <span>
#include <string>
#include <string_view>
#include <utility>

// Texto que completa a última palavra de 'prefixo' (o que está antes do cursor): um atalho
// da sala ou do editor quando a linha começa com '/', ou uma palavra-chave SQL, tabela, CTE,
// coluna ou apelido.coluna do esquema atual. Com uma única opção, inclui o espaço final.
std::string complemento(std::string_view prefixo, Canal canal = Canal::sql,
                        std::span<const TabelaCatalogo> catalogo = {}, bool stringsConformes = true);

class EscopoCatalogo {
public:
    EscopoCatalogo(Terminal& terminal, ProvedorCatalogo catalogo,
                   ProvedorStringsConformes stringsConformes = {}) : terminal_(terminal) {
        if (catalogo || stringsConformes) {
            terminal_.definirCatalogo(std::move(catalogo), std::move(stringsConformes));
            ativo_ = true;
        }
    }
    ~EscopoCatalogo() {
        if (ativo_) {
            terminal_.definirCatalogo({}, {});
        }
    }
    EscopoCatalogo(const EscopoCatalogo&) = delete;
    EscopoCatalogo& operator=(const EscopoCatalogo&) = delete;

private:
    Terminal& terminal_;
    bool ativo_ = false;
};
