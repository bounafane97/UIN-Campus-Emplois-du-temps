# Contribution du membre A — salles et données locales du campus

## Périmètre

Cette contribution fournit le modèle d'une salle et les données minimales de campus nécessaires à la planification autonome : unités d'enseignement (UE), enseignants et groupes. La séance, le créneau, l'affichage des emplois du temps et la détection des conflits sont intégrés avec le membre B.

## Classes et invariants

| Classe | Rôle | Invariants |
|---|---|---|
| `UniteEnseignement` | Représenter une UE du campus | Code et intitulé non vides |
| `Enseignant` | Représenter un enseignant | Identifiant et nom non vides |
| `Groupe` | Représenter un groupe d'étudiants | Code non vide; effectif strictement positif |
| `RessourcePlanifiable` | Interface abstraite commune aux ressources planifiables | Toute classe concrète fournit un code et un type |
| `Salle` | Décrire une salle et ses équipements | Code et bâtiment non vides; capacité strictement positive |

L'unicité des codes de salle, des UE, des enseignants et des groupes sera vérifiée par le registre ou service qui les stocke. Les objets portent leurs identifiants et ne dépendent ni de la console ni de la persistance.

## Règles métier implémentées

- Une salle accepte un groupe si `effectif <= capacite`; l'égalité est donc autorisée.
- Une salle répond à une séance si elle possède tous les équipements requis.
- Une salle est égale à une autre salle lorsque leurs codes sont identiques.
- La salle implémente l'interface abstraite `RessourcePlanifiable`.

## Vérifications prévues

Le programme `test_salle.cpp` contient dix vérifications : création valide, capacité égale, capacité dépassée, équipements présents, équipement absent, égalité et affichage d'une salle, code vide, capacité nulle et effectif nul. Il s'agit d'un petit vérificateur autonome à intégrer au programme de vérification commun. La vérification de persistance aller-retour et les conflits entre séances appartiennent à l'intégration du module.

## Intégration avec le membre B

Le planning utilise `Groupe::code()`, `Groupe::effectif()`, `Enseignant::identifiant()`, `UniteEnseignement::code()` et `Salle::code()`. Il vérifie les postes informatiques pour les TP avec `Salle::possede`. Les membres doivent relire ces interfaces ensemble et confirmer leurs contributions effectives.

## Structure des fichiers

- `include/uincampus/edt/modeles_campus.hpp`
- `include/uincampus/edt/salle.hpp`
- `src/salle.cpp`
- `tests/test_salle.cpp`

Déclaration d'assistance à inclure dans le rapport : préciser l'usage d'un assistant conversationnel pour préparer et expliquer cette contribution; les membres restent responsables de comprendre, adapter et défendre le code.
