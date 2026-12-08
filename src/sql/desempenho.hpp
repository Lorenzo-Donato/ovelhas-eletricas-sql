#pragma once

#include "nucleo/modelo.hpp"
#include "sql/laboratorio.hpp"
#include "nucleo/resposta.hpp"

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

inline constexpr int etapasDoDevorador = 4;

struct MedicaoDesempenho {
    bool valida = false;
    double tempoMs = 0.0;
    std::int64_t blocosCache = 0;       // Shared Hit Blocks (buffer cache)
    std::int64_t blocosDisco = 0;       // Shared Read Blocks (armazenamento)
    std::int64_t blocosLidos = 0;       // Total acessado: Shared Hit + Shared Read
    std::int64_t blocosModificados = 0; // Shared Dirtied Blocks
    std::int64_t blocosEscritos = 0;    // Shared Written Blocks
    std::string plano;
    bool usaSeqScan = false;
    bool usaIndexOnly = false;
    bool usaIndice = false;
};

struct AvaliacaoDevorador {
    bool venceu = false;
    bool semForcaBruta = false;
    bool integridadeOk = false;
    bool equivalenciaOk = false;
    bool planejadorLimpo = false;
    MedicaoDesempenho base;
    MedicaoDesempenho atual;
    MedicaoDesempenho leituraBase;
    MedicaoDesempenho leituraAtual;
    double aceleracao = 1.0;
    double reducaoBlocos = 0.0;
    int indicesUsuario = 0;
    std::int64_t bytesIndicesBase = 0;
    std::int64_t bytesIndicesAtual = 0;
    std::vector<std::string> motivos;
};

struct FaseDevoradorInfo {
    std::string_view titulo;
    std::string_view subtitulo;
    std::string_view fala;
    std::string_view contexto;
    std::string_view objetivo;
    std::string_view dica;
    std::string_view tabela;
    std::string_view consultaAlvo;
    bool focaEscrita = false;
};

FaseDevoradorInfo infoFaseDevorador(int fase);

class BatalhaDevorador {
public:
    BatalhaDevorador(std::string_view conexao, int fase);

    int fase() const { return fase_; }
    const FaseDevoradorInfo& info() const { return info_; }
    const MedicaoDesempenho& base() const { return base_; }
    const Resultado& resultadoBase() const { return resultadoBase_; }
    std::int64_t bytesIndicesBase() const { return bytesIndicesBase_; }

    Resultado executarSql(std::string_view sql);
    Resultado listarIndices();
    Resultado esquemaTabela();
    Resultado amostraTabela();
    Resultado explicarAlvo();
    AvaliacaoDevorador avaliar();

private:
    static Missao missaoDaFase(int fase);
    static MedicaoDesempenho analisarPlanoJson(std::string_view json, std::string_view tabelaAlvo);
    pg::Conexao abrirSessaoMedicao() const;
    MedicaoDesempenho medirConsulta(pg::Conexao& conn, std::string_view sql, bool emRollback = false);
    std::int64_t medirBytesIndicesUsuario(pg::Conexao& conn);
    int contarIndicesUsuario(pg::Conexao& conn);
    std::string assinaturaIntegralConfiavel();
    bool verificarPlanejadorLimpo();

    std::string dsn_;
    int fase_ = 0;
    FaseDevoradorInfo info_;
    Missao missao_;
    Laboratorio laboratorio_;
    pg::Conexao sessao_;
    MedicaoDesempenho base_;
    MedicaoDesempenho leituraBase_;
    std::int64_t bytesIndicesBase_ = 0;
    std::string assinaturaBase_;
    Resultado resultadoBase_;
};
