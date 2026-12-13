"""Gestes des joueurs autour des voitures (fiche TC1 E21, S2, 12/11) : écrit Data/GestesVoiture.csv d'après la mesure de nos copies
reciblées (Saved/Claude/S2/gestes/mesures.json, Tools/voitures_3d/unreal/mesurer_gestes.py).

    python -I -B Tools/voitures_3d/gestes_csv.py

Règles (décisions S2, fiche E21) :
  - monter : toute l'entrée, accélérée pour durer environ DUREE_MONTER s, jouée par la doublure ; le bassin du début et de la fin sert à
    la poser (le bassin de la fin tombe sur le siège) ;
  - descendre, être sorti : la fin de la sortie, depuis l'instant où le bassin est revenu à DEBOUT_PART de sa hauteur debout (le
    personnage est déjà dehors, à sa place de sortie) ; être sorti va plus vite ;
  - forcer, ouvrir de force : en boucle, à la cadence d'origine.
"""
import csv
import io
import json
import os

ICI = os.path.dirname(os.path.abspath(__file__))
RACINE = os.path.abspath(os.path.join(ICI, "..", ".."))
MESURES = os.path.join(RACINE, "Saved", "Claude", "S2", "gestes", "mesures.json")
SORTIE = os.path.join(RACINE, "Data", "GestesVoiture.csv")
DOSSIER = "/Game/Animations/Reciblees/CIA"

DUREE_MONTER = 1.1      # s, l'entrée vue par les autres (le joueur a déjà le volant)
DEBOUT_PART = 0.85      # part de la hauteur du bassin debout à partir de laquelle la sortie est jouée
CADENCE_DESCENDRE = 1.2
CADENCE_ETRE_SORTI = 1.8

GESTES = [
    # nom, animation, rôle
    ("MONTER", "CIA_Car_Enter_Driver", "monter"),
    ("MONTER_DROITE", "CIA_Car_Enter_Passenger_Right_Door", "monter"),
    ("DESCENDRE", "CIA_Car_Exit_Driver", "descendre"),
    ("DESCENDRE_DROITE", "CIA_Car_Exit_Passenger_Right_Door", "descendre"),
    ("FORCER", "CIA_Car_Steal", "boucle"),
    ("OUVRIR_DE_FORCE", "CIA_Car_Try_Open_Left", "boucle"),
    ("OUVRIR_DE_FORCE_DROITE", "CIA_Car_Try_Open_Right", "boucle"),
    ("ETRE_SORTI", "CIA_Car_Exit_Driver", "etre_sorti"),
    ("ETRE_SORTI_DROITE", "CIA_Car_Exit_Passenger_Right_Door", "etre_sorti"),
]
EXPLICATIONS = {
    "monter": "doublure à la portière du conducteur, accélérée ; le joueur a déjà le volant",
    "descendre": "la fin de la sortie (déjà dehors, à la place de sortie) : se redresser, fermer la portière",
    "boucle": "en boucle tant que E est maintenu contre la portière",
    "etre_sorti": "la fin de la sortie, plus vite : sorti de force par un adversaire",
}


def debut_debout(m):
    """L'instant (s) où, après le point le plus bas (assis), le bassin remonte à DEBOUT_PART de sa hauteur debout."""
    b = m["trajets"]["pelvis"]
    n = len(b)
    d = m["duree_s"]
    debout = m["debout"]["pelvis"][2]
    bas = min(range(n), key=lambda k: b[k][2])
    for k in range(bas, n):
        if b[k][2] >= DEBOUT_PART * debout:
            return round(d * k / (n - 1), 2)
    return round(d * 0.6, 2)


def main():
    mesures = json.load(open(MESURES, encoding="utf-8"))["animations"]
    lignes = []
    for nom, anim, role in GESTES:
        if anim not in mesures:
            print(f"absente : {anim} ({nom}) : ligne non écrite")
            continue
        m = mesures[anim]
        d = m["duree_s"]
        b = m["trajets"]["pelvis"]
        cadence, debut, boucle, doublure = 1.0, 0.0, 0, 0
        if role == "monter":
            cadence, doublure = round(min(2.5, max(1.0, d / DUREE_MONTER)), 2), 1
        elif role == "descendre":
            cadence, debut = CADENCE_DESCENDRE, debut_debout(m)
        elif role == "etre_sorti":
            cadence, debut = CADENCE_ETRE_SORTI, debut_debout(m)
        else:
            boucle = 1
        lignes.append([nom, f"{DOSSIER}/{anim}.{anim}", cadence, debut, 0, boucle, 0.15, doublure,
                       *b[0][:3], *b[-1][:3], f"{EXPLICATIONS[role]} ; {anim} ({d} s, mouvement racine {m['mouvement_racine']})"])
        print(f"{nom:24} {anim:38} {d:5.2f} s  cadence {cadence}  début {debut}  bassin {b[0][:3]} -> {b[-1][:3]}")
    tampon = io.StringIO()
    w = csv.writer(tampon, lineterminator="\n")
    w.writerow(["Name", "animation", "cadence", "debut_s", "fin_s", "boucle", "fondu_s", "doublure", "bassin_debut_x", "bassin_debut_y",
                "bassin_debut_z", "bassin_fin_x", "bassin_fin_y", "bassin_fin_z", "explication"])
    w.writerows(lignes)
    open(SORTIE, "w", encoding="utf-8", newline="").write(tampon.getvalue())
    print(f"{len(lignes)} gestes -> {SORTIE}")


if __name__ == "__main__":
    main()
