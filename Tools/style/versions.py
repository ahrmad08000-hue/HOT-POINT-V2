"""TSA-1 (S15) : les 3 versions du style sur L_VilleNeuve à l'heure dorée : photos et images/s, dans UNE partie lancée.

  python -I Tools/style/versions.py

Prérequis : python -I Tools/style/lancer.py creer_style (matériau /Game/HotPoint/Style/M_PP_Style et MI_PP_Style_A/B/C).
Partie : HotPoint.Heure 18.5, HotPoint.Meteo SOLEIL, pistolet en main (HotPoint.Armes.Donner PISTOLET). Une enveloppe de
post-traitement sans limites (priorité 1000) reçoit, pour chaque version, l'étalonnage et l'instance du matériau ; r.MipMapLODBias
aplatit les textures (aspect peint, moins de mémoire vidéo ; Engine/Private/Texture2D.cpp l.81). Vues (le personnage est déplacé, sa caméra suit) : « joueur »,
« rue_cote », « voiture » (voiture du jeu la plus proche) et son gros plan de 3/4 avant (note du créateur du 12/11 soir), « interieur » (commerce le plus proche).
Images/s : vue joueur, base (style actuel) mesurée juste avant chaque version (A/B/A/B), 240 images (CsvProfile).
Sorties : Saved/Claude/S15/style/<version>_<vue>.png, versions_<heure>.txt. Refuse si une compilation est en cours.
"""
import glob
import json
import os
import shutil
import subprocess
import sys
import tempfile
import time

ICI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(ICI), "ville_neuve"))
sys.path.insert(0, os.path.join(os.path.dirname(ICI), "perf"))
sys.path.insert(0, ICI)
sys.dont_write_bytecode = True
import lancer_unreal  # noqa: E402
import lire_csv  # noqa: E402
import lancer  # noqa: E402

RACINE = lancer_unreal.RACINE
CSV_DOSSIER = os.path.join(RACINE, "Saved", "Profiling", "CSV")
PHOTOS = os.path.join(RACINE, "Saved", "Screenshots", "WindowsEditor")
SORTIE = os.path.join(RACINE, "Saved", "Claude", "S15", "style")
RESOLUTION = ("3440", "1440")
if any(a.startswith("--res=") for a in sys.argv):   # ex. --res=1600x900 : la définition du lanceur du créateur
    RESOLUTION = tuple(next(a for a in sys.argv if a.startswith("--res=")).split("=", 1)[1].split("x"))
IMAGES = 240

# Réglages de chaque version, en plus de l'instance du matériau : variables de rendu et étalonnage (FPostProcessSettings,
# Engine/Classes/Engine/Scene.h l.1514-1629, l.2224). « actuel » = la carte telle qu'elle est (repère).
# TSA-1 ter (calage du créateur, 12/11 21 h 30 : réalisme stylisé de ROB RUN, plein soleil, couleurs vives, matières propres ;
# ni aplats ni traits) : 3 ambiances de lumière sur nos vrais assets, étalonnage seul (FPostProcessSettings), textures un peu
# aplaties contre le grain photo (r.MipMapLODBias 1). « actuel » = la carte telle qu'elle est, 18 h 30.
VERSIONS = {
    "actuel": {"mi": None, "cmds": ["HotPoint.Heure 18.5"], "cvars": {"r.MipMapLODBias": 0}, "pp": {}},
    "A": {"mi": None, "cmds": ["HotPoint.Heure 13"], "cvars": {"r.MipMapLODBias": 1},       # plein soleil, l'image de ROB RUN
          "pp": {"sat": 1.3, "contraste": 1.08, "gain": 1.08, "ombres": (0.97, 1.0, 1.1), "lumieres": (1.04, 1.02, 0.97),
                 "sat_ombres": 1.1, "ao": 0.45, "bloom": 0.7}},
    "B": {"mi": None, "cmds": ["HotPoint.Heure 16.5"], "cvars": {"r.MipMapLODBias": 1},     # après-midi chaud
          "pp": {"sat": 1.32, "contraste": 1.1, "gain": 1.05, "ombres": (0.95, 0.98, 1.12), "lumieres": (1.07, 1.02, 0.94),
                 "sat_ombres": 1.12, "ao": 0.45, "bloom": 0.8}},
    "C": {"mi": None, "cmds": ["HotPoint.Heure 18.5"], "cvars": {"r.MipMapLODBias": 1},     # fin de journée dorée
          "pp": {"sat": 1.35, "contraste": 1.1, "gain": 1.06, "ombres": (0.93, 0.95, 1.15), "lumieres": (1.08, 1.01, 0.9),
                 "sat_ombres": 1.15, "ao": 0.4, "bloom": 0.9}},
}
ORDRE = ["actuel", "A", "B", "C"]
VUES = ["joueur", "rue_cote", "voiture", "voiture_gros_plan", "banque"]
MESURES = ["actuel", "A", "actuel", "B", "actuel", "C", "actuel"]
LANCEMENT = ["HotPoint.Personnage.Ecran 0", "t.MaxFPS 0", "r.VSync 0", "HotPoint.Heure 18.5", "HotPoint.Meteo SOLEIL",
             "r.GPUCsvStatsEnabled 1"]

