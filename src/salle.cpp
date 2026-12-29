#include "uincampus/edt/salle.hpp"

#include <ostream>
#include <stdexcept>
#include <utility>

namespace uin::edt
{

Salle::Salle(std::string code, std::string batiment, std::size_t capacite,
             std::set<Equipement> equipements)
    : code_{std::move(code)}, batiment_{std::move(batiment)}, capacite_{capacite},
      equipements_{std::move(equipements)}
{
    if (code_.empty())
    {
        throw std::invalid_argument{"Le code de la salle ne peut pas etre vide."};
    }
    if (batiment_.empty())
    {
        throw std::invalid_argument{"Le batiment de la salle ne peut pas etre vide."};
    }
    if (capacite_ == 0)
    {
        throw std::invalid_argument{"La capacite de la salle doit etre positive."};
    }
}

bool Salle::peutAccueillir(std::size_t effectif) const noexcept
{
    return effectif <= capacite_;
}

bool Salle::possede(Equipement equipement) const
{
    return equipements_.contains(equipement);
}

bool Salle::possedeTous(const std::set<Equipement>& requis) const
{
    for (const auto equipement : requis)
    {
        if (!possede(equipement))
        {
            return false;
        }
    }
    return true;
}

bool operator==(const Salle& gauche, const Salle& droite) noexcept
{
    return gauche.code_ == droite.code_;
}

std::ostream& operator<<(std::ostream& sortie, const Salle& salle)
{
    return sortie << "Salle " << salle.code_ << " - " << salle.batiment_
                  << " (capacite : " << salle.capacite_ << ')';
}

} // namespace uin::edt
