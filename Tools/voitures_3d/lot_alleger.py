# -*- coding: utf-8 -*-
"""Lot d'allègement (fiche TC1 E22, S2, 12/11 soir) : allège les voitures propres dans Blender sans écran, plusieurs à la fois.

  python -I Tools/voitures_3d/lot_alleger.py [--seulement=Nom1,Nom2] [--paralleles=3] [--budget=39000] [--toutes-les-jouables]

Entrée : Saved/Claude/TC1/propres/<Nom>/<Nom>.glb et .json (lot_voitures.py). Sortie : Saved/Claude/TC1/legers/<Nom>/ (<Nom>.glb,
<Nom>_UE.glb, <Nom>.json légers, <Nom>_mesures.json). L'import dans Unreal lit ce dossier : TC1_PROPRES=legers.
Sans --seulement : les 20 voitures jouables (Data/Carrosseries.csv, camps police et bandit).
"""
import csv
import json
import os
import subprocess
import sys
import time

ICI = os.path.dirname(os.path.abspath(__file__))
RACINE = os.path.abspath(os.path.join(ICI, "..", ".."))
BLENDER = r"C:\Program Files\Blender Foundation\Blender 5.2\blender.exe"
ALLEGER = os.path.join(ICI, "blender", "alleger.py")
PROPRES = os.path.join(RACINE, "Saved", "Claude", "TC1", "propres")
LEGERS = os.path.join(RACINE, "Saved", "Claude", "TC1", "legers")


def jouables():
    noms = []
    for r in csv.DictReader(open(os.path.join(RACINE, "Data", "Carrosseries.csv"), encoding="utf-8")):
        if r.get("camp") in ("police", "bandit") and r.get("nom") and r["nom"] not in noms:
            noms.append(r["nom"])
    return noms


def main():
    seulement = next((a.split("=", 1)[1].split(",") for a in sys.argv if a.startswith("--seulement=")), None)
    paralleles = int(next((a.split("=", 1)[1] for a in sys.argv if a.startswith("--paralleles=")), "3"))
    budget = int(next((a.split("=", 1)[1] for a in sys.argv if a.startswith("--budget=")), "39000"))
    noms = seulement or jouables()
    os.makedirs(LEGERS, exist_ok=True)
    attente, en_cours, faits = list(noms), [], {}
    debut = time.time()
    while attente or en_cours:
        while attente and len(en_cours) < paralleles:
            n = attente.pop(0)
            cfg = os.path.join(LEGERS, f"cfg_{n}.json")
            json.dump({"entree": os.path.join(PROPRES, n, f"{n}.glb"), "fiche": os.path.join(PROPRES, n, f"{n}.json"),
                       "sortie": os.path.join(LEGERS, n, f"{n}.glb"), "budget": budget}, open(cfg, "w", encoding="utf-8"), indent=1)
            log = open(os.path.join(LEGERS, f"alleger_{n}.log"), "w", encoding="utf-8")
            p = subprocess.Popen([BLENDER, "-b", "--factory-startup", "--python", ALLEGER, "--", cfg], stdout=log, stderr=subprocess.STDOUT)
            en_cours.append((n, p, log))
        time.sleep(2)
        for t in list(en_cours):
            n, p, log = t
            if p.poll() is not None:
                log.close()
                en_cours.remove(t)
                m = os.path.join(LEGERS, n, f"{n}_mesures.json")
                if p.returncode == 0 and os.path.exists(m):
                    r = json.load(open(m, encoding="utf-8"))
                    faits[n] = (r["triangles_avant"], r["triangles_apres"], len(r["matieres"]))
                    print(f"OK  {n:20} {r['triangles_avant']:>7} -> {r['triangles_apres']:>6} triangles, {len(r['matieres'])} matieres, {r['taille_mo']} Mo", flush=True)
                else:
                    print(f"ERR {n} (code {p.returncode}) : voir {os.path.join(LEGERS, 'alleger_' + n + '.log')}", flush=True)
    trop = [n for n, v in faits.items() if v[1] > 40000]
    print(f"{len(faits)}/{len(noms)} voitures allégées en {int(time.time() - debut)} s ; au-dessus de 40 000 triangles : {trop or 'aucune'}")


if __name__ == "__main__":
    main()
