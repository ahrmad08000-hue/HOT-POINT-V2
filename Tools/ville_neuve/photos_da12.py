"""Photos comparables de la carte en jeu. Réserver la file Unreal avant lancement."""
import json
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import photos_da7 as da7
import verifier_da7

J, F = da7.J, da7.F


def parcours():
    points = {n: (*p,t,l) for n,p,t,l in J.vues(J.P.Plan())}
    points.update({n: pose for n,*pose in da7.cadrages()})
    for nom, depart, arrivee in [
        ("comptoir", (-.5, .7), (.1, 7.)), ("service", (.15, 3.65), F.VENDEUR),
        ("etal", (-2.6,-3.9), (-2.8,0.))]:
        a, b = [F.monde(*F.salle(*p)) for p in (depart, arrivee)]
        points[nom] = (*a, F.Z+1.66, -17 if nom=="etal" else -5, J.vise((*a,0),(*b,0))[2])
    marche = ["96_halles_marche_pignon","82_marche_dedans","94_halles_carrefour","91_halles_avenue"]
    ville = ["95_halles_dessus","C1_place_centre_ouest","G0_gare_face","76_ruelle_vieille_ville","77_rue_du_port","47_port"]
    boutique = ["rue_10m","salle","service","comptoir","etal"]
    for phase,h,ciel,vues in [
        ("soir",18.5,"SOLEIL",boutique+["rue_02m","rue_20m"]),
        ("jour",14,"SOLEIL",ville+marche+["salle"]),
        ("pluie",16,"PLUIE",marche),
        ("nuit",23,"SOLEIL",marche+["rue_10m","salle"]),
        ("averse",23,"PLUIE",marche+["rue_10m","salle"]),
        ("brume",10,"BROUILLARD",marche[:1]),
        ("orage",17,"ORAGE",marche[:1]),
        ("couchant",20,"SOLEIL",marche[:1])]:
        for n in vues:
            yield (phase+"_"+n, *points[n], [f"HotPoint.Heure {h}", f"HotPoint.Meteo {ciel} 0",
                   "HotPoint.MenusPack.Reglage QualiteGenerale 3","HotPoint.MenusPack.Reglage ModeTSR 0"])


if __name__ == "__main__":
    if J.lancer_unreal.unreal_tourne():
        raise SystemExit("Unreal déjà ouvert")
    dossier = Path(J.RACINE) / "Saved/Claude/DA12" / sys.argv[1]
    vues = list(parcours())
    if "--bas" in sys.argv:
        vues = [(nom.replace("_","_q0_",1),*pose,[c.replace("QualiteGenerale 3","QualiteGenerale 0") for c in cmds])
                for nom,*pose,cmds in vues if nom in {"soir_service","nuit_rue_10m","averse_rue_10m","averse_82_marche_dedans"}]
    dossier.mkdir(parents=True)
    (dossier/"parcours.json").write_text(json.dumps(vues,indent=2))
    script = J.SCRIPT % dict(vues=vues, dossier=dossier.as_posix(), heure=18.5, meteo="SOLEIL", depart=15, pose=3.5)
    script = script.replace("        cmd(monde, 'HighResShot 1920x1080", """        cam = pc.player_camera_manager
        unreal.log_warning(f'DA12 {nom} camera={cam.get_camera_location()} rotation={cam.get_camera_rotation()} fov={cam.get_fov_angle()}')
        for cle in """ + repr(da7.VARIABLES) + """:
            cmd(monde, cle)
        cmd(monde, 'Shot""").replace('"poser", 3.0', '"poser", 0.6')
    compile(script, "visite.py", "exec")
    da7.lancer(script,dossier)
    for nom,*_ in vues:
        assert len(list(dossier.glob(nom+"*.png"))) == 1, nom
    print(len(vues), "captures")
    verifier_da7.controle(dossier.name, dossier.parent, "DA12")
