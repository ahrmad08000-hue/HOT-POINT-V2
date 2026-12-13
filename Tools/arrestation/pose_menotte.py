"""S5 blessés-menottes : fabrique la pose « menotté sur place, à genoux, mains dans le dos » (GAME_DESIGN §8 : « à genoux, vu de tous »).

  python -I Tools/arrestation/unreal.py pose_menotte

Le pack IRAP n'a pas cette pose (relevé du 11/11 : Revive_Normal est accroupi, bassin à 77 cm) ; aucun autre pack du projet non plus
(recherche « kneel, surrender, cuff, arrest » dans Content et Assette, 11/11). Une animation professionnelle est demandée au créateur
(DEMANDES-ASSETS.txt) ; en attendant, celle-ci est construite sur le squelette de Manny (le même que tous les personnages et les civils) :
  - la pose de référence de Manny (AnimPoseExtensions::GetReferencePose, Engine/Source/Editor/AnimationBlueprintLibrary/Public/AnimPose.h
    l.329), puis chaque os ORIENTÉ vers la place voulue de l'os suivant, du parent à l'enfant (SetBonePose en espace monde, l.204) :
    cuisses verticales, genoux au sol, jambes à plat vers l'arrière, pieds tendus ; bras tirés en arrière, coudes vers l'extérieur
    (pliés par un calcul à deux os), poignets croisés dans le bas du dos ; tête un peu baissée ;
  - un souffle lent (4 s, en boucle) : le haut du dos se courbe de 2°, la tête tourne de 3° de chaque côté ;
  - écrite image par image (IAnimationDataController::SetBoneTrackKeys, Engine/Classes/Animation/AnimData/IAnimationDataController.h
    l.253) dans /Game/Prison/Animations/AS_Menotte_AGenoux, puis contrôlée : genoux et pieds au sol, rien sous le sol, mains derrière
    le bassin. Résultat : Saved/Claude/S5/pose_menotte.json.
"""
import json
import math
import os

import unreal

RACINE = unreal.Paths.project_dir()
SORTIE = os.path.join(RACINE, "Saved", "Claude", "S5")
DOSSIER = "/Game/Prison/Animations"
NOM = "AS_Menotte_AGenoux"
IMAGES = 120            # 4 s à 30 images par seconde
APE = unreal.AnimPoseExtensions
MONDE = unreal.AnimPoseSpaces.WORLD
LOCAL = unreal.AnimPoseSpaces.LOCAL


# ---- un peu de calcul (quaternions d'Unreal : x, y, z, w ; A * B applique B puis A) ----
def qmul(a, b):
    ax, ay, az, aw = a
    bx, by, bz, bw = b
    return (aw * bx + ax * bw + ay * bz - az * by,
            aw * by - ax * bz + ay * bw + az * bx,
            aw * bz + ax * by - ay * bx + az * bw,
            aw * bw - ax * bx - ay * by - az * bz)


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
    """Le quaternion qui tourne la direction u vers la direction v (le plus court)."""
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


class Pose:
    """La pose de référence de Manny, modifiée os par os en espace monde (axes du maillage : +Y devant, +X à gauche, +Z en haut)."""

    def __init__(self, squelette):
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
        # en Python, la pose passée par référence revient en sortie (le struct est copié)
        sortie = APE.set_bone_pose(self.p, nouveau, os_, MONDE)
        if isinstance(sortie, tuple):
            sortie = next((x for x in sortie if isinstance(x, unreal.AnimPose)), None)
        if isinstance(sortie, unreal.AnimPose):
            self.p = sortie

    def viser(self, os_, enfant, cible):
        """Tourne `os_` pour que `enfant` aille dans la direction de `cible` (point, monde)."""
        u = sub(self.pos(enfant), self.pos(os_))
        v = sub(cible, self.pos(os_))
        self.poser(os_, rotation=qmul(entre(u, v), self.rot(os_)))

    def tourner(self, os_, axe, degres):
        self.poser(os_, rotation=qmul(autour(axe, degres), self.rot(os_)))

    def longueur(self, a, b):
        return math.sqrt(sum(c * c for c in sub(self.pos(b), self.pos(a))))


