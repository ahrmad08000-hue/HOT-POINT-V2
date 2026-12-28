"""DA2 (28/12, demande du créateur : moins d'arbres, des palmiers comme sur ses images). En ville (à moins de 45 m d'un
immeuble) les arbres sont espacés : 19 m le long des rues, 14 m ailleurs ; la forêt des montagnes ne change pas. Un arbre de
rue gardé sur trois devient un palmier. Les pieds d'arbre (fosses) des arbres ôtés partent avec eux. Relançable : la
seconde fois il n'y a plus rien à ôter, et les palmiers déjà posés sont gardés.

Unreal (éditeur fermé) : -ExecutePythonScript=".../Tools/ville_neuve/eclaircir_arbres.py"
"""
import collections
import csv
import json
import math
import sys
from pathlib import Path

import unreal as u

RACINE = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
sys.path.insert(0, str(RACINE / "Tools" / "ville_neuve"))
import instances                                                       # noqa: E402

VILLE_M, HAUTEUR_MAX_M = 45.0, 30.0
ECART_RUE_M, ECART_M = 19.0, 14.0
PALMIER_SUR = 3
RUE = "VN_Alignements"
PALMIERS = "VN_Alignements_Palmiers"
HAUTEUR_PALMIER_CM = 900.0


class Grille:
    """Points rangés par cases, pour trouver les voisins sans tout comparer."""

    def __init__(self, pas):
        self.pas, self.cases = pas, collections.defaultdict(list)

    def ajouter(self, x, y, r=0.0):
        self.cases[(int(x // self.pas), int(y // self.pas))].append((x, y, r))

    def voisin(self, x, y, d):
        """Vrai s'il y a un point à moins de d mètres (plus son propre rayon)."""
        i, j, n = int(x // self.pas), int(y // self.pas), int((d + self.pas) // self.pas) + 1
        for a in range(i - n, i + n + 1):
            for b in range(j - n, j + n + 1):
                if any(math.hypot(x - px, y - py) < d + r for px, py, r in self.cases.get((a, b), ())):
                    return True
        return False


ville = Grille(40.0)
with open(RACINE / "Data" / "VilleNeuve" / "Batiments_VilleNeuve.csv", encoding="utf-8-sig") as f:
    for r in csv.DictReader(f):
        ville.ajouter(float(r["x_m"]), float(r["y_m"]), min(30.0, max(float(r["longueur_m"]), float(r["profondeur_m"])) / 2))

assert u.get_editor_subsystem(u.LevelEditorSubsystem).load_level("/Game/VilleNeuve/L_VilleNeuve")
ges = u.get_editor_subsystem(u.EditorActorSubsystem)
acteurs = {a.get_actor_label(): a for a in ges.get_all_level_actors()}


def arbres(c):
    m = c.static_mesh
    return bool(m) and m.get_name().startswith("SM_NAT_") and "Buisson" not in m.get_name()


candidats = []                                                         # (priorité, x, y, z, acteur, composant, indice, pose)
for nom, a in acteurs.items():
    if nom in (PALMIERS, "VN_Halles_Palmiers") or "_loin" in nom or "Foret" in nom:
        continue
    for c in a.get_components_by_class(u.InstancedStaticMeshComponent):
        if not arbres(c):
            continue
        priorite = 0 if nom == RUE else 1 if "Halles" not in nom else 2
        for i in range(c.get_instance_count()):
            t = c.get_instance_transform(i, True)
            x, y, z = t.translation.x / 100, t.translation.y / 100, t.translation.z / 100
            if z < HAUTEUR_MAX_M and ville.voisin(x, y, VILLE_M):
                candidats.append((priorite, round(x, 1), round(y, 1), z, nom, c, i, t))

gardes = Grille(20.0)
deja = acteurs.get(PALMIERS)                                            # relance : les palmiers posés comptent comme arbres
if deja:
    for c in deja.get_components_by_class(u.InstancedStaticMeshComponent):
        for i in range(c.get_instance_count()):
            t = c.get_instance_transform(i, True)
            gardes.ajouter(t.translation.x / 100, t.translation.y / 100)

oter, rue = collections.defaultdict(list), []
pieds_otes = Grille(20.0)
compte = collections.Counter()
for prio, x, y, z, nom, c, i, t in sorted(candidats, key=lambda k: (k[0], k[1], k[2])):
    if gardes.voisin(x, y, ECART_RUE_M if nom == RUE else ECART_M):
        oter[c].append(i)
        pieds_otes.ajouter(x, y)
        compte["ôtés " + nom] += 1
    else:
        gardes.ajouter(x, y)
        compte["gardés " + nom] += 1
        if nom == RUE:
            rue.append((c, i, t))

palmiers = []
if not deja:
    maillages = ["/Game/VilleNeuve/Nature/SM_NAT_Palmier_A", "/Game/VilleNeuve/Nature/SM_NAT_Palmier_B"]
    hauteurs = []
    for chemin in maillages:
        b = u.load_asset(chemin).get_bounding_box()
        hauteurs.append(b.max.z - b.min.z)
    poses = {0: [], 1: []}
    for n, (c, i, t) in enumerate(sorted(rue, key=lambda k: (k[2].translation.x, k[2].translation.y))):
        if n % PALMIER_SUR != 1:
            continue
        k = (n // PALMIER_SUR) % 2
        e = HAUTEUR_PALMIER_CM / hauteurs[k] * (0.92 + 0.04 * (n % 5))
        p = t.translation
        poses[k].append([p.x, p.y, p.z, (n * 67) % 360, e, e, e])
        oter[c].append(i)
        palmiers.append(n)
    genres = {"palmier_%s" % "AB"[k]: dict(maillage=maillages[k], collision=True, ombre=True, fin=60000, poses=poses[k])
              for k in (0, 1)}
    instances.appliquer(u, PALMIERS, genres)

modifies = set()
for c, ids in oter.items():
    a = c.get_owner()
    a.modify()
    c.modify()
    c.remove_instances(sorted(ids, reverse=True))
    modifies.add(a.get_actor_label())

# les pieds des arbres ôtés (un palmier garde le sien)
pieds = 0
for a in acteurs.values():
    for c in a.get_components_by_class(u.InstancedStaticMeshComponent):
        if not (c.static_mesh and c.static_mesh.get_name() == "SM_OBJ_Fosse_Arbre"):
            continue
        ids = []
        for i in range(c.get_instance_count()):
            t = c.get_instance_transform(i, True)
            if pieds_otes.voisin(t.translation.x / 100, t.translation.y / 100, 1.2):
                ids.append(i)
        if ids:
            a.modify()
            c.modify()
            c.remove_instances(sorted(ids, reverse=True))
            pieds += len(ids)

# des palmiers le long des avenues du secteur, comme sur l'image de la rue : un platane sur deux (une seule fois)
SECTEUR = "VN_Halles_Palmiers"
secteur = 0
if SECTEUR not in acteurs:
    import plan as P                                                    # noqa: E402
    pl = P.Plan()
    pl.analyser()
    quartiers = [q["poly"] for q in pl.quartiers if q["Name"] in ("HALLES", "SQUARE_4")]
    axes = [(a, b, t.type.chaussee / 2) for t in pl.troncons
            if t.type.chaussee >= 18 and any(P.dans_polygone(p[:2], q) for p in t.points for q in quartiers)
            for a, b in zip(t.points, t.points[1:])]
    bord = []
    for nom, a in acteurs.items():
        if nom in (PALMIERS, "VN_Place_Halles_Vegetation") or "_loin" in nom or "Foret" in nom:
            continue
        for c in a.get_components_by_class(u.InstancedStaticMeshComponent):
            if not (c.static_mesh and c.static_mesh.get_name().startswith("SM_NAT_Platane")):
                continue
            for i in range(c.get_instance_count()):
                t = c.get_instance_transform(i, True)
                p = (t.translation.x / 100, t.translation.y / 100)
                if any(P.dans_polygone(p, q) for q in quartiers) and any(P.distance_segment(p, a0, b0)[0] < demi + 6 for a0, b0, demi in axes):
                    bord.append((round(p[1] / 3), p[0], c, i, t))
    chemin = "/Game/VilleNeuve/Nature/SM_NAT_Palmier_A"
    b = u.load_asset(chemin).get_bounding_box()
    poses, ids = [], collections.defaultdict(list)
    for n, (_, _, c, i, t) in enumerate(sorted(bord, key=lambda k: (k[0], k[1]))):
        if n % 2:
            continue
        e = HAUTEUR_PALMIER_CM / (b.max.z - b.min.z) * (0.95 + 0.03 * (n % 4))
        poses.append([t.translation.x, t.translation.y, t.translation.z, (n * 67) % 360, e, e, e])
        ids[c].append(i)
    if poses:
        instances.appliquer(u, SECTEUR, {"palmier": dict(maillage=chemin, collision=True, ombre=True, fin=60000, poses=poses)})
        for c, liste in ids.items():
            c.get_owner().modify()
            c.modify()
            c.remove_instances(sorted(liste, reverse=True))
    secteur = len(poses)
compte["palmiers du secteur"] = secteur

u.get_editor_subsystem(u.LevelEditorSubsystem).save_current_level()
u.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
bilan = dict(sorted(compte.items()), palmiers=len(palmiers), pieds_otes=pieds, en_ville=len(candidats))
(RACINE / "Saved" / "Claude" / "DA2").mkdir(parents=True, exist_ok=True)
(RACINE / "Saved" / "Claude" / "DA2" / "arbres.json").write_text(json.dumps(bilan, ensure_ascii=False, indent=1), encoding="utf-8")
u.log_warning("ARBRES " + json.dumps(bilan, ensure_ascii=False))
