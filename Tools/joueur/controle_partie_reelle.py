# DA1, lot 0 (28/12) : une vraie partie par le vrai lanceur, joueur d'essai (jamais le profil du createur) : titre, JOUER, lobby, pret,
# ville a pied, voiture garee volee avec E, conduite, sortie, saut a la fin de la partie, bilan. Images et vitesse a chaque etape.
#   .\Tools\joueur\controle.ps1 -Script controle_partie_reelle -Dossier partie_reelle -Lanceur Saved\Claude\UI1\Jouer_essai.bat -LigneEnPlus "-Titre" -Ecran 3440x1440 -Images 0
# (Jouer_essai.bat : Tools\Jouer.bat sans -StableNullID, sinon l'essai ecrirait dans la partie du createur)
import unreal

VILLE = "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"
etat = {"t": None, "i": 0, "h": None, "images": [], "voiture": None, "sauter": 0.0}
GS = unreal.GameplayStatics


def log(t):
    unreal.log_warning("PARTIE REELLE : " + t)


def cmd(monde, texte):
    unreal.SystemLibrary.execute_console_command(monde, texte)


def c(texte):
    return lambda monde: cmd(monde, texte)


def touche(texte):
    return c("HotPoint.JoueurPack.Touche " + texte)


def releve(nom):
    im = sorted(etat["images"])
    etat["images"] = []
    if len(im) > 30:
        log("VITESSE %s : %.0f images/s, p99 %.1f ms, pire %.1f ms (%d images)" % (nom, len(im) / sum(im), im[(99 * len(im) - 1) // 100] * 1000, im[-1] * 1000, len(im)))


def photo(nom):
    def f(monde):
        releve(nom)
        p = GS.get_player_controller(monde, 0).get_controlled_pawn()
        v = p.get_velocity().length() * 0.036 if p else -1
        log("CAPTURE %s | pion %s | %.0f km/h" % (nom, p.get_class().get_name() if p else None, v))
        cmd(monde, "shot showui")
        etat["sauter"] = 1.5   # la capture et son ecriture sur le disque ne comptent pas dans la vitesse
    return f


def portiere(monde):
    pc = GS.get_player_controller(monde, 0)
    p = pc.get_controlled_pawn()
    ici = p.get_actor_location()
    garees = [a for a in GS.get_all_actors_of_class(monde, unreal.Pawn)
              if a.get_class().get_name() == "HotPointVoiture" and a.get_controller() is None and a.get_velocity().length() < 5.0]
    log("%d voitures garees" % len(garees))
    if not garees:
        return
    garees.sort(key=lambda a: (a.get_actor_location() - ici).length())
    types = [getattr(unreal.ObjectTypeQuery, "OBJECT_TYPE_QUERY%d" % i) for i in range(1, 7)]
    libre = lambda a: not any(unreal.SystemLibrary.sphere_overlap_actors(monde, a.get_actor_location() + a.get_actor_forward_vector() * float(k)
                              + unreal.Vector(0, 0, 130), 110.0, types, None, [a, p]) for k in range(400, 4001, 200))
    v = next((a for a in garees[:60] if libre(a)), garees[0])   # la voie libre sur 40 m devant elle
    l, d = v.get_actor_location(), v.get_actor_right_vector()
    p.set_actor_location(unreal.Vector(l.x - d.x * 230, l.y - d.y * 230, l.z + 110), False, True)
    pc.set_control_rotation(unreal.MathLibrary.find_look_at_rotation(p.get_actor_location() + unreal.Vector(0, 0, 60), l))
    etat["voiture"] = v


PLAN = [
    (2.0, photo("titre")), (0.5, c("HotPoint.Lanceur.Touche")), (1.5, c("HotPoint.Lanceur.Touche entree")),
    (4.0, c("HotPoint.Lobby.ArmesOuvertes 0")), (0.5, c("HotPoint.Lobby.Onglet 0")), (3.0, photo("lobby")),
    (0.3, c("HotPoint.Lobby.Demander pret 1")), (12.0, c("HotPoint.Partie.Etat")), (1.0, photo("arrivee en ville")),
    (0.2, touche("W tenir")), (0.2, touche("LeftShift tenir")), (5.0, photo("course a pied")),
    (0.1, touche("LeftShift lacher")), (0.1, touche("W lacher")), (1.0, portiere), (3.0, photo("devant la portiere")),
    (0.2, touche("E tenir")), (5.5, touche("E lacher")), (1.0, photo("au volant")),
    (0.1, touche("W tenir")), (6.0, photo("conduite")), (4.0, photo("conduite 2")), (0.1, touche("W lacher")),
    (0.1, touche("S tenir")), (2.5, touche("S lacher")), (0.3, touche("E tenir")), (0.3, touche("E lacher")), (3.0, photo("descendu")),
    (0.2, c("HotPoint.Partie.Etat")), (0.3, c("HotPoint.Partie.AllerA 2701")), (6.0, photo("fin de partie")), (0.2, c("HotPoint.Partie.Etat")),
    (0.3, c("HotPoint.Lobby.Demander retour")), (6.0, photo("bilan au lobby")),
]


def tic(dt):
    monde = unreal.find_object(None, VILLE)
    pc = GS.get_player_controller(monde, 0) if monde else None
    if pc is None:
        return
    if etat["t"] is None:
        etat["t"] = 0.0
        log("DEPART")
        return
    etat["t"] += dt
    etat["sauter"] -= dt
    if etat["sauter"] <= 0:
        etat["images"].append(dt)
    try:
        if etat["i"] < len(PLAN) and etat["t"] >= PLAN[etat["i"]][0]:
            action = PLAN[etat["i"]][1]
            etat["t"] = 0.0
            etat["i"] += 1
            action(monde)
    except Exception as e:
        log("ERREUR etape %d : %s" % (etat["i"], e))
    if etat["i"] >= len(PLAN) and etat["t"] > 2.0:
        log("FINI")
        unreal.unregister_slate_post_tick_callback(etat["h"])
        cmd(monde, "quit")


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
