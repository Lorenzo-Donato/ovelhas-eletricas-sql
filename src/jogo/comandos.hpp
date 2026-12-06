#pragma once

#include "jogo/partida.hpp"

#include <iterator>
#include <optional>
#include <span>
#include <string_view>

// Uma entrada da tabela de comandos de uma cena. 'nomes' reúne os apelidos aceitos,
// em português e em inglês, separados por '|': "sair|quit|q". Assim cada cena declara
// seus comandos num só lugar, em vez de uma cadeia de if/else que cresce a cada recurso.
template <typename Retorno, typename... Args>
struct Comando {
    std::string_view nomes;
    Retorno (*acao)(Args...);
    bool noDificil = true;
};

bool atende(std::string_view nomes, std::string_view digitado);

template <typename Tabela>
auto procurar(const Tabela& tabela, std::string_view digitado) -> decltype(&*std::begin(tabela)) {
    for (const auto& comando : tabela) {
        if (atende(comando.nomes, digitado)) {
            return &comando;
        }
    }
    return nullptr;
}

// Comandos de cena: devolvem a próxima cena, ou nullopt para continuar onde está.
using ComandoDeCena = Comando<std::optional<Cena>, Partida&>;

// Comandos que valem no menu, no mapa e na lista de QUERIES.
std::span<const ComandoDeCena> comandosComuns();

// Procura primeiro na tabela da cena e depois nos comandos comuns.
const ComandoDeCena* comandoDeCena(std::span<const ComandoDeCena> tabela, std::string_view digitado);