JEU = r'''import json, time, unreal
V = json.loads(r"""%(versions)s""")
ORDRE = %(ordre)s
VUES = %(vues)s
MESURES = %(mesures)s
MONDE = "%(monde)s"
TEMOIN = %(temoin)s
POSES_FIXES = %(poses)s
etat = {"origines": [], "t": 0.0, "pas": [], "i": 0, "attente": 0.0, "journal": [], "ppv": None, "poses": {}, "cams": {}, "origine": {}, "blend_origine": []}
def monde():
    return unreal.find_object(None, MONDE)
def cmd(c):
    unreal.SystemLibrary.execute_console_command(monde(), c)
def ecrire():
    json.dump(etat["journal"], open(r"%(etapes)s", "w", encoding="utf-8"), indent=1)
def pc():
    return unreal.GameplayStatics.get_player_controller(monde(), 0)
def pion():
    return unreal.GameplayStatics.get_player_pawn(monde(), 0)
CHAMPS = ["color_gain_shadows", "color_gain_highlights", "color_saturation_shadows", "ambient_occlusion_intensity", "bloom_intensity",
          "color_saturation", "color_contrast", "color_gain"]
def preparer_temoin():
    w = monde()
    for a in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.CameraActor):
        for t in a.tags:
            if str(t).startswith("S15_"):
                etat["cams"][str(t)[4:]] = a
    vols = [v for v in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.PostProcessVolume) if v.get_editor_property("unbound")]
    etat["ppv"] = vols[0] if vols else None
    if etat["ppv"]:
        s = etat["ppv"].get_editor_property("settings")
        etat["origine"] = {c: (s.get_editor_property("override_" + c), s.get_editor_property(c)) for c in CHAMPS}
        etat["blend_origine"] = list(s.get_editor_property("weighted_blendables").get_editor_property("array"))
    etat["journal"].append({"info": "caméras", "nom": ",".join(sorted(etat["cams"])), "distance_m": 0})
def preparer():
    if TEMOIN:
        return preparer_temoin()
    # GameplayStatics.BeginDeferredActorSpawnFromClass et Actor.AddComponentByClass ne sont pas offerts à Python (internes) :
    # on règle l'enveloppe de post-traitement de la carte (celle de HotPointCiel) et on déplace le personnage pour chaque vue.
    w = monde()
    cmd("HotPoint.Armes.Donner PISTOLET")
    vols = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.PostProcessVolume)
    vols = sorted(vols, key=lambda v: (not v.get_editor_property("unbound"), -v.get_editor_property("priority")))
    ppv = vols[0] if vols else None
    etat["ppv"] = ppv
    if ppv:
        s = ppv.get_editor_property("settings")
        etat["origine"] = {c: (s.get_editor_property("override_" + c), s.get_editor_property(c)) for c in CHAMPS}
        etat["blend_origine"] = list(s.get_editor_property("weighted_blendables").get_editor_property("array"))
        etat["journal"].append({"info": "enveloppe", "nom": ppv.get_name(), "distance_m": 0})
    p = pion()
    lp, rp = p.get_actor_location(), pc().get_control_rotation()
    av = p.get_actor_forward_vector()
    etat["poses"]["joueur"] = (lp, rp)
    # vues rasantes près du départ (13/11 : défauts du rendu cartoon vus caméra basse, trottoir au premier plan)
    etat["poses"]["rasant"] = (lp - unreal.Vector(0, 0, 115), unreal.Rotator(roll=0, pitch=-6, yaw=rp.yaw))
    etat["poses"]["rasant_cote"] = (lp - unreal.Vector(0, 0, 115), unreal.Rotator(roll=0, pitch=-8, yaw=rp.yaw - 70))
    for nom, (x, y, z, tangage, lacet) in POSES_FIXES.items():   # vues de la carte (S9 : rue témoin), joueur en vol
        etat["poses"][nom] = (unreal.Vector(x, y, z), unreal.Rotator(roll=0, pitch=tangage, yaw=lacet))
    etat["poses"]["rue_cote"] = (lp, unreal.Rotator(roll=0, pitch=-8, yaw=rp.yaw + 75))
    def proche(classe):
        cl = unreal.load_class(None, classe)
        tous = unreal.GameplayStatics.get_all_actors_of_class(w, cl) if cl else []
        tous = sorted(tous, key=lambda a: (a.get_actor_location() - lp).length())
        return tous[0] if tous else None
    def regard(ou, cible, tangage):
        r = unreal.MathLibrary.find_look_at_rotation(ou, cible)
        return unreal.Rotator(roll=0, pitch=tangage, yaw=r.yaw)
    v = proche("/Script/HotPoint.HotPointVoiture")
    if v:
        lv, fv, dv = v.get_actor_location(), v.get_actor_forward_vector(), v.get_actor_right_vector()
        o1 = lv - fv * 650 + dv * 260 + unreal.Vector(0, 0, 60)
        o2 = lv + fv * 420 + dv * 230 + unreal.Vector(0, 0, 60)
        etat["poses"]["voiture"] = (o1, regard(o1, lv, -10))
        etat["poses"]["voiture_gros_plan"] = (o2, regard(o2, lv, -22))
        etat["journal"].append({"info": "voiture", "nom": v.get_name(), "distance_m": (lv - lp).length() / 100})
    c = proche("/Script/HotPoint.HotPointBanque")
    if c:
        lc, fc = c.get_actor_location(), c.get_actor_forward_vector()
        o = lc + fc * 300 + unreal.Vector(0, 0, 100)      # 1er passage : regard vers +avant = vers la vitrine (contre-jour)
        etat["poses"]["banque"] = (o, regard(o, lc - fc * 900, -6))
        etat["journal"].append({"info": "banque", "nom": c.get_name(), "distance_m": (lc - lp).length() / 100})
def remplacer(table):
    # remet d'abord les matières d'origine, puis pose celles de la version (rien n'est enregistré : seulement en jeu)
    for c, i, m in etat.get("origines", []):
        try:
            c.set_material(i, m)
        except Exception:
            pass
    etat["origines"] = []
    if not table:
        return
    cache = {}
    for a in unreal.GameplayStatics.get_all_actors_of_class(monde(), unreal.Actor):
        for c in a.get_components_by_class(unreal.StaticMeshComponent):
            for i in range(c.get_num_materials()):
                m = c.get_material(i)
                chemin = m.get_path_name().split(".")[0] if m else ""
                if chemin in table:
                    if table[chemin] not in cache:
                        cache[table[chemin]] = unreal.load_object(None, table[chemin])
                    if cache[table[chemin]]:
                        etat["origines"].append((c, i, m))
                        c.set_material(i, cache[table[chemin]])
    etat["journal"].append({"info": "matières remplacées", "nom": str(len(etat["origines"])), "distance_m": 0})
def style(nom):
    v = V[nom]
    remplacer(v.get("remplace"))
    for k, val in v["cvars"].items():
        cmd(k + " " + str(val))
    for c in v.get("cmds", []):
        cmd(c)
    if not etat["ppv"]:
        return
    s = etat["ppv"].get_editor_property("settings")
    pp = v["pp"]
    for c, (on, val) in etat["origine"].items():
        s.set_editor_property("override_" + c, on)
        s.set_editor_property(c, val)
    if pp:
        o, l = pp["ombres"], pp["lumieres"]
        for c in CHAMPS:
            s.set_editor_property("override_" + c, True)
        s.set_editor_property("color_gain_shadows", unreal.Vector4(o[0], o[1], o[2], 1.0))
        s.set_editor_property("color_gain_highlights", unreal.Vector4(l[0], l[1], l[2], 1.0))
        s.set_editor_property("color_saturation_shadows", unreal.Vector4(1, 1, 1, pp["sat_ombres"]))
        s.set_editor_property("ambient_occlusion_intensity", pp["ao"])
        s.set_editor_property("bloom_intensity", pp["bloom"])
        s.set_editor_property("color_saturation", unreal.Vector4(1, 1, 1, pp["sat"]))
        s.set_editor_property("color_contrast", unreal.Vector4(1, 1, 1, pp["contraste"]))
        s.set_editor_property("color_gain", unreal.Vector4(1, 1, 1, pp["gain"]))
    mi = unreal.load_object(None, v["mi"]) if v["mi"] else None
    liste = list(etat["blend_origine"]) + ([unreal.WeightedBlendable(weight=1.0, object=mi)] if mi else [])
    s.set_editor_property("weighted_blendables", unreal.WeightedBlendables(array=liste))
    etat["ppv"].set_editor_property("settings", s)
def vue(nom):
    if TEMOIN:
        if nom not in etat["cams"]:
            return False
        pc().set_view_target_with_blend(etat["cams"][nom], 0.0)
        return True
    if nom not in etat["poses"]:
        return False
    ou, rot = etat["poses"][nom]
    if nom in POSES_FIXES or nom.startswith("rasant"):
        mv = pion().get_component_by_class(unreal.CharacterMovementComponent)
        if mv:
            mv.set_movement_mode(unreal.MovementMode.MOVE_FLYING)
    pion().set_actor_location(ou, False, True)
    pc().set_control_rotation(rot)
    return True
def plan():
    p = [("attendre", 20.0 if TEMOIN else 25.0), ("preparer", None)]
    for n in ORDRE[::-1]:              # chauffe : chaque réglage vu une fois avant les photos
        p += [("style", n), ("attendre", 3.0)]
    for n in ORDRE:
        p += [("style", n), ("attendre", 4.0)]
        for vu in VUES:
            p += [("vue", vu), ("attendre", 2.5), ("photo", n + "_" + vu), ("attendre", 1.0)]
    p += [("vue", "joueur")]
    for n in MESURES:
        p += [("style", n), ("attendre", 2.0), ("mesure", n)]
    p += [("fin", None)]
    return p
etat["pas"] = plan()
def tic(dt):
    etat["t"] += dt
    if etat["attente"] > 0:
        etat["attente"] -= dt
        return
    if etat["i"] >= len(etat["pas"]):
        return
    action, arg = etat["pas"][etat["i"]]
    etat["i"] += 1
    if action == "attendre":
        etat["attente"] = arg
    elif action == "preparer":
        preparer()
    elif action == "style":
        style(arg)
    elif action == "vue":
        if not vue(arg):
            etat["journal"].append({"info": "vue absente", "nom": arg})
    elif action == "photo":
        etat["journal"].append({"photo": arg, "t": time.time()})
        cmd("HighResShot 1")
        ecrire()
    elif action == "mesure":
        etat["journal"].append({"mesure": arg, "debut": time.time()})
        cmd("CsvProfile Frames=%(images)s")
        etat["attente"] = 0.0
        etat["pas"].insert(etat["i"], ("images", %(images)s + 15))
        ecrire()
    elif action == "images":
        if arg > 0:
            etat["pas"].insert(etat["i"], ("images", arg - 1))
    elif action == "fin":
        ecrire()
        open(r"%(fini)s", "w").write("fini")
        cmd("quit")
etat["h"] = unreal.register_slate_post_tick_callback(tic)
'''


