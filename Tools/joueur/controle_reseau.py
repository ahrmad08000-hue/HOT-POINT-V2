# Session Joueur (TJ1, 14/11) : controle de REPLICATION du pack RPG_Engine a deux joueurs, sans fenetre.
#   .\Tools\joueur\controle.ps1 -Script controle_reseau -Role serveur -SansAttendre ...   puis   ... -Role client
# Le meme script tourne chez le serveur (en ecoute) et chez le client ; chacun ecrit ce qu'IL voit (lignes « TJ1 RESEAU »), aux memes
# instants comptes depuis le moment ou il voit deux joueurs. Deroule :
#   t+3 a 6   le joueur du serveur avance              -> le client le voit-il bouger ?
#   t+8 a 11  le joueur du client avance               -> le serveur le voit-il bouger ?
#   t+13      chacun prend son arme (molette)          -> chacun voit-il l'arme de l'autre ?
#   t+17      le serveur pose les deux joueurs face a face (6 m) ; t+19 chacun tourne son regard vers l'autre
#   t+21 a 29 le CLIENT vise (depuis sa camera) et tire par a-coups sur le joueur du serveur
#   t+45 a 53 le SERVEUR fait de meme sur le joueur du client
#   en continu, chaque machine ecrit toute variation de vie et toute balle qu'ELLE voit (les deux horloges n'ont pas besoin d'etre accordees)
#   le client ferme a t+75, le serveur a t+95.
# Les entrees sont les vraies actions du pack (injection Enhanced Input), comme dans controle_pack.py.
import math

import unreal

IN = "/Game/RPG_Engine/Inputs/"
ROLE = "client" if "-TJ1Role=client" in unreal.SystemLibrary.get_command_line() else "serveur"
CARTES = ("/Game/RPG_Engine/Map/L_FeaturesOverview_WP.L_FeaturesOverview_WP", "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve")
VIE = ("Health", "Current Health", "CurrentHealth", "HP", "Health Value")
etat = {"t0": None, "t": 0.0, "fait": set(), "tenir": [], "erreurs": 0, "attente": 0.0, "avancer": False, "sous": None, "duree": 0.0}
actions = {}


def log(t):
    unreal.log_warning("TJ1 RESEAU %s : %s" % (ROLE, t))


def cmd(monde, c):
    unreal.SystemLibrary.execute_console_command(monde, c)


def monde_en_cours():
    for c in CARTES:
        m = unreal.find_object(None, c)
        if m is not None:
            return m
    return None


def lire(o, nom):
    try:
        v = o.get_editor_property(nom)
    except Exception:
        return None
    if isinstance(v, unreal.Object):
        return v.get_name()
    return v


def composant(pion):
    classe = unreal.load_class(None, "/Game/RPG_Engine/Character/Blueprints/Components/BP_MainComponent.BP_MainComponent_C")
    return pion.get_component_by_class(classe) if pion and classe else None


def vie(pion):
    comp = composant(pion)
    for n in VIE:
        v = lire(comp, n) if comp else None
        if isinstance(v, (int, float)):
            return "%s=%.1f" % (n, v)
    return "inconnue"


def joueurs(monde):
    classe = unreal.load_class(None, "/Game/RPG_Engine/Character/Blueprints/BP_RPG_Character.BP_RPG_Character_C")
    if classe is None:
        return []
    return sorted(unreal.GameplayStatics.get_all_actors_of_class(monde, classe), key=lambda a: a.get_name())


def moi_et_autre(monde):
    pc = unreal.GameplayStatics.get_player_controller(monde, 0)
    moi = pc.get_controlled_pawn() if pc else None
    autres = [j for j in joueurs(monde) if j != moi]
    return pc, moi, (autres[0] if autres else None)


def decrire(monde, quand):
    pc, moi, autre = moi_et_autre(monde)
    for nom, p in (("MOI", moi), ("L'AUTRE", autre)):
        if p is None:
            log("%s | %s : absent" % (quand, nom))
            continue
        l = p.get_actor_location()
        comp = composant(p)
        corps = [c for c in p.get_components_by_class(unreal.SkeletalMeshComponent) if c.get_name() == "Body"]
        anim = corps[0].get_anim_instance() if corps else None
        maillage = lire(corps[0], "skeletal_mesh_asset") if corps else None
        log("%s | %s %s : place (%.0f ; %.0f ; %.0f), vitesse %.0f cm/s, vie %s, arme en main %s (indice %s, %s), corps %s" % (
            quand, nom, p.get_name(), l.x, l.y, l.z, p.get_velocity().length(), vie(p),
            lire(comp, "WeaponInHandsActor_Ref") if comp else None, lire(comp, "WeaponInHandsIndex") if comp else None,
            lire(comp, "CurrentWeaponClarData") if comp else None, "%s, reciblage %s" % (maillage, lire(anim, "IKRetargeter") if anim else None)))


