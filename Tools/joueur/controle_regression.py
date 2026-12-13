# Session Joueur (TJ1, 15/11) : CONTROLE DE NON-REGRESSION du joueur du pack en jeu seul, sans fenetre (demande du chef apres la
# correction des canaux de trace n° 18 et le tir decide par le serveur n° 19).
#   .\Tools\joueur\controle.ps1 -Script controle_regression -Dossier regression                      (notre ville)
#   .\Tools\joueur\controle.ps1 -Script controle_regression -Dossier regression_pack -Carte /Game/RPG_Engine/Map/L_FeaturesOverview_WP
# Dans NOTRE VILLE : changement d'arme (fusil, pistolet), 3 tirs, recharge, menu ECHAP (ouvrir, fermer), puis une balle sur un mur,
# sur une voiture et sur un personnage : ce que le serveur decide (lignes « TIR de ... ») et une capture a chaque tir.
# Sur LA CARTE DU PACK (elle seule a ses objets a ramasser) : la touche E devant un objet du pack, puis devant des munitions.
# Lignes « TJ1 REGRESSION » du journal. Rien n'est laisse dans les reglages du createur (Memoriser / Remettre).
import re

import unreal

VILLE = "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"
PACK = "/Game/RPG_Engine/Map/L_FeaturesOverview_WP.L_FeaturesOverview_WP"
MAIN = "/Game/RPG_Engine/Character/Blueprints/Components/BP_MainComponent.BP_MainComponent_C"
etat = {"t": None, "duree": 0.0, "fait": set(), "erreurs": 0, "plan": [], "i": 0, "donnees": {}}


def log(t):
    unreal.log_warning("TJ1 REGRESSION : " + t)


def cmd(monde, c):
    unreal.SystemLibrary.execute_console_command(monde, c)


def monde_en_cours():
    for c in (VILLE, PACK):
        m = unreal.find_object(None, c)
        if m is not None:
            return m, c
    return None, None


def lire(o, nom):
    try:
        v = o.get_editor_property(nom)
    except Exception:
        return None
    return v.get_name() if isinstance(v, unreal.Object) else v


def composant(pion):
    classe = unreal.load_class(None, MAIN)
    return pion.get_component_by_class(classe) if pion and classe else None


def etats(pion):
    try:
        texte = composant(pion).get_editor_property("GameplayTagsContainer").export_text()
    except Exception:
        return []
    return sorted(x.replace("CharacterStates.", "") for x in re.findall(r'TagName="([^"]+)"', texte) if "Effects." not in x)


def munitions(pion):
    comp = composant(pion)
    try:
        i = lire(comp, "WeaponInHandsIndex")
        armes = comp.get_editor_property("Weapons")
        if isinstance(i, int) and 0 <= i < len(armes):
            champs = re.findall(r"(\w*(?:ammo|quantity|clip)\w*?)_\d+_[0-9A-F]{32}=(-?[0-9.]+)", armes[i].export_text(), re.I)
            return ";".join("%s=%s" % (c, v) for c, v in champs)[:160]
    except Exception as e:
        return "illisible (%s)" % str(e)[:60]
    return "pas d'arme en main"


def arme(pion):
    comp = composant(pion)
    a = None
    try:
        a = comp.get_editor_property("WeaponInHandsActor_Ref")
    except Exception:
        pass
    prise = a.root_component.get_attach_socket_name() if (a and a.root_component) else None
    return "indice %s, prise %s" % (lire(comp, "WeaponInHandsIndex"), prise)


def joueur(monde):
    pc = unreal.GameplayStatics.get_player_controller(monde, 0)
    return pc, (pc.get_controlled_pawn() if pc else None)


def regarder(pc, moi, point):
    depart = moi.get_actor_location()
    try:
        depart = pc.get_editor_property("player_camera_manager").get_camera_location()
    except Exception:
        pass
    pc.set_control_rotation(unreal.MathLibrary.find_look_at_rotation(depart, point))


def poser(moi, point):
    moi.set_actor_location(point, False, True)


def plus_proche(monde, moi, motif, sauf=()):
    ici = moi.get_actor_location()
    meilleur = None
    for a in unreal.GameplayStatics.get_all_actors_of_class(monde, unreal.Actor):
        n = a.get_class().get_name()
        if a == moi or a in sauf or not re.search(motif, n) or a.get_attach_parent_actor() is not None:
            continue
        d = (a.get_actor_location() - ici).length()
        if meilleur is None or d < meilleur[0]:
            meilleur = (d, a)
    return meilleur[1] if meilleur else None


