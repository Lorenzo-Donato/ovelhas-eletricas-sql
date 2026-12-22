#pragma once

#include <array>
#include <string_view>

namespace praticas_interno {
enum class Banco {
    rebanho,
    oficina,
    estoqueInsert,
    estoqueUpdateDelete,
    estoqueOnConflict,
    ocorrenciasGrant,
    painel,
    indiceSimples,
    indiceParcial,
    rede
};

struct Par {
    std::string_view pt;
    std::string_view en;
};

struct Pratica {
    Banco banco;
    bool ordenada;
    Par tema;
    Par titulo;
    Par objetivo;
    Par conceito;     // Nível 1: princípio conceitual (m.licao)
    Par estrategia;   // Nível 2: sequência de raciocínio (m.exemploDidatico)
    Par estrutura;    // Nível 3: tabelas, colunas e técnicas (m.dica)
    Par explicacao;   // Nível 5: explicação comentada do modelo (m.explicacaoDoModelo)
    Par recompensa;
    std::string_view exemplo;
};

const std::array<Pratica, 18>& praticasInicio();
const std::array<Pratica, 18>& praticasFinais();
}
