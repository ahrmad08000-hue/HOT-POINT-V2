"""PNJ civils, étape 3 de la méthode (TASKS/TM2-methode-civils.md) : nettoyer un civil sorti de TRELLIS.2 et le préparer pour le
transfert des poids de peau dans Unreal (Tools/pnj/poids_unreal.py). Blender sans fenêtre, scripts des fichiers coupés :

  blender -b --factory-startup --disable-autoexec --python Tools/pnj/nettoyer.py -- <civil.glb> <dossier de sortie> [faces]

Dans l'ordre de la méthode :
  0. contrôle de la sortie de TRELLIS.2 (vérification 1) : sommets hors de la boîte [-0,5 ; 0,5]^3, arêtes longues ;
  1. mise en place sur le mannequin d'Unreal (Saved/Claude/PNJ/mannequin/SKM_Manny_Simple.fbx) : même hauteur (1,805 m), pieds au sol,
     centré sur les hanches et les jambes, tourné vers -Y comme lui (donc comme SK_Mannequin une fois dans Unreal) ;
  1 bis. soudure des points dédoublés le long des coutures de texture (laissés par l'import glTF) ;
  2. morceaux flottants retirés s'ils sont petits (diagonale < 3 cm) : pas seulement le plus gros morceau, pour garder lunettes et
     boucles d'oreilles ;
  3. coque intérieure retirée : une face qu'aucun rayon venu de l'extérieur (162 directions) ne touche en premier est dedans ;
  4. petits trous bouchés (jusqu'à 12 côtés) ;
  5. allègement à <faces> (30 000 par défaut, collapse : les coordonnées de texture suivent), faces plates retirées ;
  5 bis. calage des bras sur ceux du mannequin (même A-pose : coude, épaule, longueur), voir caler_bras ;
  6. matière opaque (la transparence de TRELLIS.2 n'a pas lieu d'être sur un personnage) ;
écrit <sortie>/SM_Civil.fbx (maillage seul), <sortie>/T_Civil_couleur.png (texture), <sortie>/nettoyage.json (chiffres de chaque
étape) et les aperçus (face, côté, gris et texturé).
"""
import json
import math
import os
import sys

import bmesh
import bpy
import numpy as np
from mathutils import Matrix, Quaternion, Vector
from mathutils.bvhtree import BVHTree
from mathutils.kdtree import KDTree

ARGS = sys.argv[sys.argv.index("--") + 1:]
GLB, SORTIE = os.path.abspath(ARGS[0]), os.path.abspath(ARGS[1])
FACES = int(ARGS[2]) if len(ARGS) > 2 else 30000
RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
MANNEQUIN = os.path.join(RACINE, "Saved", "Claude", "PNJ", "mannequin", "SKM_Manny_Simple.fbx")
MORCEAU_MIN_M = 0.03
RAYON_BRAS = 0.13          # m : cylindre autour de la chaîne posée du bras (bras du civil seul)
ECART_BRAS_MAX_CM = 4.0    # au-delà, le calage des bras est raté : refus
os.makedirs(SORTIE, exist_ok=True)
bilan = {"glb": GLB}


def sommets_monde(ob):
    co = np.zeros(len(ob.data.vertices) * 3)
    ob.data.vertices.foreach_get("co", co)
    co = co.reshape(-1, 3)
    m = np.array(ob.matrix_world)
    return co @ m[:3, :3].T + m[:3, 3]


def selection(objets):
    bpy.ops.object.select_all(action="DESELECT")
    for o in objets:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objets[0]


bpy.ops.wm.read_factory_settings(use_empty=True)

# 0. le civil tel que TRELLIS.2 l'a rendu (repère du GLB : boîte [-0,5 ; 0,5])
bpy.ops.import_scene.gltf(filepath=GLB)
maillages = [o for o in bpy.data.objects if o.type == "MESH"]
selection(maillages)
if len(maillages) > 1:
    bpy.ops.object.join()
civil = bpy.context.view_layer.objects.active
for o in list(bpy.data.objects):
    if o != civil:
        bpy.data.objects.remove(o, do_unlink=True)
