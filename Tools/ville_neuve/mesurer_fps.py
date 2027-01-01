"""Images par seconde de la ville neuve en jeu (fiche TM3, TM3b tâche 5), sur le PC du créateur.

  python -I Tools/ville_neuve/mesurer_fps.py

Lance le jeu comme Tools/Essayer_ville_neuve.bat (même carte, mêmes réglages), sans limite d'images, enregistre 900 images avec le
profileur d'Unreal (CsvProfile), ferme le jeu, puis lit le fichier : moyenne, pire 1 %, temps du fil du jeu, du rendu et de la
carte graphique. Vérifie aussi dans le journal que les voitures garées roulent et que personne n'est tombé sous la carte.
Écrit Saved/Claude/TM3/fps.txt. Refuse de démarrer si un Unreal tourne déjà.
"""
import csv
import glob
import os
import shutil
import subprocess
import sys
import tempfile
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.dont_write_bytecode = True
import lancer_unreal  # noqa: E402

RACINE = lancer_unreal.RACINE
CSV_DOSSIER = os.path.join(RACINE, "Saved", "Profiling", "CSV")
RAPPORT = os.path.join(lancer_unreal.SORTIE, "fps.txt")
IMAGES = 2400
ATTENTE_POSITIONS_S = 12.0  # après ce temps de jeu, on relève la hauteur du joueur et des voitures garées
VOITURES_ATTENDUES = 6
Z_MIN_M = -1.0             # en dessous, quelqu'un est passé à travers le sol
RESOLUTION = ("3440", "1440")   # l'écran du créateur (fiche TM3)
POSITIONS = """import json, unreal
etat = {"t": 0.0, "cache": None}
CACHER = %(cacher)s
VUE = %(vue)s            # 24/12 : (x, y, z en m, lacet) : mesurer ailleurs qu'au départ
ACTEUR = %(acteur)r      # 24/12 : cet acteur est caché (mesure avec / sans) ; « début* » : tous ceux qui commencent ainsi
def cacher():
    # S9 (mesure A/B) : cache ce que S9 a ajouté (décalques, maillages des packs) pour mesurer son coût, même PC, même moment
    monde = unreal.find_object(None, "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve")
    if not monde:
        return None
    n = 0
    for a in unreal.GameplayStatics.get_all_actors_of_class(monde, unreal.Actor):
        for c in a.get_components_by_class(unreal.DecalComponent):
            c.set_visibility(False)
            n += 1
        for c in a.get_components_by_class(unreal.InstancedStaticMeshComponent):
            m = c.get_editor_property("static_mesh")
            if m and m.get_path_name().startswith(CACHER):
                c.set_visibility(False)
                n += 1
    return n
def placer():
    monde = unreal.find_object(None, "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve")
    pc = unreal.GameplayStatics.get_player_controller(monde, 0) if monde else None
    pion = pc.get_controlled_pawn() if pc else None
    if not pion:
        return False
    if VUE:
        for c in pion.get_components_by_class(unreal.CharacterMovementComponent):
            c.set_movement_mode(unreal.MovementMode.MOVE_FLYING, 0)
        pion.set_actor_location(unreal.Vector(*(v * 100 for v in VUE[:3])), False, True)
        pc.set_control_rotation(unreal.Rotator(roll=0, pitch=0, yaw=VUE[3]))
    if ACTEUR:
        l = [a for a in unreal.GameplayStatics.get_all_actors_of_class(monde, unreal.Actor)
             if a.get_actor_label() == ACTEUR or (ACTEUR.endswith("*") and a.get_actor_label().startswith(ACTEUR[:-1]))]
        for a in l:
            a.set_actor_hidden_in_game(True)
        etat["acteurs"] = len(l)
    return True
def tic(dt):
    if (VUE or ACTEUR) and not etat.get("place"):
        etat["place"] = placer()
    if CACHER and etat["cache"] is None:
        etat["cache"] = cacher()
    etat["t"] += dt
    if etat["t"] < %(attente)s:
        return
    unreal.unregister_slate_post_tick_callback(etat["h"])
    monde = unreal.find_object(None, "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve")
    res = {"monde": monde is not None}
    if monde:
        pion = unreal.GameplayStatics.get_player_pawn(monde, 0)
        res["joueur_z_m"] = pion.get_actor_location().z / 100 if pion else None
        classe = unreal.load_class(None, "/Script/HotPoint.HotPointVoiture")
        res["voitures_z_m"] = [v.get_actor_location().z / 100 for v in unreal.GameplayStatics.get_all_actors_of_class(monde, classe)] if classe else []
        res["hautes"] = [[v.get_actor_label(), *(round(c / 100, 1) for c in v.get_actor_location().to_tuple())]
                         for v in (unreal.GameplayStatics.get_all_actors_of_class(monde, classe) if classe else []) if v.get_actor_location().z > 500]
    res["caches"] = etat["cache"] if CACHER else etat.get("acteurs")
    if monde:   # 13/11 : preuve à l'écran du lanceur du créateur (même commande que Tools/Essayer_ville_neuve.bat)
        unreal.SystemLibrary.execute_console_command(monde, "HighResShot 1")
    json.dump(res, open(r"%(sortie)s", "w"))
etat["h"] = unreal.register_slate_post_tick_callback(tic)
"""
SANS_S9 = ("/Game/DZ_Assets/", "/Game/Mega_Street_Props_Pack/", "/Game/Fab_VilleNeuve/", "/Game/CityStreets/Meshes/TrashProps/",
           "/Game/CityStreets/Meshes/Foliage/")
