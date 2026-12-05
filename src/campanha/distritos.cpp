#include "campanha/catalogo.hpp"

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
          |  [o]     [o]  [] |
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
