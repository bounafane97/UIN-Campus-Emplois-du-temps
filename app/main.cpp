#include "uincampus/edt/persistance.hpp"

#include <charconv>
#include <iomanip>
#include <iostream>
#include <string>

namespace
{

struct FinEntree
{
};

std::string saisir(const std::string& question)
{
    std::cout << question << " : " << std::flush;
    std::string valeur;
    if (!std::getline(std::cin, valeur))
        throw FinEntree{};
    return valeur;
}

std::string saisirChamp(const std::string& question)
{
    for (;;)
    {
        auto valeur = saisir(question);
        if (!valeur.empty())
            return valeur;
        std::cout << "Ce champ est obligatoire. Reessaie.\n";
    }
}

int entier(const std::string& question, int minimum, int maximum)
{
    for (;;)
    {
        const auto texte = saisir(question);
        int valeur{};
        const auto [fin, erreur] =
            std::from_chars(texte.data(), texte.data() + texte.size(), valeur);
        if (erreur == std::errc{} && fin == texte.data() + texte.size() && valeur >= minimum &&
            valeur <= maximum)
            return valeur;
        std::cout << "Saisis un entier entre " << minimum << " et " << maximum << ".\n";
    }
}

int heure(const std::string& question)
{
    for (;;)
    {
        const auto texte = saisir(question + " (HH:MM)");
        int h{}, m{};
        if (texte.size() == 5 && texte[2] == ':' && texte[0] >= '0' && texte[0] <= '9' &&
            texte[1] >= '0' && texte[1] <= '9' && texte[3] >= '0' && texte[3] <= '9' &&
            texte[4] >= '0' && texte[4] <= '9')
        {
            h = (texte[0] - '0') * 10 + texte[1] - '0';
            m = (texte[3] - '0') * 10 + texte[4] - '0';
            if ((h < 24 && m < 60) || (h == 24 && m == 0))
                return h * 60 + m;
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

uin::edt::VuePlanning choisirVue()
{
    std::cout << "1 Groupe\n2 Enseignant\n3 Salle\n";
    switch (entier("Choix", 1, 3))
    {
    case 1:
        return uin::edt::VuePlanning::groupe;
    case 2:
        return uin::edt::VuePlanning::enseignant;
    default:
        return uin::edt::VuePlanning::salle;
    }
}

void afficher(const uin::edt::Planning& planning)
{
    const auto vue = choisirVue();
    const auto code = saisirChamp("Identifiant");
    const auto seances = planning.emploiDuTemps(vue, code);
    if (seances.empty())
        std::cout << "Aucune seance.\n";
    for (const auto& s : seances)
    {
        std::cout << "Jour " << s.creneau.jour() << " " << formaterHeure(s.creneau.debut()) << "-"
                  << formaterHeure(s.creneau.fin()) << " | " << s.ue << " | " << s.enseignant
                  << " | " << s.groupe << " | " << s.salle << '\n';
    }
}
} // namespace

int main(int argc, char* argv[])
{
    uin::edt::Planning planning;
    for (int i = 1; i < argc; ++i)
    {
        const std::string option = argv[i];
        if (option == "--aide")
        {
            std::cout << "Usage : uin-emplois [--donnees FICHIER] [--aide] [--version]\n";
            return 0;
        }
        if (option == "--version")
        {
            std::cout << "UIN-Campus EDT 1.0 (prototype autonome)\n";
            return 0;
        }
        if (option == "--donnees" && i + 1 < argc)
        {
            try
            {
                planning = uin::edt::charger(argv[++i]);
            }
            catch (const std::exception& erreur)
            {
                std::cerr << "Erreur : " << erreur.what() << '\n';
                return 1;
            }
        }
        else
        {
            std::cerr << "Option invalide ou fichier manquant : " << option << '\n';
            return 1;
        }
    }
    try
    {
        for (;;)
        {
            std::cout
                << "\n1 Ajouter une salle\n2 Ajouter une UE\n3 Ajouter un enseignant\n"
                   "4 Ajouter un groupe\n5 Planifier une seance\n6 Afficher un emploi du temps\n"
                   "7 Sauvegarder en CSV\n8 Charger un CSV\n9 Exporter un emploi du temps\n0 "
                   "Quitter\n";
            try
            {
                switch (entier("Choix", 0, 9))
                {
                case 0:
                    return 0;
                case 1:
                {
                    const auto code = saisirChamp("Code salle");
                    const auto batiment = saisirChamp("Batiment");
                    const auto capacite = entier("Capacite", 1, 100000);
                    std::set<uin::edt::Equipement> equipements;
                    if (entier("Videoprojecteur (0 non, 1 oui)", 0, 1))
                        equipements.insert(uin::edt::Equipement::videoprojecteur);
                    if (entier("Postes informatiques (0 non, 1 oui)", 0, 1))
                        equipements.insert(uin::edt::Equipement::postes_informatiques);
                    if (entier("Internet (0 non, 1 oui)", 0, 1))
                        equipements.insert(uin::edt::Equipement::connexion_internet);
                    planning.ajouterSalle(uin::edt::Salle{
                        code, batiment, static_cast<std::size_t>(capacite), equipements});
                    break;
                }
                case 2:
                {
                    const auto code = saisirChamp("Code UE");
                    const auto nom = saisirChamp("Intitule");
                    planning.ajouterUE(uin::edt::UniteEnseignement{code, nom});
                    break;
                }
                case 3:
                {
                    const auto code = saisirChamp("Identifiant enseignant");
                    const auto nom = saisirChamp("Nom");
                    planning.ajouterEnseignant(uin::edt::Enseignant{code, nom});
                    break;
                }
                case 4:
                {
                    const auto code = saisirChamp("Code groupe");
                    const auto effectif = entier("Effectif", 1, 100000);
                    planning.ajouterGroupe(
                        uin::edt::Groupe{code, static_cast<std::size_t>(effectif)});
                    break;
                }
                case 5:
                {
                    const auto code = saisirChamp("Code seance");
                    const auto ue = saisirChamp("Code UE");
                    const auto prof = saisirChamp("Identifiant enseignant");
                    const auto groupe = saisirChamp("Code groupe");
                    const auto salle = saisirChamp("Code salle");
                    const auto jour = entier("Jour (1 lundi a 7 dimanche)", 1, 7);
                    const auto debut = heure("Debut");
                    const auto fin = heure("Fin");
                    std::cout << "1 Cours\n2 TD\n3 TP informatique\n";
                    const auto choix = entier("Type", 1, 3);
                    const auto type = choix == 1   ? uin::edt::TypeSeance::cours
                                      : choix == 2 ? uin::edt::TypeSeance::td
                                                   : uin::edt::TypeSeance::tp_informatique;
                    planning.planifier(uin::edt::Seance{code, ue, prof, groupe, salle,
                                                        uin::edt::Creneau{jour, debut, fin}, type});
                    break;
                }
                case 6:
                    afficher(planning);
                    break;
                case 7:
                    uin::edt::sauvegarder(planning, saisirChamp("Fichier CSV de sauvegarde"));
                    break;
                case 8:
                    planning = uin::edt::charger(saisirChamp("Fichier CSV a charger"));
                    break;
                case 9:
                {
                    const auto vue = choisirVue();
                    const auto code = saisirChamp("Identifiant");
                    const auto fichier = saisirChamp("Fichier CSV export");
                    uin::edt::exporterEmploiDuTemps(planning, vue, code, fichier);
                    break;
                }
                }
                std::cout << "Operation terminee.\n";
            }
            catch (const std::exception& erreur)
            {
                std::cout << "Erreur : " << erreur.what() << '\n';
            }
        }
    }
    catch (const FinEntree&)
    {
        std::cout << "\nFin de l'entree.\n";
        return 2;
    }
}
