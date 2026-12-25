#include "uincampus/edt/persistance.hpp"

#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
int echecs = 0;

void verifier(bool condition, const std::string& nom)
{
    std::cout << (condition ? "[OK] " : "[ECHEC] ") << nom << '\n';
    if (!condition) ++echecs;
}

template<class Fonction>
bool refuse(Fonction action)
{
    try { action(); }
    catch (const uin::edt::ErreurPlanification&) { return true; }
    return false;
}
}

int main(int argc, char* argv[])
{
    using namespace uin::edt;
    if (argc != 2) return 2;
    Planning p;
    p.ajouterSalle(Salle{"S1", "Bloc A", 30, {Equipement::postes_informatiques}});
    p.ajouterSalle(Salle{"S2", "Bloc B", 40});
    p.ajouterUE(UniteEnseignement{"POO", "Programmation; orientee objet"});
    p.ajouterEnseignant(Enseignant{"E1", "Amadou"});
    p.ajouterEnseignant(Enseignant{"E2", "Binta"});
    p.ajouterGroupe(Groupe{"G1", 30});
    p.ajouterGroupe(Groupe{"G2", 20});
    p.planifier(Seance{"A", "POO", "E1", "G1", "S1", Creneau{1, 540, 600}, TypeSeance::tp_informatique});
    verifier(true, "capacite exactement egale acceptee");
    p.planifier(Seance{"B", "POO", "E1", "G1", "S1", Creneau{1, 600, 660}, TypeSeance::cours});
    verifier(p.seances().size() == 2, "creneaux adjacents acceptes");
    verifier(refuse([&] { p.planifier(Seance{"C", "POO", "E2", "G2", "S1", Creneau{1, 570, 630}, TypeSeance::cours}); }), "conflit salle");
    verifier(refuse([&] { p.planifier(Seance{"D", "POO", "E1", "G2", "S2", Creneau{1, 570, 590}, TypeSeance::cours}); }), "conflit enseignant");
    verifier(refuse([&] { p.planifier(Seance{"E", "POO", "E2", "G1", "S2", Creneau{1, 570, 590}, TypeSeance::cours}); }), "conflit groupe");
    verifier(refuse([&] { p.planifier(Seance{"F", "POO", "E2", "G2", "S2", Creneau{2, 540, 600}, TypeSeance::tp_informatique}); }), "equipement manquant");
    verifier(refuse([] { (void)Creneau{1, 600, 540}; }), "creneau invalide refuse");
    const std::filesystem::path fichier{argv[1]};
    sauvegarder(p, fichier);
    const auto copie = charger(fichier);
    verifier(copie.seances().size() == 2 && copie.ues().at("POO").intitule() == "Programmation; orientee objet", "aller-retour CSV");
    verifier(copie.emploiDuTemps(VuePlanning::groupe, "G1").size() == 2, "emploi du temps du groupe");
    std::filesystem::remove(fichier);
    return echecs == 0 ? 0 : 1;
}
