// ============================================================
// src/salle.cpp
// Code des méthodes de la classe Salle.
// ============================================================
#include "uincampus/edt/salle.hpp"

#include <ostream>
#include <stdexcept>
#include <utility>

namespace uin::edt
{

// --- Constructeur : aucune salle invalide ne peut exister ---
Salle::Salle(std::string code, std::string batiment, std::size_t capacite,
             std::set<Equipement> equipements, TypeSalle type)
    : code_{std::move(code)}, batiment_{std::move(batiment)}, capacite_{capacite},
      equipements_{std::move(equipements)}, type_{type}
{
    if (code_.empty())
    {
        throw std::invalid_argument{"Le code de la salle ne peut pas etre vide."};
    }
    if (batiment_.empty())
    {
        throw std::invalid_argument{"Le batiment de la salle ne peut pas etre vide."};
    }
    if (type_ != TypeSalle::salle && type_ != TypeSalle::amphitheatre)
    {
        throw std::invalid_argument{"Type de salle invalide."};
    }
    if (capacite_ == 0 || capacite_ > capaciteMax(type_))
    {
        throw std::invalid_argument{"Capacite attendue entre 1 et " +
                                    std::to_string(capaciteMax(type_)) + "."};
    }
}

// Capacité exactement égale acceptée.
bool Salle::peutAccueillir(std::size_t effectif) const noexcept
{
    return effectif <= capacite_;
}

// Vrai si l’équipement est présent.
bool Salle::possede(Equipement equipement) const
{
    return equipements_.contains(equipement);
}

// Vrai seulement si aucun équipement requis ne manque.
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

// Deux salles sont égales si elles ont le même code.
bool operator==(const Salle& gauche, const Salle& droite) noexcept
{
    return gauche.code_ == droite.code_;
}

// Affichage lisible d’une salle avec <<.
std::ostream& operator<<(std::ostream& sortie, const Salle& salle)
{
    return sortie << (salle.type_ == TypeSalle::amphitheatre ? "Amphitheatre " : "Salle ")
                  << salle.code_ << " - " << salle.batiment_
                  << " (capacite : " << salle.capacite_ << ')';
}

} // namespace uin::edt
