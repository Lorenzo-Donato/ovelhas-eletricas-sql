#pragma once

#include "motor/jornada.hpp"
#include "sql/laboratorio.hpp"

#include <memory>

class BancadaSql {
public:
    BancadaSql(std::string_view conexao, Jornada& jornada, LicaoId id);
    BancadaSql(std::string_view conexao, const Missao& missao, Rascunho& rascunho, Estatistica& stats,
               bool errosDetalhados, std::string dadosProcedurais = {});
    Tentativa enviar(std::string sql);
    Tentativa checar();
    std::optional<std::pair<Resultado, Tentativa>> plano();
    void reiniciar();

    const Missao& missao() const { return missao_; }
    Rascunho& rascunho() { return rascunho_; }
    Estatistica& estatistica() { return estatistica_; }
    Laboratorio& laboratorio() { return *laboratorio_; }
    // Cada /dica nesta visita vai um degrau mais fundo: texto, formato da solução, /modelo.
    int proximaDica() { return ++nivelDica_; }

private:
    std::string conexao_;
    const Missao& missao_;
    Rascunho& rascunho_;
    Estatistica& estatistica_;
    bool errosDetalhados_;
    std::string dadosProcedurais_;
    std::unique_ptr<Laboratorio> laboratorio_;
    int nivelDica_ = 0;
};
