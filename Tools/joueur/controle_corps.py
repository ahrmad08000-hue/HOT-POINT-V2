# Session Joueur (TJ1, 15/11) : BANC D'ESSAI DU CORPS, partie A (le personnage du pack), en jeu seul, sans fenetre.
#   .\Tools\joueur\controle.ps1 -Script controle_corps -Dossier corps_A -Images 120        (bilan : bilan_corps.ps1 -Dossier corps_A)
# Pour chaque reglage de Data/Corps.csv (0 d'origine, 1 entre-deux, 2 cible) : saut sur place ; saut en courant ; saut en courant en
# lachant la touche au decollage (freinage en l'air) ; saut sur place puis avancer en l'air (controle en l'air) ; double saut ; elan.
# Avant : depart et arret (acceleration, freinage). Le joueur est pose sur la chaussee, devant une voiture garee a la voie libre sur 40 m,
# et repose au meme endroit avant chaque mesure.
# Le code du jeu mesure chaque saut (lignes « TJ1 CORPS ... SAUT ») ; cette sonde ecrit le reste (lignes « TJ1 CTRL CORPS »).
# 120 images par seconde demandees : une mesure de temps vaut a une image pres (8 ms).
import unreal

VILLE = "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"
etat = {"t": None, "i": 0, "erreurs": 0, "fait": set(), "moi": None, "place": None, "cap": None, "suivi": None, "plan": []}


def log(t):
    unreal.log_warning("TJ1 CTRL CORPS : " + t)


def cmd(monde, c):
    unreal.SystemLibrary.execute_console_command(monde, c)


def console(c):
    return lambda monde, pc: cmd(monde, c)


def touche(nom, mot=""):
    return console(("HotPoint.JoueurPack.Touche %s %s" % (nom, mot)).strip())


def dire(texte):
    return lambda monde, pc: log(texte)


def choisir_la_place(monde, pc):
    moi = pc.get_controlled_pawn()
    etat["moi"] = moi
    ici = moi.get_actor_location()
    types = [getattr(unreal.ObjectTypeQuery, "OBJECT_TYPE_QUERY%d" % i) for i in range(1, 7)]
    garees = [a for a in unreal.GameplayStatics.get_all_actors_of_class(monde, unreal.Pawn)
              if a.get_class().get_name() == "HotPointVoiture" and a.get_controller() is None and a.get_velocity().length() < 5.0]
    garees.sort(key=lambda a: (a.get_actor_location() - ici).length())

    def degagee(a):
        l, avant = a.get_actor_location(), a.get_actor_forward_vector()
        for d in range(400, 4001, 200):
            if unreal.SystemLibrary.sphere_overlap_actors(monde, l + avant * float(d) + unreal.Vector(0.0, 0.0, 130.0), 110.0, types, None, [a]):
                return False
        return True
    libres = [a for a in garees if degagee(a)]
    if not libres:
        log("AUCUNE voie libre : mesures a l'endroit du depart")
        etat["place"] = ici
        etat["cap"] = moi.get_actor_rotation()
        return
    v = libres[0]
    etat["place"] = v.get_actor_location() + v.get_actor_forward_vector() * 700.0 + unreal.Vector(0.0, 0.0, 60.0)
    etat["cap"] = unreal.Rotator(0.0, 0.0, v.get_actor_rotation().yaw)
    log("place choisie : 7 m devant %s (voie libre sur 40 m)" % v.get_name())
    reposer(monde, pc)


def reposer(monde, pc):
    moi = etat["moi"]
    moi.set_actor_location(etat["place"], False, True)
    pc.set_control_rotation(etat["cap"])


def suivre(nom):
    """Commence un releve image par image de la vitesse a plat (depart, arret, elan) ; fini par « fin_suivi »."""
    def f(monde, pc):
        etat["suivi"] = {"nom": nom, "t": 0.0, "points": [], "depart": etat["moi"].get_actor_location()}
    return f


