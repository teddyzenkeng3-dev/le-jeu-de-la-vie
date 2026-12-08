#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include "tests/TestUnitaire.hpp"
#include "io/GestionFichier.hpp"
#include "metier/Cellule.hpp"
#include "metier/EtatMort.hpp"
#include "metier/EtatVivant.hpp"
#include "metier/RegleConway.hpp"
#include "orchestration/Jeu.hpp"
#include "presentation/InterfaceAffichage.hpp"

namespace fs = std::filesystem;

namespace {
    // Structure RAII : crée un dossier temporaire isolé pour les tests I/O
    // et le supprime automatiquement à la sortie du bloc (même en cas d'exception)
    struct DossierTemporaire {
        fs::path chemin;

        explicit DossierTemporaire(fs::path p) : chemin(std::move(p)) {
            std::error_code ec;
            fs::remove_all(chemin, ec);
            fs::create_directories(chemin);
        }

        ~DossierTemporaire() {
            std::error_code ec;
            fs::remove_all(chemin, ec);
        }

        DossierTemporaire(const DossierTemporaire&) = delete;
        DossierTemporaire& operator=(const DossierTemporaire&) = delete;
    };

    // Helper pour construire rapidement une grille à partir des coordonnées (ligne, col) vivantes
    Grille construireGrille(int lignes,
        int colonnes,
        const std::vector<std::pair<int, int>>& cellulesVivantes) {
        Grille g(lignes, colonnes);
        for (const auto& [ligne, col] : cellulesVivantes) {
            g.setCellule(ligne, col, EtatVivant::instance());
        }
        return g;
    }

    // Permet d'évaluer tous les cas d'un même test sans s'arrêter dès la première erreur
    void verifierDetail(bool condition, const char* description, bool& ok) {
        if (!condition) {
            std::cerr << "  -> [DETAIL ECHEC] " << description << '\n';
            ok = false;
        }
    }

    void enregistrerResultat(const std::string& nomTest,
        bool succes,
        int& nbReussis,
        int& nbTotal) {
        ++nbTotal;
        if (succes) {
            ++nbReussis;
            std::cout << "[OK]    " << nomTest << '\n';
        }
        else {
            std::cout << "[ECHEC] " << nomTest << '\n';
        }
    }

    // Le mode binaire empêche Windows de convertir '\n' en '\r\n' lors des tests de formatage
    void ecrireFichier(const fs::path& chemin, const std::string& contenu, bool binaire = false) {
        const auto mode = binaire ? (std::ios::out | std::ios::binary) : std::ios::out;
        std::ofstream f(chemin, mode);
        f << contenu;
    }

    // Vérifie qu'un fichier corrompu ou inexistant déclenche bien une std::runtime_error
    bool verifierExceptionChargement(const fs::path& chemin, const char* description, bool& ok) {
        try {
            (void)GestionFichier::chargerGrille(chemin.string());
            std::cerr << "  -> [DETAIL ECHEC] " << description << " (aucune exception levee)\n";
            ok = false;
            return false;
        }
        catch (const std::runtime_error&) {
            return true;
        }
    }

    // Teste exhaustivement les transitions de Conway (sous-population, survie, naissance, surpopulation)
    bool testerRegleConway(const Regle& regle) {
        const Cellule morte(EtatMort::instance());
        const Cellule vivante(EtatVivant::instance());
        bool ok = true;

        verifierDetail(!regle.calculerProchainEtat(morte, 0)->estVivante(), "Morte + 0 voisin -> morte", ok);
        verifierDetail(!regle.calculerProchainEtat(morte, 2)->estVivante(), "Morte + 2 voisins -> morte", ok);
        verifierDetail(regle.calculerProchainEtat(morte, 3)->estVivante(), "Morte + 3 voisins -> vivante", ok);
        verifierDetail(!regle.calculerProchainEtat(morte, 4)->estVivante(), "Morte + 4 voisins -> morte", ok);
        verifierDetail(!regle.calculerProchainEtat(morte, 8)->estVivante(), "Morte + 8 voisins -> morte", ok);

        verifierDetail(!regle.calculerProchainEtat(vivante, 0)->estVivante(), "Vivante + 0 voisin -> morte", ok);
        verifierDetail(!regle.calculerProchainEtat(vivante, 1)->estVivante(), "Vivante + 1 voisin -> morte", ok);
        verifierDetail(regle.calculerProchainEtat(vivante, 2)->estVivante(), "Vivante + 2 voisins -> vivante", ok);
        verifierDetail(regle.calculerProchainEtat(vivante, 3)->estVivante(), "Vivante + 3 voisins -> vivante", ok);
        verifierDetail(!regle.calculerProchainEtat(vivante, 4)->estVivante(), "Vivante + 4 voisins -> morte", ok);
        verifierDetail(!regle.calculerProchainEtat(vivante, 8)->estVivante(), "Vivante + 8 voisins -> morte", ok);

        return ok;
    }