# ------------------------------------------------------------------------------------------------ notre ville
def ville_mur(monde, pc, moi):
    """Tourne le regard vers le premier mur (acteur de decor) a moins de 40 m, a hauteur des yeux."""
    ici = moi.get_actor_location() + unreal.Vector(0.0, 0.0, 60.0)
    for lacet in range(0, 360, 30):
        vers = unreal.Rotator(0.0, 0.0, float(lacet)).get_forward_vector()
        touche = unreal.SystemLibrary.line_trace_single(monde, ici, ici + vers * 4000.0, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [moi],
                                                        unreal.DrawDebugTrace.NONE, True)
        if touche:
            t = touche.to_tuple()
            acteur = t[9] if len(t) > 9 else None
            nom = acteur.get_class().get_name() if acteur else "?"
            if acteur and "Voiture" not in nom and "Character" not in nom and "PNJ" not in nom and float(t[3]) > 300.0:
                pc.set_control_rotation(unreal.Rotator(0.0, 0.0, float(lacet)))
                log("MUR : je vise %s (%s) a %.1f m, lacet %d" % (acteur.get_name(), nom, float(t[3]) / 100.0, lacet))
                return
    log("MUR : aucun decor trouve autour de moi")


def vu_depuis(monde, moi, depart, cible):
    """L'acteur que touche un trace de visibilite de `depart` vers `cible` (None si rien)."""
    touche = unreal.SystemLibrary.line_trace_single(monde, depart, depart + (cible - depart) * 1.5, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [moi],
                                                    unreal.DrawDebugTrace.NONE, True)
    t = touche.to_tuple() if touche else ()
    return t[9] if len(t) > 9 else None


def ville_voiture(monde, pc, moi):
    """La voiture GAREE la plus proche (celles de la circulation roulent et sortent de la mire avant le tir) : on se pose a 4,5 m sur son cote."""
    ici = moi.get_actor_location()
    voitures = [a for a in unreal.GameplayStatics.get_all_actors_of_class(monde, unreal.Actor) if a.get_class().get_name() == "HotPointVoiture" and a.get_attach_parent_actor() is None]
    voitures.sort(key=lambda a: (a.get_actor_location() - ici).length())
    if not voitures:
        log("VOITURE : aucune voiture garee")
        return
    v = voitures[0]
    l = v.get_actor_location()
    poser(moi, l + v.get_actor_right_vector() * 450.0 + unreal.Vector(0.0, 0.0, 120.0))
    etat["donnees"]["voiture"] = v
    log("VOITURE : pose a 4,5 m sur le cote de %s, qui etait a %.0f m (%d voitures garees)" % (v.get_name(), (l - ici).length() / 100.0, len(voitures)))


def ville_personnage(monde, pc, moi):
    ici = moi.get_actor_location()
    autres = [a for a in unreal.GameplayStatics.get_all_actors_of_class(monde, unreal.Character) if a != moi and a.get_attach_parent_actor() is None]
    autres.sort(key=lambda a: (a.get_actor_location() - ici).length())
    for a in autres:
        l = a.get_actor_location()
        for angle in (0.0, 90.0, 180.0, 270.0):
            place = l + unreal.Rotator(0.0, 0.0, a.get_actor_rotation().yaw + angle).get_forward_vector() * 400.0 + unreal.Vector(0.0, 0.0, 30.0)
            # rien entre la place et lui (le trace de visibilite ne voit pas les personnages : il doit donc ne rien toucher avant lui)
            touche = unreal.SystemLibrary.line_trace_single(monde, place + unreal.Vector(0.0, 0.0, 40.0), l + unreal.Vector(0.0, 0.0, 40.0), unreal.TraceTypeQuery.TRACE_TYPE_QUERY1,
                                                            False, [moi, a], unreal.DrawDebugTrace.NONE, True)
            if not touche:
                poser(moi, place)
                etat["donnees"]["personnage"] = a
                log("PERSONNAGE : pose a 4 m de %s (%s), parmi %d personnages" % (a.get_name(), a.get_class().get_name(), len(autres)))
                return
    log("PERSONNAGE : aucun personnage degage parmi %d" % len(autres))


INTERACT = "/Game/RPG_Engine/World/Blueprints/Interact/"
OBJETS = {"munitions": INTERACT + "Ammo/9mm/BP_InteractAmmo_9mm_Casual.BP_InteractAmmo_9mm_Casual_C",
          "objet": INTERACT + "Usables/BP_Int_Bandage.BP_Int_Bandage_C",
          "porte": INTERACT + "Door/BP_Interact_Door.BP_Interact_Door_C"}


