#include "uincampus/edt/persistance.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
struct Verificateur {
    int echecs = 0;

    void operator()(bool condition, const std::string& nom)
    {
        std::cout << (condition ? "[OK] " : "[ECHEC] ") << nom << '\n';
        if (!condition) ++echecs;
    }
};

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
    if (argc != 2) return 2;
    Verificateur verifier;
    uin::edt::Planning p;
    p.ajouterSalle(uin::edt::Salle{"S1", "Bloc A", 30, {uin::edt::Equipement::postes_informatiques}});
    p.ajouterSalle(uin::edt::Salle{"S2", "Bloc B", 40});
    p.ajouterUE(uin::edt::UniteEnseignement{"POO", "Programmation; orientee objet"});
    p.ajouterEnseignant(uin::edt::Enseignant{"E1", "Amadou"});
    p.ajouterEnseignant(uin::edt::Enseignant{"E2", "Binta"});
    p.ajouterGroupe(uin::edt::Groupe{"G1", 30});
    p.ajouterGroupe(uin::edt::Groupe{"G2", 20});
    p.planifier(uin::edt::Seance{"A", "POO", "E1", "G1", "S1", uin::edt::Creneau{1, 540, 600}, uin::edt::TypeSeance::tp_informatique});
    verifier(true, "capacite exactement egale acceptee");
    p.planifier(uin::edt::Seance{"B", "POO", "E1", "G1", "S1", uin::edt::Creneau{1, 600, 660}, uin::edt::TypeSeance::cours});
    verifier(p.seances().size() == 2, "creneaux adjacents acceptes");
    verifier(refuse([&] { p.planifier(uin::edt::Seance{"C", "POO", "E2", "G2", "S1", uin::edt::Creneau{1, 570, 630}, uin::edt::TypeSeance::cours}); }), "conflit salle");
    verifier(refuse([&] { p.planifier(uin::edt::Seance{"D", "POO", "E1", "G2", "S2", uin::edt::Creneau{1, 570, 590}, uin::edt::TypeSeance::cours}); }), "conflit enseignant");
    verifier(refuse([&] { p.planifier(uin::edt::Seance{"E", "POO", "E2", "G1", "S2", uin::edt::Creneau{1, 570, 590}, uin::edt::TypeSeance::cours}); }), "conflit groupe");
    verifier(refuse([&] { p.planifier(uin::edt::Seance{"F", "POO", "E2", "G2", "S2", uin::edt::Creneau{2, 540, 600}, uin::edt::TypeSeance::tp_informatique}); }), "equipement manquant");
    verifier(refuse([] { (void)uin::edt::Creneau{1, 600, 540}; }), "creneau invalide refuse");
    const std::filesystem::path fichier{argv[1]};
    uin::edt::sauvegarder(p, fichier);
    const auto copie = uin::edt::charger(fichier);
    verifier(copie.seances().size() == 2 && copie.ues().at("POO").intitule() == "Programmation; orientee objet", "aller-retour CSV");
    verifier(copie.emploiDuTemps(uin::edt::VuePlanning::groupe, "G1").size() == 2, "emploi du temps du groupe");
    // Un fichier invalide ne doit pas remplacer le planning courant.
    {
        std::ofstream sortie{fichier, std::ios::binary | std::ios::trunc};
        sortie << "UIN_EDT;1\nGROUPE;G3;0\n";
    }
    verifier(refuse([&] { (void)uin::edt::charger(fichier); }), "effectif invalide refuse au chargement");
    {
        std::ofstream sortie{fichier, std::ios::binary | std::ios::trunc};
        sortie << "UIN_EDT;1\nSEANCE;X;INCONNUE;E1;G1;S1;1;540;600;cours\n";
    }
    verifier(refuse([&] { (void)uin::edt::charger(fichier); }), "reference inconnue refusee au chargement");
    verifier(p.seances().size() == 2, "planning initial conserve apres erreur");
    std::filesystem::remove(fichier);
    return verifier.echecs == 0 ? 0 : 1;
}
