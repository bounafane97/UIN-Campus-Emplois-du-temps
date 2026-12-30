// ============================================================
// src/persistance.cpp
// Sauvegarde, chargement et export CSV.
// ============================================================
#include "uincampus/edt/persistance.hpp"

#include <charconv>
#include <fstream>
#include <limits>
#include <sstream>
#include <string_view>
#include <vector>

namespace uin::edt
{
namespace
{

// --- Protège un texte avec des guillemets ---
std::string champ(const std::string& valeur)
{
    if (valeur.find_first_of("\r\n") != std::string::npos)
    {
        throw ErreurPlanification{"Un champ CSV ne peut pas contenir de retour a la ligne."};
    }
    std::string resultat = "\"";
    for (const char c : valeur)
    {
        if (c == '"')
            resultat += '"';
        resultat += c;
    }
    return resultat + '"';
}

// --- Découpe une ligne CSV sur les points-virgules ---
std::vector<std::string> lireChamps(const std::string& ligne)
{
    std::vector<std::string> champs;
    std::string courant;
    bool guillemets = false;
    bool ferme = false;
    for (std::size_t i = 0; i < ligne.size(); ++i)
    {
        const char c = ligne[i];
        if (guillemets)
        {
            if (c == '"' && i + 1 < ligne.size() && ligne[i + 1] == '"')
            {
                courant += '"';
                ++i;
            }
            else if (c == '"')
            {
                guillemets = false;
                ferme = true;
            }
            else
            {
                courant += c;
            }
        }
        else if (c == ';')
        {
            champs.push_back(courant);
            courant.clear();
            ferme = false;
        }
        else if (c == '"' && courant.empty() && !ferme)
        {
            guillemets = true;
        }
        else if (ferme || c == '"')
        {
            throw ErreurPlanification{"Champ CSV mal forme."};
        }
        else
        {
            courant += c;
        }
    }
    if (guillemets)
        throw ErreurPlanification{"Guillemet CSV non ferme."};
    champs.push_back(courant);
    return champs;
}

// --- Conversions texte -> valeur, avec contrôle ---
int nombre(const std::string& valeur)
{
    int resultat{};
    const auto [fin, erreur] =
        std::from_chars(valeur.data(), valeur.data() + valeur.size(), resultat);
    if (erreur != std::errc{} || fin != valeur.data() + valeur.size())
    {
        throw ErreurPlanification{"Nombre invalide : " + valeur};
    }
    return resultat;
}

std::string nomType(TypeSeance type)
{
    switch (type)
    {
    case TypeSeance::cours:
        return "cours";
    case TypeSeance::td:
        return "td";
    case TypeSeance::tp_informatique:
        return "tp";
    }
    throw ErreurPlanification{"Type de seance invalide."};
}

TypeSeance lireType(const std::string& valeur)
{
    if (valeur == "cours")
        return TypeSeance::cours;
    if (valeur == "td")
        return TypeSeance::td;
    if (valeur == "tp")
        return TypeSeance::tp_informatique;
    throw ErreurPlanification{"Type de seance inconnu."};
}

bool lireBooleen(const std::string& valeur)
{
    if (valeur == "1")
        return true;
    if (valeur == "0")
        return false;
    throw ErreurPlanification{"Valeur booleenne invalide."};
}

// --- Écrit une séance (heures en minutes) ---
void ligneSeance(std::ostream& sortie, const Seance& s)
{
    sortie << champ(s.code) << ';' << champ(s.ue) << ';' << champ(s.enseignant) << ';'
           << champ(s.groupe) << ';' << champ(s.salle) << ';' << s.creneau.jour() << ';'
           << s.creneau.debut() << ';' << s.creneau.fin() << ';' << nomType(s.type) << '\n';
}

// --- Affichage pour l’export : HH:MM et nom du jour ---
std::string formaterHeure(int minutes)
{
    const auto deux = [](int n) { return (n < 10 ? "0" : "") + std::to_string(n); };
    return deux(minutes / 60) + ':' + deux(minutes % 60);
}

std::string nomJour(int jour)
{
    static const std::vector<std::string> jours{"Lundi",    "Mardi",  "Mercredi", "Jeudi",
                                                "Vendredi", "Samedi", "Dimanche"};
    return jours.at(static_cast<std::size_t>(jour - 1));
}

// --- Signale un échec d’écriture ---
void verifierSortie(const std::ostream& sortie, const std::filesystem::path& fichier)
{
    if (!sortie)
        throw ErreurPlanification{"Ecriture impossible : " + fichier.string()};
}

// Écrit d'abord dans un répertoire temporaire voisin. L'ancien fichier est
// conservé si l'écriture échoue. Le répertoire est créé exclusivement.
// --- Écriture sûre ---
void ecrireFichier(const std::filesystem::path& fichier, const std::string& contenu)
{
    namespace fs = std::filesystem;
    const auto parent = fichier.has_parent_path() ? fichier.parent_path() : fs::path{"."};
    fs::path dossier;
    for (unsigned int i = 0; i < 1000; ++i)
    {
        auto candidat = parent / (".uin-ecriture-" + std::to_string(i));
        std::error_code erreur;
        if (fs::create_directory(candidat, erreur))
        {
            dossier = std::move(candidat);
            break;
        }
        if (erreur && erreur != std::errc::file_exists)
        {
            throw ErreurPlanification{"Creation du dossier temporaire impossible : " +
                                      erreur.message()};
        }
    }
    if (dossier.empty())
        throw ErreurPlanification{"Aucun dossier temporaire disponible."};
    const auto temporaire = dossier / "nouveau";
    const auto sauvegarde = dossier / "precedent";
    try
    {
        std::ofstream sortie{temporaire, std::ios::binary};
        verifierSortie(sortie, fichier);
        sortie << contenu;
        sortie.close();
        verifierSortie(sortie, fichier);

        std::error_code erreur;
        fs::rename(temporaire, fichier, erreur);
        if (erreur)
        {
            // Certains systèmes refusent de remplacer une destination existante.
            if (!fs::is_regular_file(fichier))
            {
                throw ErreurPlanification{"Remplacement impossible : " + erreur.message()};
            }
            fs::rename(fichier, sauvegarde);
            fs::rename(temporaire, fichier, erreur);
            if (erreur)
            {
                std::error_code restauration;
                fs::rename(sauvegarde, fichier, restauration);
                if (restauration)
                {
                    throw ErreurPlanification{
                        "Restauration impossible. Ancien fichier conserve dans : " +
                        sauvegarde.string()};
                }
                throw ErreurPlanification{"Remplacement impossible : " + erreur.message()};
            }
            std::error_code nettoyage;
            fs::remove(sauvegarde, nettoyage);
        }
    }
    catch (const std::exception& erreur)
    {
        std::error_code nettoyage;
        fs::remove(temporaire, nettoyage);
        fs::remove(dossier, nettoyage); // Ne supprime pas un dossier contenant la sauvegarde.
        throw ErreurPlanification{"Ecriture impossible pour " + fichier.string() + " : " +
                                  erreur.what()};
    }
    std::error_code nettoyage;
    fs::remove(dossier, nettoyage);
}

} // namespace

// --- Sauvegarde : ressources d’abord, séances à la fin ---
void sauvegarder(const Planning& planning, const std::filesystem::path& fichier)
{
    std::ostringstream contenu;
    contenu << "UIN_EDT;1\n";
    for (const auto& [code, salle] : planning.salles())
    {
        contenu << "SALLE;" << champ(code) << ';' << champ(salle.batiment()) << ';'
                << salle.capacite();
        for (const auto e : {Equipement::videoprojecteur, Equipement::postes_informatiques,
                             Equipement::connexion_internet})
        {
            contenu << ';' << (salle.possede(e) ? 1 : 0);
        }
        contenu << ';' << (salle.type() == TypeSalle::amphitheatre ? "amphi" : "salle") << '\n';
    }
    for (const auto& [code, ue] : planning.ues())
        contenu << "UE;" << champ(code) << ';' << champ(ue.intitule()) << '\n';
    for (const auto& [code, prof] : planning.enseignants())
        contenu << "ENSEIGNANT;" << champ(code) << ';' << champ(prof.nom()) << '\n';
    for (const auto& [code, groupe] : planning.groupes())
        contenu << "GROUPE;" << champ(code) << ';' << groupe.effectif() << '\n';
    for (const auto& [code, seance] : planning.seances())
    {
        (void)code;
        contenu << "SEANCE;";
        ligneSeance(contenu, seance);
    }
    ecrireFichier(fichier, contenu.str());
}

// --- Chargement : tout est valide, ou rien n’est retourné ---
Planning charger(const std::filesystem::path& fichier)
{
    std::ifstream entree{fichier, std::ios::binary};
    if (!entree)
        throw ErreurPlanification{"Lecture impossible : " + fichier.string()};
    Planning resultat;
    std::string ligne;
    std::size_t numero = 0;
    bool entete = false;
    // Lecture ligne par ligne.
    while (std::getline(entree, ligne))
    {
        ++numero;
        if (!ligne.empty() && ligne.back() == '\r')
            ligne.pop_back();
        if (numero == 1 && ligne.starts_with("\xEF\xBB\xBF"))
            ligne.erase(0, 3);
        try
        {
            // La première ligne doit être l’en-tête de version.
            if (!entete)
            {
                if (ligne != "UIN_EDT;1")
                    throw ErreurPlanification{"Version CSV inconnue."};
                entete = true;
                continue;
            }
            // Le premier champ indique le type de ligne.
            const auto c = lireChamps(ligne);
            if (c[0] == "SALLE" && (c.size() == 7 || c.size() == 8))
            {
                TypeSalle type = TypeSalle::salle;
                if (c.size() == 8)
                {
                    if (c[7] == "amphi")
                        type = TypeSalle::amphitheatre;
                    else if (c[7] != "salle")
                        throw ErreurPlanification{"Type de salle inconnu."};
                }
                const int capacite = nombre(c[3]);
                if (capacite <= 0)
                    throw ErreurPlanification{"Capacite invalide."};
                std::set<Equipement> equipements;
                if (lireBooleen(c[4]))
                    equipements.insert(Equipement::videoprojecteur);
                if (lireBooleen(c[5]))
                    equipements.insert(Equipement::postes_informatiques);
                if (lireBooleen(c[6]))
                    equipements.insert(Equipement::connexion_internet);
                resultat.ajouterSalle(
                    Salle{c[1], c[2], static_cast<std::size_t>(capacite), equipements, type});
            }
            else if (c[0] == "UE" && c.size() == 3)
            {
                resultat.ajouterUE(UniteEnseignement{c[1], c[2]});
            }
            else if (c[0] == "ENSEIGNANT" && c.size() == 3)
            {
                resultat.ajouterEnseignant(Enseignant{c[1], c[2]});
            }
            else if (c[0] == "GROUPE" && c.size() == 3)
            {
                const int effectif = nombre(c[2]);
                if (effectif <= 0)
                    throw ErreurPlanification{"Effectif invalide."};
                resultat.ajouterGroupe(Groupe{c[1], static_cast<std::size_t>(effectif)});
            }
            else if (c[0] == "SEANCE" && c.size() == 10)
            {
                resultat.planifier(Seance{c[1], c[2], c[3], c[4], c[5],
                                          Creneau{nombre(c[6]), nombre(c[7]), nombre(c[8])},
                                          lireType(c[9])});
            }
            else
            {
                throw ErreurPlanification{"Type de ligne ou nombre de champs invalide."};
            }
        }
        // Ajoute le nom du fichier et le numéro de ligne à l’erreur.
        catch (const std::exception& erreur)
        {
            throw ErreurPlanification{fichier.string() + " ligne " + std::to_string(numero) +
                                      " : " + erreur.what()};
        }
    }
    if (!entree.eof() || !entete)
        throw ErreurPlanification{"Fichier vide ou lecture impossible : " + fichier.string()};
    return resultat;
}

// --- Export lisible dans un tableur (BOM, point-virgule) ---
void exporterEmploiDuTemps(const Planning& planning, VuePlanning vue, const std::string& code,
                           const std::filesystem::path& fichier)
{
    const auto seances = planning.emploiDuTemps(vue, code);
    std::ostringstream contenu;
    contenu << "\xEF\xBB\xBFSeance;UE;Enseignant;Groupe;Salle;Jour;Debut;Fin;"
               "Type\n";
    for (const auto& s : seances)
    {
        contenu << champ(s.code) << ';' << champ(s.ue) << ';' << champ(s.enseignant) << ';'
                << champ(s.groupe) << ';' << champ(s.salle) << ';' << nomJour(s.creneau.jour())
                << ';' << formaterHeure(s.creneau.debut()) << ';'
                << formaterHeure(s.creneau.fin()) << ';' << nomType(s.type) << '\n';
    }
    ecrireFichier(fichier, contenu.str());
}

} // namespace uin::edt
