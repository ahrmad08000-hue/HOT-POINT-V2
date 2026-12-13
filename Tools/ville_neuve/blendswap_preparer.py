"""Prépare des modèles BlendSwap pour la maquette de la Ville neuve (fiche TASKS/TM3-ville-neuve.md, session carte).

Pour chaque modèle téléchargé (Saved/Claude/TM3/blendswap/<id>_<nom>/...) :
  1. ouvre le .blend SANS lancer ses scripts (les fichiers viennent d'Internet : Blender doit être lancé avec
     --disable-autoexec, et chaque ouverture passe en plus use_scripts=False) ;
  2. garde les pièces utiles, applique tous leurs modificateurs (Geometry Nodes, subdivision, miroir, réseau,
     épaisseur, biseau), change les courbes en maillage et fond le tout en UN maillage, dans le repère du monde ;
  3. met à la taille réelle et oriente : avant vers +X, haut vers +Z, base à z = 0, centré en X et Y
     (lampadaire : le fût sur l'origine) ;
  4. allège (modificateur Decimate appliqué) vers le nombre de triangles visé ;
  5. ramène les matières à 6 au plus : chacune est un Principled BSDF avec une couleur fixe ou UNE image de couleur
     (2048 px au plus) ;
  6. écrit Data/VilleNeuve/Objets3D/bs_<nom>/objet.glb (textures dedans) et objet.json à côté (source, auteur,
     licence, triangles, dimensions en m, matières, axe avant, ce qui a été retiré) ;
  7. relit le GLB dans une scène vide et en fait un aperçu (vue de 3/4, sol gris à z = 0, boîte grise de 1,80 m
     pour l'échelle) : Saved/Claude/TM3/blendswap/apercus/<nom>.png, puis la planche apercus/planche.png.

Lancement (depuis la racine du projet, D:\\Hot Point\\HotPoint) :
    blender -b --factory-startup --disable-autoexec --python Tools/ville_neuve/blendswap_preparer.py -- [noms] [options]

  noms : lampadaire_fr immeuble_arcades immeuble_arcades_angle scooter climatiseur yacht barriere_vauban
         (aucun nom = tous)
  options : --sans-apercu          pas d'image (seulement GLB et JSON)
            --planche              refait seulement la planche avec les aperçus déjà là
            --controle <dossier>   vues de face (+X) et de dessus en plus, pour vérifier l'orientation
            --moteur WORKBENCH     aperçus sans Eevee (si la carte graphique manque de mémoire)

Licences : CC0 sauf le scooter et la barrière (CC BY 4.0) : citer l'auteur, voir le champ « attribution » de
objet.json. Aucun logo ni texte de marque n'est gardé (climatiseur : logos retirés ; scooter : écusson retiré).
"""
import json
import math
import os
import shutil
import sys
import tempfile

import bmesh
import bpy
import numpy as np
from mathutils import Matrix, Quaternion, Vector

ICI = os.path.dirname(os.path.abspath(__file__))
RACINE = os.path.dirname(os.path.dirname(ICI))
SOURCES = os.path.join(RACINE, "Saved", "Claude", "TM3", "blendswap")
SORTIE = os.path.join(RACINE, "Data", "VilleNeuve", "Objets3D")
APERCUS = os.path.join(SOURCES, "apercus")
TEXTURE_MAX = 2048
TEMP = tempfile.mkdtemp(prefix="bs_prepa_")          # images réduites avant l'export (jetables)


# ---------------------------------------------------------------------------------------------------------------
# Couleurs : écrites en hexadécimal (comme dans un logiciel de dessin), converties en valeurs « linéaires » de Blender
# ---------------------------------------------------------------------------------------------------------------
def lineaire(hexa):
    h = hexa.lstrip("#")
    c = [int(h[i:i + 2], 16) / 255 for i in (0, 2, 4)]
    return tuple(v / 12.92 if v <= 0.04045 else ((v + 0.055) / 1.055) ** 2.4 for v in c)


def vers_srgb(v):
    v = np.clip(v, 0, 1)
    return np.where(v <= 0.0031308, v * 12.92, 1.055 * np.power(v, 1 / 2.4) - 0.055)


# ---------------------------------------------------------------------------------------------------------------
# Les modèles. « correspondance » : matière d'origine -> matière gardée ; une clé « Objet|Matière » passe avant.
# rotation_z : degrés autour de Z qui mettent l'avant vers +X. taille : (axe, mètres) après rotation, ou None (déjà
# à la bonne taille). triangles : nombre visé. subsurf_max : niveau de subdivision au plus avant l'allègement.
# ---------------------------------------------------------------------------------------------------------------
MAT_IMMEUBLE = {
    "murs": dict(couleur="#E8D9BC", rugosite=0.85),
    "toit": dict(couleur="#D9C7A5", rugosite=0.9),
    "piliers": dict(couleur="#EFE6D2", rugosite=0.8),
    "vitres": dict(couleur="#2C3640", rugosite=0.12),
    "cadres": dict(couleur="#F2EFE8", rugosite=0.5),
}
COR_IMMEUBLE = {"Building": "murs", "Top": "toit", "Pillars": "piliers", "Windows": "vitres", "WindowFrames": "cadres"}


