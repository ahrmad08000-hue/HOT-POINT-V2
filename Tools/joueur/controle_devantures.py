# 25/12 : ce qui compose chaque devanture de magasin (visible et solide), et sa photo vue de la rue puis du dedans.
#   .\Tools\joueur\controle.ps1 -Script controle_devantures -Dossier devantures -LimiteMin 5 -LigneEnPlus "-Lobby"
import csv
import math
import sys

import unreal

VILLE = "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"
GS, S, V = unreal.GameplayStatics, unreal.SystemLibrary, unreal.Vector
etat = {"t": None, "h": None, "i": 0}
TYPES = ("BIJOUTERIE", "ARMURERIE", "SUPERETTE", "TABAC", "BAR", "PHARMACIE", "BOULANGERIE", "SNACK", "BOUTIQUE", "PLANQUE")
RACINE = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
LIEUX = [l for l in csv.DictReader(open(RACINE + "Data/VilleNeuve/Lieux_VilleNeuve.csv", encoding="utf-8-sig")) if l["type"] in TYPES]


def log(t):
    unreal.log_warning("DEVANTURES : " + t)


def pose(l):
    a = math.radians(float(l["lacet_deg"]))
    return V(float(l["x_m"]) * 100, float(l["y_m"]) * 100, float(l["z_m"]) * 100), V(math.cos(a), math.sin(a), 0), float(l["longueur_m"]) * 100, float(l["largeur_m"]) * 100


def matiere(comp):
    try:
        return ",".join(sorted({m.get_name() for m in comp.get_materials() if m}))[:120]
    except Exception:
        return "-"


def dire(l):
    def f(monde):
        o, d, lo, la = pose(l)
        cote = V(-d.y, d.x, 0)
        log("%s lacet %s longueur %s largeur %s z %.2f" % (l["Name"], l["lacet_deg"], l["longueur_m"], l["largeur_m"], o.z / 100))
        # les faces : distance du centre au mur, du dehors vers le centre, sur 4 directions, a 5 places et 2 hauteurs
        for nom, ax, tr in (("+x", d, cote), ("-x", d * -1, cote), ("+y", cote, d), ("-y", cote * -1, d)):
            r = []
            for k in (-300, -150, 0, 150, 300):
                for h in (50, 150):
                    q = o + tr * k + V(0, 0, h)
                    t = S.line_trace_single(monde, q + ax * 1200, q, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, True, [], unreal.DrawDebugTrace.NONE, True)
                    x = t.to_tuple() if t else None
                    r.append("%d:%s" % ((x[4] - q).length(), x[9].get_actor_label()[:16] if x[9] else "?") if x and x[0] else "-")
            log("   mur %s %s" % (nom, " ".join(r)))
        # les instances (HISM) dans l'emprise
        for a in GS.get_all_actors_with_tag(monde, "x") or []:
            pass
        vus = {}
        for a in etat["hism"]:
            for c in a.get_components_by_class(unreal.InstancedStaticMeshComponent):
                if not c.static_mesh:
                    continue
                n = c.get_instances_overlapping_box(unreal.Box(o + V(-700, -700, -50), o + V(700, 700, 400)), True)
                if n:
                    vus[(a.get_actor_label(), c.static_mesh.get_name())] = len(n)
        log("   pieces %s" % " ".join("%s/%s x%d" % (k[0][:22], k[1], n) for k, n in sorted(vus.items())))
    return f


def plan_au_sol(l):
    """Carte des places libres pour un joueur (rayon 35 cm), pas de 40 cm : la rue en haut, + y a droite."""
    def f(monde):
        o, d, lo, la = pose(l)
        cote = V(-d.y, d.x, 0)
        genres = [unreal.ObjectTypeQuery.OBJECT_TYPE_QUERY1, unreal.ObjectTypeQuery.OBJECT_TYPE_QUERY2]
        nx, ny = int((la / 2 + 320) / 40), int((lo / 2 + 200) / 40)
        log("PLAN %s : profondeur +-%.1f m, largeur +-%.1f m" % (l["Name"], la / 200, lo / 200))
        for i in range(nx, -nx - 1, -1):
            r = ""
            for j in range(-ny, ny + 1):
                q = o + d * (40.0 * i) + cote * (40.0 * j) + V(0, 0, 14 + 40 + 75)
                t = S.capsule_overlap_components(monde, q, 35.0, 75.0, genres, unreal.PrimitiveComponent, [])
                c = "."
                for x in t or []:
                    n = x.get_owner().get_actor_label()
                    c = "#" if n.startswith("VN_Bat") else "K" if n.startswith("VN_Fac") else "v" if "Vitre" in n else "m" if "Commerce" in n or "Article" in n or "Objectif" in n else c if "Player" in n or "Joueur" in n or "PNJ" in n or "Civil" in n else "o"
                    if c == "m":
                        break
                r += c
            log("   %+5.1f %s" % (0.4 * i, r))
    return f


def preparer(monde):
    etat["hism"] = [a for a in GS.get_all_actors_of_class(monde, unreal.Actor) if a.get_component_by_class(unreal.InstancedStaticMeshComponent)]
    log("%d acteurs a pieces" % len(etat["hism"]))


def photo(l, dehors):
    def f(monde):
        o, d, lo, la = pose(l)
        ou = o + d * (max(lo, la) / 2 + 750 if dehors else -150) + V(0, 0, 130)
        p = GS.get_player_pawn(monde, 0)
        p.set_actor_location(ou, False, True)
        GS.get_player_controller(monde, 0).set_control_rotation(unreal.MathLibrary.find_look_at_rotation(ou, o + V(0, 0, 150) + d * (0 if dehors else 600)))
    return f


def par_la_porte(s):
    """Sur le seuil, le regard vers le dedans (portes de Tools/ville_neuve/devantures.py)"""
    def f(monde):
        ou, dd = V(s[2][0] + s[3][0] * 30, s[2][1] + s[3][1] * 30, 130), V(s[3][0], s[3][1], 0)
        GS.get_player_pawn(monde, 0).set_actor_location(ou, False, True)
        GS.get_player_controller(monde, 0).set_control_rotation(unreal.MathLibrary.find_look_at_rotation(ou, ou + dd * 300 + V(0, 0, -30)))
    return f


def prendre(nom):
    def f(m):
        log("CAPTURE " + nom)
        S.execute_console_command(m, "shot")
    return f


def c(texte):
    return lambda m: S.execute_console_command(m, texte)


PLAN = [(6.0, c("HotPoint.Lobby.ArmesOuvertes 0")), (0.3, c("HotPoint.Lobby.Demander camp 1")), (1.5, c("HotPoint.Lobby.Demander pret 1")), (22.0, preparer)]
if "-Plan" in unreal.SystemLibrary.get_command_line():
    PLAN += [(0.05, plan_au_sol(l)) for l in LIEUX]
else:
    PLAN += [(0.05, dire(l)) for l in LIEUX if "-Dire" in unreal.SystemLibrary.get_command_line()]
for l in [] if "-Plan" in unreal.SystemLibrary.get_command_line() else LIEUX:
    PLAN += [(0.3, photo(l, True)), (1.6, prendre(l["Name"] + " dehors"))]
if "-Dedans" in unreal.SystemLibrary.get_command_line():
    sys.path[:0] = [RACINE + "Tools/ville_neuve", RACINE + "Tools/facades"]
    import devantures
    for s in devantures.seuils():
        if s[1] == "rue":
            PLAN += [(0.3, par_la_porte(s)), (1.8, prendre(s[0] + " dedans"))]
PLAN += [(0.8, lambda m: None)]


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