def inventaire(moi):
    comp = composant(moi)
    for nom in ("get_inventory_items_list", "get_inventory_size"):
        try:
            v = getattr(comp, nom)()
            return "%s = %s" % (nom, len(v) if hasattr(v, "__len__") else v)
        except Exception:
            continue
    return "inventaire illisible"


def poser_objet(cle, distance):
    """Pose devant le joueur un objet du pack (le pack n'en a aucun dans notre ville) : c'est lui qu'on essaie de prendre avec E."""
    def f(monde, pc, moi):
        pc.set_control_rotation(unreal.Rotator(0.0, 0.0, 180.0))
        cmd(monde, "HotPoint.JoueurPack.Poser %s %.0f %.0f" % (OBJETS[cle], distance, -70.0 if cle != "porte" else -88.0))
    return f


def trouver_objet(cle):
    def f(monde, pc, moi):
        nom = OBJETS[cle].rsplit(".", 1)[1]
        a = plus_proche(monde, moi, "^" + nom + "$")
        etat["donnees"][cle] = a
        log("%s : %s ; %s ; munitions [%s]" % (cle, ("%s est a %.1f m de moi" % (a.get_name(), (a.get_actor_location() - moi.get_actor_location()).length() / 100.0)) if a else "RIEN N'EST POSE",
                                              inventaire(moi), munitions(moi)))
        if a:
            regarder(pc, moi, a.get_actor_location() + unreal.Vector(0.0, 0.0, 100.0 if cle == "porte" else 0.0))
    return f


def angles(a):
    try:
        return ", ".join("%s %.0f" % (c.get_name(), c.get_relative_transform().rotation.rotator().yaw) for c in a.get_components_by_class(unreal.StaticMeshComponent))[:160]
    except Exception:
        return "?"


def apres_e(cle):
    def f(monde, pc, moi):
        a = etat["donnees"].get(cle)
        if a is None:
            log("%s : pas essaye (rien n'etait pose)" % cle)
            return
        encore = False
        try:
            encore = unreal.SystemLibrary.is_valid(a) and not a.get_editor_property("hidden")
        except Exception:
            encore = False
        if cle == "porte":
            log("porte : apres E, angles des battants : %s (avant : %s)" % (angles(a) if encore else "porte disparue", etat["donnees"].get("porte_avant")))
        else:
            log("%s : apres E, l'objet %s ; %s ; munitions [%s]" % (cle, "EST TOUJOURS AU SOL (pas ramasse)" if encore else "A DISPARU DU SOL (ramasse)", inventaire(moi), munitions(moi)))
    return f


def avant_porte(monde, pc, moi):
    etat["donnees"]["porte_avant"] = angles(etat["donnees"].get("porte"))


def ville_policier(monde, pc, moi):
    """Le policier IA le plus proche (il apparait quand le joueur est recherche et arme) : on se pose a 5 m de lui, la vue degagee."""
    ici = moi.get_actor_location()
    # « HotPointPolicierIA » est le cerveau (un controleur) : la cible est le personnage qu'il tient
    policiers = [c.get_controlled_pawn() for c in unreal.GameplayStatics.get_all_actors_of_class(monde, unreal.Controller) if "Policier" in c.get_class().get_name()]
    policiers = [a for a in policiers if a is not None]
    policiers.sort(key=lambda a: (a.get_actor_location() - ici).length())
    if not policiers:
        log("POLICIER : aucun policier IA dans la ville (%.0f s apres le depart)" % etat["duree"])
        return
    a = policiers[0]
    l = a.get_actor_location()
    for angle in (0.0, 90.0, 180.0, 270.0, 45.0, 135.0, 225.0, 315.0):
        place = l + unreal.Rotator(0.0, 0.0, angle).get_forward_vector() * 500.0 + unreal.Vector(0.0, 0.0, 30.0)
        touche = unreal.SystemLibrary.line_trace_single(monde, place + unreal.Vector(0.0, 0.0, 40.0), l + unreal.Vector(0.0, 0.0, 40.0), unreal.TraceTypeQuery.TRACE_TYPE_QUERY1,
                                                        False, [moi, a], unreal.DrawDebugTrace.NONE, True)
        if not touche:
            poser(moi, place)
            etat["donnees"]["policier"] = a
            log("POLICIER : pose a 5 m de %s (%s), qui etait a %.0f m ; %d policier(s) IA" % (a.get_name(), a.get_class().get_name(), (l - ici).length() / 100.0, len(policiers)))
            return
    log("POLICIER : aucune place degagee autour de %s" % a.get_name())


