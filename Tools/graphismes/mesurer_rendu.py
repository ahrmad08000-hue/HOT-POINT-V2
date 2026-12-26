"""TG4. Mesure les mêmes plans avec le rendu temporel normal, sans capture haute résolution."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "ville_neuve"))
import couts_image as bench
import photos_jeu
import plan

def main():
    if len(sys.argv) != 2 or not sys.argv[1].isalnum():
        raise SystemExit("Exemple : python -I -B Tools/graphismes/mesurer_rendu.py apres")
    dossier = Path(bench.lancer_unreal.RACINE) / "Saved" / "Claude" / "TG4" / sys.argv[1]
    dossier.mkdir(parents=True, exist_ok=False)
    bench.lancer_unreal.SORTIE = str(dossier)
    vues = {v[0][:2]: v for v in photos_jeu.vues(plan.Plan())}
    trajet = [('70',13,'SOLEIL'), ('76',18.5,'SOLEIL'), ('48',13,'SOLEIL'), ('B0',16,'PLUIE')]
    plans = []
    for nom, _, _ in trajet:
        _, (x, y, z), _, yaw = vues[nom]
        plans.append(f"{nom}={x},{y},{z-1.6},{yaw}")
    diagnostic = ('r.AntiAliasingMethod','r.MotionBlurQuality','r.VelocityOutputPass','r.MotionBlur.TargetFPS',
              'r.Lumen.Reflections.Allow','r.Lumen.Reflections.DownsampleFactor','r.Lumen.ScreenProbeGather.ShortRangeAO',
              'r.Lumen.ScreenProbeGather.ShortRangeAO.BentNormal','r.SkyLight.RealTimeReflectionCapture','r.ScreenPercentage',
              'r.VolumetricFog','r.BloomQuality','r.TSR.History.ScreenPercentage','r.Lumen.Reflections.ScreenTraces')
    bench.main(plans={n: (h, m, vues[n][2]) for n, h, m in trajet}, diagnostic=diagnostic,
               capture=dossier.as_posix(), trajet=';'.join(plans), coupes=[('rendu', [], [])])
    if 'FINI' not in (dossier / "couts_image.txt").read_text(encoding="utf-8"):
        raise RuntimeError("Trajet incomplet")


if __name__ == '__main__':
    main()
