# 08.19 et 08.21 (06/12, session Developpement) : SONDE d'un client du BANC « serveur dedie + 14 joueurs + 7 IA » (fiche 08 (n)).
#   .\Tools\joueur\banc_14.ps1 -Joueurs 14 -Retard 100 -Pertes 1 -Dossier banc_14
# Le numero du client (-TJ1Role=clientN) donne son activite :
#   client 2           : TRICHEUR des voitures (08.21) : monter a plus de 30 m, 20 demandes par seconde pendant 3 s, puis il monte
#                        honnetement, envoie des touches hors bornes (gaz 5, volant 9) pendant 3 s et teleporte sa voiture de 50 m chez lui ;
#   N % 3 == 0         : TIREUR : vise le joueur le plus proche, un coup toutes les 0,5 s, quelques pas toutes les 5 s ;
#   N % 3 == 1 (N > 1) : CONDUCTEUR : va a la voiture la plus proche, tient E, roule en zigzag ;
#   sinon (et client 1): MARCHEUR : marche, change de direction toutes les 3 s.
# Chaque seconde : images par seconde (moyenne, plus longue image) et, au volant, l'ecart de la voiture a celle du serveur.
# Fin : quand banc_14.ps1 pose le fichier « fin_banc » dans le dossier de l'essai (ou au bout de 20 min).
import os
import random
import re

import unreal

LIGNE = unreal.SystemLibrary.get_command_line()
_r = re.search(r"-TJ1Role=client(\d+)", LIGNE)
NUMERO = int(_r.group(1)) if _r else 1
ROLE = "client%d" % NUMERO
_m = re.search(r"-TJ1Dossier=(\S+)", LIGNE)
DOSSIER = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "Claude", "TJ1", _m.group(1) if _m else "banc_14")
FIN_FICHIER = os.path.join(DOSSIER, "fin_banc")
VILLE = "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"
PERSO = "/Game/RPG_Engine/Character/Blueprints/BP_RPG_Character.BP_RPG_Character_C"
TIR = "HotPoint.JoueurPack.Touche LeftMouseButton"
if NUMERO == 2:
    ACTIVITE = "TRICHEUR"
elif NUMERO % 3 == 0:
    ACTIVITE = "TIREUR"
elif NUMERO % 3 == 1 and NUMERO > 1:
    ACTIVITE = "CONDUCTEUR"
else:
    ACTIVITE = "MARCHEUR"
etat = {"debut": None, "fait": set(), "erreurs": 0, "duree": 0.0, "seconde": 0.0, "images": 0, "pire": 0.0, "somme": 0.0,
        "prochain_tir": 0.0, "cap": random.uniform(0.0, 360.0), "prochain_cap": 0.0, "volant": 0, "prochain_volant": 0.0,
        "e_tenu": None, "tirs": 0, "w": False}
random.seed(NUMERO)


def log(t):
    unreal.log_warning("TJ1 RESEAU %s : %s" % (ROLE, t))


def cmd(monde, c):
    unreal.SystemLibrary.execute_console_command(monde, c)


def une_fois(cle):
    if cle in etat["fait"]:
        return False
    etat["fait"].add(cle)
    return True


def distance(a, b):
    p, q = a.get_actor_location(), b.get_actor_location()
    return ((p.x - q.x) ** 2 + (p.y - q.y) ** 2) ** 0.5


def joueurs(monde):
    classe = unreal.load_class(None, PERSO)
    return list(unreal.GameplayStatics.get_all_actors_of_class(monde, classe)) if classe else []


def voitures(monde):
    classe = unreal.load_class(None, "/Script/HotPoint.HotPointVoiture")
    return list(unreal.GameplayStatics.get_all_actors_of_class(monde, classe)) if classe else []


def regarder(pc, depuis, cible, dz=15.0):
    c = cible.get_actor_location()
    try:
        d = pc.get_editor_property("player_camera_manager").get_camera_location()
    except Exception:
        d = depuis.get_actor_location()
    pc.set_control_rotation(unreal.MathLibrary.find_look_at_rotation(d, unreal.Vector(c.x, c.y, c.z + dz)))


def touche(monde, nom, tenir):
    cmd(monde, "HotPoint.JoueurPack.Touche %s %s" % (nom, "tenir" if tenir else "lacher"))