civil.parent = None
selection([civil])
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
v = sommets_monde(civil)
e = np.zeros(len(civil.data.edges) * 2, dtype=np.int64)
civil.data.edges.foreach_get("vertices", e)
e = e.reshape(-1, 2)
longueurs = np.linalg.norm(v[e[:, 0]] - v[e[:, 1]], axis=1)
bilan["controle_trellis"] = {"sommets": len(v), "faces": len(civil.data.polygons),
                             "hors_boite": int((np.abs(v) > 0.51).any(1).sum()),
                             "aretes_sup_0_1": int((longueurs > 0.1).sum()), "arete_max": round(float(longueurs.max()), 4)}
if bilan["controle_trellis"]["hors_boite"] or bilan["controle_trellis"]["aretes_sup_0_1"]:
    bilan["refus"] = "sortie de TRELLIS.2 abîmée (rideaux) : refaire avec une autre graine"
    json.dump(bilan, open(os.path.join(SORTIE, "nettoyage.json"), "w", encoding="utf-8"), indent=1, ensure_ascii=False)
    raise SystemExit("PNJ NETTOYAGE REFUSE : " + json.dumps(bilan["controle_trellis"]))

# 1. mise en place sur le mannequin d'Unreal
avant = set(bpy.data.objects)
bpy.ops.import_scene.fbx(filepath=MANNEQUIN)
peau = next(o for o in set(bpy.data.objects) - avant if o.type == "MESH")
pm = sommets_monde(peau)
h_m = pm[:, 2].max() - pm[:, 2].min()


def centre_bas(p):
    z0, h = p[:, 2].min(), p[:, 2].max() - p[:, 2].min()
    b = p[(p[:, 2] > z0 + 0.25 * h) & (p[:, 2] < z0 + 0.55 * h)]
    return (b[:, 0].min() + b[:, 0].max()) / 2, (b[:, 1].min() + b[:, 1].max()) / 2


s = h_m / (v[:, 2].max() - v[:, 2].min())
cx, cy = centre_bas(v)
mx, my = centre_bas(pm)
civil.data.transform(Matrix.Translation((mx, my, pm[:, 2].min())) @ Matrix.Scale(s, 4) @
                     Matrix.Translation((-cx, -cy, -v[:, 2].min())))
for o in set(bpy.data.objects) - avant:
    bpy.data.objects.remove(o, do_unlink=True)
bilan["echelle"] = round(s, 4)

# 2 à 4 : morceaux flottants, coque intérieure, petits trous
bm = bmesh.new()
bm.from_mesh(civil.data)
# 1 bis. soudure : l'import glTF de Blender garde les points dédoublés le long des coutures de texture (civil n°1 : 7 625 morceaux
# avant, 20 après). Sans elle, l'étape 2 enlevait de vraies parties et le transfert Inpaint d'Unreal échoue (un morceau sans point
# apparié rend son système singulier : TransferBoneWeights.cpp, SolveWithFixedConstraints). Les coordonnées de texture restent
# portées par les coins des faces : les coutures de la texture sont gardées.
avant_soudure = len(bm.verts)
bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5)
bmesh.ops.dissolve_degenerate(bm, dist=1e-6, edges=bm.edges)
bilan["points_soudes"] = avant_soudure - len(bm.verts)
bm.faces.ensure_lookup_table()
restants = set(bm.faces)
morceaux = []
while restants:
    graine = restants.pop()
    pile, morceau = [graine], {graine}
    while pile:
        f = pile.pop()
        for ed in f.edges:
            for g in ed.link_faces:
                if g not in morceau:
                    morceau.add(g)
                    pile.append(g)
    restants -= morceau
    morceaux.append(morceau)
retires = 0
for morceau in morceaux:
    pts = np.array([vv.co[:] for f in morceau for vv in f.verts])
    if np.linalg.norm(pts.max(0) - pts.min(0)) < MORCEAU_MIN_M:
        bmesh.ops.delete(bm, geom=list(morceau), context="FACES")
        retires += 1
