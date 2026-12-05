cmake_minimum_required(VERSION 3.16)
project(ovelhas_eletricas VERSION 1.0 LANGUAGES CXX)

find_package(PostgreSQL REQUIRED)
add_executable(ovelhas src/main.cpp src/banco.cpp src/campanha.cpp)
target_compile_features(ovelhas PRIVATE cxx_std_20)
target_link_libraries(ovelhas PRIVATE PostgreSQL::PostgreSQL)
set_target_properties(ovelhas PROPERTIES CXX_EXTENSIONS OFF)

if(MSVC)
    target_compile_options(ovelhas PRIVATE /W4 /utf-8)
else()
    target_compile_options(ovelhas PRIVATE -Wall -Wextra -Wpedantic)
endif()
