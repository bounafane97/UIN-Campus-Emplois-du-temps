#include "uincampus/edt/persistance.hpp"

#include <charconv>
#include <iomanip>
#include <iostream>
#include <string>

namespace {
using namespace uin::edt;

struct FinEntree {};

std::string saisir(const std::string& question)
{
    std::cout << question << " : " << std::flush;
    std::string valeur;
    if (!std::getline(std::cin, valeur)) throw FinEntree{};
    return valeur;
}

int entier(const std::string& question, int minimum, int maximum)
{
    for (;;) {
        const auto texte = saisir(question);
        int valeur{};
        const auto [fin, erreur] = std::from_chars(texte.data(), texte.data() + texte.size(), valeur);
        if (erreur == std::errc{} && fin == texte.data() + texte.size() &&
            valeur >= minimum && valeur <= maximum) return valeur;
        std::cout << "Saisis un entier entre " << minimum << " et " << maximum << ".\n";
    }
}

int heure(const std::string& question)
{
    for (;;) {
        const auto texte = saisir(question + " (HH:MM)");
        int h{}, m{};
        if (texte.size() == 5 && texte[2] == ':' &&
            texte[0] >= '0' && texte[0] <= '9' && texte[1] >= '0' && texte[1] <= '9' &&
            texte[3] >= '0' && texte[3] <= '9' && texte[4] >= '0' && texte[4] <= '9') {
            h = (texte[0] - '0') * 10 + texte[1] - '0';
            m = (texte[3] - '0') * 10 + texte[4] - '0';
            if ((h < 24 && m < 60) || (h == 24 && m == 0)) return h * 60 + m;
        }
        std::cout << "Heure invalide. Exemple : 09:30.\n";
    }
}

std::string formaterHeure(int minutes)
{
    const auto h = minutes / 60;
    const auto m = minutes % 60;
    return (h < 10 ? "0" : "") + std::to_string(h) + ":" + (m < 10 ? "0" : "") + std::to_string(m);
}

VuePlanning choisirVue()
{
    std::cout << "1 Groupe\n2 Enseignant\n3 Salle\n";
    switch (entier("Choix", 1, 3)) {
    case 1: return VuePlanning::groupe;
    case 2: return VuePlanning::enseignant;
    default: return VuePlanning::salle;
    }
}

void afficher(const Planning& planning)
{
    const auto vue = choisirVue();
    const auto code = saisir("Identifiant");
    const auto seances = planning.emploiDuTemps(vue, code);
    if (seances.empty()) std::cout << "Aucune seance.\n";
    for (const auto& s : seances) {
        std::cout << "Jour " << s.creneau.jour() << " " << formaterHeure(s.creneau.debut())
                  << "-" << formaterHeure(s.creneau.fin()) << " | " << s.ue << " | "
                  << s.enseignant << " | " << s.groupe << " | " << s.salle << '\n';
    }
}
} // namespace

int main()
{
    using namespace uin::edt;
    Planning planning;
    try {
        for (;;) {
            std::cout << "\n1 Ajouter une salle\n2 Ajouter une UE\n3 Ajouter un enseignant\n"
                         "4 Ajouter un groupe\n5 Planifier une seance\n6 Afficher un emploi du temps\n"
                         "7 Sauvegarder en CSV\n8 Charger un CSV\n9 Exporter un emploi du temps\n0 Quitter\n";
            try {
                switch (entier("Choix", 0, 9)) {
                case 0: return 0;
                case 1: {
                    const auto code = saisir("Code salle");
                    const auto batiment = saisir("Batiment");
                    const auto capacite = entier("Capacite", 1, 100000);
                    std::set<Equipement> equipements;
                    if (entier("Videoprojecteur (0 non, 1 oui)", 0, 1)) equipements.insert(Equipement::videoprojecteur);
                    if (entier("Postes informatiques (0 non, 1 oui)", 0, 1)) equipements.insert(Equipement::postes_informatiques);
                    if (entier("Internet (0 non, 1 oui)", 0, 1)) equipements.insert(Equipement::connexion_internet);
                    planning.ajouterSalle(Salle{code, batiment, static_cast<std::size_t>(capacite), equipements});
                    break;
                }
                case 2: {
                    const auto code = saisir("Code UE");
                    const auto nom = saisir("Intitule");
                    planning.ajouterUE(UniteEnseignement{code, nom});
                    break;
                }
                case 3: {
                    const auto code = saisir("Identifiant enseignant");
                    const auto nom = saisir("Nom");
                    planning.ajouterEnseignant(Enseignant{code, nom});
                    break;
                }
                case 4: {
                    const auto code = saisir("Code groupe");
                    const auto effectif = entier("Effectif", 1, 100000);
                    planning.ajouterGroupe(Groupe{code, static_cast<std::size_t>(effectif)});
                    break;
                }
                case 5: {
                    const auto code = saisir("Code seance");
                    const auto ue = saisir("Code UE");
                    const auto prof = saisir("Identifiant enseignant");
                    const auto groupe = saisir("Code groupe");
                    const auto salle = saisir("Code salle");
                    const auto jour = entier("Jour (1 lundi a 7 dimanche)", 1, 7);
                    const auto debut = heure("Debut");
                    const auto fin = heure("Fin");
                    std::cout << "1 Cours\n2 TD\n3 TP informatique\n";
                    const auto choix = entier("Type", 1, 3);
                    const auto type = choix == 1 ? TypeSeance::cours : choix == 2 ? TypeSeance::td : TypeSeance::tp_informatique;
                    planning.planifier(Seance{code, ue, prof, groupe, salle, Creneau{jour, debut, fin}, type});
                    break;
                }
                case 6: afficher(planning); break;
                case 7: sauvegarder(planning, saisir("Fichier CSV de sauvegarde")); break;
                case 8: planning = charger(saisir("Fichier CSV a charger")); break;
                case 9: {
                    const auto vue = choisirVue();
                    const auto code = saisir("Identifiant");
                    const auto fichier = saisir("Fichier CSV export");
                    exporterEmploiDuTemps(planning, vue, code, fichier);
                    break;
                }
                }
                std::cout << "Operation terminee.\n";
            } catch (const std::exception& erreur) {
                std::cout << "Erreur : " << erreur.what() << '\n';
            }
        }
    } catch (const FinEntree&) {
        std::cout << "\nFin de l'entree.\n";
    }
}
