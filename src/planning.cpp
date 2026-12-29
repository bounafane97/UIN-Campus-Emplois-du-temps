#include "uincampus/edt/planning.hpp"

#include <algorithm>
#include <tuple>
#include <utility>

namespace uin::edt
{
namespace
{

void verifierCode(const std::string& code)
{
    if (code.empty() || code.find_first_of("\r\n") != std::string::npos)
    {
        throw ErreurPlanification{"Identifiant vide ou invalide."};
    }
}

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

Creneau::Creneau(int jour, int debut, int fin) : jour_{jour}, debut_{debut}, fin_{fin}
{
    if (jour < 1 || jour > 7 || debut < 0 || fin > 1440 || debut >= fin)
    {
        throw ErreurPlanification{"Creneau invalide : jour 1 a 7 et debut < fin dans la journee."};
    }
}

bool Creneau::chevauche(const Creneau& autre) const noexcept
{
    return jour_ == autre.jour_ && debut_ < autre.fin_ && autre.debut_ < fin_;
}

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

void Planning::planifier(Seance seance)
{
    verifierCode(seance.code);
    if (!ues_.contains(seance.ue) || !enseignants_.contains(seance.enseignant) ||
        !groupes_.contains(seance.groupe) || !salles_.contains(seance.salle))
    {
        throw ErreurPlanification{"UE, enseignant, groupe ou salle inconnu."};
    }
    const auto& salle = salles_.at(seance.salle);
    if (!salle.peutAccueillir(groupes_.at(seance.groupe).effectif()))
    {
        throw ErreurPlanification{"Capacite de la salle insuffisante."};
    }
    if (seance.type == TypeSeance::tp_informatique &&
        !salle.possede(Equipement::postes_informatiques))
    {
        throw ErreurPlanification{"La salle ne dispose pas de postes informatiques."};
    }
    if (seance.type != TypeSeance::cours && seance.type != TypeSeance::td &&
        seance.type != TypeSeance::tp_informatique)
    {
        throw ErreurPlanification{"Type de seance invalide."};
    }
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
    const auto code = seance.code;
    ajouterUnique(seances_, code, std::move(seance));
}

std::vector<Seance> Planning::emploiDuTemps(VuePlanning vue, const std::string& code) const
{
    const bool connu = (vue == VuePlanning::groupe && groupes_.contains(code)) ||
                       (vue == VuePlanning::enseignant && enseignants_.contains(code)) ||
                       (vue == VuePlanning::salle && salles_.contains(code));
    if (!connu)
    {
        throw ErreurPlanification{"Ressource inconnue pour l'emploi du temps."};
    }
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
    std::sort(resultat.begin(), resultat.end(),
              [](const Seance& a, const Seance& b)
              {
                  return std::tuple{a.creneau.jour(), a.creneau.debut(), a.code} <
                         std::tuple{b.creneau.jour(), b.creneau.debut(), b.code};
              });
    return resultat;
}

} // namespace uin::edt
