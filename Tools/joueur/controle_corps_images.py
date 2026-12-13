# Session Joueur (TJ1, 16/11) : BANC D'ESSAI DU SAUT : les ANIMATIONS image par image, en jeu seul, sans fenetre.
#   .\Tools\joueur\controle.ps1 -Script controle_corps_images -Dossier corps_images -Images 60
#   .\Tools\joueur\planche_saut.ps1 -Dossier corps_images            (une planche par sequence, a regarder)
#   .\Tools\joueur\planche_zoom.ps1 -Dossier corps_images -Serie "saut sur place, cible" -De 0.5 -A 1.2 -Sortie cible   (un morceau, agrandi)
#   python -I -B Tools\joueur\bilan_reception.py corps_images        (contact, debout, pose au contact, recharges, tirs, mise en joue)
# Le jeu est ralenti 4 fois (slomo 0.25) pendant chaque saut, et une capture est prise tous les 0,12 s vrais (0,03 s de jeu).
# La camera est mise de PROFIL (perpendiculaire a la chaussee) : le saut en courant se fait avec la touche D (pas de cote vu de la camera).
# Chaque capture est annoncee au journal, avec la hauteur de la tete et des deux pieds par rapport au centre du joueur (la pose, en chiffres) :
#   « TJ1 IMAGES : image N | sequence | temps de jeu | hauteur | vitesse verticale | tete | pied gauche | pied droit »
# Sequences : « d'origine » puis « cible » : saut sur place, saut en courant (series assez longues pour voir le joueur se relever) ;
# en « cible » : double saut ; puis, FUSIL EN MAIN, en « cible » : saut sur place, saut en tirant, saut en rechargeant.
# Mesures en temps vrai (jeu a vitesse normale), lignes « TJ1 IMAGES : MESURE | ... » :
#   - RECHARGE au sol puis en l'air : duree de l'etat de recharge du pack (a comparer a la table Data/Armes.csv) ;
#   - TIR tenu 0,6 s au sol puis en l'air : munitions avant et apres (la cadence de tir) ;
#   - VISEE : champ de vision image par image apres le clic droit, au sol puis en l'air.
import re

import unreal

VILLE = "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"
MAIN = "/Game/RPG_Engine/Character/Blueprints/Components/BP_MainComponent.BP_MainComponent_C"
RALENTI = 0.25
PAS_VRAI = 0.12
etat = {"t": None, "i": 0, "erreurs": 0, "fait": set(), "moi": None, "place": None, "cap": 0.0, "n": 0, "serie": None, "visee": None, "suivi": None, "corps": None}


def log(t):
    unreal.log_warning("TJ1 IMAGES : " + t)


def cmd(monde, c):
    unreal.SystemLibrary.execute_console_command(monde, c)


def console(c):
    return lambda monde, pc: cmd(monde, c)


def touche(nom, mot=""):
    return console(("HotPoint.JoueurPack.Touche %s %s" % (nom, mot)).strip())


def composant(pion):
    return pion.get_component_by_class(unreal.load_class(None, MAIN))


def etats(pion):
    try:
        texte = composant(pion).get_editor_property("GameplayTagsContainer").export_text()
    except Exception:
        return set()
    return set(x.replace("CharacterStates.", "") for x in re.findall(r'TagName="([^"]+)"', texte))


def munitions(pion):
    try:
        comp = composant(pion)
        i = comp.get_editor_property("WeaponInHandsIndex")
        armes = comp.get_editor_property("Weapons")
        if isinstance(i, int) and 0 <= i < len(armes):
            champs = re.findall(r"(\w*(?:ammo|quantity|clip)\w*?)_\d+_[0-9A-F]{32}=(-?[0-9.]+)", armes[i].export_text(), re.I)
            return ";".join("%s=%s" % (c, v) for c, v in champs)[:160]
    except Exception as e:
        return "illisible (%s)" % str(e)[:60]
    return "pas d'arme en main"


