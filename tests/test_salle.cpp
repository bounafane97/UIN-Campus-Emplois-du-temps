#include "uincampus/edt/modeles_campus.hpp"
#include "uincampus/edt/salle.hpp"

#include <exception>
#include <iostream>
#include <set>
#include <sstream>
#include <string>

namespace
{

struct Verificateur
{
    int echecs = 0;

    void operator()(bool condition, const std::string& nom)
    {
        std::cout << (condition ? "[OK] " : "[ECHEC] ") << nom << '\n';
        if (!condition)
            ++echecs;
    }
};

template <class Fonction> bool leveInvalidArgument(Fonction action)
{
    try
    {
        action();
    }
    catch (const std::invalid_argument&)
    {
        return true;
    }
    catch (...)
    {
        return false;
    }
    return false;
}

} // namespace

int main()
{
    Verificateur verifier;
    const uin::edt::Salle salle{
        "A101",
        "Bloc A",
        30,
        {uin::edt::Equipement::videoprojecteur, uin::edt::Equipement::postes_informatiques}};

    verifier(salle.code() == "A101", "creation et lecture d'une salle valide");
    const uin::edt::RessourcePlanifiable& ressource = salle;
    verifier(ressource.typeRessource() == "salle" && ressource.code() == "A101",
             "polymorphisme de la ressource salle");
    verifier(salle.peutAccueillir(30), "capacite exactement egale acceptee");
    verifier(!salle.peutAccueillir(31), "effectif superieur a la capacite refuse");
    verifier(salle.possedeTous({uin::edt::Equipement::videoprojecteur,
                                uin::edt::Equipement::postes_informatiques}),
             "tous les equipements requis sont presents");
    verifier(!salle.possedeTous(
                 {uin::edt::Equipement::videoprojecteur, uin::edt::Equipement::connexion_internet}),
             "equipement absent detecte");
    verifier(salle == uin::edt::Salle{"A101", "Autre libelle", 1},
             "egalite des salles fondee sur le code");
    std::ostringstream affichage;
    affichage << salle;
    verifier(affichage.str().find("A101") != std::string::npos, "affichage textuel de la salle");
    verifier(leveInvalidArgument([] { uin::edt::Salle invalide{"", "Bloc A", 10}; }),
             "code vide refuse");
    verifier(leveInvalidArgument([] { uin::edt::Salle invalide{"A", "", 10}; }),
             "batiment vide refuse");
    verifier(leveInvalidArgument([] {
        uin::edt::Salle invalide{"A", "Bloc", 10, {}, static_cast<uin::edt::TypeSalle>(99)};
    }), "type de salle invalide refuse");
    verifier(leveInvalidArgument([] { uin::edt::Salle invalide{"B101", "Bloc B", 0}; }),
             "capacite nulle refusee");
    verifier(leveInvalidArgument([] { uin::edt::Salle invalide{"B101", "Bloc B", 31}; }),
             "salle de plus de 30 places refusee");
    const uin::edt::Salle amphi{"AMP1", "Bloc C", 250, {}, uin::edt::TypeSalle::amphitheatre};
    verifier(amphi.capacite() == 250, "amphitheatre de 250 places accepte");
    verifier(leveInvalidArgument([] {
        uin::edt::Salle invalide{"AMP2", "Bloc C", 251, {}, uin::edt::TypeSalle::amphitheatre};
    }), "amphitheatre de plus de 250 places refuse");
    verifier(leveInvalidArgument([] { uin::edt::Groupe invalide{"G1", 0}; }),
             "effectif de groupe nul refuse");
    verifier(leveInvalidArgument([] { uin::edt::Groupe invalide{"", 10}; }), "code groupe vide refuse");
    verifier(leveInvalidArgument([] { uin::edt::UniteEnseignement invalide{"", "POO"}; }),
             "code UE vide refuse");
    verifier(leveInvalidArgument([] { uin::edt::UniteEnseignement invalide{"U", ""}; }),
             "intitule UE vide refuse");
    verifier(leveInvalidArgument([] { uin::edt::Enseignant invalide{"", "Prof"}; }),
             "identifiant enseignant vide refuse");
    verifier(leveInvalidArgument([] { uin::edt::Enseignant invalide{"E", ""}; }),
             "nom enseignant vide refuse");

    return verifier.echecs == 0 ? 0 : 1;
}
