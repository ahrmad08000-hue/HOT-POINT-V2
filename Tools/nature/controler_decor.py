"""TG2 (26/12) : le décor est-il logique ? (créateur : « parcours rue par rue, trottoir par trottoir, que tout soit logique et cohérent »)

Éditeur ouvert sur la ville, par le MCP ; ne change rien. Chaque arbre, meuble ou objet posé en ville est contrôlé :
  CHAUSSEE   sur la route ;  FLOTTE / ENTERRE  pas à la hauteur du sol ;  MUR  dans un immeuble ou collé à lui ;  COURONNE  feuillage dans une façade ;
  PORTE  devant une porte ;  DOUBLE  dans un autre objet ;  DOS  un banc ou un abribus qui regarde un mur, ou tourne le dos à sa rue ;  VIDE  hors du sol de la ville.
Écrit Saved/Claude/TG2/controle.json (une ligne par défaut) et le bilan au journal."""
import collections
import csv
import json
import math
import os
import sys

import unreal

RACINE = os.path.normpath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
sys.path.insert(0, os.path.join(RACINE, "Tools", "ville_neuve"))
import plan as P  # noqa: E402

V = unreal.Vector
MONDE = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
# genre : (début du nom du maillage, rayon au sol en m, demi-longueur le long de X, écart de hauteur toléré en cm)
GENRES = [("SM_NAT_Buisson", "BUISSON", 0.7, 0, 30), ("SM_NAT_", "ARBRE", 0.45, 0, 45), ("SM_VN_Arbre_", "ARBRE", 0.45, 0, 45), ("SM_OBJ_Banc", "BANC", 0.35, 0.95, 14),
          ("SM_OBJ_Corbeille", "CORBEILLE", 0.27, 0, 14), ("SM_OBJ_Lampadaire", "LAMPADAIRE", 0.25, 0, 20), ("SM_OBJ_Potelet", "POTELET", 0.09, 0, 16),
          ("SM_OBJ_Garde_Corps", "GARDE_CORPS", 0.06, 1.0, 40), ("SM_OBJ_Abribus", "ABRIBUS", 0.75, 1.7, 16), ("SM_OBJ_Terrasse", "TERRASSE", 1.0, 0, 14),
          ("SM_OBJ_Jardiniere", "JARDINIERE", 0.45, 0, 14), ("SM_OBJ_Range_Velo", "RANGE_VELO", 0.8, 0.7, 14), ("SM_OBJ_Kiosque", "KIOSQUE", 1.5, 0, 16),
          ("SM_OBJ_Colonne", "COLONNE", 0.7, 0, 16), ("SM_OBJ_Boite", "BOITE", 0.2, 0, 14), ("SM_OBJ_Bac_Tri", "CONTENEUR", 0.35, 0.8, 16), ("SM_OBJ_Fontaine", "FONTAINE", 2.1, 0, 20),
          ("SM_VN_Mob_Panneau", "PANNEAU", 0.1, 0, 25), ("SM_VN_Mob_Feu", "FEU", 0.15, 0, 25), ("SM_VN_Mob_Borne", "BORNE", 0.18, 0, 25), ("SM_VN_Mob_Scooter", "SCOOTER", 0.4, 0, 20),
          ("SM_VN_Mob_Barriere", "BARRIERE", 0.1, 1.0, 40), ("SM_Trash_2", "CONTENEUR", 0.7, 0, 20), ("SM_Trashbag", "SAC", 0.3, 0, 20), ("SM_Cardboard", "CARTON", 0.3, 0, 20),
          ("SM_PlasticCrate", "CAISSE", 0.3, 0, 20), ("SM_MetalTrashCan", "POUBELLE", 0.3, 0, 20), ("SM_FAC_Pot", "POT", 0.3, 0, 20), ("SM_FAC_Bac", "BAC", 0.4, 0, 20),
          ("SM_FAC_Massif", "MASSIF", 0.6, 0, 30), ("SM_FAC_Borne", "POTELET", 0.12, 0, 20)]
SUR_ROUTE_PERMIS = {"PANNEAU", "GARDE_CORPS", "BARRIERE"}      # tabliers de pont, barrières de chantier : jugés en photo
SOL = ("VN_Sol", "VN_RueModele", "VN_Tablier", "VN_Ouvrage", "VN_Pont", "VN_Rampe", "VN_Decor", "VN_Quai")
BATI = ("VN_Batiments", "VN_Facade", "VN_Kit", "VN_FAC", "VN_Commissariat", "VN_Lieu", "VN_Pignon", "VN_Vitrine", "VN_Cathedrale", "VN_Interieur", "VN_Mur")


def dire(t):
    unreal.log_warning("TG2 " + t)


A_IGNORER = []                                                   # les objets eux-mêmes : un rayon s'arrête au premier obstacle solide


def rayons(a, b, complexe=True):
    r = []
    for h in unreal.SystemLibrary.line_trace_multi(MONDE, a, b, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, complexe, A_IGNORER, unreal.DrawDebugTrace.NONE, True) or []:
        d = h.to_tuple()
        r.append((d[4], d[9].get_actor_label() if d[9] else "", d[3], d[7]))
    return r


