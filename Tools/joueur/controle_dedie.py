# Session Joueur (TJ1, 15/11) : ESSAI « SERVEUR DEDIE + 2 CLIENTS » du joueur du pack, sans fenetre (revue du chef, point 3).
#   .\Tools\joueur\essai_serveur_dedie.ps1
# Ce script tourne chez CHAQUE CLIENT (-TJ1Role=client1 ou client2) ; le serveur dedie n'a ni ecran ni script : il ecrit son propre
# journal par notre code (HotPoint.JoueurPack.JournalReseau 1 : lignes « TJ1 RESEAU serveur »). Chaque machine ecrit ce qu'ELLE voit.
# UNE SEULE HORLOGE pour les trois machines : le serveur ecrit « t+0 a l'heure du serveur X » dans son journal (12 s apres avoir vu
# deux joueurs) ; chaque client lit cette ligne dans le journal du serveur (meme PC, meme dossier) et compte sur l'heure du serveur
# que le jeu lui replique. Deroule (t = secondes apres ce t+0) :
#   t+2        etat de depart ; chaque client dit s'il a recu le composant de tir du serveur (UHotPointTirPack)
#   t+3 a 6    le client 1 avance                       -> le serveur et le client 2 le voient-ils bouger ?
#   t+8 a 11   le client 2 avance                       -> le serveur et le client 1 le voient-ils bouger ?
#   t+13       le client 1 prend son PISTOLET, le client 2 son FUSIL (notre commande HotPoint.JoueurPack.Arme, comme les touches 1
#              et 2 ; sans arme a t+15 : second essai par la molette du pack)   -> chacun voit-il l'arme de l'autre ?
#   t+17       LE SERVEUR pose le 2e joueur a 2,5 m devant le 1er
#   t+19       chacun tourne son regard vers l'autre ; t+20 : etat et place du corps visible de chacun
#   t+20 a 22,2 le client 1 tire au pistolet SUR le client 2, 8 appuis par seconde (l'autre sens ; 12 points par balle), puis recharge
#   t+24 a 36  le client 2 vise le client 1 et tire au fusil : 3 s par a-coups puis 9 s de tir continu (chargeur, recharge, suite)
#              (visee vue par l'autre ? degats decides par le serveur ? vie ? chaleur ? corps deplace chez le tireur seulement ?)
#   t+34, t+50 chaleur de chacun (HotPoint.JoueurPack.Chaleur : notre etat de joueur replique) ; capture ;
#   t+51 un joueur mort clique sur le bouton de reapparition de la base, t+55 releve ; fin a t+57.
# Les entrees sont les vraies actions du pack (injection Enhanced Input).
import os
import re

import time

import unreal

IN = "/Game/RPG_Engine/Inputs/"
LIGNE = unreal.SystemLibrary.get_command_line()
ROLE = "client2" if "-TJ1Role=client2" in LIGNE else "client1"
_m = re.search(r"-TJ1Dossier=(\S+)", LIGNE)
JOURNAL_SERVEUR = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "Claude", "TJ1", _m.group(1) if _m else "dedie", "journal_dedie.log")
CARTES = ("/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve", "/Game/RPG_Engine/Map/L_FeaturesOverview_WP.L_FeaturesOverview_WP")
MAIN = "/Game/RPG_Engine/Character/Blueprints/Components/BP_MainComponent.BP_MainComponent_C"
PERSO = "/Game/RPG_Engine/Character/Blueprints/BP_RPG_Character.BP_RPG_Character_C"
etat = {"t0": None, "fait": set(), "tenir": [], "erreurs": 0, "attente": 0.0, "avancer": False, "sous": None, "duree": 0.0, "lignes": 0, "vu": {}}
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
    return v.get_name() if isinstance(v, unreal.Object) else v


def sante(pion):
    """Notre sante (UHotPointSante) telle que CETTE machine la connait ; None si le joueur n'en porte pas."""
    try:
        v = unreal.HotPointPackJoueur.sante_de(pion)
    except Exception:
        return None
    return v if v >= 0 else None


def composant(pion):
    classe = unreal.load_class(None, MAIN)
    return pion.get_component_by_class(classe) if pion and classe else None


def etats(pion):
    comp = composant(pion)
    try:
        texte = comp.get_editor_property("GameplayTagsContainer").export_text()
    except Exception:
        return set()
    return set(x.replace("CharacterStates.", "") for x in re.findall(r'TagName="([^"]+)"', texte) if "Effects." not in x)


