cmake_minimum_required(VERSION 3.20)
project(3_6_Projet_recherche_operationnelle C)

set(CMAKE_C_STANDARD 11)

set(SOURCES_COMMUNES
        src/transport.h
        fonctions/lecture_affichage.c
        fonctions/balas_hammer.c
        fonctions/nord_ouest_et_complexite.c
        fonctions/marche_pied.c
)

# Executable 1 : Programme principal (resolution + 48 traces)
add_executable(3_6_transport
        src/main.c
        ${SOURCES_COMMUNES}
)

# Executable 2 : Etude de complexite + generation des graphiques SVG
add_executable(3_6_complexite
        complexite/complexite.c
        ${SOURCES_COMMUNES}
)
target_link_libraries(3_6_complexite m)