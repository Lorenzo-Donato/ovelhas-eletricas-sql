#include "campanha/catalogo.hpp"
#include "i18n/idioma.hpp"

const std::array<Distrito, totalDistritos> distritos = {{
    {"Pasto de Espera", "Primeiras consultas", R"ART(
       .                         .
          _  _          _  _
        _( \/ )_      _( \/ )_
       (       o>    (       o>
        '-m-m-'       '-m-m-'
   ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
)ART", "Oito aponta a trilha de cascalho que desce até os arcos sobre a água. Adiante, os painéis da Estação das Pontes piscam fora de compasso — é lá que os cabos de cada setor se encontram."},
    {"Estação das Pontes", "Relações e agregações", R"ART(
            |\                    /|
       _____|_\__________________/_|_____
       \___/\___/\___/\___/\___/\___/___/
     ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
)ART", "Com os trens liberados, a trilha do fio cortado leva direto às portas de ferro da Oficina de Lã. Lá dentro, faíscas de solda iluminam bancadas inteiras à espera de reconstrução."},
    {"Oficina de Lã", "Estrutura e integridade", R"ART(
           _____   ___   _____
          |     |_|   |_|     |
          |  [o]     [o]   [] |
       ___|_________//________|___
          /_/  /_/     \_\  \_\
)ART", "Com o fio de cobre guardado e as baias firmes, o rebanho atravessa o corredor até o Arquivo do Vigia. Entre prateleiras de fitas e carimbos, a gravação original da ordem ainda espera leitura."},
    {"Arquivo do Vigia", "Dados e permissões", R"ART(
     +--------+  +--------+  +----+
     | -   -  |  | -   -  |  | () |
     | ,===.  |  | ,===.  |  | || |
     +--------+  +--------+  +----+
)ART", "Cobre abre a escotilha atrás das estantes de fita. Uma escada de ferro desce rumo ao Subsolo da Hora, de onde sobe o compasso metálico de um relógio que controla cada confirmação da rede."},
    {"Subsolo da Hora", "Transações e consultas em etapas", R"ART(
             .--------.
           .'    12    '.
          | 9    |     3 |
          |      o--     |
           '.     6    .'
             '--------'
)ART", "Seguindo o cabo que mergulha sob as engrenagens, o grupo emerge sob o feixe giratório do Farol dos Sonhos. A escada em espiral leva ao topo, onde a fonte do sino espera a última vigília."},
    {"Farol dos Sonhos", "Janelas, índices e recursão", R"ART(
            .     /\     .
         <------ /[]\ ------>
                |::::|
                | [] |
       _________|____|_________
)ART", ""}
}};

const Distrito& distrito(int indice) {
    if (idiomaAtual() == Idioma::portugues) {
        return distritos.at(indice);
    }
    static const auto ingles = [] {
        auto locais = distritos;
        locais[0] = {"Holding Pasture", "First queries", locais[0].arte,
            "Oito points down the gravel track toward the arches over the water. Ahead, the Bridge Station boards blink out of step—that is where every sector's cables meet."};
        locais[1] = {"Bridge Station", "Relationships and aggregates", locais[1].arte,
            "With the trains moving again, the trail of the cut wire leads straight to the iron doors of the Wool Workshop. Inside, welding sparks light up benches waiting to be rebuilt."};
        locais[2] = {"Wool Workshop", "Structure and integrity", locais[2].arte,
            "With the copper wire stowed and the pens secure, the flock crosses the hall into the Guard's Archive. Among shelves of tapes and stamps, the original recording of the order is still waiting."};
        locais[3] = {"Guard's Archive", "Data and privileges", locais[3].arte,
            "Cobre lifts the hatch behind the tape racks. An iron stair descends into the Clock Basement, where the metallic beat of a clock governs every confirmation on the network."};
        locais[4] = {"Clock Basement", "Transactions and staged queries", locais[4].arte,
            "Following the cable beneath the gears, the group emerges under the sweeping beam of the Dream Lighthouse. The spiral stair leads to the top, where the source of the bell awaits the final vigil."};
        locais[5] = {"Dream Lighthouse", "Windows, indexes and recursion", locais[5].arte, ""};
        return locais;
    }();
    return ingles.at(indice);
}
