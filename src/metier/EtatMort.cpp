#include "metier/EtatMort.hpp"

bool EtatMort::estVivante() const {
    return false;
}

std::shared_ptr<const EtatCellule> EtatMort::instance() {
    static const std::shared_ptr<const EtatCellule> instanceUnique(new EtatMort());
    return instanceUnique;
}
