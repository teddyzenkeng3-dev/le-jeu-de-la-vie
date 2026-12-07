#ifndef GESTION_FICHIER_HPP
#define GESTION_FICHIER_HPP

#include <string>
#include "metier/Grille.hpp"

/**
 * @brief Classe utilitaire statique dédiée aux entrées/sorties sur disque.
 *
 * Toutes ses méthodes lèvent std::runtime_error en cas d'erreur d'accès,
 * de format de fichier invalide ou d'échec d'écriture.
 */
class GestionFichier {
public:
    static Grille chargerGrille(const std::string& chemin);
    static std::string creerDossierSortie(const std::string& cheminEntree);
    static void sauvegarderGrille(const Grille& grille, const std::string& cheminFichier);
    static void sauvegarderIteration(const Grille& grille,
        const std::string& dossierSortie,
        int iteration);
};

#endif // GESTION_FICHIER_HPP