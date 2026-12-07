#include <algorithm>
#include <exception>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include "io/GestionFichier.hpp"
#include "metier/Grille.hpp"
#include "metier/RegleConway.hpp"
#include "orchestration/Jeu.hpp"
#include "presentation/AffichageConsole.hpp"
#include "presentation/AffichageSFML.hpp"
#include "tests/TestUnitaire.hpp"

namespace {
    void afficherAide(const char* nomProgramme) {
        std::cerr << "Utilisation :\n"
            << "  " << nomProgramme << " --test\n"
            << "  " << nomProgramme << " <fichier_grille> console <nb_iterations>\n"
            << "  " << nomProgramme << " <fichier_grille> sfml <nb_iterations> [delai_ms]\n";
    }

    int parserEntierPositifOuNul(const std::string& texte, const std::string& nomParametre) {
        std::size_t pos = 0;
        int valeur = 0;
        try {
            valeur = std::stoi(texte, &pos);
        }
        catch (const std::exception&) {
            throw std::invalid_argument(nomParametre + " doit être un entier valide : " + texte);
        }
        if (pos != texte.size() || valeur < 0) {
            throw std::invalid_argument(nomParametre + " doit être un entier positif ou nul : " + texte);
        }
        return valeur;
    }

    // Adapte la taille d'une cellule en pixels aux dimensions de la grille
    int calculerTailleCellule(int lignes, int colonnes) {
        constexpr int LARGEUR_CIBLE_PX = 800;
        constexpr int HAUTEUR_CIBLE_PX = 600;
        const int tailleParCol = LARGEUR_CIBLE_PX / colonnes;
        const int tailleParLigne = HAUTEUR_CIBLE_PX / lignes;
        return std::clamp(std::min(tailleParCol, tailleParLigne), 4, 40);
    }
} // namespace

int main(int argc, char* argv[]) {
    try {
        if (argc < 2) {
            afficherAide(argv[0]);
            return 1;
        }

        const std::string premierArg = argv[1];

        // Mode 1 : Tests unitaires
        if (premierArg == "--test") {
            if (argc != 2) {
                afficherAide(argv[0]);
                return 1;
            }
            return TestUnitaire::executerTousLesTests() ? 0 : 1;
        }

        // Mode 2 : Simulation (console ou sfml)
        if (argc < 4 || argc > 5) {
            afficherAide(argv[0]);
            return 1;
        }

        const std::string cheminFichier = argv[1];
        const std::string mode = argv[2];
        const int maxIterations = parserEntierPositifOuNul(argv[3], "nb_iterations");

        Grille grille = GestionFichier::chargerGrille(cheminFichier);
        auto regle = std::make_unique<RegleConway>();

        if (mode == "console") {
            if (argc != 4) {
                afficherAide(argv[0]);
                return 1;
            }
            const std::string dossierSortie = GestionFichier::creerDossierSortie(cheminFichier);
            auto affichage = std::make_unique<AffichageConsole>();

            Jeu jeu(std::move(grille),
                std::move(regle),
                std::move(affichage),
                maxIterations,
                dossierSortie);
            jeu.lancer();
            std::cout << "Sorties sauvegardees dans : " << dossierSortie << '\n';
        }
        else if (mode == "sfml") {
            int delaiMs = 150;
            if (argc == 5) {
                delaiMs = parserEntierPositifOuNul(argv[4], "delai_ms");
            }

            const int tailleCellule = calculerTailleCellule(grille.getLignes(), grille.getColonnes());
            auto affichage = std::make_unique<AffichageSFML>(
                grille.getColonnes(), grille.getLignes(), tailleCellule, delaiMs);

            Jeu jeu(std::move(grille),
                std::move(regle),
                std::move(affichage),
                maxIterations);
            jeu.lancer();
        }
        else {
            std::cerr << "Erreur : mode inconnu '" << mode << "' (attendu : console ou sfml).\n";
            afficherAide(argv[0]);
            return 1;
        }

        return 0;
    }
    catch (const std::exception& e) {
        std::cerr << "Erreur : " << e.what() << '\n';
        return 1;
    }
}