# ciel Good SKY (S15, 13/11) : avant / après en plein jour, au couchant et de nuit ; HotPoint.Ciel.GoodSky 0 = ancien ciel
CIEL_VERSIONS = {}
for _h, _nom in ((13, "jour"), (19.6, "couchant"), (23, "nuit")):
    CIEL_VERSIONS[f"ancien_{_nom}"] = {"mi": None, "cmds": ["HotPoint.Ciel.GoodSky 0", f"HotPoint.Heure {_h}"], "cvars": {}, "pp": {}}
    CIEL_VERSIONS[f"goodsky_{_nom}"] = {"mi": None, "cmds": ["HotPoint.Ciel.GoodSky 1", f"HotPoint.Heure {_h}"], "cvars": {}, "pp": {}}
CIEL_ORDRE = list(CIEL_VERSIONS)
CIEL_VUES = ["joueur", "rue_cote"]
CIEL_MESURES = ["ancien_jour", "goodsky_jour", "ancien_jour", "goodsky_jour", "ancien_jour"]
POSES = {}
# 13/11 20 h 30 (consigne §22) : rue témoin en pente VIEILLE_VILLE_004 de S9 (bas -143 ; -537 ; z 0,1 m), regard vers la basilique (175 ; -575)
POSE_RUE50 = (-13500, -53800, 180, 7.9, -6.8)      # vue 50_rue_temoin de S9 (photos_jeu.py l.117)
RUE_POSES = {"rue18": (-30000, -56000, 170, 1.5, 63.4), "facade35": (-26614, -52822, 170, 33.0, 146.0),
             "quai33": (-4000, -17900, 170, 0.5, 174.9)}      # vues de S9 (rue témoin, cm et degrés)
