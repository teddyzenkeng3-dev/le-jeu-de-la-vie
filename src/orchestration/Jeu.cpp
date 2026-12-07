#include <stdexcept>
#include <utility>
#include "orchestration/Jeu.hpp"
#include "io/GestionFichier.hpp"

Jeu::Jeu(Grille grilleInitiale,
    std::unique_ptr<Regle> regleEvolution,
    std::unique_ptr<InterfaceAffichage> interfaceAffichage,
    int nbMaxIterations,
    const std::string& cheminDossierSortie)
    : grille(std::move(grilleInitiale)),
    regle(std::move(regleEvolution)),
    affichage(std::move(interfaceAffichage)),
    dossierSortie(cheminDossierSortie),
    maxIterations(nbMaxIterations) {
    if (!regle) {
        throw std::invalid_argument("La règle d'évolution ne peut pas être nulle.");
    }
    if (!affichage) {
        throw std::invalid_argument("L'interface d'affichage ne peut pas être nulle.");
    }
    if (maxIterations < 0) {
        throw std::invalid_argument("Le nombre maximal d'itérations ne peut pas être négatif.");
    }
}

void Jeu::lancer() {
    int iteration = 0;
    bool estStable = false;

    while (iteration <= maxIterations && affichage->estActif() && !estStable) {
        // 1. Présentation et sauvegarde de la génération courante
        affichage->afficher(grille, iteration);

        if (!dossierSortie.empty()) {
            GestionFichier::sauvegarderIteration(grille, dossierSortie, iteration);
        }

        // 2. Arrêt propre dès que la dernière génération demandée est affichée/sauvegardée
        if (iteration == maxIterations) {
            break;
        }

        // 3. Temporisation / événements utilisateur (utile surtout en mode SFML)
        affichage->attendreProchaineIteration();
        if (!affichage->estActif()) {
            break;
        }

        // 4. Calcul de la génération suivante et détection de stabilité
        Grille grilleSuivante = grille.calculerGenerationSuivante(*regle);
        if (grilleSuivante == grille) {
            estStable = true;
        }
        else {
            grille = std::move(grilleSuivante);
            ++iteration;
        }
    }
}