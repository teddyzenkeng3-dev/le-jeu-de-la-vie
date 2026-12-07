#ifndef INTERFACE_AFFICHAGE_HPP
#define INTERFACE_AFFICHAGE_HPP

#include "metier/Grille.hpp"

/**
 * @brief Contrat abstrait permettant à Jeu de piloter l'affichage sans connaître
 *        l'implémentation concrète (Console ou SFML).
 */
class InterfaceAffichage {
public:
    virtual ~InterfaceAffichage() = default;

    virtual void afficher(const Grille& grille, int iteration) = 0;
    virtual bool estActif() const = 0;
    virtual void attendreProchaineIteration() = 0;
};

#endif // INTERFACE_AFFICHAGE_HPP