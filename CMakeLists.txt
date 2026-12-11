cmake_minimum_required(VERSION 3.20)
project(3_6_Projet_recherche_operationnelle C)

set(CMAKE_C_STANDARD 11)

set(SOURCES_COMMUNES
        src/transport.h
        src/transport.c
)

# Executable 1 : Programme principal (resolution + 48 traces)
add_executable(3_6_transport
        src/main.c
        ${SOURCES_COMMUNES}
)

# Executable 2 : Etude de complexite
add_executable(3_6_complexite
        complexite/complexite.c
        ${SOURCES_COMMUNES}
)

if(UNIX)
    target_link_libraries(3_6_complexite m)
endif()