# 02.2 (30/11, session Developpement) : CAPTURES du vrai lanceur (Tools\Jouer.bat), une seule vie, jeu seul sans fenetre.
#   .\Tools\joueur\controle.ps1 -Script controle_unevie_photo -Dossier unevie_photos
# Debout (barre pleine) ; notre sante mise a 0 par le serveur (HotPoint.JoueurPack.BlesserSante 100) : a terre, la barre a 0, AUCUN ecran
# « RESPAWN » du pack ; 3 s plus tard toujours a terre ; agonie reglee a 6 s : retour debout, barre pleine. Captures avec l'interface
# (« shot showui ») : Saved\Claude\TJ1\unevie_photos\ecran_N.png. Lignes du journal : « TJ1 UNEVIE ».
import unreal

CARTES = ("/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve", "/Game/RPG_Engine/Map/L_FeaturesOverview_WP.L_FeaturesOverview_WP")
MAIN = "/Game/RPG_Engine/Character/Blueprints/Components/BP_MainComponent.BP_MainComponent_C"
etat = {"i": 0, "attente": 40.0, "erreurs": 0}


def log(t):
    unreal.log_warning("TJ1 UNEVIE : " + t)


def cmd(monde, c):
    unreal.SystemLibrary.execute_console_command(monde, c)


def releve(monde):
    pc = unreal.GameplayStatics.get_player_controller(monde, 0)
    p = pc.get_controlled_pawn() if pc else None
    if p is None:
        return "aucun pion"
    comp = p.get_component_by_class(unreal.load_class(None, MAIN))
    try:
        etats = comp.get_editor_property("GameplayTagsContainer").export_text()
    except Exception:
        etats = "?"
    try:
        vie_base = comp.get_editor_property("Health")
    except Exception:
        vie_base = "?"
    l = p.get_actor_location()
    return "pion %s ; notre sante %s ; etat %s ; vie de la base %s ; Dead %s ; place (%.0f %.0f %.0f)" % (
        p.get_name(), unreal.HotPointPackJoueur.sante_de(p), unreal.HotPointPackJoueur.etat_sante_de(p), vie_base, "Global.Dead" in etats, l.x, l.y, l.z)


def photo(monde, nom):
    log("CAPTURE %s : %s" % (nom, releve(monde)))
    cmd(monde, "shot showui")


ETAPES = [
    (0.0, lambda m: (cmd(m, "HotPoint.Sante.AgonieS 6"), photo(m, "1 debout"))),
    (2.0, lambda m: (cmd(m, "HotPoint.JoueurPack.BlesserSante 100"), log("sante mise a 0 par le serveur"))),
    (1.5, lambda m: photo(m, "2 a terre (barre a 0, pas d'ecran RESPAWN)")),
    (3.0, lambda m: photo(m, "3 a terre depuis 4,5 s")),
    (3.5, lambda m: photo(m, "4 revenu debout (agonie de 6 s finie)")),
    (2.0, lambda m: log("FINI")),
]


def monde_en_cours():
    for c in CARTES:
        m = unreal.find_object(None, c)
        if m is not None:
            return m
    return None


def tic(dt):
    monde = monde_en_cours()
    if monde is None:
        return
    etat["attente"] -= dt
    if etat["attente"] > 0:
        return
    try:
        if etat["i"] >= len(ETAPES):
            unreal.unregister_slate_post_tick_callback(etat["h"])
            cmd(monde, "quit")
            return
        ETAPES[etat["i"]][1](monde)
        etat["i"] += 1
        etat["attente"] = ETAPES[etat["i"]][0] if etat["i"] < len(ETAPES) else 1.0
    except Exception as e:
        etat["erreurs"] += 1
        unreal.log_error("TJ1 UNEVIE : erreur : %s" % e)
        etat["attente"] = 2.0
        if etat["erreurs"] > 4:
            unreal.unregister_slate_post_tick_callback(etat["h"])
            cmd(monde, "quit")


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
