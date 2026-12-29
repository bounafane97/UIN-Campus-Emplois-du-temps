#pragma once

#include <cstddef>
#include <iosfwd>
#include <set>
#include <string>
#include <string_view>
#include <utility>

namespace uin::edt
{

// Équipements qu'une salle peut proposer.
enum class Equipement
{
    videoprojecteur,
    postes_informatiques,
    connexion_internet
};

// Contrat abstrait d'une ressource planifiable. Toute implémentation fournit
// un code non vide et un type de ressource stable.
class RessourcePlanifiable
{
  public:
    virtual ~RessourcePlanifiable() = default;
    [[nodiscard]] virtual const std::string& code() const noexcept = 0;
    [[nodiscard]] virtual std::string_view typeRessource() const noexcept = 0;
};

// Une salle possède un code et un bâtiment non vides, une capacité positive
// et un ensemble d'équipements.
class Salle final : public RessourcePlanifiable
{
  public:
    // Lance std::invalid_argument si le code ou le bâtiment est vide, ou si la capacité est nulle.
    Salle(std::string code, std::string batiment, std::size_t capacite,
          std::set<Equipement> equipements = {});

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

    [[nodiscard]] bool peutAccueillir(std::size_t effectif) const noexcept;
    [[nodiscard]] bool possede(Equipement equipement) const;
    [[nodiscard]] bool possedeTous(const std::set<Equipement>& requis) const;

    friend bool operator==(const Salle& gauche, const Salle& droite) noexcept;
    friend std::ostream& operator<<(std::ostream& sortie, const Salle& salle);

  private:
    std::string code_;
    std::string batiment_;
    std::size_t capacite_;
    std::set<Equipement> equipements_;
};

} // namespace uin::edt
