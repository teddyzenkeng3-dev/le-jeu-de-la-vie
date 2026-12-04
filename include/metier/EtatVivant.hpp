#ifndef ETAT_VIVANT_HPP
#define ETAT_VIVANT_HPP

#include <memory>
#include "metier/EtatCellule.hpp"

class EtatVivant : public EtatCellule {
private:
    EtatVivant() = default;

public:
    EtatVivant(const EtatVivant&) = delete;
    EtatVivant& operator=(const EtatVivant&) = delete;

    bool estVivante() const override;
    static std::shared_ptr<const EtatCellule> instance();
};

#endif // ETAT_VIVANT_HPP