def coude(epaule, poignet, a, b, pole):
    """Deux os : la place du coude pour un bras de longueurs a et b allant de l'épaule au poignet, plié vers `pole`."""
    d = sub(poignet, epaule)
    dist = min(math.sqrt(dot(d, d)), a + b - 0.5)
    dh = norm(d)
    cos_a = max(-1.0, min(1.0, (a * a + dist * dist - b * b) / (2 * a * dist)))
    sin_a = math.sqrt(max(0.0, 1 - cos_a * cos_a))
    ph = norm(sub(pole, mul(dh, dot(pole, dh))))
    return add(epaule, add(mul(dh, a * cos_a), mul(ph, a * sin_a)))


def construire(squelette, souffle, tete):
    """La pose à genoux ; `souffle` (0 à 1) courbe le haut du dos, `tete` (-1 à 1) tourne la tête."""
    P = Pose(squelette)
    # ---- jambes : genoux au sol (centre du genou à 9 cm), cuisses verticales un peu en avant, jambes à plat vers l'arrière ----
    cuisse = P.longueur("thigh_l", "calf_l")
    jambe = P.longueur("calf_l", "foot_l")
    pied = P.longueur("foot_l", "ball_l")
    ecart_hanche = P.pos("pelvis")[2] - P.pos("thigh_l")[2]
    genou_z = 9.0
    bassin = P.pos("pelvis")
    hanche_z = genou_z + cuisse * math.cos(math.radians(12))
    P.poser("pelvis", position=(bassin[0], bassin[1] - 4.0, hanche_z + ecart_hanche))
    for cote, sx in (("l", 1.0), ("r", -1.0)):
        hanche = P.pos(f"thigh_{cote}")
        genou = (hanche[0] + sx * 7.0, hanche[1] + cuisse * math.sin(math.radians(12)), genou_z)
        P.viser(f"thigh_{cote}", f"calf_{cote}", genou)
        genou = P.pos(f"calf_{cote}")
        cheville = (genou[0] + sx * 3.0, genou[1] - math.sqrt(max(1.0, jambe * jambe - 1.0)), genou_z - 1.0)
        P.viser(f"calf_{cote}", f"foot_{cote}", cheville)
        cheville = P.pos(f"foot_{cote}")
        orteil = (cheville[0], cheville[1] - pied * 0.93, cheville[2] - pied * 0.36)
        P.viser(f"foot_{cote}", f"ball_{cote}", orteil)
    # ---- dos droit, un peu penché en avant ; le souffle courbe le haut du dos ; la tête baissée (autour de +X, un angle négatif
    #      penche vers l'avant : +Y descend vers -Z ; vu sur les photos du 11/11) ----
    P.tourner("spine_01", (1.0, 0.0, 0.0), -6.0)
    P.tourner("spine_04", (1.0, 0.0, 0.0), -2.0 * souffle)
    P.tourner("neck_01", (1.0, 0.0, 0.0), -20.0)
    P.tourner("head", (0.0, 0.0, 1.0), 3.0 * tete)
    # ---- bras : poignets croisés dans le bas du dos, coudes vers l'extérieur et l'arrière ----
    b0 = P.pos("pelvis")
    for cote, sx in (("l", 1.0), ("r", -1.0)):
        a = P.longueur(f"upperarm_{cote}", f"lowerarm_{cote}")
        b = P.longueur(f"lowerarm_{cote}", f"hand_{cote}")
        epaule = P.pos(f"upperarm_{cote}")
        poignet = (b0[0] + sx * 4.0, b0[1] - 21.0, b0[2] + 16.0)
        c = coude(epaule, poignet, a, b, (sx * 1.0, -0.7, 0.0))
        P.viser(f"upperarm_{cote}", f"lowerarm_{cote}", c)
        P.viser(f"lowerarm_{cote}", f"hand_{cote}", poignet)
        main = P.pos(f"hand_{cote}")
        P.viser(f"hand_{cote}", f"middle_01_{cote}", add(main, (-sx * 8.0, -1.5, -2.5)))
    return P


