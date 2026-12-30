// ============================================================
// src/planning.cpp
// Règles de planification : ajouts, conflits, consultation.
// ============================================================
#include "uincampus/edt/planning.hpp"

#include <algorithm>
#include <tuple>
#include <utility>

namespace uin::edt
{
namespace
{

// --- Outil : un code ne doit pas être vide ---
void verifierCode(const std::string& code)
{
    if (code.empty() || code.find_first_of("\r\n") != std::string::npos)
    {
        throw ErreurPlanification{"Identifiant vide ou invalide."};
    }
}

// --- Outil générique : ajout sans doublon ---
template <class Collection, class Element>
void ajouterUnique(Collection& collection, std::string code, Element element)
{
    verifierCode(code);
    if (!collection.emplace(code, std::move(element)).second)
    {
        throw ErreurPlanification{"Identifiant deja utilise : " + code};
    }
}

} // namespace

// --- Créneau : jour 1 à 7, début avant la fin ---
Creneau::Creneau(int jour, int debut, int fin) : jour_{jour}, debut_{debut}, fin_{fin}
{
    if (jour < 1 || jour > 7 || debut < 0 || fin > 1440 || debut >= fin)
    {
        throw ErreurPlanification{"Creneau invalide : jour 1 a 7 et debut < fin dans la journee."};
    }
}

// Même jour, et chacun commence avant la fin de l’autre.
bool Creneau::chevauche(const Creneau& autre) const noexcept
{
    return jour_ == autre.jour_ && debut_ < autre.fin_ && autre.debut_ < fin_;
}

// --- Fabrique : choisit la règle selon le type ---
std::unique_ptr<const RegleSeance> regleDe(TypeSeance type)
{
    switch (type)
    {
    case TypeSeance::cours:
        return std::make_unique<RegleCours>();
    case TypeSeance::td:
        return std::make_unique<RegleTD>();
    case TypeSeance::tp_informatique:
        return std::make_unique<RegleTP>();
    }
    throw ErreurPlanification{"Type de seance invalide."};
}

// --- Recherche : nullopt signifie "introuvable" ---
std::optional<Salle> Planning::trouverSalle(const std::string& code) const
{
    const auto position = salles_.find(code);
    if (position == salles_.end())
    {
        return std::nullopt;
    }
    return position->second;
}

// --- Ajouts des ressources ---
void Planning::ajouterSalle(Salle salle)
{
    const auto code = salle.code();
    ajouterUnique(salles_, code, std::move(salle));
}

void Planning::ajouterUE(UniteEnseignement ue)
{
    const auto code = ue.code();
    ajouterUnique(ues_, code, std::move(ue));
}

void Planning::ajouterEnseignant(Enseignant enseignant)
{
    const auto code = enseignant.identifiant();
    ajouterUnique(enseignants_, code, std::move(enseignant));
}

void Planning::ajouterGroupe(Groupe groupe)
{
    const auto code = groupe.code();
    ajouterUnique(groupes_, code, std::move(groupe));
}

// --- Planification : la séance n’est ajoutée que si tout est valide ---
void Planning::planifier(Seance seance)
{
    verifierCode(seance.code);
    // 1. Toutes les références doivent exister.
    const auto salle = trouverSalle(seance.salle);
    if (!ues_.contains(seance.ue) || !enseignants_.contains(seance.enseignant) ||
        !groupes_.contains(seance.groupe) || !salle)
    {
        throw ErreurPlanification{"UE, enseignant, groupe ou salle inconnu."};
    }
    // 2. Capacité suffisante.
    if (!salle->peutAccueillir(groupes_.at(seance.groupe).effectif()))
    {
        throw ErreurPlanification{"Capacite de la salle insuffisante."};
    }
    // 3. Équipements requis par le type.
    if (!salle->possedeTous(regleDe(seance.type)->equipementsRequis()))
    {
        throw ErreurPlanification{"La salle ne dispose pas de postes informatiques."};
    }
    // 4. Aucun conflit sur un créneau qui se chevauche.
    for (const auto& [code, existante] : seances_)
    {
        if (!seance.creneau.chevauche(existante.creneau))
        {
            continue;
        }
        if (seance.salle == existante.salle)
        {
            throw ErreurPlanification{"Conflit de salle avec la seance " + code};
        }
        if (seance.enseignant == existante.enseignant)
        {
            throw ErreurPlanification{"Conflit d'enseignant avec la seance " + code};
        }
        if (seance.groupe == existante.groupe)
        {
            throw ErreurPlanification{"Conflit de groupe avec la seance " + code};
        }
    }
    // 5. Tout est bon : on enregistre.
    const auto code = seance.code;
    ajouterUnique(seances_, code, std::move(seance));
}

// --- Suppression : faux si le code n’existe pas ---
bool Planning::supprimerSeance(const std::string& code)
{
    return seances_.erase(code) > 0;
}

// --- Emploi du temps d’une ressource ---
std::vector<Seance> Planning::emploiDuTemps(VuePlanning vue, const std::string& code) const
{
    const bool connu = (vue == VuePlanning::groupe && groupes_.contains(code)) ||
                       (vue == VuePlanning::enseignant && enseignants_.contains(code)) ||
                       (vue == VuePlanning::salle && salles_.contains(code));
    if (!connu)
    {
        throw ErreurPlanification{"Ressource inconnue pour l'emploi du temps."};
    }
    // Filtrage des séances concernées.
    std::vector<Seance> resultat;
    for (const auto& [id, seance] : seances_)
    {
        (void)id;
        if ((vue == VuePlanning::groupe && seance.groupe == code) ||
            (vue == VuePlanning::enseignant && seance.enseignant == code) ||
            (vue == VuePlanning::salle && seance.salle == code))
        {
            resultat.push_back(seance);
        }
    }
    // Tri par jour, heure de début, puis code.
    std::sort(resultat.begin(), resultat.end(),
              [](const Seance& a, const Seance& b)
              {
                  return std::tuple{a.creneau.jour(), a.creneau.debut(), a.code} <
                         std::tuple{b.creneau.jour(), b.creneau.debut(), b.code};
              });
    return resultat;
}

} // namespace uin::edt
