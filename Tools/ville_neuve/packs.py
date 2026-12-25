"""S9 decor-ville (11/11) : les maillages des packs du créateur qui remplacent nos modèles ou s'ajoutent à la carte, lus dans
Data/VilleNeuve/Packs.csv (une ligne par variante ; plusieurs lignes du même Name = variantes tirées par la position). Python pur :
le même module tourne dans Unreal (construire.py) et dans les essais (test_packs.py).

Colonnes : Name (nom de nos instances : « VN_Mob_Abribus », « VN_Arbre_Chene_liege »…), maillage (chemin du pack dans Unreal ;
vide pour un FBX fourni à importer), part (poids de la variante), echelle (multiplie l'échelle de l'instance), lacet_deg (ajouté :
le modèle du pack regarde la rue comme le nôtre), collision (vide : comme nos instances ; « boite » : solide), fab_fbx (FBX fourni,
importé dans /Game/Fab_VilleNeuve), taille_m ou hauteur_m (mise à la taille d'un FBX fourni : plus grand côté au sol, ou hauteur),
teinte (couleur d'un FBX fourni), source, note, matieres (FBX fourni dont les textures sont à côté :
« emplacement=opaque|feuillage:couleur.png:normales.png;… »), fin_m (au-delà, l'objet n'est plus dessiné : images/s ;
0 ou vide : toujours), ombre (0 : pas d'ombre).
"""
import csv
import os

ICI = os.path.dirname(os.path.abspath(__file__))
RACINE = os.path.dirname(os.path.dirname(ICI))
FICHIER = os.path.join(RACINE, "Data", "VilleNeuve", "Packs.csv")


def _nombre(v, defaut):
    v = (v or "").strip()
    return float(v) if v else defaut


def deja_importe(fab_fbx):
    """Vrai si ce FBX fourni est déjà dans le projet (Content/Fab_VilleNeuve) : sa source n'est plus nécessaire."""
    nom = os.path.splitext(os.path.basename(fab_fbx))[0]
    nom = nom if nom.startswith("SM_") else "SM_" + nom
    return os.path.exists(os.path.join(RACINE, "Content", "Fab_VilleNeuve", "Modeles", nom, nom + ".uasset"))


def fourni(fab_fbx):
    return os.path.exists(os.path.join(RACINE, fab_fbx)) or deja_importe(fab_fbx)


def lire(chemin=FICHIER):
    """{Name: [variante, …]} ; une variante : dict(maillage, part, echelle, lacet, collision, fab_fbx, taille_m, hauteur_m,
    teinte, source)."""
    sortie = {}
    if not os.path.exists(chemin):
        return sortie
    with open(chemin, newline="", encoding="utf-8") as f:
        for l in csv.DictReader(f):
            nom = (l.get("Name") or "").strip()
            if not nom:
                continue
            v = dict(maillage=(l.get("maillage") or "").strip(), part=_nombre(l.get("part"), 1.0),
                     echelle=_nombre(l.get("echelle"), 1.0), lacet=_nombre(l.get("lacet_deg"), 0.0),
                     collision=(l.get("collision") or "").strip(), fab_fbx=(l.get("fab_fbx") or "").strip(),
                     taille_m=_nombre(l.get("taille_m"), 0.0), hauteur_m=_nombre(l.get("hauteur_m"), 0.0),
                     teinte=(l.get("teinte") or "").strip(), source=(l.get("source") or "").strip(),
                     matieres=matieres_de((l.get("matieres") or "").strip()),
                     fin_m=_nombre(l.get("fin_m"), 0.0), ombre=(l.get("ombre") or "").strip() != "0")
            if not v["maillage"] and not v["fab_fbx"]:
                raise ValueError(f"Packs.csv : {nom} sans maillage ni FBX")
            if v["part"] <= 0 or v["echelle"] <= 0:
                raise ValueError(f"Packs.csv : {nom} : part et échelle doivent être positives")
            sortie.setdefault(nom, []).append(v)
    return sortie


