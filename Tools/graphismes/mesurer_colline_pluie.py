"""27/12 : ce qui coûte sur la colline sous la pluie (3440 x 1440, jeu seul), comparée au même endroit au soleil.

  python -I -B Tools/graphismes/mesurer_colline_pluie.py <nom du passage> [ombres]      -> Saved/Claude/TG6/<nom>/
"""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "ville_neuve"))
import couts_image as banc
import photos_jeu
import plan

COUPES = [("tel quel", [], []),
          ("sans particules (gouttes)", ["ShowFlag.Niagara 0", "ShowFlag.Particles 0"], ["ShowFlag.Niagara 2", "ShowFlag.Particles 2"]),
          ("sans reflets", ["r.ReflectionMethod 0"], ["r.ReflectionMethod 1"]),
          ("sans lumière indirecte", ["r.DynamicGlobalIlluminationMethod 0"], ["r.DynamicGlobalIlluminationMethod 1"]),
          ("sans ombres", ["ShowFlag.DynamicShadows 0"], ["ShowFlag.DynamicShadows 2"]),
          ("sans brume volumique", ["r.VolumetricFog 0"], ["r.VolumetricFog 1"]),
          ("sans arbres ni objets répétés", ["ShowFlag.InstancedStaticMeshes 0"], ["ShowFlag.InstancedStaticMeshes 2"]),
          ("sans transparence", ["ShowFlag.Translucency 0"], ["ShowFlag.Translucency 2"]),
          ("tel quel (fin)", [], [])]

OMBRES = [("tel quel", [], []),
          ("sans ombres de contact", ["HotPoint.Lumiere.Contact 0"], ["HotPoint.Lumiere.Contact 35"]),
          ("3 cascades", ["r.Shadow.CSM.MaxCascades 3"], ["r.Shadow.CSM.MaxCascades 10"]),
          ("2 cascades", ["r.Shadow.CSM.MaxCascades 2"], ["r.Shadow.CSM.MaxCascades 10"]),
          ("cascades 1024", ["r.Shadow.MaxCSMResolution 1024"], ["r.Shadow.MaxCSMResolution 2048"]),
          ("distance 60 %", ["r.Shadow.DistanceScale 0.6"], ["r.Shadow.DistanceScale 1"]),
          ("petits objets sans ombre (0,03)", ["r.Shadow.RadiusThreshold 0.03"], ["r.Shadow.RadiusThreshold 0.01"]),
          ("sans champs de distance", ["r.DistanceFieldShadowing 0"], ["r.DistanceFieldShadowing 1"]),
          ("sans filtre", ["r.ShadowQuality 2"], ["r.ShadowQuality 5"]),
          ("tel quel (fin)", [], [])]


def main():
    dossier = Path(banc.lancer_unreal.RACINE) / "Saved" / "Claude" / "TG6" / sys.argv[1]
    dossier.mkdir(parents=True, exist_ok=False)
    banc.lancer_unreal.SORTIE = str(dossier)
    relief = plan.Plan().relief
    oeil, but = (60.0, -470.0, relief.hauteur((60.0, -470.0)) + 1.7), (-20.0, -440.0, relief.hauteur((-20.0, -440.0)))
    _, tangage, lacet = photos_jeu.vise(oeil, but)
    trajet, plans = [], {}
    ombres = len(sys.argv) > 2        # un deuxième mot : le détail des ombres, sous la pluie seulement
    for nom, meteo in (("pluie", "PLUIE"), ("soleil", "SOLEIL"))[:1 if ombres else 2]:
        trajet.append(f"{nom}={oeil[0]},{oeil[1]},{oeil[2] - 1.6},{lacet}")
        plans[nom] = (11, meteo, tangage)
    banc.main(plans=plans, capture=dossier.as_posix(), trajet=";".join(trajet), coupes=OMBRES if ombres else COUPES)


if __name__ == "__main__":
    main()
