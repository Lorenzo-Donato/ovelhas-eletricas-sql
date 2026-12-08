#include "i18n/criterios.hpp"
#include "i18n/idioma.hpp"
#include "i18n/identificadores.hpp"

#include <algorithm>
#include <utility>

std::string traduzirCriterio(std::string_view criterio) {
    if (idiomaAtual() == Idioma::portugues) {
        return std::string(criterio);
    }
    using Par = std::pair<std::string_view, std::string_view>;
    static constexpr Par traducoes[] = {
        {"A view deve expor apenas os IDs", "Expose only IDs in the view"},
        {"Adicione UNIQUE a assinatura", "Make assinatura unique"},
        {"Adicione a chave estrangeira com CASCADE", "Add the foreign key with CASCADE"},
        {"Atualize a antena", "Update the antenna"},
        {"Autorize a leitura de id", "Allow reads of id"},
        {"Cadastre o sino", "Register the bell"},
        {"Combine as chaves e indexe só pendências do setor 7", "Use both keys and index only pending pulses in sector 7"},
        {"Conceda SELECT a vigia", "Grant SELECT to vigia"},
        {"Conceda leitura da view", "Grant access to read the view"},
        {"Confira as três frequências", "Check all three frequencies"},
        {"Confira o inventário final", "Check the final inventory"},
        {"Confirme 35 no sino", "Commit the bell at 35"},
        {"Confirme 45 na ponte", "Commit the bridge at 45"},
        {"Confirme ponte em 42 e sino em 37", "Commit the bridge at 42 and the bell at 37"},
        {"Confirme ponte em 45 e sino em 35", "Commit the bridge at 45 and the bell at 35"},
        {"Confirme ponte em 50 e sino de volta a 10", "Commit the bridge at 50 and restore the bell to 10"},
        {"Crie a tabela baias", "Create the baias table"},
        {"Crie um B-tree composto com setor primeiro e hora depois", "Create a composite B-tree with setor first and hora second"},
        {"Declare codigo text e capacidade integer NOT NULL", "Declare codigo text and capacidade integer NOT NULL"},
        {"Defina a chave da baia", "Define the pen's primary key"},
        {"Defina a chave de codigo", "Define the primary key on codigo"},
        {"Defina as colunas e a chave de sectors", "Define the columns and primary key of sectors"},
        {"Defina as colunas e a chave de sheep", "Define the columns and primary key of sheep"},
        {"Defina o UNIQUE composto", "Define the composite UNIQUE constraint"},
        {"Identifique cada baia pelo setor e número", "Identify each pen by sector and pen number"},
        {"Identifique cada par rádio e canal", "Identify every radio and channel pair"},
        {"Defina as chaves dos postos e turnos", "Define the keys for posts and shifts"},
        {"Defina orbit_channels com chave em orbit", "Define orbit_channels with primary key on orbit"},
        {"Imponha (probe, channel) como chave de probe_assignments", "Enforce (probe, channel) as primary key of probe_assignments"},
        {"Garanta que (orbit, channel) exista em orbit_channels", "Ensure (orbit, channel) exists in orbit_channels"},
        {"Migre todos os pares sem perdas", "Migrate every assignment without loss"},
        {"Crie a tabela sector_totals com chave em sector", "Create the sector_totals table with primary key on sector"},
        {"Mantenha ledger_entries e popule os totais iniciais", "Keep ledger_entries and populate the initial totals"},
        {"Sincronize sector_totals após INSERT, UPDATE e DELETE", "Synchronize sector_totals after INSERT, UPDATE, and DELETE"},
        {"Imponha unicidade em notebook", "Enforce uniqueness on notebook"},
        {"Imponha unicidade no par bairro e crachá", "Enforce uniqueness on district and badge together"},
        {"Ligue cada canal ao seu rádio", "Link each channel to its radio"},
        {"Ligue cada turno ao seu posto", "Link each shift to its post"},
        {"Preserve a chave primária do cadastro", "Keep the registry primary key"},
        {"Preserve a chave primária do livro", "Keep the ledger primary key"},
        {"Restaure as leituras sem sobrescrever versões confirmadas", "Recover readings without overwriting confirmed versions"},
        {"Preserve o rádio sem canal", "Preserve the radio without channels"},
        {"Retenha cada canal uma vez por rádio", "Keep each channel once per radio"},
        {"Deixe ponte em 55 e sino em 10", "Leave the bridge at 55 and the bell at 10"},
        {"Exija capacidade > 0 com CHECK", "Use CHECK to require capacidade > 0"},
        {"Exija capacidade inteira positiva", "Require a positive integer capacity"},
        {"Gere vagas a partir da ocupação", "Generate vagas from current occupancy"},
        {"Indexe lower(origem) somente onde estado = 'pendente'", "Index lower(origem) only where estado = 'pendente'"},
        {"Indexe setor crescente e hora decrescente", "Index setor ascending and hora descending"},
        {"Indexe upper(origem) somente para pulsos lidos", "Index upper(origem) only for read pulses"},
        {"Instale e valide bilhetes_baia", "Add and validate bilhetes_baia"},
        {"Ligue baia_codigo a baias(codigo) com FOREIGN KEY", "Reference baias(codigo) from baia_codigo with a foreign key"},
        {"Ligue cada baia ao seu setor com FOREIGN KEY", "Link each pen to its sector with a foreign key"},
        {"Migre cada baia uma vez com a capacidade original", "Migrate each pen once with its original capacity"},
        {"Migre cada setor uma vez", "Migrate each sector once"},
        {"Mantenha 35 no sino", "Keep the bell at 35"},
        {"Marque o sino como pronto", "Set the bell to 'pronto'"},
        {"Preserve a ponte em 20", "Keep the bridge at 20"},
        {"Preserve o farol e mantenha só os três itens finais", "Preserve farol and keep only the final three items"},
        {"Preserve o farol e os três canais finais", "Preserve farol and the final three channels"},
        {"Preserve o registro de ocorrência", "Preserve the incident record"},
        {"Preserve os bilhetes e as baias originais", "Preserve the original notes and pens"},
        {"Preserve os dois circuitos", "Preserve both circuits"},
        {"Preserve os registros", "Preserve the records"},
        {"Proteja mensagem", "Keep mensagem private"},
        {"Reconstrua todos os registros originais sem perdas", "Reconstruct all original records without loss"},
        {"Referencie a chave composta de pens", "Reference the composite key of pens"},
        {"Registre a reserva na fila", "Put the spare in the queue"},
        {"Remova simulado", "Remove simulado"},
        {"Restrinja a tabela base", "Restrict access to the base table"},
        {"Retire UPDATE e mantenha a tabela sem privilégios de escrita", "Revoke UPDATE and keep the table read-only for vigia"},
        {"Retire a escrita", "Revoke write access"},
        {"Só o sino deve mudar", "Only the bell should change"},
        {"Use abertura text NOT NULL DEFAULT aberta", "Use abertura text NOT NULL DEFAULT 'aberta'"},
        {"Use codigo como chave primária", "Use codigo as the primary key"},
        {"Use B-tree com station seguido de recorded_at", "Use a B-tree with station followed by recorded_at"},
        {"Inclua charge como coluna de cobertura", "Include charge as a covering column"},
        {"Use setor e hora como chaves e id como coluna incluída", "Use setor and hora as keys and INCLUDE id"},
        {"Valide a ocupação", "Validate occupancy bounds"}
    };
    const auto it = std::ranges::find(traducoes, criterio, &Par::first);
    // Os critérios citam tabelas e colunas; no modo inglês elas têm nomes ingleses.
    return textoEmIngles(it == std::end(traducoes) ? criterio : it->second);
}
