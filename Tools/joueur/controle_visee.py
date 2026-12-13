# Session Joueur (TJ1) : LA VISEE ET LA VUE du pack, mesurees en jeu sans fenetre (3e essai du createur, 14/11 : « lorsqu'on vise on
# doit pouvoir regarder dans notre reticule, et chaque arme doit avoir son reticule ; on doit pouvoir regler la vue 3e ou 1re personne »).
#   .\Tools\joueur\controle.ps1 -Script controle_visee -Dossier visee
# Pour chaque arme (fusil, pistolet) et chaque vue (3e, 1re personne) : clic droit tenu, puis on releve le champ de vision, la distance
# de l'oeil a la tete, et L'ALIGNEMENT : l'ecart (en cm et en degres) entre l'axe de la camera et le centre du viseur monte sur l'arme.
# Une capture par cas. Lignes « TJ1 VISEE » du journal. Si le fichier Saved/Claude/TJ1/etude.txt existe : essaie aussi TAB et le clic molette du pack.
import io
import math
import os

import unreal

IN = "/Game/RPG_Engine/Inputs/"
MAIN = "/Game/RPG_Engine/Character/Blueprints/Components/BP_MainComponent.BP_MainComponent_C"
etat = {"attente": 40.0, "tenir": [], "file": [], "erreurs": 0, "n": 0}
actions = {}
# Saved/Claude/TJ1/marche.txt : seulement la partie « en marche, en course, en recharge »
MARCHE = os.path.exists(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Saved/Claude/TJ1/marche.txt")
PIVOT = os.path.exists(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Saved/Claude/TJ1/pivot.txt")
CONDITIONS = os.path.exists(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Saved/Claude/TJ1/conditions.txt")
OMBRE = os.path.exists(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Saved/Claude/TJ1/ombre.txt")
CALE = os.path.exists(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Saved/Claude/TJ1/cale.txt")
FONDS = os.path.exists(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Saved/Claude/TJ1/fonds.txt")
ETUDE = os.path.exists(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Saved/Claude/TJ1/etude.txt")


def log(t):
    unreal.log_warning("TJ1 VISEE : " + t)


def joueur(monde):
    pc = unreal.GameplayStatics.get_player_controller(monde, 0)
    return pc, (pc.get_controlled_pawn() if pc else None)


def lire(objet, nom):
    try:
        return objet.get_editor_property(nom)
    except Exception:
        return "?"


def viseurs(pion):
    """Les pieces de visee montees sur l'arme en main : (nom, position)."""
    vus, trouves, file = set(), [], [pion]
    while file:
        a = file.pop()
        if a in vus:
            continue
        vus.add(a)
        file += list(a.get_attached_actors())
        for c in a.get_components_by_class(unreal.MeshComponent):
            maille = lire(c, "static_mesh") if isinstance(c, unreal.StaticMeshComponent) else lire(c, "skeletal_mesh_asset")
            nom = maille.get_name() if maille and maille != "?" else ""
            if any(m in (nom + c.get_name() + a.get_name()).lower() for m in ("collim", "scope")) and c.is_visible():
                trouves.append((a.get_name() + "." + c.get_name() + "(" + nom + ")", c))
    return trouves


def sonde(monde, quand, photo=True):
    pc, pion = joueur(monde)
    cam = pc.get_editor_property("player_camera_manager")
    comp = pion.get_component_by_class(unreal.load_class(None, MAIN))
    oeil, rot = cam.get_camera_location(), cam.get_camera_rotation()
    axe = rot.get_forward_vector()
    corps = pion.get_editor_property("mesh")
    tete = corps.get_socket_location("head")
    texte = "%s | champ %.1f | oeil-tete %.0f cm | corps visible %s | arme %s | mode de visee %s, viseur n° %s, zoom n° %s, avance %s" % (
        quand, cam.get_fov_angle(), (oeil - tete).length(), corps.is_visible(), lire(comp, "WeaponInHandsIndex"), lire(comp, "AimIndexOfVisibilityMode"),
        lire(comp, "ScopeIndex"), lire(comp, "AimIndexOfActiveScope"), lire(comp, "Aim Timeline Position"))
    for nom, c in viseurs(pion):
        v = c.get_world_location() - oeil
        le_long = v.dot(axe)
        ecart = (v - axe * le_long).length()
        boite = c.get_local_bounds()
        centre = c.get_world_transform().transform_location((boite[0] + boite[1]) * 0.5)
        v2 = centre - oeil
        long2 = v2.dot(axe)
        ecart2 = (v2 - axe * long2).length()
        if "Back" in nom:
            continue
        texte += " || %s : a %.1f cm devant, centre a %.2f cm de l'axe (%.2f deg)" % (nom[-22:], long2, ecart2, math.degrees(math.atan2(ecart2, max(long2, 0.01))))
    unreal.SystemLibrary.execute_console_command(monde, "HotPoint.JoueurPack.MesureViseur " + quand.replace(",", ""))
    if photo:
        unreal.SystemLibrary.execute_console_command(monde, "shot showui")
        etat["n"] += 1
        texte = "capture %d = %s" % (etat["n"], texte)
    log(texte)


def releve(nom):
    etat["releve"] = {"nom": nom, "points": []}


def fin_releve():
    r = etat.pop("releve", None)
    if not r or not r["points"]:
        log("releve vide")
        return
    pts = r["points"]
    axes = [[p[i] for p in pts] for i in range(3)]
    log("OEIL %s : %d images ; avant %.1f a %.1f cm, cote %.1f a %.1f cm, haut %.1f a %.1f cm (ecart %.1f / %.1f / %.1f)" % (
        r["nom"], len(pts), min(axes[0]), max(axes[0]), min(axes[1]), max(axes[1]), min(axes[2]), max(axes[2]),
        max(axes[0]) - min(axes[0]), max(axes[1]) - min(axes[1]), max(axes[2]) - min(axes[2])))
    log("MOYENNE %s : avant %.1f cote %.1f haut %.1f ; tete haut %.1f" % (r["nom"], sum(axes[0]) / len(pts), sum(axes[1]) / len(pts), sum(axes[2]) / len(pts), sum(r["tete"]) / len(r["tete"])))
    log("SUITE %s : oeil haut = %s ; tete = %s" % (r["nom"], " ".join("%.0f" % p[2] for p in pts[::3]), " ".join("%.0f" % t for t in r["tete"][::3])))
    log("TETE %s : hauteur %.1f a %.1f cm ; accroupi %d images sur %d ; vitesse %.0f a %.0f cm/s" % (
        r["nom"], min(r["tete"]), max(r["tete"]), sum(r["accroupi"]), len(r["accroupi"]), min(r["vitesse"]), max(r["vitesse"])))


def tourner(monde):
    """Vers une direction libre sur 30 m (devant le depart il y a une voiture garee, a gauche une facade)."""
    pc, pion = joueur(monde)
    r = pc.get_control_rotation()
    depart = pion.get_actor_location()
    for d in (0, 30, -30, 60, -60, 90, -90, 120, -120, 150, -150, 180):
        vers = unreal.Rotator(roll=0.0, pitch=0.0, yaw=r.yaw + d).get_forward_vector()
        libre = True
        for h in (-40.0, 30.0):
            a = depart + unreal.Vector(0.0, 0.0, h)
            touche = unreal.SystemLibrary.line_trace_single(monde, a, a + vers * 3000.0, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [pion], unreal.DrawDebugTrace.NONE, True)
            if touche is not None:
                libre = False
        if libre:
            pc.set_control_rotation(unreal.Rotator(roll=0.0, pitch=0.0, yaw=r.yaw + d))
            etat["depart"] = (depart, r.yaw + d)
            log("direction libre : %+d degres" % d)
            return
    log("aucune direction libre sur 30 m : la marche se fait sur place")


def retour(monde):
    """Remet le joueur a son point de depart, regard a l horizontale (chaque cas part du meme endroit degage)."""
    pc, pion = joueur(monde)
    if "depart" in etat:
        pion.set_actor_location(etat["depart"][0], False, True)
        pc.set_control_rotation(unreal.Rotator(roll=0.0, pitch=0.0, yaw=etat["depart"][1]))


def dos_au_soleil(monde):
    """Tourne le joueur dos au soleil (son ombre tombe devant lui) et baisse le regard de 40 degres."""
    pc, pion = joueur(monde)
    lacet = pc.get_control_rotation().yaw + 150.0
    for lumiere in unreal.GameplayStatics.get_all_actors_of_class(monde, unreal.DirectionalLight):
        # la lumiere eclaire dans le sens de sa fleche : l ombre tombe dans ce sens
        lacet = lumiere.get_actor_rotation().yaw
        break
    pc.set_control_rotation(unreal.Rotator(roll=0.0, pitch=-40.0, yaw=lacet))
    log("dos au soleil : lacet %.0f" % lacet)


def regard(monde, hauteur):
    pc, _ = joueur(monde)
    r = pc.get_control_rotation()
    pc.set_control_rotation(unreal.Rotator(roll=0.0, pitch=hauteur, yaw=r.yaw))


def tenir(noms):
    return (0.0, lambda m: etat.__setitem__("tenir", list(noms)))


def appui(nom, duree=0.1):
    return [(0.0, lambda m: etat.__setitem__("tenir", etat["tenir"] + [nom])), (duree, lambda m: etat.__setitem__("tenir", [x for x in etat["tenir"] if x != nom]))]


def commande(texte):
    return (0.0, lambda m: unreal.SystemLibrary.execute_console_command(m, texte))


def viser(nom, molette):
    f = [(0.4, lambda m: None), tenir(["IA_RightMouseButton"]), (1.3, lambda m: sonde(m, nom + ", clic droit tenu"))]
    # la stabilite au repos : le point rouge (axe du canon) et la mire, image par image pendant 2 s
    f += [(0.0, lambda m: etat.__setitem__("fondu", "stable au repos " + nom.replace(",", ""))), (2.0, lambda m: etat.__setitem__("fondu", None))]
    if ETUDE:
        for i in (1, 2, 3):
            f += [(0.3, lambda m: None)] + appui(molette) + [(0.9, lambda m, i=i: sonde(m, "%s, clic droit + clic molette x%d" % (nom, i)))]
    f += [(0.3, lambda m: None), tenir(["IA_RightMouseButton", "IA_LeftMouseButton"]), (0.5, lambda m: sonde(m, nom + ", en tir vise")), tenir(["IA_RightMouseButton"]),
          (0.3, lambda m: sonde(m, nom + ", 0.3 s apres la rafale", False)), tenir([]), (0.9, lambda m: None)]
    return f


def programme():
    molette = "IA_AimModeVisibility" if "IA_AimModeVisibility" in actions else "IA_MMB_Button"
    log("actions du pack pour la vue : " + ", ".join(sorted(n for n in actions if any(m in n.lower() for m in ("cam", "aim", "mmb", "view", "scope", "zoom")))))
    f = [commande("HotPoint.MenusPack.Memoriser"), (5.0, lambda m: sonde(m, "depart, a la hanche"))]
    for arme, nom in (() if MARCHE else ((0, "fusil"), (1, "pistolet"))):
        f += [commande("HotPoint.JoueurPack.Arme %d" % arme), (1.6, lambda m: None)]
        f += viser(nom + ", 3e personne", molette)
        f += [commande("HotPoint.JoueurPack.Vue 1"), (1.2, lambda m, nom=nom: sonde(m, nom + ", 1re personne, a la hanche"))]
        f += [tenir(["IA_LeftMouseButton"]), (0.45, lambda m, nom=nom: sonde(m, nom + ", 1re personne, en tir a la hanche")), tenir([]), (0.9, lambda m: None)]
        f += viser(nom + ", 1re personne", molette)
        f += [commande("HotPoint.JoueurPack.Vue 3"), (1.2, lambda m: None)]
    # 1re personne, fusil : en marche, en course, en recharge. L arme doit rester visible et l oeil ne doit pas sauter avec les mains :
    # on releve la place de l oeil (dans le repere du joueur) a chaque image.
    f += [commande("HotPoint.JoueurPack.Arme 0"), (1.6, lambda m: None), (0.0, tourner), (0.6, lambda m: None)]
    f += [commande("HotPoint.JoueurPack.Touche W tenir"), (0.6, lambda m: releve("temoin 3e personne, en marche")), (1.5, lambda m: fin_releve())]
    f += [commande("HotPoint.JoueurPack.Touche W lacher"), (1.0, lambda m: None), commande("HotPoint.JoueurPack.Vue 1"), (1.2, lambda m: None)]
    f += [(0.0, lambda m: releve("a l arret")), (1.0, lambda m: fin_releve())]
    f += [(0.0, retour), (0.5, lambda m: None)]
    f += [commande("HotPoint.JoueurPack.Touche W tenir"), (0.6, lambda m: releve("en marche")), (1.2, lambda m: sonde(m, "fusil, 1re personne, en marche")), (0.3, lambda m: fin_releve())]
    f += [commande("HotPoint.JoueurPack.Touche LeftShift tenir"), (0.8, lambda m: releve("en course")), (1.2, lambda m: sonde(m, "fusil, 1re personne, en course")), (0.3, lambda m: fin_releve())]
    f += [commande("HotPoint.JoueurPack.Touche LeftShift lacher"), commande("HotPoint.JoueurPack.Touche W lacher"), (1.0, lambda m: None)]
    # en visee en marche (la mire balance un peu, l oeil ne bouge pas), puis saut, ecart, accroupi
    f += [(0.0, retour), (0.5, lambda m: None)]
    f += [commande("HotPoint.JoueurPack.Touche W tenir"), tenir(["IA_RightMouseButton"]), (0.8, lambda m: releve("en visee en marche")), (0.0, lambda m: etat.__setitem__("fondu", "stable en marche fusil 1re personne")),
          (1.0, lambda m: sonde(m, "fusil, 1re personne, en visee en marche")), (0.3, lambda m: fin_releve()), (0.0, lambda m: etat.__setitem__("fondu", None)), tenir([]), (0.6, lambda m: None)]
    f += [commande("HotPoint.JoueurPack.Touche W lacher"), (0.0, retour), (0.5, lambda m: None), commande("HotPoint.JoueurPack.Touche W tenir"), (0.5, lambda m: None)]
    f += [commande("HotPoint.JoueurPack.Touche SpaceBar"), (0.0, lambda m: releve("en saut")), (0.35, lambda m: sonde(m, "fusil, 1re personne, en saut")), (0.9, lambda m: fin_releve())]
    f += [commande("HotPoint.JoueurPack.Touche W lacher"), (0.0, retour), (0.5, lambda m: None), commande("HotPoint.JoueurPack.Touche W tenir"), (0.5, lambda m: None)]
    f += [commande("HotPoint.JoueurPack.Touche LeftAlt"), (0.0, lambda m: releve("en ecart")), (0.3, lambda m: sonde(m, "fusil, 1re personne, en ecart")), (0.9, lambda m: fin_releve())]
    f += [commande("HotPoint.JoueurPack.Touche W lacher"), (0.8, lambda m: None)]
    f += [(0.0, retour), (0.5, lambda m: None)]
    f += [commande("HotPoint.JoueurPack.Touche LeftControl"), (1.2, lambda m: sonde(m, "fusil, 1re personne, accroupi a la hanche")), tenir(["IA_RightMouseButton"]),
          (1.0, lambda m: sonde(m, "fusil, 1re personne, accroupi clic droit tenu")), tenir([]), (0.5, lambda m: None), commande("HotPoint.JoueurPack.Touche LeftControl"), (1.0, lambda m: None)]
    f += [(0.0, retour), (0.5, lambda m: None)]
    f += [(0.0, lambda m: regard(m, 35.0)), (1.0, lambda m: sonde(m, "fusil, 1re personne, regard a +35 degres")), (0.0, lambda m: regard(m, -35.0)),
          (1.0, lambda m: sonde(m, "fusil, 1re personne, regard a -35 degres")), (0.0, lambda m: regard(m, 0.0)), (0.8, lambda m: None)]
    f += [(0.0, retour), (0.5, lambda m: None)]
    f += [commande("HotPoint.JoueurPack.Touche R"), (0.0, lambda m: releve("en recharge"))]
    for i, t in enumerate((0.35, 0.4, 0.4, 0.4, 0.4)):
        f += [(t, lambda m, i=i: sonde(m, "fusil, 1re personne, en recharge (%d sur 5)" % (i + 1)))]
    f += [(0.6, lambda m: fin_releve())]
    f += [commande("HotPoint.JoueurPack.Vue 3"), (1.2, lambda m: None), commande("HotPoint.JoueurPack.Arme 1"), (1.6, lambda m: None)]
    # Saved/Claude/TJ1/pivot.txt : ou va l oeil lie a l arme quand le regard monte et descend (pour caler le pivot du regard), par arme
    if PIVOT:
        f = [commande("HotPoint.MenusPack.Memoriser"), (5.0, lambda m: None), commande("HotPoint.JoueurPack.TenueApprise 0"), commande("HotPoint.JoueurPack.OeilSuiviHaut 1")]
        for arme, nom in ((0, "fusil"), (1, "pistolet")):
            f += [commande("HotPoint.JoueurPack.Vue 3"), (0.8, lambda m: None), commande("HotPoint.JoueurPack.Arme %d" % arme), (1.8, lambda m: None), commande("HotPoint.JoueurPack.Vue 1"), (1.2, lambda m: None)]
            for h in (-60, -40, -20, 0, 20, 40, 60):
                f += [(0.0, lambda m, h=h: regard(m, float(h))), (1.0, lambda m, h=h, nom=nom: releve("%s regard %+d" % (nom, h))), (0.5, lambda m: fin_releve())]
        f += [(0.0, lambda m: regard(m, 0.0)), commande("HotPoint.JoueurPack.Vue 3"), (0.8, lambda m: None), commande("HotPoint.MenusPack.Remettre"), (0.5, fin)]
        return f
    # Saved/Claude/TJ1/cale.txt : calage du point rouge du fusil sur le centre de l ecran, regard vers le ciel (fond uni) : une capture
    # par reglage de l oeil (« droite haut » en cm, une ligne par reglage dans le fichier) ; lire ensuite Tools/joueur/mesurer_point.py
    if CALE:
        reglages = [l.split() for l in io.open(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Saved/Claude/TJ1/cale.txt", encoding="utf-8").read().splitlines() if len(l.split()) == 2]
        f = [commande("HotPoint.MenusPack.Memoriser"), (5.0, lambda m: None), commande("HotPoint.JoueurPack.Arme 0"), (1.8, lambda m: None), commande("HotPoint.JoueurPack.Vue 1"),
             (1.0, lambda m: regard(m, 55.0)), (0.5, lambda m: None), tenir(["IA_RightMouseButton"]), (1.2, lambda m: None)]
        for d, h in reglages:
            f += [commande("HotPoint.JoueurPack.ViseurDroiteFusil " + d), commande("HotPoint.JoueurPack.ViseurHautFusil " + h), (0.7, lambda m, d=d, h=h: sonde(m, "cale droite %s haut %s" % (d, h)))]
        f += [tenir([]), (0.5, lambda m: regard(m, 0.0)), commande("HotPoint.JoueurPack.Vue 3"), (0.8, lambda m: None), commande("HotPoint.MenusPack.Remettre"), (0.5, fin)]
        return f
    # Saved/Claude/TJ1/fonds.txt : le point rouge du fusil en visee sur plusieurs FONDS (ciel, facade claire, voiture rouge, ombre...) et
    # avec plusieurs reglages : une ligne par capture, « lacet hauteur taille force tir nom » (lacet et hauteur en degres depuis le
    # regard de depart ; taille et force : HotPoint.JoueurPack.PointRougeTaille / PointRougeForce ; tir : 1 = en rafale).
    if FONDS:
        lignes = [l.split(None, 5) for l in io.open(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Saved/Claude/TJ1/fonds.txt", encoding="utf-8").read().splitlines() if len(l.split(None, 5)) == 6]
        f = [commande("HotPoint.MenusPack.Memoriser"), (5.0, lambda m: etat.__setitem__("lacet0", joueur(m)[0].get_control_rotation().yaw)), commande("HotPoint.JoueurPack.Arme 0"), (1.8, lambda m: None),
             commande("HotPoint.JoueurPack.Vue 1"), (1.0, lambda m: None), tenir(["IA_RightMouseButton"]), (1.2, lambda m: None)]
        for lacet, hauteur, taille, force, tir, nom in lignes:
            f += [(0.0, lambda m, lacet=lacet, hauteur=hauteur: joueur(m)[0].set_control_rotation(unreal.Rotator(roll=0.0, pitch=float(hauteur), yaw=etat["lacet0"] + float(lacet)))),
                  commande("HotPoint.JoueurPack.PointRougeTaille " + taille), commande("HotPoint.JoueurPack.PointRougeForce " + force)]
            if tir == "1":
                f += [(0.5, lambda m: None), tenir(["IA_RightMouseButton", "IA_LeftMouseButton"]), (0.45, lambda m, nom=nom: sonde(m, "fond " + nom)), tenir(["IA_RightMouseButton"]), (0.4, lambda m: None)]
            else:
                f += [(0.8, lambda m, nom=nom: sonde(m, "fond " + nom))]
        f += [tenir([]), (0.5, lambda m: regard(m, 0.0)), commande("HotPoint.JoueurPack.Vue 3"), (0.8, lambda m: None), commande("HotPoint.MenusPack.Remettre"), (0.5, fin)]
        return f
    # Saved/Claude/TJ1/ombre.txt : l ombre du joueur au sol, dos au soleil (regard a -40 degres) : 3e personne sans viser (temoin),
    # puis 1re personne a la hanche, en visee, et 3e personne en visee. Elle ne doit ni pencher ni sauter.
    if OMBRE:
        f = [commande("HotPoint.MenusPack.Memoriser"), (5.0, lambda m: None), commande("HotPoint.JoueurPack.Arme 0"), (1.8, lambda m: None), (0.0, tourner), (0.3, lambda m: dos_au_soleil(m)),
             (1.2, lambda m: sonde(m, "ombre, 3e personne, sans viser (temoin)")), tenir(["IA_RightMouseButton"]), (1.0, lambda m: sonde(m, "ombre, 3e personne, clic droit tenu")), tenir([]), (0.8, lambda m: None),
             commande("HotPoint.JoueurPack.Vue 1"), (1.2, lambda m: sonde(m, "ombre, 1re personne, hanche")), tenir(["IA_RightMouseButton"]), (1.0, lambda m: sonde(m, "ombre, 1re personne, clic droit tenu")),
             tenir([]), (0.6, lambda m: None), commande("HotPoint.JoueurPack.Vue 3"), (0.8, lambda m: None), commande("HotPoint.MenusPack.Remettre"), (0.5, fin)]
        return f
    # Saved/Claude/TJ1/conditions.txt : les conditions du chef sur l arme amenee a l oeil (15/11) : regard a +60 et -60 degres, pas de
    # cote, accroupi regard bas, ombre du joueur a la hanche et en visee, et le FONDU d entree et de sortie de visee image par image.
    if CONDITIONS:
        f = [commande("HotPoint.MenusPack.Memoriser"), (5.0, lambda m: None), commande("HotPoint.JoueurPack.Arme 0"), (1.8, lambda m: None), (0.0, tourner), (0.5, lambda m: None),
             commande("HotPoint.JoueurPack.Vue 1"), (1.2, lambda m: None)]
        for h in (60.0, -60.0):
            f += [(0.0, lambda m, h=h: regard(m, h)), (1.0, lambda m, h=h: sonde(m, "fusil, 1re personne, regard a %+d degres, hanche" % h)), tenir(["IA_RightMouseButton"]),
                  (1.0, lambda m, h=h: sonde(m, "fusil, 1re personne, regard a %+d degres, clic droit tenu" % h)), tenir([]), (0.6, lambda m: None)]
        f += [(0.0, lambda m: regard(m, 0.0)), (0.5, lambda m: None), commande("HotPoint.JoueurPack.Touche D tenir"), (1.0, lambda m: sonde(m, "fusil, 1re personne, pas de cote, hanche")),
              tenir(["IA_RightMouseButton"]), (0.9, lambda m: sonde(m, "fusil, 1re personne, pas de cote, clic droit tenu")), tenir([]), commande("HotPoint.JoueurPack.Touche D lacher"), (0.8, lambda m: None)]
        f += [(0.0, retour), (0.5, lambda m: None), commande("HotPoint.JoueurPack.Touche LeftControl"), (0.0, lambda m: regard(m, -60.0)), (1.3, lambda m: sonde(m, "fusil, 1re personne, accroupi, regard a -60 degres")),
              commande("HotPoint.JoueurPack.Touche LeftControl"), (1.0, lambda m: None)]
        # l ombre : regard a -35 degres (elle tombe devant le joueur a cet endroit), a la hanche puis en visee
        f += [(0.0, retour), (0.3, lambda m: regard(m, -35.0)), (1.0, lambda m: sonde(m, "ombre, 1re personne, hanche")), tenir(["IA_RightMouseButton"]),
              (1.0, lambda m: sonde(m, "ombre, 1re personne, clic droit tenu")), tenir([]), (0.6, lambda m: None), commande("HotPoint.JoueurPack.Vue 3"), (1.2, lambda m: None),
              tenir(["IA_RightMouseButton"]), (1.0, lambda m: sonde(m, "ombre, 3e personne, clic droit tenu")), tenir([]), (0.8, lambda m: None)]
        # le fondu : la place de la mire a chaque image pendant l entree puis la sortie de visee (1re personne puis 3e)
        for vue, nom in (("1", "1re"), ("3", "3e")):
            f += [commande("HotPoint.JoueurPack.Vue " + vue), (0.0, lambda m: regard(m, 0.0)), (1.2, lambda m: None)]
            f += [(0.0, lambda m, nom=nom: etat.__setitem__("fondu", "fondu entree %s" % nom)), tenir(["IA_RightMouseButton"]), (0.7, lambda m: etat.__setitem__("fondu", None))]
            f += [(0.3, lambda m, nom=nom: etat.__setitem__("fondu", "fondu sortie %s" % nom)), tenir([]), (0.7, lambda m: etat.__setitem__("fondu", None))]
        f += [commande("HotPoint.JoueurPack.Vue 3"), (0.8, lambda m: None), commande("HotPoint.MenusPack.Remettre"), (0.5, fin)]
        return f
    # la touche C (par le chemin du clavier)
    f += [commande("HotPoint.JoueurPack.Touche C"), (1.2, lambda m: sonde(m, "apres la touche C (attendu : 1re personne)", False))]
    f += [commande("HotPoint.JoueurPack.Touche C"), (1.2, lambda m: sonde(m, "apres C encore (attendu : 3e personne, tete revenue, arme rendue a la tenue du pack)"))]
    f += [commande("HotPoint.MenusPack.Remettre"), (0.5, lambda m: None)]
    f += [(0.5, fin)]
    return f


def fin(monde):
    unreal.unregister_slate_post_tick_callback(etat["h"])
    log("FINI")
    unreal.SystemLibrary.execute_console_command(monde, "quit")


def tic(dt):
    monde = unreal.find_object(None, "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve")
    if monde is None:
        return
    try:
        pc, pion = joueur(monde)
        if etat["tenir"]:
            sous = etat.get("sous") or unreal.find_object(None, "/Engine/Transient.GameEngine_0:LocalPlayer_0.EnhancedInputLocalPlayerSubsystem_0")
            etat["sous"] = sous
            for nom in etat["tenir"]:
                if nom in actions and sous:
                    sous.inject_input_vector_for_action(actions[nom], unreal.Vector(1.0, 0.0, 0.0), [], [])
        if etat.get("releve") is not None and pion and pc:
            cam = pc.get_editor_property("player_camera_manager")
            v = pion.get_actor_transform().inverse_transform_location(cam.get_camera_location())
            etat["releve"]["points"].append((v.x, v.y, v.z))
            t = pion.get_actor_transform().inverse_transform_location(pion.get_editor_property("mesh").get_socket_location("head"))
            etat["releve"].setdefault("tete", []).append(t.z)
            etat["releve"].setdefault("accroupi", []).append(bool(pion.get_editor_property("is_crouched")))
            etat["releve"].setdefault("vitesse", []).append(pion.get_velocity().length())
        if etat.get("fondu"):
            etat["nf"] = etat.get("nf", 0) + 1
            unreal.SystemLibrary.execute_console_command(monde, "HotPoint.JoueurPack.MesureViseur %s image %d" % (etat["fondu"], etat["nf"]))
        etat["attente"] -= dt
        if etat["attente"] > 0:
            return
        if not etat.get("pret"):
            if pion is None:
                etat["attente"] = 5.0
                return
            imc = unreal.load_asset(IN + "IMC_RPG_Engine")
            for m in list(imc.get_editor_property("default_key_mappings").get_editor_property("mappings")):
                a = m.get_editor_property("action")
                if a:
                    actions[a.get_name()] = a
            etat["pret"] = True
            etat["file"] = programme()
        if not etat["file"]:
            return
        _, action = etat["file"].pop(0)
        action(monde)
        etat["attente"] = etat["file"][0][0] if etat["file"] else 0.0
    except Exception as e:
        etat["erreurs"] += 1
        if etat["erreurs"] <= 5:
            unreal.log_error("TJ1 VISEE : erreur : %s" % e)
        etat["attente"] = 1.0
        if etat["erreurs"] > 8:
            fin(monde)


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
