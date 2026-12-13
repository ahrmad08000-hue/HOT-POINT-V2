# -*- coding: utf-8 -*-
"""Chaîne « fidèle » (méthode de la Verdict v4, validée par le créateur le 04/12) pour toutes les voitures jouables (fiche TC1).

  python -I -B Tools/voitures_3d/fideles_toutes.py [Nom ...] [--paralleles 3]

Pour chaque voiture (par défaut : Data/VoituresJouables.csv sauf la Verdict, déjà faite) : écrit
Saved/Claude/TC1/fideles/cfg_<Nom>.json et cfg_controle_<Nom>.json (mêmes réglages que la Verdict), lance fidele.py puis
controler.py dans Blender (sans fenêtre), et résume : Saved/Claude/TC1/fideles/toutes.json (VERT / ROUGE / ERREUR par voiture).
"""
import csv
import json
import os
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor

RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
BLENDER = r"C:\Program Files\Blender Foundation\Blender 5.2\blender.exe"
TC1 = os.path.join(RACINE, "Saved", "Claude", "TC1")
PROPRES = os.path.join(TC1, "propres")
FIDELES = os.path.join(TC1, "fideles")
SCRIPTS = os.path.join(RACINE, "Tools", "voitures_3d", "blender")

SIMPLIFIER = {   # réglages de la Verdict v4 (fiche TC1), inchangés
    "verre_max_cm2": 15, "ilot_min_cm2": 60, "palette": True, "noir": ["Neutre_Sans_Logo"], "deux_tons": True,
    "lisser_deg": 40, "habitacle_noir": True, "vive_deg": 50, "taubin": [0.5, -0.53, 30], "ilot_non_peint_cm2": 150,
    "reduire": {"INTERIEUR": 0.3, "VOLANT": 0.5},
    "kit_peint": True,   # 04/12 : la peinture propre d'un kit devient celle du jeu (dents de scie kit / caisse)
}

# 09/12 : reliefs de marque moulés dans la tôle, effacés par blender/effacer_relief.py (zones mesurées sur les flancs des lettres, en m)
EFFACER = {
    "Kestrane_Vigie": [{"piece": "PARECHOC_AR", "cote": "ar", "y": [-0.35, 0.35], "z": [0.681, 0.731], "marge": 0.01}],
    "Embrun_Fauve": [{"piece": "CAISSE", "cote": "ar", "y": [-0.072, 0.072], "z": [0.713, 0.847], "marge": 0.012}],
}

# 09/12 : pare-chocs d'origine presque confondu avec celui du kit (Rebond 0,75 m², Frisson 0,59 m² à moins de 6 mm ; Alibi 0) : escalier
# 10/12 : ESSAI REJETÉ (photo du jeu : escalier de Rebond identique, avant de Frisson plus déchiqueté) : ce n'est pas la cause.
# Table vide ; garder retirer_doublons.py pour mémoire. Piste suivante : défaut que seul Unreal montre (faces jumelles ou retournées du kit).
DOUBLONS = {}


def voitures():
    with open(os.path.join(RACINE, "Data", "VoituresJouables.csv"), encoding="utf-8") as f:
        return [r["nom"] for r in csv.DictReader(f) if r["nom"] != "Kestrane_Verdict"]


def blender(script, cfg, journal):
    with open(journal, "w", encoding="utf-8", errors="replace") as j:
        return subprocess.run([BLENDER, "-b", "--factory-startup", "--python", os.path.join(SCRIPTS, script), "--", cfg],
                              stdout=j, stderr=subprocess.STDOUT).returncode


def une(nom):
    t0 = time.time()
    src = os.path.join(PROPRES, nom, nom + ".glb")
    sortie = os.path.join(FIDELES, nom, nom + ".glb")
    cfg = os.path.join(FIDELES, f"cfg_{nom}.json")
    cfg_c = os.path.join(FIDELES, f"cfg_controle_{nom}.json")
    json.dump({"entree": src, "fiche": os.path.join(PROPRES, nom, nom + ".json"), "sortie": sortie, "vues": 384, "pas_vue_m": 0.006, "vues_horizon": [5, 15],
               "simplifier": SIMPLIFIER, "effacer_relief": EFFACER.get(nom, []), "retirer_doublons": DOUBLONS.get(nom, [])}, open(cfg, "w", encoding="utf-8"), indent=1)
    json.dump({"nom": nom, "reference": src, "candidat": sortie, "sortie": os.path.join(FIDELES, nom, "controle"),
               "seuil_silhouette_pc": 1.0, "aretes_bloquantes": True, "aretes_ignorer": ["INTERIEUR", "VOLANT"],
               "zones_effacees": EFFACER.get(nom, []), "doublons_retires": DOUBLONS.get(nom, [])},
              open(cfg_c, "w", encoding="utf-8"), indent=1)
    r = {"nom": nom}
    log_f = os.path.join(FIDELES, f"fidele_{nom}.log")
    if blender("fidele.py", cfg, log_f) != 0 or not os.path.exists(sortie):
        r["etat"] = "ERREUR fidele"
    else:
        log_c = os.path.join(FIDELES, f"controle_{nom}.log")
        blender("controler.py", cfg_c, log_c)
        texte = open(log_c, encoding="utf-8", errors="replace").read()
        r["etat"] = "VERT" if "CONTROLE VERT" in texte else ("ROUGE" if "CONTROLE ROUGE" in texte else "ERREUR controle")
        for ligne in open(log_f, encoding="utf-8", errors="replace"):
            if ligne.startswith("FIDELE "):
                r["fidele"] = ligne.strip()
    r["secondes"] = int(time.time() - t0)
    print(nom, r["etat"], r["secondes"], "s", flush=True)
    return r


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    par = int(sys.argv[sys.argv.index("--paralleles") + 1]) if "--paralleles" in sys.argv else 3
    noms = [a for a in args if not a.isdigit()] or voitures()
    os.makedirs(FIDELES, exist_ok=True)
    with ThreadPoolExecutor(par) as ex:
        res = list(ex.map(une, noms))
    chemin = os.path.join(FIDELES, "toutes.json")
    anciens = json.load(open(chemin, encoding="utf-8")) if os.path.exists(chemin) else {}
    anciens.update({r["nom"]: r for r in res})
    json.dump(anciens, open(chemin, "w", encoding="utf-8"), indent=1, ensure_ascii=False)
    print("FIN", {e: sum(1 for r in res if r["etat"] == e) for e in {r["etat"] for r in res}}, flush=True)


if __name__ == "__main__":
    main()