def matieres_de(texte):
    """« emplacement=genre:couleur:normales;… » -> {emplacement: (genre, couleur, normales)} ; genre « opaque » ou « feuillage »
    (transparence dans l'alpha de la couleur, deux faces) ; images à côté du FBX fourni."""
    sortie = {}
    for morceau in filter(None, (m.strip() for m in texte.split(";"))):
        place, _, reste = morceau.partition("=")
        genre, couleur, normales = (reste.split(":") + ["", ""])[:3]
        if genre not in ("opaque", "feuillage") or not couleur:
            raise ValueError(f"Packs.csv : matières mal écrites : {morceau}")
        sortie[place.strip()] = (genre, couleur.strip(), normales.strip())
    return sortie


def choisir(variantes, x, y):
    """Indice de la variante pour une instance posée en (x, y) m : tiré par la position (le même à chaque construction)."""
    if len(variantes) == 1:
        return 0
    h = (int(round(x * 10)) * 73856093) ^ (int(round(y * 10)) * 19349663)
    u = (h & 0xFFFFFF) / float(0x1000000)
    total = sum(v["part"] for v in variantes)
    cumul = 0.0
    for k, v in enumerate(variantes):
        cumul += v["part"] / total
        if u < cumul:
            return k
    return len(variantes) - 1


def repartir(lignes, variantes):
    """lignes : [(x, y, z, lacet, echelle)] -> une liste par variante, lacet et échelle de la variante appliqués."""
    par = [[] for _ in variantes]
    for x, y, z, l, e in lignes:
        k = choisir(variantes, x, y)
        v = variantes[k]
        par[k].append((x, y, z, l + v["lacet"], e * v["echelle"]))
    return par


def nom_court(maillage):
    """« /Game/…/SM_Trash_2 » -> « SM_Trash_2 » (le nom que la casse lit dans Cassables.csv)."""
    return maillage.rsplit("/", 1)[-1].split(".")[0]


# 13/11 : rue témoin (ajout du créateur à la consigne §13 : « pour les arbres, route, trottoir, grillage, certains packs que j'avais
# fournis en disposent, tu peux les prendre de ces packs-là »). Dans ces cercles (x, y, rayon, en m), nos modèles faits par
# programme sont posés sous les noms « …_pack » de Packs.csv (arbres et garde-corps des packs) ; ZONES_TEMOIN = None : toute la
# carte. Témoin (13/11 matin) : le quai du centre (cercle de 110 m autour de (-120 ; -160) m : 55 platanes, 181 garde-corps) ;
# étendu à toute la carte le 13/11 midi (chef : « puis toute la carte »). TM3_TEMOIN="x,y,r" remet une zone pour un essai.
_ZONE_ENV = os.environ.get("TM3_TEMOIN", "")
ZONES_TEMOIN = [tuple(float(v) for v in _ZONE_ENV.split(","))] if _ZONE_ENV.count(",") == 2 else None
TEMOIN = {"VN_Arbre_Platane": "VN_Arbre_Platane_pack", "VN_Arbre_Feuillu": "VN_Arbre_Feuillu_pack",
          "VN_Mob_Barriere": "VN_Mob_Barriere_pack"}


def dans_temoin(x, y, zones=None):
    zones = ZONES_TEMOIN if zones is None else zones
    if zones is None:
        return True
    return any((x - cx) ** 2 + (y - cy) ** 2 <= r * r for cx, cy, r in zones)


def temoin(places, zones=None, table=None):
    """places : {nom: [(x, y, z, lacet, echelle)]} : les instances des noms de TEMOIN qui tombent dans la zone passent sous leur
    nom « _pack » (modifié sur place) ; rend {nom_pack: nombre}."""
    table = TEMOIN if table is None else table
    bouges = {}
    for nom, neuf in table.items():
        garde, bouge = [], []
        for p in places.get(nom, []):
            (bouge if dans_temoin(p[0], p[1], zones) else garde).append(p)
        if bouge:
            places[nom] = garde
            places.setdefault(neuf, []).extend(bouge)
            bouges[neuf] = len(bouge)
    return bouges
