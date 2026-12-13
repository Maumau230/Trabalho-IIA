cmake_minimum_required(VERSION 3.16)
project(tp2_iia C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_executable(tp2_iia
    src/main.c
    src/problema.c
    src/utils.c
    src/pesquisa_local.c
    src/algoritmo_genetico.c
    src/hibridos.c
    src/experiencias.c
)

target_include_directories(tp2_iia PRIVATE src)

if(MSVC)
    target_compile_options(tp2_iia PRIVATE /W4)
else()
    target_compile_options(tp2_iia PRIVATE -Wall -Wextra -O2)
    target_link_libraries(tp2_iia PRIVATE m)
endif()
