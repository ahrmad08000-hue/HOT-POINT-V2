"""Vérifie Data/SonsInteraction.csv contre le pack et ses mesures (S7 sons-interaction, fiche TASKS/TS-sons-interaction.md).

    python -I -B Tools/sons_interaction/verifier_sons.py            résumé ; code de sortie 1 au premier défaut
    python -I -B Tools/sons_interaction/verifier_sons.py --gains    et la liste des variantes dont le gain est plafonné

Mêmes règles que le code (Source/HotPoint/Sons/HotPointSonsInteraction.cpp) :
  - « Nom » = le Sound Cue Nom_Cue du pack ; « Nom_* » = toutes les variantes Nom_<nombre> ; « /Game/... » = un chemin complet ;
  - gain d'une variante = volume_db + (sonie médiane des variantes de la ligne - sa sonie mesurée lufs_m_max) : les variantes
    d'une ligne sont égalisées sur leur médiane, l'équilibre d'origine du pack entre lignes est gardé ; borné de -24 à +12 dB
    (le moteur plafonne le volume à 4, soit +12 dB : AudioMixerCore/Public/AudioDefines.h l.28, MAX_VOLUME) ;
  - `puis` : « .ACTION » = même objet, « OBJET.ACTION » = autre ligne ; repli d'une clé absente : OBJET.ACTION, puis
    PREFIXE.ACTION (avant le premier « _ »), puis DEFAUT.ACTION.
Contrôles : 14 colonnes par ligne, noms uniques, chaque entrée résout au moins une variante, **chacun des 700 Cue du pack est
utilisé**, `ecoute` vaut TOUS ou ACTEUR, chiffres dans leurs bornes, chaque `puis` mène à une ligne.
"""
import csv
import os
import re
import sys

RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TABLE = os.path.join(RACINE, "Data", "SonsInteraction.csv")
MESURES = os.path.join(RACINE, "Data", "SonsInteraction_Mesures.csv")
GAIN_MIN, GAIN_MAX = -24.0, 12.0
COLONNES = ["Name", "cues", "volume_db", "portee_m", "portee_pleine_m", "hauteur_min", "hauteur_max", "ecoute", "repeter_s",
            "retard_s", "puis", "max_simultanes", "occlusion", "usage"]


def resoudre(entree, noms):
    """Les noms de Cue (sans _Cue) d'une entrée de la colonne cues ; un chemin complet est rendu tel quel."""
    entree = entree.strip()
    if entree.startswith("/"):
        return [entree]
    if entree.endswith("_*"):
        prefixe = entree[:-1]
        return sorted(n for n in noms if n.startswith(prefixe) and n[len(prefixe):].isdigit())
    return [entree] if entree in noms else []


def trouver(cles, objet, action):
    for o in (objet, objet.split("_")[0], "DEFAUT"):
        if f"{o}.{action}" in cles:
            return f"{o}.{action}"
    return None


def main():
    afficher_gains = "--gains" in sys.argv
    mesures = {r["Name"][: -len("_Cue")]: r for r in csv.DictReader(open(MESURES, encoding="utf-8"))}
    noms = set(mesures)
    defauts = []
    lignes = []
    with open(TABLE, encoding="utf-8", newline="") as f:
        lecteur = csv.reader(f)
        entete = next(lecteur)
        if entete != COLONNES:
            defauts.append(f"en-tête : {entete} au lieu de {COLONNES}")
        for n, champs in enumerate(lecteur, start=2):
            if len(champs) != len(COLONNES):
                defauts.append(f"ligne {n} : {len(champs)} colonnes au lieu de {len(COLONNES)} ({champs[:1]})")
                continue
            lignes.append(dict(zip(COLONNES, champs)))
    cles = {}
    for l in lignes:
        if l["Name"] in cles:
            defauts.append(f"{l['Name']} : nom en double")
        cles[l["Name"]] = l
    utilises = set()
    plafonnes = []
    for nom, l in cles.items():
        if not re.fullmatch(r"[A-Z0-9_]+\.[A-Z0-9_]+", nom):
            defauts.append(f"{nom} : nom attendu OBJET.ACTION en capitales")
        if l["ecoute"] not in ("TOUS", "ACTEUR"):
            defauts.append(f"{nom} : ecoute = {l['ecoute']!r}")
        try:
            v = {k: float(l[k]) for k in ("volume_db", "portee_m", "portee_pleine_m", "hauteur_min", "hauteur_max", "repeter_s", "retard_s")}
            m, o = int(l["max_simultanes"]), int(l["occlusion"])
        except ValueError as e:
            defauts.append(f"{nom} : chiffre illisible ({e})")
            continue
        if not (0 < v["portee_pleine_m"] < v["portee_m"] <= 200):
            defauts.append(f"{nom} : portées {v['portee_pleine_m']} et {v['portee_m']} m")
        if not (0.5 <= v["hauteur_min"] <= v["hauteur_max"] <= 2):
            defauts.append(f"{nom} : hauteurs {v['hauteur_min']}..{v['hauteur_max']}")
        if v["repeter_s"] < 0 or v["retard_s"] < 0 or not (1 <= m <= 16) or o not in (0, 1):
            defauts.append(f"{nom} : repeter, retard, max_simultanes ou occlusion hors bornes")
        if l["puis"]:
            objet = nom.split(".")[0]
            cible = l["puis"]
            o2, a2 = (objet, cible[1:]) if cible.startswith(".") else cible.split(".", 1)
            if objet == "DEFAUT" and cible.startswith("."):
                if not any(c.endswith("." + a2) for c in cles):
                    defauts.append(f"{nom} : puis {cible} ne mène à aucune ligne")
            elif not trouver(cles, o2, a2):
                defauts.append(f"{nom} : puis {cible} ne mène à aucune ligne")
        if not l["cues"].strip():
            continue   # muet exprès
        variantes = []
        for entree in l["cues"].split("|"):
            trouves = resoudre(entree, noms)
            if not trouves:
                defauts.append(f"{nom} : « {entree} » ne correspond à aucun Cue du pack")
            variantes += [t for t in trouves if not t.startswith("/")]
        utilises.update(variantes)
        sonies = sorted(float(mesures[t]["lufs_m_max"]) for t in variantes)
        if sonies:
            mediane = sonies[len(sonies) // 2] if len(sonies) % 2 else (sonies[len(sonies) // 2 - 1] + sonies[len(sonies) // 2]) / 2
            for t in variantes:
                gain = v["volume_db"] + mediane - float(mesures[t]["lufs_m_max"])
                if gain > GAIN_MAX or gain < GAIN_MIN:
                    plafonnes.append((nom, t, round(gain, 1)))
    absents = sorted(noms - utilises)
    if absents:
        defauts.append(f"{len(absents)} Cue du pack jamais utilisés : {', '.join(absents[:20])}{' ...' if len(absents) > 20 else ''}")
    print(f"{len(cles)} lignes ; {len(utilises)}/{len(noms)} Cue du pack utilisés ; {len(plafonnes)} variantes au gain plafonné "
          f"(bornes {GAIN_MIN}..{GAIN_MAX} dB)")
    if afficher_gains:
        for p in plafonnes:
            print("  plafonné :", *p)
    for d in defauts:
        print("DÉFAUT :", d)
    return 1 if defauts else 0


if __name__ == "__main__":
    sys.exit(main())
