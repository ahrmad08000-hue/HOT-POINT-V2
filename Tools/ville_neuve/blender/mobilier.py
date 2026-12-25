"""Le mobilier de rue de la ville neuve (fiche TASKS/TM3-ville-neuve.md, TM3d ; créateur, 05/11 : « il va y avoir des poubelles,
des poteaux, des objets qui pourront être cassés lorsqu'on roulera dessus comme dans GTA 5 ou dans Forza Horizon »).

Modèles faits dans Blender (formes simples, aucune marque) : lampadaire, feu tricolore, panneau (triangle, rond, octogone, sans
texte), corbeille, conteneur à ordures, potelet, bloc de béton, banc, borne d'incendie, abribus, barrière de quai, cône.
Règles de pose : sur les trottoirs (jamais sur une chaussée), le long des routes de ville ; feux aux grands carrefours, panneaux
aux autres ; barrières le long du haut des quais ; potelets au bord des trottoirs du centre ; blocs de béton dans la Cité.

Écrit Data/VilleNeuve/Mobilier_VilleNeuve.csv (type, x, y, z, lacet : la liste que la casse de TM3e rendra cassable) et, dans
Blender, un nuage de points par modèle instancié par Geometry Nodes (comme les arbres).
"""
import csv
import math
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bmesh  # noqa: E402
import bpy  # noqa: E402
import commun as C  # noqa: E402
import numpy as np  # noqa: E402

import formes as F  # noqa: E402
import plan as P  # noqa: E402
import sol as S  # noqa: E402
import vegetation as V  # noqa: E402

C.MATIERES.update({
    "VN_Metal_Fonce": ("#2F3437", 0.45, 0.7),
    "VN_Vert_Mobilier": ("#2F5A3C", 0.55, 0.4),
    "VN_Rouge": ("#C8362B", 0.5, 0.1),
    "VN_Blanc": ("#F0F0EC", 0.6, 0.0),
    "VN_Orange": ("#E8742A", 0.6, 0.0),
    "VN_Bois": ("#8A6240", 0.8, 0.0),
    "VN_Verre": ("#9FB8C4", 0.05, 0.1),
    "VN_Feu_Rouge": ("#FF3020", 0.4, 0.0),
    "VN_Feu_Vert": ("#30E060", 0.4, 0.0),
    "VN_Lampe": ("#FFE6B0", 0.4, 0.0),
})
C.LUMINEUSES.update({"VN_Feu_Rouge": 6.0, "VN_Feu_Vert": 6.0, "VN_Lampe": 10.0})

ROUTES_DE_VILLE = {"BOULEVARD", "AVENUE", "QUAI_HAUT", "RUE"}
RUE_TEMOIN = "VIEILLE_VILLE_004"     # consigne §22 : la rue témoin en pente (son mobilier à elle, voir emplacements)
GRANDES = {"BOULEVARD", "AVENUE", "QUAI_HAUT"}
PAS = {"LAMPADAIRE": 33.0, "CORBEILLE": 47.0, "BORNE": 110.0, "BANC": 61.0, "ABRIBUS": 320.0, "BLOC": 23.0, "CONTENEUR": 71.0}
DEPART = {"LAMPADAIRE": 2.0, "CORBEILLE": 20.0, "BORNE": 55.0, "BANC": 35.0, "ABRIBUS": 150.0, "BLOC": 12.0, "CONTENEUR": 40.0}
# S9 decor-ville (11/11) : mobilier des packs du créateur (Data/VilleNeuve/Packs.csv) : chaque quartier sa famille d'objets, comme
# Los Santos (GTA V) où le mobilier change d'un quartier à l'autre ; le lampadaire à lanternes et la corbeille d'avant restent au
# centre ancien, au résidentiel et sur la corniche. Tirages à part (graines 1112, 1113) : rien d'autre ne bouge.
QUARTIERS_MODERNES = {"CITE", "COMMERCES", "ACTIVITES", "PORT", "AFFAIRES"}
VARIANTES_S9 = {"LAMPADAIRE": ("LAMPADAIRE_MODERNE", QUARTIERS_MODERNES, 1.0),
                "CORBEILLE": ("CORBEILLE_MODERNE", QUARTIERS_MODERNES - {"AFFAIRES"}, 1.0),
                "BANC": ("BANC_SQUARE", {"CENTRE", "RESIDENTIEL"}, 0.5),
                "POTELET": ("POTELET_CITE", {"CITE"}, 1.0)}
PAS_ARCEAU_M, DEPART_ARCEAU_M = 90.0, 45.0         # arceaux à vélos des rues commerçantes (un groupe tous les 90 m)
# encombrants des ruelles (comme les ruelles de ROB RUN, de GTA V et de The Division 2 : on s'y cache, on y passe en douce) :
# un tas de 2 à 4 objets tous les 16 à 30 m, d'un côté puis de l'autre, au milieu du trottoir de 1,5 m
ENCOMBRANTS = (("SAC_POUBELLE", 4.0), ("CARTONS", 3.0), ("CAISSE", 1.5), ("POUBELLE_METAL", 1.5), ("CONTENEUR", 1.5))


# ---------------------------------------------------------------- les modèles (repère local : x vers la route, y le long)

class _Bm:
    def __init__(self):
        self.bm = bmesh.new()
        self.mats = []

    def mat(self, nom):
        if nom not in self.mats:
            self.mats.append(nom)
        return self.mats.index(nom)

    def boite(self, x0, y0, z0, x1, y1, z1, nom):
        k = self.mat(nom)
        v = [self.bm.verts.new(p) for p in ((x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0),
                                             (x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1))]
        for f in ((0, 3, 2, 1), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)):
            self.bm.faces.new([v[i] for i in f]).material_index = k

    def cylindre(self, x, y, z0, z1, r, nom, cotes=8, r1=None):
        k = self.mat(nom)
        r1 = r if r1 is None else r1
        bas = [self.bm.verts.new((x + r * math.cos(2 * math.pi * i / cotes), y + r * math.sin(2 * math.pi * i / cotes), z0))
               for i in range(cotes)]
        haut = [self.bm.verts.new((x + r1 * math.cos(2 * math.pi * i / cotes), y + r1 * math.sin(2 * math.pi * i / cotes), z1))
                for i in range(cotes)]
        for i in range(cotes):
            self.bm.faces.new((bas[i], bas[(i + 1) % cotes], haut[(i + 1) % cotes], haut[i])).material_index = k
        if r1 > 0.001:
            self.bm.faces.new(haut).material_index = k
        self.bm.faces.new(list(reversed(bas))).material_index = k

    def plaque(self, x, y, z, rayon, cotes, nom, angle0=0.0, ep=0.03):
        """Plaque verticale (panneau) dans le plan y-z, face vers +x."""
        k = self.mat(nom)
        av = [self.bm.verts.new((x + ep, y + rayon * math.cos(angle0 + 2 * math.pi * i / cotes),
                                 z + rayon * math.sin(angle0 + 2 * math.pi * i / cotes))) for i in range(cotes)]
        ar = [self.bm.verts.new((x, v.co.y, v.co.z)) for v in av]
        self.bm.faces.new(av).material_index = k
        self.bm.faces.new(list(reversed(ar))).material_index = self.mat("VN_Metal_Fonce")

    def objet(self, nom, coll):
        me = bpy.data.meshes.new("VN_Mob_" + nom.capitalize())
        bmesh.ops.recalc_face_normals(self.bm, faces=self.bm.faces)
        self.bm.to_mesh(me)
        self.bm.free()
        for m in self.mats:
            me.materials.append(C.matiere(m))
        me.shade_flat()
        ob = bpy.data.objects.new(me.name, me)
        ob.location = (0, 0, -500)
        coll.objects.link(ob)
        return ob


