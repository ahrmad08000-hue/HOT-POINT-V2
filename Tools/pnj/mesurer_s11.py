"""S11 animations-civils (11/11), mesures en lecture seule (rien n'est enregistré dans les animations) :

  1. vitesse propre des boucles de locomotion de Data/PNJ/Gestes.csv (groupes MARCHE_*, FUITE_*, JOGGING), en cm/s, par le pied
     d'appui : 61 poses régulièrement espacées sur la durée (60 intervalles) ; positions de root, pelvis, foot_l, foot_r dans l'espace
     du composant (le « World » d'AnimPose, mouvement de la racine compris) ; sur chaque intervalle, le pied d'appui est celui qui
     reste le plus bas aux deux bouts (le plus petit des deux maximums de Z) ; vitesse = norme horizontale de (déplacement de la
     racine - déplacement du pied d'appui) / durée ; vitesse propre = médiane des intervalles, les 20 % les plus lents écartés (le
     pied change). Vrai pour une boucle sur place (racine fixe, le pied recule) comme pour un mouvement racine (le pied reste fixe).
     Racine aberrante (médiane de sa vitesse > 1500 cm/s, cas de Run Like Hell) ou absente : le bassin (pelvis) projeté au sol
     remplace la racine (racine_ignoree = true dans le rapport).
  2. contrôle de vraisemblance des poses des copies Motifect (/Game/Animations/Reciblees/Motifect/*_Anim : celles de Gestes.csv
     et toutes celles du dossier) à 0, 25, 50, 75 et 100 % de la durée : aucune valeur NaN ; bassin entre 30 et 115 cm (assis ou
     couché, nom contenant sit, lie, floor ou chair : 15 à 115 cm) ; pieds à -8 cm au moins ; tête au-dessus du bassin (sauf
     couché ou au sol, nom contenant lie ou floor : se relever, ramasser, la tête passe sous les hanches) ; genoux et coudes entre
     0 et 165° de flexion, hyperextension 10° au plus ; mains à plus de 8 cm de l'axe du buste (segment pelvis - spine_03).
     Sens de la flexion : l'axe de charnière de chaque genou et coude est appris dans le repère de l'os du haut (cuisse, bras) sur
     toutes les poses lues (images pliées de plus de 25°) ; une image pliée de l'autre côté de cet axe est une hyperextension.
     Un écart = une ligne ROUGE du journal (animation, instant, os, valeur).

Sans écran :   python -I Tools/ville_neuve/lancer_unreal.py ../pnj/mesurer_s11
Résultat : Saved/Claude/S11/mesures.json et les lignes « S11 MESURES » du journal (Saved/Claude/pnj/mesurer_s11.log), résumé à la
fin. La colonne vitesse_propre_cms de Gestes.csv se remplit ensuite hors Unreal : python -I Tools/pnj/vitesses_vers_csv.py

API (en-têtes UE 5.8 vérifiés) : UAnimPoseExtensions::GetAnimPoseAtTime, GetBonePose, GetBoneNames, IsValid et
FAnimPoseEvaluationOptions (Engine/Source/Editor/AnimationBlueprintLibrary/Public/AnimPose.h) ; UAnimationAsset::GetPlayLength
(Engine/Source/Runtime/Engine/Classes/Animation/AnimationAsset.h) ; IAssetRegistry::GetAssetsByPath et ScanPathsSynchronous
(Engine/Source/Runtime/AssetRegistry/Public/AssetRegistry/IAssetRegistry.h). Avec bIncorporateRootMotionIntoPose (vrai) et
bExtractRootMotion (faux), la racine n'est pas remise à zéro (AnimPose.cpp, Context.bIgnoreRootLock ; AnimSequence.cpp,
FRootMotionReset) : la piste de la racine reste dans la pose.
"""
import csv
import json
import math
import os

import unreal

PROJET = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
GESTES = os.path.join(PROJET, "Data", "PNJ", "Gestes.csv")
SORTIE_S11 = os.path.join(PROJET, "Saved", "Claude", "S11")
RAPPORT = os.path.join(SORTIE_S11, "mesures.json")
MANNY = "/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple"
MOTIFECT = "/Game/Animations/Reciblees/Motifect"

APE = unreal.AnimPoseExtensions
MONDE = unreal.AnimPoseSpaces.WORLD

