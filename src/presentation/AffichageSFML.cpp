#include <algorithm>
#include <stdexcept>
#include <string>
#include "presentation/AffichageSFML.hpp"

namespace {
    // Bornes et pas de réglage pour le contrôle interactif de la vitesse au clavier
    constexpr int DELAI_MIN_MS = 10;
    constexpr int DELAI_MAX_MS = 2000;
    constexpr int PAS_DELAI_MS = 25;
    constexpr int TRANCHE_ATTENTE_MS = 10;
} // namespace

AffichageSFML::AffichageSFML(int largeur, int hauteur, int tailleCellulePx, int delaiInitialMs)
    : tailleCellule(tailleCellulePx),
    delaiMs(delaiInitialMs),
    enPause(false) {
    if (largeur <= 0 || hauteur <= 0) {
        throw std::invalid_argument("Les dimensions de la fenêtre SFML doivent être strictement positives.");
    }
    if (tailleCellule <= 0) {
        throw std::invalid_argument("La taille d'une cellule doit être strictement positive.");
    }
    if (delaiMs < 0) {
        throw std::invalid_argument("Le délai entre deux itérations ne peut pas être négatif.");
    }

    // Conversion des dimensions logiques (nb colonnes / nb lignes) en pixels
    const unsigned int largeurPx = static_cast<unsigned int>(largeur * tailleCellule);
    const unsigned int hauteurPx = static_cast<unsigned int>(hauteur * tailleCellule);
    fenetre.create(sf::VideoMode(largeurPx, hauteurPx), "Jeu de la Vie");
    // Limite à 60 FPS pour éviter de surcharger le CPU inutilement
    fenetre.setFramerateLimit(60);
}

// Dépile tous les événements SFML en attente (fermeture fenêtre et raccourcis clavier)
void AffichageSFML::gererEvenements() {
    sf::Event event{};
    while (fenetre.pollEvent(event)) {
        if (event.type == sf::Event::Closed) {
            fenetre.close();
        }
        else if (event.type == sf::Event::KeyPressed) {
            if (event.key.code == sf::Keyboard::Escape) {
                fenetre.close();
            }
            else if (event.key.code == sf::Keyboard::Space) {
                enPause = !enPause;
                if (enPause) {
                    fenetre.setTitle("Jeu de la Vie [PAUSE - Espace pour reprendre]");
                }
            }
            else if (event.key.code == sf::Keyboard::Up) {
                // Flèche Haut : accélère la simulation en réduisant le délai entre générations
                delaiMs = std::max(DELAI_MIN_MS, delaiMs - PAS_DELAI_MS);
            }
            else if (event.key.code == sf::Keyboard::Down) {
                // Flèche Bas : ralentit la simulation en augmentant le délai
                delaiMs = std::min(DELAI_MAX_MS, delaiMs + PAS_DELAI_MS);
            }
        }
    }
}

void AffichageSFML::afficher(const Grille& grille, int iteration) {
    gererEvenements();
    if (!fenetre.isOpen()) {
        return;
    }

    fenetre.setTitle("Jeu de la Vie - Iteration " + std::to_string(iteration) +
        " (" + std::to_string(delaiMs) + " ms)");

    // Fond gris anthracite pour contraster avec les cellules vivantes
    fenetre.clear(sf::Color(30, 30, 30));

    // Réduit le carré de 1 px (si possible) pour laisser apparaître un fin quadrillage
    const float cote = static_cast<float>(std::max(1, tailleCellule - 1));
    sf::RectangleShape carre(sf::Vector2f(cote, cote));
    carre.setFillColor(sf::Color(240, 240, 240));

    const int lignes = grille.getLignes();
    const int colonnes = grille.getColonnes();

    for (int l = 0; l < lignes; ++l) {
        for (int c = 0; c < colonnes; ++c) {
            if (grille.getCellule(l, c).estVivante()) {
                // Attention : X correspond à la colonne (c) et Y correspond à la ligne (l)
                carre.setPosition(static_cast<float>(c * tailleCellule),
                    static_cast<float>(l * tailleCellule));
                fenetre.draw(carre);
            }
        }
    }

    fenetre.display();
}

bool AffichageSFML::estActif() const {
    return fenetre.isOpen();
}

void AffichageSFML::attendreProchaineIteration() {
    sf::Clock horloge;

    // Découpe l'attente en tranches de 10 ms plutôt qu'un seul sleep(delaiMs) :
    // cela garde la fenêtre réactive (pause, vitesse, fermeture) même si delaiMs est élevé.
    while (fenetre.isOpen() && (enPause || horloge.getElapsedTime().asMilliseconds() < delaiMs)) {
        gererEvenements();
        if (fenetre.isOpen()) {
            sf::sleep(sf::milliseconds(TRANCHE_ATTENTE_MS));
        }
    }
}