def joueurs(monde):
    classe = unreal.load_class(None, PERSO)
    return sorted(unreal.GameplayStatics.get_all_actors_of_class(monde, classe), key=lambda a: a.get_name()) if classe else []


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
        portes = [a.get_class().get_name() for a in p.get_attached_actors()]
        tir = unreal.load_class(None, "/Script/HotPoint.HotPointTirPack")
        if quand.startswith("t+2 ") and tir:
            log("%s | %s : composant de tir du serveur %s chez moi" % (quand, nom, "PRESENT" if p.get_components_by_class(tir) else "ABSENT"))
        log("%s | %s %s : place (%.0f ; %.0f ; %.0f), vitesse %.0f cm/s, notre sante %s, vie de la base %s, arme en main %s (indice %s), %d objet(s) accroche(s) %s, mise en joue %s, etats %s" % (
            quand, nom, p.get_name(), l.x, l.y, l.z, p.get_velocity().length(), sante(p), lire(comp, "Health"), lire(comp, "WeaponInHandsActor_Ref"),
            lire(comp, "WeaponInHandsIndex"), len(portes), sorted(set(portes)), lire(comp, "Aim Timeline Position"), sorted(etats(p))))


def corps(monde, quand):
    """Le corps visible de chaque joueur (composant « Body ») par rapport a son pion : notre visee le deplace CHEZ LE JOUEUR LOCAL seulement."""
    pc, moi, autre = moi_et_autre(monde)
    for nom, p in (("MOI", moi), ("L'AUTRE", autre)):
        for c in (p.get_components_by_class(unreal.SkeletalMeshComponent) if p else []):
            if c.get_name() == "Body":
                r = c.get_relative_transform()
                rot = r.rotation.rotator()
                log("%s | CORPS de %s : place relative (%.1f ; %.1f ; %.1f), rotation relative (%.1f ; %.1f ; %.1f)" % (
                    quand, nom, r.translation.x, r.translation.y, r.translation.z, rot.roll, rot.pitch, rot.yaw))


def balles(pion):
    """Les balles du chargeur de l'arme en main, selon le pack de CETTE machine (None si illisible)."""
    comp = composant(pion)
    try:
        i = lire(comp, "WeaponInHandsIndex")
        armes = comp.get_editor_property("Weapons")
        if isinstance(i, int) and 0 <= i < len(armes):
            m = re.search(r"AMMOQuantity_\d+_[0-9A-F]{32}=(-?\d+)", armes[i].export_text())
            return int(m.group(1)) if m else None
    except Exception:
        return None
    return None


def suivre_balles(monde, t):
    """Chez le joueur : chaque changement de son compteur de balles (une ligne par balle), et les remontees hors recharge."""
    pc, moi, autre = moi_et_autre(monde)
    b = balles(moi) if moi else None
    avant = etat.get("balles_moi")
    if b is not None and avant is not None and b != avant and etat.get("lignes_balles", 0) < 400:
        etat["lignes_balles"] = etat.get("lignes_balles", 0) + 1
        recharge = "Weapons.Reload" in etats(moi) or b > avant + 5
        log("BALLES : %d -> %d (t+%.2f)%s" % (avant, b, t, "" if b < avant else (" RECHARGE" if recharge else " LE COMPTEUR REMONTE")))
    etat["balles_moi"] = b


def civil_proche(monde, moi):
    ici = moi.get_actor_location()
    civils = [a for a in unreal.GameplayStatics.get_all_actors_of_class(monde, unreal.Character) if "Civil" in a.get_class().get_name()]
    civils.sort(key=lambda a: (a.get_actor_location() - ici).length())
    return civils[0] if civils else None