    // Vérifie les préconditions du modèle (pointeur nul, dimensions invalides, hors bornes, bords)
    bool testerGrilleEtExceptions(const Regle& regle) {
        bool ok = true;

        // 1. Etat nul interdit dans Cellule
        bool exEtatNul = false;
        try {
            Cellule c(nullptr);
        }
        catch (const std::invalid_argument&) {
            exEtatNul = true;
        }
        verifierDetail(exEtatNul, "Cellule(nullptr) leve std::invalid_argument", ok);

        // 2. Dimensions invalides dans Grille
        bool exDimZero = false;
        try {
            Grille g(0, 5);
        }
        catch (const std::invalid_argument&) {
            exDimZero = true;
        }
        verifierDetail(exDimZero, "Grille(0, 5) leve std::invalid_argument", ok);

        bool exDimNeg = false;
        try {
            Grille g(3, -2);
        }
        catch (const std::invalid_argument&) {
            exDimNeg = true;
        }
        verifierDetail(exDimNeg, "Grille(3, -2) leve std::invalid_argument", ok);

        // 3. Coordonnées hors bornes
        Grille g(3, 3);
        bool exGetBornes = false;
        try {
            (void)g.getCellule(3, 0);
        }
        catch (const std::out_of_range&) {
            exGetBornes = true;
        }
        verifierDetail(exGetBornes, "getCellule(3, 0) leve std::out_of_range", ok);

        bool exSetBornes = false;
        try {
            g.setCellule(0, -1, EtatVivant::instance());
        }
        catch (const std::out_of_range&) {
            exSetBornes = true;
        }
        verifierDetail(exSetBornes, "setCellule(0, -1) leve std::out_of_range", ok);

        // 4. Nombre d'itérations négatif dans verifierEvolution
        bool exIterNeg = false;
        try {
            (void)TestUnitaire::verifierEvolution(g, -1, g, regle);
        }
        catch (const std::invalid_argument&) {
            exIterNeg = true;
        }
        verifierDetail(exIterNeg, "verifierEvolution(nbIter = -1) leve std::invalid_argument", ok);

        // 5. Comptage de voisins aux coins et au centre (bloc 2x2 dans 4x4)
        const Grille bloc = construireGrille(4, 4, { { 1, 1 },{ 1, 2 },{ 2, 1 },{ 2, 2 } });
        verifierDetail(bloc.compterVoisinsVivants(0, 0) == 1, "Coin haut-gauche (0,0) a 1 voisin", ok);
        verifierDetail(bloc.compterVoisinsVivants(0, 3) == 1, "Coin haut-droit (0,3) a 1 voisin", ok);
        verifierDetail(bloc.compterVoisinsVivants(3, 3) == 1, "Coin bas-droit (3,3) a 1 voisin", ok);
        verifierDetail(bloc.compterVoisinsVivants(1, 1) == 3, "Cellule du bloc (1,1) a 3 voisins", ok);

        return ok;
    }

