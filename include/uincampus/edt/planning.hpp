// ============================================================
// include/uincampus/edt/planning.hpp
// Cœur du domaine : séances, règles, créneaux et planning.
// ============================================================
#pragma once

#include "uincampus/edt/modeles_campus.hpp"
#include "uincampus/edt/salle.hpp"

#include <map>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace uin::edt
{

/// Erreur de planification dont le message décrit la cause du refus.
// --- Exception métier ---
class ErreurPlanification : public std::runtime_error
{
  public:
    using std::runtime_error::runtime_error;
};

// Types de séances pris en charge par le planning.
// --- Les trois types de séance ---
enum class TypeSeance
{
    cours,
    td,
    tp_informatique
};
/// Règle propre à un type de séance. Invariant : les équipements requis ne changent pas.
// --- Règles par type (polymorphisme) ---
// "= 0" : méthode que chaque classe dérivée doit écrire.
class RegleSeance
{
  public:
    virtual ~RegleSeance() = default;
    [[nodiscard]] virtual std::set<Equipement> equipementsRequis() const = 0;
};

/// Cours magistral : aucun équipement imposé.
class RegleCours final : public RegleSeance
{
  public:
    [[nodiscard]] std::set<Equipement> equipementsRequis() const override
    {
        return {};
    }
};

/// Travaux dirigés : aucun équipement imposé.
class RegleTD final : public RegleSeance
{
  public:
    [[nodiscard]] std::set<Equipement> equipementsRequis() const override
    {
        return {};
    }
};

/// TP informatique : la salle doit posséder des postes informatiques.
class RegleTP final : public RegleSeance
{
  public:
    [[nodiscard]] std::set<Equipement> equipementsRequis() const override
    {
        return {Equipement::postes_informatiques};
    }
};

/// Fabrique la règle d'un type de séance ; refuse un type invalide.
[[nodiscard]] std::unique_ptr<const RegleSeance> regleDe(TypeSeance type);

// Critère utilisé pour consulter un emploi du temps.
// --- Consultation par groupe, enseignant ou salle ---
enum class VuePlanning
{
    groupe,
    enseignant,
    salle
};

/// Créneau de jour 1 à 7 et de minutes 0 <= début < fin <= 1440.
/// Le début est inclus et la fin exclue.
// --- Créneau : un jour et un intervalle en minutes ---
class Creneau
{
  public:
    Creneau(int jour, int debut, int fin);
    [[nodiscard]] int jour() const noexcept
    {
        return jour_;
    }
    [[nodiscard]] int debut() const noexcept
    {
        return debut_;
    }
    [[nodiscard]] int fin() const noexcept
    {
        return fin_;
    }
    [[nodiscard]] bool chevauche(const Creneau& autre) const noexcept;

  private:
    int jour_;
    int debut_;
    int fin_;
};

/// Séance référant aux éléments du campus par leur identifiant.
// --- Une séance relie les éléments par leurs codes ---
struct Seance
{
    std::string code;
    std::string ue;
    std::string enseignant;
    std::string groupe;
    std::string salle;
    Creneau creneau;
    TypeSeance type;
};

/// Planning à identifiants uniques. Les séances référencent des éléments existants
/// et ne se chevauchent pas lorsqu'elles partagent une salle, un enseignant ou un groupe.
// --- Planning : la classe centrale ---
class Planning
{
  public:
    // Ajouts : un code déjà utilisé est refusé.
    void ajouterSalle(Salle salle);
    void ajouterUE(UniteEnseignement ue);
    void ajouterEnseignant(Enseignant enseignant);
    void ajouterGroupe(Groupe groupe);
    // En cas de refus, lance ErreurPlanification sans ajouter de séance.
    void planifier(Seance seance);

    /// Supprime une seance par son code.
    /// Retourne false si la seance est introuvable.
    bool supprimerSeance(const std::string& code);

    /// Renvoie une copie de la salle, ou rien si le code est inconnu.
    [[nodiscard]] std::optional<Salle> trouverSalle(const std::string& code) const;

    // Lecture seule des collections.
    [[nodiscard]] const auto& salles() const noexcept
    {
        return salles_;
    }
    [[nodiscard]] const auto& ues() const noexcept
    {
        return ues_;
    }
    [[nodiscard]] const auto& enseignants() const noexcept
    {
        return enseignants_;
    }
    [[nodiscard]] const auto& groupes() const noexcept
    {
        return groupes_;
    }
    [[nodiscard]] const auto& seances() const noexcept
    {
        return seances_;
    }
    // Séances d’une ressource, triées par jour et heure.
    [[nodiscard]] std::vector<Seance> emploiDuTemps(VuePlanning vue, const std::string& code) const;

  // Une table par catégorie : code -> objet.
  private:
    std::map<std::string, Salle> salles_;
    std::map<std::string, UniteEnseignement> ues_;
    std::map<std::string, Enseignant> enseignants_;
    std::map<std::string, Groupe> groupes_;
    std::map<std::string, Seance> seances_;
};

} // namespace uin::edt
