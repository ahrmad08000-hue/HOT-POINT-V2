"""DA7. Jeu hors écran, réglages isolés, lectures du moteur et captures des onglets d’image."""
from pathlib import Path
import math
import re
import subprocess
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).parent))
import controle_souris_ville as base


def parcours():
    menu = "HotPoint.MenusPack."
    changer = menu + "Reglage "
    actions = [
        (20., menu + "Ouvrir"), (1., menu + "Touche F8"), (1.7, "photo affichage"),
        (.3, menu + "Geometrie"), (.3, menu + "ClicSur HP_LimiteImages 0.81 0.5"),
        (.6, changer + "LimiteImages"),
    ]
    for indice, limite in enumerate([30, 60, 90, 120, 144, 165, 240, 0]):
        actions.extend([(.15, changer + "LimiteImages " + str(indice)), (.2, "valeur t.MaxFPS " + str(limite))])
    for indice, echelle in enumerate([100, 66.662, 58.328, 50, 33.333]):
        actions.extend([(.2, changer + "ModeTSR " + str(indice)), (.3, "valeur r.ScreenPercentage " + str(echelle))])
    actions.extend([
        (.1, changer + "EchelleResolution"), (.1, "sg.ResolutionQuality"), (.1, "photo ultra"),
        (.2, changer + "ModeTSR 1"), (.2, changer + "ResolutionDynamique 2"), (.4, "photo dynamique"),
        (.2, "dynamique"), (.2, changer + "ResolutionDynamique 0"), (.3, "milieu"), (.8, "photo lumiere"),
        (.3, changer + "Luminosite 4"), (.2, changer + "Luminosite"), (.4, "photo luminosite"), (.2, changer + "ActionsRendu 1"),
        (.3, changer + "Luminosite"), (.2, "haut"), (.4, changer + "ModeFenetre"),
        (.3, changer + "ModeFenetre 0"), (.3, changer + "ModeFenetre"), (.4, "photo essai_fenetre"),
        (15.3, changer + "ModeFenetre"), (.2, "photo retour_fenetre"), (.3, menu + "ClicSur WB_SingleButton_C_1 0.5 0.5"),
        (.8, "haut"), (.5, menu + "Geometrie"), (.2, "photo qualite"),
        (.3, changer + "QualiteEclairage 1"), (.3, "valeur sg.GlobalIlluminationQuality 1"),
        (.3, changer + "QualiteReflets 2"), (.3, "valeur sg.ReflectionQuality 2"), (.4, "photo reglages"),
        (.3, "bas"), (.8, "photo terrain"), (.4, "quit")
    ])
    return actions


def essai(sortie):
    sortie.mkdir(parents=True, exist_ok=False)
    actions = parcours()
    script = """import unreal as u
suite = ACTIONS
temps = 0.
def tic(dt):
    global temps
    temps += dt
    if not suite or temps < suite[0][0]:
        return
    m = u.find_object(None, '/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve')
    if not m:
        return
    temps = 0.
    _, c = suite.pop(0)
    try:
        if c in ('bas', 'haut', 'milieu'):
            for box in u.ObjectIterator(u.ScrollBox):
                if box.get_world() == m:
                    if c == 'milieu':
                        box.set_scroll_offset(box.get_scroll_offset_of_end() * .52)
                    elif c == 'bas':
                        box.scroll_to_end()
                    else:
                        box.scroll_to_start()
            return
        if c.startswith('photo '):
            c = 'Shot showui filename="OUTDIR/' + c.split()[1] + '.png"'
        if c == 'dynamique':
            c = 'valeur r.DynamicRes.FrameTimeBudget 11.111' if any(w.get_world() == m and w.get_name() == 'HP_ResolutionDynamique' for w in u.ObjectIterator(u.UserWidget)) else ''
            if not c:
                u.log('DA7 dynamique non proposee')
                return
        if c.startswith('valeur '):
            _, nom, attendu = c.split()
            v = u.SystemLibrary.get_console_variable_float_value(nom)
            u.log('DA7 mesure %s %s %s' % (nom, attendu, v))
            return
        if c == 'quit':
            u.unregister_slate_post_tick_callback(handle)
        u.SystemLibrary.execute_console_command(m, c)
    except Exception as e:
        u.log_error('DA7 ' + str(e))
handle = u.register_slate_post_tick_callback(tic)
""".replace("ACTIONS", repr(actions)).replace("OUTDIR", sortie.as_posix())
    log = sortie / "partie.log"
    with tempfile.TemporaryDirectory(prefix="da7_") as folder:
        sc = Path(folder) / "essai.py"
        sc.write_text(script, encoding="utf-8")
        profil = Path(folder) / "GameUserSettings.ini"
        if " " in str(sc):
            raise ValueError("Le dossier temporaire de l’essai doit être sans espaces pour la commande py.")
        subprocess.run([
            base.EXEC, base.ROOT / "HotPoint.uproject", "/Game/VilleNeuve/L_VilleNeuve?game=/Script/HotPoint.HotPointModeFPS",
            "-game", "-windowed", "-RenderOffScreen", "-ResX=1600", "-ResY=900", "-nosplash", "-NoSound", "-unattended",
            "-ProfilPersonnage=essai_visuel", "-asyncstaticmeshcompilation=0", "-dpcvars=Editor.AsyncStaticMeshCompilation=0",
            "-ini:Engine:[/Script/EngineSettings.GameMapsSettings]:GameInstanceClass=/Game/UltimateMenu/Blueprints/Framework/UMS_GameInstance.UMS_GameInstance_C",
            f"-GameUserSettingsINI={profil.as_posix()}", f"-ExecCmds=HotPoint.Personnage.Ecran 0, py {sc}", f"-abslog={log}"
        ], timeout=240, check=True)
        if profil.exists():
            (sortie / profil.name).write_bytes(profil.read_bytes())

    verifier(sortie)