# ---------------------------------------------------------------- réglages des mesures
N_INTERVALLES = 60              # 61 poses, de 0 à la durée
PART_LENTE_ECARTEE = 0.20       # changements de pied
RACINE_ABERRANTE_CMS = 1500.0   # au-delà : piste de racine fausse (Run Like Hell, ~545 m/s)
INSTANTS_POSE = (0, 25, 50, 75, 100)
BASSIN_DEBOUT = (30.0, 115.0)
BASSIN_ASSIS = (15.0, 115.0)
PIED_MIN_CM = -8.0
FLEXION_MAX_DEG = 165.0
HYPEREXTENSION_MAX_DEG = 10.0
MAIN_AXE_MIN_CM = 8.0
MOTS_ASSIS = {"sit", "lie", "floor", "chair"}
MOTS_COUCHE = {"lie", "floor"}
MEMBRES = {"genou_g": ("thigh_l", "calf_l", "foot_l"), "genou_d": ("thigh_r", "calf_r", "foot_r"),
           "coude_g": ("upperarm_l", "lowerarm_l", "hand_l"), "coude_d": ("upperarm_r", "lowerarm_r", "hand_r")}
OS_HAUT_MEMBRE = {m[0] for m in MEMBRES.values()}
OS_POSE = sorted({"pelvis", "spine_03", "head", "foot_l", "foot_r", "hand_l", "hand_r"} | {o for m in MEMBRES.values() for o in m})
CHARNIERE_PLI_MIN_DEG = 25.0    # images assez pliées pour apprendre l'axe
CHARNIERE_IMAGES_MIN = 8
CHARNIERE_ACCORD_MIN = 0.5      # norme de la moyenne des normales unitaires (1 = toutes dans le même sens)


def journal(texte):
    unreal.log_warning(f"S11 MESURES : {texte}")