objets = []
for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
    nom_a = a.get_actor_label()
    if nom_a in ("VN_Foret_Montagnes",) or nom_a.endswith("_loin"):
        continue
    for c in a.get_components_by_class(unreal.InstancedStaticMeshComponent):
        sm = c.static_mesh
        nom = sm.get_name() if sm else ""
        g = next((g for g in GENRES if nom.startswith(g[0]) and not nom.endswith("_loin")), None)
        if g is None:
            continue
        if not c.is_visible():
            continue
        if a not in A_IGNORER and not nom_a.startswith("VN_RueModele"):
            A_IGNORER.append(a)
        for i in range(c.get_instance_count()):
            t = c.get_instance_transform(i, True)
            objets.append(dict(acteur=nom_a, maillage=nom, comp=c.get_name(), i=i, genre=g[1], r=g[2] * 100, L=g[3] * 100, tol=g[4], x=t.translation.x, y=t.translation.y, z=t.translation.z,
                               lacet=t.rotation.rotator().yaw, e=t.scale3d.z))
dire(f"{len(objets)} objets à contrôler")

plan = P.Plan()
CASE = 4000.0
rues = collections.defaultdict(list)
for t in plan.troncons:
    for (ax, ay), (bx, by) in zip(t.points, t.points[1:]):
        s = (ax * 100, ay * 100, bx * 100, by * 100, t)
        for i in range(int(min(s[0], s[2]) // CASE) - 1, int(max(s[0], s[2]) // CASE) + 2):
            for j in range(int(min(s[1], s[3]) // CASE) - 1, int(max(s[1], s[3]) // CASE) + 2):
                rues[(i, j)].append(s)


def rue_proche(x, y):
    m = None
    for ax, ay, bx, by, t in rues.get((int(x // CASE), int(y // CASE)), ()):
        l2 = (bx - ax) ** 2 + (by - ay) ** 2 or 1e-9
        k = max(0, min(1, ((x - ax) * (bx - ax) + (y - ay) * (by - ay)) / l2))
        px, py = ax + k * (bx - ax), ay + k * (by - ay)
        d = math.hypot(x - px, y - py)
        marge = d - t.type.chaussee * 50
        if m is None or marge < m[0]:
            m = (marge, d, t, px, py)
    return m


portes = collections.defaultdict(list)
for l in csv.DictReader(open(os.path.join(RACINE, "Data", "VilleNeuve", "Batiments_VilleNeuve.csv"), encoding="utf-8-sig")):
    if l["porte_x_m"]:
        x, y, a = float(l["porte_x_m"]) * 100, float(l["porte_y_m"]) * 100, math.radians(float(l["porte_lacet_deg"]))
        portes[(int(x // 500), int(y // 500))].append((x, y, math.cos(a), math.sin(a), l["Name"], l["lieu"]))

voisins = collections.defaultdict(list)
for k, o in enumerate(objets):
    voisins[(int(o["x"] // 500), int(o["y"] // 500))].append(k)
defauts = []


def faute(o, quoi, valeur=0.0, avec=""):
    defauts.append(dict(quoi=quoi, valeur=round(valeur, 1), avec=avec, **{k: (round(v, 1) if isinstance(v, float) else v) for k, v in o.items() if k not in ("r", "L", "tol")}))


for k, o in enumerate(objets):
    x, y, z, g = o["x"], o["y"], o["z"], o["genre"]
    ca, sa = math.cos(math.radians(o["lacet"])), math.sin(math.radians(o["lacet"]))
    # le sol
    s = [h for h in rayons(V(x, y, z + 180), V(x, y, z - 500)) if h[1].startswith(SOL)]
    if not s:
        s2 = [h for h in rayons(V(x, y, z + 3000), V(x, y, z - 3000)) if h[1].startswith(SOL)]
        faute(o, "VIDE" if not s2 else "ENTERRE" if s2[0][0].z > z else "FLOTTE", (z - s2[0][0].z) if s2 else 0)
    else:
        d = z - max(h[0].z for h in s)
        if d > o["tol"]:
            faute(o, "FLOTTE", d)
        elif d < -max(o["tol"], 25) * (2 if g in ("ARBRE", "BUISSON") else 1):
            faute(o, "ENTERRE", d)
    # la chaussée
    r = rue_proche(x, y)
    if r and g not in SUR_ROUTE_PERMIS and r[0] < -10 and not (r[2].type.terre_plein and r[1] < r[2].type.terre_plein * 50 + 20):
        faute(o, "CHAUSSEE", -r[0], r[2].nom)
    # les murs : à hauteur de taille, tout autour
    if g not in ("GARDE_CORPS", "BARRIERE", "POT", "BAC", "MASSIF", "SAC", "CARTON", "CAISSE", "POUBELLE"):
        portee = o["r"] + (60 if g == "ARBRE" else 0)
        pire = None
        for q in range(8):
            a = q * math.pi / 4 + math.radians(o["lacet"])
            l = portee + (o["L"] if q in (0, 4) else 0)
            h = [h for h in rayons(V(x, y, z + 90), V(x + l * math.cos(a), y + l * math.sin(a), z + 90)) if h[1].startswith(BATI)]
            if h and (pire is None or h[0][2] < pire[0]):
                pire = (h[0][2], h[0][1], l)
        dessus = [h for h in rayons(V(x, y, z + 120), V(x, y, z + 2500)) if h[1].startswith(BATI)] if g in ("ARBRE", "LAMPADAIRE", "ABRIBUS", "KIOSQUE") else []
        if pire:
            faute(o, "MUR", pire[2] - pire[0], pire[1])
        elif dessus and g == "ARBRE":
            faute(o, "MUR", 0, "sous " + dessus[0][1])
    if g == "ARBRE":                                            # le feuillage dans une façade
        ray = {"SM_NAT_Tilleul": 200, "SM_NAT_Platane_C": 350, "SM_NAT_Platane": 440, "SM_NAT_Chene": 440, "SM_NAT_Pin": 500, "SM_NAT_Sapin": 330, "SM_NAT_Olivier": 290, "SM_NAT_Cypres": 110}
        R = next((v for n, v in ray.items() if o["maillage"].startswith(n)), 300) * o["e"]
        for q in range(8):
            a = q * math.pi / 4
            h = [h for h in rayons(V(x, y, z + 520 * o["e"]), V(x + R * math.cos(a), y + R * math.sin(a), z + 520 * o["e"])) if h[1].startswith(BATI)]
            if h and h[0][2] < R * 0.55:
                faute(o, "COURONNE", R - h[0][2], h[0][1])
                break
    # les portes
    if g not in ("BUISSON", "GARDE_CORPS", "BARRIERE"):
        for i in range(int(x // 500) - 1, int(x // 500) + 2):
            for j in range(int(y // 500) - 1, int(y // 500) + 2):
                for px, py, nx, ny, b, lieu in portes.get((i, j), ()):
                    av, co = (x - px) * nx + (y - py) * ny, -(x - px) * ny + (y - py) * nx
                    if -60 < av < 260 + o["r"] and abs(co) < 75 + max(o["r"], o["L"] * abs(-ca * ny + sa * nx)):
                        faute(o, "PORTE", av, lieu or b)
    # deux objets l'un dans l'autre
    for i in range(int(x // 500) - 1, int(x // 500) + 2):
        for j in range(int(y // 500) - 1, int(y // 500) + 2):
            for k2 in voisins.get((i, j), ()):
                if k2 <= k:
                    continue
                o2 = objets[k2]
                if abs(o2["z"] - z) > 250 or {g, o2["genre"]} <= {"GARDE_CORPS", "BARRIERE", "POTELET"} or g == o2["genre"] and g in ("BUISSON", "SAC", "CARTON", "CAISSE", "ARBRE"):
                    continue
                dx, dy = o2["x"] - x, o2["y"] - y
                u = max(-o["L"], min(o["L"], dx * ca + dy * sa))                 # point de o le plus proche, le long de sa longueur
                c2, s2_ = math.cos(math.radians(o2["lacet"])), math.sin(math.radians(o2["lacet"]))
                ex, ey = dx - u * ca, dy - u * sa
                w = max(-o2["L"], min(o2["L"], -(ex * c2 + ey * s2_)))
                d = math.hypot(ex + w * c2, ey + w * s2_)
                if d < (o["r"] + o2["r"]) * 0.75:
                    faute(o, "DOUBLE", (o["r"] + o2["r"]) - d, f"{o2['genre']}|{o2['acteur']}|{o2['comp']}|{o2['i']}")
    # le sens : la face regarde +Y
    if g in ("BANC", "ABRIBUS"):
        fx, fy = -sa, ca
        h = [h for h in rayons(V(x, y, z + 70), V(x + fx * 170, y + fy * 170, z + 70)) if h[1].startswith(BATI)]
        if h:
            faute(o, "DOS", h[0][2], "face à " + h[0][1])
        elif g == "ABRIBUS" and r and ((r[3] - x) * fx + (r[4] - y) * fy) < 0.5 * r[1]:
            faute(o, "DOS", r[1], "ne regarde pas " + r[2].nom)
    if k % 2000 == 0:
        dire(f"… {k}")
json.dump(defauts, open(os.path.join(RACINE, "Saved", "Claude", "TG2", "controle.json"), "w", encoding="utf-8"), ensure_ascii=False)
bilan = collections.Counter((d["quoi"], d["genre"]) for d in defauts)
dire(f"{len(defauts)} défauts, {len({(d['acteur'], d['comp'], d['i']) for d in defauts})} objets")
for (q, g), n in sorted(bilan.items(), key=lambda x: (x[0][0], -x[1])):
    dire(f"{q:9} {g:12} {n}")
dire("CONTROLE FINI")