def fin_suivi(monde, pc):
    s = etat["suivi"]
    etat["suivi"] = None
    if not s or not s["points"]:
        return
    vmax = max(v for _, v, _ in s["points"])
    t90 = next((t for t, v, _ in s["points"] if v >= 0.9 * vmax), -1.0)
    # l'arret : du dernier instant a plus de 90 % de la vitesse max au premier instant sous 10 cm/s
    dernier = max((t for t, v, _ in s["points"] if v >= 0.9 * vmax), default=0.0)
    arret = next((t for t, v, _ in s["points"] if t > dernier and v < 10.0), -1.0)
    d_arret = next((d for t, v, d in s["points"] if t > dernier and v < 10.0), -1.0)
    d_dernier = next((d for t, v, d in s["points"] if t >= dernier), 0.0)
    log("%s | vitesse max %.0f cm/s | 90 %% atteints en %.2f s | arret en %.2f s et %.0f cm apres le lacher | distance totale %.0f cm" % (
        s["nom"], vmax, t90, (arret - dernier) if arret >= 0 else -1.0, (d_arret - d_dernier) if d_arret >= 0 else -1.0, s["points"][-1][2]))


def mesures(n, nom):
    return [
        (0.6, console("HotPoint.JoueurPack.Corps %d %s" % (n, nom))),
        (0.6, reposer), (0.8, dire("[%s] saut sur place" % nom)), (0.1, touche("SpaceBar")),
        (2.2, reposer), (0.8, dire("[%s] saut en courant (touche tenue)" % nom)), (0.1, touche("W", "tenir")), (1.3, touche("SpaceBar")), (1.6, touche("W", "lacher")),
        (1.0, reposer), (0.8, dire("[%s] saut en courant, touche lachee au decollage (freinage en l'air)" % nom)), (0.1, touche("W", "tenir")), (1.3, touche("SpaceBar")),
        (0.02, touche("W", "lacher")),
        (2.2, reposer), (0.8, dire("[%s] saut sur place puis avancer en l'air (controle en l'air)" % nom)), (0.1, touche("SpaceBar")), (0.06, touche("W", "tenir")),
        (1.6, touche("W", "lacher")),
        (1.0, reposer), (0.8, dire("[%s] double saut (second appui 0,30 s apres le premier)" % nom)), (0.1, touche("SpaceBar")), (0.30, touche("SpaceBar")),
        (2.8, reposer), (0.8, dire("[%s] elan vers l'avant (MAJ en avancant)" % nom)), (0.1, touche("W", "tenir")), (0.5, suivre("[%s] elan" % nom)), (0.05, touche("LeftShift")),
        (1.2, touche("W", "lacher")), (0.8, fin_suivi),
    ]


PLAN = [
    (6.0, console("HotPoint.MenusPack.Memoriser")), (0.5, choisir_la_place),
    (1.0, console("HotPoint.JoueurPack.Corps")),
    (0.5, suivre("depart et arret a pied (course normale)")), (0.05, touche("W", "tenir")), (2.0, touche("W", "lacher")), (1.5, fin_suivi),
] + mesures(0, "d origine") + mesures(1, "entre-deux") + mesures(2, "cible") + [
    (0.5, console("HotPoint.JoueurPack.Corps 0 retour")),
    (0.5, console("HotPoint.MenusPack.Remettre")), (0.5, console("quit")),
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
        s = etat["suivi"]
        if s is not None and etat["moi"] is not None:
            s["t"] += dt
            v = etat["moi"].get_velocity()
            l = etat["moi"].get_actor_location()
            s["points"].append((s["t"], (v.x * v.x + v.y * v.y) ** 0.5, ((l.x - s["depart"].x) ** 2 + (l.y - s["depart"].y) ** 2) ** 0.5))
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
            unreal.log_error("TJ1 CTRL CORPS : erreur : %s" % e)
        if etat["erreurs"] > 30:
            unreal.unregister_slate_post_tick_callback(etat["h"])
            cmd(monde, "quit")


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
