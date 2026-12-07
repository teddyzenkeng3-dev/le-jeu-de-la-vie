#ifndef TEST_UNITAIRE_HPP
#define TEST_UNITAIRE_HPP

#include "metier/Grille.hpp"
#include "metier/Regle.hpp"

/**
 * @brief Regroupe les fonctions de tests unitaires du moteur de simulation.
 */
class TestUnitaire {
public:
    /**
     * @brief Fait évoluer grilleInit sur nbIter générations selon regle et vérifie
     *        que le résultat est exactement égal à grilleAttendue.
     * @throw std::invalid_argument si nbIter < 0.
     */
    static bool verifierEvolution(const Grille& grilleInit,
        int nbIter,
        const Grille& grilleAttendue,
        const Regle& regle);

    /**
     * @brief Exécute la suite complète des tests unitaires et affiche le bilan.
     * @return true si tous les tests ont réussi, false sinon.
     */
    static bool executerTousLesTests();
};

#endif // TEST_UNITAIRE_HPP