def couper_barriere(ob, info, cfg):
    """La barrière d'origine fait 8,3 m de long pour 2,5 m de haut (proportions d'un panneau de chantier, pas d'une
    barrière de foule). Au lieu de l'écraser, on enlève des barreaux au milieu : deux coupes verticales entre deux
    barreaux, on retire ce qui est entre, on recolle les deux moitiés (les lisses et le panneau se rejoignent bord à
    bord). Les barreaux gardent leur forme et leur écart ; les pattes de fixation du panneau ne sont pas touchées."""
    me = ob.data
    co = np.zeros(len(me.vertices) * 3)
    me.vertices.foreach_get("co", co)
    co = co.reshape(-1, 3)
    zmin, zmax = co[:, 2].min(), co[:, 2].max()
    h = zmax - zmin
    # les barreaux : arêtes qui traversent le plan z = 45 % de la hauteur (sous le panneau, rien d'autre ne le coupe)
    ar = np.zeros(len(me.edges) * 2, dtype=np.int64)
    me.edges.foreach_get("vertices", ar)
    a, b = co[ar[0::2]], co[ar[1::2]]
    zc = zmin + 0.45 * h
    coupe = (a[:, 2] - zc) * (b[:, 2] - zc) < 0
    t = (zc - a[coupe, 2]) / (b[coupe, 2] - a[coupe, 2])
    xs = np.sort(a[coupe, 0] + t * (b[coupe, 0] - a[coupe, 0]))
    groupes = np.split(xs, np.where(np.diff(xs) > 0.05)[0] + 1)
    barreaux = np.array([g.mean() for g in groupes])
    ecart = float(np.median(np.diff(barreaux)))
    # zone libre : entre les deux pattes de fixation du panneau (pièces « faste »)
    pattes = [b for n, b in info["boites"].items() if n.startswith("faste")]
    gauche = max(b[1][0] for b in pattes if b[0][0] < 0)
    droite = min(b[0][0] for b in pattes if b[1][0] > 0)
    longueur = co[:, 0].max() - co[:, 0].min()
    echelle = cfg["taille"][1] / h
    voulu = int(round((longueur - cfg["longueur_visee"] / echelle) / ecart))
    meilleur = None
    for n in range(voulu, 0, -1):
        for i in range(len(barreaux) - n + 1):
            c1, c2 = barreaux[i] - ecart / 2, barreaux[i + n - 1] + ecart / 2
            if c1 > gauche + 0.02 and c2 < droite - 0.02:
                if meilleur is None or abs(c1 + c2) < abs(sum(meilleur)):
                    meilleur = (c1, c2)
        if meilleur:
            break
    c1, c2 = meilleur
    bm = bmesh.new()
    bm.from_mesh(me)
    for c in (c1, c2):
        geom = bm.verts[:] + bm.edges[:] + bm.faces[:]
        bmesh.ops.bisect_plane(bm, geom=geom, dist=1e-6, plane_co=(c, 0, 0), plane_no=(1, 0, 0))
    eps = 1e-5
    dedans = [f for f in bm.faces if all(c1 - eps <= v.co.x <= c2 + eps for v in f.verts)]
    bmesh.ops.delete(bm, geom=dedans, context="FACES")
    seuls = [v for v in bm.verts if c1 + eps < v.co.x < c2 - eps]
    bmesh.ops.delete(bm, geom=seuls, context="VERTS")
    for v in bm.verts:
        if v.co.x >= c2 - eps:
            v.co.x -= (c2 - c1)
    couture = [v for v in bm.verts if abs(v.co.x - c1) < 1e-3]
    bmesh.ops.remove_doubles(bm, verts=couture, dist=2e-4)
    bm.to_mesh(me)
    bm.free()
    retires = int(round((c2 - c1) / ecart))
    info["notes"].append(f"barrière raccourcie : {retires} barreaux retirés au milieu ({(c2 - c1) * echelle:.2f} m), "
                         f"les deux moitiés recollées ; écart des barreaux gardé ({ecart * echelle:.3f} m)")


def rayures_panneau(ob, info, cfg):
    """Le panneau d'avertissement n'a pas de texte : des bandes diagonales orange et rouges (texture « Wave » de
    l'original). On les dessine dans une petite image et on la plaque sur la face avant du panneau."""
    me = ob.data
    noms = [m.name for m in me.materials]
    k = noms.index(f"{cfg['nom']}_panneau")
    faces = [p for p in me.polygons if p.material_index == k]
    vs = {i for p in faces for i in p.vertices}
    pts = np.array([me.vertices[i].co[:] for i in vs])
    ymin, ymax = pts[:, 1].min(), pts[:, 1].max()
    zmin, zmax = pts[:, 2].min(), pts[:, 2].max()
    lg, ht = ymax - ymin, zmax - zmin
    if "UVMap" not in me.uv_layers:
        me.uv_layers.new(name="UVMap")
    uv = me.uv_layers["UVMap"]
    for p in faces:
        for li in p.loop_indices:
            c = me.vertices[me.loops[li].vertex_index].co
            uv.data[li].uv = ((c.y - ymin) / lg, (c.z - zmin) / ht)
    # image : 64 px par 10 cm, bandes de 6 cm à 45°
    w, hpx = max(16, int(lg * 640)), max(8, int(ht * 640))
    yy, zz = np.meshgrid(np.linspace(0, lg, w), np.linspace(0, ht, hpx))
    bande = ((yy + zz) / 0.06).astype(int) % 2 == 0
    orange, rouge = np.array(lineaire("#D2861C")), np.array(lineaire("#B01E12"))
    rgb = np.where(bande[..., None], orange, rouge)
    pix = np.concatenate([vers_srgb(rgb), np.ones((hpx, w, 1))], axis=2)
    img = bpy.data.images.new(f"{cfg['nom']}_panneau", w, hpx)
    img.pixels[:] = pix.ravel()
    chemin = os.path.join(TEMP, f"{cfg['nom']}_panneau.png")
    img.filepath_raw = chemin
    img.file_format = "PNG"
    img.save()
    img = bpy.data.images.load(chemin)
    brancher_image(me.materials[k], img)
    info["notes"].append(f"panneau sans texte : bandes orange et rouges dessinées ({w} x {hpx} px)")