def charger_actions():
    imc = unreal.load_asset(IN + "IMC_RPG_Engine")
    for m in imc.get_editor_property("default_key_mappings").get_editor_property("mappings"):
        a = m.get_editor_property("action")
        if a:
            actions[a.get_name()] = a


def injecter():
    if not etat["tenir"]:
        return
    if etat["sous"] is None:
        etat["sous"] = unreal.find_object(None, "/Engine/Transient.GameEngine_0:LocalPlayer_0.EnhancedInputLocalPlayerSubsystem_0")
        if etat["sous"] is None:
            log("sous-systeme d'entrees introuvable")
            etat["tenir"] = []
            return
    for nom in etat["tenir"]:
        a = actions.get(nom)
        if a:
            etat["sous"].inject_input_vector_for_action(a, unreal.Vector(1.0, 0.0, 0.0), [], [])


def une_fois(cle):
    if cle in etat["fait"]:
        return False
    etat["fait"].add(cle)
    return True


def regarder(pc, moi, autre):
    cible = autre.get_actor_location()
    cible = unreal.Vector(cible.x, cible.y, cible.z + 15.0)
    depart = moi.get_actor_location()
    try:
        depart = pc.get_editor_property("player_camera_manager").get_camera_location()
    except Exception:
        pass
    pc.set_control_rotation(unreal.MathLibrary.find_look_at_rotation(depart, cible))


suivi = {"vies": {}, "balles": 0, "lignes": 0}


def surveiller(monde, t):
    """En continu : toute variation de vie d'un joueur et toute apparition de balle ou d'impact, vues de CETTE machine."""
    if suivi["lignes"] > 60:
        return
    pc, moi, autre = moi_et_autre(monde)
    for nom, p in (("MOI", moi), ("L'AUTRE", autre)):
        comp = composant(p) if p else None
        v = lire(comp, "Health") if comp else None
        if isinstance(v, (int, float)):
            avant = suivi["vies"].get(nom)
            if avant is not None and abs(v - avant) >= 0.5:
                suivi["lignes"] += 1
                log("VIE de %s : %.1f -> %.1f (t+%.1f)" % (nom, avant, v, t))
            suivi["vies"][nom] = v
    # munitions de l'arme en main de chacun, telles que CETTE machine les connait (pour voir les tirs partir)
    import re
    for nom, p in (("MOI", moi), ("L'AUTRE", autre)):
        comp = composant(p) if p else None
        try:
            i = lire(comp, "WeaponInHandsIndex") if comp else None
            armes = comp.get_editor_property("Weapons") if comp else []
            if isinstance(i, int) and 0 <= i < len(armes):
                texte = armes[i].export_text()
                champs = re.findall(r"(\w*(?:ammo|quantity|clip)\w*?)_\d+_[0-9A-F]{32}=(-?[0-9.]+)", texte, re.I)
                cle = ";".join("%s=%s" % (c, v) for c, v in champs)
                if suivi.get("mun_" + nom) != cle:
                    if suivi["lignes"] <= 60:
                        suivi["lignes"] += 1
                        log("MUNITIONS de %s : %s (t+%.1f)" % (nom, cle[:200] if cle else "aucun champ lisible : " + texte[:160], t))
                    suivi["mun_" + nom] = cle
        except Exception as ex:
            if not suivi.get("mun_err"):
                suivi["mun_err"] = True
                log("munitions illisibles : %s" % str(ex)[:120])
    n = 0
    for a in unreal.GameplayStatics.get_all_actors_of_class(monde, unreal.Actor):
        c = a.get_class().get_name().lower()
        if "bullet" in c or "rocket" in c or "impact" in c or "tracer" in c:
            n += 1
    if n != suivi["balles"]:
        if n > suivi["balles"]:
            suivi["lignes"] += 1
            log("BALLES ou impacts presents : %d (t+%.1f)" % (n, t))
        suivi["balles"] = n


def tic(dt):
    monde = monde_en_cours()
    if monde is None:
        return
    try:
        pas(monde, dt)
    except Exception as e:
        etat["erreurs"] += 1
        if etat["erreurs"] <= 4:
            unreal.log_error("TJ1 RESEAU %s : erreur : %s" % (ROLE, e))
        if etat["erreurs"] > 40:
            unreal.unregister_slate_post_tick_callback(etat["h"])
            cmd(monde, "quit")