def corps_anime(moi):
    """Le maillage anime du joueur qui porte les os des pieds (une fois)."""
    if etat["corps"] is None:
        etat["corps"] = False
        for c in moi.get_components_by_class(unreal.SkeletalMeshComponent):
            try:
                if c.get_anim_instance() is not None and c.does_socket_exist("foot_l") and c.does_socket_exist("head"):
                    etat["corps"] = c
                    log("corps anime : %s (%s)" % (c.get_name(), c.get_anim_instance().get_class().get_name()))
                    break
            except Exception:
                pass
        if etat["corps"] is False:
            log("corps anime : INTROUVABLE (pas d'os head / foot_l) : la pose ne sera pas chiffree")
    return etat["corps"]


def pose(moi):
    c = corps_anime(moi)
    if not c:
        return "tete ? | pied gauche ? | pied droit ?"
    z = moi.get_actor_location().z
    return "tete %.0f cm | pied gauche %.0f cm | pied droit %.0f cm" % (
        c.get_socket_location("head").z - z, c.get_socket_location("foot_l").z - z, c.get_socket_location("foot_r").z - z)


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
        log("AUCUNE voie libre")
        etat["place"] = ici
        return
    v = libres[0]
    etat["place"] = v.get_actor_location() + v.get_actor_forward_vector() * 1200.0 + unreal.Vector(0.0, 0.0, 60.0)
    etat["cap"] = v.get_actor_rotation().yaw
    log("place choisie : 12 m devant %s, cap %.0f" % (v.get_name(), etat["cap"]))
    reposer(monde, pc)


def reposer(monde, pc):
    etat["moi"].set_actor_location(etat["place"], False, True)
    # de profil : la droite de la camera est le sens de la chaussee
    pc.set_control_rotation(unreal.Rotator(0.0, -32.0, etat["cap"] - 90.0))


def serie(nom, nombre):
    """Commence une serie de captures : une tous les PAS_VRAI s vrais, annoncee au journal avec le temps de jeu ecoule."""
    def f(monde, pc):
        etat["serie"] = {"nom": nom, "reste": nombre, "attente": 0.0, "t_jeu": 0.0}
    return f


def visee(nom, duree):
    """Suit le champ de vision de la camera pendant `duree` s vraies (jeu a vitesse normale) : la mise en joue."""
    def f(monde, pc):
        etat["visee"] = {"nom": nom, "reste": duree, "t": 0.0, "releve": []}
    return f


def fin_visee(v):
    r = v["releve"]
    if len(r) < 3:
        log("MESURE | VISEE | %s | PAS DE RELEVE" % v["nom"])
        return
    f0, f1 = r[0][1], r[-1][1]
    if abs(f1 - f0) < 0.5:
        log("MESURE | VISEE | %s | champ de vision %.1f -> %.1f | INCHANGE (pas de mise en joue vue par la camera)" % (v["nom"], f0, f1))
        return
    t90 = next((t for t, f in r if abs(f - f0) >= 0.9 * abs(f1 - f0)), r[-1][0])
    log("MESURE | VISEE | %s | champ de vision %.1f -> %.1f | 90 %% du chemin a %.3f s | %d releves" % (v["nom"], f0, f1, t90, len(r)))


def mise_en_joue(nom, en_l_air):
    """Clic droit tenu, au sol ou 0,05 s apres un saut, en temps vrai ; le champ de vision est releve a chaque image pendant 0,6 s."""
    f = [(0.6, console("slomo 1")), (0.4, reposer), (1.2, touche("RightMouseButton", "lacher"))]
    if en_l_air:
        f += [(0.5, touche("SpaceBar")), (0.05, visee(nom, 0.6)), (0.0, touche("RightMouseButton", "tenir"))]
    else:
        f += [(0.5, visee(nom, 0.6)), (0.0, touche("RightMouseButton", "tenir"))]
    return f + [(1.3, touche("RightMouseButton", "lacher"))]


def suivre_recharge(nom):
    """Suit l'etat de recharge du pack (temps vrai) : sa duree, du premier instant vu au dernier."""
    def f(monde, pc):
        etat["suivi"] = {"nom": nom, "t": 0.0, "debut": None, "fin": None, "reste": 5.0}
    return f


