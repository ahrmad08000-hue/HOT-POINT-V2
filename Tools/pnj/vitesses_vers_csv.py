"""S11 (11/11), hors Unreal : écrit la colonne vitesse_propre_cms de Data/PNJ/Gestes.csv d'après Saved/Claude/S11/mesures.json
(produit par Tools/pnj/mesurer_s11.py dans Unreal).

  python -I Tools/pnj/vitesses_vers_csv.py

Colonne ajoutée en dernière position si elle manque ; valeur arrondie à l'entier pour les lignes mesurées (groupes MARCHE_*, FUITE_*,
JOGGING dont l'animation a une vitesse dans le rapport), vide sinon. Le reste du fichier est gardé tel quel, champ par champ (ordre des
lignes, guillemets éventuels) ; écrit en UTF-8 sans BOM avec des fins de ligne LF. Python standard seulement.
"""
import json
import math
import os
import sys

RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
GESTES = os.path.join(RACINE, "Data", "PNJ", "Gestes.csv")
MESURES = os.path.join(RACINE, "Saved", "Claude", "S11", "mesures.json")
COLONNE = "vitesse_propre_cms"


def est_locomotion(groupe):
    """Même règle que mesurer_s11.py."""
    return groupe.startswith(("MARCHE_", "FUITE_")) or groupe == "JOGGING"


def sans_objet(chemin):
    chemin = chemin.strip()
    dossier, _, nom = chemin.rpartition("/")
    return f"{dossier}/{nom.split('.')[0]}" if dossier else chemin


def decouper(texte):
    """Enregistrements CSV en champs bruts (texte exact, guillemets compris) : virgules et retours à la ligne entre guillemets
    gardés dans leur champ, guillemets doublés reconnus. Le texte a déjà des fins de ligne LF."""
    enregistrements, champs = [], []
    debut, entre_guillemets, i, n = 0, False, 0, len(texte)
    while i < n:
        c = texte[i]
        if entre_guillemets:
            if c == '"':
                if i + 1 < n and texte[i + 1] == '"':
                    i += 2
                    continue
                entre_guillemets = False
        elif c == '"' and i == debut:
            entre_guillemets = True
        elif c == ",":
            champs.append(texte[debut:i])
            debut = i + 1
        elif c == "\n":
            champs.append(texte[debut:i])
            enregistrements.append(champs)
            champs, debut = [], i + 1
        i += 1
    if debut < n or champs:
        champs.append(texte[debut:n])
        enregistrements.append(champs)
    return enregistrements


def valeur(brut):
    b = brut.strip()
    if len(b) >= 2 and b[0] == '"' and b[-1] == '"':
        return b[1:-1].replace('""', '"')
    return b


def main():
    if not os.path.exists(MESURES):
        raise SystemExit(f"rapport absent : {MESURES} (lancer d'abord Tools/pnj/mesurer_s11.py dans Unreal)")
    with open(MESURES, encoding="utf-8") as f:
        vitesses = json.load(f).get("vitesses", {})
    with open(GESTES, encoding="utf-8-sig", newline="") as f:   # utf-8-sig : un BOM éventuel est retiré
        texte = f.read().replace("\r\n", "\n")
    fin_ligne = texte.endswith("\n")
    lignes = decouper(texte)
    if not lignes:
        raise SystemExit(f"fichier vide : {GESTES}")
    entete = [valeur(c) for c in lignes[0]]
    for voulue in ("groupe", "animation"):
        if voulue not in entete:
            raise SystemExit(f"colonne {voulue} absente de {GESTES}")
    i_groupe, i_anim = entete.index("groupe"), entete.index("animation")
    ajoutee = COLONNE not in entete
    if ajoutee:
        lignes[0].append(COLONNE)
    i_col = entete.index(COLONNE) if not ajoutee else len(lignes[0]) - 1
    remplies, utilisees = 0, set()
    for champs in lignes[1:]:
        if champs == [""]:   # ligne vide : laissée telle quelle
            continue
        while len(champs) <= i_col:
            champs.append("")
        groupe = valeur(champs[i_groupe]) if i_groupe < len(champs) else ""
        chemin = sans_objet(valeur(champs[i_anim])) if i_anim < len(champs) else ""
        cms = (vitesses.get(chemin) or {}).get("cms")
        if est_locomotion(groupe) and isinstance(cms, (int, float)) and math.isfinite(cms):
            champs[i_col] = str(int(math.floor(cms + 0.5)))
            remplies += 1
            utilisees.add(chemin)
        else:
            champs[i_col] = ""
    sortie = "\n".join(",".join(c) for c in lignes) + ("\n" if fin_ligne else "")
    with open(GESTES, "w", encoding="utf-8", newline="") as f:
        f.write(sortie)
    oubliees = sorted(c for c, m in vitesses.items() if m.get("cms") is not None and c not in utilisees)
    print(f"{GESTES} : colonne {COLONNE} {'ajoutée' if ajoutee else 'mise à jour'}, {remplies} lignes remplies sur "
          f"{len(lignes) - 1}" + (f" ; mesurées mais absentes du fichier : {', '.join(oubliees)}" if oubliees else ""))
    return 0


if __name__ == "__main__":
    sys.exit(main())
