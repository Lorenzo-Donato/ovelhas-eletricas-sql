cmake_minimum_required(VERSION 3.18)
project(ovelhas_eletricas VERSION 4.1.2 LANGUAGES CXX)

if(ANDROID AND DEFINED OVE_PG_INCLUDE_DIR AND DEFINED OVE_PG_LIBRARY)
    add_library(PostgreSQL::PostgreSQL UNKNOWN IMPORTED)
    set_target_properties(PostgreSQL::PostgreSQL PROPERTIES
        IMPORTED_LOCATION "${OVE_PG_LIBRARY}"
        INTERFACE_INCLUDE_DIRECTORIES "${OVE_PG_INCLUDE_DIR}")
else()
    find_package(PostgreSQL REQUIRED)
endif()
# No Windows e no Android não há libedit: entrada_windows.cpp e entrada_android.cpp implementam a interface.
if(NOT WIN32 AND NOT ANDROID)
    find_path(LibEdit_INCLUDE_DIR NAMES histedit.h REQUIRED)
    find_library(LibEdit_LIBRARY NAMES edit REQUIRED)
endif()

add_library(ovelhas_cpp INTERFACE)
target_compile_features(ovelhas_cpp INTERFACE cxx_std_20)
target_include_directories(ovelhas_cpp INTERFACE src)
if(MSVC)
    target_compile_options(ovelhas_cpp INTERFACE /W4 /utf-8)
else()
    target_compile_options(ovelhas_cpp INTERFACE -Wall -Wextra -Wpedantic)
endif()
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(idioma STATIC src/i18n/idioma.cpp src/i18n/criterios.cpp src/i18n/identificadores.cpp src/i18n/valores.cpp)
target_link_libraries(idioma PUBLIC ovelhas_cpp)

add_library(campanha STATIC
    src/campanha/catalogo.cpp src/campanha/praticas.cpp src/campanha/praticas_finais.cpp src/campanha/distritos.cpp src/campanha/conversas.cpp src/campanha/guia.cpp
    src/campanha/procedural.cpp src/campanha/guia_pratica.cpp src/campanha/pontes.cpp
    src/campanha/genesis.cpp src/campanha/genesis_capitulos.cpp src/campanha/leviata.cpp
    src/campanha/leviata_recuperacao.cpp src/campanha/horizonte_modelos.cpp src/campanha/apoteose.cpp
    src/campanha/arte.cpp src/campanha/recompensas.cpp src/campanha/temas.cpp
    src/campanha/lobos.cpp src/campanha/ctf.cpp src/campanha/chefes.cpp src/campanha/investigacoes.cpp
    src/campanha/pasto.cpp src/campanha/pasto_ecos.cpp
    src/campanha/estacao.cpp src/campanha/estacao_ecos.cpp
    src/campanha/oficina.cpp src/campanha/oficina_ecos.cpp
    src/campanha/arquivo.cpp src/campanha/arquivo_ecos.cpp
    src/campanha/subsolo.cpp src/campanha/subsolo_ecos.cpp
    src/campanha/farol.cpp src/campanha/farol_ecos.cpp
    src/campanha/queries/catalogo.cpp src/campanha/queries/arquivo.cpp
    src/campanha/queries/rede.cpp src/campanha/queries/revisao.cpp
    src/campanha/queries/bolso_basicas.cpp src/campanha/queries/bolso_analise.cpp
    src/campanha/ingles/traducao.cpp src/campanha/ingles/pasto.cpp src/campanha/ingles/estacao.cpp
    src/campanha/ingles/oficina.cpp src/campanha/ingles/arquivo.cpp src/campanha/ingles/subsolo.cpp
    src/campanha/ingles/farol.cpp src/campanha/ingles/queries.cpp src/campanha/ingles/bolso.cpp)
target_link_libraries(campanha PUBLIC idioma)

add_library(laboratorio_sql STATIC
    src/sql/conexao.cpp src/sql/laboratorio.cpp src/sql/inspecao.cpp src/sql/etapas.cpp src/sql/validacao.cpp src/sql/cronos.cpp
    src/sql/desempenho.cpp src/sql/estrategias.cpp src/sql/linhas.cpp src/sql/tokenizacao.cpp src/sql/sugestao.cpp)
target_link_libraries(laboratorio_sql PUBLIC idioma PostgreSQL::PostgreSQL)
if(WIN32)
    target_link_libraries(laboratorio_sql PRIVATE ws2_32)
endif()

add_library(motor STATIC
    src/motor/jornada.cpp src/motor/jornadas.cpp src/motor/arquivo.cpp src/motor/trava_arquivo.cpp
    src/motor/formato.cpp src/motor/bancada.cpp src/motor/conquistas.cpp src/motor/horizonte.cpp
    src/motor/pasto_livre.cpp)
target_link_libraries(motor PUBLIC campanha laboratorio_sql)

add_library(terminal_sql STATIC
    src/terminal/completar.cpp src/terminal/saida.cpp src/terminal/resultado.cpp
    src/terminal/editor.cpp src/terminal/editor_externo.cpp)
