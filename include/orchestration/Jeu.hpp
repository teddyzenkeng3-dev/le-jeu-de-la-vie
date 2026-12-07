#ifndef JEU_HPP
#define JEU_HPP

#include <memory>
#include <string>
#include "metier/Grille.hpp"
#include "metier/Regle.hpp"
#include "presentation/InterfaceAffichage.hpp"

/**
 * @brief Orchestrateur de la simulation.
 *
 * Relie la grille, la règle d'évolution, l'affichage polymorphique et la sauvegarde
 * optionnelle dans un dossier de sortie.
 */
class Jeu {
private:
    Grille grille;
    std::unique_ptr<Regle> regle;
    std::unique_ptr<InterfaceAffichage> affichage;
    std::string dossierSortie;
    int maxIterations;

public:
    /**
     * @brief Construit une simulation par injection de dépendances.
     * @param maxIterations Nombre maximal d'évolutions (g0 jusqu'à gN).
     * @param dossierSortie Chemin du dossier de sauvegarde (vide en mode graphique).
     * @throw std::invalid_argument si regle ou affichage est nul, ou si maxIterations < 0.
     */
    Jeu(Grille grille,
        std::unique_ptr<Regle> regle,
        std::unique_ptr<InterfaceAffichage> affichage,
        int maxIterations,
        const std::string& dossierSortie = "");

    void lancer();
};

#endif // JEU_HPP