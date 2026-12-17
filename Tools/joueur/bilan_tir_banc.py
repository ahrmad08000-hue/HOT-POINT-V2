"""Bilan du banc de tir (Tools/joueur/controle_tir_banc.py) : lit journal_seul.log d'un dossier de Saved/Claude/TJ1.
Usage : python -I -B Tools/joueur/bilan_tir_banc.py Saved/Claude/TJ1/<dossier>
Donne : durée et champ de la visée, montée du recul pendant la rafale, part qui revient seule, coup visible de l'image,
marques de touche reçues du serveur (et mises à terre).
"""
import re
import sys
from pathlib import Path


def angle(a):
    a = float(a)
    return a - 360.0 if a > 180.0 else a


def main(dossier):
    journal = Path(dossier) / "journal_seul.log"
    lignes = journal.read_text(encoding="utf-8", errors="replace").splitlines()
    mesures = []
    marques = 0
    a_terre = 0
    motif = re.compile(r"TIRBANC (\w+) t=([\d.]+) pitch=([-\d.]+) yaw=([-\d.]+) fov=([\d.]+) balles=(\d+) visee=(\w+)"
                       r"(?: image=([-\d.]+) roulis=([-\d.]+))?")
    for l in lignes:
        m = motif.search(l)
        if m:
            mesures.append({"etape": m.group(1), "t": float(m.group(2)), "pitch": angle(m.group(3)), "fov": float(m.group(5)),
                            "balles": int(m.group(6)), "image": angle(m.group(8)) if m.group(8) else None,
                            "roulis": float(m.group(9)) if m.group(9) else None})
        if "TJ1 MARQUE de touche recue du serveur" in l:
            marques += 1
            a_terre += "A TERRE" in l
    visee = [x for x in mesures if x["etape"] == "VISEE"]
    rafale = [x for x in mesures if x["etape"] == "RAFALE"]
    retour = [x for x in mesures if x["etape"] == "RETOUR"]
    if not visee or not rafale or not retour:
        print("BILAN INCOMPLET : mesures manquantes")
        return 1
    debut, fin_fov = visee[0], visee[-1]["fov"]
    arrivee = next((x["t"] for x in visee if abs(x["fov"] - fin_fov) < 0.05), visee[-1]["t"])
    print("visee : champ %.1f -> %.1f deg (grossissement x%.2f), atteint en %.0f ms" % (
        debut["fov"], fin_fov, __import__("math").tan(__import__("math").radians(debut["fov"] / 2)) /
        __import__("math").tan(__import__("math").radians(fin_fov / 2)), (arrivee - debut["t"]) * 1000))
    depart = rafale[0]["pitch"]
    haut = max(x["pitch"] for x in rafale + retour)
    creux = 0.0
    plus_haut = depart
    for x in rafale:
        plus_haut = max(plus_haut, x["pitch"])
        creux = max(creux, plus_haut - x["pitch"])
    balles = rafale[0]["balles"] - min(x["balles"] for x in rafale + retour)
    reste = retour[-1]["pitch"] - depart
    print("rafale : %d balles, montee %.2f deg, plus grand recul en arriere pendant la rafale %.2f deg" % (balles, haut - depart, creux))
    print("retour : reste %.2f deg sur %.2f, soit %.0f %% revenu seul" % (reste, haut - depart, 100 * (1 - reste / max(haut - depart, 1e-6))))
    coups = [x["image"] - x["pitch"] for x in rafale if x["image"] is not None]
    if coups:
        print("image : coup visible au plus %.2f deg, roulis au plus %.2f deg ; a la fin du retour %.3f deg" % (
            max(coups), max(abs(x["roulis"]) for x in rafale), retour[-1]["image"] - retour[-1]["pitch"]))
    print("marques de touche du serveur : %d, dont %d mises a terre" % (marques, a_terre))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1]))
