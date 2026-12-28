"""TC4. Mesures de rendu en partie locale, trois séries par vue, 3440 x 1440."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "ville_neuve"))
import couts_image as bench
import photos_jeu
import plan

def main():
    dossier=Path(bench.lancer_unreal.RACINE)/"Saved/Claude/TC4/performance"
    dossier.mkdir(exist_ok=True,parents=True)
    bench.lancer_unreal.SORTIE=str(dossier)
    vues={v[0][:2]:v for v in photos_jeu.vues(plan.Plan())}
    parcours=[("70",13,"SOLEIL"), ("76",18.5,"SOLEIL"), ("48",13,"SOLEIL"), ("B0",16,"PLUIE")]
    positions=[]
    for nom,_,_ in parcours:
        _,(x,y,z),_,yaw=vues[nom]
        positions.append(f"{nom}={x},{y},{z-1.6},{yaw}")
    # Reprendre l'instrumentation du projet avec les deux centiles supplémentaires.
    cible='if images:\n'
    assert cible in bench.SCRIPT
    bench.SCRIPT=bench.SCRIPT.replace(cible,cible+'''                    for q in (50,95):
                        dire("%%s | p%%d | %%.2f ms" %% (nom, q, images[(q * len(images) - 1) // 100] * 1000))
''')
    bench.main(plans={n:(h,m,vues[n][2]) for n,h,m in parcours},
               diagnostic=["r.VolumetricFog","r.MaterialQualityLevel","r.DepthOfFieldQuality","r.AllowGlobalClipPlane","r.ScreenPercentage"],
               capture=dossier.as_posix(),trajet=";".join(positions),
               coupes=[("série "+str(i),[],[]) for i in range(1,4)])
    if "FINI" not in (dossier/"couts_image.txt").read_text(encoding="utf-8"):
        raise RuntimeError("Trajet incomplet")

if __name__=="__main__":
    main()
