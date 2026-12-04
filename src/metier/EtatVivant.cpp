#include "metier/EtatVivant.hpp"

bool EtatVivant::estVivante() const {
    return true;
}

std::shared_ptr<const EtatCellule> EtatVivant::instance() {
    static const std::shared_ptr<const EtatCellule> instanceUnique(new EtatVivant());
    return instanceUnique;
}