bilan["morceaux"] = len(morceaux)
bilan["morceaux_retires"] = retires

bm.faces.ensure_lookup_table()
arbre = BVHTree.FromBMesh(bm)
dirs = [Vector(d).normalized() for d in
        np.array([(math.cos(a) * math.sin(b), math.sin(a) * math.sin(b), math.cos(b))
                  for b in np.linspace(0.08, math.pi - 0.08, 9) for a in np.linspace(0, 2 * math.pi, 18, endpoint=False)])]
vues = set()
for f in bm.faces:
    c = f.calc_center_median()
    for d in dirs:
        loc, nrm, idx, dist = arbre.ray_cast(c + d * 3.0, -d, 3.5)
        if idx == f.index:
            vues.add(f.index)
            break
dedans = [f for f in bm.faces if f.index not in vues]
bilan["faces_interieures_retirees"] = len(dedans)
bmesh.ops.delete(bm, geom=dedans, context="FACES")
bords = [ed for ed in bm.edges if ed.is_boundary]
avant_trous = len(bm.faces)
bmesh.ops.holes_fill(bm, edges=bords, sides=12)
bilan["faces_ajoutees_trous"] = len(bm.faces) - avant_trous
bm.to_mesh(civil.data)
bm.free()

# 5. allègement
dec = civil.modifiers.new("Allegement", "DECIMATE")
dec.ratio = min(1.0, FACES / max(1, len(civil.data.polygons)))
selection([civil])
bpy.ops.object.modifier_apply(modifier=dec.name)
bm = bmesh.new()
bm.from_mesh(civil.data)
bmesh.ops.dissolve_degenerate(bm, dist=1e-6, edges=bm.edges)
bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context="VERTS")
bm.verts.ensure_lookup_table()
bm.to_mesh(civil.data)
bm.free()
bilan["faces_finales"] = len(civil.data.polygons)


# 5 bis. calage des bras sur le mannequin (la méthode demande « même A-pose que SKM_Manny ») : TRELLIS.2 rend des bras droits, plus
# longs et plus levés que ceux du mannequin (civil n°1 : mains 15 cm plus loin ; le mannequin a le coude plié vers l'avant).
# Méthode des scans 3D (« canonicalisation » : ARCH 2020, SCANimate 2021, avec le corps SMPL ; ici le corps est le mannequin) :
#   a. on pose la chaîne du bras du mannequin sur celle du civil (bras autour de l'épaule, avant-bras et main autour du coude, une
#      échelle pour le bras entier), ajustée par plus proches points dans les deux sens (ICP articulé), torsions retirées ;
#   b. chaque point du civil prend les poids bras / avant-bras du point le plus proche du mannequin ainsi posé (lissés) ;
#   c. la peau inverse (inverse de la matrice mélangée) ramène le civil dans la pose de repos et aux longueurs du mannequin.
# Le tronc, la tête et les jambes ne bougent pas. Les os et la pose de SK_Mannequin ne changent pas (méthode, étape 4).
def _umeyama(X, Y, echelle):
    """Rotation R (et échelle s) qui minimisent |s R X - Y|² autour de l'origine (Umeyama 1991)."""
    U, S, Vt = np.linalg.svd(Y.T @ X / len(X))
    D = np.diag([1.0, 1.0, np.sign(np.linalg.det(U @ Vt))])
    R = U @ D @ Vt
    s = float(np.trace(np.diag(S) @ D) / ((X ** 2).sum() / len(X))) if echelle else 1.0
    return R, s


def _sans_torsion(R, axe):
    """Retire de R la rotation autour de `axe` (repère de repos) : un cylindre ne la tient pas."""
    q = Matrix(R.tolist()).to_quaternion()
    vt = Vector((q.x, q.y, q.z)).dot(axe) * axe
    return np.array((q @ Quaternion((q.w, vt.x, vt.y, vt.z)).normalized().inverted()).to_matrix())


def _arbre(points):
    a = KDTree(len(points))
    for i, c in enumerate(points):
        a.insert(c, i)
    a.balance()
    return a


