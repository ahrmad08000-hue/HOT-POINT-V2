"""Coût en plan fixe dans L_VilleNeuve, hors écran et sans pas fixe. Réserver la file Unreal."""
import csv
import json
from pathlib import Path
import statistics
import struct
import subprocess
import sys
import time

ICI=Path(__file__).resolve().parent
ROOT=ICI.parents[1]
sys.path.insert(0,str(ICI))
import photos_da7 as da7

def depouiller(fichier):
    csv.field_size_limit(10**8)
    with fichier.open(encoding="utf-8-sig",errors="replace") as f:
        lignes=list(csv.reader(f))
    entete=next(l for l in reversed(lignes) if "FrameTime" in l)
    indices=[entete.index(c) for c in ("FrameTime","GPUTime")]
    temps=[]
    for ligne in lignes[1:]:
        try:
            frame,gpu=[float(ligne[i]) for i in indices]
        except (ValueError,IndexError):
            continue
        if frame>0:
            temps.append((frame,gpu))
    assert len(temps)>100
    frames,gpu=zip(*temps)
    lent=sorted(frames,reverse=True)[:max(1,round(len(frames)*.01))]
    return dict(csv=fichier.name,images=len(frames),duree_s=round(sum(frames)/1000,2),
                fps=round(1000/statistics.mean(frames),1),fps_1pct=round(1000/statistics.mean(lent),1),
                gpu_mediane_ms=round(statistics.median(gpu),2))


def main(lot):
    d=ROOT/"Saved/Claude/DA12"/lot
    d.mkdir(parents=True)
    _,x,y,z,t,l=next(da7.cadrages())
    pas=[["cmd",c] for c in ("HotPoint.MenusPack.Reglage QualiteGenerale 3","HotPoint.MenusPack.Reglage ModeTSR 0",
         "HotPoint.JoueurPack.Vue 1","r.VSync 0","r.GPUCsvStatsEnabled 1","DisableAllScreenMessages",
         "HotPoint.Heure 23","HotPoint.Meteo PLUIE 0")]
    pas.extend([["voler"],["aller",x,y,z,t,l],["attendre",8]])
    tailles=[(1920,1080),(2560,1440)]
    for w,h in tailles:
        pas.extend([["cmd",f"r.SetRes {w}x{h}w"],["attendre",5],["cmd","r.ScreenPercentage"],
                    ["cmd",f'Shot filename="{d.as_posix()}/{h}.png"'],["attendre",2],
                    ["cmd","t.MaxFPS 0"],["attendre",3],["cmd","csvprofile start"],["attendre",8],
                    ["cmd","csvprofile stop"],["attendre",2],["cmd","t.MaxFPS 40"],["attendre",2]])
    (d/"plan.json").write_text(json.dumps(pas))
    debut=time.time()
    subprocess.run([sys.executable,"-I","-B",ICI.parent/"joueur/seance_photos.py",d/"plan.json","DA12_"+lot],check=True)
    fichiers=sorted((f for f in (ROOT/"Saved/Profiling/CSV").glob("*.csv") if f.stat().st_mtime>debut),
                    key=lambda f:f.stat().st_mtime)
    assert len(fichiers)==2,fichiers
    bilan={}
    for (w,h),f in zip(tailles,fichiers):
        image=d/f"{h}00000.png"
        dimensions=struct.unpack(">II",image.read_bytes()[16:24])
        assert dimensions==(w,h),dimensions
        bilan[str(h)]=depouiller(f)
    print(bilan)
    (d/"bilan.json").write_text(json.dumps(bilan,indent=2))


if __name__=="__main__":
    main(sys.argv[1])
