#pragma once

#include <cstddef>
#include <iosfwd>
#include <set>
#include <string>
#include <string_view>
#include <utility>

namespace uin::edt {

enum class Equipement {
    videoprojecteur,
    postes_informatiques,
    connexion_internet
};

// Interface abstraite des ressources qui peuvent figurer dans une planification.
class RessourcePlanifiable {
public:
    virtual ~RessourcePlanifiable() = default;
    [[nodiscard]] virtual const std::string& code() const noexcept = 0;
    [[nodiscard]] virtual std::string_view typeRessource() const noexcept = 0;
};

// Une salle a un code, un batiment, une capacite positive et un ensemble d'equipements.
class Salle final : public RessourcePlanifiable {
public:
    Salle(std::string code, std::string batiment, std::size_t capacite,
          std::set<Equipement> equipements = {});

    [[nodiscard]] const std::string& code() const noexcept override { return code_; }
    [[nodiscard]] std::string_view typeRessource() const noexcept override { return "salle"; }
    [[nodiscard]] const std::string& batiment() const noexcept { return batiment_; }
    [[nodiscard]] std::size_t capacite() const noexcept { return capacite_; }
    [[nodiscard]] const std::set<Equipement>& equipements() const noexcept { return equipements_; }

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
