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
)ART", "Oito põe a orelha no chão. O sino das cinco bateu dentro da terra, onde os cabos deveriam levar só energia."},
    {"Estação das Pontes", "Relações e agregações", R"ART(
            |\                    /|
       _____|_\__________________/_|_____
       \___/\___/\___/\___/\___/\___/___/
     ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
)ART", "Os registros da estação mostram que o sino chegou a todos os setores. Alguém na oficina cortou o fio de resposta."},
    {"Oficina de Lã", "Estrutura e integridade", R"ART(
           _____   ___   _____
          |     |_|   |_|     |
          |  [o]     [o]   [] |
       ___|_________//________|___
          /_/  /_/     \_\  \_\
)ART", "Íris entrega o fio arrancado. No cobre, uma inscrição microscópica identifica a voz que ordenava o despertar. A voz é de Oito."},
    {"Arquivo do Vigia", "Dados e permissões", R"ART(
     +--------+  +--------+  +----+
     | -   -  |  | -   -  |  | () |
     | ,===.  |  | ,===.  |  | || |
     +--------+  +--------+  +----+
)ART", "O registro contém o pedido de Oito para que o rebanho só acorde quando pedir. O controlador perdeu a última parte da frase."},
    {"Subsolo da Hora", "Transações e consultas em etapas", R"ART(
             .--------.
           .'    12    '.
          | 9    |     3 |
          |      o--     |
           '.     6    .'
             '--------'
)ART", "Quando o sino volta a funcionar, ele toca uma única vez. A rede responde de baixo do Farol, com vozes que Oito reconhece."},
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
            "Oito presses one ear to the ground. The five o'clock bell rang underground, where the cables should only carry power."};
        locais[1] = {"Bridge Station", "Relationships and aggregates", locais[1].arte,
            "The station logs show that the bell reached every sector. Someone in the workshop cut the wire that carried the reply."};
        locais[2] = {"Wool Workshop", "Structure and integrity", locais[2].arte,
            "Íris hands you the cut wire. A tiny inscription identifies the voice that ordered the wake-up. It belongs to Oito."};
        locais[3] = {"Guard's Archive", "Data and privileges", locais[3].arte,
            "The log contains Oito's request to wake the flock only when they ask. The controller lost the last part of the sentence."};
        locais[4] = {"Clock Basement", "Transactions and staged queries", locais[4].arte,
            "When the bell works again, it rings once. The network answers from beneath the Lighthouse, with voices Oito recognizes."};
        locais[5] = {"Dream Lighthouse", "Windows, indexes and recursion", locais[5].arte, ""};
        return locais;
    }();
    return ingles.at(indice);
}
