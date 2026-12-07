#ifndef REGLE_CONWAY_HPP
#define REGLE_CONWAY_HPP

#include "metier/Regle.hpp"

/**
 * Implémentation des règles classiques du Jeu de la Vie de John Conway.
 *
 * - Morte avec exactement 3 voisines vivantes -> devient vivante.
 * - Vivante avec 2 ou 3 voisines vivantes -> reste vivante.
 * - Sinon -> meurt ou reste morte.
 */
class RegleConway : public Regle {
public:
    std::shared_ptr<const EtatCellule> calculerProchainEtat(
        const Cellule& cellule, int voisins) const override;
};

#endif // REGLE_CONWAY_HPP