def anneaux_grille(me, info, cfg):
    """La grille du ventilateur (fils ronds très fins, 13 800 triangles) ne survit pas à l'allègement : on la refait
    avec ses propres mesures. Les anneaux sont repérés par la distance des sommets au centre de la grille, on en
    garde 5 régulièrement répartis, chacun refait en couronne plate de 32 segments tournée vers l'avant."""
    mi, ma, co = boite(me)
    ep = ma - mi
    k = int(np.argmin(ep))                              # axe de l'épaisseur (la grille est plate)
    a1, a2 = [i for i in range(3) if i != k]
    c = (mi + ma) / 2
    r = np.hypot(co[:, a1] - c[a1], co[:, a2] - c[a2])
    rs = np.sort(r)
    groupes = np.split(rs, np.where(np.diff(rs) > 0.004)[0] + 1)
    anneaux = [(g.min(), g.max()) for g in groupes if g.max() - g.min() < 0.03 and g.max() > 0.08]
    pas = max(1, len(anneaux) // 5)
    choisis = anneaux[pas // 2::pas][:5]
    larg = float(np.median([b - a for a, b in anneaux])) if anneaux else 0.01
    larg = max(larg, 0.010)
    face = mi[k] if cfg.get("grille_face_min", True) else ma[k]   # côté visible (l'avant du climatiseur)
    vs, fs = [], []
    n = 32
    for (a, b) in choisis:
        rm = (a + b) / 2
        r0, r1 = rm - larg / 2, rm + larg / 2
        base = len(vs)
        for j in range(n):
            t = 2 * math.pi * j / n
            for rr in (r0, r1):
                p = [0.0, 0.0, 0.0]
                p[k] = face - 0.002
                p[a1] = c[a1] + rr * math.cos(t)
                p[a2] = c[a2] + rr * math.sin(t)
                vs.append(p)
        for j in range(n):
            i0, i1 = base + 2 * j, base + 2 * ((j + 1) % n)
            fs.append((i0, i0 + 1, i1 + 1, i1))
    neuf = bpy.data.meshes.new("grille")
    neuf.from_pydata(vs, [], fs)
    bm = bmesh.new()
    bm.from_mesh(neuf)
    dehors = Vector((0, 0, 0))
    dehors[k] = -1.0 if cfg.get("grille_face_min", True) else 1.0
    for f in bm.faces:                                  # normales vers l'avant
        f.normal_update()
        if f.normal.dot(dehors) < 0:
            f.normal_flip()
    bm.to_mesh(neuf)
    bm.free()
    for m in me.materials:
        neuf.materials.append(m)
    info["notes"].append(f"grille du ventilateur refaite en {len(choisis)} anneaux plats d'après ses mesures "
                         f"({nb_triangles(me)} -> {nb_triangles(neuf)} triangles), les rayons d'origine gardés")
    return neuf


def morceaux(me):
    """Numéro du morceau détaché (pièce d'un seul tenant) de chaque sommet."""
    n = len(me.vertices)
    ar = np.zeros(len(me.edges) * 2, dtype=np.int64)
    me.edges.foreach_get("vertices", ar)
    parent = np.arange(n)

    def racine(i):
        while parent[i] != i:
            parent[i] = parent[parent[i]]
            i = parent[i]
        return i
    for a, b in ar.reshape(-1, 2):
        ra, rb = racine(a), racine(b)
        if ra != rb:
            parent[ra] = rb
    return np.array([racine(i) for i in range(n)])


def sans_petits_morceaux(me, taille_min):
    """Enlève les morceaux détachés plus petits que taille_min (vis, rivets : chacun coûte des triangles même
    allégé au maximum)."""
    groupes = morceaux(me)
    _, _, co = boite(me)
    petits = set()
    for g in np.unique(groupes):
        p = co[groupes == g]
        if np.linalg.norm(p.max(0) - p.min(0)) < taille_min:
            petits.add(g)
    if not petits:
        return 0
    bm = bmesh.new()
    bm.from_mesh(me)
    bm.verts.ensure_lookup_table()
    a_suppr = [bm.verts[i] for i in range(len(me.vertices)) if groupes[i] in petits]
    bmesh.ops.delete(bm, geom=a_suppr, context="VERTS")
    bm.to_mesh(me)
    bm.free()
    return len(petits)


def boite_pleine(nom, mi, ma, materiaux, mat):
    """Un pavé de 12 triangles entre les coins mi et ma, avec la matière n° mat."""
    bloc = bpy.data.meshes.new(nom)
    x0, y0, z0 = mi
    x1, y1, z1 = ma
    bloc.from_pydata([(x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0), (x0, y0, z1), (x1, y0, z1),
                      (x1, y1, z1), (x0, y1, z1)], [],
                     [(0, 3, 2, 1), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)])
    for m in materiaux:
        bloc.materials.append(m)
    bloc.polygons.foreach_set("material_index", np.full(6, mat, dtype=np.int32))
    return bloc


def en_boites(me, info, cfg):
    """Chaque morceau détaché de la pièce remplacé par sa boîte (pieds, rails : de simples barres à cette taille)."""
    groupes = morceaux(me)
    _, _, co = boite(me)
    idx = np.zeros(len(me.polygons), dtype=np.int32)
    me.polygons.foreach_get("material_index", idx)
    mat = int(np.bincount(idx).argmax()) if len(idx) else 0
    bm = bmesh.new()
    n = 0
    for g in np.unique(groupes):
        p = co[groupes == g]
        if len(p) < 4:
            continue
        b = boite_pleine("tmp", p.min(0), p.max(0), me.materials, mat)
        bm.from_mesh(b)
        bpy.data.meshes.remove(b)
        n += 1
    neuf = bpy.data.meshes.new("boites")
    bm.to_mesh(neuf)
    bm.free()
    for m in me.materials:
        neuf.materials.append(m)
    neuf.polygons.foreach_set("material_index", np.full(len(neuf.polygons), mat, dtype=np.int32))
    info["notes"].append(f"{n} morceaux remplacés chacun par sa boîte ({nb_triangles(me)} -> {nb_triangles(neuf)} "
                         f"triangles)")
    return neuf


MODELES = {
    "lampadaire_fr": dict(
        source_id=28419, titre="French Style Street Lamps", auteur="jonsx", licence="CC0",
        fichier="28419_lampadaires/French Style Street Lamps.blend",
        garder=["street lamp"], rotation_z=-90, taille=None, origine="fut", triangles=4000,
        matieres={"fonte": dict(couleur="#1F2621", metal=0.6, rugosite=0.4),
                  "verre": dict(couleur="#EDE6CF", rugosite=0.2),
                  "ampoule": dict(couleur="#FFD594", rugosite=0.5)},
        correspondance={"lamp metal": "fonte", "lamp light glass": "verre", "lamp bulb": "ampoule"},
        avant="+X : côté des deux lanternes portées par des bras (la troisième est au sommet du fût, sur l'origine)",
        notes=["« ampoule » : à rendre lumineuse la nuit (émission dans Unreal) ; « verre » : verre dépoli des lanternes"]),
    "immeuble_arcades": dict(
        source_id=27431, titre="City Building Template with Colonnade", auteur="Simon_M", licence="CC0",
        fichier="27431_arcades/City Building Template with Colonnade.blend",
        garder=["building"], rotation_z=90, taille=None, triangles=20000, plan_deg=0.5, angle_lisse=20,
        matieres=MAT_IMMEUBLE, correspondance=COR_IMMEUBLE,
        avant="+X : façade à arcades (colonnade au rez-de-chaussée) ; les trois autres côtés sont des murs aveugles "
              "(mitoyens)",
        notes=["couleurs neutres prévues pour être teintées par la carte ; pas de coordonnées de texture d'origine"]),
    "immeuble_arcades_angle": dict(
        source_id=27431, titre="City Building Template with Colonnade", auteur="Simon_M", licence="CC0",
        fichier="27431_arcades/City Building Template with Colonnade.blend",
        garder=["building_corner"], rotation_z=90, taille=None, triangles=20000, plan_deg=0.5, angle_lisse=20,
        matieres=MAT_IMMEUBLE, correspondance=COR_IMMEUBLE,
        avant="+X : façade à arcades ; -Y : seconde façade à arcades (immeuble d'angle) ; +Y et -X : murs aveugles",
        notes=["couleurs neutres prévues pour être teintées par la carte ; pas de coordonnées de texture d'origine"]),
    "scooter": dict(
        source_id=26525, titre="Scooter Textured", auteur="MajorNightmare", licence="CC BY 4.0",
        attribution="« Scooter Textured » par MajorNightmare, https://blendswap.com/blend/26525, CC BY 4.0, modifié",
        fichier="26525_scooter/Scooter Textured.blend",
        garder=None, exclure=["Sphere", "Sphere.001", "ShadowCaster", "Emblem"],
        rotation_z=90, taille=("x", 1.80), triangles=10000, subsurf_max=1,
        matieres={"carrosserie": dict(image="scooter_SP02_VCol_BaseColor.png", metal=0.1, rugosite=0.45),
                  "verre_phare": dict(couleur="#DCCBA8", rugosite=0.1),
                  "feu_arriere": dict(couleur="#D8341C", rugosite=0.2)},
        correspondance={"Scooter_SP_mat": "carrosserie", "Light.Rear.Break|Scooter_SP_Glass_mat": "feu_arriere",
                        "Scooter_SP_Glass_mat": "verre_phare"},
        avant="+X : roue avant et guidon",
        notes=["l'original était environ 4,4 fois trop grand (7,99 m) : ramené à 1,80 m de long (scooter classique)",
               "écusson de marque (pièce « Emblem ») retiré ; texture vérifiée : pas de lettrage ni de logo",
               "cartes de relief, métal, rugosité et transparence du verre non gardées (couleur seule)"]),
    "climatiseur": dict(
        source_id=24405, titre="LG Multi Split Inverter Outdoor Unit", auteur="AzuritHD", licence="CC0",
        fichier="24405_climatiseur/Climatiseur.blend",
        garder=["Case", "CondenserFins", "Fan", "AC_Motor", "FanHolder", "FanHub", "Grill", "GrillHolder",
                "ACRails"],
        rotation_z=180, taille=("y", 0.87), triangles=2100, subsurf_max=0,
        en_bloc=["CondenserFins"], remplacer={"Grill": anneaux_grille, "ACRails": en_boites},
        budgets={"Case": 1000, "GrillHolder": 140, "Fan": 300, "AC_Motor": 60, "FanHub": 40, "FanHolder": 60},
        matieres={"boitier": dict(couleur="#E2E2DC", rugosite=0.4),
                  "metal": dict(couleur="#8C9095", metal=0.7, rugosite=0.4),
                  "sombre": dict(couleur="#1B1D20", rugosite=0.6)},
        correspondance={"CondenserFins|ACFins": "sombre", "LG_AC_OutdoorUnit": "boitier", "LG_AC_OutdoorUnitLOGO": "boitier",
                        "LG_AC_OutdoorUnitLOGO2": "boitier", "AC_OutsideMetal": "metal", "Metal Screw": "metal",
                        "Screw": "metal", "ACMotor": "metal", "ACMotor.001": "metal", "ACFins": "metal",
                        "ACFan": "sombre", "Rubber": "sombre", "ACPipes": "metal", "CableDuct": "boitier",
                        "CoolantPipe": "sombre", "ACPower": "sombre"},
        avant="+X : face avant avec la grille du ventilateur",
        notes=["logos de la marque retirés : les deux matières à logo (et leurs images) remplacées par la couleur unie "
               "du boîtier",
               "tuyaux et goulotte de câbles vers le mur retirés (ils partaient à 1,5 m du bloc et sous le sol) ; "
               "vis et tuyaux de cuivre intérieurs retirés (invisibles à cette taille)"]),
    "yacht": dict(
        source_id=21605, titre="Motoryacht", auteur="fxman4u", licence="CC0",
        fichier="21605_yacht/extrait/Motoryacht_Blendswap.blend",
        garder=None, exclure=[], rotation_z=90, taille=None, triangles=25000,
        matieres={"coque": dict(image="Yacht_Rumpf_C.tif", rugosite=0.3),
                  "cabine": dict(image="Yacht_Kabine_C.tif", rugosite=0.3),
                  "pont": dict(image="Yacht_Boden_C.tif", rugosite=0.6),
                  "metal": dict(couleur="#C9CDD1", metal=0.6, rugosite=0.3),
                  "sombre": dict(couleur="#161B21", rugosite=0.15),
                  "coussins": dict(couleur="#24406E", rugosite=0.8)},
        correspondance={"YachtBody_Mat": "coque", "YachtCabin_Mat": "cabine", "YachtDeck_Mat": "pont",
                        "Leitersprossen_Mat": "pont", "YachtSteelparts_Mat": "metal", "YachtBollard_Mat": "metal",
                        "Antenna_Mat": "metal", "Lautsprecher_Mat": "metal", "YachtLamps_Mat": "metal",
                        "YachtLightWhite_Mat": "metal", "Sitzgestell_Mat": "metal", "Anker_Mat": "metal",
                        "YachtAnchorGears_Mat": "metal", "YachtWindows_Mat": "sombre", "YachtWiper_Mat": "sombre",
                        "YachtAnchorChains_Mat": "sombre", "Winde_Mat": "sombre", "Ankerwinde_Mat": "sombre",
                        "TuerTypA_Mat": "sombre", "YachtLightRed_Mat": "sombre", "YachtLightGreen_Mat": "sombre",
                        "Sitzpolster_Mat": "coussins"},
        avant="+X : proue (l'avant du bateau)",
        notes=["ligne de flottaison : voir « flottaison_m » (hauteur au-dessus de la quille de l'ancien z = 0, où "
               "l'auteur posait l'eau) ; la carte doit enfoncer le bateau de cette hauteur",
               "marches des échelles en bois : texture du pont (même bois)"]),
    "barriere_vauban": dict(
        source_id=17425, titre="Steel barricade", auteur="Jonka", licence="CC BY 4.0",
        attribution="« Steel barricade » par Jonka, https://blendswap.com/blend/17425, CC BY 4.0, modifié",
        fichier="17425_barriere/extrait/kravallstaket.blend",
        garder=["Staket", "faste1", "faste2", "varninsskylt"],
        rotation_z=90, taille=("z", 1.10), longueur_visee=2.25, triangles=2000, subsurf_max=1,
        avant_transfo=couper_barriere, apres=rayures_panneau,
        matieres={"acier": dict(couleur="#9A9EA2", metal=0.6, rugosite=0.45),
                  "panneau": dict(couleur="#C9590F", rugosite=0.5),
                  "panneau_dos": dict(couleur="#3A3B3C", rugosite=0.6)},
        correspondance={"staketet": "acier", "faste": "acier", "skyltFram": "panneau", "skyltBak": "panneau_dos"},
        avant="+X : face avec le panneau rayé ; longueur selon Y",
        notes=["une seule barrière gardée (4 copies et le sol retirés) avec ses pieds, ses pattes et son panneau "
               "(pas de texte dessus)"]),
}


# ---------------------------------------------------------------------------------------------------------------
# Outils
# ---------------------------------------------------------------------------------------------------------------
def securite():
    """Jamais de script venu des fichiers : vérifié avant toute ouverture."""
    bpy.context.preferences.filepaths.use_scripts_auto_execute = False


def ouvrir(chemin):
    securite()
    bpy.ops.wm.open_mainfile(filepath=chemin, load_ui=False, use_scripts=False)
    securite()


def nb_triangles(me):
    me.calc_loop_triangles()
    return len(me.loop_triangles)


def boite(me):
    co = np.zeros(len(me.vertices) * 3)
    me.vertices.foreach_get("co", co)
    co = co.reshape(-1, 3)
    return co.min(0), co.max(0), co


def brancher_image(mat, img):
    nt = mat.node_tree
    b = next(n for n in nt.nodes if n.type == "BSDF_PRINCIPLED")
    t = nt.nodes.new("ShaderNodeTexImage")
    t.image = img
    t.location = (-350, 200)
    nt.links.new(t.outputs["Color"], b.inputs["Base Color"])


def creer_matiere(nom, couleur=None, image=None, metal=0.0, rugosite=0.6):
    m = bpy.data.materials.new(nom)
    try:
        m.use_nodes = True
    except Exception:
        pass
    nt = m.node_tree
    nt.nodes.clear()
    out = nt.nodes.new("ShaderNodeOutputMaterial")
    b = nt.nodes.new("ShaderNodeBsdfPrincipled")
    out.location = (300, 0)
    nt.links.new(b.outputs["BSDF"], out.inputs["Surface"])
    b.inputs["Metallic"].default_value = metal
    b.inputs["Roughness"].default_value = rugosite
    if couleur:
        b.inputs["Base Color"].default_value = (*lineaire(couleur), 1)
        m.diffuse_color = (*lineaire(couleur), 1)
    if image is not None:
        brancher_image(m, image)
    return m


def image_reduite(nom_source, nom_sortie):
    """Copie de l'image d'origine (empaquetée dans le .blend), réduite à 2048 px au plus, enregistrée en JPEG."""
    src = bpy.data.images[nom_source]
    w, h = src.size
    f = min(1.0, TEXTURE_MAX / max(w, h))
    c = src.copy()
    if f < 1:
        c.scale(max(1, int(w * f)), max(1, int(h * f)))
    chemin = os.path.join(TEMP, nom_sortie + ".jpg")
    c.filepath_raw = chemin
    c.file_format = "JPEG"
    bpy.context.scene.render.image_settings.quality = 92
    try:
        c.save(filepath=chemin, quality=92)
    except TypeError:
        c.save()
    img = bpy.data.images.load(chemin)
    img.name = nom_sortie
    return img, (w, h), tuple(img.size)


def choisir_objets(cfg):
    geo = ("MESH", "CURVE", "SURFACE", "META", "FONT")
    if cfg.get("garder"):
        manque = [n for n in cfg["garder"] if n not in bpy.data.objects]
        if manque:
            raise RuntimeError(f"pièces absentes du fichier : {manque}")
        return [bpy.data.objects[n] for n in cfg["garder"]]
    exclure = set(cfg.get("exclure", []))
    return [o for o in bpy.context.scene.objects if o.type in geo and o.name not in exclure]


def extraire(cfg, info):
    """Les pièces gardées, modificateurs appliqués, dans le repère du monde : [(maillage, nom de la pièce, noms des
    matières d'origine par emplacement)]."""
    vl = bpy.context.view_layer
    objs = choisir_objets(cfg)
    gardes = {o.name for o in objs}

    def tout_montrer(lc):
        lc.exclude = False
        lc.hide_viewport = False
        for c in lc.children:
            tout_montrer(c)
    tout_montrer(vl.layer_collection)
    for c in bpy.data.collections:
        c.hide_viewport = False
    cap = cfg.get("subsurf_max", 2)
    for o in objs:
        o.hide_viewport = False
        try:
            o.hide_set(False)
        except RuntimeError:
            pass
        for m in o.modifiers:
            m.show_viewport = m.show_render            # comme au rendu de l'auteur
            if m.type == "SUBSURF":
                m.levels = min(m.render_levels, cap)
    dg = bpy.context.evaluated_depsgraph_get()
    dg.update()
    parties = []
    for inst in dg.object_instances:
        src = inst.parent if inst.is_instance else inst.object
        if src is None or src.original.name not in gardes:
            continue
        ob = inst.object
        if ob.type not in ("MESH", "CURVE", "SURFACE", "META", "FONT"):
            continue
        me = bpy.data.meshes.new_from_object(ob, preserve_all_data_layers=True, depsgraph=dg)
        mw = inst.matrix_world.copy()
        me.transform(mw)
        if mw.determinant() < 0:
            me.flip_normals()
        noms_obj = [s.material.name if s.material else None for s in ob.material_slots]
        noms_me = [m.name if m else None for m in me.materials]
        noms = noms_obj if len(noms_obj) >= len(noms_me) else noms_me
        parties.append((me, src.original.name, noms))
    info["retire"] = sorted(f"{o.name} ({o.type.lower()})" for o in bpy.data.objects if o.name not in gardes)
    return parties


def pieces_simplifiees(parties, cfg, info):
    """Avant l'assemblage : certaines pièces remplacées par leur boîte (« en_bloc » : un bloc plein où l'on voyait
    des centaines d'ailettes), d'autres allégées une à une (« budgets » : triangles par pièce), pour que le petit
    budget d'un objet aille aux formes qui se voient au lieu d'être mangé au hasard par l'allègement global."""
    sortie = []
    for me, nom, noms in parties:
        if nom in cfg.get("en_bloc", []):
            mi, ma, _ = boite(me)
            idx = np.zeros(len(me.polygons), dtype=np.int32)
            me.polygons.foreach_get("material_index", idx)
            mat = int(np.bincount(idx).argmax()) if len(idx) else 0
            bloc = boite_pleine(nom, mi, ma, me.materials, mat)
            info["notes"].append(f"pièce « {nom} » remplacée par un bloc plein ({nb_triangles(me)} triangles -> 12)")
            bpy.data.meshes.remove(me)
            me = bloc
        elif nom in cfg.get("remplacer", {}):
            neuf = cfg["remplacer"][nom](me, info, cfg)
            bpy.data.meshes.remove(me)
            me = neuf
        elif nom in cfg.get("budgets", {}):
            if cfg.get("min_morceau"):
                k = sans_petits_morceaux(me, cfg["min_morceau"])
                if k:
                    print(f"PIECE {nom} : {k} petits morceaux retirés")
            ob = bpy.data.objects.new("tmp_" + nom, me)
            bpy.context.scene.collection.objects.link(ob)
            avant = nb_triangles(me)
            alleger(ob, {"triangles": cfg["budgets"][nom], "plan_deg": cfg.get("plan_pieces_deg", 2.0)}, {})
            me = ob.data
            bpy.data.objects.remove(ob, do_unlink=True)
            print(f"PIECE {nom} : {avant} -> {nb_triangles(me)} triangles")
        sortie.append((me, nom, noms))
    return sortie


def assembler(parties, cfg, info):
    """Matières d'origine -> matières gardées, une seule couche de coordonnées de texture, puis un seul objet."""
    slots = list(cfg["matieres"].keys())
    mats = {}
    images = {}
    for s, d in cfg["matieres"].items():
        img = None
        if d.get("image"):
            img, avant, apres = image_reduite(d["image"], f"{cfg['nom']}_{s}")
            images[s] = {"image_origine": d["image"], "taille_origine": list(avant), "taille": list(apres)}
        mats[s] = creer_matiere(f"{cfg['nom']}_{s}", d.get("couleur"), img, d.get("metal", 0.0), d.get("rugosite", 0.6))
    info["images"] = images
    cor = cfg["correspondance"]
    inconnues = set()
    objs = []
    info["boites"] = {}
    for me, nom, noms in parties:
        idx = np.zeros(len(me.polygons), dtype=np.int32)
        me.polygons.foreach_get("material_index", idx)
        table = []
        for n in noms or [None]:
            cle = f"{nom}|{n}"
            s = cor.get(cle, cor.get(n))
            if s is None:
                inconnues.add(n)
                s = slots[0]
            table.append(slots.index(s))
        table = np.array(table, dtype=np.int32)
        idx = table[np.clip(idx, 0, len(table) - 1)]
        me.materials.clear()
        for s in slots:
            me.materials.append(mats[s])
        me.polygons.foreach_set("material_index", idx)
        # une seule couche UV, nommée UVMap ; pas de couleurs de sommets ; normales recalculées plus tard
        if len(me.uv_layers):
            garde = next((u for u in me.uv_layers if u.active_render), me.uv_layers[0])
            for u in [u for u in me.uv_layers if u != garde]:
                me.uv_layers.remove(u)
            me.uv_layers[0].name = "UVMap"
        for a in list(me.color_attributes):
            me.color_attributes.remove(a)
        if "custom_normal" in me.attributes:
            me.attributes.remove(me.attributes["custom_normal"])
        mi, ma, _ = boite(me)
        info["boites"][nom] = (mi.tolist(), ma.tolist())
        ob = bpy.data.objects.new(nom, me)
        bpy.context.scene.collection.objects.link(ob)
        objs.append(ob)
    if inconnues:
        print("ATTENTION matières sans correspondance (mises sur", slots[0], ") :", sorted(map(str, inconnues)))
    for o in bpy.context.scene.objects:
        o.select_set(o in objs)
    bpy.context.view_layer.objects.active = objs[0]
    if len(objs) > 1:
        bpy.ops.object.join()
    ob = bpy.context.view_layer.objects.active
    ob.name = f"bs_{cfg['nom']}"
    ob.data.name = f"bs_{cfg['nom']}"
    return ob


def placer(ob, cfg, info):
    """Rotation (avant vers +X), échelle (taille réelle), puis base à z = 0 et centre en X, Y (ou le fût)."""
    me = ob.data
    me.transform(Matrix.Rotation(math.radians(cfg["rotation_z"]), 4, "Z"))
    mi, ma, co = boite(me)
    s = 1.0
    if cfg.get("taille"):
        axe, m = cfg["taille"]
        k = "xyz".index(axe)
        s = m / (ma[k] - mi[k])
    centre = (mi + ma) / 2
    if cfg.get("origine") == "fut":            # le fût du lampadaire : sommets entre 25 et 55 % de la hauteur
        h = ma[2] - mi[2]
        fut = co[(co[:, 2] > mi[2] + 0.25 * h) & (co[:, 2] < mi[2] + 0.55 * h)]
        centre = (fut.min(0) + fut.max(0)) / 2
    me.transform(Matrix.Scale(s, 4) @ Matrix.Translation((-centre[0], -centre[1], -mi[2])))
    info["echelle"] = round(s, 4)
    info["z_origine_au_dessus_base_m"] = round(float(-mi[2] * s), 3)   # où était le z = 0 de l'auteur


def appliquer_modificateur(ob, mod):
    dg = bpy.context.evaluated_depsgraph_get()
    dg.update()
    me = bpy.data.meshes.new_from_object(ob.evaluated_get(dg), preserve_all_data_layers=True, depsgraph=dg)
    vieux = ob.data
    nom = vieux.name
    ob.modifiers.remove(mod)
    ob.data = me
    bpy.data.meshes.remove(vieux)
    me.name = nom


def alleger(ob, cfg, info):
    me = ob.data
    avant = nb_triangles(me)
    cible = cfg["triangles"]
    if cfg.get("plan_deg") and avant > cible:          # faces planes fusionnées d'abord (architecture)
        d = ob.modifiers.new("plan", "DECIMATE")
        d.decimate_type = "DISSOLVE"
        d.angle_limit = math.radians(cfg["plan_deg"])
        d.delimit = {"MATERIAL", "SEAM", "UV"}
        appliquer_modificateur(ob, d)
    for _ in range(4):
        t = nb_triangles(ob.data)
        if t <= cible * 1.05:
            break
        d = ob.modifiers.new("allegement", "DECIMATE")
        d.decimate_type = "COLLAPSE"
        d.ratio = max(0.001, cible / t)
        d.use_collapse_triangulate = True
        appliquer_modificateur(ob, d)
    info["triangles_avant"] = avant
    info["triangles"] = nb_triangles(ob.data)


def lisser(ob, cfg):
    me = ob.data
    me.shade_smooth()
    try:
        me.set_sharp_from_angle(angle=math.radians(cfg.get("angle_lisse", 35)))
    except AttributeError:
        pass


def exporter(ob, chemin):
    for o in bpy.context.scene.objects:
        o.select_set(o == ob)
    bpy.context.view_layer.objects.active = ob
    os.makedirs(os.path.dirname(chemin), exist_ok=True)
    bpy.ops.export_scene.gltf(filepath=chemin, export_format="GLB", use_selection=True, export_apply=True,
                              export_yup=True, export_image_format="AUTO", export_materials="EXPORT",
                              export_vertex_color="NONE", export_extras=False, export_cameras=False,
                              export_lights=False, export_texcoords=True, export_normals=True)


# ---------------------------------------------------------------------------------------------------------------
# Aperçu : le GLB relu dans une scène vide
# ---------------------------------------------------------------------------------------------------------------
def scene_vide():
    securite()
    bpy.ops.wm.read_factory_settings(use_empty=True)
    securite()
    return bpy.context.scene


def importer_glb(chemin):
    bpy.ops.import_scene.gltf(filepath=chemin)
    obs = [o for o in bpy.context.scene.objects if o.type == "MESH"]
    pts = [o.matrix_world @ Vector(c) for o in obs for c in o.bound_box]
    mi = Vector([min(p[i] for p in pts) for i in range(3)])
    ma = Vector([max(p[i] for p in pts) for i in range(3)])
    tris = sum(nb_triangles(o.data) for o in obs)
    sommets = sum(len(o.data.vertices) for o in obs)
    mats = sorted({s.material.name for o in obs for s in o.material_slots if s.material})
    return obs, mi, ma, tris, sommets, mats


def materiau_simple(nom, hexa, rug=0.9):
    m = creer_matiere(nom, hexa, None, 0.0, rug)
    return m


def boite_maillage(nom, mi, ma, mat):
    me = bpy.data.meshes.new(nom)
    x0, y0, z0 = mi
    x1, y1, z1 = ma
    v = [(x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0), (x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)]
    f = [(0, 3, 2, 1), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)]
    me.from_pydata(v, [], f)
    me.materials.append(mat)
    ob = bpy.data.objects.new(nom, me)
    bpy.context.scene.collection.objects.link(ob)
    return ob