def caler_bras(civil):
    avant_m = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=MANNEQUIN)
    neufs = set(bpy.data.objects) - avant_m
    peau = next(o for o in neufs if o.type == "MESH")
    squelette = next(o for o in neufs if o.type == "ARMATURE")
    mp = sommets_monde(peau)
    noms = {g.index: g.name for g in peau.vertex_groups}
    poids = {}
    total = np.zeros(len(mp))
    for v in peau.data.vertices:
        for g in v.groups:
            poids.setdefault(noms[g.group], np.zeros(len(mp)))[v.index] = g.weight
            total[v.index] += g.weight
    total[total <= 0] = 1.0
    cv = sommets_monde(civil)
    e = np.zeros(len(civil.data.edges) * 2, dtype=np.int64)
    civil.data.edges.foreach_get("vertices", e)
    e = e.reshape(-1, 2)

    def tete(nom):
        return np.array(squelette.matrix_world @ squelette.data.bones[nom].head_local)

    arbre_m = _arbre(mp)
    d_avant = np.array([arbre_m.find(c)[2] for c in cv])
    res = {"distance_avant_cm": {"mediane": round(float(np.median(d_avant)) * 100, 2),
                                 "p90": round(float(np.percentile(d_avant, 90)) * 100, 2),
                                 "max": round(float(d_avant.max()) * 100, 2)}}

    cotes = {}
    for cote, signe in (("l", 1.0), ("r", -1.0)):
        b_bras, b_avant = squelette.data.bones["upperarm_" + cote], squelette.data.bones["lowerarm_" + cote]
        sous_avant = {b_avant.name} | {b.name for b in b_avant.children_recursive}
        sous_bras = ({b_bras.name} | {b.name for b in b_bras.children_recursive}) - sous_avant
        w_b = sum((poids[n] for n in sous_bras if n in poids), np.zeros(len(mp))) / total
        w_a = sum((poids[n] for n in sous_avant if n in poids), np.zeros(len(mp))) / total
        c = {"signe": signe, "w_b": w_b, "w_a": w_a, "epaule": tete(b_bras.name), "coude": tete(b_avant.name),
             "poignet": tete("hand_" + cote), "R2": np.eye(3)}
        bras = mp[(w_b + w_a) > 0.5]
        f_m = bras[np.argmax(np.linalg.norm(bras - c["epaule"], axis=1))]
        zone = cv[(cv[:, 0] * signe > abs(c["epaule"][0]) + 0.08) & (cv[:, 2] > 0.6)]
        # main du civil : le point le plus écarté sur le côté (A-pose) ; « le plus loin de l'épaule » prenait le haut de la cuisse
        # d'un civil costaud (civil n°8, 06/11)
        f_c = zone[np.argmax(zone[:, 0] * signe)]
        c["axe_b"] = Vector(c["coude"] - c["epaule"]).normalized()
        c["axe_a"] = Vector(c["poignet"] - c["coude"]).normalized()
        c["bout"] = f_m
        # départ : chaîne du mannequin redressée (coude tendu, comme les bras des images en A-pose), puis tournée vers le bout des
        # doigts du civil ; sans ce départ, le bras d'un civil costaud partait dans son ventre (civil n°8, 06/11)
        c["R2"] = np.array(c["axe_a"].rotation_difference(c["axe_b"]).to_matrix())
        droit = c["coude"] + (f_m - c["coude"]) @ c["R2"].T
        c["R1"] = np.array(Vector(droit - c["epaule"]).rotation_difference(Vector(f_c - c["epaule"])).to_matrix())
        c["s"] = float(np.linalg.norm(f_c - c["epaule"]) / np.linalg.norm(droit - c["epaule"]))
        c["zone"] = cv[(cv[:, 0] * signe > 0.05) & (cv[:, 2] > 0.6)]
        c["depart"] = (c["R1"].copy(), c["R2"].copy(), c["s"])
        c["icp"] = "ajuste"
        cotes[cote] = c

    def transfos(c):
        """Matrices 4x4 (repos -> posé) du bras et de l'avant-bras."""
        Tb = np.eye(4)
        Tb[:3, :3] = c["s"] * c["R1"]
        Tb[:3, 3] = c["epaule"] - Tb[:3, :3] @ c["epaule"]
        Ta = np.eye(4)
        Ta[:3, :3] = c["s"] * c["R1"] @ c["R2"]
        Ta[:3, 3] = (Tb[:3, :3] @ c["coude"] + Tb[:3, 3]) - Ta[:3, :3] @ c["coude"]
        return Tb, Ta

    def chaine(c):
        """Épaule, coude, poignet et bout des doigts du mannequin dans la pose courante."""
        Tb, Ta = transfos(c)
        return [c["epaule"], Tb[:3, :3] @ c["coude"] + Tb[:3, 3], Ta[:3, :3] @ c["poignet"] + Ta[:3, 3],
                Ta[:3, :3] @ c["bout"] + Ta[:3, 3]]

    def distance_chaine(c, points):
        s = chaine(c)
        d = np.full(len(points), np.inf)
        for a0, a1 in zip(s[:-1], s[1:]):
            u = a1 - a0
            tt = np.clip(((points - a0) @ u) / max(float(u @ u), 1e-9), 0.0, 1.0)
            d = np.minimum(d, np.linalg.norm(points - (a0 + tt[:, None] * u), axis=1))
        return d

    def dans_le_bras(c, points, rayon):
        """Points à moins de `rayon` de la chaîne posée du bras, au-delà de 10 cm de l'épaule : le bras du civil, sans le flanc ni
        le ventre (un civil costaud a le ventre près de l'avant-bras)."""
        return (distance_chaine(c, points) < rayon) & (np.linalg.norm(points - c["epaule"], axis=1) > 0.10)

    def pose():
        """Peau linéaire du mannequin avec les poses courantes des deux bras."""
        sortie = mp.copy()
        for c in cotes.values():
            for T, w in zip(transfos(c), (c["w_b"], c["w_a"])):
                sortie += w[:, None] * ((mp @ T[:3, :3].T + T[:3, 3]) - mp)
        return sortie

    for it in range(30):
        seuil = max(0.06, 0.20 - it * 0.01)
        posees = pose()
        arbre_p = _arbre(posees)
        for cote, c in cotes.items():
            if c["icp"] != "ajuste":
                continue
            bras = np.where((c["w_b"] + c["w_a"]) > 0.5)[0]
            loin = np.linalg.norm(c["zone"] - c["epaule"], axis=1) > 0.25     # le flanc d'un civil costaud touche le haut du bras
            bras_civil = c["zone"][dans_le_bras(c, c["zone"], RAYON_BRAS) & loin]
            arbre_z = _arbre(bras_civil)
            paires = []
            for y in bras_civil:
                x, k, d = arbre_p.find(y)
                if d < seuil and c["w_b"][k] + c["w_a"][k] > 0.5:
                    paires.append((k, y))
            for k in bras:
                y, j, d = arbre_z.find(posees[k])
                if d < seuil:
                    paires.append((k, np.array(y)))
            K = np.array([k for k, _ in paires])
            Y = np.array([y for _, y in paires])
            avant = c["w_a"][K] > c["w_b"][K]
            # bras entier rigide (l'avant-bras gardé à sa rotation courante) : rotation autour de l'épaule et échelle
            X = mp[K].copy()
            X[avant] = c["coude"] + (X[avant] - c["coude"]) @ c["R2"].T
            R1, s = _umeyama(X - c["epaule"], Y - c["epaule"], True)
            c["R1"], c["s"] = _sans_torsion(R1, c["axe_b"]), s
            # avant-bras et main : rotation autour du coude, dans le repère du bras
            coude_pose = c["epaule"] + c["s"] * c["R1"] @ (c["coude"] - c["epaule"])
            Xa = mp[K[avant]] - c["coude"]
            Ya = ((Y[avant] - coude_pose) @ c["R1"]) / c["s"]
            if len(Xa) > 20:
                R2, _ = _umeyama(Xa, Ya, False)
                c["R2"] = _sans_torsion(R2, c["axe_a"])
            c["paires"] = len(paires)
            # garde-fou : l'ajustement ne doit qu'affiner le départ (bras tendu vers le bout des doigts) ; s'il s'en éloigne de plus
            # de 15°, il est parti dans le corps (civil n°8, costaud) : on revient au départ
            if _angle(c["depart"][0].T @ c["R1"]) > 15.0 or _angle(c["depart"][1].T @ c["R2"]) > 15.0:
                c["R1"], c["R2"], c["s"] = c["depart"]
                c["icp"] = "abandonne_depart_garde"

    posees = pose()
    arbre_p = _arbre(posees)
    trouves = [arbre_p.find(y) for y in cv]
    proche = np.array([t[1] for t in trouves])
    ecart = np.array([t[2] for t in trouves])
    A = np.tile(np.eye(4), (len(cv), 1, 1))
    for cote, c in cotes.items():
        # poids du bras gardés seulement dans le bras du civil et autour de l'épaule : le tronc ne bouge pas
        # masque progressif (pas de « tout ou rien » : une cassure nette entre points déplacés et immobiles retourne des triangles,
        # et le calcul Inpaint d'Unreal échoue ; série du 06/11) : 1 dans le bras (13 cm de la chaîne) et près de l'épaule (15 cm),
        # 0 au-delà de 25 cm ; nul sous 0,45 m (jambes), plein au-dessus de 0,65 m
        dans = np.clip((RAYON_BRAS + 0.12 - distance_chaine(c, cv)) / 0.12, 0.0, 1.0)
        epaule = np.clip((0.25 - np.linalg.norm(cv - c["epaule"], axis=1)) / 0.10, 0.0, 1.0)
        masque = np.maximum(dans, epaule) * np.clip((cv[:, 2] - 0.45) / 0.20, 0.0, 1.0)
        for T, w in zip(transfos(c), (c["w_b"], c["w_a"])):
            a = w[proche] * masque
            for _ in range(10):
                somme, nb = a.copy(), np.ones(len(a))
                np.add.at(somme, e[:, 0], a[e[:, 1]])
                np.add.at(somme, e[:, 1], a[e[:, 0]])
                np.add.at(nb, e[:, 0], 1)
                np.add.at(nb, e[:, 1], 1)
                a = somme / nb
            A += a[:, None, None] * (T - np.eye(4))[None]
        zone = dans_le_bras(c, cv, RAYON_BRAS) & (cv[:, 2] > 0.6)
        res[cote] = {"bras_deg": _angle(c["R1"]), "avant_bras_deg": _angle(c["R2"]), "echelle": round(c["s"], 4),
                     "ecart_mediane_cm": round(float(np.median(ecart[zone])) * 100, 2), "paires": c.get("paires", 0),
                     "points_du_bras": int(zone.sum()), "ajustement": c["icp"]}
        if res[cote]["ecart_mediane_cm"] > ECART_BRAS_MAX_CM or res[cote]["points_du_bras"] < 300:
            for o in neufs:
                bpy.data.objects.remove(o, do_unlink=True)
            bilan["calage_bras"] = res
            bilan["refus"] = f"calage du bras {cote} raté : le civil n'est pas écrit (à regarder avant de le refaire)"
            json.dump(bilan, open(os.path.join(SORTIE, "nettoyage.json"), "w", encoding="utf-8"), indent=1, ensure_ascii=False)
            raise SystemExit("PNJ NETTOYAGE REFUSE : " + json.dumps(res[cote]))
    homog = np.concatenate([cv, np.ones((len(cv), 1))], axis=1)
    repos = np.linalg.solve(A, homog[:, :, None])[:, :3, 0]
    tri = np.array([p.vertices[:3] for p in civil.data.polygons])
    n0 = np.cross(cv[tri[:, 1]] - cv[tri[:, 0]], cv[tri[:, 2]] - cv[tri[:, 0]])
    n1 = np.cross(repos[tri[:, 1]] - repos[tri[:, 0]], repos[tri[:, 2]] - repos[tri[:, 0]])
    res["triangles_retournes"] = int(((n0 * n1).sum(1) < 0).sum())
    if os.environ.get("PNJ_DEBUG_CALAGE"):
        np.savez(os.environ["PNJ_DEBUG_CALAGE"], cv=cv, repos=repos, A=A,
                 **{f"chaine_{k}": np.array(chaine(c)) for k, c in cotes.items()})
    civil.data.vertices.foreach_set("co", repos.ravel())
    civil.data.update()
    d_apres = np.array([arbre_m.find(c)[2] for c in repos])
    res["distance_apres_cm"] = {"mediane": round(float(np.median(d_apres)) * 100, 2),
                                "p90": round(float(np.percentile(d_apres, 90)) * 100, 2),
                                "max": round(float(d_apres.max()) * 100, 2)}
    res["deplacement_max_cm"] = round(float(np.linalg.norm(repos - cv, axis=1).max()) * 100, 1)
    for o in neufs:
        bpy.data.objects.remove(o, do_unlink=True)
    return res


