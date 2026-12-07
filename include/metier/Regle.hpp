#ifndef REGLE_HPP
#define REGLE_HPP
#include <memory>
#include "metier/Cellule.hpp"
#include "metier/EtatCellule.hpp"

/**
 * @brief Interface abstraite définissant une règle d'évolution (pattern Strategy).
 */
class Regle {
public:
    virtual ~Regle() = default;

    /**
     * @brief Calcule le prochain état d'une cellule selon son état courant et ses voisins.
     * @param cellule Cellule courante (en lecture seule).
     * @param voisins Nombre de voisines vivantes (entre 0 et 8).
     * @return Pointeur partagé vers le prochain état immuable.
     */
    virtual std::shared_ptr<const EtatCellule> calculerProchainEtat(
        const Cellule& cellule, int voisins) const = 0;
};

#endif // REGLE_HPP