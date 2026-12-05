#pragma once

#include "motor/jornada.hpp"
#include "sql/laboratorio.hpp"

#include <memory>

class BancadaSql {
public:
    BancadaSql(std::string_view conexao, Jornada& jornada, LicaoId id);
    Tentativa enviar(std::string sql);
    Tentativa checar();
    std::optional<std::pair<Resultado, Tentativa>> plano();
    void reiniciar();

    const Missao& missao() const { return missao_; }
    Rascunho& rascunho() { return rascunho_; }
    Estatistica& estatistica() { return estatistica_; }
    Laboratorio& laboratorio() { return *laboratorio_; }

private:
    std::string conexao_;
    const Missao& missao_;
    Rascunho& rascunho_;
    Estatistica& estatistica_;
    std::unique_ptr<Laboratorio> laboratorio_;
};