def camera_cadree(sc, cibles_mi, cibles_ma, direction, nom, ortho=False, lens=50, marge=1.12):
    cam = bpy.data.objects.new(nom, bpy.data.cameras.new(nom))
    sc.collection.objects.link(cam)
    c = (cibles_mi + cibles_ma) / 2
    d = direction.normalized()
    if abs(d.z) > 0.999:                               # vue de dessus : haut de l'image = +Y, droite = +X
        rot = Quaternion()
    else:
        rot = (-d).to_track_quat("-Z", "Y")
    cam.rotation_euler = rot.to_euler()
    m = rot.to_matrix()
    u, v, w = m.col[0], m.col[1], m.col[2]           # droite, haut, vers l'arrière de la caméra (= d)
    rx, ry = sc.render.resolution_x, sc.render.resolution_y
    coins = [Vector((x, y, z)) for x in (cibles_mi.x, cibles_ma.x) for y in (cibles_mi.y, cibles_ma.y)
             for z in (cibles_mi.z, cibles_ma.z)]
    if ortho:
        cam.data.type = "ORTHO"
        larg = max(max(abs((p - c).dot(u)) for p in coins) * 2, max(abs((p - c).dot(v)) for p in coins) * 2 * rx / ry)
        cam.data.ortho_scale = larg * marge
        dist = (cibles_ma - cibles_mi).length * 2 + 1
    else:
        cam.data.lens = lens
        tx = 18 / lens
        ty = tx * ry / rx
        dist = 0
        for p in coins:
            r = p - c
            prof = r.dot(w)
            dist = max(dist, prof + abs(r.dot(u)) * marge / tx, prof + abs(r.dot(v)) * marge / ty)
    cam.location = c + d * dist
    if not ortho:
        cam.data.shift_y = 0.035                       # place en haut pour l'étiquette
    cam.data.clip_start = max(0.01, dist / 1000)
    cam.data.clip_end = dist * 10 + 100
    sc.camera = cam
    return cam, dist