TEMOIN_CARTE = "/Game/HotPoint/Style/L_CoinDeRue"
TEMOIN_VUES = ["rue", "large", "voiture_gros_plan", "boutique", "personnage"]


def main():
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    temoin = "--temoin" in sys.argv
    global SORTIE, VUES, VERSIONS, ORDRE, MESURES
    global POSES
    if "--rue" in sys.argv:
        SORTIE = os.path.join(RACINE, "Saved", "Claude", "S15", "rue")
        POSES = RUE_POSES
        VERSIONS = {"actuel": dict(VERSIONS["actuel"], cmds=["HotPoint.Heure 13"]), "A": VERSIONS["A"]}
        ORDRE, VUES, MESURES = ["actuel", "A"], list(RUE_POSES), ["actuel", "A", "actuel"]
    if "--toon" in sys.argv:   # rendu cartoon en post-traitement (consigne §16), même lumière (13 h, Good SKY)
        SORTIE = os.path.join(RACINE, "Saved", "Claude", "S15", "toon")
        POSES = RUE_POSES
        VERSIONS = {"actuel": dict(VERSIONS["actuel"], cmds=["HotPoint.Heure 13"]),
                    "toon": {"mi": "/Game/HotPoint/Style/MI_PP_Toon.MI_PP_Toon", "cmds": ["HotPoint.Heure 13"],
                             "cvars": {"r.MipMapLODBias": 1}, "pp": {}}}
        ORDRE, VUES, MESURES = ["actuel", "toon"], ["joueur", "voiture_gros_plan"] + list(RUE_POSES),             ["actuel", "toon", "actuel", "toon", "actuel"]
    if "--sols" in sys.argv:     # sols au style A (M_HP_Sol) contre ceux de la carte, rendu LÉGER, 13 h
        SORTIE = os.path.join(RACINE, "Saved", "Claude", "S15", "sols")
        POSES = {"rue18": RUE_POSES["rue18"], "quai33": RUE_POSES["quai33"]}
        M, S_ = "/Game/VilleNeuve/Materiaux/", "/Game/HotPoint/Style/"
        TABLE = {M + "MI_VN_Asphalte": S_ + "MI_HP_Sol_Bitume", M + "MI_VN_Trottoir": S_ + "MI_HP_Sol_Trottoir",
                 M + "MI_VN_Dalle": S_ + "MI_HP_Sol_Dalle", M + "MI_VN_Dalle_Grise": S_ + "MI_HP_Sol_Dalle",
                 M + "MI_VN_Bordure": S_ + "MI_HP_Sol_Bordure", M + "MI_VN_Paves": S_ + "MI_HP_Sol_Paves",
                 M + "MI_VN_Beton_Sol": S_ + "MI_HP_Sol_Dalle", M + "MI_VN_Herbe": S_ + "MI_HP_Sol_Herbe",
                 M + "MI_VN_Herbe_Ville": S_ + "MI_HP_Sol_Herbe", M + "MI_VN_Herbe_Parc": S_ + "MI_HP_Sol_Herbe"}
        VERSIONS = {"avant": {"mi": None, "cmds": ["HotPoint.Rendu.Toon 1", "HotPoint.Heure 13", "HotPoint.Meteo SOLEIL"], "cvars": {}, "pp": {}},
                    "apres": {"mi": None, "cmds": ["HotPoint.Rendu.Toon 1", "HotPoint.Heure 13", "HotPoint.Meteo SOLEIL"], "cvars": {}, "pp": {},
                              "remplace": TABLE}}
        ORDRE, VUES, MESURES = ["avant", "apres"], ["joueur", "rasant", "rasant_cote", "rue18", "quai33"],             ["avant", "apres", "avant", "apres", "avant"]
    if "--arbres" in sys.argv:   # feuillage en masses simples (M_HP_Feuillage, Tools/style/creer_feuillage.py) contre celui des packs
        SORTIE = os.path.join(RACINE, "Saved", "Claude", "S15", "arbres")
        POSES = {"rue18": RUE_POSES["rue18"], "quai33": RUE_POSES["quai33"]}
        F = json.load(open(os.path.join(RACINE, "Tools", "style", "feuillage.json"), encoding="utf-8"))
        TABLE = {o: "/Game/HotPoint/Style/" + n for o, n in F["origines"].items()}
        BASE = ["HotPoint.Rendu.Toon 1", "HotPoint.Heure 13", "HotPoint.Meteo SOLEIL"]
        VERSIONS = {"avant": {"mi": None, "cmds": BASE, "cvars": {}, "pp": {}},
                    "apres": {"mi": None, "cmds": BASE, "cvars": {}, "pp": {}, "remplace": TABLE}}
        ORDRE, VUES, MESURES = ["avant", "apres"], ["joueur", "rue18", "quai33"], ["avant", "apres", "avant", "apres", "avant"]
    if "--lumiere" in sys.argv:   # lumière des 8 images du créateur (S15, 13/11 soir) : avant (14 h, lumière d'avant) / après (19 h, dorée)
        SORTIE = os.path.join(RACINE, "Saved", "Claude", "S15", "lumiere")
        POSES = {"rue18": RUE_POSES["rue18"], "quai33": RUE_POSES["quai33"], "rue50": POSE_RUE50}
        B = ["HotPoint.Meteo SOLEIL", "HotPoint.Rendu.Lumiere 1"]
        VERSIONS = {"avant": {"mi": None, "cmds": ["HotPoint.Rendu.Lumiere 0", "HotPoint.Heure 14", "HotPoint.Meteo SOLEIL"],
                              "cvars": {}, "pp": {}},
                    # réglages par défaut du code (19 h 40) : soleil 18 h 30 (27°), ciel Good SKY 1 h 30 plus tôt
                    "v1": {"mi": None, "cmds": B + ["HotPoint.Heure 18.5"], "cvars": {}, "pp": {}},
                    # ciel plus tôt encore (plus bleu), ombres plus violettes
                    "v2": {"mi": None, "cmds": B + ["HotPoint.Heure 18.5", "HotPoint.Lumiere.DecalageCiel -3",
                                                    "HotPoint.Lumiere.CielViolet 0.2", "HotPoint.Lumiere.OmbresViolet 0.1"], "cvars": {}, "pp": {}},
                    # soleil plus bas et plus doré (19 h, 20°), couleurs un peu plus vives
                    "v3": {"mi": None, "cmds": B + ["HotPoint.Heure 19", "HotPoint.Lumiere.DecalageCiel -3", "HotPoint.Lumiere.TempBas 3800",
                                                    "HotPoint.Lumiere.Saturation 1.12", "HotPoint.Lumiere.CielViolet 0.2",
                                                    "HotPoint.Lumiere.OmbresViolet 0.1"], "cvars": {}, "pp": {}}}
        VUES_L = [v for v in next((a.split("=", 1)[1] for a in sys.argv if a.startswith("--vues=")), "joueur,rue18").split(",")]
        ORDRE, VUES, MESURES = ["avant", "v1", "v2", "v3"], VUES_L, ["avant", "v1", "avant", "v3", "avant"]
    if "--pente" in sys.argv:   # rue témoin en pente VIEILLE_VILLE_004 (consigne §22, 14/11) : vues 51 et 52 de S9, 18 h 30, lumière v2
        SORTIE = os.path.join(RACINE, "Saved", "Claude", "S15", "pente")
        # vues de Tools/ville_neuve/photos_jeu.py l.119-120 ; hauteur du sol par la pente moyenne (0,1 m en x = -143, 14,8 m en x = 25) + 0,5 m
        POSES = {"v51": (-2000, -55700, 1310, -5.2, 165.3), "v52": (-11000, -53500, 520, 8.0, -8.0)}
        TABLE = {}
        for orig in [a for a in sys.argv if a.startswith("--chaussee=")]:     # matière de la chaussée de S9 -> pavés de granit
            TABLE[orig.split("=", 1)[1]] = "/Game/HotPoint/Style/MI_HP_Paves_Granit"
        B = ["HotPoint.Meteo SOLEIL", "HotPoint.Rendu.Lumiere 1", "HotPoint.Heure 18.5", "HotPoint.Lumiere.DecalageCiel -3",
             "HotPoint.Lumiere.CielViolet 0.2", "HotPoint.Lumiere.OmbresViolet 0.1"]
        VERSIONS = {"az0": {"mi": None, "cmds": B + ["HotPoint.Lumiere.DecalageAzimut 0"], "cvars": {}, "pp": {}},
                    "az60": {"mi": None, "cmds": B + ["HotPoint.Lumiere.DecalageAzimut 60"], "cvars": {}, "pp": {}, "remplace": TABLE},
                    "az90": {"mi": None, "cmds": B + ["HotPoint.Lumiere.DecalageAzimut 90"], "cvars": {}, "pp": {}, "remplace": TABLE},
                    "az120": {"mi": None, "cmds": B + ["HotPoint.Lumiere.DecalageAzimut 120"], "cvars": {}, "pp": {}, "remplace": TABLE}}
        ORDRE, VUES, MESURES = ["az0", "az60", "az90", "az120"], ["v51", "v52"], ["az0", "az90", "az0"]
    if "--definition" in sys.argv:   # définition de rendu (chef, 13/11, 16 h 40) : 100 % contre le défaut (~62 %) et 50 %, même vue
        SORTIE = os.path.join(RACINE, "Saved", "Claude", "S15", "definition")
        POSES = {"rue18": RUE_POSES["rue18"]}
        B = ["HotPoint.Rendu.Toon 1", "HotPoint.Heure 13", "HotPoint.Meteo SOLEIL"]
        VERSIONS = {"d100": {"mi": None, "cmds": B + ["r.ScreenPercentage 100"], "cvars": {}, "pp": {}},
                    "d62": {"mi": None, "cmds": B + ["r.ScreenPercentage 62.5"], "cvars": {}, "pp": {}},
                    "d50": {"mi": None, "cmds": B + ["r.ScreenPercentage 50"], "cvars": {}, "pp": {}}}
        ORDRE, VUES, MESURES = ["d100", "d62", "d50"], ["joueur", "rue18"], ["d100", "d62", "d50", "d100", "d62", "d50"]
    if "--toon3" in sys.argv:    # les 3 forces de l'interrupteur du jeu HotPoint.Rendu.Toon (chef, 13/11)
        SORTIE = os.path.join(RACINE, "Saved", "Claude", "S15", "toon3")
        POSES = {"rue18": RUE_POSES["rue18"], "quai33": RUE_POSES["quai33"]}
        VERSIONS = {f"n{k}": {"mi": None, "cmds": [f"HotPoint.Rendu.Toon {k}", "HotPoint.Heure 13"], "cvars": {}, "pp": {}}
                    for k in range(4)}
        ORDRE, VUES = ["n0", "n1", "n2", "n3"], ["joueur", "rasant", "rasant_cote", "voiture_gros_plan", "rue18", "quai33"]
        MESURES = ["n0", "n1", "n0", "n2", "n0", "n3", "n0"]
    if "--toon-jeu" in sys.argv:   # contrôle du réglage du jeu HotPoint.Rendu.Toon (HotPointCiel), sans matière posée par l'outil
        SORTIE = os.path.join(RACINE, "Saved", "Claude", "S15", "toon_jeu")
        POSES = {"rue18": RUE_POSES["rue18"]}
        VERSIONS = {"actuel": {"mi": None, "cmds": ["HotPoint.Rendu.Toon 0", "HotPoint.Heure 13"], "cvars": {}, "pp": {}},
                    "toon": {"mi": None, "cmds": ["HotPoint.Rendu.Toon 1", "HotPoint.Heure 13"], "cvars": {}, "pp": {}}}
        ORDRE, VUES, MESURES = ["actuel", "toon"], ["joueur", "rue18"], ["actuel", "toon", "actuel"]
    if "--ciel" in sys.argv:
        SORTIE = os.path.join(RACINE, "Saved", "Claude", "S15", "ciel")
        VERSIONS, ORDRE, VUES, MESURES = CIEL_VERSIONS, CIEL_ORDRE, CIEL_VUES, CIEL_MESURES
    if temoin:
        SORTIE = os.path.join(RACINE, "Saved", "Claude", "S15", "style_temoin")
        VUES = TEMOIN_VUES
    if lancer.compilation_en_cours():
        raise SystemExit("une compilation est en cours (FILE-UNREAL.md) : on attend")
    os.makedirs(SORTIE, exist_ok=True)
    heure = time.strftime("%Y%m%d_%H%M%S")
    temp = tempfile.mkdtemp(prefix="s15_style_")
    journal, fini, etapes = (os.path.join(temp, n) for n in ("jeu.log", "fini.txt", "etapes.json"))
    script = os.path.join(temp, "versions_jeu.py")
    with open(script, "w", encoding="utf-8") as f:
        f.write(JEU % {"poses": json.dumps(POSES), "monde": (TEMOIN_CARTE + ".L_CoinDeRue") if temoin else "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve",
                       "temoin": temoin, "versions": json.dumps(VERSIONS), "ordre": json.dumps(ORDRE), "vues": json.dumps(VUES),
                       "mesures": json.dumps(MESURES), "etapes": etapes, "fini": fini, "images": IMAGES})
    avant_csv = set(glob.glob(os.path.join(CSV_DOSSIER, "*.csv")))
    avant_png = set(glob.glob(os.path.join(PHOTOS, "*.png")))
    ligne = [os.path.join(lancer_unreal.MOTEUR, "UnrealEditor.exe"), os.path.join(RACINE, "HotPoint.uproject"),
             (TEMOIN_CARTE + "?game=/Script/Engine.GameModeBase") if temoin else
             "/Game/VilleNeuve/L_VilleNeuve?game=/Script/HotPoint.HotPointJeuGameMode", "-game", "-windowed",
             f"-ResX={RESOLUTION[0]}", f"-ResY={RESOLUTION[1]}", "-nosplash", "-NoSound", "-asyncstaticmeshcompilation=0",
             "-dpcvars=r.Shadow.Virtual.Enable=0,Editor.AsyncStaticMeshCompilation=0",
             "-ExecCmds=" + ", ".join((LANCEMENT[:3] + LANCEMENT[5:] if temoin else LANCEMENT) + [f"py {script}"]),
             f"-abslog={journal}"]
    debut = time.time()
    jeu = subprocess.Popen(ligne)
    while time.time() - debut < 1200 and jeu.poll() is None and not os.path.exists(fini):
        time.sleep(3)
    time.sleep(5)
    if jeu.poll() is None:
        try:
            jeu.wait(timeout=30)
        except subprocess.TimeoutExpired:
            jeu.kill()
    if os.path.exists(journal):
        shutil.copy(journal, os.path.join(SORTIE, f"jeu_{heure}.log"))
    pas = json.load(open(etapes, encoding="utf-8")) if os.path.exists(etapes) else []
    lignes = [f"TSA-1 versions {heure} : {'coin de rue témoin L_CoinDeRue' if temoin else 'L_VilleNeuve'}, {RESOLUTION[0]}x{RESOLUTION[1]}, heure 18 h 30, soleil"
              + ("" if os.path.exists(fini) else " -- PARTIEL")]
    lignes += [f"  {p['info']} : {p.get('nom')} ({p.get('distance_m', 0):.0f} m)" for p in pas if "info" in p]
    photos = sorted(f for f in glob.glob(os.path.join(PHOTOS, "*.png")) if f not in avant_png)
    noms = [p["photo"] for p in pas if "photo" in p]
    for nom, f in zip(noms, photos):
        shutil.copy(f, os.path.join(SORTIE, nom + ".png"))
    lignes.append(f"photos : {len(photos)} prises pour {len(noms)} demandées -> Saved/Claude/S15/style/")
    csvs = sorted(f for f in glob.glob(os.path.join(CSV_DOSSIER, "*.csv")) if f not in avant_csv)
    mesures = [p["mesure"] for p in pas if "mesure" in p]
    base = None
    lignes.append(f"{'version':8s} {'img/s':>6s} {'pire1%':>7s} {'jeu':>5s} {'rendu':>6s} {'GPU':>5s} {'VRAM Mo':>8s} "
                  f"{'Δimg/s':>7s} {'ΔGPU':>6s}")
    for nom, f in zip(mesures, csvs):
        moy, temps, _ = lire_csv.lire(f, ote=10)
        if not temps:
            continue
        fps = 1000 / (sum(temps) / len(temps))
        pire = 1000 / temps[int(0.99 * (len(temps) - 1))]
        val = (fps, pire, moy.get("GameThreadTime", 0), moy.get("RenderThreadTime", 0), moy.get("GPUTime", 0),
               moy.get("GPUMem/LocalUsedMB", 0))
        if nom in ("actuel", "n0", "avant") or nom.startswith("ancien"):
            base = val
            ecart = ""
        else:
            ecart = f" {val[0] - base[0]:+7.1f} {val[4] - base[4]:+6.1f}" if base else ""
        lignes.append(f"{nom:8s} {val[0]:6.1f} {val[1]:7.1f} {val[2]:5.1f} {val[3]:6.1f} {val[4]:5.1f} {val[5]:8.0f}{ecart}")
    rapport = os.path.join(SORTIE, f"versions_{heure}.txt")
    open(rapport, "w", encoding="utf-8").write("\n".join(lignes) + "\n")
    print("\n".join(lignes))


if __name__ == "__main__":
    main()
