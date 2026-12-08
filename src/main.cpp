#include <algorithm>
#include <exception>
#include <filesystem>
#include <iostream>
#include <memory>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include "io/GestionFichier.hpp"
#include "metier/EtatVivant.hpp"
#include "metier/Grille.hpp"
#include "metier/RegleConway.hpp"
#include "orchestration/Jeu.hpp"
#include "presentation/AffichageConsole.hpp"
#include "presentation/AffichageSFML.hpp"
#include "tests/TestUnitaire.hpp"

namespace fs = std::filesystem;

namespace {
    // Plafonds pour éviter qu'une génération aléatoire ne sature la RAM
    constexpr int MAX_DIMENSION_ALEATOIRE = 10000;
    constexpr long long MAX_CELLULES_ALEATOIRE = 1000000;

    void afficherAide(const char* nomProgramme) {
        std::cerr << "Utilisation :\n"
            << "  " << nomProgramme << "                                                 (menu interactif)\n"
            << "  " << nomProgramme << " --test\n"
            << "  " << nomProgramme << " <fichier_grille> console <nb_iterations>\n"
            << "  " << nomProgramme << " <fichier_grille> sfml <nb_iterations> [delai_ms]\n";
    }

    // Parse un entier >= 0. On vérifie 'pos' car std::stoi("12abc") renverrait 12 sans lever d'exception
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

    // Calcule la taille en pixels d'une cellule pour que la fenêtre SFML tienne autour de 800x600
    // On borne entre 2 px (grandes grilles) et 80 px (petites grilles) pour garder un rendu lisible
    int calculerTailleCellule(int lignes, int colonnes) {
        constexpr int LARGEUR_CIBLE_PX = 800;
        constexpr int HAUTEUR_CIBLE_PX = 600;
        const int tailleParCol = LARGEUR_CIBLE_PX / colonnes;
        const int tailleParLigne = HAUTEUR_CIBLE_PX / lignes;
        return std::clamp(std::min(tailleParCol, tailleParLigne), 2, 80);
    }

    // Instancie les composants (grille, règle, affichage) et lance le moteur de simulation
    void executerSimulation(const std::string& cheminFichier,
        const std::string& mode,
        int maxIterations,
        int delaiMs) {
        Grille grille = GestionFichier::chargerGrille(cheminFichier);
        auto regle = std::make_unique<RegleConway>();

        if (mode == "console") {
            const std::string dossierSortie = GestionFichier::creerDossierSortie(cheminFichier);
            auto affichage = std::make_unique<AffichageConsole>();

            // std::move transfère la propriété des unique_ptr et évite de copier toute la grille
            Jeu jeu(std::move(grille),
                std::move(regle),
                std::move(affichage),
                maxIterations,
                dossierSortie);
            jeu.lancer();
            std::cout << "Sorties sauvegardees dans : " << dossierSortie << '\n';
        }
        else if (mode == "sfml") {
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
            throw std::invalid_argument("Mode inconnu '" + mode + "' (attendu : console ou sfml).");
        }
    }

    // Génère une grille aléatoire via un tirage de Bernoulli selon la densité demandée (en %)
    Grille genererGrilleAleatoire(int lignes, int colonnes, int densitePourcent) {
        // Cast en long long pour éviter un dépassement d'entier sur lignes * colonnes
        const long long nbCellules =
            static_cast<long long>(lignes) * static_cast<long long>(colonnes);
        if (nbCellules > MAX_CELLULES_ALEATOIRE) {
            throw std::invalid_argument(
                "Dimensions trop grandes (maximum " +
                std::to_string(MAX_CELLULES_ALEATOIRE) + " cellules).");
        }

        Grille grille(lignes, colonnes);
        std::mt19937 generateur(std::random_device{}());
        std::bernoulli_distribution tirage(static_cast<double>(densitePourcent) / 100.0);

        for (int l = 0; l < lignes; ++l) {
            for (int c = 0; c < colonnes; ++c) {
                if (tirage(generateur)) {
                    // Toutes les cellules vivantes partagent la même instance immuable (pattern Flyweight)
                    grille.setCellule(l, c, EtatVivant::instance());
                }
            }
        }

        return grille;
    }

    // Localise le dossier data/grilles (même quand Visual Studio lance depuis out/build/x64-Debug)
    fs::path trouverDossierGrilles() {
        const std::vector<fs::path> dossiersCandidats = {
            "data/grilles",
            "../data/grilles",
            "../../data/grilles",
            "../../../data/grilles"
        };

        for (const auto& dossier : dossiersCandidats) {
            std::error_code ec;
            if (fs::exists(dossier, ec) && fs::is_directory(dossier, ec)) {
                return dossier;
            }
        }
        return fs::path("data/grilles");
    }

