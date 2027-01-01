"""DA11 : fabrique les séances de photos qui comparent les réglages de lumière (ombres virtuelles, lancer de rayons, MegaLights).

  python -I -B Tools/graphismes/essai_rendu/seances.py <dossier>      écrit rendu_A.json, rendu_chauffe.json, rendu_RT.json

Ensuite, Unreal fermé (les réglages de lancement ne touchent pas au projet) :
  HP_SEANCE_CVARS="r.Shadow.Virtual.Enable=0,HotPoint.Lumiere.ApresPluie=0"  HP_SEANCE_ARGS="-ini:Engine:[/Script/Engine.RendererSettings]:r.RayTracing=True"
  python -I -B Tools/joueur/seance_photos.py <dossier>/rendu_chauffe.json DA11_chauffe     (1er lancement : prépare les calculs, HP_SEANCE_DELAI=2400)
  python -I -B Tools/joueur/seance_photos.py <dossier>/rendu_RT.json DA11_RT               (photos et mesures des 4 versions)
rendu_A.json (réglages d'aujourd'hui) se joue sans HP_SEANCE_ARGS. Temps d'image : lire_csv.py.
"""
import json
import os
import sys

ICI = os.path.dirname(os.path.abspath(__file__)).replace("\\", "/")
LIEUX = [("halles", 14, -141.7, 20.1, 2.2, 0, 173.4), ("centre", 14, -329.9, -613.6, 2.2, 2, -104.0),
         ("ruelle", 14, -24.8, -209.4, 2.2, 2, 87.8), ("commissariat", 14, -153.5, 361.0, 2.0, -3, 130.0),
         ("nuit_halles", 22, -141.7, 20.1, 2.2, 2, 173.4), ("nuit_centre", 22, -329.9, -613.6, 2.2, 2, -104.0)]
# version : (ombres virtuelles, lancer de rayons, MegaLights)
VERSIONS = {"A": (0, 0, 0), "B": (1, 0, 0), "C": (0, 1, 0), "D": (1, 1, 1)}


def reglages(v):
    ombres, rayons, mega = VERSIONS[v]
    return [["cmd", "r.Shadow.Virtual.Enable %d" % ombres], ["cmd", "r.Lumen.HardwareRayTracing %d" % rayons],
            ["cmd", "r.MegaLights.EnableForProject %d" % mega], ["cmd", "py %s/ombres_lampes.py %d" % (ICI, mega)]]


def mesure():
    return [["cmd", "t.MaxFPS 0"], ["attendre", 2], ["cmd", "csvprofile start"], ["attendre", 6],
            ["cmd", "csvprofile stop"], ["attendre", 3], ["cmd", "t.MaxFPS 40"]]


def seance(versions, mesurer=("halles", "nuit_centre")):
    pas = [["cmd", "t.MaxFPS 30"], ["cmd", "r.VSync 0"], ["cmd", "HotPoint.Meteo SOLEIL"],
           ["cmd", "HotPoint.JoueurPack.Vue 1"], ["attendre", 8], ["voler"]]
    for nom, heure, x, y, z, tangage, lacet in LIEUX:
        pas += [["cmd", "HotPoint.Heure %d" % heure], ["aller", x, y, z, tangage, lacet], ["attendre", 10]]
        for v in versions:
            if len(versions) > 1:
                pas += reglages(v)
            pas += [["attendre", 6]]
            if nom in mesurer:
                pas += mesure()
            pas += [["photo", "%s_%s" % (nom, v)], ["attendre", 2]]
    return pas


def chauffe():
    pas = [["cmd", "t.MaxFPS 30"], ["attendre", 10], ["voler"]]
    for _, _, x, y, z, tangage, lacet in LIEUX:
        pas += [["aller", x, y, z, tangage, lacet], ["attendre", 20]]
    return pas + reglages("D") + [["attendre", 60], ["aller", -141.7, 20.1, 2.2, 0, 173.4], ["attendre", 420],
                                  ["photo", "chaud"], ["attendre", 2]]


if __name__ == "__main__":
    dossier = sys.argv[1]
    os.makedirs(dossier, exist_ok=True)
    for nom, pas in (("rendu_A", seance(["A"])), ("rendu_chauffe", chauffe()), ("rendu_RT", seance(["A", "B", "C", "D"]))):
        with open(os.path.join(dossier, nom + ".json"), "w", encoding="utf-8") as f:
            json.dump(pas, f)
    print("ok")
