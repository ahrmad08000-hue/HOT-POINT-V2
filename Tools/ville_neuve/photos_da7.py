"""UE 5.9, Ville-Neuve et Fournil. python -I Tools/ville_neuve/photos_da7.py avant [--niveaux]"""
import argparse
import json
import math
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).parent))
import fournil as F
import photos_jeu as J
import subprocess
import tempfile


def lancer(script, dossier):
    with tempfile.TemporaryDirectory(prefix="da7_") as tmp:
        chemin = Path(tmp) / "visite.py"
        chemin.write_text(script, encoding="utf-8")
        subprocess.run([str(Path(J.lancer_unreal.MOTEUR) / "UnrealEditor.exe"), str(Path(J.RACINE) / "HotPoint.uproject"),
                        "/Game/VilleNeuve/L_VilleNeuve?game=/Script/HotPoint.HotPointJeuGameMode",
                        "-game", "-ProfilPersonnage=essai_visuel", "-windowed", "-RenderOffScreen", "-ResX=3440",
                        "-ResY=1440", "-nosplash", "-NoSound", "-unattended", "-asyncstaticmeshcompilation=0",
                        f"-GameUserSettingsINI={dossier}/Photo.ini",
                        "-NoLoadingScreen",
                        "-ExecCmds=HotPoint.Personnage.Ecran 0,DisableAllScreenMessages,t.MaxFPS 40,r.VSync 0,"
                        f"py {chemin}",
                        f"-abslog={dossier}/visite.log"], check=True, timeout=600)

METEOS = [('jour', 14, 'SOLEIL'), ('soir', 18.5, 'SOLEIL'), ('nuit', 23, 'SOLEIL'),
          ('pluie', 16, 'PLUIE'), ('nuit_pluie', 23, 'PLUIE')]
VARIABLES = ('sg.GlobalIlluminationQuality', 'sg.ReflectionQuality', 'r.Lumen.DiffuseIndirect.Allow',
             'r.Lumen.Reflections.Allow', 'r.Lumen.FinalGatherMethod', 'r.SSR.Quality',
             'r.Shadow.Virtual.Enable', 'r.Lumen.TraceMeshSDFs', 'r.PSOPrecaching',
             'r.ScreenPercentage', 'r.AntiAliasingMethod', 'sg.ShadowQuality', 'sg.TextureQuality',
             'r.ShadowQuality', 'r.ViewDistanceScale', 'r.LightMaxDrawDistanceScale',
             'foliage.DensityScale', 'grass.DensityScale', 'r.Streaming.PoolSize')


def cadrages():
    x, y = F.PAN
    longueur = math.hypot(x, y)
    for d in (10, 2, 20):
        pos = F.monde(x/2-y*d/longueur, y/2+x*d/longueur)
        yield f'rue_{d:02}m', *pos, F.Z+1.66, 8, J.vise(pos+(0,), F.monde(x/2,y/2)+(0,))[2]-6
    yield 'salle', *F.monde(-1.7, 2.0), F.Z+1.66, -2, J.vise(F.monde(-1.7,2)+(0,),F.monde(4,8)+(0,))[2]


def liste(niveaux):
    for i in (range(4) if niveaux else [None]):
        for nom, h, meteo in METEOS:
            qualite = [] if i is None else [f'HotPoint.MenusPack.Reglage QualiteGenerale {i}',
                                             'HotPoint.MenusPack.Reglage ModeTSR 0']
            for vue, *pose in cadrages():
                if niveaux and vue not in ('rue_10m','salle'):
                    continue
                prefixe = nom if i is None else f'{nom}_q{i}'
                yield (f'{prefixe}_{vue}', *pose, [f'HotPoint.Heure {h}', f'HotPoint.Meteo {meteo} 0', *qualite])


def parcours_ville():
    points = {n: (*p,t,l) for n,p,t,l in J.vues(J.P.Plan())}
    points['mer'] = (-787., 12., 46., -28., 103.)
    points['plage'] = (-756., -15., 3.2, -6., 138.)
    for temps, heure, meteo, niveaux, vues in (
        ('jour', 14, 'SOLEIL', (3,), ['mer','plage','48_marina','62_montagnes']),
        ('soir', 18.5, 'SOLEIL', (3,), ['42_fleuve_ponts','40_colline','G0_gare_face']),
        ('pluie', 16, 'PLUIE', (3,), ['70_boulevard']),
        ('nuit_pluie', 23, 'PLUIE', (0,3), ['70_boulevard','76_ruelle_vieille_ville','77_rue_du_port','A1_cat_parvis','32_banque']),
        ('nuit', 23, 'SOLEIL', (0,3), ['C1_place_centre_ouest','A2_cat_nef'])):
        for q in niveaux:
            for vue in vues:
                yield (f'{temps}_q{q}_{vue}', *points[vue], [f'HotPoint.Heure {heure}', f'HotPoint.Meteo {meteo} 0',
                    f'HotPoint.MenusPack.Reglage QualiteGenerale {q}', 'HotPoint.MenusPack.Reglage ModeTSR 0'])
    yield from silhouettes((0,3))


