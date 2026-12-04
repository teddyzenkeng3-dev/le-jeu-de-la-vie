#ifndef CELLULE_HPP
#define CELLULE_HPP

#include <memory>
#include "metier/EtatCellule.hpp"

class Cellule {
private:
    std::shared_ptr<const EtatCellule> etat;

public:
    explicit Cellule(std::shared_ptr<const EtatCellule> etat);

    bool estVivante() const;
    std::shared_ptr<const EtatCellule> getEtat() const;
    void setEtat(std::shared_ptr<const EtatCellule> nouvelEtat);
};

#endif // CELLULE_HPP