_CHIFFRES = {"5": ["11111", "10000", "11110", "00001", "00001", "10001", "01110"],
             "0": ["01110", "10001", "10011", "10101", "11001", "10001", "01110"],
             "!": ["00100", "00100", "00100", "00100", "00100", "00000", "00100"]}


def _texte(b, texte, y_c, z_c, px, x, nom):
    """Un texte en pavés (police 5 x 7), centré en (y_c, z_c) sur un panneau qui regarde +x, posé en x (épaisseur 8 mm)."""
    import facades as FA
    larg = len(texte) * 5 + (len(texte) - 1)
    y0 = y_c - larg * px / 2                                # vu de face (depuis +x, repère direct), +y est à droite
    for k, ch in enumerate(texte):
        motif = _CHIFFRES.get(ch) or FA._POLICE.get(ch, FA._POLICE[" "])
        for j, ligne in enumerate(motif):
            for i, bit in enumerate(ligne):
                if bit == "1":
                    ya = y0 + (k * 6 + i) * px
                    za = z_c + 3.5 * px - j * px
                    b.boite(x, ya, za - px, x + 0.008, ya + px, za, nom)


def modeles(coll):
    sortie = {}
    import objets3d as O3                                   # civils TRELLIS.2 (Objets3D.csv, rôle « civil »), immobiles
    for nom in O3.noms("civil"):
        sortie[nom] = O3.modele_nomme(nom, "civil", "VN_Mob_", coll)
    b = _Bm()                                               # lampadaire : mât, crosse vers la route, tête
    b.cylindre(0, 0, -0.2, 8.0, 0.11, "VN_Metal_Fonce", r1=0.07)
    b.boite(-0.05, -0.05, 7.8, 1.8, 0.05, 7.9, "VN_Metal_Fonce")
    b.boite(1.3, -0.18, 7.62, 2.1, 0.18, 7.82, "VN_Metal_Fonce")
    b.boite(1.35, -0.14, 7.6, 2.05, 0.14, 7.62, "VN_Lampe")
    sortie["LAMPADAIRE"] = b.objet("LAMPADAIRE", coll)
    b = _Bm()                                               # lampadaire double du terre-plein : un mât, deux crosses, deux têtes
    b.cylindre(0, 0, -0.2, 0.9, 0.2, "VN_Metal_Fonce", cotes=10, r1=0.15)
    b.cylindre(0, 0, 0.9, 9.6, 0.13, "VN_Metal_Fonce", cotes=10, r1=0.08)
    for s in (1, -1):
        b.boite(min(0, s * 2.2), -0.05, 9.35, max(0, s * 2.2), 0.05, 9.45, "VN_Metal_Fonce")
        b.boite(min(s * 1.4, s * 2.4), -0.2, 9.15, max(s * 1.4, s * 2.4), 0.2, 9.37, "VN_Metal_Fonce")
        b.boite(min(s * 1.45, s * 2.35), -0.16, 9.13, max(s * 1.45, s * 2.35), 0.16, 9.15, "VN_Lampe")
    sortie["LAMPADAIRE_DOUBLE"] = b.objet("LAMPADAIRE_DOUBLE", coll)
    b = _Bm()                                               # feu tricolore
    b.cylindre(0, 0, -0.2, 3.4, 0.07, "VN_Metal_Fonce")
    b.boite(0.05, -0.18, 2.3, 0.35, 0.18, 3.3, "VN_Metal_Fonce")
    b.boite(0.35, -0.08, 3.0, 0.37, 0.08, 3.16, "VN_Feu_Rouge")
    b.boite(0.35, -0.08, 2.45, 0.37, 0.08, 2.61, "VN_Feu_Vert")
    sortie["FEU"] = b.objet("FEU", coll)
    for nom, cotes, angle, coul in (("PANNEAU_TRIANGLE", 3, math.pi / 2, "VN_Rouge"), ("PANNEAU_ROND", 16, 0.0, "VN_Rouge"),
                                    ("PANNEAU_OCTOGONE", 8, math.pi / 8, "VN_Rouge")):
        b = _Bm()
        b.cylindre(0, 0, -0.2, 2.6, 0.04, "VN_Metal_Fonce", cotes=6)
        b.plaque(0.06, 0, 2.6, 0.42, cotes, coul, angle)
        if nom == "PANNEAU_OCTOGONE":                       # STOP : lettres blanches sur le rouge
            _texte(b, "STOP", 0.0, 2.6, 0.026, 0.09, "VN_Blanc")
        else:
            b.plaque(0.095, 0, 2.6, 0.30, cotes, "VN_Blanc", angle, ep=0.002)
            if nom == "PANNEAU_ROND":                       # limitation à 50
                _texte(b, "50", 0.0, 2.6, 0.03, 0.097, "VN_Metal_Fonce")
            else:                                           # danger
                _texte(b, "!", 0.0, 2.55, 0.03, 0.097, "VN_Metal_Fonce")
        sortie[nom] = b.objet(nom, coll)
    b = _Bm()                                               # corbeille de rue sur son pied
    b.cylindre(0, 0, -0.1, 0.5, 0.04, "VN_Metal_Fonce", cotes=6)
    b.cylindre(0, 0, 0.45, 1.05, 0.26, "VN_Vert_Mobilier", cotes=10)
    sortie["CORBEILLE"] = b.objet("CORBEILLE", coll)
    b = _Bm()                                               # conteneur à ordures
    b.boite(-0.35, -0.6, 0.0, 0.35, 0.6, 1.1, "VN_Vert_Mobilier")
    b.boite(-0.4, -0.62, 1.1, 0.4, 0.62, 1.18, "VN_Metal_Fonce")
    sortie["CONTENEUR"] = b.objet("CONTENEUR", coll)
    b = _Bm()
    b.cylindre(0, 0, -0.2, 1.0, 0.08, "VN_Metal_Fonce", cotes=8)
    sortie["POTELET"] = b.objet("POTELET", coll)
    b = _Bm()                                               # bloc de béton (séparateur)
    k = b.mat("VN_Beton")
    pts = [(-0.35, -1.0, 0), (0.35, -1.0, 0), (0.35, 1.0, 0), (-0.35, 1.0, 0), (-0.18, -1.0, 0.8), (0.18, -1.0, 0.8),
           (0.18, 1.0, 0.8), (-0.18, 1.0, 0.8)]
    v = [b.bm.verts.new(p) for p in pts]
    for f in ((0, 3, 2, 1), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)):
        b.bm.faces.new([v[i] for i in f]).material_index = k
    sortie["BLOC"] = b.objet("BLOC", coll)
    b = _Bm()                                               # banc
    b.boite(-0.25, -0.9, 0.42, 0.2, 0.9, 0.48, "VN_Bois")
    b.boite(-0.28, -0.9, 0.5, -0.22, 0.9, 0.9, "VN_Bois")
    for y in (-0.75, 0.75):
        b.boite(-0.25, y - 0.04, 0.0, 0.2, y + 0.04, 0.42, "VN_Metal_Fonce")
    sortie["BANC"] = b.objet("BANC", coll)
    b = _Bm()                                               # poteau d'incendie à la française (juges du 06/11 : plus de borne
    b.cylindre(0, 0, -0.1, 0.08, 0.15, "VN_Metal_Fonce", cotes=12)   # trapue « américaine ») : colonne rouge de 1,15 m, collerette,
    b.cylindre(0, 0, 0.08, 1.0, 0.1, "VN_Rouge", cotes=12)           # chapeau bombé, bande blanche, deux prises latérales
    b.cylindre(0, 0, 0.86, 0.9, 0.103, "VN_Blanc", cotes=12)
    b.cylindre(0, 0, 1.0, 1.05, 0.125, "VN_Rouge", cotes=12)
    b.cylindre(0, 0, 1.05, 1.15, 0.115, "VN_Rouge", cotes=12, r1=0.03)
    for y in (-1, 1):
        b.boite(-0.035, 0.08 * y - 0.035 + 0.035 * y, 0.62, 0.035, 0.08 * y + 0.035 + 0.035 * y, 0.69, "VN_Rouge")
    sortie["BORNE"] = b.objet("BORNE", coll)
    b = _Bm()                                               # abribus : toit, paroi de verre au fond, montants
    b.boite(-0.9, -2.2, 2.5, 0.9, 2.2, 2.62, "VN_Metal_Fonce")
    b.boite(-0.85, -2.1, 0.1, -0.8, 2.1, 2.5, "VN_Verre")
    for y in (-2.1, 2.1):
        b.boite(-0.9, y - 0.05, 0.0, -0.8, y + 0.05, 2.5, "VN_Metal_Fonce")
        b.boite(-0.85, y - 0.03, 0.1, 0.6, y + 0.03, 2.5, "VN_Verre")
    b.boite(-0.6, -1.5, 0.42, -0.25, 1.5, 0.48, "VN_Metal_Fonce")
    sortie["ABRIBUS"] = b.objet("ABRIBUS", coll)
    b = _Bm()                                               # barrière de quai (2 m)
    for y in (-1.0, 1.0):
        b.boite(-0.04, y - 0.04, -0.1, 0.04, y + 0.04, 1.1, "VN_Vert_Mobilier")
    b.boite(-0.04, -1.0, 1.0, 0.04, 1.0, 1.1, "VN_Vert_Mobilier")
    b.boite(-0.03, -1.0, 0.45, 0.03, 1.0, 0.52, "VN_Vert_Mobilier")
    sortie["BARRIERE"] = b.objet("BARRIERE", coll)
    b = _Bm()
    b.boite(-0.22, -0.22, 0.0, 0.22, 0.22, 0.04, "VN_Orange")
    b.cylindre(0, 0, 0.04, 0.75, 0.16, "VN_Orange", cotes=10, r1=0.03)
    sortie["CONE"] = b.objet("CONE", coll)
    b = _Bm()                                               # terrasse : 2 tables, 6 chaises, un parasol, 3 clients assis
    C.MATIERES.update({"VN_Toile_Terrasse": ("#B8342A", 0.85, 0.0), "VN_Creme": ("#EFE6D2", 0.8, 0.0),
                       "VN_Client_1": ("#2F4E7A", 0.8, 0.0), "VN_Client_2": ("#D9D2C4", 0.8, 0.0),
                       "VN_Client_3": ("#7A3B34", 0.8, 0.0), "VN_Peau_T": ("#C99A72", 0.6, 0.0)})
    for k, y in enumerate((-1.25, 1.25)):
        b.cylindre(0, y, 0.0, 0.72, 0.04, "VN_Metal_Fonce", cotes=6)
        b.cylindre(0, y, 0.72, 0.75, 0.36, "VN_Creme", cotes=12)
        for sx in (-1, 1):
            cx = sx * 0.6
            b.boite(cx - 0.2, y - 0.2, 0.42, cx + 0.2, y + 0.2, 0.46, "VN_Bois")
            b.boite(cx + sx * 0.18 - 0.03, y - 0.2, 0.46, cx + sx * 0.18 + 0.03, y + 0.2, 0.86, "VN_Bois")
            for py in (-0.17, 0.17):
                b.boite(cx - 0.02, y + py - 0.02, 0.0, cx + 0.02, y + py + 0.02, 0.42, "VN_Metal_Fonce")
            if (k, sx) != (1, 1):                           # un client assis, tourné vers la table
                vet = ("VN_Client_1", "VN_Client_2", "VN_Client_3")[(k * 2 + (sx + 1) // 2) % 3]
                b.boite(cx - 0.17, y - 0.17, 0.46, cx + 0.17, y + 0.17, 0.62, vet)              # cuisses
                b.boite(cx + sx * 0.05 - 0.13, y - 0.19, 0.6, cx + sx * 0.05 + 0.13, y + 0.19, 1.1, vet)   # torse
                b.cylindre(cx + sx * 0.04, y, 1.1, 1.36, 0.1, "VN_Peau_T", cotes=8, r1=0.085)          # tête
                b.boite(cx - sx * 0.12 - 0.05, y - 0.15, 0.05, cx - sx * 0.12 + 0.05, y + 0.15, 0.47, "VN_Metal_Fonce")  # jambes
    b.cylindre(0, 0, 0.0, 2.5, 0.035, "VN_Metal_Fonce", cotes=6)
    b.boite(-1.3, -1.3, 2.45, 1.3, 1.3, 2.55, "VN_Toile_Terrasse")
    sortie["TERRASSE"] = b.objet("TERRASSE", coll)
    # 07/11 (session casse, vitres cassables) : la plaque « verre brisé », 1 x 1 m, centrée, dans le plan YZ, face vers +X ; posée
    # et étirée sur la vitre cassée (HISM de la casse) ; texture facades.verre_brise ; rien ne l'utilise dans Mobilier_VilleNeuve.csv
    import batiments as Bt
    me_v = bpy.data.meshes.new("VN_Mob_Verre_brise")
    me_v.from_pydata([(0.0, -0.5, -0.5), (0.0, 0.5, -0.5), (0.0, 0.5, 0.5), (0.0, -0.5, 0.5)], [], [(0, 1, 2, 3)])
    uv = me_v.uv_layers.new(name="UVMap")
    for i, (u_, v_) in enumerate(((0.0, 0.0), (1.0, 0.0), (1.0, 1.0), (0.0, 1.0))):
        uv.data[i].uv = (u_, v_)
    me_v.materials.append(C.matiere(Bt._mat("T_VerreBrise")))
    ob_v = bpy.data.objects.new(me_v.name, me_v)
    ob_v.location = (0, 0, -500)
    coll.objects.link(ob_v)
    sortie["VERRE_BRISE"] = ob_v
    # modèles BlendSwap (Objets3D.csv, rôle « mobilier » : lampadaire à la française, scooter, barrière Vauban) ; ils remplacent
    # le modèle fait ici du même nom
    for nom in O3.noms("mobilier"):
        if nom in sortie:
            ancien = sortie.pop(nom)
            me_ = ancien.data
            bpy.data.objects.remove(ancien, do_unlink=True)
            bpy.data.meshes.remove(me_)
        sortie[nom] = O3.modele_nomme(nom, "mobilier", "VN_Mob_", coll)
    return sortie


# ---------------------------------------------------------------- les emplacements

def _quartier(plan, p):
    q = next((qq for qq in plan.quartiers if P.dans_polygone(p, qq["poly"])), None)
    return q["type"] if q else None


def MOBILIER_3D():
    import objets3d as O3
    return O3.noms("mobilier")


def CIVILS():
    import objets3d as O3
    return O3.noms("civil")


def emplacements(plan, r, boites, lieux):
    rng = random.Random(91)
    rng_s9 = random.Random(1112)
    zones = [(c, rr) for c, rr in F.zones_carrefours(plan, 2.0, 14.0)]
    sortie = []       # (type, x, y, z, lacet, troncon)

    def le_long(t, genre, d, pas, depart, lacet_vers_route=True):
        ligne = P.decaler(t.points, d)
        s = P.longueurs(ligne)
        k = depart
        while k < s[-1]:
            p = F._point_a(ligne, s, k)
            q = F._point_a(ligne, s, min(s[-1], k + 1.0))
            k += pas
            if any(P.dist(p, c) < rr for c, rr in zones):
                continue
            ux, uy = q[0] - p[0], q[1] - p[1]
            n = math.hypot(ux, uy) or 1.0
            ux, uy = ux / n, uy / n
            # le +x local du modèle regarde l'axe de la route : perpendiculaire à la ligne, du côté de l'axe (relecture du 05/11)
            gx, gy = uy, -ux                       # gauche du sens de marche (comme plan.decaler)
            vx, vy = (-gx, -gy) if d > 0 else (gx, gy)
            lacet = math.degrees(math.atan2(vy, vx)) if lacet_vers_route else math.degrees(math.atan2(uy, ux))
            sortie.append((genre, p[0], p[1], lacet, t))

    for t in plan.troncons:
        if t.niveau not in ("SOL", "PONT"):
            continue
        ty = t.type
        if t.nom == RUE_TEMOIN:
            # 14/11 (chef, consigne §22, image 3) : la rue témoin en pente : bornes noires serrées au bord du trottoir,
            # lampadaires sur pied, corbeilles, scooters garés le long du trottoir ; pas d'encombrants
            bord = ty.chaussee / 2
            # bornes et lampadaires : les pièces de S19 (bornes noires à boule, lampadaire à lanterne), posées par
            # facades_kit.mobilier_temoin ; ici les corbeilles et le scooter
            for cote in (1, -1):
                le_long(t, "CORBEILLE", cote * (bord + 0.6), 80.0, 40.0 + (30.0 if cote < 0 else 0.0))
            le_long(t, "SCOOTER", bord + 0.7, 70.0, 22.0, lacet_vers_route=False)
            continue
        if ty.nom == "AUTOROUTE":
            continue
        if ty.nom == "PETITE_RUE":
            # 25/12 (TM6) : trottoir de 3 m : lampadaires et objets en quinconce, d'un côté puis de l'autre ; rien de large
            bord = ty.chaussee / 2
            for cote in (1, -1):
                le_long(t, "LAMPADAIRE", cote * (bord + 0.6), 44.0, 6.0 + (22.0 if cote < 0 else 0.0))
                le_long(t, "CORBEILLE", cote * (bord + ty.bord * 0.85), 70.0, 20.0 + (35.0 if cote < 0 else 0.0))
                le_long(t, "CONTENEUR", cote * (bord + ty.bord - 0.7), 95.0, 40.0 + (45.0 if cote < 0 else 0.0))
                le_long(t, "POTELET", cote * (bord + 0.35), 2.6, 1.3)
                le_long(t, "SCOOTER", cote * (bord + 1.0), 63.0, 14.0 + (30.0 if cote < 0 else 0.0))
                le_long(t, "CIVIL", cote * (bord + ty.bord * rng.uniform(0.45, 0.65)), rng.uniform(12.0, 18.0),
                        rng.uniform(2.0, 9.0), lacet_vers_route=False)
            continue
        if ty.nom not in ROUTES_DE_VILLE:
            continue
        bord = ty.chaussee / 2
        for cote in (1, -1):
            le_long(t, "LAMPADAIRE", cote * (bord + 0.7), PAS["LAMPADAIRE"], DEPART["LAMPADAIRE"] + (16 if cote < 0 else 0))
            le_long(t, "CORBEILLE", cote * (bord + ty.bord * 0.85), PAS["CORBEILLE"], DEPART["CORBEILLE"])
            le_long(t, "BORNE", cote * (bord + 0.5), PAS["BORNE"], DEPART["BORNE"] + (30 if cote < 0 else 0))
            if ty.nom in GRANDES:
                le_long(t, "BANC", cote * (bord + ty.bord * 0.85), PAS["BANC"], DEPART["BANC"], lacet_vers_route=True)
            if ty.nom in ("AVENUE", "BOULEVARD") and cote > 0:
                # 13/11 : au fond du trottoir (avant : 0,55 du trottoir, à 1,9 m de la ligne des lampadaires : la voiture de
                # l'essai de casse heurtait l'abribus et quittait la rangée ; une vraie rue garde le bord du trottoir dégagé)
                le_long(t, "ABRIBUS", cote * (bord + ty.bord * 0.72), PAS["ABRIBUS"], DEPART["ABRIBUS"])
            le_long(t, "CONTENEUR", cote * (bord + ty.bord * 0.85), PAS["CONTENEUR"], DEPART["CONTENEUR"] + (25 if cote > 0 else 0))
            le_long(t, "BLOC", cote * (bord + 0.8), PAS["BLOC"], DEPART["BLOC"])   # le long de la bordure
            le_long(t, "POTELET", cote * (bord + 0.45), 2.6, 1.3)
            le_long(t, "TERRASSE", cote * (bord + ty.bord - 1.7), 19.0, 9.0 + (6 if cote < 0 else 0))
            if ty.nom in ("AVENUE", "BOULEVARD"):
                le_long(t, "JARDINIERE", cote * (bord + 2.1), 52.0, 30.0 + (14 if cote < 0 else 0))
            if ty.nom in ("RUE", "AVENUE"):
                le_long(t, "ARCEAU_VELO", cote * (bord + ty.bord * 0.85), PAS_ARCEAU_M, DEPART_ARCEAU_M + (20 if cote < 0 else 0))
            # scooters garés en épi au bord du trottoir, l'avant vers la chaussée (BlendSwap, 06/11)
            le_long(t, "SCOOTER", cote * (bord + 1.0), 41.0, 17.0 + (9 if cote < 0 else 0))
            # civils immobiles au milieu du trottoir, dans le sens de la rue (juges du tour 14 : « de la vie »)
            le_long(t, "CIVIL", cote * (bord + ty.bord * rng.uniform(0.35, 0.6)), rng.uniform(8.0, 13.0),
                    rng.uniform(2.0, 9.0), lacet_vers_route=False)
    # filtres par quartier : potelets au centre, blocs dans la Cité, conteneurs hors du centre ancien
    gardes = []
    for g, x, y, lacet, t in sortie:
        q = _quartier(plan, (x, y))
        if g == "POTELET" and (q not in ("CENTRE", "CITE") or rng.random() < 0.55):
            continue
        if g == "BLOC" and (q != "CITE" or rng.random() < 0.4):
            continue
        if g == "CONTENEUR" and q not in ("CITE", "RESIDENTIEL", "COMMERCES", "ACTIVITES"):
            continue
        if g == "BANC" and q in ("PORT", "ACTIVITES", "COMMERCES"):
            continue
        if g == "JARDINIERE" and q not in ("CENTRE", "AFFAIRES", "RESIDENTIEL"):
            continue
        if g == "ARCEAU_VELO" and q not in ("CENTRE", "AFFAIRES", "COMMERCES"):
            continue
        if g == "SCOOTER":
            if "SCOOTER" not in MOBILIER_3D() or rng.random() > {"CITE": 0.6, "CENTRE": 0.5, "COMMERCES": 0.4,
                                                                 "RESIDENTIEL": 0.3}.get(q, 0.0):
                continue
            lacet = lacet + rng.uniform(-25.0, 25.0)
        if g == "CIVIL":
            variantes = CIVILS()
            vivant = {"CENTRE": 0.85, "AFFAIRES": 0.6, "COMMERCES": 0.45, "CITE": 0.5, "RESIDENTIEL": 0.3}
            if not variantes or rng.random() > vivant.get(q, 0.15):
                continue
            g = rng.choice(variantes)
            lacet = lacet + (180.0 if rng.random() < 0.5 else 0.0)
        if g == "TERRASSE":
            # le trottoir est souvent hors des polygones des quartiers : le centre doit être à 8 m d'un côté
            centre_ = q == "CENTRE" or any(_quartier(plan, (x + 8 * a_, y + 8 * b_)) == "CENTRE"
                                           for a_, b_ in ((1, 0), (-1, 0), (0, 1), (0, -1)))
            if not centre_ or rng.random() < 0.5:
                continue
        if g in VARIANTES_S9:
            neuf, ou, part = VARIANTES_S9[g]
            if q in ou and rng_s9.random() < part:
                g = neuf
        gardes.append((g, x, y, lacet, t))
    gardes += _ruelles(plan, zones)
    gardes += _herbes(plan, zones)
    # carrefours : feux aux grands, panneaux aux autres (un par branche, à droite en arrivant)
    # S9 (11/11) : ordre fixé (les noms des branches venaient d'un ensemble : la forme des panneaux changeait d'une construction à
    # l'autre)
    for c, noms, *_ in sorted(plan.carrefours, key=lambda k: (round(k[0][0], 2), round(k[0][1], 2))):
        ts = [plan.par_nom[n] for n in sorted(noms)]
        if any(tt.niveau not in ("SOL", "PONT") or tt.type.nom not in ROUTES_DE_VILLE | {"ROUTE", "LACET"} for tt in ts):
            continue
        grand = sum(1 for tt in ts if tt.type.nom in GRANDES) >= 2 or any(tt.type.nom == "BOULEVARD" for tt in ts)
        for tt in ts:
            i = min(range(len(tt.points)), key=lambda k: P.dist(c, tt.points[k]))
            for sens in (1, -1):
                j = i + sens * 1
                if not 0 <= j < len(tt.points):
                    continue
                # on recule depuis le carrefour le long de la branche
                ux, uy = tt.points[j][0] - c[0], tt.points[j][1] - c[1]
                nu = math.hypot(ux, uy) or 1
                ux, uy = ux / nu, uy / nu
                largeur_max = max(o.type.chaussee for o in ts)
                recul = largeur_max / 2 + 3.0
                # à droite en arrivant au carrefour (on arrive dans le sens -u) : droite de -u
                gx, gy = uy, -ux            # gauche de u (sens de la décaler de plan.py) = droite de -u
                d = tt.type.chaussee / 2 + 0.8
                p = (c[0] + ux * recul + gx * d, c[1] + uy * recul + gy * d)
                lacet = math.degrees(math.atan2(-uy, -ux)) + 180.0   # la face du feu regarde les voitures qui arrivent
                if grand:
                    gardes.append(("FEU", p[0], p[1], lacet, tt))
                else:
                    genre = rng.choice(("PANNEAU_TRIANGLE", "PANNEAU_TRIANGLE", "PANNEAU_OCTOGONE", "PANNEAU_ROND"))
                    gardes.append((genre, p[0], p[1], lacet, tt))
    # barrières en haut des quais : le long des murs du lit, côté terre
    gardes += _barrieres(plan, r)
    # les mêmes interdits que les arbres (chaussées, bâtiments, lieux), sans l'eau pour ce qui est posé sur un pont
    inter = V.Interdits(plan, r, boites, lieux, marge=0.4)
    inter.demi = np.array([d - 1.2 + 0.15 for d in inter.demi])          # au bord du trottoir : 15 cm de la chaussée
    xy = [(x, y) for _, x, y, _, _ in gardes]
    ok = inter.libres(xy)
    sur_pont = [t is not None and t.niveau == "PONT" for *_, t in gardes]
    if any(sur_pont):
        inter2 = V.Interdits(plan, r, boites, lieux, marge=0.4)
        inter2.demi = inter.demi
        inter2.eaux = []
        idx = [k for k, sp in enumerate(sur_pont) if sp]
        ok2 = inter2.libres([xy[k] for k in idx])
        for k, bon in zip(idx, ok2):
            ok[k] = bon
    finaux = []
    vus = {}
    loc = S.Localisateur(r)
    for (g, x, y, lacet, t), bon in zip(gardes, ok):
        if not bon or loc.sur_chaussee((x, y)):
            continue                                # jamais sur l'asphalte (arrondis des carrefours compris)
        cle = (round(x / 1.2), round(y / 1.2))
        if cle in vus:
            continue
        vus[cle] = g
        z = plan.relief.hauteur((x, y)) + S.H_TROTTOIR
        finaux.append((g, x, y, z, lacet))
    finaux += _terre_pleins(plan, loc, zones)
    # une terrasse (5 x 3 m) ne touche aucun autre objet
    larges = {"TERRASSE": 3.2, "JARDINIERE": 3.6}           # (et une jardinière de 6 m non plus)
    autres = [(x, y) for g, x, y, _, _ in finaux if g not in larges]
    finaux = [o for o in finaux if o[0] not in larges or not any(math.hypot(o[1] - x, o[2] - y) < larges[o[0]] for x, y in autres)]
    # un scooter ne touche aucun objet (1,6 m ; 3,5 m d'une terrasse ou d'une jardinière)
    autres_s = [(g, x, y) for g, x, y, _, _ in finaux if g != "SCOOTER"]
    finaux = [o for o in finaux if o[0] != "SCOOTER" or
              not any(math.hypot(o[1] - x, o[2] - y) < (3.5 if g in larges else 1.6) for g, x, y in autres_s)]
    # barrières Vauban devant chaque commissariat : 2 de chaque côté de la porte (08.2, 10/12 : la porte avant s'ouvre, passage
    # de 4,9 m au milieu), à 2,2 m de la façade (batiments.DERNIER["commissariats"])
    if "BARRIERE_VAUBAN" in MOBILIER_3D():
        import batiments as B
        for b, (fx, fy) in B.DERNIER.get("commissariats", []):
            ax, ay = -fy, fx
            for k in (-1.5, 1.5):
                x = b.x + fx * (b.profondeur / 2 + 2.2) + ax * 2.45 * k
                y = b.y + fy * (b.profondeur / 2 + 2.2) + ay * 2.45 * k
                finaux.append(("BARRIERE_VAUBAN", x, y, plan.relief.hauteur((x, y)) + S.H_TROTTOIR,
                               math.degrees(math.atan2(fy, fx))))
    # un civil ne touche aucun objet (1,3 m ; 3,5 m d'une terrasse ou d'une jardinière)
    choses = [(g, x, y) for g, x, y, _, _ in finaux if not g.startswith("CIVIL")]
    finaux = [o for o in finaux if not o[0].startswith("CIVIL") or
              not any(math.hypot(o[1] - x, o[2] - y) < (3.5 if g in larges else 1.3) for g, x, y in choses)]
    return finaux


def _distributeurs():
    """Les distributeurs de billets déjà posés (Data/VilleNeuve/Distributeurs_VilleNeuve.csv, posé après la maquette par
    distributeurs.py) : S9 ne met rien devant leur écran."""
    chemin = os.path.join(P.DATA, "Distributeurs_VilleNeuve.csv")
    if not os.path.exists(chemin):
        return []
    with open(chemin, newline="", encoding="utf-8") as f:
        return [(float(l["x_m"]), float(l["y_m"])) for l in csv.DictReader(f)]


def _ruelles(plan, zones):
    """S9 : encombrants des ruelles (sacs, cartons, caisses, poubelles, bacs), hors des carrefours ; filtrés ensuite comme le reste
    (jamais sur la chaussée ni dans un bâtiment)."""
    rng = random.Random(1113)
    atm = _distributeurs()
    genres = [g for g, _ in ENCOMBRANTS]
    poids = [w for _, w in ENCOMBRANTS]
    sortie = []
    for t in plan.troncons:
        if t.niveau != "SOL" or t.type.nom not in ("RUELLE", "RUE", "PETITE_RUE") or t.nom == RUE_TEMOIN:
            continue                                        # 14/11 : rien d'encombrant dans la rue témoin (image 3)
        ty = t.type
        ruelle = ty.nom == "RUELLE"
        # rues de la cité, des activités et du port : un tas tous les 60 à 100 m, contre les façades (GTA V : Davis, Strawberry)
        pas = (10.0, 18.0) if ruelle else (60.0, 100.0)
        d = ty.chaussee / 2 + (ty.bord * 0.5 if ruelle else ty.bord - 0.6)
        lignes = {c: P.decaler(t.points, c * d) for c in (1, -1)}
        longueurs = {c: P.longueurs(l) for c, l in lignes.items()}
        k = rng.uniform(4.0, 12.0)
        cote = 1
        while k < longueurs[1][-1] - 4.0:
            if not ruelle and _quartier(plan, F._point_a(lignes[1], longueurs[1], k)) not in ("CITE", "ACTIVITES", "PORT"):
                k += rng.uniform(*pas)
                continue
            if rng.random() < 0.7:
                cote = -cote
            ligne, s = lignes[cote], longueurs[cote]
            for _ in range(rng.randint(2, 4)):
                kk = min(max(0.5, k + rng.uniform(-2.5, 2.5)), s[-1] - 0.5)
                p = F._point_a(ligne, s, kk)
                if any(P.dist(p, c) < rr for c, rr in zones):
                    continue
                q = F._point_a(ligne, s, min(s[-1], kk + 1.0))
                ux, uy = q[0] - p[0], q[1] - p[1]
                n = math.hypot(ux, uy) or 1.0
                gx, gy = uy / n, -ux / n
                vx, vy = (-gx, -gy) if cote > 0 else (gx, gy)          # +x local vers l'axe de la ruelle
                g = rng.choices(genres, weights=poids)[0]
                lacet = math.degrees(math.atan2(vy, vx)) if g == "CONTENEUR" else rng.uniform(0.0, 360.0)
                if any(P.dist(p, a) < 3.0 for a in atm):
                    continue                                # rien devant l'écran d'un distributeur (T06d)
                sortie.append((g, p[0], p[1], lacet, t))
            k += rng.uniform(*pas)
    return sortie


def _herbes(plan, zones):
    """S9 : herbes folles au pied des façades (City Streets) dans les rues de la cité, des activités, du port et du village, une
    touffe tous les 10 à 20 m d'un côté ou de l'autre (tirage à part, graine 1115) ; on les traverse (aucune casse)."""
    import packs as PK
    if "VN_Mob_Herbe_rue" not in PK.lire():
        return []
    rng = random.Random(1115)
    sortie = []
    atm = _distributeurs()
    for t in plan.troncons:
        if t.niveau != "SOL" or t.type.nom not in ("RUE", "PETITE_RUE", "RUELLE", "AVENUE"):
            continue
        ty = t.type
        for cote in (1, -1):
            ligne = P.decaler(t.points, cote * (ty.chaussee / 2 + ty.bord - 0.25))
            s_ = P.longueurs(ligne)
            k = rng.uniform(2.0, 10.0)
            while k < s_[-1] - 2.0:
                p = F._point_a(ligne, s_, k)
                k += rng.uniform(10.0, 20.0)                # S9 (images/s) : une touffe tous les 10 à 20 m
                if any(P.dist(p, c) < rr for c, rr in zones) or _quartier(plan, p) not in ("CITE", "ACTIVITES", "PORT", "VILLAGE"):
                    continue
                if any(P.dist(p, a) < 3.0 for a in atm):
                    continue                                # rien devant l'écran d'un distributeur (T06d)
                sortie.append(("HERBE_RUE", p[0], p[1], rng.uniform(0.0, 360.0), t))
    return sortie


def _terre_pleins(plan, loc, zones):
    """Lampadaires doubles tous les 33 m au milieu des terre-pleins des avenues et boulevards (au moins 2 m de large), à mi-chemin
    entre deux platanes du terre-plein (posés tous les 11 m à partir de 5,5 m : vegetation.PAS_ALIGNEMENT_M), seulement là où le
    terre-plein existe de part et d'autre (à 0,8 m) : le terre-plein est un ouvrage posé sur la chaussée (formes.terre_pleins), le
    sol dessous est de l'asphalte ; jamais près d'un carrefour."""
    sortie = []
    for t in plan.troncons:
        if t.niveau != "SOL" or t.type.nom not in GRANDES or t.type.terre_plein < 2.0:
            continue
        zones_t = F.zones_carrefours(plan, F.MARGE_TERRE_PLEIN_M, F.LOIN_CARREFOUR_TERRE_PLEIN_M, sauf=t.nom)
        tous = 0.0 if t.type.nom == "PERIPH" else F.TROUEE_TOUS_M
        rubans = F.morceaux_terre_plein(t.points, t.type.terre_plein, zones_t, trouee_tous_m=tous)
        s = P.longueurs(t.points)
        k = 33.0
        while k < s[-1] - 8:
            p = F._point_a(t.points, s, k)
            q = F._point_a(t.points, s, min(s[-1], k + 1.0))
            k += 33.0
            if any(P.dist(p, c) < r_ + 6.0 for c, r_ in zones):
                continue
            ux, uy = q[0] - p[0], q[1] - p[1]
            n = math.hypot(ux, uy) or 1.0
            gx, gy = -uy / n, ux / n
            bons = all(any(P.dans_polygone((p[0] + gx * e, p[1] + gy * e), rb) for rb in rubans) for e in (-0.8, 0.0, 0.8))
            if not bons:
                continue
            z = t.z_au_point(p, plan.relief) + S.H_TERRE_PLEIN
            sortie.append(("LAMPADAIRE_DOUBLE", p[0], p[1], z, math.degrees(math.atan2(gy, gx))))
    return sortie


def _le_long_de(ligne, pas=2.0):
    """Pièces de barrière (2 m) le long d'une ligne : (x, y, lacet) ; la barrière court selon y local."""
    s = P.longueurs(ligne)
    sortie, k = [], 1.0
    while k < s[-1]:
        p = F._point_a(ligne, s, k)
        q = F._point_a(ligne, s, min(s[-1], k + 1.0))
        k += pas
        sortie.append((p[0], p[1], math.degrees(math.atan2(q[1] - p[1], q[0] - p[0])) - 90.0))
    return sortie


def _barrieres(plan, r):
    """Barrières partout où l'on peut tomber dans l'eau (relecture du 05/11) : haut des quais du fleuve, bords de l'île, côte
    (sauf la plage, où l'on descend en roulant), bord du lac."""
    fl = plan.fleuve
    pieces = []
    for cote in (1, -1):
        pieces += [(x, y, l) for x, y, l in _le_long_de(fl.berge(cote, 0.6))
                   if not plan.relief.dans_mer((x, y)) and not plan.relief.dans_lac((x, y), 5)]
        ile = [P.decaler(fl.ligne[max(0, i - 1):i + 2], cote * (fl.ile(fl.s[i]) / 2 - 0.6))[min(i, 1)]
               for i in range(len(fl.ligne)) if fl.ile(fl.s[i]) > 2.0]
        if len(ile) > 2:
            pieces += _le_long_de(ile)
    plages = [q["poly"] for q in plan.quartiers if q["type"] == "PLAGE"]
    for mer, _ in plan.relief.mers:
        for a, b in zip(mer, mer[1:] + mer[:1]):
            if P.sur_bord_sol(a, b):
                continue
            ux, uy = b[0] - a[0], b[1] - a[1]
            n = math.hypot(ux, uy) or 1.0
            nx, ny = -uy / n, ux / n
            m = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2)
            if plan.relief.dans_mer((m[0] + nx, m[1] + ny)):
                nx, ny = -nx, -ny                   # vers la terre
            ligne = [(a[0] + nx * 0.6, a[1] + ny * 0.6), (b[0] + nx * 0.6, b[1] + ny * 0.6)]
            pieces += [(x, y, l) for x, y, l in _le_long_de(P.densifier(ligne, 2.0))
                       if not any(P.dans_polygone((x, y), q) or P.distance_polygone((x, y), q) < 3 for q in plages)]
    for c, ns, eo, _ in plan.relief.lacs():
        tour = [(c[0] + (ns + 0.6) * math.cos(2 * math.pi * k / 400), c[1] + (eo + 0.6) * math.sin(2 * math.pi * k / 400))
                for k in range(401)]
        pieces += _le_long_de(tour)
    return [("BARRIERE", x, y, l, None) for x, y, l in pieces]


# ---------------------------------------------------------------- dans Blender et dans le tableau

def instancier(objets, coll, coll_modeles):
    mods = modeles(coll_modeles)
    for nom, modele_ob in mods.items():
        liste = [o for o in objets if o[0] == nom]
        if not liste:
            continue
        me = bpy.data.meshes.new(f"VN_Mobilier_{nom.capitalize()}_points")
        me.from_pydata([C.vers_blender(x, y, z) for _, x, y, z, _ in liste], [], [])
        rot = me.attributes.new("rot", "FLOAT_VECTOR", "POINT")
        rot.data.foreach_set("vector", np.array([(0, 0, -math.radians(l)) for *_, l in liste]).ravel())
        ech = me.attributes.new("echelle", "FLOAT", "POINT")
        ech.data.foreach_set("value", np.ones(len(liste)))
        ob = bpy.data.objects.new(f"VN_Mobilier_{nom.capitalize()}", me)
        coll.objects.link(ob)
        mod = ob.modifiers.new("Mobilier", "NODES")
        mod.node_group = V._groupe_instances(modele_ob)
    return mods


def ecrire_csv(objets, chemin):
    with open(chemin, "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(["Name", "type", "x_m", "y_m", "z_m", "lacet_deg"])
        for k, (g, x, y, z, l) in enumerate(objets):
            w.writerow([f"{g}_{k:05d}", g, round(x, 2), round(y, 2), round(z, 2), round(l % 360, 1)])


def halos(objets, coll_modeles):
    """La nuit, une flaque de lumière chaude de 7 m de rayon sous la tête de chaque lampadaire (disque plat, M_VN_Halo ; juges du
    06/11 : « lumière au sol sous les lampadaires »). Écrit halos.csv (instances VN_Halo_Sol)."""
    C.MATIERES["VN_Halo"] = ("#FFB060", 0.9, 0.0)
    n = 24
    som = [(0.0, 0.0, 0.0)] + [(7.0 * math.cos(2 * math.pi * k / n), 7.0 * math.sin(2 * math.pi * k / n), 0.0) for k in range(n)]
    faces = [(0, k % n + 1, (k + 1) % n + 1) for k in range(n)]
    uv = [[(0.5 + som[i][0] / 14.0, 0.5 + som[i][1] / 14.0) for i in f] for f in faces]
    ob = C.maillage("VN_Halo_Sol", som, faces, [0] * n, ["VN_Halo"], coll_modeles, uv=uv, lisse=False)
    ob.location = (0, 0, -560)
    lignes = []
    for g, x, y, z, l in objets:
        if g not in ("LAMPADAIRE", "LAMPADAIRE_DOUBLE", "LAMPADAIRE_MODERNE"):
            continue
        a = math.radians(l)
        bras = 1.4 if g == "LAMPADAIRE_MODERNE" else 4.4     # S9 : lampadaire moderne (Mega Street Props x 1,5) : bras de 1,4 m
        for s in ((1, -1) if g == "LAMPADAIRE_DOUBLE" else (1,)):
            z_sol = z - (S.H_TERRE_PLEIN if g == "LAMPADAIRE_DOUBLE" else 0.0)
            # la tête des lampadaires du pack City Streets est à 4,4 m du mât (Data/VilleNeuve/Packs.csv)
            lignes.append((x + s * math.cos(a) * bras, y + s * math.sin(a) * bras, z_sol + 0.03, l))
    with open(os.path.join(C.SORTIE, "halos.csv"), "w", newline="", encoding="utf-8") as f:
        f.write("type,x_m,y_m,z_m,lacet_deg,echelle\n")
        for x, y, z, l in lignes:
            f.write(f"SOL,{round(x, 2)},{round(y, 2)},{round(z, 3)},{round(l, 1)},1.0\n")
    return len(lignes)


def details_du_sol(plan, coll_modeles):
    """Usure des chaussées (juges du 06/11) : plaques d'égout au milieu des voies tous les ~45 m, rustines d'asphalte plus sombre
    par endroits ; disques et rectangles plats posés 1 cm au-dessus de la chaussée, sans collision (details.csv, VN_Detail_*)."""
    import random as _r
    rng = _r.Random(515)
    C.MATIERES.update({"VN_Fonte": ("#2E2D2B", 0.55, 0.6), "VN_Rustine": ("#37383B", 0.88, 0.0)})
    n = 16
    som = [(0.0, 0.0, 0.0)] + [(0.42 * math.cos(2 * math.pi * k / n), 0.42 * math.sin(2 * math.pi * k / n), 0.0) for k in range(n)]
    faces = [(0, k % n + 1, (k + 1) % n + 1) for k in range(n)]
    ob = C.maillage("VN_Detail_Plaque", som, faces, [0] * n, ["VN_Fonte"], coll_modeles, lisse=False)
    ob.location = (0, 0, -580)
    # rustine irrégulière (un carré noir faisait tache : photo 10 du tour 8)
    som = [(-1.4, -0.7, 0.0), (-0.9, -0.95, 0.0), (0.6, -0.85, 0.0), (1.4, -0.55, 0.0), (1.25, 0.6, 0.0), (0.3, 0.92, 0.0),
           (-1.0, 0.8, 0.0), (-1.45, 0.2, 0.0)]
    ob = C.maillage("VN_Detail_Rustine", som, [tuple(range(8))], [0], ["VN_Rustine"], coll_modeles, lisse=False)
    ob.location = (0, 0, -585)
    C.MATIERES["VN_Fleche"] = ("#E6E6E0", 0.6, 0.0)
    # flèche : hampe de 3 m sur 0,22 m, pointe de 1,2 m sur 0,9 m (vers +x)
    som = [(-2.6, -0.11, 0.0), (0.4, -0.11, 0.0), (0.4, 0.11, 0.0), (-2.6, 0.11, 0.0),
           (0.4, -0.45, 0.0), (1.6, 0.0, 0.0), (0.4, 0.45, 0.0)]
    ob = C.maillage("VN_Detail_Fleche", som, [(0, 1, 2, 3), (4, 5, 6)], [0, 0], ["VN_Fleche"], coll_modeles, lisse=False)
    ob.location = (0, 0, -590)
    zones = F.zones_carrefours(plan, 0.0, 15.0)
    lignes = []
    # une flèche dans chaque voie qui arrive à un carrefour, 14 m avant la zone du carrefour (on roule à droite : les voies qui
    # avancent dans le sens du tracé sont à droite, décalage < 0)
    for t in plan.troncons:
        if t.type.nom not in ("RUE", "AVENUE", "BOULEVARD", "QUAI_HAUT") or t.niveau != "SOL":
            continue
        s = P.longueurs(t.points)
        if s[-1] < 60:
            continue
        for bout, sens in ((t.points[-1], 1), (t.points[0], -1)):
            zc = [(c, r_) for c, r_ in zones if P.dist(bout, c) < r_ + 2.0]
            if not zc:
                continue
            k = (s[-1] - (zc[0][1] + 14.0)) if sens > 0 else (zc[0][1] + 14.0)
            if not 5 < k < s[-1] - 5:
                continue
            for voie in range(t.type.voies):
                d = -sens * (t.type.terre_plein / 2 + (voie + 0.5) * t.type.largeur_voie)
                ligne = P.decaler(t.points, d)
                sl = P.longueurs(ligne)
                kk = k * sl[-1] / s[-1]
                p = F._point_a(ligne, sl, kk)
                a = F._point_a(ligne, sl, max(0, kk - 1))
                b = F._point_a(ligne, sl, min(sl[-1], kk + 1))
                lacet = math.degrees(math.atan2(b[1] - a[1], b[0] - a[0])) + (0 if sens > 0 else 180)
                lignes.append(("FLECHE", p[0], p[1], t.z_au_point(p, plan.relief) + 0.013, lacet))
    for t in plan.troncons:
        if t.type.nom not in ("RUE", "AVENUE", "BOULEVARD", "QUAI_HAUT") or t.niveau != "SOL":
            continue
        for voie in range(t.type.voies):
            for cote in (1, -1):
                d = cote * (t.type.terre_plein / 2 + (voie + 0.5) * t.type.largeur_voie)
                ligne = P.decaler(t.points, d)
                s = P.longueurs(ligne)
                k = rng.uniform(10, 40)
                while k < s[-1] - 5:
                    p = F._point_a(ligne, s, k)
                    a = F._point_a(ligne, s, max(0, k - 1))
                    b = F._point_a(ligne, s, min(s[-1], k + 1))
                    k += rng.uniform(35, 70)
                    if any(P.dist(p, c) < r_ for c, r_ in zones):
                        continue
                    z = t.z_au_point(p, plan.relief) + 0.012
                    lacet = math.degrees(math.atan2(b[1] - a[1], b[0] - a[0]))
                    lignes.append(("PLAQUE" if rng.random() < 0.55 else "RUSTINE", p[0], p[1], z, lacet + rng.uniform(-8, 8)))
    with open(os.path.join(C.SORTIE, "details.csv"), "w", newline="", encoding="utf-8") as f:
        f.write("type,x_m,y_m,z_m,lacet_deg,echelle" + chr(10))
        for g, x, y, z, l in lignes:
            f.write(f"{g},{round(x, 2)},{round(y, 2)},{round(z, 3)},{round(l % 360, 1)},{round(rng.uniform(0.8, 1.6), 2) if g == 'RUSTINE' else 1.0}" + chr(10))
    return len(lignes)


def degager_portes(objets):
    """25/12 : rien devant les portes des petits magasins et des planques (2,6 m sur 2,4 m), sauf les passants et l'herbe."""
    import batiments as B
    import devantures as D
    lots = [dict(style=b["style"], lieu=b["lieu"], x_m=b["x"], y_m=b["y"], lacet_deg=b["lacet"], longueur_m=b["longueur"],
                 profondeur_m=b["profondeur"]) for b in B.DERNIER["batiments"] if b["lieu"] and b["style"] in D.TYPES]
    portes = [(s[2][0] / 100, s[2][1] / 100, *s[3]) for s in D.seuils(lots)]

    def gene(o):
        for x, y, dx, dy in portes:
            f, c = -(o[1] - x) * dx - (o[2] - y) * dy, abs(-(o[1] - x) * dy + (o[2] - y) * dx)
            if -0.3 < f < 2.6 and c < 1.2:
                return True
        return False
    return [o for o in objets if o[0] in ("CIVIL", "HERBE_RUE") or not (gene(o) or B.sur_acces(o[1], o[2]))]


def construire(plan, r, boites, lieux, coll, coll_modeles):
    objets = degager_portes(emplacements(plan, r, boites, lieux))
    instancier(objets, coll, coll_modeles)
    ecrire_csv(objets, os.path.join(P.DATA, "Mobilier_VilleNeuve.csv"))
    nb_halos = halos(objets, coll_modeles)
    nb_details = details_du_sol(plan, coll_modeles)
    par = {}
    for o in objets:
        par[o[0]] = par.get(o[0], 0) + 1
    loc = S.Localisateur(r)
    # (les lampadaires doubles sont sur le terre-plein, un ouvrage posé sur l'asphalte)
    sur = sum(1 for g, x, y, _, _ in objets if g != "LAMPADAIRE_DOUBLE" and loc.sur_chaussee((x, y)))
    return {"objets": len(objets), "par_type": par, "sur_chaussee": sur, "halos": nb_halos, "details_du_sol": nb_details}