def main():
    os.makedirs(SORTIE, exist_ok=True)
    manny = unreal.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple")
    squelette = manny.get_editor_property("skeleton")
    noms = APE.get_bone_names(Pose(squelette).p)
    noms = noms[0] if isinstance(noms, tuple) else noms
    # image par image : le souffle (0 → 1 → 0 en 4 s) et la tête (0 → 1 → 0 → -1 → 0)
    cles = {str(n): ([], [], []) for n in noms}
    for k in range(IMAGES + 1):
        phase = k / IMAGES
        P = construire(squelette, math.sin(math.pi * phase) ** 2, math.sin(2 * math.pi * phase))
        for n in noms:
            t = APE.get_bone_pose(P.p, n, LOCAL)
            cles[str(n)][0].append(t.translation)
            cles[str(n)][1].append(t.rotation)
            cles[str(n)][2].append(t.scale3d)
    outils = unreal.AssetToolsHelpers.get_asset_tools()
    chemin = f"{DOSSIER}/{NOM}"
    if unreal.EditorAssetLibrary.does_asset_exist(chemin):
        unreal.EditorAssetLibrary.delete_asset(chemin)
    fabrique = unreal.AnimSequenceFactory()
    fabrique.set_editor_property("target_skeleton", squelette)
    anim = outils.create_asset(NOM, DOSSIER, unreal.AnimSequence, fabrique)
    ctl = anim.get_editor_property("controller")
    ctl.open_bracket(unreal.Text("Pose menotté à genoux (S5)"), False)
    ctl.set_frame_rate(unreal.FrameRate(30, 1), False)
    ctl.set_number_of_frames(unreal.FrameNumber(IMAGES), False)
    for n, (p, r, s) in cles.items():
        ctl.add_bone_curve(n, False)
        ctl.set_bone_track_keys(n, p, r, s, False)
    ctl.close_bracket(False)
    anim.set_editor_property("enable_root_motion", False)
    unreal.EditorAssetLibrary.save_asset(chemin, False)

    # ---- contrôle : la pose relue dans l'animation écrite ----
    opts = unreal.AnimPoseEvaluationOptions()
    opts.set_editor_property("optional_skeletal_mesh", manny)
    controle = {"duree_s": anim.get_play_length(), "instants": []}
    bas = 1e9
    for t in (0.0, 1.0, 2.0, 3.0):
        r = APE.get_anim_pose_at_time(anim, t, opts)
        p = r[0] if isinstance(r, tuple) else r
        pts = {o: vec(APE.get_bone_pose(p, o, MONDE).translation) for o in
               ("pelvis", "head", "calf_l", "calf_r", "foot_l", "foot_r", "ball_l", "ball_r", "hand_l", "hand_r", "lowerarm_l", "lowerarm_r")}
        tous = [vec(APE.get_bone_pose(p, o, MONDE).translation)[2] for o in noms if not str(o).startswith("ik_") and str(o) != "root"]
        bas = min(bas, min(tous))
        controle["instants"].append({"t": t, **{o: [round(c, 1) for c in v] for o, v in pts.items()}})
    i0 = controle["instants"][0]
    verifs = {
        "genoux_au_sol": all(i0[o][2] < 16 for o in ("calf_l", "calf_r")),
        "chevilles_au_sol": all(i0[o][2] < 16 for o in ("foot_l", "foot_r")),
        "rien_sous_le_sol": bas > -3.0,
        "mains_derriere": all(i0[o][1] < i0["pelvis"][1] - 8 for o in ("hand_l", "hand_r")),
        "mains_proches": math.dist(i0["hand_l"], i0["hand_r"]) < 22.0,
        "a_genoux": 40.0 < i0["pelvis"][2] < 70.0 and i0["head"][2] > i0["pelvis"][2] + 45.0,
        "tete_baissee": i0["head"][1] > i0["pelvis"][1] - 2.0,
    }
    controle["point_le_plus_bas_cm"] = round(bas, 1)
    controle["controles"] = verifs
    with open(os.path.join(SORTIE, "pose_menotte.json"), "w", encoding="utf-8") as f:
        json.dump(controle, f, ensure_ascii=False, indent=1)
    unreal.log(f"S5 POSE {chemin} : {controle['duree_s']:.2f} s ; contrôles {verifs} ; plus bas {bas:.1f} cm")
    if not all(verifs.values()):
        unreal.log_error("S5 POSE ERREUR : contrôle rouge " + json.dumps(verifs))


try:
    main()
except Exception:
    import traceback
    unreal.log_error("S5 POSE ERREUR : " + traceback.format_exc())
