# Session Joueur (TJ1, 15/11, point e2) : le joueur du pack et NOS voitures, en jeu seul, sans fenetre.
#   .\Tools\joueur\controle.ps1 -Script controle_voiture -Dossier voiture_seul
# Deroule : le joueur est pose a cote d'une voiture GAREE ; l'invite s'affiche ; E tenue 2,5 s : il la vole ; 4 s de gaz ; frein ;
# E : il descend ; fusil repris ; quelques pas ; il remonte (un appui : la voiture n'est plus garee) ; gaz ; E en roulant : il saute.
# Lignes du journal : « TJ1 VOITURE » (ce que le serveur decide), « TJ1 ETAT JOUEUR », « TJ1 ETAT VOITURE », « TJ1 CTRL VOITURE ».
# Rien n'est laisse dans les reglages du createur (Memoriser / Remettre).
import unreal

VILLE = "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"
etat = {"t": None, "i": 0, "erreurs": 0, "fait": set(), "voiture": None, "moi": None}


def log(t):
    unreal.log_warning("TJ1 CTRL VOITURE : " + t)


def cmd(monde, c):
    unreal.SystemLibrary.execute_console_command(monde, c)


def console(c):
    return lambda monde, pc: cmd(monde, c)


def etat_joueur(nom):
    def f(monde, pc):
        cmd(monde, "HotPoint.JoueurPack.EtatJoueur " + nom)
        p = pc.get_controlled_pawn()
        v = etat["voiture"]
        moi = etat["moi"]
        log("%s | pion du controleur %s | joueur a %.1f m de la voiture | vitesse de la voiture %.0f cm/s | notre sante %s" % (
            nom, p.get_class().get_name() if p else None, (moi.get_actor_location() - v.get_actor_location()).length() / 100.0 if (moi and v) else -1.0,
            v.get_velocity().length() if v else -1.0, unreal.HotPointPackJoueur.sante_de(moi) if moi else None))
    return f


def regarder_voiture(monde, pc):
    moi, v = etat["moi"], etat["voiture"]
    if moi and v:
        oeil = moi.get_actor_location() + unreal.Vector(0.0, 0.0, 60.0)
        pc.set_control_rotation(unreal.MathLibrary.find_look_at_rotation(oeil, v.get_actor_location()))


def poser_pres_d_une_voiture(monde, pc):
    moi = pc.get_controlled_pawn()
    etat["moi"] = moi
    ici = moi.get_actor_location()
    garees = []
    for a in unreal.GameplayStatics.get_all_actors_of_class(monde, unreal.Pawn):
        if a.get_class().get_name() == "HotPointVoiture" and a.get_controller() is None and a.get_attach_parent_actor() is None and a.get_velocity().length() < 5.0:
            garees.append(a)
    garees.sort(key=lambda a: (a.get_actor_location() - ici).length())
    if not garees:
        log("AUCUNE voiture garee")
        return
    # la plus proche dont la voie est libre devant elle : des spheres de 1,1 m de rayon tous les 2 m, de 4 a 40 m devant le centre, a 1,3 m
    # du sol, ne doivent toucher aucun acteur (decor, vehicules de toute classe) ; sinon elle patine contre un obstacle
    types = [getattr(unreal.ObjectTypeQuery, "OBJECT_TYPE_QUERY%d" % i) for i in range(1, 7)]
    def degagee(a):
        l, avant = a.get_actor_location(), a.get_actor_forward_vector()
        for d in range(400, 4001, 200):
            touches = unreal.SystemLibrary.sphere_overlap_actors(monde, l + avant * float(d) + unreal.Vector(0.0, 0.0, 130.0), 110.0, types, None, [a])
            if touches:
                return False
        return True
    libres = [a for a in garees if degagee(a)]
    log("%d voiture(s) garee(s) sur %d ont la voie libre devant elles" % (len(libres), len(garees)))
    v = (libres or garees)[0]
    etat["voiture"] = v
    l = v.get_actor_location()
    # a 1,2 m de la carrosserie, cote conducteur (a gauche) : la demi-largeur d'une voiture fait environ 95 cm
    place = l - v.get_actor_right_vector() * 215.0 + unreal.Vector(0.0, 0.0, 110.0)
    moi.set_actor_location(place, False, True)
    regarder_voiture(monde, pc)
    log("pose a cote de %s (elle etait a %.0f m ; %d voitures sans conducteur a l'arret)" % (v.get_name(), (l - ici).length() / 100.0, len(garees)))