MISE_EN_ROUTE = int(os.environ.get("TM3_FPS_CHAUFFE", "100"))        # les premières images (démarrage, préparation) : comptées à part
ATTENTE_MAX_S = 420
SIGNES_DE_PANNE = ["ne roulera pas", "Fatal error"]   # (une chute sous la carte n'écrit rien : on relève les hauteurs)


def main():
    deja = lancer_unreal.unreal_tourne()
    if deja:
        raise SystemExit(f"Unreal tourne déjà ({', '.join(deja)}) : on attend qu'il soit fermé")
    avant = set(glob.glob(os.path.join(CSV_DOSSIER, "*.csv")))
    temp = tempfile.mkdtemp(prefix="tm3_fps_")
    journal = os.path.join(temp, "jeu.log")
    positions = os.path.join(temp, "positions.json")
    script = os.path.join(temp, "positions.py")
    with open(script, "w", encoding="utf-8") as f:
        # S9 : TM3_FPS_SANS_S9=1 : mesure sans les ajouts de S9 (comparaison A/B dans les mêmes conditions)
        cacher = SANS_S9 if os.environ.get("TM3_FPS_SANS_S9") == "1" else ()
        f.write(POSITIONS % {"attente": ATTENTE_POSITIONS_S, "sortie": positions, "cacher": repr(cacher),
                             "acteur": os.environ.get("TM3_FPS_CACHER", ""),
                             "vue": repr(tuple(float(v) for v in os.environ.get("TM3_FPS_VUE", "").split(",") if v))})
    ligne = [os.path.join(lancer_unreal.MOTEUR, "UnrealEditor.exe"), os.path.join(RACINE, "HotPoint.uproject"),
             "/Game/VilleNeuve/L_VilleNeuve?game=/Script/HotPoint.HotPointJeuGameMode", "-game", "-windowed", "-RenderOffScreen",   # 13/11 soir (chef) : le créateur travaille sur ce PC : aucune fenêtre ne lui prend clavier et souris
             f"-ResX={RESOLUTION[0]}", f"-ResY={RESOLUTION[1]}", "-nosplash", "-NoSound", "-asyncstaticmeshcompilation=0",
             "-dpcvars=r.Shadow.Virtual.Enable=0,Editor.AsyncStaticMeshCompilation=0",
             f"-ExecCmds=HotPoint.Personnage.Ecran 0, t.MaxFPS 0, r.VSync 0, CsvProfile Frames={IMAGES}, py {script}", f"-abslog={journal}"]
    jeu = subprocess.Popen(ligne)
    try:
        return mesurer(jeu, avant, journal, temp, positions)
    finally:
        if jeu.poll() is None:
            jeu.kill()
            jeu.wait()


def capture_du_jeu(depuis):
    """La capture prise par le jeu (HighResShot, Saved/Screenshots) après `depuis` : copiée dans Saved/Claude/TM3/fps_capture.png."""
    cand = [f for f in glob.glob(os.path.join(RACINE, "Saved", "Screenshots", "**", "*.png"), recursive=True)
            if os.path.getmtime(f) > depuis]
    if not cand:
        return None
    cible = os.path.join(lancer_unreal.SORTIE, "fps_capture.png")
    shutil.copy(max(cand, key=os.path.getmtime), cible)
    return cible