target_link_libraries(terminal_sql PUBLIC idioma)
if(WIN32)
    target_sources(terminal_sql PRIVATE src/terminal/entrada_windows.cpp)
elseif(ANDROID)
    target_sources(terminal_sql PRIVATE src/terminal/entrada_android.cpp)
else()
    target_sources(terminal_sql PRIVATE src/terminal/entrada.cpp)
    target_link_libraries(terminal_sql PRIVATE "${LibEdit_LIBRARY}")
    target_include_directories(terminal_sql PRIVATE "${LibEdit_INCLUDE_DIR}")
endif()

add_executable(ovelhas src/main.cpp
    src/jogo/partida.cpp src/jogo/comandos.cpp src/jogo/mapa.cpp src/jogo/mapa_expansao.cpp src/jogo/menu.cpp src/jogo/estatisticas.cpp
    src/jogo/sala.cpp src/jogo/sala_acoes.cpp src/jogo/sala_console.cpp src/jogo/painel.cpp src/jogo/roteiro.cpp src/jogo/guia.cpp
    src/jogo/revisao.cpp src/jogo/chefe.cpp
    src/jogo/encontro.cpp src/jogo/lobo.cpp src/jogo/coliseu.cpp src/jogo/pontes.cpp src/jogo/genesis.cpp src/jogo/cronos.cpp
    src/jogo/leviata.cpp src/jogo/horizonte.cpp src/jogo/apoteose.cpp src/jogo/devorador.cpp
    src/jogo/pasto_livre.cpp src/jogo/cenas.cpp src/jogo/segredos.cpp src/jogo/trilhas.cpp
    src/jogo/primeiros_passos.cpp src/jogo/exploracao.cpp)
target_link_libraries(ovelhas PRIVATE motor terminal_sql)
target_compile_definitions(ovelhas PRIVATE OVE_VERSAO="${PROJECT_VERSION}")
if(WIN32)
    # O pacote do Windows sobe o PostgreSQL de runtime\postgresql para a sessão.
    target_sources(ovelhas PRIVATE src/servidor_embutido.cpp)
    target_link_libraries(ovelhas PRIVATE ws2_32)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(teste_jornada tests/jornada.cpp)
    target_link_libraries(teste_jornada PRIVATE motor terminal_sql)
    add_test(NAME jornada COMMAND teste_jornada)

    add_executable(teste_campanha tests/campanha_postgres.cpp)
    target_link_libraries(teste_campanha PRIVATE motor)
    add_test(NAME campanha_postgres COMMAND teste_campanha)
    set_tests_properties(campanha_postgres PROPERTIES SKIP_RETURN_CODE 77)

    add_executable(teste_pesadelo tests/pesadelo_postgres.cpp)
    target_link_libraries(teste_pesadelo PRIVATE motor)
    add_test(NAME pesadelo_postgres COMMAND teste_pesadelo)
    set_tests_properties(pesadelo_postgres PROPERTIES SKIP_RETURN_CODE 77)

    add_executable(teste_chefes tests/chefes_postgres.cpp)
    target_link_libraries(teste_chefes PRIVATE motor)
    add_test(NAME chefes_postgres COMMAND teste_chefes)
    set_tests_properties(chefes_postgres PROPERTIES SKIP_RETURN_CODE 77)

    add_executable(teste_negativos tests/negativos_postgres.cpp)
    target_link_libraries(teste_negativos PRIVATE motor)
    add_test(NAME negativos_postgres COMMAND teste_negativos)
    set_tests_properties(negativos_postgres PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 300)

    if(UNIX)
        find_package(Python3 COMPONENTS Interpreter QUIET)
        if(Python3_Interpreter_FOUND)
            add_test(NAME terminal_pty COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/terminal_pty.py" "$<TARGET_FILE:ovelhas>")
            add_test(NAME terminal_dificil COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/terminal_dificil.py" "$<TARGET_FILE:ovelhas>")
            add_test(NAME terminal_rotas COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/terminal_rotas.py" "$<TARGET_FILE:ovelhas>")
            set_tests_properties(terminal_pty terminal_dificil PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 90)
            set_tests_properties(terminal_rotas PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 300)
            # Fitness tests de arquitetura (ADR 0019): camadas, ciclos, SDP e catraca de complexidade.
            add_test(NAME arquitetura COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/ferramentas/painel/gerar.py" --checar)
            set_tests_properties(arquitetura PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)
        endif()
        find_program(PG_INITDB_EXE NAMES initdb)
        find_program(PG_CTL_EXE NAMES pg_ctl)
        find_program(BASH_EXE NAMES bash)
        if(PG_INITDB_EXE AND PG_CTL_EXE AND BASH_EXE)
            add_test(NAME recuperacao_wal COMMAND "${BASH_EXE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/recuperacao_wal.sh")
            set_tests_properties(recuperacao_wal PROPERTIES TIMEOUT 60)
        endif()
    endif()
endif()