def surveiller(monde, t):
    """En continu : ce que CETTE machine voit changer chez les deux joueurs (vie, etats de tir et de visee, balles)."""
    if etat["lignes"] > 90:
        return
    pc, moi, autre = moi_et_autre(monde)
    for nom, p in (("MOI", moi), ("L'AUTRE", autre)):
        if p is None:
            continue
        comp = composant(p)
        vb = lire(comp, "Health")
        v = sante(p)
        v = vb if v is None else v      # « VIE » = notre sante (une seule vie) ; celle de la base si le joueur n'en porte pas encore
        vu = etat["vu"].setdefault(nom, {"vie": v, "base": vb, "etats": set()})
        try:
            g = unreal.HotPointPackJoueur.gilet_de(p)
        except Exception:
            g = None
        if isinstance(g, (int, float)) and isinstance(vu.get("gilet"), (int, float)) and abs(g - vu["gilet"]) >= 0.5:
            etat["lignes"] += 1
            log("GILET de %s : %.1f -> %.1f (t+%.1f)" % (nom, vu["gilet"], g, t))
        vu["gilet"] = g
        if isinstance(vb, (int, float)) and isinstance(vu["base"], (int, float)) and abs(vb - vu["base"]) >= 0.5:
            etat["lignes"] += 1
            log("VIE DE LA BASE de %s : %.1f -> %.1f (t+%.1f)" % (nom, vu["base"], vb, t))
        vu["base"] = vb
        if isinstance(v, (int, float)) and isinstance(vu["vie"], (int, float)) and abs(v - vu["vie"]) >= 0.5:
            etat["lignes"] += 1
            log("VIE de %s : %.1f -> %.1f (t+%.1f)" % (nom, vu["vie"], v, t))
        vu["vie"] = v
        e = set(x for x in etats(p) if x.startswith("Weapons."))
        for x in sorted(e - vu["etats"]):
            etat["lignes"] += 1
            log("ETAT de %s : + %s (t+%.1f)" % (nom, x, t))
        for x in sorted(vu["etats"] - e):
            etat["lignes"] += 1
            log("ETAT de %s : - %s (t+%.1f)" % (nom, x, t))
        vu["etats"] = e
    n = sum(1 for a in unreal.GameplayStatics.get_all_actors_of_class(monde, unreal.Actor) if any(m in a.get_class().get_name().lower() for m in ("bullet", "impact", "tracer")))
    if n > etat.get("balles", 0):
        etat["lignes"] += 1
        log("BALLES ou impacts presents : %d (t+%.1f)" % (n, t))
    etat["balles"] = n


def injecter():
    if not etat["tenir"]:
        return
    if etat["sous"] is None:
        etat["sous"] = unreal.find_object(None, "/Engine/Transient.GameEngine_0:LocalPlayer_0.EnhancedInputLocalPlayerSubsystem_0")
        if etat["sous"] is None:
            etat["tenir"] = []
            log("sous-systeme d'entrees introuvable")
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
    depart = moi.get_actor_location()
    try:
        depart = pc.get_editor_property("player_camera_manager").get_camera_location()
    except Exception:
        pass
    pc.set_control_rotation(unreal.MathLibrary.find_look_at_rotation(depart, unreal.Vector(cible.x, cible.y, cible.z + 15.0)))


def heure_serveur(monde):
    gs = unreal.GameplayStatics.get_game_state(monde)
    return gs.get_server_world_time_seconds() if gs else None


def depart_du_serveur():
    """Le t+0 commun, ecrit par le serveur dans son journal (None tant qu'il ne l'a pas ecrit)."""
    try:
        with open(JOURNAL_SERVEUR, "rb") as f:
            f.seek(0, 2)
            f.seek(max(0, f.tell() - 400000))
            texte = f.read().decode("utf-8", "ignore")
    except OSError:
        return None
    m = re.findall(r"t\+0 a l'heure du serveur ([0-9.]+)", texte)
    return float(m[-1]) if m else None


def t_commun(monde):
    h = heure_serveur(monde)
    return (h - etat["t0"]) if (h is not None and etat["t0"] is not None) else -1.0


