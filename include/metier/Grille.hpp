#ifndef GRILLE_HPP
#define GRILLE_HPP

#include <memory>
#include <vector>
#include "metier/Cellule.hpp"
#include "metier/EtatCellule.hpp"
#include "metier/Regle.hpp"

/**
 * @brief Représente la grille 2D contenant les cellules (indexée en [ligne][colonne]).
 */
class Grille {
private:
    int lignes;
    int colonnes;
    std::vector<std::vector<Cellule>> cellules;

    void verifierCoordonnees(int ligne, int col) const;

public:
    Grille(int lignes, int colonnes);

    int getLignes() const;
    int getColonnes() const;

    const Cellule& getCellule(int ligne, int col) const;
    void setCellule(int ligne, int col, std::shared_ptr<const EtatCellule> etat);

    int compterVoisinsVivants(int ligne, int col) const;
    Grille calculerGenerationSuivante(const Regle& regle) const;

    bool operator==(const Grille& autre) const;
};

#endif // GRILLE_HPP