    // Parcourt le dossier de grilles et retourne la liste triée des fichiers .txt
    std::vector<fs::path> listerGrillesDisponibles() {
        const fs::path dossier = trouverDossierGrilles();
        std::vector<fs::path> fichiers;

        // On passe un std::error_code aux appels filesystem pour ne pas lever d'exception si le dossier est absent
        std::error_code ec;
        if (fs::exists(dossier, ec) && fs::is_directory(dossier, ec)) {
            for (const auto& entree : fs::directory_iterator(dossier, ec)) {
                std::error_code ecEntree;
                if (entree.is_regular_file(ecEntree) && !ecEntree &&
                    entree.path().extension() == ".txt") {
                    fichiers.push_back(entree.path());
                }
            }
        }

        std::sort(fichiers.begin(), fichiers.end());
        return fichiers;
    }

    bool lireLigne(const std::string& invite, std::string& sortie) {
        std::cout << invite;
        return static_cast<bool>(std::getline(std::cin, sortie));
    }

    // Demande un entier >= 0 ; si l'utilisateur appuie juste sur Entrée, on garde valeurParDefaut
    bool demanderEntier(const std::string& invite, int valeurParDefaut, int& resultat) {
        while (true) {
            std::string saisie;
            if (!lireLigne(invite, saisie)) {
                return false;
            }
            if (saisie.empty()) {
                resultat = valeurParDefaut;
                return true;
            }
            try {
                resultat = parserEntierPositifOuNul(saisie, "La valeur");
                return true;
            }
            catch (const std::exception& e) {
                std::cout << "Saisie invalide : " << e.what() << '\n';
            }
        }
    }

    bool demanderEntierBornes(const std::string& invite,
        int minVal,
        int maxVal,
        int valeurParDefaut,
        int& resultat) {
        while (true) {
            int valeur = 0;
            if (!demanderEntier(invite, valeurParDefaut, valeur)) {
                return false;
            }
            if (valeur >= minVal && valeur <= maxVal) {
                resultat = valeur;
                return true;
            }
            std::cout << "Valeur hors limites (" << minVal << " a " << maxVal << ").\n";
        }
    }

    // Affiche les grilles disponibles dans data/grilles ou permet de saisir un chemin libre
    bool demanderFichierGrille(std::string& cheminResultat) {
        const std::vector<fs::path> grilles = listerGrillesDisponibles();

        if (!grilles.empty()) {
            std::cout << "\nDocuments disponibles :\n";
            for (std::size_t i = 0; i < grilles.size(); ++i) {
                std::cout << "  " << (i + 1) << ". " << grilles[i].filename().string() << '\n';
            }
            std::cout << "  0. Saisir un autre chemin manuellement\n";

            const int nbGrilles = static_cast<int>(grilles.size());
            while (true) {
                int choix = 0;
                if (!demanderEntier("Quel document voulez-vous lancer ? [1] : ", 1, choix)) {
                    return false;
                }
                if (choix >= 1 && choix <= nbGrilles) {
                    cheminResultat = grilles[static_cast<std::size_t>(choix - 1)].string();
                    return true;
                }
                if (choix == 0) {
                    break;
                }
                std::cout << "Choix hors limites (0 a " << nbGrilles << ").\n";
            }
        }

        std::string chemin;
        if (!lireLigne("Chemin du fichier grille (.txt) : ", chemin)) {
            return false;
        }
        // Retire les guillemets ajoutés automatiquement lors d'un glisser-déposer dans le terminal Windows
        if (chemin.size() >= 2 && chemin.front() == '"' && chemin.back() == '"') {
            chemin = chemin.substr(1, chemin.size() - 2);
        }
        cheminResultat = chemin;
        return true;
    }

    bool lancerDocumentInteractif(bool modeSfml) {
        std::string cheminFichier;
        if (!demanderFichierGrille(cheminFichier)) {
            return false;
        }

        const int iterDefaut = modeSfml ? 500 : 10;
        int maxIterations = iterDefaut;
        if (!demanderEntier("Nombre d'iterations [" + std::to_string(iterDefaut) + "] : ",
            iterDefaut, maxIterations)) {
            return false;
        }

        int delaiMs = 50;
        if (modeSfml) {
            if (!demanderEntier("Delai entre iterations en ms [50] : ", 50, delaiMs)) {
                return false;
            }
            std::cout << "Controles SFML : Espace = Pause, Fleches Haut/Bas = Vitesse, Echap = Quitter\n";
        }

        executerSimulation(cheminFichier, modeSfml ? "sfml" : "console", maxIterations, delaiMs);
        return true;
    }

