#include "uincampus/edt/persistance.hpp"

#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>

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

template <class Fonction> bool refuse(Fonction action, std::string_view cause)
{
    try
    {
        action();
    }
    catch (const uin::edt::ErreurPlanification& erreur)
    {
        return std::string_view{erreur.what()}.find(cause) != std::string_view::npos;
    }
    return false;
}
} // namespace

int main(int argc, char* argv[])
{
    if (argc != 2)
        return 2;
    Verificateur verifier;
    uin::edt::Planning p;
    p.ajouterSalle(
        uin::edt::Salle{"S1", "Bloc A", 30, {uin::edt::Equipement::postes_informatiques}});
    p.ajouterSalle(uin::edt::Salle{"S2", "Bloc B", 40, {}, uin::edt::TypeSalle::amphitheatre});
    p.ajouterUE(uin::edt::UniteEnseignement{"POO", "Programmation; orientee objet"});
    p.ajouterEnseignant(uin::edt::Enseignant{"E1", "Amadou"});
    p.ajouterEnseignant(uin::edt::Enseignant{"E2", "Binta"});
    p.ajouterGroupe(uin::edt::Groupe{"G1", 30});
    p.ajouterGroupe(uin::edt::Groupe{"G2", 20});
    p.planifier(uin::edt::Seance{"A", "POO", "E1", "G1", "S1", uin::edt::Creneau{1, 540, 600},
                                 uin::edt::TypeSeance::tp_informatique});
    verifier(true, "capacite exactement egale acceptee");
    verifier(p.trouverSalle("S1").has_value() && !p.trouverSalle("ZZ"),
             "recherche de salle presente ou absente");
    p.planifier(uin::edt::Seance{"B", "POO", "E1", "G1", "S1", uin::edt::Creneau{1, 600, 660},
                                 uin::edt::TypeSeance::cours});
    verifier(p.seances().size() == 2, "creneaux adjacents acceptes");
    verifier(refuse(
                 [&]
                 {
                     p.planifier(uin::edt::Seance{"C", "POO", "E2", "G2", "S1",
                                                  uin::edt::Creneau{1, 570, 630},
                                                  uin::edt::TypeSeance::cours});
                 },
                 "Conflit de salle avec la seance A"),
             "conflit salle et cause");
    verifier(refuse(
                 [&]
                 {
                     p.planifier(uin::edt::Seance{"D", "POO", "E1", "G2", "S2",
                                                  uin::edt::Creneau{1, 570, 590},
                                                  uin::edt::TypeSeance::cours});
                 },
                 "Conflit d'enseignant avec la seance A"),
             "conflit enseignant et cause");
    verifier(refuse(
                 [&]
                 {
                     p.planifier(uin::edt::Seance{"E", "POO", "E2", "G1", "S2",
                                                  uin::edt::Creneau{1, 570, 590},
                                                  uin::edt::TypeSeance::cours});
                 },
                 "Conflit de groupe avec la seance A"),
             "conflit groupe et cause");
    verifier(refuse(
                 [&]
                 {
                     p.planifier(uin::edt::Seance{"F", "POO", "E2", "G2", "S2",
                                                  uin::edt::Creneau{2, 540, 600},
                                                  uin::edt::TypeSeance::tp_informatique});
                 },
                 "postes informatiques"),
             "equipement manquant");
    verifier(refuse([] { (void)uin::edt::Creneau{1, 600, 540}; }, "Creneau invalide"),
             "creneau invalide refuse");
    for (const auto& valeurs : {std::array{0, 540, 600}, std::array{8, 540, 600},
                                std::array{1, -1, 600}, std::array{1, 540, 1441},
                                std::array{1, 540, 540}})
        verifier(refuse([&] { (void)uin::edt::Creneau{valeurs[0], valeurs[1], valeurs[2]}; },
                        "Creneau invalide"), "limite de creneau invalide refusee");
    verifier(refuse([&] { p.ajouterGroupe(uin::edt::Groupe{"G1", 10}); }, "deja utilise"),
             "groupe en double refuse");
    verifier(refuse([&] { p.ajouterUE(uin::edt::UniteEnseignement{"X\nY", "Test"}); },
                    "Identifiant vide ou invalide"), "identifiant multiligne refuse");
    p.ajouterGroupe(uin::edt::Groupe{"G3", 31});
    verifier(refuse([&] {
        p.planifier({"CAP", "POO", "E1", "G3", "S1", {2, 540, 600}, uin::edt::TypeSeance::cours});
    }, "Capacite"), "capacite insuffisante refusee");
    verifier(refuse([&] {
        p.planifier({"TYPE", "POO", "E1", "G1", "S1", {2, 540, 600},
                     static_cast<uin::edt::TypeSeance>(99)});
    }, "Type de seance"), "type inconnu refuse");
    verifier(refuse([&] {
        p.planifier({"A", "POO", "E2", "G2", "S2", {2, 540, 600}, uin::edt::TypeSeance::td});
    }, "deja utilise"), "seance en double refusee");
    const std::filesystem::path fichier{argv[1]};
    uin::edt::sauvegarder(p, fichier);
    const auto copie = uin::edt::charger(fichier);
    verifier(copie.seances().size() == 2 &&
                 copie.ues().at("POO").intitule() == "Programmation; orientee objet",
             "aller-retour CSV");
    verifier(copie.salles().at("S2").type() == uin::edt::TypeSalle::amphitheatre,
             "type amphitheatre conserve dans le CSV");
    verifier(copie.emploiDuTemps(uin::edt::VuePlanning::groupe, "G1").size() == 2,
             "emploi du temps du groupe");
    verifier(copie.emploiDuTemps(uin::edt::VuePlanning::enseignant, "E1").size() == 2,
             "emploi du temps de l'enseignant");
    verifier(copie.emploiDuTemps(uin::edt::VuePlanning::salle, "S2").empty(),
             "salle sans seance");
    verifier(refuse([&] { (void)copie.emploiDuTemps(uin::edt::VuePlanning::salle, "X"); },
                    "inconnue"), "consultation inconnue refusee");
    uin::edt::Planning invalide;
    invalide.ajouterUE(uin::edt::UniteEnseignement{"X", "ligne\ninvalide"});
    verifier(refuse([&] { uin::edt::sauvegarder(invalide, fichier); }, "retour a la ligne"),
             "champ non exportable refuse");
    const auto conserve = uin::edt::charger(fichier);
    verifier(conserve.seances().size() == 2, "ancienne sauvegarde conservee apres refus");
    uin::edt::sauvegarder(p, fichier);
    verifier(uin::edt::charger(fichier).seances().size() == 2,
             "remplacement d'une sauvegarde existante");
    // Un fichier invalide ne doit pas remplacer le planning courant.
    {
        std::ofstream sortie{fichier, std::ios::binary | std::ios::trunc};
        sortie << "UIN_EDT;1\nGROUPE;G3;0\n";
    }
    verifier(refuse([&] { (void)uin::edt::charger(fichier); }, "ligne 2"),
             "effectif invalide refuse au chargement");
    {
        std::ofstream sortie{fichier, std::ios::binary | std::ios::trunc};
        sortie << "UIN_EDT;1\nSEANCE;X;INCONNUE;E1;G1;S1;1;540;600;cours\n";
    }
    verifier(refuse([&] { (void)uin::edt::charger(fichier); }, "inconnu"),
             "reference inconnue refusee au chargement");
    struct CasCsv { const char* contenu; const char* cause; };
    for (const auto& cas : {
             CasCsv{"UIN_EDT;9\n", "Version CSV"},
             CasCsv{"UIN_EDT;1\nSALLE;S;B;31;0;0;0;salle\n", "Capacite"},
             CasCsv{"UIN_EDT;1\nSALLE;S;B;251;0;0;0;amphi\n", "Capacite"},
             CasCsv{"UIN_EDT;1\nSALLE;S;B;10;0;0;0;inconnu\n", "Type de salle"},
             CasCsv{"UIN_EDT;1\nSALLE;S;B;10;2;0;0\n", "booleenne"},
             CasCsv{"UIN_EDT;1\nGROUPE;G;abc\n", "Nombre invalide"},
             CasCsv{"UIN_EDT;1\nUE;\"non ferme\n", "Guillemet"},
             CasCsv{"UIN_EDT;1\nUE;\"POO\"reste;Titre\n", "Champ CSV mal forme"},
             CasCsv{"UIN_EDT;1\nGROUPE;G;-1\n", "Effectif invalide"},
             CasCsv{"UIN_EDT;1\nSALLE;S;B;0;0;0;0\n", "Capacite invalide"},
             CasCsv{"UIN_EDT;1\nSEANCE;S;U;E;G;R;1;540;600;inconnu\n", "Type de seance inconnu"},
             CasCsv{"UIN_EDT;1\nINCONNU;X\n", "Type de ligne"}})
    {
        {
            std::ofstream sortie{fichier, std::ios::binary | std::ios::trunc};
            sortie << cas.contenu;
        }
        verifier(refuse([&] { (void)uin::edt::charger(fichier); }, cas.cause),
                 std::string{"CSV invalide : "} + cas.cause);
    }
    verifier(p.seances().size() == 2, "planning initial conserve apres erreur");
    verifier(refuse([&] { (void)uin::edt::charger(fichier.parent_path() / "absent.csv"); },
                    "Lecture impossible"), "fichier absent refuse");
    verifier(refuse([&] { uin::edt::exporterEmploiDuTemps(p, uin::edt::VuePlanning::groupe,
                                                         "absent", fichier); }, "inconnue"),
             "export d'un groupe inconnu refuse");
    verifier(refuse([&] { uin::edt::sauvegarder(p, fichier.parent_path() / "absent_edt" / "x.csv"); },
                    "Creation du dossier temporaire impossible"), "destination absente refusee");
    verifier(refuse([&] { uin::edt::sauvegarder(p, fichier.parent_path()); },
                    "Remplacement impossible"), "destination dossier refusee");
    {
        std::ofstream sortie{fichier, std::ios::binary | std::ios::trunc};
        sortie << "\xEF\xBB\xBFUIN_EDT;1\r\nUE;\"U1\";\"Cours \"\"avance\"\"\"\r\n";
    }
    verifier(uin::edt::charger(fichier).ues().at("U1").intitule() == "Cours \"avance\"",
             "CSV avec BOM, fins de ligne Windows et guillemets doubles");
    {
        std::ofstream sortie{fichier, std::ios::binary | std::ios::trunc};
    }
    verifier(refuse([&] { (void)uin::edt::charger(fichier); }, "Fichier vide"),
             "fichier vide refuse");
    // Tests de suppression des seances
    verifier(!p.supprimerSeance("INCONNUE"),
             "suppression d'une seance inexistante");

    verifier(p.supprimerSeance("A"),
             "suppression d'une seance existante");

    verifier(p.seances().size() == 1,
             "nombre de seances apres suppression");

    verifier(p.seances().contains("B"),
             "les autres seances sont conservees");

    verifier(!p.supprimerSeance("A"),
             "double suppression refusee");

    p.planifier(uin::edt::Seance{
        "A", "POO", "E1", "G1", "S1",
        uin::edt::Creneau{1, 540, 600},
        uin::edt::TypeSeance::tp_informatique
    });

    verifier(p.seances().size() == 2,
             "creneau libere et nouvelle planification possible");

    std::filesystem::remove(fichier);
    return verifier.echecs == 0 ? 0 : 1;
}
