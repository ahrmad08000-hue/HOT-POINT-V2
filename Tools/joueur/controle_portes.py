# 25/12 : marche VRAIE (touche Avancer tenue) a travers chaque porte des petits magasins et des planques (Tools/ville_neuve/devantures.py) :
# de la rue vers le dedans, puis du dedans vers l'arriere ; et chemins de la police de la rue a chaque employe et objectif.
#   .\Tools\joueur\controle.ps1 -Script controle_portes -Dossier portes -LimiteMin 4 -LigneEnPlus "-Lobby"
import math
import sys

import unreal

RACINE = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
sys.path[:0] = [RACINE + "Tools/ville_neuve", RACINE + "Tools/facades"]
import devantures                                           # noqa: E402

VILLE = "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"
GS, S, V, N = unreal.GameplayStatics, unreal.SystemLibrary, unreal.Vector, unreal.NavigationSystemV1
etat = {"t": None, "h": None, "i": 0, "bons": 0, "tous": 0}


def log(t):
    unreal.log_warning("PORTES : " + t)


def c(texte):
    return lambda m: S.execute_console_command(m, texte)


def sens(s):
    """Rue : on entre. Fond : on sort."""
    k = 1 if s[1] == "rue" else -1
    return V(s[2][0], s[2][1], 0), V(s[3][0] * k, s[3][1] * k, 0)


def devant(s):
    def f(monde):
        q, d = sens(s)
        ou = q - d * 170 + V(0, 0, 118)
        GS.get_player_pawn(monde, 0).set_actor_location(ou, False, True)
        GS.get_player_controller(monde, 0).set_control_rotation(unreal.MathLibrary.find_look_at_rotation(ou, ou + d * 500))
    return f


def passe(s):
    def f(monde):
        c("HotPoint.JoueurPack.Touche W lacher")(monde)
        q, d = sens(s)
        p = GS.get_player_pawn(monde, 0).get_actor_location()
        loin = (p.x - q.x) * d.x + (p.y - q.y) * d.y
        etat["tous"] += 1
        etat["bons"] += loin > 60
        log("%s %s %s : %.1f m au-dela de la porte, hauteur %.1f" % ("ok " if loin > 60 else "NON", s[0], s[1], loin / 100, p.z / 100))
    return f


def police(monde):
    log("TOTAL : %d portes franchies a pied sur %d" % (etat["bons"], etat["tous"]))
    for classe, haut in (("HotPointEmploye", 100), ("HotPointObjectif", 200)):
        bons = tous = 0
        for a in GS.get_all_actors_of_class(monde, getattr(unreal, classe)):
            l = a.get_actor_location()
            p = N.project_point_to_navigation(monde, l, None, None, V(160, 160, haut))
            ok = False
            for k in range(12) if p else ():
                t = math.radians(30 * k)
                r = 2000 + 500 * (k % 6)
                q = N.project_point_to_navigation(monde, p + V(math.cos(t) * r, math.sin(t) * r, 0), None, None, V(300, 300, 250))
                ch = N.find_path_to_location_synchronously(monde, q, p) if q else None
                if ch is not None and ch.is_valid() and not ch.is_partial():
                    ok = True
                    break
            tous += 1
            bons += ok
            if not ok:
                log("POLICE NON %s %s %d %d %.1f (%s)" % (classe, a.get_name(), l.x / 100, l.y / 100, l.z / 100, "hors chemins" if p is None else "coupe"))
        log("TOTAL POLICE %s : %d sur %d" % (classe, bons, tous))


def vue(x, y, z, dx, dy, dz=0.0):
    """Photo depuis (x, y, z) m vers (x + dx, y + dy, z + dz)"""
    def f(monde):
        ou = V(x * 100, y * 100, z * 100)
        GS.get_player_pawn(monde, 0).set_actor_location(ou, False, True)
        GS.get_player_controller(monde, 0).set_control_rotation(unreal.MathLibrary.find_look_at_rotation(ou, ou + V(dx, dy, dz) * 100))
    return f


def photo(m):
    log("CAPTURE")
    S.execute_console_command(m, "shot showui")


def autour(lieu, recul, z=1.4):
    import csv
    with open(RACINE + "Data/VilleNeuve/Batiments_VilleNeuve.csv", newline="", encoding="utf-8-sig") as g:
        r = next((r for r in csv.DictReader(g) if r["lieu"] == lieu), None)
    if r is None:
        log("lieu absent : " + lieu)
        return []
    a0, x, y = math.radians(float(r["lacet_deg"])), float(r["x_m"]), float(r["y_m"])
    plan = []
    for k in range(4):
        a = a0 + k * math.pi / 2
        d = (float(r["profondeur_m"]) if k % 2 == 0 else float(r["longueur_m"])) / 2 + recul
        plan += [(0.3, vue(x + math.cos(a) * d, y + math.sin(a) * d, z, -math.cos(a) * 9, -math.sin(a) * 9)), (2.2, photo)]
    return plan


COURT = "-Court" in S.get_command_line()                    # la bijouterie et les photos de l'entrepot, du snack et d'une planque
PLAN = [(6.0, c("HotPoint.Lobby.ArmesOuvertes 0")), (0.3, c("HotPoint.Lobby.Demander camp 1")), (1.5, c("HotPoint.Lobby.Demander pret 1")), (28.0, c("HotPoint.JoueurPack.Touche W lacher"))]
for _s in devantures.seuils():
    if not COURT or _s[0].startswith(("BIJ", "SUPERETTE")):
        PLAN += [(0.1, devant(_s))]
        if _s[0].startswith("SUPERETTE") and _s[1] == "rue":    # 04.5 : la porte coulissante s'ouvre avec E
            PLAN += [(0.6, c("HotPoint.JoueurPack.Touche E tenir")), (0.3, c("HotPoint.JoueurPack.Touche E lacher")), (0.3, photo)]
        PLAN += [(0.35, c("HotPoint.JoueurPack.Touche W tenir")), (1.5, passe(_s))]
if "-Interieurs" in S.get_command_line():                   # une photo de l'interieur, juste apres la porte de la rue
    for _s in devantures.seuils():
        if _s[1] == "rue":
            PLAN += [(0.2, vue(_s[2][0] / 100 + _s[3][0] * 0.6, _s[2][1] / 100 + _s[3][1] * 0.6, 1.2, _s[3][0] * 5, _s[3][1] * 5, -0.4)), (1.8, photo)]
if COURT:
    for _n, _r in (("COMMISSARIAT_1", 14.0), ("STATION", 16.0), ("STATION_2", 16.0), ("RESTAURANT", 14.0), ("CONCESSION", 14.0)):
        PLAN += autour(_n, _r, 3.0)[:4]
else:
    PLAN += [(0.3, police)]
PLAN += [(0.5, lambda m: None)]


def tic(dt):
    monde = unreal.find_object(None, VILLE)
    if monde is None or GS.get_player_pawn(monde, 0) is None:
        return
    if etat["t"] is None:
        etat["t"] = 0.0
        return
    etat["t"] += min(dt, 0.2)
    while etat["i"] < len(PLAN) and etat["t"] >= PLAN[etat["i"]][0]:
        attente, action = PLAN[etat["i"]]
        etat["t"] -= attente
        etat["i"] += 1
        try:
            action(monde)
        except Exception as e:
            log("RATE %s" % e)
    if etat["i"] >= len(PLAN):
        log("FINI")
        unreal.unregister_slate_post_tick_callback(etat["h"])
        S.execute_console_command(monde, "quit")


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
