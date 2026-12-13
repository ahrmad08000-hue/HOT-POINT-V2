# Session Joueur (TJ1) : LES VOLUMES agissent-ils sur les sons du joueur du pack ? Mesure en jeu sans fenetre (reprise du 15/11).
# Trois rafales de fusil identiques, enregistrees : volume general a 100, a 20, puis de nouveau a 100.
#   .\Tools\joueur\controle.ps1 -Script controle_volume -Dossier volume
# Puis hors Unreal : python -I -B Tools/joueur/mesurer_volume.py   (niveau de chaque enregistrement et rapports)
import unreal

IN = "/Game/RPG_Engine/Inputs/"
etat = {"attente": 40.0, "file": [], "erreurs": 0, "tenir": []}
actions = {}


def log(t):
    unreal.log_warning("TJ1 VOLUME : " + t)


def dossier():
    nom = "volume"
    for mot in unreal.SystemLibrary.get_command_line().split():
        if mot.startswith("-TJ1Dossier="):
            nom = mot.split("=", 1)[1]
    return unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Saved/Claude/TJ1/" + nom


def commande(texte):
    return (0.0, lambda m: unreal.SystemLibrary.execute_console_command(m, texte))


def rafale(nom):
    def debut(m):
        etat["mixeur"] = unreal.get_default_object(unreal.load_class(None, "/Script/AudioMixer.AudioMixerBlueprintLibrary"))
        etat["mixeur"].call_method("StartRecordingOutput", (m, 10.0, None))
        etat["tenir"] = ["IA_LeftMouseButton"]

    def arret(m):
        etat["tenir"] = []

    def ecrire(m):
        etat["mixeur"].call_method("StopRecordingOutput", (m, unreal.AudioRecordingExportType.WAV_FILE, nom, dossier(), None, None))
        log("enregistrement %s.wav ecrit" % nom)
    # recharger entre deux rafales pour tirer le meme nombre de balles
    return [(0.5, debut), (1.2, arret), (0.8, ecrire), (0.3, lambda m: etat.__setitem__("tenir", ["IA_Reload"])), (0.2, lambda m: etat.__setitem__("tenir", [])), (3.5, lambda m: None)]


def programme():
    f = [(5.0, lambda m: None), commande("HotPoint.MenusPack.Reglage VolumeGeneral 100"), commande("HotPoint.JoueurPack.Arme 0"), (2.5, lambda m: None)]
    f += rafale("volumes_100")
    f += [commande("HotPoint.MenusPack.Reglage VolumeGeneral 20"), (0.8, lambda m: None)] + rafale("general_20")
    f += [commande("HotPoint.MenusPack.Reglage VolumeGeneral 100"), (0.8, lambda m: None)] + rafale("retour_100")
    f += [(1.0, fin)]
    return f


def fin(monde):
    unreal.unregister_slate_post_tick_callback(etat["h"])
    log("FINI")
    unreal.SystemLibrary.execute_console_command(monde, "quit")


def tic(dt):
    monde = unreal.find_object(None, "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve")
    if monde is None:
        return
    try:
        pc = unreal.GameplayStatics.get_player_controller(monde, 0)
        pion = pc.get_controlled_pawn() if pc else None
        sous = etat.get("sous") or unreal.find_object(None, "/Engine/Transient.GameEngine_0:LocalPlayer_0.EnhancedInputLocalPlayerSubsystem_0")
        etat["sous"] = sous
        if sous:
            for nom in etat["tenir"]:
                if nom in actions:
                    sous.inject_input_vector_for_action(actions[nom], unreal.Vector(1.0, 0.0, 0.0), [], [])
        etat["attente"] -= dt
        if etat["attente"] > 0:
            return
        if not etat.get("pret"):
            if pion is None:
                etat["attente"] = 5.0
                return
            imc = unreal.load_asset(IN + "IMC_RPG_Engine")
            for m in list(imc.get_editor_property("default_key_mappings").get_editor_property("mappings")):
                a = m.get_editor_property("action")
                if a:
                    actions[a.get_name()] = a
            etat["pret"] = True
            etat["file"] = programme()
        if not etat["file"]:
            return
        _, action = etat["file"].pop(0)
        action(monde)
        etat["attente"] = etat["file"][0][0] if etat["file"] else 0.0
    except Exception as e:
        etat["erreurs"] += 1
        if etat["erreurs"] <= 5:
            unreal.log_error("TJ1 VOLUME : erreur : %s" % e)
        etat["attente"] = 1.0
        if etat["erreurs"] > 8:
            fin(monde)


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