    // Valide la persistance sur disque (écriture/lecture, fins de ligne Windows, fichiers malformés)
    bool testerGestionFichier() {
        bool ok = true;
        try {
            DossierTemporaire tmp(fs::temp_directory_path() / "jeu_de_la_vie_tests_unitaires");

            // Aller-retour sauvegarde -> chargement
            const Grille originale = construireGrille(3, 4, { { 0, 1 },{ 1, 2 },{ 2, 0 } });
            const fs::path entree = tmp.chemin / "demo.txt";
            const std::string dossier = GestionFichier::creerDossierSortie(entree.string());

            verifierDetail(fs::exists(dossier) && fs::is_directory(dossier),
                "Creation dossier demo_out", ok);

            GestionFichier::sauvegarderIteration(originale, dossier, 0);
            const fs::path fichier0 = fs::path(dossier) / "iteration_0.txt";
            verifierDetail(fs::exists(fichier0), "Creation iteration_0.txt", ok);

            const Grille rechargee = GestionFichier::chargerGrille(fichier0.string());
            verifierDetail(rechargee == originale, "Aller-retour sauvegarde/chargement identique", ok);

            // Nettoyage des anciens iteration_*.txt
            GestionFichier::sauvegarderIteration(originale, dossier, 99);
            (void)GestionFichier::creerDossierSortie(entree.string());
            verifierDetail(!fs::exists(fs::path(dossier) / "iteration_99.txt"),
                "Nettoyage des anciens fichiers iteration_*.txt", ok);

            // Fins de ligne Windows (\r\n) en mode binaire
            const fs::path fichierCrlf = tmp.chemin / "crlf.txt";
            ecrireFichier(fichierCrlf, "2 2\r\n1 0\r\n0 1\r\n", true);
            const Grille attendueCrlf = construireGrille(2, 2, { { 0, 0 },{ 1, 1 } });
            verifierDetail(GestionFichier::chargerGrille(fichierCrlf.string()) == attendueCrlf,
                "Chargement fichier avec fins de ligne \\r\\n", ok);

            // Cas d'erreurs sur chargerGrille
            verifierExceptionChargement(tmp.chemin / "absent.txt", "Fichier introuvable", ok);

            ecrireFichier(tmp.chemin / "vide.txt", "");
            verifierExceptionChargement(tmp.chemin / "vide.txt", "Fichier vide", ok);

            ecrireFichier(tmp.chemin / "dim_zero.txt", "0 3\n");
            verifierExceptionChargement(tmp.chemin / "dim_zero.txt", "Dimension nulle", ok);

            ecrireFichier(tmp.chemin / "dim_neg.txt", "-2 3\n");
            verifierExceptionChargement(tmp.chemin / "dim_neg.txt", "Dimension negative", ok);

            ecrireFichier(tmp.chemin / "dim_enorme.txt", "100000 100000\n");
            verifierExceptionChargement(tmp.chemin / "dim_enorme.txt", "Dimensions gigantesques", ok);

            ecrireFichier(tmp.chemin / "val_invalide.txt", "2 2\n0 1\n2 0\n");
            verifierExceptionChargement(tmp.chemin / "val_invalide.txt", "Valeur de cellule 2", ok);

            ecrireFichier(tmp.chemin / "incomplet.txt", "2 2\n0 1\n0\n");
            verifierExceptionChargement(tmp.chemin / "incomplet.txt", "Fichier incomplet", ok);

            ecrireFichier(tmp.chemin / "surplus.txt", "2 2\n0 1\n1 0\n1\n");
            verifierExceptionChargement(tmp.chemin / "surplus.txt", "Donnees en trop", ok);
        }
        catch (const std::exception& e) {
            std::cerr << "  -> [EXCEPTION INATTENDUE] " << e.what() << '\n';
            return false;
        }
        return ok;
    }

    // Doublure de test (Mock) : simule InterfaceAffichage sans ouvrir de fenêtre SFML
    // ni polluer le terminal, tout en enregistrant l'historique des appels de Jeu::lancer()
    class FauxAffichage : public InterfaceAffichage {
    private:
        std::vector<int> iterationsAffichees;
        int nbAttentes = 0;
        int arretApresAttentes = -1; // -1 : reste toujours actif
        bool actif = true;

    public:
        explicit FauxAffichage(int arretApres = -1) : arretApresAttentes(arretApres) {}

        void afficher(const Grille& /*grille*/, int iteration) override {
            iterationsAffichees.push_back(iteration);
        }

        bool estActif() const override {
            return actif;
        }

        void attendreProchaineIteration() override {
            ++nbAttentes;
            if (arretApresAttentes >= 0 && nbAttentes >= arretApresAttentes) {
                actif = false;
            }
        }

        const std::vector<int>& getIterationsAffichees() const {
            return iterationsAffichees;
        }

        int getNbAttentes() const {
            return nbAttentes;
        }
    };