def recharge(nom, en_l_air):
    f = [(0.6, console("slomo 1")), (0.4, reposer), (1.0, console("HotPoint.JoueurPack.Touche LeftMouseButton")), (0.5, console("HotPoint.JoueurPack.Touche LeftMouseButton"))]
    if en_l_air:
        return f + [(0.8, suivre_recharge(nom)), (0.0, touche("SpaceBar")), (0.05, touche("R")), (5.2, reposer)]
    return f + [(0.8, suivre_recharge(nom)), (0.05, touche("R")), (5.2, reposer)]


def dire_munitions(texte):
    return lambda monde, pc: log("MESURE | TIR | %s | munitions : %s" % (texte, munitions(etat["moi"])))


def tir_tenu(nom, en_l_air):
    """Tir tenu 0,6 s (temps vrai), au sol ou en l'air : les munitions avant et apres donnent le nombre de balles parties."""
    f = [(0.6, console("slomo 1")), (0.4, reposer), (1.2, dire_munitions(nom + ", avant"))]
    if en_l_air:
        f += [(0.0, touche("SpaceBar")), (0.04, touche("LeftMouseButton", "tenir"))]
    else:
        f += [(0.04, touche("LeftMouseButton", "tenir"))]
    return f + [(0.6, touche("LeftMouseButton", "lacher")), (0.8, dire_munitions(nom + ", apres"))]


def sequence(reglage, nom_reglage, quoi, suffixe="", nombre=None):
    """Les etapes d'une sequence filmee ; les attentes sont en secondes vraies."""
    titre = "%s, %s%s" % (quoi, nom_reglage, suffixe)
    debut = [(1.0, console("HotPoint.JoueurPack.Corps %d %s" % (reglage, nom_reglage))), (0.6, reposer), (1.2, console("slomo 1"))]
    n = nombre or (70 if reglage == 0 else 56)          # assez long pour voir le joueur se relever : 2,1 s et 1,7 s de jeu
    if quoi == "saut sur place":
        return debut + [(0.3, console("slomo %s" % RALENTI)), (0.3, serie(titre, n)), (0.01, touche("SpaceBar")), (n * PAS_VRAI + 0.5, console("slomo 1"))]
    if quoi == "saut en courant":
        # la touche est tenue jusqu'a la fin de la serie (comme les planches precedentes) : la reception en mouvement
        return debut + [(0.3, touche("D", "tenir")), (1.3, console("slomo %s" % RALENTI)), (0.2, serie(titre, n)), (0.01, touche("SpaceBar")),
                        (n * PAS_VRAI + 0.5, touche("D", "lacher")), (0.1, console("slomo 1"))]
    if quoi == "double saut":
        return debut + [(0.3, console("slomo %s" % RALENTI)), (0.3, serie(titre, 58)), (0.01, touche("SpaceBar")), (1.2, touche("SpaceBar")), (7.4, console("slomo 1"))]
    if quoi == "saut en tirant":
        # fusil en main, tir tenu 0,05 s de jeu apres l'appui du saut, jusqu'apres la reception
        return debut + [(0.3, console("slomo %s" % RALENTI)), (0.3, serie(titre, 42)), (0.01, touche("SpaceBar")), (0.2, touche("LeftMouseButton", "tenir")),
                        (4.4, touche("LeftMouseButton", "lacher")), (1.0, console("slomo 1"))]
    if quoi == "saut en rechargeant":
        # le chargeur n'est plus plein (sequence precedente) : recharge demandee 0,05 s de jeu apres l'appui du saut
        return debut + [(0.3, console("slomo %s" % RALENTI)), (0.3, serie(titre, 42)), (0.01, touche("SpaceBar")), (0.2, touche("R")), (5.4, console("slomo 1")), (2.5, reposer)]
    return debut


PLAN = [(6.0, console("HotPoint.MenusPack.Memoriser")), (0.5, choisir_la_place), (1.0, console("HotPoint.JoueurPack.Corps"))]
for _r, _n in ((0, "d origine"), (2, "cible")):
    for _q in ("saut sur place", "saut en courant"):
        PLAN += sequence(_r, _n, _q)
