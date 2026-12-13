"""S10 police-swat (13/11, consigne §21, source 4) : les trois gestes introuvables dans le déjà reciblé, les packs du créateur, Game
Animation Sample et ses gratuits de Fab, adaptés d'une pose existante puis enregistrés comme animations (pas de compte Mixamo :
réponse du créateur, 13/11 20 h 35). Même méthode que Tools/arrestation/pose_menotte.py (S5, 11/11) : la pose de départ, puis chaque os
ORIENTÉ vers la place voulue de l'os suivant (AnimPoseExtensions::SetBonePose en espace monde, Engine/Source/Editor/
AnimationBlueprintLibrary/Public/AnimPose.h l.204 ; bras pliés par un calcul à deux os), écrite image par image
(IAnimationDataController::SetBoneTrackKeys, Engine/Classes/Animation/AnimData/IAnimationDataController.h l.253) :

  1. AS_Police_Menotter_AuSol (4 s = menottes_s d'Arrestation.csv) : à genoux (les jambes de la pose « menotté à genoux » de S5),
     buste penché vers un homme allongé devant lui ; les mains vont chercher ses poignets dans son dos (0 à 1 s), les rapprochent et
     posent les menottes (1 à 3 s, deux petites tractions), puis tiennent (3 à 4 s).
  2. AS_Police_Couverture_Pencher_{G,D}_{Entree,Tenue,Sortie} : la pose « viser debout au fusil » du pack TPS/FPS (déjà reciblée),
     le buste incliné de 25° sur le côté (entrée 0,3 s, tenue 1 s en boucle avec un léger balancement, sortie 0,3 s) : se pencher hors
     d'une couverture haute pour tirer, à gauche ou à droite.
  3. AS_SeRendre_AGenoux (4 s, en boucle) : à genoux (mêmes jambes), dos droit, mains croisées sur la tête, coudes écartés ; un souffle
     lent. Sert au voleur qui se rend et au civil braqué (à voir avec S5 et S11).

  python -I Tools/police/lancer.py gestes_police

Sortie : /Game/Police/Animations. Contrôles (rien sous le sol, genoux au sol, mains là où il faut, angle du buste) écrits dans
Saved/Claude/S10/gestes_police.json ; photos : Tools/police/photos_gestes.py (avec écran).
"""
import json
import math
import os

import unreal

RACINE = unreal.Paths.project_dir()
SORTIE = os.path.join(RACINE, "Saved", "Claude", "S10")
DOSSIER = "/Game/Police/Animations"
VISER = "/Game/Animations/Reciblees/TPSFPS/AS_TP_STAND_AIM_C_AssaultRifle"
APE = unreal.AnimPoseExtensions
MONDE = unreal.AnimPoseSpaces.WORLD
LOCAL = unreal.AnimPoseSpaces.LOCAL
IPS = 30


# ---- calcul (quaternions d'Unreal : x, y, z, w ; A * B applique B puis A), repris de pose_menotte.py ----
def qmul(a, b):
    ax, ay, az, aw = a
    bx, by, bz, bw = b
    return (aw * bx + ax * bw + ay * bz - az * by, aw * by - ax * bz + ay * bw + az * bx,
            aw * bz + ax * by - ay * bx + az * bw, aw * bw - ax * bx - ay * by - az * bz)


def norm(v):
    n = math.sqrt(sum(c * c for c in v))
    return tuple(c / n for c in v) if n > 1e-9 else (0.0, 0.0, 0.0)


def sub(a, b):
    return tuple(x - y for x, y in zip(a, b))


def add(a, b):
    return tuple(x + y for x, y in zip(a, b))


def mul(v, s):
    return tuple(c * s for c in v)


def dot(a, b):
    return sum(x * y for x, y in zip(a, b))


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def entre(u, v):
    u, v = norm(u), norm(v)
    c = dot(u, v)
    if c < -0.9999:
        axe = norm(cross(u, (1.0, 0.0, 0.0)) if abs(u[0]) < 0.9 else cross(u, (0.0, 1.0, 0.0)))
        return (axe[0], axe[1], axe[2], 0.0)
    a = cross(u, v)
    q = (a[0], a[1], a[2], 1.0 + c)
    n = math.sqrt(sum(x * x for x in q))
    return tuple(x / n for x in q)


