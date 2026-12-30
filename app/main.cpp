// ============================================================
// app/main.cpp
// Interface console : saisies, menu et options.
// ============================================================
#include "uincampus/edt/persistance.hpp"

#include <charconv>
#include <iomanip>
#include <iostream>
#include <string>

namespace
{

// Signal de fin d’entrée.
struct FinEntree
{
};

// --- Lit une ligne au clavier ---
std::string saisir(const std::string& question)
{
    std::cout << question << " : " << std::flush;
    std::string valeur;
    if (!std::getline(std::cin, valeur))
        throw FinEntree{};
    return valeur;
}

// --- Redemande tant que le texte est vide ou invalide ---
std::string saisirChamp(const std::string& question)
{
    for (;;)
    {
        auto valeur = saisir(question);
        const auto debut = valeur.find_first_not_of(" \t\r\n");
        if (debut == std::string::npos)
        {
            std::cout << "Ce champ est obligatoire. Reessaie.\n";
            continue;
        }
        valeur = valeur.substr(debut, valeur.find_last_not_of(" \t\r\n") - debut + 1);
        bool valide = true;
        for (const unsigned char caractere : valeur)
        {
            if (caractere < 32 || caractere == 127)
                valide = false;
        }
        if (valide)
            return valeur;
        std::cout << "Ce champ contient un caractere invalide. Reessaie.\n";
    }
}

// --- Exige un code déjà enregistré ---
template <class Collection>
std::string saisirExistant(const std::string& question, const Collection& collection)
{
    if (collection.empty())
        throw uin::edt::ErreurPlanification{"Aucun identifiant disponible pour cette categorie."};
    for (;;)
    {
        auto code = saisirChamp(question);
        if (collection.contains(code))
            return code;
        std::cout << "Identifiant inconnu. Reessaie.\n";
    }
}

// --- Exige un code encore libre ---
template <class Collection>
std::string saisirNouveau(const std::string& question, const Collection& collection)
{
    for (;;)
    {
        auto code = saisirChamp(question);
        if (!collection.contains(code))
            return code;
        std::cout << "Identifiant deja utilise. Reessaie.\n";
    }
}

// --- Exige un entier entre deux bornes ---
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

// --- Lit HH:MM et le convertit en minutes ---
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

// --- Convertit des minutes en HH:MM ---
std::string formaterHeure(int minutes)
{
    const auto h = minutes / 60;
    const auto m = minutes % 60;
    return (h < 10 ? "0" : "") + std::to_string(h) + ":" + (m < 10 ? "0" : "") + std::to_string(m);
}

// --- Choix du type de consultation ---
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

// --- Affiche un emploi du temps ---
void afficher(const uin::edt::Planning& planning)
{
    const auto vue = choisirVue();
    const auto code = vue == uin::edt::VuePlanning::groupe
                          ? saisirExistant("Identifiant groupe", planning.groupes())
                      : vue == uin::edt::VuePlanning::enseignant
                          ? saisirExistant("Identifiant enseignant", planning.enseignants())
                          : saisirExistant("Code salle", planning.salles());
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

// --- Point d’entrée du programme ---
int main(int argc, char* argv[])
{
    uin::edt::Planning planning;
    // Lecture des options : --aide, --version, --donnees.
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
        // Boucle principale du menu.
        for (;;)
        {
            std::cout
                << "\n1 Ajouter une salle\n2 Ajouter une UE\n3 Ajouter un enseignant\n"
                   "4 Ajouter un groupe\n5 Planifier une seance\n6 Afficher un emploi du temps\n"
                   "7 Sauvegarder en CSV\n8 Charger un CSV\n9 Exporter un emploi du temps\n0 "
                   "Quitter\n10 Supprimer une seance\n";
            try
            {
                switch (entier("Choix", 0, 10))
                {
                // 0 : quitter.
                case 0:
                    return 0;
                // 1 : ajouter une salle.
                case 1:
                {
                    const auto code = saisirNouveau("Code salle", planning.salles());
                    const auto batiment = saisirChamp("Batiment");
                    std::cout << "1 Salle\n2 Amphitheatre\n";
                    const auto type = entier("Type", 1, 2) == 1 ? uin::edt::TypeSalle::salle
                                                               : uin::edt::TypeSalle::amphitheatre;
                    const auto capacite = entier("Capacite", 1,
                        static_cast<int>(uin::edt::Salle::capaciteMax(type)));
                    std::set<uin::edt::Equipement> equipements;
                    if (entier("Videoprojecteur (0 non, 1 oui)", 0, 1))
                        equipements.insert(uin::edt::Equipement::videoprojecteur);
                    if (entier("Postes informatiques (0 non, 1 oui)", 0, 1))
                        equipements.insert(uin::edt::Equipement::postes_informatiques);
                    if (entier("Internet (0 non, 1 oui)", 0, 1))
                        equipements.insert(uin::edt::Equipement::connexion_internet);
                    planning.ajouterSalle(uin::edt::Salle{
                        code, batiment, static_cast<std::size_t>(capacite), equipements, type});
                    break;
                }
                // 2 : ajouter une UE.
                case 2:
                {
                    const auto code = saisirNouveau("Code UE", planning.ues());
                    const auto nom = saisirChamp("Intitule");
                    planning.ajouterUE(uin::edt::UniteEnseignement{code, nom});
                    break;
                }
                // 3 : ajouter un enseignant.
                case 3:
                {
                    const auto code = saisirNouveau("Identifiant enseignant", planning.enseignants());
                    const auto nom = saisirChamp("Nom");
                    planning.ajouterEnseignant(uin::edt::Enseignant{code, nom});
                    break;
                }
                // 4 : ajouter un groupe.
                case 4:
                {
                    const auto code = saisirNouveau("Code groupe", planning.groupes());
                    const auto effectif = entier("Effectif", 1, 100000);
                    planning.ajouterGroupe(
                        uin::edt::Groupe{code, static_cast<std::size_t>(effectif)});
                    break;
                }
                // 5 : planifier une séance.
                case 5:
                {
                    if (planning.ues().empty() || planning.enseignants().empty() ||
                        planning.groupes().empty() || planning.salles().empty())
                    {
                        std::cout << "Ajoute une UE, un enseignant, un groupe et une salle avant de planifier.\n";
                        break;
                    }
                    const auto code = saisirNouveau("Code seance", planning.seances());
                    const auto ue = saisirExistant("Code UE", planning.ues());
                    const auto prof = saisirExistant("Identifiant enseignant", planning.enseignants());
                    const auto groupe = saisirExistant("Code groupe", planning.groupes());
                    const auto salle = saisirExistant("Code salle", planning.salles());
                    const auto jour = entier("Jour (1 lundi a 7 dimanche)", 1, 7);
                    const auto debut = heure("Debut");
                    auto fin = heure("Fin");
                    while (fin <= debut)
                    {
                        std::cout << "La fin doit etre apres le debut. Reessaie.\n";
                        fin = heure("Fin");
                    }
                    std::cout << "1 Cours\n2 TD\n3 TP informatique\n";
                    const auto choix = entier("Type", 1, 3);
                    const auto type = choix == 1   ? uin::edt::TypeSeance::cours
                                      : choix == 2 ? uin::edt::TypeSeance::td
                                                   : uin::edt::TypeSeance::tp_informatique;
                    planning.planifier(uin::edt::Seance{code, ue, prof, groupe, salle,
                                                        uin::edt::Creneau{jour, debut, fin}, type});
                    break;
                }
                // 6 : afficher un emploi du temps.
                case 6:
                    afficher(planning);
                    break;
                // 7 : sauvegarder.
                case 7:
                    uin::edt::sauvegarder(planning, saisirChamp("Fichier CSV de sauvegarde"));
                    break;
                // 8 : charger.
                case 8:
                    planning = uin::edt::charger(saisirChamp("Fichier CSV a charger"));
                    break;
                // 10 : supprimer une seance.
                case 10:
                {
                    const auto code = saisirChamp("Code seance a supprimer");

                    if (planning.supprimerSeance(code))
                        std::cout << "Seance supprimee avec succes.\n";
                    else
                        std::cout << "Seance introuvable.\n";

                    break;
                }
                // 9 : exporter.
                case 9:
                {
                    const auto vue = choisirVue();
                    const auto code =
                        vue == uin::edt::VuePlanning::groupe
                            ? saisirExistant("Identifiant groupe", planning.groupes())
                        : vue == uin::edt::VuePlanning::enseignant
                            ? saisirExistant("Identifiant enseignant", planning.enseignants())
                            : saisirExistant("Code salle", planning.salles());
                    const auto fichier = saisirChamp("Fichier CSV export");
                    uin::edt::exporterEmploiDuTemps(planning, vue, code, fichier);
                    break;
                }
                }
                std::cout << "Operation terminee.\n";
            }
            // Une erreur est affichée et le menu continue.
            catch (const std::exception& erreur)
            {
                std::cout << "Erreur : " << erreur.what() << '\n';
            }
        }
    }
    // Fin de l’entrée : code de retour 2.
    catch (const FinEntree&)
    {
        std::cout << "\nFin de l'entree.\n";
        return 2;
    }
}
