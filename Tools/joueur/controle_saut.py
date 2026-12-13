# Session Joueur (TJ1) : LE TIR PENDANT LES SAUTS, mesure en jeu sans fenetre (regle du createur du 15/11 : saut simple = tir et recharge
# permis ; double saut = tir bloque seulement pendant l impulsion, permis des qu elle est finie, encore en l air).
#   .\Tools\joueur\controle.ps1 -Script controle_saut -Dossier saut
# A chaque image on lit les etats du pack (BP_MainComponent.GameplayTagsContainer) et on ecrit chaque etat qui commence ou finit, avec
# l instant, la vitesse verticale et « en l air ». Deroule : un saut simple en tirant ; un double saut sans tirer (duree de l etat et de
# l impulsion) ; un double saut en tenant le tir (quand le tir est coupe, quand il reprend) ; un saut simple en rechargeant.
import re

import unreal

MAIN = "/Game/RPG_Engine/Character/Blueprints/Components/BP_MainComponent.BP_MainComponent_C"
etat = {"t": -6.0, "fait": set(), "avant": set(), "erreurs": 0, "vz": 0.0, "air": False}
PROGRAMME = [
    (0.0, "HotPoint.MenusPack.Memoriser", "debut"),
    (0.2, "HotPoint.JoueurPack.Arme 0", "fusil en main"),
    # 1. saut simple en tenant le tir
    (3.0, "HotPoint.JoueurPack.Touche LeftMouseButton tenir", "CAS 1 : tir tenu"),
    (3.4, "HotPoint.JoueurPack.Touche SpaceBar", "CAS 1 : saut simple"),
    (4.4, "HotPoint.JoueurPack.Touche LeftMouseButton lacher", "CAS 1 : tir lache"),
    (5.2, "HotPoint.JoueurPack.Touche R", "recharge au sol (chargeur plein pour la suite)"),
    # 2. double saut sans tirer
    (8.5, "HotPoint.JoueurPack.Touche SpaceBar", "CAS 2 : saut"),
    (8.85, "HotPoint.JoueurPack.Touche SpaceBar", "CAS 2 : DOUBLE SAUT"),
    # 3. double saut en tenant le tir : il doit etre coupe a l impulsion et reprendre environ 0,3 s apres, encore en l air
    (11.5, "HotPoint.JoueurPack.Touche LeftMouseButton tenir", "CAS 3 : tir tenu"),
    (11.8, "HotPoint.JoueurPack.Touche SpaceBar", "CAS 3 : saut"),
    (12.15, "HotPoint.JoueurPack.Touche SpaceBar", "CAS 3 : DOUBLE SAUT"),
    # la touche RESTE enfoncee : avec le fusil (automatique) le tir doit repartir tout seul a la fin des 0,30 s, encore en l air
    (13.9, "HotPoint.JoueurPack.Touche LeftMouseButton lacher", "CAS 3 : tir lache"),
    # 4. saut simple puis recharge en l air
    (15.5, "HotPoint.JoueurPack.Touche SpaceBar", "CAS 4 : saut simple"),
    (15.65, "HotPoint.JoueurPack.Touche R", "CAS 4 : recharge demandee en l air"),
    # 5. saut simple, puis appui sur le tir une fois en l air (le tir doit COMMENCER en l air)
    (19.5, "HotPoint.JoueurPack.Touche SpaceBar", "CAS 5 : saut simple"),
    (19.8, "HotPoint.JoueurPack.Touche LeftMouseButton tenir", "CAS 5 : APPUI EN L AIR (doit tirer)"),
    (20.3, "HotPoint.JoueurPack.Touche LeftMouseButton lacher", "CAS 5 : tir lache"),
    # 6. PISTOLET (coup par coup), touche tenue pendant un double saut : le tir ne repart PAS tout seul ; un nouvel appui en l air tire
    (23.0, "HotPoint.JoueurPack.Arme 1", "CAS 6 : pistolet en main"),
    (25.5, "HotPoint.JoueurPack.Touche LeftMouseButton tenir", "CAS 6 : tir tenu (pistolet)"),
    (25.8, "HotPoint.JoueurPack.Touche SpaceBar", "CAS 6 : saut"),
    (26.15, "HotPoint.JoueurPack.Touche SpaceBar", "CAS 6 : DOUBLE SAUT, touche toujours tenue"),
    (26.75, "HotPoint.JoueurPack.Touche LeftMouseButton lacher", "CAS 6 : tir lache"),
    (26.82, "HotPoint.JoueurPack.Touche LeftMouseButton tenir", "CAS 6 : NOUVEL APPUI EN L AIR (doit tirer)"),
    (27.3, "HotPoint.JoueurPack.Touche LeftMouseButton lacher", "CAS 6 : tir lache"),
    (29.5, "HotPoint.MenusPack.Remettre", "fin"),
    (30.0, "quit", "quitter"),
]


def log(t):
    unreal.log_warning("TJ1 SAUT : " + t)


def etats(comp):
    try:
        texte = comp.get_editor_property("GameplayTagsContainer").export_text()
    except Exception as e:
        return set(["illisible : %s" % str(e)[:60]])
    return set(x.replace("CharacterStates.", "") for x in re.findall(r'TagName="([^"]+)"', texte))


def tic(dt):
    monde = unreal.find_object(None, "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve")
    if monde is None:
        return
    try:
        pc = unreal.GameplayStatics.get_player_controller(monde, 0)
        pion = pc.get_controlled_pawn() if pc else None
        if pion is None:
            return
        etat["t"] += dt
        t = etat["t"]
        if t < 0.0:
            return
        comp = pion.get_component_by_class(unreal.load_class(None, MAIN))
        vz = pion.get_velocity().z
        air = bool(pion.get_movement_component().is_falling())
        maintenant = etats(comp) if comp else set()
        for e in sorted(maintenant - etat["avant"]):
            log("t %.2f | + %s | vitesse verticale %.0f cm/s | en l air %d" % (t, e, vz, air))
        for e in sorted(etat["avant"] - maintenant):
            log("t %.2f | - %s | vitesse verticale %.0f cm/s | en l air %d" % (t, e, vz, air))
        if air != etat["air"]:
            log("t %.2f | %s | vitesse verticale %.0f cm/s" % (t, "DECOLLE" if air else "ATTERRIT", vz))
        # l impulsion du double saut : la vitesse verticale remonte d un coup en l air
        if air and vz > etat["vz"] + 150.0:
            log("t %.2f | IMPULSION : vitesse verticale %.0f -> %.0f cm/s" % (t, etat["vz"], vz))
        etat["avant"], etat["vz"], etat["air"] = maintenant, vz, air
        for quand, commande, nom in PROGRAMME:
            if t >= quand and (quand, nom) not in etat["fait"]:
                etat["fait"].add((quand, nom))
                log("t %.2f | >>> %s" % (t, nom))
                unreal.SystemLibrary.execute_console_command(monde, commande)
    except Exception as e:
        etat["erreurs"] += 1
        if etat["erreurs"] <= 4:
            unreal.log_error("TJ1 SAUT : erreur : %s" % e)


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