def pas(monde, dt):
    etat["duree"] += dt
    pc, moi, autre = moi_et_autre(monde)
    if etat["t0"] is None:
        etat["attente"] -= dt
        if etat["attente"] <= 0:
            etat["attente"] = 5.0
            log("attente : %d joueur(s) du pack dans le monde, mon pion = %s, apres %.0f s" % (len(joueurs(monde)), moi.get_name() if moi else None, etat["duree"]))
        if etat["duree"] > 600.0:
            log("ABANDON : jamais deux joueurs en 10 minutes")
            unreal.unregister_slate_post_tick_callback(etat["h"])
            cmd(monde, "quit")
            return
        if not (moi is not None and autre is not None and lire(pc, "LoadingScreen") is None):
            return
        imc = unreal.load_asset(IN + "IMC_RPG_Engine")
        for m in imc.get_editor_property("default_key_mappings").get_editor_property("mappings"):
            a = m.get_editor_property("action")
            if a:
                actions[a.get_name()] = a
        d = depart_du_serveur()
        h = heure_serveur(monde)
        if d is None or h is None:
            return
        etat["t0"] = d
        log("DEPART : je vois deux joueurs du pack, %.0f s apres mon lancement ; mon pion = %s, l'autre = %s ; heure du serveur %.1f, t+0 a %.1f (dans %.1f s)" % (
            etat["duree"], moi.get_name(), autre.get_name(), h, d, d - h))
        return
    h = heure_serveur(monde)
    if h is None:
        return
    t = h - etat["t0"]
    injecter()
    if etat["avancer"] and moi:
        moi.add_movement_input(moi.get_actor_forward_vector(), 1.0, False)
    # pendant les tirs du client 2, le client 1 marche de cote (aller et retour, 1,5 s par sens) : une cible qui BOUGE, pour voir si le
    # serveur la touche la ou le tireur la voit quand il y a du retard
    if ROLE == "client1" and moi and autre and etat["t0"] is not None and 24.0 <= t_commun(monde) < 40.0:
        vers = autre.get_actor_location() - moi.get_actor_location()
        cote = unreal.Vector(-vers.y, vers.x, 0.0).normal()
        moi.add_movement_input(cote, 1.0 if int((t_commun(monde) - 24.0) / 1.5) % 2 == 0 else -1.0, False)
    if t >= 2.0 and une_fois("p2"):
        decrire(monde, "t+2 avant tout")
    etat["avancer"] = (ROLE == "client1" and 3.0 <= t < 6.0) or (ROLE == "client2" and 8.0 <= t < 11.0)
    if t >= 7.0 and une_fois("p7"):
        decrire(monde, "t+7 apres la marche du client 1")
    if t >= 12.0 and une_fois("p12"):
        decrire(monde, "t+12 apres la marche du client 2")
    if t >= 13.0 and une_fois("arme"):
        cmd(monde, "HotPoint.JoueurPack.Arme %d" % (1 if ROLE == "client1" else 0))    # client 1 : pistolet ; client 2 : fusil
    if t >= 15.0 and une_fois("arme2") and lire(composant(moi), "WeaponInHandsIndex") in (None, -1):
        log("pas d'arme en main 2 s apres notre commande : second essai par la molette du pack")
        etat["molette"] = t
    if etat.get("molette") is not None:
        etat["tenir"] = ["IA_Round_MouseWheel"] if t < etat["molette"] + 0.12 else []
        if t >= etat["molette"] + 0.12:
            etat["molette"] = None
    if t >= 16.0 and une_fois("p16"):
        decrire(monde, "t+16 armes prises")
    if t >= 19.5 and une_fois("regard") and moi and autre:
        regarder(pc, moi, autre)
        log("je regarde l'autre, a %.1f m" % ((autre.get_actor_location() - moi.get_actor_location()).length() / 100.0))
    if t >= 20.5 and une_fois("p20"):
        decrire(monde, "t+20 face a face, avant les tirs")
        corps(monde, "t+20 avant les tirs")
    if t >= 24.6 and une_fois("c21"):
        corps(monde, "t+24,6 pendant la visee du client 2")
    surveiller(monde, t)
    suivre_balles(monde, t)
    # (A) t+20 a 22,2 : le client 1 tire au PISTOLET SUR le client 2, 8 appuis par seconde (l'autre sens, et le pistolet sur un
    #     joueur : 12 points par balle, pas assez de balles en 2,2 s pour le tuer)
    if 20.0 <= t < 22.2:
        etat["tenir"] = ["IA_LeftMouseButton"] if (ROLE == "client1" and int(t * 16.0) % 2 == 0) else []
        if ROLE == "client1" and moi and autre:
            regarder(pc, moi, autre)
            if une_fois("tirpistolet"):
                log("JE tire au pistolet sur l'autre, 8 appuis par seconde (t+20 a t+22,2)")
    elif 22.2 <= t < 22.35:
        etat["tenir"] = []
    if t >= 24.0 and ROLE == "client1" and une_fois("recharge_pistolet"):
        cmd(monde, "HotPoint.JoueurPack.Touche R")     # la recharge du pistolet, pour que le serveur la mesure
    # (B) t+24 a 36 : le client 2 vise le client 1 et tire au FUSIL : 1 s par a-coups, 3,5 s de tir continu, puis par a-coups jusqu'a t+40 (deux chargeurs, deux recharges,
    #     la recharge, puis la suite : le serveur compte-t-il le chargeur et la recharge comme le pack ?)
    debut = 24.0
    if debut <= t < debut + 16.0:
        coup = int(t * 4.0) % 2 == 0
        etat["tenir"] = (["IA_RightMouseButton"] + (["IA_LeftMouseButton"] if (coup or debut + 1.0 <= t < debut + 4.5) else [])) if ROLE == "client2" else []
        if ROLE == "client2" and moi and autre:
            regarder(pc, moi, autre)
            if une_fois("tirfusil"):
                log("JE commence a viser et a tirer sur l'autre (t+%.0f a t+%.0f)" % (debut, debut + 16.0))
    elif debut + 16.0 <= t < debut + 16.2:
        etat["tenir"] = []
    # ce que le trace du pack me montre quand je vise l'AUTRE JOUEUR (commande HotPoint.JoueurPack.TraceDuPack ; le serveur, lui,
    # ecrit ce qu'il decide)
    for cle, quand in (("tj1", 24.5), ("tj2", 24.8), ("tj3", 25.1), ("tj4", 25.4)):
        if ROLE == "client2" and t >= quand and moi and autre and une_fois(cle):
            cmd(monde, "HotPoint.JoueurPack.TraceDuPack en visant le joueur")
    # (C) t+43 a 46 : le client 2, pose par le serveur a 4 m d'un civil, le vise et tire au fusil par a-coups
    if ROLE == "client2" and moi and 42.5 <= t < 46.0:
        civil = civil_proche(monde, moi)
        if civil:
            cible = civil.get_actor_location() + unreal.Vector(0.0, 0.0, 20.0)
            pc.set_control_rotation(unreal.MathLibrary.find_look_at_rotation(pc.get_editor_property("player_camera_manager").get_camera_location(), cible))
            if t >= 43.0:
                etat["tenir"] = ["IA_LeftMouseButton"] if int(t * 4.0) % 2 == 0 else []
            for cle, quand in (("tc1", 43.0), ("tc2", 43.5), ("tc3", 44.0), ("tc4", 44.5), ("tc5", 45.0), ("tc6", 45.5)):
                if t >= quand and une_fois(cle):
                    cmd(monde, "HotPoint.JoueurPack.TraceDuPack en visant le civil %s a %.1f m de moi" % (civil.get_name(), (civil.get_actor_location() - moi.get_actor_location()).length() / 100.0))
    elif ROLE == "client2" and 46.0 <= t < 46.2:
        etat["tenir"] = []
    if t >= 41.0 and une_fois("p31"):
        decrire(monde, "t+31 apres les tirs du client 2")
    if t >= 42.0 and une_fois("c33"):
        cmd(monde, "HotPoint.JoueurPack.Chaleur %s a t+33 (apres les tirs du client 2)" % ROLE)
    if t >= 48.0 and une_fois("p48"):
        decrire(monde, "t+48 apres les tirs du client 1")
    if t >= 50.0 and une_fois("c50"):
        cmd(monde, "HotPoint.JoueurPack.Chaleur %s a t+50 (apres les tirs du client 1)" % ROLE)
        cmd(monde, "shot showui")
    # (D) t+52 : un joueur mort clique sur le bouton de reapparition de la base ; 6 s VRAIES plus tard (l'heure du serveur vue par un
    # client avance par bonds quand le PC est charge) : ce que chacun voit de lui (notre sante au maximum ?) ; fin 2 s apres
    if t >= 52.0 and moi and "Global.Dead" in etats(moi) and une_fois("retour"):
        log("REAPPARITION : je suis mort (notre sante %s) : clic sur le bouton de reapparition de la base" % sante(moi))
        cmd(monde, "HotPoint.MenusPack.Clic 0.5 0.955")
    if t >= 52.5 and "vrai52" not in etat:
        etat["vrai52"] = time.monotonic()
    depuis = time.monotonic() - etat.get("vrai52", time.monotonic())
    if depuis >= 6.0 and une_fois("p55"):
        decrire(monde, "6 s apres la reapparition")
    if depuis >= 8.0 and une_fois("fin"):
        log("FINI")
        unreal.unregister_slate_post_tick_callback(etat["h"])
        cmd(monde, "quit")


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


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
