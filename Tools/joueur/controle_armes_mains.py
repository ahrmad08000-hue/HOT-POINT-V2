# T11 (19/12) : les cinq armes neuves en main (fiche TASKS/T11-armes-lobby.md).
#   seul   : .\Tools\joueur\controle.ps1 -Script controle_armes_mains -Dossier t11_armes
#   reseau : .\Tools\joueur\essai_serveur_dedie.ps1 -Deroule armes -Port 17777 -Retard 100 -Pertes 1 -Dossier t11_reseau
# Pour chaque arme : image a la hanche, tir, image en visee, recharge (image), et le compte des balles. En reseau le client 2 tire,
# le client 1 le regarde (image de ce que voient les autres).
import unreal

LIGNE = unreal.SystemLibrary.get_command_line()
ROLE = "client1" if "-TJ1Role=client1" in LIGNE else ("client2" if "-TJ1Role=client2" in LIGNE else "seul")
ARMES = ["PISTOLET_LOURD", "MITRAILLETTE", "FUSIL_POMPE", "FUSIL_PRECISION", "MITRAILLEUSE"]
PAS = 9.0
e = {"total": 0.0, "debut": None, "rang": -1, "arme": None, "depuis": 0.0, "fait": set(), "vues": []}


def noter(t):
    unreal.log_warning("TJ1 RESEAU %s : %s" % (ROLE, t))


def finir(ok):
    noter("armes vues : %s" % ", ".join(e["vues"]))
    noter("FINI" if ok else "ABANDON")
    unreal.unregister_slate_post_tick_callback(e["h"])


def une_fois(n):
    if n in e["fait"]:
        return False
    e["fait"].add(n)
    return True


def tic(dt):
    m = unreal.find_object(None, "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve")
    if not m:
        return
    try:
        e["total"] += dt
        pc = unreal.GameplayStatics.get_player_controller(m, 0)
        pion = pc.get_controlled_pawn() if pc else None

        def commander(c):
            unreal.SystemLibrary.execute_console_command(m, c)

        if e["total"] > 170:
            finir(False)
            if ROLE == "seul":
                commander("quit")
            return
        if not pion or not pion.get_name().startswith("BP_BaseCharacter"):
            return
        if e["debut"] is None:
            e["debut"] = e["total"]
            e["tir"] = unreal.load_asset("/Game/MultiplayerFPSKIT/Input/Actions/IA_Shoot")
            e["recharge"] = unreal.load_asset("/Game/MultiplayerFPSKIT/Input/Actions/IA_Reload")
            e["entrees"] = unreal.find_object(None, "/Engine/Transient.GameEngine_0:LocalPlayer_0.EnhancedInputLocalPlayerSubsystem_0")
            noter("DEPART armes " + pion.get_name())
            commander("DisableAllScreenMessages")
            if ROLE != "client1":
                # tourne le dos a sa voiture : son etiquette couvrait les organes de visee
                r = pc.get_control_rotation()
                pc.set_control_rotation(unreal.Rotator(roll=0.0, pitch=2.0, yaw=r.yaw + 75.0))
        t = e["total"] - e["debut"]
        if ROLE == "seul" and t > 19.5 and (e["rang"] < 0 or e["depuis"] > PAS) and e["rang"] + 1 < len(ARMES):
            e["rang"] += 1
            e["depuis"] = 0.0
            commander("HotPoint.ArmesMains.Donner " + ARMES[e["rang"]])
        arme = str(pion.arme_principale())
        if arme in ARMES and arme != e["arme"]:
            e["arme"], e["depuis"], e["fait"] = arme, 0.0, set()
            e["vues"].append(arme)
            commander("HotPoint.JoueurPack.Arme 0")
        if e["arme"] is None:
            return
        e["depuis"] += dt
        d = e["depuis"]

        def balles(quand):
            noter("ARME %s %s : case %d, chargeur=%d max=%d reserve=%d recharge=%.2f" % ((arme, quand, pion.case_fps()) + tuple(pion.lire_balles_fps())))

        if ROLE != "client1":
            if d > 1.4 and une_fois("hanche"):
                balles("en main")
                commander("shot showui")
            if 2.0 <= d < 3.2:
                e["entrees"].inject_input_vector_for_action(e["tir"], unreal.Vector(1., 0., 0.), [], [])
            if d > 2.35 and une_fois("feu"):
                commander("shot showui")
            if d > 3.6 and une_fois("compte"):
                balles("apres tir")
                commander("HotPoint.JoueurPack.Touche RightMouseButton tenir")
            if d > 4.8 and une_fois("visee"):
                commander("HotPoint.JoueurPack.MesureViseur " + arme.lower())
                commander("shot showui")
            if d > 5.2 and une_fois("lache"):
                commander("HotPoint.JoueurPack.Touche RightMouseButton lacher")
            if 5.6 <= d < 5.8:
                e["entrees"].inject_input_vector_for_action(e["recharge"], unreal.Vector(1., 0., 0.), [], [])
            if d > 6.5 and une_fois("recharge"):
                balles("recharge")
                commander("shot showui")
        else:
            # le regard du client 1 suit l'autre joueur
            autres = [a for a in unreal.GameplayStatics.get_all_actors_of_class(m, pion.get_class()) if a != pion]
            if autres:
                r = unreal.MathLibrary.find_look_at_rotation(pc.player_camera_manager.get_camera_location(), autres[0].get_actor_location())
                pc.set_control_rotation(r)
            if d > 2.0 and une_fois("autre"):
                noter("ARME %s vue chez l'autre : %s, distance %.0f cm" % (arme, str(autres[0].arme_principale()) if autres else "personne", autres[0].get_distance_to(pion) if autres else 0))
                commander("shot showui")
            # 24/12 : le meme joueur, en joue puis pendant sa recharge
            for quand, nom in ((4.35, "en joue"), (6.0, "recharge")):
                if d > quand and une_fois(nom):
                    noter("ARME %s vue chez l'autre, %s" % (arme, nom))
                    commander("shot showui")
        if len(e["vues"]) == len(ARMES) and d > 8.6:
            finir(True)
            if ROLE == "seul":
                commander("quit")
    except Exception as exc:
        unreal.log_error("T11 sonde %s %s" % (ROLE, exc))
        finir(False)


e["h"] = unreal.register_slate_post_tick_callback(tic)
noter("sonde des armes chargee")
