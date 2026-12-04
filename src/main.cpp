#include <cassert>
#include <iostream>
#include "metier/Cellule.hpp"
#include "metier/EtatMort.hpp"
#include "metier/EtatVivant.hpp"

int main() {
    Cellule c1(EtatMort::instance());
    Cellule c2(EtatVivant::instance());

    assert(!c1.estVivante());
    assert(c2.estVivante());

    // Vérifie le changement d'état et le partage d'instance (Flyweight)
    c1.setEtat(EtatVivant::instance());
    assert(c1.estVivante());
    assert(c1.getEtat().get() == c2.getEtat().get());

    std::cout << "Blocs 1 et 2 (Etats + Cellule) : OK !" << std::endl;
    return 0;
}
