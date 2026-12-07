#ifndef AFFICHAGE_CONSOLE_HPP
#define AFFICHAGE_CONSOLE_HPP

#include "presentation/InterfaceAffichage.hpp"

/**
 * @brief Affichage texte de la grille dans le terminal (std::cout).
 *        Ne gère pas la sauvegarde sur disque (déléguée à GestionFichier via Jeu).
 */
class AffichageConsole : public InterfaceAffichage {
public:
    void afficher(const Grille& grille, int iteration) override;
    bool estActif() const override;
    void attendreProchaineIteration() override;
};

#endif // AFFICHAGE_CONSOLE_HPP