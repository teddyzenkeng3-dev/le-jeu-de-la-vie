#include "metier/RegleConway.hpp"
#include "metier/EtatMort.hpp"
#include "metier/EtatVivant.hpp"

std::shared_ptr<const EtatCellule> RegleConway::calculerProchainEtat(
    const Cellule& cellule, int voisins) const {
    const bool vivante = cellule.estVivante();

    if ((!vivante && voisins == 3) || (vivante && (voisins == 2 || voisins == 3))) {
        return EtatVivant::instance();
    }
    return EtatMort::instance();
}