def etiquette(sc, cam, texte):
    """Texte en haut à gauche de l'image (accroché à la caméra, sans ombre)."""
    cu = bpy.data.curves.new("etiquette", "FONT")
    cu.body = texte
    cu.size = 0.017
    ob = bpy.data.objects.new("etiquette", cu)
    sc.collection.objects.link(ob)
    ob.parent = cam
    rx, ry = sc.render.resolution_x, sc.render.resolution_y
    tx = 18 / cam.data.lens
    ty = tx * ry / rx
    ob.location = (-tx + 0.012, ty - 0.027, -1.0)
    ob.visible_shadow = False
    m = creer_matiere("noir", "#101010", None, 0.0, 1.0)
    cu.materials.append(m)
    if cam.data.type == "ORTHO":                       # en orthographique, la taille suit ortho_scale
        k = cam.data.ortho_scale / (2 * tx)
        ob.scale = (k, k, k)
        ob.location = (-tx * k + 0.012 * k, ty * k - 0.027 * k, -1.0)


def apercu(nom, glb, png, moteur, controle=None, texte=""):
    sc = scene_vide()
    obs, mi, ma, tris, sommets, mats = importer_glb(glb)
    dims = ma - mi
    taille = max(dims.x, dims.y, dims.z)
    # sol ; boîte de 1,80 m posée au coin avant droit (+X, +Y), hors de l'objet et visible de la caméra ; lumière
    sol_m = materiau_simple("sol", "#B8B8B8", 0.95)
    boite_maillage("sol", Vector((mi.x - 8 * taille, mi.y - 8 * taille, -0.002)),
                   Vector((ma.x + 8 * taille, ma.y + 8 * taille, 0.0)), sol_m)
    bh = materiau_simple("humain", "#6E6E6E", 0.8)
    g = 0.3 + 0.03 * taille
    x0, y0 = ma.x + g, ma.y + g
    boite_maillage("humain_1m80", Vector((x0, y0, 0)), Vector((x0 + 0.45, y0 + 0.3, 1.8)), bh)
    w = bpy.data.worlds.new("monde")
    sc.world = w
    try:
        w.use_nodes = True
        bg = next(n for n in w.node_tree.nodes if n.type == "BACKGROUND")
        bg.inputs["Color"].default_value = (0.62, 0.63, 0.65, 1)
        bg.inputs["Strength"].default_value = 1.0
    except Exception:
        w.color = (0.62, 0.63, 0.65)
    soleil = bpy.data.objects.new("soleil", bpy.data.lights.new("soleil", "SUN"))
    soleil.data.energy = 3.0
    soleil.data.angle = math.radians(3)
    soleil.rotation_euler = (math.radians(50), 0, math.radians(30))
    sc.collection.objects.link(soleil)
    sc.render.resolution_x, sc.render.resolution_y = 900, 700
    sc.render.resolution_percentage = 100
    sc.render.image_settings.file_format = "PNG"
    sc.view_settings.view_transform = "Standard"
    sc.view_settings.look = "None"
    if moteur == "WORKBENCH":
        sc.render.engine = "BLENDER_WORKBENCH"
        sc.display.shading.light = "STUDIO"
        sc.display.shading.color_type = "TEXTURE"
        sc.display.shading.show_shadows = True
    else:
        sc.render.engine = "BLENDER_EEVEE"
        try:
            sc.eevee.taa_render_samples = 32
        except AttributeError:
            pass
    tmi = Vector((mi.x, mi.y, 0.0))
    tma = Vector((x0 + 0.45, y0 + 0.3, max(ma.z, 1.8)))
    cam, _ = camera_cadree(sc, tmi, tma, Vector((1.0, -1.05, 0.55)), "vue_3q")
    etiquette(sc, cam, texte)
    sc.render.filepath = png
    bpy.ops.render.render(write_still=True)
    if controle:
        os.makedirs(controle, exist_ok=True)
        for vue, d in (("face_+X", Vector((1, 0, 0.12))), ("dessus", Vector((0.0001, 0, 1))),
                       ("cote_-Y", Vector((0, -1, 0.12))), ("arriere", Vector((-1, 0.4, 0.3)))):
            cam, _ = camera_cadree(sc, mi, ma, d, vue, ortho=(vue != "arriere"))
            sc.render.filepath = os.path.join(controle, f"{nom}_{vue}.png")
            bpy.ops.render.render(write_still=True)
    return dims, tris, sommets, mats


