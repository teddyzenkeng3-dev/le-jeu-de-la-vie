#ifndef ETAT_CELLULE_HPP
#define ETAT_CELLULE_HPP

class EtatCellule {
public:
    virtual ~EtatCellule() = default;
    virtual bool estVivante() const = 0;
};

#endif // ETAT_CELLULE_HPP
