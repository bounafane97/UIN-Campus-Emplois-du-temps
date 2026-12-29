# Dossier de conception — Salles et emplois du temps

## Périmètre

Le sujet 2 demande de gérer les salles et de planifier les séances hebdomadaires. Le programme vérifie les conflits de salle, d’enseignant et de groupe, la capacité et les postes informatiques nécessaires aux TP. Il affiche les emplois du temps par salle, enseignant ou groupe. La version autonome autorisée utilise des modèles locaux de campus. L’intégration directe au socle de référence reste à adapter si elle est demandée.

Les fonctionnalités avancées, comme la proposition automatique de créneaux et l’export iCalendar, ne font pas partie du périmètre réalisé.

## Acteurs et scénarios

L’agent de scolarité ajoute les salles, UE, enseignants et groupes. Il choisit ensuite une salle, un enseignant, un groupe, une UE et un créneau. Le planning accepte la séance si les références existent et si les règles sont respectées. Une consultation affiche les séances associées à un identifiant.

En cas de chevauchement, le planning indique la ressource en conflit et la séance existante. Deux créneaux adjacents sont acceptés. Un fichier CSV invalide est refusé avant le remplacement du planning courant.

## Classes et relations

```mermaid
classDiagram
  RessourcePlanifiable <|-- Salle
  Planning --> Salle
  Planning --> Seance
  Seance *-- Creneau
  Seance ..> UniteEnseignement : code
  Seance ..> Enseignant : identifiant
  Seance ..> Groupe : code
```

| Classe | Responsabilité et invariant |
|---|---|
| Salle | Code et bâtiment non vides, capacité strictement positive, ensemble d’équipements. |
| RessourcePlanifiable | Contrat abstrait donnant un code et un type de ressource. |
| UniteEnseignement | Code et intitulé non vides. |
| Enseignant | Identifiant et nom non vides. |
| Groupe | Code non vide et effectif positif. |
| Creneau | Jour de 1 à 7 et début strictement avant la fin, dans la journée. |
| Seance | Données d’une séance validées lors de l’ajout au planning. |
| Planning | Identifiants uniques, références existantes, absence de conflit entre ressources. |

Les collections du planning possèdent leurs objets par valeur. Les séances gardent des identifiants plutôt que des références vers les éléments des collections. Cette décision permet de copier un planning sans conserver de références vers l’ancien.

`Salle` hérite de `RessourcePlanifiable`. Le contrat virtuel permet de consulter une ressource par son interface commune. Le test de salle vérifie cet accès. La composition est utilisée pour le créneau d’une séance. Le type de séance est représenté par une `enum class` car les types actuels ne nécessitent pas de données différentes.

## Erreurs et persistance

`ErreurPlanification` signale les règles métier enfreintes. Les constructeurs des modèles refusent les données invalides. Un ajout refusé ne modifie pas les collections. Le chargement construit un nouveau planning avant de le retourner.

Le fichier CSV commence par `UIN_EDT;1`, suivi des lignes de salles, UE, enseignants, groupes et séances. Les champs textuels sont entre guillemets. Les heures sont stockées en minutes. Le chargeur indique la ligne et la cause d’une erreur. La sauvegarde écrit dans un dossier temporaire voisin avant de remplacer le fichier demandé. Si le remplacement doit passer par une copie de l’ancien fichier, le programme tente de la restaurer en cas d’échec. Une interruption brutale de la machine peut nécessiter une récupération manuelle.

## Vérification et organisation

Les tests couvrent les capacités limites, les équipements, les conflits, les créneaux adjacents et les données CSV invalides. CTest lance les vérifications de salle et de planning, ainsi que les contrôles des options de commande. La compilation utilise CMake et C++20.

L’équipe doit confirmer la répartition réelle des tâches dans `JOURNAL.md` et dans le rapport final. La contribution du membre B reste à intégrer et à vérifier avant la livraison. Les deux membres doivent pouvoir expliquer les choix de conception.