    // Menu principal affiché lorsqu'aucun argument n'est fourni en ligne de commande
    int lancerModeInteractif() {
        while (true) {
            std::cout << "\n====================================\n"
                << "      JEU DE LA VIE - MENU\n"
                << "====================================\n"
                << "  1. Lancer les tests unitaires\n"
                << "  2. Simulation mode Console (fichier)\n"
                << "  3. Simulation mode Graphique SFML (fichier)\n"
                << "  4. Generer une grille aleatoire (.txt) puis lancer un document\n"
                << "  0. Quitter\n";

            int choix = 0;
            if (!demanderEntier("Votre choix [3] : ", 3, choix)) {
                return 0;
            }

            if (choix == 0) {
                return 0;
            }

            try {
                if (choix == 1) {
                    std::cout << '\n';
                    (void)TestUnitaire::executerTousLesTests();
                }
                else if (choix == 2 || choix == 3) {
                    if (!lancerDocumentInteractif(choix == 3)) {
                        return 0;
                    }
                }
                else if (choix == 4) {
                    int lignes = 60;
                    int colonnes = 80;
                    int densite = 25;

                    if (!demanderEntierBornes("Nombre de lignes [60] : ", 1, MAX_DIMENSION_ALEATOIRE, 60, lignes) ||
                        !demanderEntierBornes("Nombre de colonnes [80] : ", 1, MAX_DIMENSION_ALEATOIRE, 80, colonnes) ||
                        !demanderEntierBornes("Pourcentage de cellules vivantes (0-100) [25] : ", 0, 100, 25, densite)) {
                        return 0;
                    }

                    std::string nomFichier;
                    if (!lireLigne("Nom du fichier a creer [aleatoire.txt] : ", nomFichier)) {
                        return 0;
                    }
                    if (nomFichier.empty()) {
                        nomFichier = "aleatoire.txt";
                    }
                    // .filename() isole le nom seul pour empêcher d'écrire hors de data/grilles (ex: "../test")
                    fs::path nomPropre = fs::path(nomFichier).filename();
                    if (nomPropre.empty()) {
                        nomPropre = "aleatoire.txt";
                    }
                    if (nomPropre.extension() != ".txt") {
                        nomPropre += ".txt";
                    }

                    const Grille grilleAleatoire = genererGrilleAleatoire(lignes, colonnes, densite);
                    const fs::path cheminSortie = trouverDossierGrilles() / nomPropre;
                    GestionFichier::sauvegarderGrille(grilleAleatoire, cheminSortie.string());
                    std::cout << "Grille aleatoire enregistree dans : " << cheminSortie.string() << '\n';

                    int choixMode = 2;
                    if (!demanderEntierBornes("Mode de lancement (1 = Console, 2 = SFML) [2] : ", 1, 2, 2, choixMode)) {
                        return 0;
                    }
                    if (!lancerDocumentInteractif(choixMode == 2)) {
                        return 0;
                    }
                }
                else {
                    std::cout << "Option inconnue (choisissez 0, 1, 2, 3 ou 4).\n";
                }
            }
            catch (const std::exception& e) {
                std::cerr << "Erreur : " << e.what() << '\n';
            }
        }
    }
} // namespace

int main(int argc, char* argv[]) {
    // Try/catch global pour intercepter toute erreur d'E/S, de format ou d'argument proprement
    try {
        if (argc == 1) {
            return lancerModeInteractif();
        }

        const std::string premierArg = argv[1];

        if (premierArg == "--test") {
            if (argc != 2) {
                afficherAide(argv[0]);
                return 1;
            }
            return TestUnitaire::executerTousLesTests() ? 0 : 1;
        }

        if (argc < 4 || argc > 5) {
            afficherAide(argv[0]);
            return 1;
        }

        const std::string cheminFichier = argv[1];
        const std::string mode = argv[2];
        const int maxIterations = parserEntierPositifOuNul(argv[3], "nb_iterations");

        if (mode == "console" && argc != 4) {
            afficherAide(argv[0]);
            return 1;
        }

        int delaiMs = 150;
        if (mode == "sfml" && argc == 5) {
            delaiMs = parserEntierPositifOuNul(argv[4], "delai_ms");
        }

        executerSimulation(cheminFichier, mode, maxIterations, delaiMs);
        return 0;
    }
    catch (const std::exception& e) {
        std::cerr << "Erreur : " << e.what() << '\n';
        return 1;
    }
}