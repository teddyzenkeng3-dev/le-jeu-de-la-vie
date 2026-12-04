cmake_minimum_required(VERSION 3.16)
project(Le_jeu_de_la_vie LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_library(metier STATIC
    src/metier/EtatVivant.cpp
    src/metier/EtatMort.cpp
    src/metier/Cellule.cpp
)
target_include_directories(metier PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_executable(jeu_de_la_vie
    src/main.cpp
)
target_link_libraries(jeu_de_la_vie PRIVATE metier)