def pas(monde, dt):
    etat["duree"] += dt
    pc, moi, autre = moi_et_autre(monde)
    if etat["t0"] is None:
        etat["attente"] -= dt
        if etat["attente"] <= 0:
            etat["attente"] = 5.0
            log("attente : %d joueur(s) du pack dans le monde, mon pion = %s, serveur = %s, apres %.0f s" % (
                len(joueurs(monde)), moi.get_name() if moi else None, unreal.SystemLibrary.is_server(monde), etat["duree"]))
        if etat["duree"] > 720.0:
            log("ABANDON : jamais deux joueurs en 12 minutes")
            unreal.unregister_slate_post_tick_callback(etat["h"])
            cmd(monde, "quit")
            return
        liste = joueurs(monde)
        pret = moi is not None and moi in liste and autre is not None and lire(pc, "LoadingScreen") is None
        if not pret:
            return
        charger_actions()
        if ROLE == "client":
            # signal de depart commun : le client saute quand il est pret ; le serveur demarre son chronometre en le voyant sauter
            moi.jump()
            etat["t0"] = 0.0
            log("DEPART : je suis pret (%.0f s apres le lancement), je saute pour donner le depart" % etat["duree"])
        else:
            if etat.get("base_z") is None:
                etat["base_z"] = autre.get_actor_location().z
                etat["attente_saut"] = 0.0
                log("deux joueurs chez le serveur apres %.0f s ; j'attends le saut du client" % etat["duree"])
            etat["attente_saut"] += dt
            z = autre.get_actor_location().z
            if z > etat["base_z"] + 12.0 or abs(autre.get_velocity().z) > 60.0:
                etat["t0"] = 0.0
                log("DEPART : j'ai vu le client sauter (hauteur +%.0f cm) : le mouvement du client arrive au serveur" % (z - etat["base_z"]))
            elif etat["attente_saut"] > 150.0:
                etat["t0"] = 0.0
                log("DEPART SANS SIGNAL : je n'ai jamais vu le client sauter en 150 s")
        return
    etat["t0"] += dt
    t = etat["t0"]
    injecter()
    if etat["avancer"] and moi:
        moi.add_movement_input(moi.get_actor_forward_vector(), 1.0, False)
    if t >= 2.0 and une_fois("p2"):
        decrire(monde, "t+2 avant tout")
    etat["avancer"] = (ROLE == "serveur" and 3.0 <= t < 6.0) or (ROLE == "client" and 8.0 <= t < 11.0)
    if t >= 7.0 and une_fois("p7"):
        decrire(monde, "t+7 apres la marche du serveur")
    if t >= 12.0 and une_fois("p12"):
        decrire(monde, "t+12 apres la marche du client")
    if 13.0 <= t < 13.12:
        etat["tenir"] = ["IA_Round_MouseWheel"]
    elif 13.12 <= t < 17.0:
        etat["tenir"] = []
    if t >= 16.0 and une_fois("p16"):
        decrire(monde, "t+16 armes prises")
    if t >= 17.0 and une_fois("face"):
        if ROLE == "serveur" and moi and autre:
            base = moi.get_actor_location()
            devant = moi.get_actor_forward_vector()
            autre.set_actor_location(unreal.Vector(base.x + devant.x * 250.0, base.y + devant.y * 250.0, base.z + 20.0), False, True)
            log("le serveur a pose le joueur du client a 2,5 m devant le sien")
    if t >= 19.0 and une_fois("regard") and moi and autre:
        regarder(pc, moi, autre)
        d = (autre.get_actor_location() - moi.get_actor_location()).length() / 100.0
        log("je regarde l'autre, a %.1f m" % d)
    if t >= 20.5 and une_fois("p20"):
        decrire(monde, "t+20 face a face, avant les tirs")
    surveiller(monde, t)
    coup = int(t * 4.0) % 2 == 0
    if 21.0 <= t < 29.0:
        etat["tenir"] = (["IA_RightMouseButton"] + (["IA_LeftMouseButton"] if coup else [])) if ROLE == "client" else []
        if ROLE == "client" and moi and autre:
            regarder(pc, moi, autre)
            if une_fois("tirc"):
                log("le CLIENT commence a tirer sur le joueur du serveur (t+21 a t+29 de son horloge)")
    elif 29.0 <= t < 45.0:
        etat["tenir"] = []
    if t >= 30.0 and une_fois("p30"):
        decrire(monde, "t+30")
    if 45.0 <= t < 53.0:
        etat["tenir"] = (["IA_RightMouseButton"] + (["IA_LeftMouseButton"] if (coup or t >= 49.0) else [])) if ROLE == "serveur" else []
        if ROLE == "serveur" and moi and autre:
            regarder(pc, moi, autre)
            if une_fois("tirs"):
                log("le SERVEUR commence a tirer sur le joueur du client (t+45 a t+53 de son horloge)")
    elif t >= 53.0:
        etat["tenir"] = []
    if t >= 54.0 and une_fois("p54"):
        decrire(monde, "t+54")
    if t >= 56.0 and une_fois("photo"):
        cmd(monde, "shot showui")
        try:
            racine = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Saved/Claude/TJ1/reseau"
            unreal.AutomationLibrary.take_high_res_screenshot(1600, 900, "%s/vue_%s.png" % (racine, ROLE))
        except Exception as ex:
            log("capture haute resolution refusee : %s" % str(ex)[:100])
    if t >= (75.0 if ROLE == "client" else 95.0) and une_fois("fin"):
        log("FINI")
        unreal.unregister_slate_post_tick_callback(etat["h"])
        cmd(monde, "quit")
        try:
            unreal.SystemLibrary.quit_game(monde, pc, unreal.QuitPreference.QUIT, False)
        except Exception:
            pass


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