def verifier(sortie):
    log = sortie / "partie.log"
    actions = parcours()
    texte = log.read_text(encoding="utf-8", errors="replace")
    # La création du pack charge aussi les pages clavier, souris et exemples.
    # Distinguer leurs alertes de celles de la page Image et les garder dans le rapport.
    avant, ouverture, apres = texte.partition("ouverture demandée : faite")
    erreurs = [] if ouverture else ["Le menu ne s'est pas ouvert"]
    erreurs.extend(l for l in texte.splitlines() if "LogPython: Error: DA7" in l or "Ensure condition failed" in l)
    externes = []
    for bloc in re.findall(r"Accessed None[^\n]*\n[^\n]*", avant):
        if re.search(r"\.WB_(Examples|GameplaySettings|KeyboardCommonBindings|KeyboardSoldierBindings|MenuMaster|MouseSettings)_C_\d+(?:\.|$)", bloc):
            externes.append(bloc)
        else:
            erreurs.append(bloc)
    erreurs.extend(l for l in apres.splitlines() if "Accessed None" in l)
    (sortie / "alertes_autres_pages.txt").write_text("\n".join(externes), encoding="utf-8")
    print(len(externes), "alertes au démarrage sur les autres pages du pack")
    for _, action in actions:
        if action.startswith("photo "):
            if not any(sortie.glob(action.split()[1] + "*.png")):
                erreurs.append("Photo absente " + action)
    for cle in ["HP_ModeTSR", "HP_QualiteEclairage", "HP_QualiteReflets", "HP_LimiteImages", "HP_ActionsFenetre"]:
        if not re.search(r"élément " + cle + r" \(WB_SingleSettingBar_C\)", texte):
            erreurs.append("Barre absente " + cle)
    mesures = re.findall(r"DA7 mesure (\S+) (\S+) (\S+)", texte)
    for nom, attendu, valeur in mesures:
        if not math.isclose(float(attendu), float(valeur), abs_tol=.03):
            erreurs.append(f"{nom} attendu {attendu}, obtenu {valeur}")
    if len(mesures) != (15 if "DA7 dynamique non proposee" in texte else 16):
        erreurs.append(f"Série de mesures incomplète ({len(mesures)})")
    if any(a == 'photo retour_fenetre' for _, a in actions):
        modes = re.findall(r"réglage ModeFenetre = ([0-9.]+)", apres)
        if len(modes) < 4 or float(modes[-1]) != float(modes[0]) or float(modes[-2]) != 0 or float(modes[0]) == 0:
            erreurs.append(f"Retour fenêtre non démontré {modes}")
        lum = re.findall(r"réglage Luminosite = ([0-9.]+)", apres)
        if list(map(float,lum[-3:])) != [4,4,2]:
            erreurs.append(f"Annulation de la luminosité non démontrée {lum}")
    if erreurs:
        raise RuntimeError("\n".join(erreurs[:20]))
    print(len(mesures), "mesures et", sum(a.startswith("photo ") for _, a in actions), "photos en jeu vérifiées dans", sortie)


if __name__ == "__main__":
    nom = sys.argv[1] if len(sys.argv) > 1 else "menu"
    if not re.fullmatch(r"[a-zA-Z0-9_-]+", nom):
        raise ValueError("Nom de dossier invalide")
    essai(base.ROOT / "Saved/Claude/DA7" / nom)