def marcher(moi, cap):
    v = unreal.MathLibrary.get_forward_vector(unreal.Rotator(0.0, 0.0, cap))
    moi.add_movement_input(unreal.Vector(v.x, v.y, 0.0), 1.0, False)


def au_volant(moi):
    return moi is not None and "Voiture" in moi.get_class().get_name()


def aller_et_monter(monde, pc, moi, t, cle):
    """Va a la voiture libre la plus proche et tient E (2 s de vol pour une voiture garee) ; vrai une fois au volant."""
    if au_volant(moi):
        if etat["e_tenu"] is not None:
            touche(monde, "E", False)
            log("t+%.1f AU VOLANT de %s" % (t, moi.get_name()))
            etat["e_tenu"] = None
        return True
    vs = [v for v in voitures(monde) if not unreal.HotPointPackJoueur.joueur_au_volant(v)] if hasattr(unreal.HotPointPackJoueur, "joueur_au_volant") else voitures(monde)
    if not vs:
        return False
    v = min(vs, key=lambda x: distance(moi, x))
    if distance(moi, v) > 220.0:
        p = v.get_actor_location() - moi.get_actor_location()
        moi.add_movement_input(unreal.Vector(p.x, p.y, 0.0), 1.0, False)
        return False
    regarder(pc, moi, v, -40.0)
    if etat["e_tenu"] is None:
        touche(monde, "E", True)
        etat["e_tenu"] = t
    elif t - etat["e_tenu"] > 4.0:
        # rien n'est venu : on relache et on recommence (voiture prise par un autre, mauvaise visee)
        touche(monde, "E", False)
        etat["e_tenu"] = None
    return False


def conduire(monde, t):
    if not etat["w"]:
        touche(monde, "W", True)
        etat["w"] = True
    if t >= etat["prochain_volant"]:
        etat["prochain_volant"] = t + 2.0
        for nom in ("A", "D"):
            touche(monde, nom, False)
        etat["volant"] = (etat["volant"] + 1) % 3
        if etat["volant"] == 1:
            touche(monde, "D", True)
        elif etat["volant"] == 2:
            touche(monde, "A", True)