def planche(noms):
    """Les aperçus côte à côte (4 par ligne) dans apercus/planche.png."""
    sc = scene_vide()
    tuiles = []
    for n in noms:
        f = os.path.join(APERCUS, f"{n}.png")
        if os.path.exists(f):
            im = bpy.data.images.load(f)
            w, h = im.size
            tuiles.append(np.array(im.pixels[:]).reshape(h, w, 4))
    if not tuiles:
        return
    h, w = tuiles[0].shape[:2]
    col = 4
    lignes = (len(tuiles) + col - 1) // col
    fond = np.ones((lignes * h, col * w, 4))
    fond[..., :3] = 0.85
    for k, t in enumerate(tuiles):
        r, c = divmod(k, col)
        y = (lignes - 1 - r) * h                        # les pixels de Blender partent du bas
        fond[y:y + h, c * w:(c + 1) * w] = t[:h, :w]
    im = bpy.data.images.new("planche", col * w, lignes * h)
    im.pixels[:] = fond.ravel()
    im.filepath_raw = os.path.join(APERCUS, "planche.png")
    im.file_format = "PNG"
    im.save()
    print("PLANCHE", im.filepath_raw)


# ---------------------------------------------------------------------------------------------------------------
def preparer(nom, avec_apercu, moteur, controle):
    cfg = dict(MODELES[nom])
    cfg["nom"] = nom
    info = {"notes": list(cfg.get("notes", []))}
    source = os.path.join(SOURCES, cfg["fichier"])
    print(f"=== {nom} : {source}")
    ouvrir(source)
    parties = extraire(cfg, info)
    for o in list(bpy.data.objects):                    # la scène d'origine n'est plus utile
        bpy.data.objects.remove(o, do_unlink=True)
    parties = pieces_simplifiees(parties, cfg, info)
    ob = assembler(parties, cfg, info)
    if cfg.get("avant_transfo"):
        cfg["avant_transfo"](ob, info, cfg)
    placer(ob, cfg, info)
    alleger(ob, cfg, info)
    if cfg.get("apres"):
        cfg["apres"](ob, info, cfg)
    lisser(ob, cfg)
    dossier = os.path.join(SORTIE, f"bs_{nom}")
    glb = os.path.join(dossier, "objet.glb")
    exporter(ob, glb)
    mats = []
    for s, d in cfg["matieres"].items():
        e = {"nom": f"{nom}_{s}", "metal": d.get("metal", 0.0), "rugosite": d.get("rugosite", 0.6)}
        if s in info["images"]:
            e["image"] = info["images"][s]
        elif d.get("couleur"):
            e["couleur"] = d["couleur"]
        mats.append(e)
    if nom == "barriere_vauban":
        mats[1]["image"] = "bandes orange et rouges dessinées par le script (pas de texte)"
    # relecture du GLB : ce qui compte, c'est le fichier écrit
    scene_vide()
    _, mi, ma, tris, sommets, noms_mats = importer_glb(glb)
    dims = ma - mi
    if avec_apercu:
        os.makedirs(APERCUS, exist_ok=True)
        texte = (f"{nom}  {dims.x:.2f} x {dims.y:.2f} x {dims.z:.2f} m  {tris} triangles  {len(noms_mats)} matieres\n"
                 f"avant +X   (boite grise = 1,80 m)")
        apercu(nom, glb, os.path.join(APERCUS, f"{nom}.png"), moteur, controle, texte)
    fiche = {
        "source": {"id": cfg["source_id"], "titre": cfg["titre"], "auteur": cfg["auteur"], "licence": cfg["licence"],
                   "url": f"https://blendswap.com/blend/{cfg['source_id']}", "fichier": cfg["fichier"]},
        "attribution": cfg.get("attribution", "CC0 : pas d'obligation de citer (merci quand même à l'auteur)"),
        "glb": os.path.relpath(glb, RACINE).replace("\\", "/"),
        "triangles": tris, "triangles_avant_allegement": info["triangles_avant"], "sommets": sommets,
        "dimensions_m": {"x": round(dims.x, 3), "y": round(dims.y, 3), "z": round(dims.z, 3)},
        "avant": "+X", "haut": "+Z", "orientation": cfg["avant"],
        "origine": "fût du lampadaire sur (0, 0), base à z = 0" if cfg.get("origine") == "fut"
        else "centre de la boîte en X et Y, base à z = 0",
        "echelle_appliquee": info["echelle"], "rotation_z_deg": cfg["rotation_z"],
        "materiaux": mats, "materiaux_dans_glb": noms_mats,
        "retire": info["retire"], "notes": info["notes"],
        "preparation": "Tools/ville_neuve/blendswap_preparer.py (Blender 5.2, sans exécuter les scripts du fichier)",
    }
    if nom == "yacht":
        fiche["flottaison_m"] = info["z_origine_au_dessus_base_m"]
    with open(os.path.join(dossier, "objet.json"), "w", encoding="utf-8") as f:
        json.dump(fiche, f, ensure_ascii=False, indent=1)
    print(f"RESULTAT {nom} : {fiche['dimensions_m']} m, {tris} triangles (avant : {info['triangles_avant']}), "
          f"matières {noms_mats}")
    return fiche