def autour(axe, degres):
    a = norm(axe)
    s = math.sin(math.radians(degres) / 2)
    return (a[0] * s, a[1] * s, a[2] * s, math.cos(math.radians(degres) / 2))


def vec(v):
    return (v.x, v.y, v.z)


def quat(q):
    return (q.x, q.y, q.z, q.w)


def lisse(x):
    x = max(0.0, min(1.0, x))
    return x * x * (3 - 2 * x)


class Pose:
    """Une pose de Manny modifiée os par os en espace monde (axes du maillage : +Y devant, +X à gauche, +Z en haut)."""

    def __init__(self, squelette=None, depart=None):
        if depart is not None:
            self.p = depart
        else:
            r = APE.get_reference_pose(squelette)
            self.p = r[0] if isinstance(r, tuple) else r

    def pos(self, os_):
        return vec(APE.get_bone_pose(self.p, os_, MONDE).translation)

    def rot(self, os_):
        return quat(APE.get_bone_pose(self.p, os_, MONDE).rotation)

    def poser(self, os_, position=None, rotation=None):
        t = APE.get_bone_pose(self.p, os_, MONDE)
        p = position if position is not None else vec(t.translation)
        r = rotation if rotation is not None else quat(t.rotation)
        nouveau = unreal.Transform(unreal.Vector(*p), unreal.Rotator(0, 0, 0), unreal.Vector(1, 1, 1))
        nouveau.rotation = unreal.Quat(*r)
        sortie = APE.set_bone_pose(self.p, nouveau, os_, MONDE)
        if isinstance(sortie, tuple):
            sortie = next((x for x in sortie if isinstance(x, unreal.AnimPose)), None)
        if isinstance(sortie, unreal.AnimPose):
            self.p = sortie

    def viser(self, os_, enfant, cible):
        u = sub(self.pos(enfant), self.pos(os_))
        v = sub(cible, self.pos(os_))
        self.poser(os_, rotation=qmul(entre(u, v), self.rot(os_)))

    def tourner(self, os_, axe, degres):
        self.poser(os_, rotation=qmul(autour(axe, degres), self.rot(os_)))

    def longueur(self, a, b):
        return math.sqrt(sum(c * c for c in sub(self.pos(b), self.pos(a))))


def coude(epaule, poignet, a, b, pole):
    d = sub(poignet, epaule)
    dist = min(math.sqrt(dot(d, d)), a + b - 0.5)
    dh = norm(d)
    cos_a = max(-1.0, min(1.0, (a * a + dist * dist - b * b) / (2 * a * dist)))
    sin_a = math.sqrt(max(0.0, 1 - cos_a * cos_a))
    ph = norm(sub(pole, mul(dh, dot(pole, dh))))
    return add(epaule, add(mul(dh, a * cos_a), mul(ph, a * sin_a)))


def bras(P, cote, poignet, pole, doigts):
    """Le bras `cote` (l ou r) jusqu'au poignet voulu, coude plié vers `pole`, les doigts vers le point `doigts`."""
    a = P.longueur(f"upperarm_{cote}", f"lowerarm_{cote}")
    b = P.longueur(f"lowerarm_{cote}", f"hand_{cote}")
    c = coude(P.pos(f"upperarm_{cote}"), poignet, a, b, pole)
    P.viser(f"upperarm_{cote}", f"lowerarm_{cote}", c)
    P.viser(f"lowerarm_{cote}", f"hand_{cote}", poignet)
    P.viser(f"hand_{cote}", f"middle_01_{cote}", doigts)


