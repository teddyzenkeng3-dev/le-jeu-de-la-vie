#include <iostream>
#include "presentation/AffichageConsole.hpp"

void AffichageConsole::afficher(const Grille& grille, int iteration) {
    std::cout << "=== Iteration " << iteration << " ===\n";

    const int lignes = grille.getLignes();
    const int colonnes = grille.getColonnes();

    for (int l = 0; l < lignes; ++l) {
        for (int c = 0; c < colonnes; ++c) {
            if (c > 0) {
                std::cout << ' ';
            }
            std::cout << (grille.getCellule(l, c).estVivante() ? '1' : '0');
        }
        std::cout << '\n';
    }
    std::cout << '\n';
}

bool AffichageConsole::estActif() const {
    // En mode console, il n'y a pas de fenêtre que l'utilisateur peut fermer
    return true;
}

void AffichageConsole::attendreProchaineIteration() {
    // Aucune temporisation en mode console : on enchaîne directement
}