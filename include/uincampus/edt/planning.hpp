#pragma once

#include "uincampus/edt/modeles_campus.hpp"
#include "uincampus/edt/salle.hpp"

#include <map>
#include <stdexcept>
#include <string>
#include <vector>

namespace uin::edt
{

// Erreur métier de planification. Le message décrit la cause du refus.
class ErreurPlanification : public std::runtime_error
{
  public:
    using std::runtime_error::runtime_error;
};

// Types de séances pris en charge par le planning.
enum class TypeSeance
{
    cours,
    td,
    tp_informatique
};
// Critère utilisé pour consulter un emploi du temps.
enum class VuePlanning
{
    groupe,
    enseignant,
    salle
};

// Créneau valide : jour de 1 à 7 et 0 <= début < fin <= 1440 minutes.
// Le début est inclus et la fin exclue. Le constructeur refuse les autres valeurs.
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

// Données d'une séance, validées lors de son ajout au planning.
// Les éléments du campus sont référencés par leur identifiant.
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

// Le planning conserve des identifiants uniques et refuse les séances incohérentes.
// Les séances stockées référencent des éléments existants et ne se chevauchent
// pas lorsqu'elles partagent une salle, un enseignant ou un groupe.
class Planning
{
  public:
    void ajouterSalle(Salle salle);
    void ajouterUE(UniteEnseignement ue);
    void ajouterEnseignant(Enseignant enseignant);
    void ajouterGroupe(Groupe groupe);
    // En cas de refus, lance ErreurPlanification sans ajouter de séance.
    void planifier(Seance seance);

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
    [[nodiscard]] std::vector<Seance> emploiDuTemps(VuePlanning vue, const std::string& code) const;

  private:
    std::map<std::string, Salle> salles_;
    std::map<std::string, UniteEnseignement> ues_;
    std::map<std::string, Enseignant> enseignants_;
    std::map<std::string, Groupe> groupes_;
    std::map<std::string, Seance> seances_;
};

} // namespace uin::edt
