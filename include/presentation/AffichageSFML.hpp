#ifndef AFFICHAGE_SFML_HPP
#define AFFICHAGE_SFML_HPP

#include <SFML/Graphics.hpp>
#include "presentation/InterfaceAffichage.hpp"

/**
 * @brief Affichage graphique temps réel via SFML.
 *
 * Contrôles clavier :
 * - Fermer la fenêtre ou Échap : arrête la simulation.
 * - Espace : met en pause ou reprend.
 * - Flèche Haut / Bas : accélère ou ralentit le délai entre deux générations.
 */
class AffichageSFML : public InterfaceAffichage {
private:
    sf::RenderWindow fenetre;
    int tailleCellule;
    int delaiMs;
    bool enPause;

    void gererEvenements();

public:
    AffichageSFML(int largeur, int hauteur, int tailleCellule = 20, int delaiMs = 150);

    void afficher(const Grille& grille, int iteration) override;
    bool estActif() const override;
    void attendreProchaineIteration() override;
};

#endif // AFFICHAGE_SFML_HPP