#pragma once

#include <string>
#include <string_view>
#include <vector>

std::vector<std::string> palavras(std::string_view sql);
bool temTermo(const std::vector<std::string>& tokens, std::string_view termo);

// Um literal, identificador entre aspas ou comentário em aberto pode conter linhas
// que parecem comandos do terminal.
enum class EstadoSql { completo, incompleto, textoAberto };
EstadoSql estadoSql(std::string_view sql);
inline bool sqlIncompleto(std::string_view sql) { return estadoSql(sql) != EstadoSql::completo; }

// O formato de uma solução sem entregar os nomes: palavras-chave, funções, números e
// pontuação ficam; tabelas, colunas, apelidos e textos viram ___.
std::string esqueleto(std::string_view sql);

// Como mostrar um termo exigido ao jogador. Alguns termos são conferidos por uma palavra
// só, para aceitar variações ("LEFT" aceita LEFT JOIN e LEFT OUTER JOIN), mas aparecem
// por inteiro nas mensagens.
std::string_view rotuloDoTermo(std::string_view termo);
