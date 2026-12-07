#pragma once

#include <string>
#include <string_view>

// Texto que completa a última palavra de 'prefixo' (o que está antes do cursor): um atalho
// da sala quando a palavra começa com '/', ou uma palavra-chave SQL. Com uma única opção,
// inclui o espaço final. Vazio quando nada combina.
std::string complemento(std::string_view prefixo);
