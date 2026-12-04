#ifndef ETAT_MORT_HPP
#define ETAT_MORT_HPP

#include <memory>
#include "metier/EtatCellule.hpp"

class EtatMort : public EtatCellule {
private:
    EtatMort() = default;

public:
    EtatMort(const EtatMort&) = delete;
    EtatMort& operator=(const EtatMort&) = delete;

    bool estVivante() const override;
    static std::shared_ptr<const EtatCellule> instance();
};

#endif // ETAT_MORT_HPP