def ma_vie(quoi):
    def f(monde, pc, moi):
        try:
            notre = unreal.HotPointPackJoueur.sante_de(moi)
        except Exception:
            notre = None
        log("%s : notre sante %s, vie de la base %s, etats %s" % (quoi, notre, lire(composant(moi), "Health"), etats(moi)))
    return f


def viser(cle, haut):
    def f(monde, pc, moi):
        a = etat["donnees"].get(cle)
        if a:
            regarder(pc, moi, a.get_actor_location() + unreal.Vector(0.0, 0.0, haut))
    return f


def dire(quoi):
    def f(monde, pc, moi):
        log("%s : arme (%s), munitions [%s], etats %s" % (quoi, arme(moi), munitions(moi), etats(moi)))
    return f


def console(c):
    return lambda monde, pc, moi: cmd(monde, c)


TIR = "HotPoint.JoueurPack.Touche LeftMouseButton"
E = "HotPoint.JoueurPack.Touche E"
PLAN_VILLE = [
    (0.0, console("HotPoint.MenusPack.Memoriser")), (0.1, console("HotPoint.JoueurPack.JournalReseau 1")),
    (0.5, dire("depart")),
    (0.2, console("HotPoint.JoueurPack.Arme 0")), (2.2, dire("apres « arme 1 » (fusil attendu)")),
    (0.2, console("HotPoint.JoueurPack.Arme 1")), (2.2, dire("apres « arme 2 » (pistolet attendu)")),
    (0.3, console(TIR)), (0.6, console(TIR)), (0.6, console(TIR)), (0.6, dire("apres 3 tirs de pistolet")),
    (0.2, console("HotPoint.JoueurPack.Touche R")), (0.4, dire("pendant la recharge")), (2.8, dire("apres la recharge")),
    (0.3, console("HotPoint.MenusPack.Touche Escape")), (1.5, console("HotPoint.MenusPack.Etat")), (0.1, console("shot showui")),
    (0.6, console("HotPoint.MenusPack.Touche Escape")), (1.2, console("HotPoint.MenusPack.Etat")),
    (0.5, poser_objet("munitions", 110.0)), (1.2, trouver_objet("munitions")), (0.4, console(E)), (1.5, apres_e("munitions")),
    (0.3, poser_objet("objet", 110.0)), (1.2, trouver_objet("objet")), (0.4, console(E)), (1.5, apres_e("objet")),
    (0.3, poser_objet("porte", 160.0)), (1.2, trouver_objet("porte")), (0.2, avant_porte), (0.2, console(E)), (0.12, console("shot showui")), (2.5, apres_e("porte")),
    (0.5, ville_mur), (0.8, console(TIR)), (0.12, console("shot showui")),
    (1.0, ville_voiture), (1.5, viser("voiture", 15.0)), (0.5, console(TIR)), (0.12, console("shot showui")),
    (1.0, ville_personnage), (1.5, viser("personnage", 20.0)), (0.5, console(TIR)), (0.12, console("shot showui")),
    (0.6, viser("personnage", 20.0)), (0.1, console(TIR)),
    # la police IA : elle apparait quand le joueur est recherche et arme (les tirs d'avant y suffisent) ; on lui tire dessus au fusil
    (0.3, console("HotPoint.JoueurPack.Arme 0")), (6.0, ville_policier), (1.2, viser("policier", 20.0)), (0.3, console(TIR)), (0.12, console("shot showui")),
    (0.5, viser("policier", 20.0)), (0.1, console(TIR)), (0.5, viser("policier", 20.0)), (0.1, console(TIR)),
    (6.0, ma_vie("6 s pres du policier IA")),
    (5.0, ma_vie("11 s pres du policier IA")),
    (5.0, ma_vie("16 s pres du policier IA")),
    (1.0, console("HotPoint.JoueurPack.Chaleur fin du controle")),
    (0.3, console("HotPoint.MenusPack.Remettre")), (0.5, console("quit")),
]