def main():
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    if not bpy.app.background:
        raise SystemExit("à lancer avec blender -b --factory-startup --disable-autoexec")
    if bpy.context.preferences.filepaths.use_scripts_auto_execute:
        raise SystemExit("ARRÊT : l'exécution automatique des scripts est permise ; relancer avec --disable-autoexec")
    avec_apercu = "--sans-apercu" not in args
    moteur = "EEVEE"
    controle = None
    noms = []
    i = 0
    while i < len(args):
        a = args[i]
        if a == "--moteur":
            moteur = args[i + 1].upper()
            i += 1
        elif a == "--controle":
            controle = args[i + 1]
            i += 1
        elif a.startswith("--"):
            pass
        else:
            noms.append(a)
        i += 1
    if "--planche" in args:
        planche(list(MODELES))
        return
    inconnus = [n for n in noms if n not in MODELES]
    if inconnus:
        raise SystemExit(f"noms inconnus : {inconnus} ; choix : {list(MODELES)}")
    try:
        for n in noms or list(MODELES):
            preparer(n, avec_apercu, moteur, controle)
        if avec_apercu:
            planche(list(MODELES))
    finally:
        shutil.rmtree(TEMP, ignore_errors=True)        # images réduites : déjà dans les GLB


if __name__ == "__main__":
    main()