PLAN += sequence(2, "cible", "double saut")
# fusil en main : le saut simple, puis le tir et la recharge en l'air (un geste joue par-dessus le saut)
PLAN += [(0.5, console("HotPoint.JoueurPack.Arme 0")), (2.5, reposer)]
PLAN += sequence(2, "cible", "saut sur place", ", fusil en main") + sequence(0, "d origine", "saut sur place", ", fusil en main")
PLAN += sequence(2, "cible", "saut en tirant") + sequence(2, "cible", "saut en rechargeant")
# mesures en temps vrai, en « cible »
PLAN += [(3.0, console("HotPoint.JoueurPack.Corps 2 cible"))]
PLAN += recharge("au sol", False) + recharge("en l air", True) + recharge("au sol (2e)", False) + recharge("en l air (2e)", True)
PLAN += tir_tenu("au sol", False) + tir_tenu("en l air", True) + tir_tenu("au sol (2e)", False) + tir_tenu("en l air (2e)", True)
PLAN += mise_en_joue("au sol", False) + mise_en_joue("en l air", True)
PLAN += [(0.5, console("slomo 1")), (0.3, console("HotPoint.JoueurPack.Corps 0 retour")), (0.6, console("HotPoint.MenusPack.Remettre")), (0.5, console("quit"))]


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
        s = etat["serie"]
        if s is not None:
            s["attente"] -= dt
            s["t_jeu"] += dt * RALENTI
            if s["attente"] <= 0.0:
                s["attente"] += PAS_VRAI
                etat["n"] += 1
                moi = etat["moi"]
                log("image %d | %s | %.2f s | hauteur %.0f cm | vitesse verticale %.0f cm/s | %s" % (
                    etat["n"], s["nom"], s["t_jeu"], moi.get_actor_location().z - etat["place"].z + 60.0, moi.get_velocity().z, pose(moi)))
                cmd(monde, "shot showui")
                s["reste"] -= 1
                if s["reste"] <= 0:
                    etat["serie"] = None
        v = etat["visee"]
        if v is not None:
            v["releve"].append((v["t"], pc.player_camera_manager.get_fov_angle()))
            v["t"] += dt
            v["reste"] -= dt
            if v["reste"] <= 0.0:
                etat["visee"] = None
                fin_visee(v)
        u = etat["suivi"]
        if u is not None:
            en_recharge = "Weapons.Reload" in etats(etat["moi"])
            if en_recharge and u["debut"] is None:
                u["debut"] = u["t"]
            if u["debut"] is not None and not en_recharge and u["fin"] is None:
                u["fin"] = u["t"]
            u["t"] += dt
            u["reste"] -= dt
            if u["reste"] <= 0.0 or u["fin"] is not None:
                etat["suivi"] = None
                if u["debut"] is None:
                    log("MESURE | RECHARGE | %s | JAMAIS VUE en 5 s" % u["nom"])
                elif u["fin"] is None:
                    log("MESURE | RECHARGE | %s | commencee a %.2f s, PAS FINIE en 5 s" % (u["nom"], u["debut"]))
                else:
                    log("MESURE | RECHARGE | %s | duree %.2f s (de %.2f a %.2f s apres la demande)" % (u["nom"], u["fin"] - u["debut"], u["debut"], u["fin"]))
        while etat["i"] < len(PLAN) and etat["t"] >= PLAN[etat["i"]][0]:
            attente, action = PLAN[etat["i"]]
            etat["t"] -= attente
            etat["i"] += 1
            action(monde, pc)
        if etat["i"] >= len(PLAN) and "fin" not in etat["fait"]:
            etat["fait"].add("fin")
            log("FINI : %d images" % etat["n"])
            unreal.unregister_slate_post_tick_callback(etat["h"])
    except Exception as e:
        etat["erreurs"] += 1
        if etat["erreurs"] <= 5:
            unreal.log_error("TJ1 IMAGES : erreur : %s" % e)
        if etat["erreurs"] > 30:
            unreal.unregister_slate_post_tick_callback(etat["h"])
            cmd(monde, "quit")


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