# ------------------------------------------------------------------------------------------------ la carte du pack
def pack_inventaire(monde, pc, moi):
    """Les classes d'acteurs du pack presentes (pour choisir les objets a essayer) et l'inventaire du joueur."""
    comptes = {}
    for a in unreal.GameplayStatics.get_all_actors_of_class(monde, unreal.Actor):
        c = a.get_class()
        if c.get_path_name().startswith("/Game/RPG_Engine/") and a.get_attach_parent_actor() is None:
            comptes[c.get_name()] = comptes.get(c.get_name(), 0) + 1
    tri = sorted(comptes.items(), key=lambda x: -x[1])
    for i in range(0, len(tri), 12):
        log("CLASSES DU PACK : " + ", ".join("%s x%d" % x for x in tri[i:i + 12]))


def taille_inventaire(moi):
    comp = composant(moi)
    for nom in ("InventoryItemsList", "Inventory Items List", "InventoryList"):
        try:
            return "%s = %d objet(s)" % (nom, len(comp.get_editor_property(nom)))
        except Exception:
            continue
    return "inventaire illisible"


def pack_devant(cle, motif):
    def f(monde, pc, moi):
        a = plus_proche(monde, moi, motif, sauf=tuple(etat["donnees"].get("pris", [])))
        if not a:
            log("%s : aucun acteur de classe « %s » sur la carte" % (cle, motif))
            return
        etat["donnees"][cle] = a
        etat["donnees"][cle + "_nom"] = "%s (%s)" % (a.get_name(), a.get_class().get_name())
        l = a.get_actor_location()
        poser(moi, l + unreal.Vector(-110.0, 0.0, 100.0))
        log("%s : pose a 1,1 m de %s ; %s" % (cle, etat["donnees"][cle + "_nom"], taille_inventaire(moi)))
    return f


def pack_resultat(cle):
    def f(monde, pc, moi):
        a = etat["donnees"].get(cle)
        nom = etat["donnees"].get(cle + "_nom", "?")
        parti = True
        try:
            parti = a is None or not unreal.SystemLibrary.is_valid(a) or a.is_hidden() or a.get_attach_parent_actor() is not None
        except Exception:
            parti = True
        etat["donnees"].setdefault("pris", []).append(a)
        log("%s : apres E, %s %s ; %s ; munitions [%s]" % (cle, nom, "A DISPARU DU SOL (ramasse)" if parti else "EST TOUJOURS LA (pas ramasse)", taille_inventaire(moi), munitions(moi)))
    return f


E = "HotPoint.JoueurPack.Touche E"
PLAN_PACK = [
    (0.0, console("HotPoint.MenusPack.Memoriser")), (0.5, pack_inventaire),
    (0.2, console("HotPoint.JoueurPack.Arme 1")), (2.2, dire("depart, pistolet en main")),
]


def tic(dt):
    monde, carte = monde_en_cours()
    if monde is None:
        return
    try:
        etat["duree"] += dt
        pc, moi = joueur(monde)
        if etat["t"] is None:
            if moi is None or lire(pc, "LoadingScreen") is not None:
                if etat["duree"] > 500.0:
                    log("ABANDON : le joueur n'est jamais apparu")
                    unreal.unregister_slate_post_tick_callback(etat["h"])
                    cmd(monde, "quit")
                return
            etat["t"] = -6.0
            etat["plan"] = list(PLAN_VILLE if carte == VILLE else PLAN_PACK + etat.get("suite_pack", []))
            log("DEPART sur %s : %d etapes" % ("notre ville" if carte == VILLE else "la carte du pack", len(etat["plan"])))
            return
        etat["t"] += dt
        while etat["i"] < len(etat["plan"]) and etat["t"] >= etat["plan"][etat["i"]][0]:
            attente, action = etat["plan"][etat["i"]]
            etat["t"] -= attente
            etat["i"] += 1
            action(monde, pc, moi)
        if etat["i"] >= len(etat["plan"]) and "fin" not in etat["fait"]:
            etat["fait"].add("fin")
            log("FINI")
            unreal.unregister_slate_post_tick_callback(etat["h"])
    except Exception as e:
        etat["erreurs"] += 1
        if etat["erreurs"] <= 5:
            unreal.log_error("TJ1 REGRESSION : erreur : %s" % e)
        if etat["erreurs"] > 30:
            unreal.unregister_slate_post_tick_callback(etat["h"])
            cmd(monde, "quit")


# la suite du plan de la carte du pack : un objet a ramasser, puis des munitions (classes relevees le 15/11 par « CLASSES DU PACK »)
etat["suite_pack"] = [
    (0.5, console("HotPoint.MenusPack.Remettre")), (0.5, console("quit")),
]
etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