def a_genoux(P, recul=4.0):
    """Les jambes de la pose « menotté à genoux » (pose_menotte.py, S5) : genoux au sol, cuisses presque verticales, pieds à plat."""
    cuisse = P.longueur("thigh_l", "calf_l")
    jambe = P.longueur("calf_l", "foot_l")
    pied = P.longueur("foot_l", "ball_l")
    ecart_hanche = P.pos("pelvis")[2] - P.pos("thigh_l")[2]
    genou_z = 9.0
    bassin = P.pos("pelvis")
    hanche_z = genou_z + cuisse * math.cos(math.radians(12))
    P.poser("pelvis", position=(bassin[0], bassin[1] - recul, hanche_z + ecart_hanche))
    for cote, sx in (("l", 1.0), ("r", -1.0)):
        hanche = P.pos(f"thigh_{cote}")
        genou = (hanche[0] + sx * 7.0, hanche[1] + cuisse * math.sin(math.radians(12)), genou_z)
        P.viser(f"thigh_{cote}", f"calf_{cote}", genou)
        genou = P.pos(f"calf_{cote}")
        cheville = (genou[0] + sx * 3.0, genou[1] - math.sqrt(max(1.0, jambe * jambe - 1.0)), genou_z - 1.0)
        P.viser(f"calf_{cote}", f"foot_{cote}", cheville)
        cheville = P.pos(f"foot_{cote}")
        P.viser(f"foot_{cote}", f"ball_{cote}", (cheville[0], cheville[1] - pied * 0.93, cheville[2] - pied * 0.36))


# ---- 1. menotter un homme allongé devant soi ----
POIGNETS_VICTIME = (0.0, 38.0, 33.0)    # ses poignets croisés dans le bas de son dos : 38 cm devant le policier, 33 cm du sol (os du poignet)


def menotter(squelette, t):
    P = Pose(squelette)
    a_genoux(P, recul=2.0)
    # buste penché vers l'avant (62° au total : autour de +X, un angle négatif penche vers l'avant ; à 45°, 1er essai du 13/11, les
    # mains n'atteignaient pas les poignets : 15 cm trop haut ; à 62°, 2e essai : le dos de Manny est courbé, le buste ne penchait que
    # de 38° mesurés du bassin au haut du dos, mains 11 cm trop haut), tête baissée vers les mains
    P.tourner("spine_01", (1.0, 0.0, 0.0), -45.0)
    P.tourner("spine_03", (1.0, 0.0, 0.0), -20.0)
    P.tourner("spine_05", (1.0, 0.0, 0.0), -12.0 - 2.0 * math.sin(2 * math.pi * t / 4.0))
    P.tourner("neck_01", (1.0, 0.0, 0.0), -15.0)
    # 0-1 s : les mains vont chercher les poignets ; 1-3 s : elles les rapprochent, deux petites tractions ; 3-4 s : elles tiennent
    approche = lisse(t / 1.0)
    serre = lisse((t - 1.0) / 2.0)
    traction = 2.5 * max(0.0, math.sin(2 * math.pi * (t - 1.0) / 1.0)) if 1.0 <= t <= 3.0 else 0.0
    for cote, sx in (("l", 1.0), ("r", -1.0)):
        repos = add(P.pos(f"upperarm_{cote}"), (sx * 12.0, 8.0, -45.0))      # bras tombants, le long du corps
        prise = add(POIGNETS_VICTIME, (sx * (14.0 - 9.0 * serre), -2.0 * traction / 2.5, traction))
        poignet = add(mul(repos, 1 - approche), mul(prise, approche))
        bras(P, cote, poignet, (sx * 1.0, -0.2, 0.6), add(poignet, (-sx * 6.0, 4.0, -5.0)))
    return P


# ---- 2. se pencher hors d'une couverture haute ----
def pencher(base, degres, balance):
    P = Pose(depart=base)
    # autour de +Y (vers l'avant), un angle positif amène +Z vers +X : penche à gauche ; réparti sur trois os du dos, la tête garde
    # la moitié de l'inclinaison (elle se redresse un peu, comme on le fait pour viser)
    for o in ("spine_01", "spine_03", "spine_05"):
        P.tourner(o, (0.0, 1.0, 0.0), (degres + balance) / 3.0)
    P.tourner("neck_01", (0.0, 1.0, 0.0), -degres * 0.5)
    return P


