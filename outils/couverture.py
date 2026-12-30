"""Produit un rapport HTML de couverture des lignes à partir des fichiers gcov."""

import argparse
import gzip
import html
import json
from pathlib import Path
import subprocess
import tempfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path, help="Dossier de compilation instrumenté")
    parser.add_argument("--gcov", default="gcov")
    parser.add_argument("--sortie", type=Path, default=Path("couverture.html"))
    args = parser.parse_args()
    racine = Path(__file__).resolve().parents[1]
    donnees = sorted(args.build.resolve().rglob("*.gcda"))
    if not donnees:
        parser.error("Aucune donnée gcov. Compiler avec UIN_COUVERTURE=ON et lancer les tests.")
    lignes = {}
    branches = {}
    exceptions = set()
    with tempfile.TemporaryDirectory() as temporaire:
        dossier = Path(temporaire)
        for fichier in donnees:
            subprocess.run([args.gcov, "--json-format", "--branch-probabilities", "--branch-counts", str(fichier)], cwd=dossier,
                           check=True, capture_output=True, text=True)
            for resultat in dossier.glob("*.gcov.json.gz"):
                with gzip.open(resultat, "rb") as flux:
                    contenu = flux.read()
                # GCC sous Windows peut mélanger des chemins UTF-8 et des octets CP1252.
                texte_json = contenu.decode("utf-8", errors="surrogateescape")
                texte_json = "".join(bytes([ord(c) - 0xdc00]).decode("cp1252", errors="replace")
                                     if 0xdc80 <= ord(c) <= 0xdcff else c for c in texte_json)
                rapport = json.loads(texte_json)
                base = Path(rapport["current_working_directory"])
                for source in rapport["files"]:
                    chemin = (base / source["file"]).resolve()
                    if not chemin.is_relative_to(racine):
                        continue
                    relatif = chemin.relative_to(racine)
                    if relatif.parts[0] not in {"app", "src", "include"}:
                        continue
                    compteurs = lignes.setdefault(relatif, {})
                    for ligne in source["lines"]:
                        numero = ligne["line_number"]
                        compteurs[numero] = compteurs.get(numero, 0) + ligne["count"]
                        for indice, branche in enumerate(ligne.get("branches", [])):
                            cle = (relatif, numero, ligne.get("function_name"),
                                   branche.get("source_block_id", indice),
                                   branche.get("destination_block_id", indice))
                            branches[cle] = branches.get(cle, 0) + branche["count"]
                            if branche.get("throw", False):
                                exceptions.add(cle)
                resultat.unlink()

    total = sum(len(compteurs) for compteurs in lignes.values())
    couvert = sum(sum(n > 0 for n in compteurs.values()) for compteurs in lignes.values())
    if not total:
        parser.error("Aucune ligne du projet trouvée dans les données gcov.")
    branches_couvertes = sum(n > 0 for n in branches.values())
    normales = [n for cle, n in branches.items() if cle not in exceptions]
    taux_branches = 100 * branches_couvertes / len(branches) if branches else 0
    taux_normales = 100 * sum(n > 0 for n in normales) / len(normales) if normales else 0
    parties = ["<!doctype html><html lang='fr'><meta charset='utf-8'>",
               "<title>Couverture des tests UIN-Campus</title>",
               "<style>body{font:16px system-ui;max-width:1100px;margin:2em auto;padding:0 1em}"
               "table{border-collapse:collapse;width:100%}td,th{padding:4px 10px;text-align:left}"
               ".ok{background:#d9f5dd}.non{background:#ffe0df}pre{margin:0;white-space:pre-wrap}"
               "details{margin:1em 0}summary{cursor:pointer}</style>",
               f"<h1>Couverture des lignes</h1><p>{couvert}/{total} lignes exécutées "
               f"({100 * couvert / total:.1f} %).</p>",
               f"<p>Branches gcov : {branches_couvertes}/{len(branches)} ({taux_branches:.1f} %). "
               f"Hors branches marquées exception : {sum(n > 0 for n in normales)}/{len(normales)} "
               f"({taux_normales:.1f} %). Les branches incluent des chemins générés par le compilateur.</p>",
               "<p>Code de l’application, des sources et des en-têtes instrumentés. "
               "Les lignes sans compteur gcov sont affichées sans couleur.</p>"]
    for relatif, compteurs in sorted(lignes.items()):
        total_fichier = len(compteurs)
        atteint = sum(n > 0 for n in compteurs.values())
        parties.append(f"<details><summary>{html.escape(relatif.as_posix())} — "
                       f"{atteint}/{total_fichier} ({100 * atteint / total_fichier:.1f} %)</summary>"
                       "<table><tr><th>Ligne</th><th>Passages</th><th>Source</th></tr>")
        for numero, texte in enumerate((racine / relatif).read_text(encoding="utf-8-sig").splitlines(), 1):
            nombre = compteurs.get(numero)
            classe = "" if nombre is None else "ok" if nombre else "non"
            affichage = "" if nombre is None else str(nombre)
            parties.append(f"<tr class='{classe}'><td>{numero}</td><td>{affichage}</td>"
                           f"<td><pre>{html.escape(texte)}</pre></td></tr>")
        parties.append("</table></details>")
    parties.append("</html>")
    args.sortie.write_text("\n".join(parties), encoding="utf-8")
    print(f"{args.sortie} : {couvert}/{total} lignes ({100 * couvert / total:.1f} %), "
          f"branches {branches_couvertes}/{len(branches)} ({taux_branches:.1f} %)")


if __name__ == "__main__":
    main()
