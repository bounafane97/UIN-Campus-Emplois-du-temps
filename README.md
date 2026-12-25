# UIN-Campus — Salles et emplois du temps

Prototype autonome du sujet 2, préparé en attendant l’intégration des contributions de l’équipe. L’autorisation de travailler sans le socle fourni permet ici de représenter localement les UE, enseignants et groupes. Les choix restent à valider ensemble.

## Fonctionnalités

- Ajouter des salles, UE, enseignants et groupes.
- Planifier une séance avec un jour, un créneau et un type.
- Refuser une salle trop petite, un TP sans postes informatiques et les conflits de salle, d’enseignant ou de groupe.
- Afficher un emploi du temps par groupe, enseignant ou salle.
- Sauvegarder et charger les données CSV, exporter un emploi du temps CSV.

Les créneaux sont exprimés en minutes depuis minuit. Deux séances qui se suivent exactement sont autorisées. Les jours vont de 1 (lundi) à 7 (dimanche).

## Compilation et vérification

Prérequis. C++20, CMake 3.28 ou plus récent, Ninja et un compilateur C++.

Dans le dossier du projet sous Windows avec MSYS2 UCRT64 :

```powershell
$env:Path = "C:\msys64\ucrt64\bin;$env:Path"
cmake -S . -B "$env:TEMP\uin_sujet2_prototype" -G Ninja
cmake --build "$env:TEMP\uin_sujet2_prototype"
ctest --test-dir "$env:TEMP\uin_sujet2_prototype" --output-on-failure
& "$env:TEMP\uin_sujet2_prototype\uin-emplois.exe"
```

Pour essayer les données d’exemple, choisir 8 dans le menu et saisir `donnees/exemple.csv`. Choisir ensuite 6 et afficher le groupe `G1`.

## Organisation

- `include/uincampus/edt/` contient les interfaces du domaine.
- `src/` contient les règles et la lecture et écriture CSV.
- `app/main.cpp` contient le menu console.
- `tests/` contient les vérifications de salles, conflits, créneaux et persistance.

## Intégration et limites

Le format CSV commence par `UIN_EDT;1`. Les salles, UE, enseignants et groupes doivent précéder les séances qui les référencent. Les heures sont stockées en minutes. Un fichier invalide est refusé avec le numéro de ligne.

La représentation locale du campus est minimale. L’équipe doit convenir des interfaces définitives, compléter le rapport et déclarer l’usage de l’assistant dans le rapport conformément au cahier des charges. Les fonctionnalités avancées restent à choisir selon le temps disponible.