def pas(monde, dt):
    etat["duree"] += dt
    pc = unreal.GameplayStatics.get_player_controller(monde, 0)
    moi = pc.get_controlled_pawn() if pc else None
    if moi is None:
        return
    if etat["debut"] is None:
        etat["debut"] = etat["duree"]
        log("DEPART : activite %s, pion %s" % (ACTIVITE, moi.get_name()))
        cmd(monde, "HotPoint.JoueurPack.Arme 0")
        # chaque tir tire ici est ecrit (lignes « TJ1 RESEAU joueur : TIR MODELE ») : le bilan les compare aux tirs juges par le serveur
        cmd(monde, "HotPoint.JoueurPack.JournalReseau 3")
    t = etat["duree"] - etat["debut"]
    # images par seconde : chaque appel est une image du jeu
    etat["images"] += 1
    etat["somme"] += dt
    etat["pire"] = max(etat["pire"], dt)
    if t >= etat["seconde"] + 1.0:
        ips = etat["images"] / max(etat["somme"], 1e-6)
        ecart = unreal.HotPointPackJoueur.ecart_voiture_de(moi) if au_volant(moi) else "aucune"
        log("t+%.1f BANC images/s %.1f, plus longue image %.1f ms ; activite %s ; pion %s ; tirs envoyes %d ; voiture : %s" % (
            t, ips, etat["pire"] * 1000.0, ACTIVITE, moi.get_class().get_name(), etat["tirs"], ecart))
        etat["seconde"] = t
        etat["images"] = 0
        etat["somme"] = 0.0
        etat["pire"] = 0.0
    if os.path.exists(FIN_FICHIER) or t > 1200.0:
        if une_fois("fin"):
            for nom in ("W", "A", "D", "E"):
                touche(monde, nom, False)
            log("t+%.1f FINI (%s)" % (t, "fin du banc" if os.path.exists(FIN_FICHIER) else "20 min"))
            unreal.unregister_slate_post_tick_callback(etat["h"])
            cmd(monde, "quit")
        return
    # l'arme : une demande faite avant que le serveur ait donne le kit est perdue (aucune arme : demande annulee) ; redemandee 3 fois
    for quand in (6.0, 10.0, 14.0):
        if t >= quand and une_fois("arme%d" % quand):
            cmd(monde, "HotPoint.JoueurPack.Arme 0")
    if t < 8.0:
        return
    autres = [j for j in joueurs(monde) if j != moi]
    if ACTIVITE == "MARCHEUR":
        if t >= etat["prochain_cap"]:
            etat["prochain_cap"] = t + 3.0
            etat["cap"] = random.uniform(0.0, 360.0)
        marcher(moi, etat["cap"])
    elif ACTIVITE == "TIREUR":
        if autres:
            cible = min(autres, key=lambda j: distance(moi, j))
            regarder(pc, moi, cible)
            # comme une main : la visée tourne d'un coup vers une nouvelle cible, puis 0,3 s avant de tirer (le serveur, qui voit la
            # visée avec le retard du reseau, refuse un tir dont la visee annoncee est loin de la sienne)
            if etat.get("cible") != cible.get_name():
                etat["cible"] = cible.get_name()
                etat["vise_depuis"] = t
            if t >= etat["prochain_tir"] and t - etat["vise_depuis"] >= 0.3:
                etat["prochain_tir"] = t + 0.5
                cmd(monde, TIR)
                etat["tirs"] += 1
            if int(t) % 5 < 2:
                marcher(moi, etat["cap"])
    elif ACTIVITE == "CONDUCTEUR":
        if aller_et_monter(monde, pc, moi, t, "monter"):
            conduire(monde, t)
    elif ACTIVITE == "TRICHEUR":
        # 08.21 : a pied d'abord : monter a plus de 30 m, puis 20 demandes par seconde pendant 3 s (toutes refusees : portee)
        if t >= 12.0 and une_fois("loin"):
            cmd(monde, "HotPoint.Voiture.TricheMonterLoin")
            log("t+%.1f TRICHEUR : monter dans une voiture a plus de 30 m" % t)
        if 16.0 <= t < 19.0 and not au_volant(moi):
            n = int((t - 16.0) * 20.0)
            if une_fois("rafale%d" % n):
                cmd(monde, "HotPoint.Voiture.TricheMonterLoin")
            if n == 59 and une_fois("rafale_fin"):
                log("t+%.1f TRICHEUR : 60 demandes de monter envoyees en 3 s" % t)
        if t < 20.0:
            return
        if not aller_et_monter(monde, pc, moi, t, "monter"):
            return
        if "au_volant_t" not in etat:
            etat["au_volant_t"] = t
        tv = t - etat["au_volant_t"]
        conduire(monde, t)
        if 6.0 <= tv < 9.0:
            n = int((tv - 6.0) * 10.0)
            if une_fois("entrees%d" % n):
                cmd(monde, "HotPoint.Voiture.TricheEntrees")
            if n == 29 and une_fois("entrees_fin"):
                log("t+%.1f TRICHEUR : 30 envois de touches hors bornes (gaz 5, volant 9) en 3 s" % t)
        if tv >= 15.0 and une_fois("teleporte"):
            p = moi.get_actor_location()
            cmd(monde, "HotPoint.Voiture.TricheTeleporter")
            q = moi.get_actor_location()
            log("t+%.1f TRICHEUR : voiture teleportee chez moi de (%.0f %.0f) a (%.0f %.0f)" % (t, p.x, p.y, q.x, q.y))
            etat["teleporte_de"] = (p.x, p.y, t)
        if "teleporte_de" in etat and t - etat["teleporte_de"][2] <= 6.0 and t >= etat.get("prochain_suivi", 0.0):
            etat["prochain_suivi"] = t + 0.5
            q = moi.get_actor_location()
            log("t+%.1f TRICHEUR : ma voiture chez moi en (%.0f %.0f), a %.0f m de la place avant la triche ; %s" % (
                t, q.x, q.y, ((q.x - etat["teleporte_de"][0]) ** 2 + (q.y - etat["teleporte_de"][1]) ** 2) ** 0.5 / 100.0,
                unreal.HotPointPackJoueur.ecart_voiture_de(moi)))


def tic(dt):
    monde = unreal.find_object(None, VILLE)
    if monde is None:
        return
    try:
        pas(monde, dt)
    except Exception as e:
        etat["erreurs"] += 1
        if etat["erreurs"] <= 6:
            unreal.log_error("TJ1 RESEAU %s : erreur : %s" % (ROLE, e))
        if etat["erreurs"] > 200:
            unreal.unregister_slate_post_tick_callback(etat["h"])
            cmd(monde, "quit")


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge (activite %s)" % ACTIVITE)