# ---- 3. se rendre à genoux, mains sur la tête ----
def se_rendre(squelette, t):
    P = Pose(squelette)
    a_genoux(P)
    souffle = math.sin(math.pi * t / 4.0) ** 2
    P.tourner("spine_04", (1.0, 0.0, 0.0), -2.0 * souffle)
    P.tourner("neck_01", (1.0, 0.0, 0.0), -10.0)
    tete = P.pos("head")
    for cote, sx in (("l", 1.0), ("r", -1.0)):
        poignet = add(tete, (sx * 6.0, -6.0, 10.0))
        bras(P, cote, poignet, (sx * 1.0, 0.1, 0.4), add(tete, (-sx * 2.0, -2.0, 19.0)))
    return P


def ecrire(nom, squelette, poses, boucle=False):
    """Écrit les poses (une par image, 30 images par seconde) dans /Game/Police/Animations/<nom>."""
    noms = [str(n) for n in (lambda r: r[0] if isinstance(r, tuple) else r)(APE.get_bone_names(poses[0].p))]
    cles = {n: ([], [], []) for n in noms}
    for P in poses:
        for n in noms:
            t = APE.get_bone_pose(P.p, n, LOCAL)
            cles[n][0].append(t.translation)
            cles[n][1].append(t.rotation)
            cles[n][2].append(t.scale3d)
    chemin = f"{DOSSIER}/{nom}"
    if unreal.EditorAssetLibrary.does_asset_exist(chemin):
        unreal.EditorAssetLibrary.delete_asset(chemin)
    fabrique = unreal.AnimSequenceFactory()
    fabrique.set_editor_property("target_skeleton", squelette)
    anim = unreal.AssetToolsHelpers.get_asset_tools().create_asset(nom, DOSSIER, unreal.AnimSequence, fabrique)
    ctl = anim.get_editor_property("controller")
    ctl.open_bracket(unreal.Text(f"S10 {nom}"), False)
    ctl.set_frame_rate(unreal.FrameRate(IPS, 1), False)
    ctl.set_number_of_frames(unreal.FrameNumber(len(poses) - 1), False)
    for n, (p, r, s) in cles.items():
        ctl.add_bone_curve(n, False)
        ctl.set_bone_track_keys(n, p, r, s, False)
    ctl.close_bracket(False)
    anim.set_editor_property("enable_root_motion", False)
    unreal.EditorAssetLibrary.save_asset(chemin, False)
    return anim


def releve(anim, manny, os_):
    opts = unreal.AnimPoseEvaluationOptions()
    opts.set_editor_property("optional_skeletal_mesh", manny)
    sortie = []
    d = anim.get_play_length()
    for k in range(5):
        r = APE.get_anim_pose_at_time(anim, d * k / 4, opts)
        p = r[0] if isinstance(r, tuple) else r
        tous = APE.get_bone_names(p)
        tous = tous[0] if isinstance(tous, tuple) else tous
        bas = min(vec(APE.get_bone_pose(p, o, MONDE).translation)[2] for o in tous if not str(o).startswith("ik_") and str(o) != "root")
        sortie.append({"t": round(d * k / 4, 2), "plus_bas_cm": round(bas, 1),
                       **{o: [round(c, 1) for c in vec(APE.get_bone_pose(p, o, MONDE).translation)] for o in os_}})
    return sortie


def releve_pose(p):
    tous = APE.get_bone_names(p)
    tous = tous[0] if isinstance(tous, tuple) else tous
    return min(vec(APE.get_bone_pose(p, o, MONDE).translation)[2] for o in tous if not str(o).startswith("ik_") and str(o) != "root")


