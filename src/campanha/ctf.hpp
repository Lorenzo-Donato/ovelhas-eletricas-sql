#pragma once

#include "campanha/catalogo.hpp"

// Ovelhas Elétricas CTF: abre junto com QUERIES, ao concluir a Vigília. As seis primeiras
// missões escondem uma flag que o jogador precisa encontrar investigando o banco; as três
// últimas (Defesa do Rebanho) corrigem a falha explorada antes. Tudo roda no esquema
// descartável da bancada, separado do banco do jogo.
const Missao& missaoCtf(int indice);
