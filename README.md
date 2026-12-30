# UIN-Campus — Salles et emplois du temps

Prototype autonome du sujet 2. L’enseignant a autorisé une version autonome fidèle à UIN-Campus, avec des modèles locaux pour les UE, enseignants et groupes. Les choix restent à valider ensemble par l’équipe.

## Équipe

- Bassirou Soumana Ousmane — membre A
- Adamou Matti Ismael — membre B

## Fonctionnalités

Une salle ordinaire accepte de 1 à 30 places. Un amphithéâtre accepte de 1 à 250 places.
Le type est choisi lors de l’ajout et conservé dans le CSV.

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

Le programme accepte aussi les options suivantes.

```powershell
& "$env:TEMP\uin_sujet2_prototype\uin-emplois.exe" --aide
& "$env:TEMP\uin_sujet2_prototype\uin-emplois.exe" --version
& "$env:TEMP\uin_sujet2_prototype\uin-emplois.exe" --donnees donnees/exemple.csv
```

Le code de retour est 0 en cas de succès, 1 pour une option ou un chargement invalide et 2 si l’entrée est interrompue pendant le menu.

## Couverture des tests

Le rapport [couverture.html](couverture.html) présente la couverture des lignes du code
applicatif mesurée avec GCC et gcov. Les tests et les bibliothèques standard sont exclus du calcul.
Il présente aussi les branches gcov, avec et sans les branches marquées comme exceptions.
Les branches générées par le compilateur peuvent différer des décisions visibles dans le code source.
Pour le régénérer sous Windows avec MSYS2 UCRT64 et Python installé, utiliser un dossier de
compilation neuf afin de ne pas cumuler les anciennes mesures.

```powershell
$env:Path = "C:\msys64\ucrt64\bin;$env:Path"
cmake -S . -B "$env:TEMP\uin_couverture_nouveau" -G Ninja -DUIN_COUVERTURE=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build "$env:TEMP\uin_couverture_nouveau"
ctest --test-dir "$env:TEMP\uin_couverture_nouveau" --output-on-failure
& "C:\msys64\ucrt64\bin\python.exe" outils/couverture.py "$env:TEMP\uin_couverture_nouveau"
```

## Documentation Doxygen

La documentation HTML générée est disponible dans `docs/doxygen_html.zip`.
Décompresser l’archive et ouvrir `html/index.html` dans un navigateur.

Pour la régénérer, installer [Doxygen](https://www.doxygen.nl/download.html), puis lancer
depuis la racine du projet

```powershell
doxygen Doxyfile
```

Le fichier d’accueil se trouve alors dans `docs/doxygen/html/index.html`.

## Organisation

### Mise en forme du code

Le fichier `.clang-format` définit le style C++. Dans VS Code, les fichiers C++ sont formatés à l’enregistrement avec l’extension Microsoft C/C++. La commande **Format Document** permet aussi de formater le fichier ouvert.

Avec `clang-format` accessible lors de la configuration CMake, les cibles suivantes sont disponibles.

```powershell
cmake --build "$env:TEMP\uin_sujet2_prototype" --target format
cmake --build "$env:TEMP\uin_sujet2_prototype" --target format-check
```

La première cible modifie les fichiers source. La seconde vérifie leur format. La compilation ordinaire ne modifie pas les sources.

- `include/uincampus/edt/` contient les interfaces du domaine.
- `src/` contient les règles et la lecture et écriture CSV.
- `app/main.cpp` contient le menu console.
- `tests/` contient les vérifications de salles, conflits, créneaux et persistance.

## Intégration et limites

Les lignes `SALLE` peuvent se terminer par `salle` ou `amphi`, par exemple
`SALLE;AMP1;Bloc C;250;1;0;1;amphi`. Sans ce dernier champ, une ancienne ligne est
interprétée comme une salle ordinaire. Ajouter `;amphi` aux anciennes lignes d’amphithéâtres.

Le format CSV commence par `UIN_EDT;1`. Les salles, UE, enseignants et groupes doivent précéder les séances qui les référencent. Les heures sont stockées en minutes. Un fichier invalide est refusé avec le numéro de ligne.

La représentation locale du campus est minimale. L’équipe doit convenir des interfaces définitives, compléter le rapport et déclarer l’usage de l’assistant dans le rapport conformément au cahier des charges. Les fonctionnalités avancées restent à choisir selon le temps disponible.

La version autonome utilise un CSV local et n’intègre pas le dépôt du socle UIN-Campus. L’option `--campus` et les types du socle devront être adaptés si l’enseignant demande cette intégration. Aucune modification du socle n’est incluse.

### Choix de conception

`Salle` implémente `RessourcePlanifiable` afin de pouvoir représenter d’autres ressources par le même contrat. Les appels à travers l’interface utilisent le polymorphisme virtuel. Les collections possèdent leurs objets par valeur. Les séances conservent des identifiants validés par `Planning`, ce qui évite des références vers des objets déplacés ou supprimés. Les ajouts au planning sont refusés avant insertion si une règle métier échoue. Le chargement construit un nouveau planning avant son affectation au planning courant.

La sauvegarde et l’export écrivent d’abord dans un dossier temporaire voisin, puis remplacent le fichier choisi. Si le remplacement échoue, le programme tente de restaurer l’ancien fichier. En cas d’échec de restauration, le message indique où l’ancien fichier a été conservé. Ce mécanisme ne garantit pas la récupération après une coupure brutale de la machine.

Les tests incluent un aller-retour CSV, des rejets de données invalides, les causes des conflits et le remplacement d’une sauvegarde existante.
