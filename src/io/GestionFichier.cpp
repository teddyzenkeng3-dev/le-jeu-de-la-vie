#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>
#include "io/GestionFichier.hpp"
#include "metier/EtatMort.hpp"
#include "metier/EtatVivant.hpp"

namespace fs = std::filesystem;

namespace {
    // Plafonds pour empêcher un fichier malformé de provoquer une allocation mémoire excessive
    constexpr int MAX_DIMENSION = 10000;
    constexpr long long MAX_CELLULES = 1000000;
} // namespace

Grille GestionFichier::chargerGrille(const std::string& chemin) {
    std::ifstream fichier(chemin);
    if (!fichier.is_open()) {
        throw std::runtime_error("Impossible d'ouvrir le fichier d'entrée : " + chemin);
    }

    int lignes = 0;
    int colonnes = 0;
    if (!(fichier >> lignes >> colonnes) || lignes <= 0 || colonnes <= 0) {
        throw std::runtime_error("Dimensions invalides dans le fichier : " + chemin);
    }

    // Cast en long long avant la multiplication pour éviter un débordement d'entier (overflow)
    const long long nbCellules =
        static_cast<long long>(lignes) * static_cast<long long>(colonnes);
    if (lignes > MAX_DIMENSION || colonnes > MAX_DIMENSION || nbCellules > MAX_CELLULES) {
        throw std::runtime_error(
            "Dimensions trop grandes dans le fichier (maximum " +
            std::to_string(MAX_CELLULES) + " cellules) : " + chemin);
    }

    Grille grille(lignes, colonnes);

    for (int l = 0; l < lignes; ++l) {
        for (int c = 0; c < colonnes; ++c) {
            int valeur = 0;
            if (!(fichier >> valeur)) {
                throw std::runtime_error("Données manquantes ou non numériques dans le fichier : " + chemin);
            }
            if (valeur == 1) {
                grille.setCellule(l, c, EtatVivant::instance());
            }
            else if (valeur == 0) {
                grille.setCellule(l, c, EtatMort::instance());
            }
            else {
                throw std::runtime_error("Valeur de cellule invalide (attendu 0 ou 1) dans : " + chemin);
            }
        }
    }

    // Vérifie qu'il ne reste pas de données parasites après les lignes * colonnes valeurs attendues
    std::string surplus;
    if (fichier >> surplus) {
        throw std::runtime_error("Données supplémentaires inattendues à la fin du fichier : " + chemin);
    }

    return grille;
}

// Crée le dossier <nom_entree>_out et purge les anciens fichiers iteration_*.txt s'il existe déjà
std::string GestionFichier::creerDossierSortie(const std::string& cheminEntree) {
    const fs::path chemin(cheminEntree);
    const std::string nomBase = chemin.stem().string();
    if (nomBase.empty()) {
        throw std::runtime_error("Nom de fichier d'entrée invalide : " + cheminEntree);
    }

    const fs::path dossier = chemin.parent_path() / (nomBase + "_out");

    // Utilisation de std::error_code pour gérer les erreurs filesystem avec nos propres exceptions
    std::error_code ec;
    const bool existe = fs::exists(dossier, ec);
    if (ec) {
        throw std::runtime_error("Impossible d'accéder au chemin de sortie : " + dossier.string());
    }

    if (existe) {
        if (!fs::is_directory(dossier, ec) || ec) {
            throw std::runtime_error("Le chemin de sortie existe déjà mais n'est pas un dossier : " + dossier.string());
        }

        // On collecte d'abord les chemins avant de supprimer pour ne pas invalider directory_iterator
        std::vector<fs::path> anciensFichiers;
        for (const auto& entree : fs::directory_iterator(dossier, ec)) {
            std::error_code ecEntree;
            const std::string nom = entree.path().filename().string();
            if (entree.is_regular_file(ecEntree) && !ecEntree &&
                nom.rfind("iteration_", 0) == 0 &&
                entree.path().extension() == ".txt") {
                anciensFichiers.push_back(entree.path());
            }
        }
        if (ec) {
            throw std::runtime_error("Impossible de parcourir le dossier de sortie : " + dossier.string());
        }

        for (const auto& ancien : anciensFichiers) {
            fs::remove(ancien, ec);
            if (ec) {
                throw std::runtime_error("Impossible de nettoyer l'ancien fichier : " + ancien.string());
            }
        }
    }
    else {
        fs::create_directories(dossier, ec);
        if (ec || !fs::is_directory(dossier, ec)) {
            throw std::runtime_error("Impossible de créer le dossier de sortie : " + dossier.string());
        }
    }

    return dossier.string();
}

void GestionFichier::sauvegarderGrille(const Grille& grille, const std::string& cheminFichier) {
    const fs::path chemin(cheminFichier);
    if (chemin.has_parent_path()) {
        std::error_code ec;
        fs::create_directories(chemin.parent_path(), ec);
        if (ec) {
            throw std::runtime_error("Impossible de créer le dossier parent pour : " + cheminFichier);
        }
    }

    std::ofstream fichier(chemin);
    if (!fichier.is_open()) {
        throw std::runtime_error("Impossible de créer le fichier : " + cheminFichier);
    }

    const int lignes = grille.getLignes();
    const int colonnes = grille.getColonnes();
    fichier << lignes << ' ' << colonnes << '\n';

    for (int l = 0; l < lignes; ++l) {
        for (int c = 0; c < colonnes; ++c) {
            if (c > 0) {
                fichier << ' ';
            }
            fichier << (grille.getCellule(l, c).estVivante() ? 1 : 0);
        }
        fichier << '\n';
    }

    if (!fichier) {
        throw std::runtime_error("Erreur lors de l'écriture dans le fichier : " + cheminFichier);
    }
}

void GestionFichier::sauvegarderIteration(const Grille& grille,
    const std::string& dossierSortie,
    int iteration) {
    if (iteration < 0) {
        throw std::runtime_error("Le numéro d'itération ne peut pas être négatif.");
    }

    const fs::path cheminFichier =
        fs::path(dossierSortie) / ("iteration_" + std::to_string(iteration) + ".txt");
    sauvegarderGrille(grille, cheminFichier.string());
}