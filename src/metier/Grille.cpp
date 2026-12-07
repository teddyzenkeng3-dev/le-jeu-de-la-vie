#include <stdexcept>
#include <utility>
#include "metier/Grille.hpp"
#include "metier/EtatMort.hpp"

Grille::Grille(int nbLignes, int nbColonnes)
    : lignes(nbLignes), colonnes(nbColonnes) {
    if (lignes <= 0 || colonnes <= 0) {
        throw std::invalid_argument("Les dimensions de la grille doivent être strictement positives.");
    }
    cellules.assign(lignes, std::vector<Cellule>(colonnes, Cellule(EtatMort::instance())));
}

void Grille::verifierCoordonnees(int ligne, int col) const {
    if (ligne < 0 || ligne >= lignes || col < 0 || col >= colonnes) {
        throw std::out_of_range("Coordonnées hors des limites de la grille.");
    }
}

int Grille::getLignes() const {
    return lignes;
}

int Grille::getColonnes() const {
    return colonnes;
}

const Cellule& Grille::getCellule(int ligne, int col) const {
    verifierCoordonnees(ligne, col);
    return cellules[ligne][col];
}

void Grille::setCellule(int ligne, int col, std::shared_ptr<const EtatCellule> etat) {
    verifierCoordonnees(ligne, col);
    cellules[ligne][col].setEtat(std::move(etat));
}

int Grille::compterVoisinsVivants(int ligne, int col) const {
    verifierCoordonnees(ligne, col);
    int nbVoisins = 0;

    for (int dl = -1; dl <= 1; ++dl) {
        for (int dc = -1; dc <= 1; ++dc) {
            if (dl == 0 && dc == 0) {
                continue;
            }
            const int nl = ligne + dl;
            const int nc = col + dc;
            if (nl >= 0 && nl < lignes && nc >= 0 && nc < colonnes) {
                if (cellules[nl][nc].estVivante()) {
                    ++nbVoisins;
                }
            }
        }
    }

    return nbVoisins;
}

Grille Grille::calculerGenerationSuivante(const Regle& regle) const {
    Grille suivante(lignes, colonnes);

    for (int l = 0; l < lignes; ++l) {
        for (int c = 0; c < colonnes; ++c) {
            const int nbVoisins = compterVoisinsVivants(l, c);
            auto nouvelEtat = regle.calculerProchainEtat(cellules[l][c], nbVoisins);
            suivante.setCellule(l, c, std::move(nouvelEtat));
        }
    }

    return suivante;
}

bool Grille::operator==(const Grille& autre) const {
    if (lignes != autre.lignes || colonnes != autre.colonnes) {
        return false;
    }

    for (int l = 0; l < lignes; ++l) {
        for (int c = 0; c < colonnes; ++c) {
            if (cellules[l][c].estVivante() != autre.cellules[l][c].estVivante()) {
                return false;
            }
        }
    }

    return true;
}