# ---------------------------------------------------------------- petits calculs (vecteurs en tuples, quaternions x, y, z, w)
def sous(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def scal(a, b):
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def vect(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def norme(a):
    return math.sqrt(scal(a, a))


def norme_h(a):
    return math.hypot(a[0], a[1])


def unitaire(a):
    n = norme(a)
    return (a[0] / n, a[1] / n, a[2] / n) if n > 1e-9 else (0.0, 0.0, 0.0)


def angle_deg(u, v):
    nu, nv = norme(u), norme(v)
    if nu < 1e-9 or nv < 1e-9:
        return 0.0
    return math.degrees(math.acos(max(-1.0, min(1.0, scal(u, v) / (nu * nv)))))


def derotation(q, v):
    """v exprimé dans le repère de la rotation q (q unitaire) : rotation par le conjugué de q."""
    qv = (-q[0], -q[1], -q[2])
    t = tuple(2.0 * x for x in vect(qv, v))
    c = vect(qv, t)
    return (v[0] + q[3] * t[0] + c[0], v[1] + q[3] * t[1] + c[1], v[2] + q[3] * t[2] + c[2])


def distance_segment(p, a, b):
    ab, ap = sous(b, a), sous(p, a)
    l2 = scal(ab, ab)
    k = 0.0 if l2 < 1e-9 else max(0.0, min(1.0, scal(ap, ab) / l2))
    return norme(sous(ap, (ab[0] * k, ab[1] * k, ab[2] * k)))


def mediane(valeurs):
    v = sorted(valeurs)
    if not v:
        return None
    m = len(v) // 2
    return v[m] if len(v) % 2 else 0.5 * (v[m - 1] + v[m])


def fini(*valeurs):
    return all(math.isfinite(x) for x in valeurs)


# ---------------------------------------------------------------- lecture des données et des poses
def sans_objet(chemin):
    """/Game/Dossier/Nom.Nom -> /Game/Dossier/Nom (Gestes.csv écrit les chemins sans le « .Nom » final)."""
    chemin = chemin.strip()
    dossier, _, nom = chemin.rpartition("/")
    return f"{dossier}/{nom.split('.')[0]}" if dossier else chemin


def est_locomotion(groupe):
    return groupe.startswith(("MARCHE_", "FUITE_")) or groupe == "JOGGING"


def lire_gestes():
    with open(GESTES, encoding="utf-8-sig", newline="") as f:
        return [l for l in csv.DictReader(f) if (l.get("animation") or "").strip()]


def copies_motifect(lignes):
    """Les chemins Motifect de Gestes.csv, puis toutes les copies *_Anim du dossier (lues dans le registre des assets)."""
    chemins = []
    for l in lignes:
        c = sans_objet(l["animation"])
        if "/Motifect/" in c and c not in chemins:
            chemins.append(c)
    n_csv = len(chemins)
    registre = unreal.AssetRegistryHelpers.get_asset_registry()
    registre.scan_paths_synchronous([MOTIFECT], True)
    # fonction booléenne à paramètre de sortie : None si elle rend faux (PyGenUtil.cpp, PackReturnValues)
    for d in sorted(registre.get_assets_by_path(MOTIFECT, recursive=False) or [], key=lambda d: str(d.asset_name)):
        c = str(d.package_name)
        if str(d.asset_class_path.asset_name) == "AnimSequence" and c.endswith("_Anim") and c not in chemins:
            chemins.append(c)
    journal(f"poses : {n_csv} copies Motifect citées dans Gestes.csv, {len(chemins)} avec le reste du dossier {MOTIFECT}")
    return chemins


def premier(r, type_):
    return next((x for x in (r if isinstance(r, (tuple, list)) else (r,)) if isinstance(x, type_)), None)


def charger_anim(chemin):
    a = unreal.load_asset(chemin)
    if not isinstance(a, unreal.AnimSequenceBase):
        raise RuntimeError(f"animation absente ou d'un autre type : {chemin}")
    return a


def chemin_squelette(objet):
    sq = objet.get_editor_property("skeleton") if objet is not None else None
    return sq.get_path_name() if sq is not None else ""


def options(anim, manny):
    """Données brutes, racine gardée dans la pose ; proportions de Manny si l'animation est sur son squelette."""
    o = unreal.AnimPoseEvaluationOptions()
    o.set_editor_property("evaluation_type", unreal.AnimDataEvalType.RAW)
    o.set_editor_property("extract_root_motion", False)
    o.set_editor_property("incorporate_root_motion_into_pose", True)
    if manny is not None and chemin_squelette(anim) == chemin_squelette(manny):
        o.set_editor_property("optional_skeletal_mesh", manny)
    return o


def pose(anim, opts, t):
    p = premier(APE.get_anim_pose_at_time(anim, t, opts), unreal.AnimPose)
    if p is None or not APE.is_valid(p):
        raise RuntimeError(f"pose vide à {t:.3f} s")
    return p


def noms_os(p):
    r = APE.get_bone_names(p)
    # l'argument de sortie revient en unreal.Array (ni list ni tuple), ou dans un tuple avec d'autres sorties
    if isinstance(r, tuple) and len(r) == 1:
        r = r[0]
    try:
        return [str(n) for n in r]
    except TypeError:
        return []


def lire_os(p, noms):
    """{os: (x, y, z)} et {os: (qx, qy, qz, qw)} dans l'espace du composant."""
    pos, rot = {}, {}
    for o in noms:
        tr = APE.get_bone_pose(p, o, MONDE)
        v, q = tr.translation, tr.rotation
        pos[o] = (v.x, v.y, v.z)
        rot[o] = (q.x, q.y, q.z, q.w)
    return pos, rot


def instants(duree, n):
    return [min(duree, duree * k / n) for k in range(n + 1)]


# ---------------------------------------------------------------- 1. vitesse propre
def mesurer_vitesse(anim, opts, images):
    duree = float(anim.get_play_length())
    if duree <= 0.0:
        raise RuntimeError("durée nulle")
    presents = set(noms_os(pose(anim, opts, 0.0)))
    manquants = [o for o in ("pelvis", "foot_l", "foot_r") if o not in presents]
    if manquants:
        raise RuntimeError(f"os absents : {manquants}")
    voulus = [o for o in ["root", "pelvis", "foot_l", "foot_r"] + [o for m in MEMBRES.values() for o in m] if o in presents]
    poses = []
    for t in instants(duree, N_INTERVALLES):
        pos, rot = lire_os(pose(anim, opts, t), voulus)
        poses.append(pos)
        images.append((pos, rot))
    dt = duree / N_INTERVALLES
    paires = list(zip(poses, poses[1:]))
    racine_cms = None
    if "root" in presents:
        racine_cms = mediane([norme(sous(b["root"], a["root"])) / dt for a, b in paires
                              if fini(*a["root"], *b["root"])])
    ignoree = racine_cms is None or racine_cms > RACINE_ABERRANTE_CMS
    ref = "pelvis" if ignoree else "root"
    vitesses, suite = [], []   # suite : (pied, déplacement) de chaque intervalle, pour le contrôle par appuis entiers
    for a, b in paires:
        if not fini(*a[ref], *b[ref], *a["foot_l"], *b["foot_l"], *a["foot_r"], *b["foot_r"]):
            suite.append((None, None))
            continue
        pied = "foot_l" if max(a["foot_l"][2], b["foot_l"][2]) <= max(a["foot_r"][2], b["foot_r"][2]) else "foot_r"
        dep = sous(sous(b[ref], a[ref]), sous(b[pied], a[pied]))
        vitesses.append(norme_h(dep) / dt)
        suite.append((pied, dep))
    vitesses.sort()
    gardees = vitesses[int(round(len(vitesses) * PART_LENTE_ECARTEE)):]
    cms = mediane(gardees)
    if cms is None:
        raise RuntimeError("aucun intervalle mesurable")
    # contrôle : sur chaque appui entier (intervalles consécutifs du même pied, sans le premier ni le dernier), déplacement total /
    # durée ; le balancement avant-arrière du bassin (ou d'une racine qui le suit) s'y annule mieux que dans la médiane
    appuis, courant = [], []
    for pied, dep in suite + [(None, None)]:
        if courant and (pied is None or pied != courant[0][0]):
            milieu = [d for _, d in courant[1:-1]]
            if len(milieu) >= 3:
                somme = (sum(d[0] for d in milieu), sum(d[1] for d in milieu))
                appuis.append((math.hypot(*somme) / (len(milieu) * dt), len(milieu)))
            courant = []
        if pied is not None:
            courant.append((pied, dep))
    cms_appuis = sum(v * k for v, k in appuis) / sum(k for _, k in appuis) if appuis else None
    deplacement_racine = (norme_h(sous(poses[-1]["root"], poses[0]["root"])) / duree
                          if "root" in presents and fini(*poses[0]["root"], *poses[-1]["root"]) else None)
    return {"cms": round(cms, 1), "racine_ignoree": ignoree, "intervalles": len(gardees), "duree_s": round(duree, 3),
            "cms_par_appuis": None if cms_appuis is None else round(cms_appuis, 1), "appuis": len(appuis),
            "vitesse_racine_cms": None if racine_cms is None else round(racine_cms, 1),
            "avance_racine_cms": None if deplacement_racine is None else round(deplacement_racine, 1),
            "reference": ref}


# ---------------------------------------------------------------- 2. poses
def lire_instants_pose(anim, opts):
    duree = float(anim.get_play_length())
    sortie = []
    for pct in INSTANTS_POSE:
        t = min(duree, duree * pct / 100.0)
        p = pose(anim, opts, t)
        noms = noms_os(p)
        pos, rot = lire_os(p, noms)
        nan = [o for o in noms if not fini(*pos[o], *rot[o])]
        sortie.append({"pct": pct, "t": t, "pos": pos, "rot": rot, "nan": nan,
                       "absents": [o for o in OS_POSE if o not in pos]})
    return duree, sortie


def normale_locale(pos, rot, a, b, c):
    """(angle de pli en degrés, normale unitaire du plan du membre dans le repère de l'os du haut)."""
    u, v = sous(pos[b], pos[a]), sous(pos[c], pos[b])
    return angle_deg(u, v), unitaire(derotation(rot[a], vect(u, v)))


def apprendre_charnieres(images_par_squelette):
    """Axe de charnière de chaque genou et coude, par squelette : moyenne des normales des images pliées de plus de 25°."""
    charnieres = {}
    for sq, images in images_par_squelette.items():
        charnieres[sq] = {}
        for membre, (a, b, c) in MEMBRES.items():
            somme, n = (0.0, 0.0, 0.0), 0
            for pos, rot in images:
                if not all(o in pos for o in (a, b, c)) or a not in rot or not fini(*pos[a], *pos[b], *pos[c], *rot[a]):
                    continue
                ang, nl = normale_locale(pos, rot, a, b, c)
                if ang >= CHARNIERE_PLI_MIN_DEG and norme(nl) > 0.5:
                    somme, n = (somme[0] + nl[0], somme[1] + nl[1], somme[2] + nl[2]), n + 1
            accord = norme(somme) / n if n else 0.0
            ok = n >= CHARNIERE_IMAGES_MIN and accord >= CHARNIERE_ACCORD_MIN
            charnieres[sq][membre] = {"axe": unitaire(somme) if ok else None, "images": n, "accord": round(accord, 3)}
            journal(f"charnière {membre} ({sq.rsplit('/', 1)[-1] or '?'}) : "
                    + (f"axe local ({', '.join(f'{x:.2f}' for x in unitaire(somme))}), accord {accord:.2f} sur {n} images"
                       if ok else f"sens indéterminé (accord {accord:.2f} sur {n} images) : seule la flexion maximale est contrôlée"))
    return charnieres


def controler(nom, duree, lus, charnieres):
    mots = set(nom.lower().split("_"))
    assis, couche = bool(mots & MOTS_ASSIS), bool(mots & MOTS_COUCHE)
    bas, haut = BASSIN_ASSIS if assis else BASSIN_DEBOUT
    ecarts = []

    def ecart(e, os_, mesure, valeur, borne):
        ecarts.append({"instant_pct": e["pct"], "temps_s": round(e["t"], 3), "os": os_, "mesure": mesure,
                       "valeur": valeur if isinstance(valeur, str) else round(valeur, 1), "borne": borne})

    for e in lus:
        if e["nan"]:
            for o in e["nan"]:
                ecart(e, o, "valeur", "NaN", "finie")
            continue
        P = e["pos"]
        if e["absents"]:
            ecart(e, ", ".join(e["absents"]), "os", "absent", "présent")
        if "pelvis" in P:
            zb = P["pelvis"][2]
            if not bas <= zb <= haut:
                ecart(e, "pelvis", "hauteur_cm", zb, f"{bas:g} à {haut:g}")
            if not couche and "head" in P and P["head"][2] <= zb:
                ecart(e, "head", "hauteur_sur_bassin_cm", P["head"][2] - zb, "> 0")
        for pied in ("foot_l", "foot_r"):
            if pied in P and P[pied][2] < PIED_MIN_CM:
                ecart(e, pied, "hauteur_cm", P[pied][2], f">= {PIED_MIN_CM:g}")
        for membre, (a, b, c) in MEMBRES.items():
            if not all(o in P for o in (a, b, c)):
                continue
            ang, nl = normale_locale(P, e["rot"], a, b, c)
            axe = charnieres.get(membre, {}).get("axe")
            if axe is not None and scal(nl, axe) < 0.0:
                if ang > HYPEREXTENSION_MAX_DEG:
                    ecart(e, b, f"hyperextension_{membre}_deg", ang, f"<= {HYPEREXTENSION_MAX_DEG:g}")
            elif ang > FLEXION_MAX_DEG:
                ecart(e, b, f"flexion_{membre}_deg", ang, f"0 à {FLEXION_MAX_DEG:g}")
        if "pelvis" in P and "spine_03" in P:
            for main in ("hand_l", "hand_r"):
                if main in P:
                    d = distance_segment(P[main], P["pelvis"], P["spine_03"])
                    if d < MAIN_AXE_MIN_CM:
                        ecart(e, main, "distance_axe_buste_cm", d, f">= {MAIN_AXE_MIN_CM:g}")
    for x in ecarts:
        journal(f"ROUGE {nom} à {x['instant_pct']} % ({x['temps_s']} s) : {x['os']} {x['mesure']} = {x['valeur']} "
                f"(borne {x['borne']})")
    return {"verdict": "ROUGE" if ecarts else "VERT", "ecarts": ecarts, "duree_s": round(duree, 3),
            "bornes_assis": assis, "tete_libre": couche}


# ---------------------------------------------------------------- en avant
def main():
    os.makedirs(SORTIE_S11, exist_ok=True)
    lignes = lire_gestes()
    manny = unreal.load_asset(MANNY)
    if not isinstance(manny, unreal.SkeletalMesh):
        journal(f"{MANNY} absent : poses évaluées sur le squelette de chaque animation")
        manny = None
    rapport = {"vitesses": {}, "poses": {}}
    images = {}   # squelette -> [(positions, rotations)] pour apprendre les charnières

    # 1. vitesses propres (un chemin mesuré une fois, même s'il sert à plusieurs lignes)
    locomotion = {}
    for l in lignes:
        if est_locomotion((l.get("groupe") or "").strip()):
            locomotion.setdefault(sans_objet(l["animation"]), []).append(l.get("Name", ""))
    journal(f"vitesses : {len(locomotion)} animations de locomotion ({sum(len(v) for v in locomotion.values())} lignes)")
    for chemin, noms_lignes in locomotion.items():
        try:
            anim = charger_anim(chemin)
            m = mesurer_vitesse(anim, options(anim, manny), images.setdefault(chemin_squelette(anim), []))
        except Exception as e:   # une animation en échec n'empêche pas les autres ; l'erreur est écrite au rapport
            m = {"cms": None, "racine_ignoree": None, "intervalles": 0, "erreur": str(e)}
            journal(f"ERREUR vitesse {chemin} : {e}")
        m["lignes"] = noms_lignes
        rapport["vitesses"][chemin] = m
        if m.get("cms") is not None:
            journal(f"vitesse {chemin.rsplit('/', 1)[-1]} : {m['cms']} cm/s ({m['intervalles']} intervalles, référence "
                    f"{m['reference']}, racine {m['vitesse_racine_cms']} cm/s" + (", IGNORÉE" if m["racine_ignoree"] else "") + ")")

    # 2. poses Motifect : lecture, puis axes des charnières appris sur tout ce qui a été lu, puis contrôles
    lus = {}
    for chemin in copies_motifect(lignes):
        try:
            anim = charger_anim(chemin)
            sq = chemin_squelette(anim)
            duree, instants_lus = lire_instants_pose(anim, options(anim, manny))
            images.setdefault(sq, []).extend((e["pos"], e["rot"]) for e in instants_lus if not e["nan"])
            lus[chemin] = (sq, duree, instants_lus)
        except Exception as e:
            rapport["poses"][chemin] = {"verdict": "ROUGE", "ecarts": [{"os": "", "mesure": "lecture", "valeur": str(e)}]}
            journal(f"ROUGE {chemin.rsplit('/', 1)[-1]} : lecture impossible ({e})")
    charnieres = apprendre_charnieres(images)
    for chemin, (sq, duree, instants_lus) in lus.items():
        rapport["poses"][chemin] = controler(chemin.rsplit("/", 1)[-1], duree, instants_lus, charnieres.get(sq, {}))
    rapport["charnieres"] = {sq.rsplit("/", 1)[-1] or "?": c for sq, c in charnieres.items()}

    with open(RAPPORT, "w", encoding="utf-8") as f:
        json.dump(rapport, f, ensure_ascii=False, indent=1)

    # 3. résumé à la fin du journal
    journal("RÉSUMÉ vitesses propres (cm/s, médiane du pied d'appui) :")
    for chemin, m in rapport["vitesses"].items():
        nom = chemin.rsplit("/", 1)[-1]
        if m.get("cms") is None:
            journal(f"  {nom} : ERREUR {m.get('erreur')}")
        else:
            journal(f"  {nom} : {m['cms']:.0f} ({m['intervalles']} intervalles ; contrôle par appuis entiers "
                    f"{'-' if m['cms_par_appuis'] is None else round(m['cms_par_appuis'])} ; avance de la racine "
                    f"{'-' if m['avance_racine_cms'] is None else round(m['avance_racine_cms'])})"
                    + (f", racine ignorée ({m['vitesse_racine_cms']} cm/s), bassin à la place" if m["racine_ignoree"] else ""))
    rouges = sorted(c.rsplit("/", 1)[-1] for c, p in rapport["poses"].items() if p["verdict"] == "ROUGE")
    journal(f"RÉSUMÉ poses : {len(rapport['poses']) - len(rouges)} VERT, {len(rouges)} ROUGE"
            + (f" ({', '.join(rouges)})" if rouges else ""))
    journal(f"fini : rapport {RAPPORT} ; rien n'a été enregistré dans les animations")


if __name__ == "__main__":
    main()
