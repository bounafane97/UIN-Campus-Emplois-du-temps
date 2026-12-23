#include "uincampus/edt/salle.hpp"
#include "uincampus/edt/modeles_campus.hpp"

#include <exception>
#include <iostream>
#include <set>
#include <sstream>
#include <string>

namespace {

int echecs = 0;

void verifier(bool condition, const std::string& nom)
{
    std::cout << (condition ? "[OK] " : "[ECHEC] ") << nom << '\n';
    if (!condition) {
        ++echecs;
    }
}

template<class Fonction>
bool leveInvalidArgument(Fonction action)
{
    try {
        action();
    } catch (const std::invalid_argument&) {
        return true;
    } catch (...) {
        return false;
    }
    return false;
}

} // namespace

int main()
{
    using namespace uin::edt;
    const Salle salle{"A101", "Bloc A", 30,
                      {Equipement::videoprojecteur, Equipement::postes_informatiques}};

    verifier(salle.code() == "A101", "creation et lecture d'une salle valide");
    verifier(salle.peutAccueillir(30), "capacite exactement egale acceptee");
    verifier(!salle.peutAccueillir(31), "effectif superieur a la capacite refuse");
    verifier(salle.possedeTous({Equipement::videoprojecteur,
                                Equipement::postes_informatiques}),
             "tous les equipements requis sont presents");
    verifier(!salle.possedeTous({Equipement::videoprojecteur,
                                 Equipement::connexion_internet}),
             "equipement absent detecte");
    verifier(salle == Salle{"A101", "Autre libelle", 1},
             "egalite des salles fondee sur le code");
    std::ostringstream affichage;
    affichage << salle;
    verifier(affichage.str().find("A101") != std::string::npos,
             "affichage textuel de la salle");
    verifier(leveInvalidArgument([] { Salle invalide{"", "Bloc A", 10}; }),
             "code vide refuse");
    verifier(leveInvalidArgument([] { Salle invalide{"B101", "Bloc B", 0}; }),
             "capacite nulle refusee");
    verifier(leveInvalidArgument([] { Groupe invalide{"G1", 0}; }),
             "effectif de groupe nul refuse");

    return echecs == 0 ? 0 : 1;
}
