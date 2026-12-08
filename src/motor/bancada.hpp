#pragma once

#include "motor/jornada.hpp"
#include "sql/laboratorio.hpp"

#include <cstddef>
#include <memory>

struct ResumoRetomada {
    std::size_t reaplicados = 0;
    std::size_t comEfeitoParcial = 0;
    std::size_t comErro = 0;
    std::size_t comVolateis = 0;
    bool idiomaDiferente = false;
};

class BancadaSql {
public:
    BancadaSql(std::string_view conexao, Jornada& jornada, LicaoId id);
    BancadaSql(std::string_view conexao, const Missao& missao, Rascunho& rascunho, Estatistica& stats,
               bool errosDetalhados, std::string dadosProcedurais = {});
    Tentativa enviar(std::string sql);
    Tentativa rodarRascunho(bool repetir = false);
    Tentativa checar();
    std::optional<std::pair<Resultado, Tentativa>> plano();
    void reiniciar();

    const Missao& missao() const { return missao_; }
    Rascunho& rascunho() { return rascunho_; }
    Estatistica& estatistica() { return estatistica_; }
    Laboratorio& laboratorio() { return *laboratorio_; }
    const ResumoRetomada& resumoRetomada() const { return resumoRetomada_; }
    // A sequência de dicas recomeça a cada entrada na bancada.
    int proximaDica() { return ++nivelDica_; }
    void guardarResultadoPaginado(Resultado resultado, std::size_t exibidas);
    const Resultado* resultadoPaginado() const { return ultimoResultado_ ? &*ultimoResultado_ : nullptr; }
    std::size_t cursorPaginado() const { return cursorResultado_; }
    void avancarCursorPaginado(std::size_t quantidade);

private:
    void exigirConexao() const;
    std::string conexao_;
    const Missao& missao_;
    Rascunho& rascunho_;
    Estatistica& estatistica_;
    bool errosDetalhados_;
    std::string dadosProcedurais_;
    std::unique_ptr<Laboratorio> laboratorio_;
    ResumoRetomada resumoRetomada_;
    int nivelDica_ = 0;
    std::optional<Resultado> ultimoResultado_;
    std::size_t cursorResultado_ = 0;
};