def mesurer(jeu, avant, journal, temp, positions):
    debut, fichier = time.time(), None
    while time.time() - debut < ATTENTE_MAX_S:
        time.sleep(5)
        neufs = [f for f in glob.glob(os.path.join(CSV_DOSSIER, "*.csv")) if f not in avant]
        # le profileur écrit au fil des images ; il finit par les réglages, qui commencent par [HasHeaderRowAtEnd]
        if neufs:
            try:
                fini = "[HasHeaderRowAtEnd]" in open(max(neufs, key=os.path.getmtime), encoding="utf-8", errors="replace").read()
            except PermissionError:     # le profileur l'écrit encore (fichier verrouillé)
                fini = False
            if fini and os.path.exists(positions):
                fichier = max(neufs, key=os.path.getmtime)
                break
        if jeu.poll() is not None:
            break
    if jeu.poll() is None:
        jeu.kill()
        jeu.wait()
    lignes = []
    if fichier:
        with open(fichier, newline="", encoding="utf-8", errors="replace") as f:
            rangs = list(csv.reader(f))
        # le profileur ajoute des colonnes en cours de route : l'en-tête complet est le dernier (« EVENTS », à la fin, avant les
        # réglages qui commencent par « [ ») ; les premières lignes peuvent être plus courtes
        entete = [r for r in rangs if r and r[0] == "EVENTS"][-1]
        donnees = [r for r in rangs[1:] if r and r[0] != "EVENTS" and not r[0].startswith("[")]

        def colonne(nom):
            if nom not in entete:
                return []
            k = entete.index(nom)
            return [float(r[k]) for r in donnees if len(r) > k and r[k]]

        temps = colonne("FrameTime")
        for titre, morceau in ((f"après la mise en route ({MISE_EN_ROUTE} premières images ôtées)", temps[MISE_EN_ROUTE:]),
                               ("toutes les images, démarrage compris", temps)):
            if morceau:
                tries = sorted(morceau)
                pire = tries[int(0.99 * (len(tries) - 1))]
                lignes.append(f"{titre} : {len(morceau)} images, {1000 / (sum(morceau) / len(morceau)):.0f} images/s en moyenne, "
                              f"{1000 / pire:.0f} images/s au pire 1 % ({pire:.1f} ms)")
        if temps:
            for nom in ("GameThreadTime", "RenderThreadTime", "GPUTime"):
                valeurs = colonne(nom)
                if valeurs:
                    lignes.append(f"  {nom} : {sum(valeurs) / len(valeurs):.1f} ms en moyenne")
        lignes.append(f"fichier : {os.path.relpath(fichier, RACINE)}")
    else:
        lignes.append("ÉCHEC : aucun fichier du profileur (le jeu n'a pas tenu, ou CsvProfile n'a pas démarré)")
    lignes.append(f"conditions : {RESOLUTION[0]} x {RESOLUTION[1]} fenêtré, joueur à pied immobile au départ (regard le long du "
                  f"grand axe), sans limite d'images ; 15 voitures : TM3e")
    if os.path.exists(positions):
        import json
        pos = json.load(open(positions, encoding="utf-8"))
        joueur, voitures = pos.get("joueur_z_m"), pos.get("voitures_z_m", [])
        tombes = [z for z in voitures if z < Z_MIN_M]
        bon = joueur is not None and joueur > Z_MIN_M and len(voitures) == VOITURES_ATTENDUES and not tombes
        lignes.append(f"après {ATTENTE_POSITIONS_S:.0f} s de jeu : joueur à z = {joueur if joueur is None else round(joueur, 2)} m, "
                      f"{len(voitures)} voiture(s) à z = {[round(z, 2) for z in voitures]} m : " + ("EN PLACE" if bon else "PROBLÈME"))
        if pos.get("hautes"):
            lignes.append(f"voitures à plus de 5 m de haut (nom, x, y, z en m) : {pos['hautes']}")
        if pos.get("caches") is not None:
            lignes.append(f"mesure SANS les ajouts de S9 : {pos['caches']} composantes cachées (décalques, maillages des packs)")
    else:
        lignes.append("ÉCHEC : hauteurs du joueur et des voitures non relevées (Python du jeu)")
    texte = open(journal, encoding="utf-8", errors="replace").read() if os.path.exists(journal) else ""
    pannes = [s for s in SIGNES_DE_PANNE if s.lower() in texte.lower()]
    lignes.append("journal du jeu : " + ("aucune panne signalée" if not pannes else "À VOIR : " + ", ".join(pannes)))
    capture = capture_du_jeu(debut)
    lignes.append("capture du jeu : " + (os.path.relpath(capture, RACINE) if capture else "aucune"))
    if os.path.exists(journal):
        shutil.copy(journal, os.path.join(lancer_unreal.SORTIE, "fps_jeu.log"))
    shutil.rmtree(temp, ignore_errors=True)
    with open(RAPPORT, "w", encoding="utf-8") as f:
        f.write("\n".join(lignes) + "\n")
    print("\n".join(lignes))


if __name__ == "__main__":
    main()