    // Teste la boucle principale de Jeu (nombre d'affichages, arrêt sur stabilité, fermeture vue)
    bool testerOrchestrationJeu() {
        bool ok = true;

        // 1. Gardes du constructeur de Jeu
        bool exRegleNulle = false;
        try {
            Jeu j(Grille(2, 2), nullptr, std::make_unique<FauxAffichage>(), 3);
        }
        catch (const std::invalid_argument&) {
            exRegleNulle = true;
        }
        verifierDetail(exRegleNulle, "Jeu(regle = nullptr) leve std::invalid_argument", ok);

        bool exAffichageNul = false;
        try {
            Jeu j(Grille(2, 2), std::make_unique<RegleConway>(), nullptr, 3);
        }
        catch (const std::invalid_argument&) {
            exAffichageNul = true;
        }
        verifierDetail(exAffichageNul, "Jeu(affichage = nullptr) leve std::invalid_argument", ok);

        bool exMaxNegatif = false;
        try {
            Jeu j(Grille(2, 2), std::make_unique<RegleConway>(), std::make_unique<FauxAffichage>(), -1);
        }
        catch (const std::invalid_argument&) {
            exMaxNegatif = true;
        }
        verifierDetail(exMaxNegatif, "Jeu(maxIterations = -1) leve std::invalid_argument", ok);

        // 2. Blinker sur maxIterations = 4 : doit afficher g0..g4 (5 appels) et attendre 4 fois
        {
            const Grille blinker = construireGrille(5, 5, { { 2, 1 },{ 2, 2 },{ 2, 3 } });
            auto faux = std::make_unique<FauxAffichage>();
            // On conserve un pointeur brut observateur avant de céder la propriété à Jeu via std::move
            const FauxAffichage* espion = faux.get();

            Jeu jeu(blinker, std::make_unique<RegleConway>(), std::move(faux), 4);
            jeu.lancer();

            const std::vector<int> attendu = { 0, 1, 2, 3, 4 };
            verifierDetail(espion->getIterationsAffichees() == attendu,
                "Blinker (N=4) : afficher appele N+1 fois (iterations 0..4)", ok);
            verifierDetail(espion->getNbAttentes() == 4,
                "Blinker (N=4) : attendreProchaineIteration appele exactement N fois", ok);
        }

        // 3. Cas limite maxIterations = 0 : affiche uniquement g0 sans aucune attente
        {
            const Grille blinker = construireGrille(5, 5, { { 2, 1 },{ 2, 2 },{ 2, 3 } });
            auto faux = std::make_unique<FauxAffichage>();
            const FauxAffichage* espion = faux.get();

            Jeu jeu(blinker, std::make_unique<RegleConway>(), std::move(faux), 0);
            jeu.lancer();

            const std::vector<int> attendu = { 0 };
            verifierDetail(espion->getIterationsAffichees() == attendu,
                "Cas limite N=0 : afficher appele 1 fois (iteration 0)", ok);
            verifierDetail(espion->getNbAttentes() == 0,
                "Cas limite N=0 : aucune attente inutile", ok);
        }

        // 4. Grille stable (Bloc 2x2) avec N=10 : arrêt dès l'itération 0
        {
            const Grille bloc = construireGrille(4, 4, { { 1, 1 },{ 1, 2 },{ 2, 1 },{ 2, 2 } });
            auto faux = std::make_unique<FauxAffichage>();
            const FauxAffichage* espion = faux.get();

            Jeu jeu(bloc, std::make_unique<RegleConway>(), std::move(faux), 10);
            jeu.lancer();

            const std::vector<int> attendu = { 0 };
            verifierDetail(espion->getIterationsAffichees() == attendu,
                "Bloc stable (N=10) : arret anticipe apres iteration 0", ok);
        }

        // 5. Fermeture simulée de la vue : estActif() passe à false après 2 attentes
        {
            const Grille blinker = construireGrille(5, 5, { { 2, 1 },{ 2, 2 },{ 2, 3 } });
            auto faux = std::make_unique<FauxAffichage>(2);
            const FauxAffichage* espion = faux.get();

            Jeu jeu(blinker, std::make_unique<RegleConway>(), std::move(faux), 10);
            jeu.lancer();

            const std::vector<int> attendu = { 0, 1 };
            verifierDetail(espion->getIterationsAffichees() == attendu,
                "Fermeture vue apres 2 attentes : affiche uniquement iterations 0 et 1", ok);
            verifierDetail(!espion->estActif(),
                "Fermeture vue : estActif() est bien false en sortie", ok);
        }

        return ok;
    }
} // namespace

bool TestUnitaire::verifierEvolution(const Grille& grilleInit,
    int nbIter,
    const Grille& grilleAttendue,
    const Regle& regle) {
    if (nbIter < 0) {
        throw std::invalid_argument("Le nombre d'itérations d'un test ne peut pas être négatif.");
    }

    Grille courante = grilleInit;
    for (int i = 0; i < nbIter; ++i) {
        courante = courante.calculerGenerationSuivante(regle);
    }

    return courante == grilleAttendue;
}

