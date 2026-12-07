cmake_minimum_required(VERSION 3.16)
project(Le_jeu_de_la_vie LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 1. Utilise SFML installée sur le système si disponible (ex. libsfml-dev sous Linux),
#    sinon télécharge et compile SFML 2.6.2 automatiquement via FetchContent.
find_package(SFML 2.5 COMPONENTS graphics window system QUIET)
if(NOT SFML_FOUND)
    include(FetchContent)
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
    set(SFML_BUILD_AUDIO OFF CACHE BOOL "" FORCE)
    set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        SFML
        GIT_REPOSITORY https://github.com/SFML/SFML.git
        GIT_TAG 2.6.2
        GIT_SHALLOW ON
    )
    FetchContent_MakeAvailable(SFML)
endif()

if(MSVC)
    add_compile_options(/W4 /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# 1. Couche Métier
add_library(metier STATIC
    src/metier/EtatVivant.cpp
    src/metier/EtatMort.cpp
    src/metier/Cellule.cpp
    src/metier/RegleConway.cpp
    src/metier/Grille.cpp
)
target_include_directories(metier PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

# 2. Couche Entrées / Sorties
add_library(io STATIC
    src/io/GestionFichier.cpp
)
target_link_libraries(io PUBLIC metier)

# 3. Couche Présentation (seule couche liée à SFML)
add_library(presentation STATIC
    src/presentation/AffichageConsole.cpp
    src/presentation/AffichageSFML.cpp
)
target_link_libraries(presentation PUBLIC
    metier
    sfml-graphics
    sfml-window
    sfml-system
)

# 4. Couche Orchestration (ne lie ni presentation ni SFML)
add_library(orchestration STATIC
    src/orchestration/Jeu.cpp
)
target_link_libraries(orchestration PUBLIC metier PRIVATE io)

# 5. Couche Tests unitaires
add_library(tests STATIC
    src/tests/TestUnitaire.cpp
)
target_link_libraries(tests PUBLIC metier PRIVATE io orchestration)

# Exécutable final
add_executable(jeu_de_la_vie
    src/main.cpp
)
target_link_libraries(jeu_de_la_vie PRIVATE
    metier
    io
    presentation
    orchestration
    tests
)