#pragma once

#include <string>
#include <string_view>
#include <vector>

// Para um erro 42P01 (tabela desconhecida) ou 42703 (coluna desconhecida), sugere o nome
// certo: primeiro a troca de idioma (ovelhas -> sheep no modo inglês, e o contrário),
// depois o nome mais parecido entre os candidatos. Devolve vazio quando não há palpite bom.
std::string sugerirNome(std::string_view erro, std::string_view codigo,
                        const std::vector<std::string>& tabelas,
                        const std::vector<std::string>& colunas);

// O nome entre aspas (ou após "column") que o PostgreSQL diz não existir.
std::string nomeDesconhecido(std::string_view erro);