def _angle(R):
    return round(math.degrees(Matrix(R.tolist()).to_quaternion().angle), 1)


bilan["calage_bras"] = caler_bras(civil)


# 5 ter. morceaux sans appui : le transfert Inpaint d'Unreal échoue si un seul morceau n'a aucun point apparié au mannequin (son
# système est alors singulier : TransferBoneWeights.cpp, SolveWithFixedConstraints). Critère d'Epic (même fichier, lignes 655-700 ;
# rayon fixé dans MeshBoneWeightFunctions.cpp:738) : point le plus proche de la peau du mannequin à moins de 0,05 x la diagonale du
# civil, normales à moins de 30° (ou retournées, couches superposées). On le reprend avec une marge (0,8 x le rayon, 25°, 3 points) ;
# un morceau qui ne le passe pas est retiré, comme les débris de moins de 3 cm laissés par la coque intérieure et l'allègement.
def morceaux_sans_appui(civil):
    avant_m = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=MANNEQUIN)
    neufs = set(bpy.data.objects) - avant_m
    peau = next(o for o in neufs if o.type == "MESH")
    mp = sommets_monde(peau)
    arbre = BVHTree.FromPolygons([Vector(x) for x in mp], [list(f.vertices) for f in peau.data.polygons])
    for o in neufs:
        bpy.data.objects.remove(o, do_unlink=True)
    bm = bmesh.new()
    bm.from_mesh(civil.data)
    bm.normal_update()
    bm.verts.ensure_lookup_table()
    cv = np.array([v.co[:] for v in bm.verts])
    rayon = 0.8 * 0.05 * float(np.linalg.norm(cv.max(0) - cv.min(0)))
    cos_max = math.cos(math.radians(25.0))
    vus, morceaux = set(), []
    for v in bm.verts:
        if v in vus:
            continue
        pile, m = [v], [v]
        vus.add(v)
        while pile:
            x = pile.pop()
            for ed in x.link_edges:
                y = ed.other_vert(x)
                if y not in vus:
                    vus.add(y)
                    pile.append(y)
                    m.append(y)
        morceaux.append(m)
    morceaux.sort(key=len, reverse=True)
    retires = {"debris": 0, "sans_appui": 0}
    a_retirer, gardes = [], []
    for k, m in enumerate(morceaux):
        pts = np.array([x.co[:] for x in m])
        taille = float(np.linalg.norm(pts.max(0) - pts.min(0)))
        if k == 0:
            gardes.append(round(taille, 3))
            continue
        if taille < MORCEAU_MIN_M:
            a_retirer += m
            retires["debris"] += 1
            continue
        appuis = 0
        for x in m:
            loc, nrm, idx, d = arbre.find_nearest(x.co)
            if loc is not None and d <= rayon and abs(x.normal.dot(nrm)) >= cos_max:
                appuis += 1
                if appuis >= 3:
                    break
        if appuis < 3:
            a_retirer += m
            retires["sans_appui"] += 1
        else:
            gardes.append(round(taille, 3))
    bmesh.ops.delete(bm, geom=a_retirer, context="VERTS")
    bm.to_mesh(civil.data)
    bm.free()
    return {"retires": retires, "gardes_m": gardes, "faces": len(civil.data.polygons)}