def silhouettes(niveaux):
    # Axe du boulevard du parcours DA4. Paire témoin et silhouette, à cadrage identique.
    for n in niveaux:
        for sujet in ('vide', 'joueur'):
            yield (f'visibilite_q{n}_{sujet}', -133.8, 3.3, 1.66, -.73, 101.,
                   ['HotPoint.Heure 23', 'HotPoint.Meteo PLUIE 0',
                    f'HotPoint.MenusPack.Reglage QualiteGenerale {n}', 'HotPoint.MenusPack.Reglage ModeTSR 0'])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('lot')
    parser.add_argument('--niveaux',action='store_true')
    parser.add_argument('--etape', action='store_true', help="Contrôle rapide de la façade et de la salle en soirée")
    parser.add_argument('--etalon', action='store_true', help="Reprendre les distances et contrôler le niveau Bas")
    parser.add_argument('--bas', action='store_true', help="Contrôle du profil sans Lumen puis du joueur à 60 m sous la pluie aux quatre niveaux")
    parser.add_argument('--ensemble', action='store_true', help="Fournil DA5 et DA7 réunis, même appareil et trois distances")
    parser.add_argument('--controle', action='store_true', help="Socles, éclairage des lettres et essayages locaux")
    parser.add_argument('--finitions', action='store_true', help="Sol, étals et lumière, quatre qualités du témoin")
    parser.add_argument('--clients', action='store_true', help="Attendre un client naturel hors champ avant de voir la salle")
    parser.add_argument('--service', action='store_true', help="Vendeur et présentoirs sans substitution de personnage")
    parser.add_argument('--silhouettes', action='store_true', help="Joueur à 60 m sous la pluie aux quatre niveaux")
    parser.add_argument('--ville', action='store_true', help="Ville, côte et visibilité nocturne à 60 m")
    args = parser.parse_args()
    sortie = Path(J.RACINE) / 'Saved/Claude/DA7' / args.lot
    sortie.mkdir(parents=True)
    vues = list(liste(args.niveaux))
    if args.bas:
        vues = [v for v in liste(True) if '_q0_' in v[0]]
        vues.extend(silhouettes(range(4)))
    if args.silhouettes:
        vues = list(silhouettes(range(4)))
    if args.ville:
        vues = list(parcours_ville())
    if args.etalon:
        vues = [v for v in liste(True) if '_q0_' in v[0]] + [
            (*v[:-1], [*v[-1], 'HotPoint.MenusPack.Reglage QualiteGenerale 3', 'HotPoint.MenusPack.Reglage ModeTSR 0'])
            for v in liste(False)]
    if args.ensemble:
        vues = []
        for n in (3, 0, 1, 2):
            for nom, h, meteo in METEOS:
                commandes = [f'HotPoint.Heure {h}', f'HotPoint.Meteo {meteo} 0',
                             f'HotPoint.MenusPack.Reglage QualiteGenerale {n}', 'HotPoint.MenusPack.Reglage ModeTSR 0']
                for vue, *pose in cadrages():
                    if n != 3 and vue not in ('rue_10m', 'salle'):
                        continue
                    vues.append((f'{nom}_q{n}_{vue}', *pose, commandes))
                if n == 3:
                    # Axe du comptoir courbe, côté porte d'angle, à hauteur des yeux.
                    oeil = F.monde(*F.salle(-.5, .7))
                    but = F.monde(*F.salle(.1, 7.))
                    vues.append((f'{nom}_q3_comptoir', *oeil, F.Z+1.66, -4, J.vise(oeil+(0,), but+(0,))[2], commandes))
    if args.finitions:
        vues = [v for v in liste(True) if v[0].startswith(('soir_','nuit_pluie_'))]
        for n in (0,3):
            oeil = F.monde(*F.salle(-2.6,-3.9))
            but = F.monde(*F.salle(-2.8,0.0))
            vues.append((f'jour_q{n}_etal', *oeil, F.Z+1.66, -17, J.vise(oeil+(0,), but+(0,))[2],
                         ['HotPoint.Heure 14', 'HotPoint.Meteo SOLEIL 0', f'HotPoint.MenusPack.Reglage QualiteGenerale {n}', 'HotPoint.MenusPack.Reglage ModeTSR 0']))
    if args.controle:
        vues = [v for v in liste(True) if '_rue_10m' in v[0] and (v[0].startswith('nuit') or v[0]=='soir_q3_rue_10m')]
        for v in liste(False):
            if v[0].startswith('nuit') and v[0].endswith(('02m','20m')):
                vues.append((v[0].replace('_rue_', '_q3_rue_'), *v[1:-1],
                             [*v[-1], 'HotPoint.MenusPack.Reglage QualiteGenerale 3', 'HotPoint.MenusPack.Reglage ModeTSR 0']))
        oeil = F.monde(*F.salle(.15, 3.65))
        but = F.monde(*F.salle(*F.VENDEUR))
        for modele in ('12', '14', '11', '17'):
            vues.append((f'essai_q3_{modele}', *oeil, F.Z+1.66, -6, J.vise(oeil+(0,), but+(0,))[2],
                         ['HotPoint.Heure 18.5', 'HotPoint.Meteo SOLEIL 0', 'HotPoint.MenusPack.Reglage QualiteGenerale 3', 'HotPoint.MenusPack.Reglage ModeTSR 0']))
    if args.service:
        vues = [v for v in liste(True) if v[0] in ('soir_q3_salle','soir_q0_salle')]
        for n in (3, 0):
            commandes = [f'HotPoint.Heure 18.5', 'HotPoint.Meteo SOLEIL 0',
                         f'HotPoint.MenusPack.Reglage QualiteGenerale {n}', 'HotPoint.MenusPack.Reglage ModeTSR 0']
            oeil = F.monde(*F.salle(.15, 3.65))
            but = F.monde(*F.salle(*F.VENDEUR))
            vues.append((f'soir_q{n}_vendeur', *oeil, F.Z+1.66, -6, J.vise(oeil+(0,), but+(0,))[2], commandes))
            oeil = F.monde(*F.salle(-.5, .7))
            cible = F.monde(*F.salle(.1, 7.))
            vues.append((f'soir_q{n}_comptoir', *oeil, F.Z+1.66, -4, J.vise(oeil+(0,), cible+(0,))[2], commandes))
    if args.clients:
        vues = [v for v in liste(True) if v[0] in ('jour_q3_salle', 'jour_q0_salle')]
        vues.reverse()
        oeil = F.monde(*F.salle(1.0, 3.4))
        sujet = F.monde(*F.salle(-1.6, 5.1))
        vues.insert(1, ('jour_q3_service', *oeil, F.Z+1.66, -8, J.vise(oeil+(0,), sujet+(0,))[2], vues[0][-1]))
        vues.append(next(v for v in liste(True) if v[0] == 'jour_q3_rue_10m'))
        places = [F.monde(*F.salle(*p)) for p in F.CLIENTS]
    if args.etape:
        vues = [v for v in vues if v[0] in ('soir_salle', 'soir_rue_10m')]
    (sortie / 'parcours.json').write_text(json.dumps(vues, indent=2))
    script = J.SCRIPT
    assert 'YEUX_CM = 68.0' in script
    script = script % dict(vues=vues, dossier=sortie.as_posix(), heure=14, meteo='SOLEIL', depart=14, pose=2.65 if args.ensemble else 3.5)
    script = script.replace("        cmd(monde, 'HighResShot 1920x1080", """        cam = pc.player_camera_manager
        unreal.log_warning(f'DA7 {nom} camera={cam.get_camera_location()} rotation={cam.get_camera_rotation()} fov={cam.get_fov_angle()}')
        for cle in """ + repr(VARIABLES) + """:
            cmd(monde, cle)
        cmd(monde, 'Shot""").replace('"poser", 3.0', '"poser", 0.45')
    if args.clients:
        # Le jeu conserve ses délais, ses contrôles de visibilité et le choix des silhouettes.
        script = script.replace('        etat["pas"], etat["attente"] = "poser", 0.45', '''
        pion.set_actor_location(unreal.Vector(-13380,330,115), False, True)
        pc.set_control_rotation(unreal.Rotator(yaw=0, pitch=0, roll=0))
        etat["pas"], etat["attente"] = "clients", 1.0
        etat["debut"] = unreal.GameplayStatics.get_time_seconds(monde)
        return
    places = ''' + repr(places) + '''
    def au_comptoir():
        proches = []
        for a in unreal.GameplayStatics.get_all_actors_of_class(monde, unreal.Character):
            if a.get_class().get_name() != 'HotPointCivil':
                continue
            p = a.get_actor_location()
            ecart = min(((p.x-100*x)**2 + (p.y-100*y)**2)**.5 for x,y in places)
            if ecart < 70 and abs(p.z-108)<55:
                proches.append((a.get_name(), round(ecart,1)))
        return proches
    if etat["pas"] == "clients":
        temps = unreal.GameplayStatics.get_time_seconds(monde)-etat["debut"]
        civils = au_comptoir()
        if not civils and temps < 100:
            etat["attente"] = .5
            return
        unreal.log_warning(f'DA7 attente clients {temps:.2f} s {civils}')
        if not civils:
            unreal.log_error("DA7 aucun civil au comptoir en 100 s")
            fin(monde)
            return
        etat["pas"], etat["attente"] = "poser", .1''', 1)
        assert 'def au_comptoir()' in script
        script = script.replace("        cam = pc.player_camera_manager", """        unreal.log_warning(f'DA7 présence {nom} {au_comptoir()}')
        cam = pc.player_camera_manager""")
    if args.bas or args.ville or args.silhouettes:
        script = script.replace("        pc.set_view_target_with_blend(camera)", """        pc.set_view_target_with_blend(camera)
        if nom.startswith('visibilite_'):
            import math
            angle = math.radians(lacet)
            position = unreal.Vector(x*100 + 6000*math.cos(angle), y*100 + 6000*math.sin(angle), 98.)
            pion.set_actor_location(position, False, True)
            pion.set_actor_hidden_in_game(nom.endswith('_vide'))""")
        script = script.replace("        cam = pc.player_camera_manager", """        cam = pc.player_camera_manager
        if nom.startswith('visibilite_'):
            p = pion.get_actor_location()
            ecart = ((p.x-x*100)**2 + (p.y-y*100)**2)**.5
            unreal.log_warning(f'DA7 cible {nom} distance_cm={ecart} pion={p} modele={pion.get_name()}')
            if abs(ecart-6000)>5:
                raise RuntimeError('Silhouette déplacée ' + nom)""")
    if args.service:
        script = script.replace("        cam = pc.player_camera_manager", """        bx, by = """ + repr(but) + """
        def distance_employe(a):
            p = a.get_actor_location()
            return ((p.x-bx*100)**2 + (p.y-by*100)**2)**.5
        employes = [a for a in unreal.GameplayStatics.get_all_actors_of_class(monde, unreal.Character) if 'HotPointEmploye' in a.get_class().get_name()]
        vendeur = min(employes, key=distance_employe)
        corps = vendeur.get_component_by_class(unreal.SkeletalMeshComponent)
        if distance_employe(vendeur) > 100:
            raise RuntimeError('Vendeur absent du comptoir')
        unreal.log_warning(f'DA7 service {nom} {corps.get_skeletal_mesh_asset().get_name()}')
        cam = pc.player_camera_manager""")
    if args.controle:
        script = script.replace("        pc.set_view_target_with_blend(camera)", """        pc.set_view_target_with_blend(camera)
        if nom.startswith('essai_'):
            bx, by = """ + repr(but) + """
            def distance(a):
                p = a.get_actor_location()
                return ((p.x-bx*100)**2+(p.y-by*100)**2)**.5
            employes = [a for a in unreal.GameplayStatics.get_all_actors_of_class(monde, unreal.Character) if 'HotPointEmploye' in a.get_class().get_name()]
            sujet = min(employes, key=distance)
            if distance(sujet)>100:
                raise RuntimeError('Vendeur absent du comptoir')
            corps = sujet.get_component_by_class(unreal.SkeletalMeshComponent)
            code = nom[-2:]
            modele = unreal.load_asset(f'/Game/PNJ/Civils/Civil_{code}/SKM_Civil_{code}')
            if not modele:
                raise RuntimeError(nom)
            corps.set_skeletal_mesh_asset(modele)
            unreal.log_warning(f'DA7 aperçu local {nom} {sujet.get_name()} {corps.get_skeletal_mesh_asset().get_name()} distance={distance(sujet)}')""")
    compile(script, 'visite.py', 'exec')
    lancer(script, sortie)
    for nom, *_ in vues:
        assert len(list(sortie.glob(nom + '*.png'))) == 1, nom


if __name__ == '__main__':
    main()