def main():
    os.makedirs(SORTIE, exist_ok=True)
    manny = unreal.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple")
    squelette = manny.get_editor_property("skeleton")
    rapport = {"animations": {}, "controles": {}}
    OS = ("pelvis", "head", "spine_05", "calf_l", "calf_r", "hand_l", "hand_r")

    # 1. menotter
    a = ecrire("AS_Police_Menotter_AuSol", squelette, [menotter(squelette, k / IPS) for k in range(4 * IPS + 1)])
    r = releve(a, manny, OS)
    rapport["animations"]["AS_Police_Menotter_AuSol"] = r
    fin = r[-1]
    rapport["controles"]["menotter"] = {
        "rien_sous_le_sol": min(x["plus_bas_cm"] for x in r) > -3.0,
        "genoux_au_sol": all(fin[o][2] < 16 for o in ("calf_l", "calf_r")),
        "mains_sur_les_poignets": all(math.dist(fin[o], POIGNETS_VICTIME) < 14.0 for o in ("hand_l", "hand_r")),
        "mains_rapprochees": math.dist(fin["hand_l"], fin["hand_r"]) < 16.0,
        "buste_penche": fin["spine_05"][1] > fin["pelvis"][1] + 15.0}

    # 2. se pencher (gauche +, droite -)
    viser = unreal.load_asset(VISER)
    opts = unreal.AnimPoseEvaluationOptions()
    opts.set_editor_property("optional_skeletal_mesh", manny)
    base = (lambda x: x[0] if isinstance(x, tuple) else x)(APE.get_anim_pose_at_time(viser, 0.0, opts))
    base_bas = releve_pose(base)
    # la pose de tir est déjà tournée vers la droite (fusil à l'épaule droite) : à 25° la tête ne sortait que de 11 cm à gauche contre
    # 21 cm à droite (1er essai du 13/11) ; la gauche prend 35°
    for cote, signe, degres in (("G", 1.0, 35.0), ("D", -1.0, 25.0)):
        ang = degres * signe
        n_e = int(0.3 * IPS)
        entree = [pencher(base, ang * lisse(k / n_e), 0.0) for k in range(n_e + 1)]
        tenue = [pencher(base, ang, signe * 1.0 * math.sin(2 * math.pi * k / IPS)) for k in range(IPS + 1)]
        sortie = [pencher(base, ang * (1 - lisse(k / n_e)), 0.0) for k in range(n_e + 1)]
        for nom, poses in (("Entree", entree), ("Tenue", tenue), ("Sortie", sortie)):
            a = ecrire(f"AS_Police_Couverture_Pencher_{cote}_{nom}", squelette, poses)
            rapport["animations"][a.get_name()] = releve(a, manny, OS)
        t = rapport["animations"][f"AS_Police_Couverture_Pencher_{cote}_Tenue"][0]
        rapport["controles"][f"pencher_{cote}"] = {
            "tete_sur_le_cote": (t["head"][0] - t["pelvis"][0]) * signe > 15.0,
            # la pose de départ a déjà un os à base_bas cm (posée ainsi par le pack) : se pencher ne doit rien enfoncer de plus
            "pieds_comme_la_pose_de_tir": t["plus_bas_cm"] > base_bas - 1.0}
        rapport["controles"][f"pencher_{cote}"]["plus_bas_pose_de_tir_cm"] = round(base_bas, 1)

    # 3. se rendre
    a = ecrire("AS_SeRendre_AGenoux", squelette, [se_rendre(squelette, k / IPS) for k in range(4 * IPS + 1)])
    r = releve(a, manny, OS)
    rapport["animations"]["AS_SeRendre_AGenoux"] = r
    i0 = r[0]
    rapport["controles"]["se_rendre"] = {
        "rien_sous_le_sol": min(x["plus_bas_cm"] for x in r) > -3.0,
        "genoux_au_sol": all(i0[o][2] < 16 for o in ("calf_l", "calf_r")),
        "mains_sur_la_tete": all(i0[o][2] > i0["head"][2] + 3.0 and math.dist(i0[o], i0["head"]) < 26.0 for o in ("hand_l", "hand_r"))}

    with open(os.path.join(SORTIE, "gestes_police.json"), "w", encoding="utf-8") as f:
        json.dump(rapport, f, ensure_ascii=False, indent=1)
    rouges = {k: [c for c, ok in v.items() if ok is False] for k, v in rapport["controles"].items()}
    rouges = {k: v for k, v in rouges.items() if v}
    unreal.log_warning(f"S10 GESTES : {len(rapport['animations'])} animations dans {DOSSIER} ; contrôles rouges : {rouges or 'aucun'}")


try:
    main()
except Exception:
    import traceback
    unreal.log_error("S10 GESTES ERREUR : " + traceback.format_exc())
