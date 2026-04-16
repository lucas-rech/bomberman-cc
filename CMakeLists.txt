cmake_minimum_required(VERSION 3.20) # Versão mínima estável
project(bomberman)

set(CMAKE_CXX_STANDARD 20)

# Isso aqui obriga o programa a embutir as bibliotecas dentro do .exe
if(WIN32)
    set(CMAKE_EXE_LINKER_FLAGS "-static -static-libgcc -static-libstdc++")
endif()

add_executable(bomberman main.cpp)