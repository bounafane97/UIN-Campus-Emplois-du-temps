// ============================================================
// include/uincampus/edt/modeles_campus.hpp
// Modèles simples du campus : UE, enseignant, groupe.
// Chaque objet est vérifié dès sa construction.
// ============================================================
#pragma once

#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>

namespace uin::edt
{

/// UE du campus identifiée par son code. Le code et l'intitulé sont obligatoires.
// --- UE : un code et un intitulé ---
class UniteEnseignement
{
  public:
    UniteEnseignement(std::string code, std::string intitule)
        : code_{std::move(code)}, intitule_{std::move(intitule)}
    {
        // Refus si un des deux textes est vide.
        if (code_.empty() || intitule_.empty())
        {
            throw std::invalid_argument{"Le code et l'intitule de l'UE sont obligatoires."};
        }
    }

    // Accesseurs en lecture seule.
    [[nodiscard]] const std::string& code() const noexcept
    {
        return code_;
    }
    [[nodiscard]] const std::string& intitule() const noexcept
    {
        return intitule_;
    }

  // Données protégées.
  private:
    std::string code_;
    std::string intitule_;
};

/// Enseignant identifié par un identifiant et un nom non vides.
// --- Enseignant : un identifiant et un nom ---
class Enseignant
{
  public:
    Enseignant(std::string identifiant, std::string nom)
        : identifiant_{std::move(identifiant)}, nom_{std::move(nom)}
    {
        if (identifiant_.empty() || nom_.empty())
        {
            throw std::invalid_argument{
                "L'identifiant et le nom de l'enseignant sont obligatoires."};
        }
    }

    [[nodiscard]] const std::string& identifiant() const noexcept
    {
        return identifiant_;
    }
    [[nodiscard]] const std::string& nom() const noexcept
    {
        return nom_;
    }

  private:
    std::string identifiant_;
    std::string nom_;
};

/// Groupe d'étudiants de code non vide et d'effectif strictement positif.
// --- Groupe : un code et un nombre d’étudiants ---
class Groupe
{
  public:
    Groupe(std::string code, std::size_t effectif) : code_{std::move(code)}, effectif_{effectif}
    {
        if (code_.empty())
        {
            throw std::invalid_argument{"Le code du groupe ne peut pas etre vide."};
        }
        if (effectif_ == 0)
        {
            throw std::invalid_argument{"L'effectif du groupe doit etre positif."};
        }
    }

    [[nodiscard]] const std::string& code() const noexcept
    {
        return code_;
    }
    [[nodiscard]] std::size_t effectif() const noexcept
    {
        return effectif_;
    }

  private:
    std::string code_;
    std::size_t effectif_;
};

} // namespace uin::edt