bilan["morceaux_finaux"] = morceaux_sans_appui(civil)
selection([civil])

# 6. matière opaque
for slot in civil.material_slots:
    m = slot.material
    if m and m.use_nodes:
        for n in m.node_tree.nodes:
            if n.type == "BSDF_PRINCIPLED":
                for lien in list(n.inputs["Alpha"].links):
                    m.node_tree.links.remove(lien)
                n.inputs["Alpha"].default_value = 1.0
        m.surface_render_method = "DITHERED"
civil.name = civil.data.name = "SM_Civil"
v2 = sommets_monde(civil)
bilan["dimensions_m"] = (v2.max(0) - v2.min(0)).round(3).tolist()


# texture de couleur à part (l'import d'Unreal ne relit pas l'image incluse dans le FBX : « charge utile » refusée) ; la matière du
# civil est faite dans Unreal (Tools/pnj/poids_unreal.py) avec cette image
def image_couleur():
    for slot in civil.material_slots:
        nodes = slot.material.node_tree.nodes if slot.material and slot.material.use_nodes else []
        for n in nodes:
            if n.type == "BSDF_PRINCIPLED":
                for lien in n.inputs["Base Color"].links:
                    if lien.from_node.type == "TEX_IMAGE":
                        return lien.from_node.image
    images = [i for i in bpy.data.images if i.size[0] > 0]
    return max(images, key=lambda i: i.size[0] * i.size[1]) if images else None


