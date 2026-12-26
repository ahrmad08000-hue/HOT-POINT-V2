"""TG5 : coût de l'herbe en volume (3440 x 1440, jeu seul). Trois pelouses, plusieurs réglages dans la même partie, et une photo de chacune.

  python -I -B Tools/graphismes/mesurer_herbe.py <nom du passage>      -> Saved/Claude/TG5/<nom>/
"""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "ville_neuve"))
import couts_image as banc
import photos_jeu
import plan


# (nom, allumée, rayon m, touffes par case) ; toujours un « sans » entre deux réglages : l'herbe est resemée
REGLAGES = (("38 m, 80", 1, 38, 80), ("sans", 0, 26, 80), ("26 m, 80", 1, 26, 80), ("sans", 0, 26, 60), ("26 m, 60", 1, 26, 60))


def main():
    dossier = Path(banc.lancer_unreal.RACINE) / "Saved" / "Claude" / "TG5" / sys.argv[1]
    dossier.mkdir(parents=True, exist_ok=False)
    banc.lancer_unreal.SORTIE = str(dossier)
    relief = plan.Plan().relief

    def sol(x, y, dessus):
        return x, y, relief.hauteur((x, y)) + dessus
    lieux = [("marina", sol(-735.0, 360.0, 1.7), sol(-745.0, 291.0, 0.8), 14, "SOLEIL"),
             ("campagne", sol(-150.0, 925.0, 1.7), sol(0.0, 875.0, 0.5), 18.5, "SOLEIL"),
             ("colline", sol(60.0, -470.0, 1.7), sol(-20.0, -440.0, 0.0), 11, "PLUIE")]
    trajet, plans = [], {}
    for nom, oeil, but, heure, meteo in lieux:
        _, tangage, lacet = photos_jeu.vise(oeil, but)
        trajet.append(f"{nom}={oeil[0]},{oeil[1]},{oeil[2] - 1.6},{lacet}")
        plans[nom] = (heure, meteo, tangage)
    banc.main(plans=plans, capture=dossier.as_posix(), trajet=";".join(trajet),
              coupes=[(t, [f"HotPoint.Ville.HerbeRayon {r}", f"HotPoint.Ville.HerbeParCase {n}", f"HotPoint.Ville.Herbe {v}"], []) for t, v, r, n in REGLAGES])


if __name__ == "__main__":
    main()