bool TestUnitaire::executerTousLesTests() {
    const RegleConway regle;
    int nbReussis = 0;
    int nbTotal = 0;

    std::cout << "=== Execution des tests unitaires ===\n";

    // 1. Règles de Conway (0 à 8 voisins, sans court-circuit)
    enregistrerResultat("RegleConway (cas limites 0..8 voisins)",
        testerRegleConway(regle),
        nbReussis,
        nbTotal);

    // 2. Robustesse Cellule / Grille (exceptions et voisins aux coins)
    enregistrerResultat("Grille et Cellule (exceptions et voisins aux coins)",
        testerGrilleEtExceptions(regle),
        nbReussis,
        nbTotal);

    // 3. Entrées / Sorties (GestionFichier)
    enregistrerResultat("GestionFichier (aller-retour, CRLF, nettoyage, erreurs)",
        testerGestionFichier(),
        nbReussis,
        nbTotal);

    // 4. Extinction d'une cellule isolée
    const Grille isolee = construireGrille(3, 3, { { 1, 1 } });
    const Grille vide(3, 3);
    enregistrerResultat("Extinction d'une cellule isolee (1 iteration)",
        verifierEvolution(isolee, 1, vide, regle),
        nbReussis,
        nbTotal);

    // 5. Bords fermés (grille non torique) : ligne 1x3 [1, 1, 1] -> [0, 1, 0] -> [0, 0, 0]
    const Grille bordInit = construireGrille(1, 3, { { 0, 0 },{ 0, 1 },{ 0, 2 } });
    const Grille bordIter1 = construireGrille(1, 3, { { 0, 1 } });
    const Grille bordIter2(1, 3);
    enregistrerResultat("Bords fermes 1x3 : [1,1,1] -> [0,1,0] (1 iteration)",
        verifierEvolution(bordInit, 1, bordIter1, regle),
        nbReussis,
        nbTotal);
    enregistrerResultat("Bords fermes 1x3 : [1,1,1] -> [0,0,0] (2 iterations)",
        verifierEvolution(bordInit, 2, bordIter2, regle),
        nbReussis,
        nbTotal);

    // 6. Bloc 2x2 : structure stable sur 5 itérations
    const Grille bloc = construireGrille(4, 4, { { 1, 1 },{ 1, 2 },{ 2, 1 },{ 2, 2 } });
    enregistrerResultat("Bloc 2x2 stable apres 5 iterations",
        verifierEvolution(bloc, 5, bloc, regle),
        nbReussis,
        nbTotal);

    // 7. Blinker : oscillateur de période 2
    const Grille blinkerHorizontal = construireGrille(5, 5, { { 2, 1 },{ 2, 2 },{ 2, 3 } });
    const Grille blinkerVertical = construireGrille(5, 5, { { 1, 2 },{ 2, 2 },{ 3, 2 } });
    enregistrerResultat("Blinker horizontal -> vertical (1 iteration)",
        verifierEvolution(blinkerHorizontal, 1, blinkerVertical, regle),
        nbReussis,
        nbTotal);
    enregistrerResultat("Blinker retour etat initial (2 iterations)",
        verifierEvolution(blinkerHorizontal, 2, blinkerHorizontal, regle),
        nbReussis,
        nbTotal);

    // 8. Glider 5x10 : décalé de (+1, +1) après 4 itérations
    const Grille glider0 = construireGrille(5, 10, {
        { 0, 2 },
        { 1, 3 },
        { 2, 1 },{ 2, 2 },{ 2, 3 }
        });
    const Grille glider4 = construireGrille(5, 10, {
        { 1, 3 },
        { 2, 4 },
        { 3, 2 },{ 3, 3 },{ 3, 4 }
        });
    enregistrerResultat("Glider 5x10 deplace de (+1, +1) apres 4 iterations",
        verifierEvolution(glider0, 4, glider4, regle),
        nbReussis,
        nbTotal);

    // 9. Cas limite : 0 itération
    enregistrerResultat("Cas limite 0 iteration (grille inchangee)",
        verifierEvolution(glider0, 0, glider0, regle),
        nbReussis,
        nbTotal);

    // 10. Orchestration Jeu (polymorphisme avec FauxAffichage)
    enregistrerResultat("Orchestration Jeu (N+1 affichages, stabilite, fermeture vue)",
        testerOrchestrationJeu(),
        nbReussis,
        nbTotal);

    std::cout << "=== Bilan : " << nbReussis << " / " << nbTotal << " tests reussis ===\n";
    return nbReussis == nbTotal;
}