PLAN = [
    (6.0, console("HotPoint.MenusPack.Memoriser")),
    (0.5, poser_pres_d_une_voiture), (1.5, regarder_voiture),
    (0.5, etat_joueur("a pied, devant la voiture garee")), (0.1, console("shot showui")),
    (0.5, console("HotPoint.JoueurPack.Touche E tenir")),
    (1.0, console("shot showui")), (0.2, etat_joueur("E tenue depuis 1,2 s")),
    (1.4, console("HotPoint.JoueurPack.Touche E lacher")),
    (0.6, etat_joueur("apres 2,6 s de E : au volant ?")), (0.6, console("shot showui")),
    (0.3, console("HotPoint.JoueurPack.Touche W tenir")),
    (1.2, etat_joueur("apres 1,2 s de gaz")), (0.1, console("shot showui")),
    (0.2, console("HotPoint.JoueurPack.Touche W lacher")), (0.1, console("HotPoint.JoueurPack.Chaleur apres le vol de la voiture")),
    (0.1, console("HotPoint.JoueurPack.Touche S tenir")), (3.5, console("HotPoint.JoueurPack.Touche S lacher")),
    (0.1, console("HotPoint.JoueurPack.Touche SpaceBar tenir")), (2.5, console("HotPoint.JoueurPack.Touche SpaceBar lacher")),
    (0.3, etat_joueur("voiture freinee")),
    (0.3, console("HotPoint.JoueurPack.Touche E")),
    (1.5, etat_joueur("1,5 s apres E au volant : descendu ?")), (0.1, console("shot showui")),
    (0.3, console("HotPoint.JoueurPack.Arme 0")),
    (2.5, etat_joueur("2,5 s apres avoir demande le fusil")), (0.1, console("shot showui")),
    (0.2, console("HotPoint.JoueurPack.Touche A tenir")), (0.25, console("HotPoint.JoueurPack.Touche A lacher")),
    (0.5, etat_joueur("apres un pas de cote")),
    # il remonte : la voiture n'est plus garee, un appui suffit
    (0.2, regarder_voiture), (0.6, etat_joueur("devant la voiture libre")), (0.1, console("shot showui")),
    (0.3, console("HotPoint.JoueurPack.Touche E")),
    (1.2, etat_joueur("1,2 s apres un appui sur E : au volant ?")),
    (0.3, console("HotPoint.JoueurPack.Touche W tenir")),
    (2.0, etat_joueur("en roulant")),
    (0.1, console("HotPoint.JoueurPack.Touche E")),
    (0.1, console("HotPoint.JoueurPack.Touche W lacher")),
    (1.5, etat_joueur("1,6 s apres E en roulant : saute ?")), (0.1, console("shot showui")),
    (2.0, etat_joueur("3,6 s apres le saut")),
    (0.3, console("HotPoint.MenusPack.Remettre")), (0.5, console("quit")),
]


def tic(dt):
    monde = unreal.find_object(None, VILLE)
    if monde is None:
        return
    try:
        pc = unreal.GameplayStatics.get_player_controller(monde, 0)
        if pc is None or pc.get_controlled_pawn() is None:
            return
        if etat["t"] is None:
            etat["t"] = 0.0
            log("DEPART : %d etapes" % len(PLAN))
            return
        etat["t"] += dt
        while etat["i"] < len(PLAN) and etat["t"] >= PLAN[etat["i"]][0]:
            attente, action = PLAN[etat["i"]]
            etat["t"] -= attente
            etat["i"] += 1
            action(monde, pc)
        if etat["i"] >= len(PLAN) and "fin" not in etat["fait"]:
            etat["fait"].add("fin")
            log("FINI")
            unreal.unregister_slate_post_tick_callback(etat["h"])
    except Exception as e:
        etat["erreurs"] += 1
        if etat["erreurs"] <= 5:
            unreal.log_error("TJ1 CTRL VOITURE : erreur : %s" % e)
        if etat["erreurs"] > 30:
            unreal.unregister_slate_post_tick_callback(etat["h"])
            cmd(monde, "quit")


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