img = image_couleur()
if img is not None:
    img.file_format = "PNG"
    img.save(filepath=os.path.join(SORTIE, "T_Civil_couleur.png"))
    bilan["texture"] = {"fichier": "T_Civil_couleur.png", "taille": list(img.size)}
bpy.ops.export_scene.fbx(filepath=os.path.join(SORTIE, "SM_Civil.fbx"), use_selection=True, object_types={"MESH"},
                         mesh_smooth_type="FACE", path_mode="STRIP", embed_textures=False, bake_anim=False)
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(SORTIE, "civil_nettoye.blend"))

# aperçu : face et côté, en gris puis texturé
sc = bpy.context.scene
cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
sc.collection.objects.link(cam)
sc.camera = cam
cam.data.type = "ORTHO"
cam.data.ortho_scale = 2.1
sc.render.resolution_x, sc.render.resolution_y = 400, 640
images = []
for moteur in ("BLENDER_WORKBENCH", "BLENDER_EEVEE"):
    sc.render.engine = moteur
    if moteur == "BLENDER_WORKBENCH":
        sc.display.shading.light = "STUDIO"
        sc.display.shading.color_type = "SINGLE"
    else:
        sc.world = bpy.data.worlds.new("fond")
        sc.world.color = (0.75, 0.78, 0.82)
        soleil = bpy.data.objects.new("soleil", bpy.data.lights.new("soleil", "SUN"))
        soleil.data.energy = 3.0
        soleil.rotation_euler = (0.8, 0.2, 0.6)
        sc.collection.objects.link(soleil)
    for vue, pos, rot in (("face", (0, -4, 0.9), (math.radians(90), 0, 0)), ("cote", (4, 0, 0.9), (math.radians(90), 0, math.radians(90)))):
        cam.location, cam.rotation_euler = pos, rot
        chemin = os.path.join(SORTIE, f"apercu_{moteur[8:].lower()}_{vue}.png")
        sc.render.filepath = chemin
        bpy.ops.render.render(write_still=True)
        images.append(chemin)
bilan["apercus"] = images
json.dump(bilan, open(os.path.join(SORTIE, "nettoyage.json"), "w", encoding="utf-8"), indent=1, ensure_ascii=False)
print("PNJ NETTOYAGE", json.dumps({k: bilan[k] for k in bilan if k not in ("apercus", "glb")}, ensure_ascii=False))
