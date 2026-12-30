// ============================================================
// include/uincampus/edt/salle.hpp
// Description des salles et de leurs équipements.
// ============================================================
#pragma once

#include <cstddef>
#include <iosfwd>
#include <set>
#include <string>
#include <string_view>
#include <utility>

namespace uin::edt
{

/// Équipements qu'une salle peut proposer.
// --- Équipements possibles ---
enum class Equipement
{
    videoprojecteur,
    postes_informatiques,
    connexion_internet
};

/// Catégorie déterminant la capacité maximale.
// --- Salle ordinaire ou amphithéâtre ---
enum class TypeSalle
{
    salle,
    amphitheatre
};

/// Contrat d'une ressource planifiable de code non vide et de type stable.
// --- Classe abstraite d’une ressource ---
class RessourcePlanifiable
{
  public:
    virtual ~RessourcePlanifiable() = default;
    [[nodiscard]] virtual const std::string& code() const noexcept = 0;
    [[nodiscard]] virtual std::string_view typeRessource() const noexcept = 0;
};

/// Salle ou amphithéâtre avec bâtiment, capacité limitée et équipements.
// --- Salle : "final" interdit d’en hériter ---
class Salle final : public RessourcePlanifiable
{
  public:
    // Capacité de 1 à 30 pour une salle, de 1 à 250 pour un amphithéâtre.
    Salle(std::string code, std::string batiment, std::size_t capacite,
          std::set<Equipement> equipements = {}, TypeSalle type = TypeSalle::salle);

    [[nodiscard]] static constexpr std::size_t capaciteMax(TypeSalle type) noexcept
    {
        return type == TypeSalle::amphitheatre ? 250 : 30;
    }
    // Accesseurs.
    [[nodiscard]] TypeSalle type() const noexcept { return type_; }

    [[nodiscard]] const std::string& code() const noexcept override
    {
        return code_;
    }
    [[nodiscard]] std::string_view typeRessource() const noexcept override
    {
        return "salle";
    }
    [[nodiscard]] const std::string& batiment() const noexcept
    {
        return batiment_;
    }
    [[nodiscard]] std::size_t capacite() const noexcept
    {
        return capacite_;
    }
    [[nodiscard]] const std::set<Equipement>& equipements() const noexcept
    {
        return equipements_;
    }

    // Vérifications de capacité et d’équipements.
    [[nodiscard]] bool peutAccueillir(std::size_t effectif) const noexcept;
    [[nodiscard]] bool possede(Equipement equipement) const;
    [[nodiscard]] bool possedeTous(const std::set<Equipement>& requis) const;

    // Opérateurs surchargés : comparaison et affichage.
    friend bool operator==(const Salle& gauche, const Salle& droite) noexcept;
    friend std::ostream& operator<<(std::ostream& sortie, const Salle& salle);

  private:
    std::string code_;
    std::string batiment_;
    std::size_t capacite_;
    std::set<Equipement> equipements_;
    TypeSalle type_;
};

} // namespace uin::edt
