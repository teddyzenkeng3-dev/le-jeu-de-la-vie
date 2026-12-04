#include <stdexcept>
#include <utility>
#include "metier/Cellule.hpp"

Cellule::Cellule(std::shared_ptr<const EtatCellule> etatInitial) {
    setEtat(std::move(etatInitial));
}

bool Cellule::estVivante() const {
    return etat->estVivante();
}

std::shared_ptr<const EtatCellule> Cellule::getEtat() const {
    return etat;
}

void Cellule::setEtat(std::shared_ptr<const EtatCellule> nouvelEtat) {
    if (!nouvelEtat) {
        throw std::invalid_argument("L'état d'une cellule ne peut pas être nul.");
    }
    etat = std::move(nouvelEtat);
}