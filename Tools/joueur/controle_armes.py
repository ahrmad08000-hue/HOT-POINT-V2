# Session Joueur (TJ1) : le changement d'arme vu DE COTE, image par image (defaut 6 de l'essai du createur du 14/11).
#   .\Tools\joueur\controle.ps1 -Script controle_armes -Dossier armes
# La vue passe sur une camera posee devant le joueur, a sa droite (commande HotPoint.JoueurPack.VueDeCote) ; a chaque cran de molette,
# le changement est demande par notre commande (HotPoint.JoueurPack.Arme suivante, le meme chemin que la molette), 12 captures de 0,15 s en 0,15 s, avec le nom du montage joue (lignes « TJ1 ARMES » du journal). planche_armes.ps1 les met en planches.
import unreal

IN = "/Game/RPG_Engine/Inputs/"
etat = {"attente": 40.0, "tenir": [], "file": [], "erreurs": 0}
actions = {}


def log(t):
    unreal.log_warning("TJ1 ARMES : " + t)


def dossier():
    nom = "armes"
    for mot in unreal.SystemLibrary.get_command_line().split():
        if mot.startswith("-TJ1Dossier="):
            nom = mot.split("=", 1)[1]
    return unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Saved/Claude/TJ1/" + nom


def joueur(monde):
    pc = unreal.GameplayStatics.get_player_controller(monde, 0)
    return pc, (pc.get_controlled_pawn() if pc else None)


def poser_camera(monde):
    unreal.SystemLibrary.execute_console_command(monde, "HotPoint.JoueurPack.VueDeCote 1")
    log("vue de cote demandee")


def image(monde, geste, i):
    pc, pion = joueur(monde)
    comp = pion.get_component_by_class(unreal.load_class(None, "/Game/RPG_Engine/Character/Blueprints/Components/BP_MainComponent.BP_MainComponent_C"))
    unreal.SystemLibrary.execute_console_command(monde, "shot showui")
    montages = []
    for c in pion.get_components_by_class(unreal.SkeletalMeshComponent):
        inst = c.get_anim_instance()
        m = inst.get_current_active_montage() if inst else None
        if m:
            montages.append("%s:%s" % (c.get_name(), m.get_name()))
    etat["n"] = etat.get("n", 0) + 1
    log("capture %d = geste %d image %02d : arme en main %s ; montages %s" % (etat["n"], geste, i, comp.get_editor_property("WeaponInHandsIndex"), ", ".join(montages) or "aucun"))


def appui(nom, duree):
    return [(0.0, lambda m: etat.__setitem__("tenir", etat["tenir"] + [nom])), (duree, lambda m: etat.__setitem__("tenir", [x for x in etat["tenir"] if x != nom]))]


def programme():
    f = [(5.0, poser_camera), (0.5, lambda m: image(m, 0, 0))]
    for geste in (1, 2, 3):
        f += [(0.0, lambda m: unreal.SystemLibrary.execute_console_command(m, "HotPoint.JoueurPack.Arme suivante"))]
        for i in range(12):
            f += [(0.15 if i else 0.06, lambda m, g=geste, i=i: image(m, g, i))]
        f += [(1.2, lambda m: None)]
    f += [(0.5, fin)]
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
        pc, pion = joueur(monde)
        if etat["tenir"]:
            sous = etat.get("sous") or unreal.find_object(None, "/Engine/Transient.GameEngine_0:LocalPlayer_0.EnhancedInputLocalPlayerSubsystem_0")
            etat["sous"] = sous
            for nom in etat["tenir"]:
                if nom in actions and sous:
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
            unreal.log_error("TJ1 ARMES : erreur : %s" % e)
        etat["attente"] = 1.0
        if etat["erreurs"] > 8:
            fin(monde)


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
