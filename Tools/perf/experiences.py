"""Expériences de performance A/B dans UNE partie lancée (S15 performances, fiche TASKS/TP2-performances.md).

  python -I Tools/perf/experiences.py                    # liste « complete » (LISTES ci-dessous), vue de départ
  python -I Tools/perf/experiences.py --liste=courte     # base seule (contrôle rapide des réglages du dépôt)
  python -I Tools/perf/experiences.py --recensement      # recensement seul (pas de mesures)

Méthode (Epic, « Performance and Profiling », « CSV Profiler », « Stat commands ») : on lance le jeu comme
Tools/ville_neuve/mesurer_fps.py (L_VilleNeuve, 3440 x 1440 fenêtré, sans limite d'images, son coupé), on laisse chauffer, puis
pour chaque expérience : une mesure de base, puis on applique des commandes (drapeaux d'affichage « ShowFlag.X 0 », variables
« r.X v ») ou on cache un système (classe d'acteur, ou maillages d'un dossier), on attend 2 s, on enregistre IMAGES images avec
CsvProfile (temps de chaque passe de la carte graphique compris : r.GPUCsvStatsEnabled 1), on remet tout comme avant. Même PC,
même vue, même moment, base juste avant (A/B/A/B) : l'écart dit ce que coûte chaque chose (fil de jeu, de rendu, carte graphique).
Le recensement compte les primitives par classe d'acteur (instances, ombre) ; « ProfileGPU » écrit une image détaillée au journal.

Sorties : Saved/Claude/S15/experiences_<heure>.txt (tableau), recensement_<heure>.json, jeu_<heure>.log. Refuse si un Unreal
tourne. Un résultat partiel est gardé si la partie s'arrête en route.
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
sys.path.insert(0, ICI)
sys.dont_write_bytecode = True
import lancer_unreal  # noqa: E402
import lire_csv  # noqa: E402

RACINE = lancer_unreal.RACINE
CSV_DOSSIER = os.path.join(RACINE, "Saved", "Profiling", "CSV")
SORTIE = os.path.join(RACINE, "Saved", "Claude", "S15")
RESOLUTION = ("3440", "1440")
IMAGES = 240
CHAUFFE_S = 25.0
REPOS_S = 2.0
ATTENTE_MAX_S = 1100
LANCEMENT = ["HotPoint.Personnage.Ecran 0", "t.MaxFPS 0", "r.VSync 0", "r.GPUCsvStatsEnabled 1"]

# (nom, commandes, caches) : commandes « r.X v » / « ShowFlag.X v » remises à leur valeur d'avant ; caches = classes d'acteurs
# (nom exact) ou « maillage:/Game/Dossier/ » (composants instanciés dont le maillage est dans ce dossier).
# Chaque expérience est précédée d'une mesure de base (A/B/A/B) : l'écart se lit contre la base juste avant (pas de dérive).
LISTES = {
    "complete": [
        ("occlusion HZB (r.HZBOcclusion 1)", ["r.HZBOcclusion 1"], []),
        ("cache des ombres CSM (r.Shadow.CSMCaching 1)", ["r.Shadow.CSMCaching 1"], []),
        ("3 cascades d'ombre (r.Shadow.CSM.MaxCascades 3)", ["r.Shadow.CSM.MaxCascades 3"], []),
        ("ombres à 75 % de distance (r.Shadow.DistanceScale 0.75)", ["r.Shadow.DistanceScale 0.75"], []),
        ("sans ombres dynamiques (ShowFlag.DynamicShadows 0) [repère]", ["ShowFlag.DynamicShadows 0"], []),
        ("historique TSR 100 % (r.TSR.History.ScreenPercentage 100)", ["r.TSR.History.ScreenPercentage 100"], []),
        ("définition 50 % (r.ScreenPercentage 50) [repère]", ["r.ScreenPercentage 50"], []),
        ("sans Lumen GI (r.Lumen.DiffuseIndirect.Allow 0) [repère]", ["r.Lumen.DiffuseIndirect.Allow 0"], []),
        ("sans reflets Lumen (r.Lumen.Reflections.Allow 0) [repère]", ["r.Lumen.Reflections.Allow 0"], []),
        ("sans nuages volumétriques (ShowFlag.Cloud 0) [repère]", ["ShowFlag.Cloud 0"], []),
        ("sans brouillard volumétrique (ShowFlag.VolumetricFog 0) [repère]", ["ShowFlag.VolumetricFog 0"], []),
        ("Nanite 2 pixels par arête (r.Nanite.MaxPixelsPerEdge 2)", ["r.Nanite.MaxPixelsPerEdge 2"], []),
        ("cacher le décor de la carte (acteurs Actor : HISM de TM3/S9)", [], ["Actor"]),
        ("cacher les arbres des packs (DZ_Assets, CityStreets Foliage)", [],
         ["maillage:/Game/DZ_Assets/", "maillage:/Game/CityStreets/Meshes/Foliage/"]),
        ("cacher commerces S13 (commerces, employés, articles, caméras, enregistreurs, distributeurs, banque)", [],
         ["HotPointCommerce", "HotPointEmploye", "HotPointArticle", "HotPointCameraVille", "HotPointEnregistreur",
          "HotPointDistributeur", "HotPointBanque"]),
        ("cacher voitures S2 et circulation S3", [], ["HotPointVoiture", "HotPointVoitureCirculation"]),
        ("sans personnages (ShowFlag.SkeletalMeshes 0)", ["ShowFlag.SkeletalMeshes 0"], []),
        ("sans décalques (ShowFlag.Decals 0)", ["ShowFlag.Decals 0"], []),
        ("ensemble : HZB + historique TSR 100 %", ["r.HZBOcclusion 1", "r.TSR.History.ScreenPercentage 100"], []),
    ],
    "courte": [],
    # 13/11 après-midi : contrôle des réglages du dépôt (HZB, réserve, plafonds) et coût des ajouts de S9 sur la rue témoin
    "controle": [
        ("cacher corniches et bandeaux City (S9, rue témoin)", [], ["maillage:/Game/City/Assets/Buildings/"]),
        ("cacher grillages CityStreets (S9)", [], ["maillage:/Game/CityStreets/Meshes/ChainlinkFence/"]),
        ("cacher les hêtres CityStreets (S9)", [], ["maillage:/Game/CityStreets/Meshes/Foliage/Trees/"]),
        ("sans occlusion HZB (r.HZBOcclusion 0) [contrôle du réglage]", ["r.HZBOcclusion 0"], []),
    ],
    # 13/11, 16 h 10 (chef) : centre au kit A de S19 (324 immeubles, 74 000 pièces, un composant à instances par pièce) :
    # 72 images/s, pire 1 % 42 chez S9 ; ce qui remonte sans reconstruire (réglages) et ce que coûte chaque famille de pièces
    "kit": [
        ("cacher tout le kit de façades [repère]", [], ["maillage:/Game/VilleNeuve/Facades/Pieces/"]),
        ("cacher les vitres du kit (translucides, hors Nanite)", [], ["maillage:/Game/VilleNeuve/Facades/Pieces/SM_FAC_Vitre"]),
        ("cacher les stores du kit (ombres)", [], ["maillage:/Game/VilleNeuve/Facades/Pieces/SM_FAC_Store"]),
        ("cacher couronnements et bandeaux (ombres)", [], ["maillage:/Game/VilleNeuve/Facades/Pieces/SM_FAC_Couronnement",
         "maillage:/Game/VilleNeuve/Facades/Pieces/SM_FAC_Bandeau", "maillage:/Game/VilleNeuve/Facades/Pieces/SM_FAC_Mod_"]),
        ("cacher toits du kit (tuiles, souches, clims, édicules)", [], ["maillage:/Game/VilleNeuve/Facades/Pieces/SM_FAC_Toit_"]),
        ("cacher voitures garées et circulation", [], ["HotPointVoiture", "HotPointVoitureCirculation"]),
        ("petits porteurs d'ombre ôtés (r.Shadow.RadiusThreshold 0.03)", ["r.Shadow.RadiusThreshold 0.03"], []),
        ("ombres à 75 % de distance (r.Shadow.DistanceScale 0.75)", ["r.Shadow.DistanceScale 0.75"], []),
        ("3 cascades d'ombre (r.Shadow.CSM.MaxCascades 3)", ["r.Shadow.CSM.MaxCascades 3"], []),
        ("Nanite 2 pixels par arête (r.Nanite.MaxPixelsPerEdge 2)", ["r.Nanite.MaxPixelsPerEdge 2"], []),
        ("translucides en basse définition (r.SeparateTranslucencyScreenPercentage 50)",
         ["r.SeparateTranslucencyScreenPercentage 50"], []),
    ],
    # 13/11, 16 h 25 : ensembles de réglages sans gel (3440 x 1440, départ)
    "ensemble": [
        ("A : Nanite 2 px + 3 cascades", ["r.Nanite.MaxPixelsPerEdge 2", "r.Shadow.CSM.MaxCascades 3"], []),
        ("B : A + ombres à 85 % de distance", ["r.Nanite.MaxPixelsPerEdge 2", "r.Shadow.CSM.MaxCascades 3",
         "r.Shadow.DistanceScale 0.85"], []),
        ("C : B + Nanite 3 px dans les ombres seulement (r.Nanite.ShadowPixelsPerEdgeScale... repère : Nanite 3 px)",
         ["r.Nanite.MaxPixelsPerEdge 3", "r.Shadow.CSM.MaxCascades 3", "r.Shadow.DistanceScale 0.85"], []),
        ("D : définition de rendu 50 % au lieu de ~56 % (r.ScreenPercentage 50) [repère]", ["r.ScreenPercentage 50"], []),
    ],
    # 13/11, 16 h 40 (chef) : définition de rendu en 3440 x 1440 ; le moteur rend déjà à ~62 % par défaut (BaseEngine.ini,
    # [Rendering.AutoScreenPercentage] : écran 1440 -> rendu 900 lignes), agrandi par TSR
    "definition": [
        ("définition 100 % (r.ScreenPercentage 100)", ["r.ScreenPercentage 100"], []),
        ("définition 85 % (r.ScreenPercentage 85)", ["r.ScreenPercentage 85"], []),
        ("définition 80 % (r.ScreenPercentage 80)", ["r.ScreenPercentage 80"], []),
        ("définition 50 % (r.ScreenPercentage 50)", ["r.ScreenPercentage 50"], []),
    ],
    # 13/11, tour 2 : les ombres en cascades du décor Nanite font 5,8 ms de carte graphique (ShadowDepths)
    "ombres": [
        ("occlusion HZB (r.HZBOcclusion 1)", ["r.HZBOcclusion 1"], []),
        ("3 cascades d'ombre (r.Shadow.CSM.MaxCascades 3)", ["r.Shadow.CSM.MaxCascades 3"], []),
        ("ombres à 75 % de distance (r.Shadow.DistanceScale 0.75)", ["r.Shadow.DistanceScale 0.75"], []),
        ("cascades en 1536 (r.Shadow.MaxCSMResolution 1536)", ["r.Shadow.MaxCSMResolution 1536"], []),
        ("Nanite 2 pixels par arête (r.Nanite.MaxPixelsPerEdge 2)", ["r.Nanite.MaxPixelsPerEdge 2"], []),
        ("ombres Nanite en calcul asynchrone (r.Nanite.AsyncRasterization.ShadowDepths 1)",
         ["r.Nanite.AsyncRasterization.ShadowDepths 1"], []),
        ("petits porteurs d'ombre ôtés (r.Shadow.RadiusThreshold 0.03)", ["r.Shadow.RadiusThreshold 0.03"], []),
        ("historique TSR 100 % (r.TSR.History.ScreenPercentage 100)", ["r.TSR.History.ScreenPercentage 100"], []),
        ("cacher les arbres City (S9, 1 755)", [], ["maillage:/Game/City/Assets/Foliage/"]),
        ("cacher les hêtres CityStreets (S9, 2 986)", [], ["maillage:/Game/CityStreets/Meshes/Foliage/Trees/"]),
        ("cacher les garde-corps Mega (S9, 2 694)", [], ["maillage:/Game/Mega_Street_Props_Pack/"]),
        ("ensemble A : HZB + 3 cascades + TSR 100 % + async", ["r.HZBOcclusion 1", "r.Shadow.CSM.MaxCascades 3",
         "r.TSR.History.ScreenPercentage 100", "r.Nanite.AsyncRasterization.ShadowDepths 1"], []),
        ("ensemble B : A + 75 % de distance + Nanite 2 px", ["r.HZBOcclusion 1", "r.Shadow.CSM.MaxCascades 3",
         "r.TSR.History.ScreenPercentage 100", "r.Nanite.AsyncRasterization.ShadowDepths 1", "r.Shadow.DistanceScale 0.75",
         "r.Nanite.MaxPixelsPerEdge 2"], []),
    ],
    # 13/11 : retour à 90 images/s (consigne §13) ; candidats réglages de rendu (fichiers de S15) et poids des systèmes
    "perf": [
        ("occlusion HZB (r.HZBOcclusion 1)", ["r.HZBOcclusion 1"], []),
        ("3 cascades d'ombre (r.Shadow.CSM.MaxCascades 3)", ["r.Shadow.CSM.MaxCascades 3"], []),
        ("ombres à 75 % de distance (r.Shadow.DistanceScale 0.75)", ["r.Shadow.DistanceScale 0.75"], []),
        ("petits porteurs d'ombre ôtés (r.Shadow.RadiusThreshold 0.03)", ["r.Shadow.RadiusThreshold 0.03"], []),
        ("historique TSR 100 % (r.TSR.History.ScreenPercentage 100)", ["r.TSR.History.ScreenPercentage 100"], []),
        ("Nanite 2 pixels par arête (r.Nanite.MaxPixelsPerEdge 2)", ["r.Nanite.MaxPixelsPerEdge 2"], []),
        ("réserve de textures 2000 Mo (r.Streaming.PoolSize 2000)", ["r.Streaming.PoolSize 2000"], []),
        ("sans ombres dynamiques (ShowFlag.DynamicShadows 0) [repère]", ["ShowFlag.DynamicShadows 0"], []),
        ("sans maillages Nanite (ShowFlag.NaniteMeshes 0) [repère]", ["ShowFlag.NaniteMeshes 0"], []),
        ("sans maillages instanciés (ShowFlag.InstancedStaticMeshes 0) [repère]", ["ShowFlag.InstancedStaticMeshes 0"], []),
        ("sans Lumen GI (r.Lumen.DiffuseIndirect.Allow 0) [repère]", ["r.Lumen.DiffuseIndirect.Allow 0"], []),
        ("cacher commerces et banque S13", [],
         ["HotPointCommerce", "HotPointEmploye", "HotPointArticle", "HotPointCameraVille", "HotPointEnregistreur",
          "HotPointDistributeur", "HotPointBanque"]),
        ("cacher voitures S2 et circulation S3", [], ["HotPointVoiture", "HotPointVoitureCirculation"]),
        ("sans personnages (ShowFlag.SkeletalMeshes 0) [repère]", ["ShowFlag.SkeletalMeshes 0"], []),
        ("ensemble : HZB + 3 cascades + TSR 100 % + réserve 2000 [tour 1]",
         ["r.HZBOcclusion 1", "r.Shadow.CSM.MaxCascades 3", "r.TSR.History.ScreenPercentage 100", "r.Streaming.PoolSize 2000"], []),
    ],
}

JEU = r'''import json, time, unreal
E = json.loads(r"""%(experiences)s""")
etat = {"t": 0.0, "i": -1, "phase": "chauffe", "attente": 0.0, "images": 0, "avant": {}, "caches": [], "comps": [], "journal": []}
MONDE = "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"
def monde():
    return unreal.find_object(None, MONDE)
def cmd(c):
    unreal.SystemLibrary.execute_console_command(monde(), c)
def valeur(nom):
    try:
        return unreal.SystemLibrary.get_console_variable_float_value(nom)
    except Exception:
        return None
def ecrire_journal():
    json.dump(etat["journal"], open(r"%(etapes)s", "w", encoding="utf-8"), indent=1)
def recenser():
    w = monde()
    res = {"cvars": {}, "groupes": {}, "totaux": {}}
    for n in ("r.ScreenPercentage", "r.HZBOcclusion", "r.Shadow.CSM.MaxCascades", "r.Shadow.DistanceScale",
              "r.Shadow.MaxCSMResolution", "r.Shadow.RadiusThreshold", "r.ViewDistanceScale", "r.AntiAliasingMethod",
              "r.Shadow.Virtual.Enable", "r.Nanite", "r.Lumen.DiffuseIndirect.Allow", "r.DynamicGlobalIlluminationMethod",
              "r.ReflectionMethod", "r.SkeletalMeshLODBias", "foliage.LODDistanceScale", "r.StaticMeshLODDistanceScale",
              "sg.ShadowQuality", "sg.ViewDistanceQuality", "sg.GlobalIlluminationQuality", "sg.ResolutionQuality",
              "sg.AntiAliasingQuality", "r.TSR.History.ScreenPercentage", "r.Streaming.PoolSize", "a.URO.Enable",
              "r.Shadow.CSMCaching", "r.Nanite.MaxPixelsPerEdge", "r.MaxAnisotropy"):
        res["cvars"][n] = valeur(n)
    tot = {"acteurs": 0, "primitives": 0, "visibles": 0, "instances": 0}
    for a in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.Actor):
        tot["acteurs"] += 1
        ca = a.get_class().get_name()
        res.setdefault("acteurs_par_classe", {})[ca] = res.setdefault("acteurs_par_classe", {}).get(ca, 0) + 1
        cache = a.get_editor_property("hidden")
        for c in a.get_components_by_class(unreal.PrimitiveComponent):
            tot["primitives"] += 1
            if cache or not c.is_visible():
                continue
            tot["visibles"] += 1
            n_inst = c.get_instance_count() if isinstance(c, unreal.InstancedStaticMeshComponent) else 1
            try:
                ombre = bool(c.get_editor_property("cast_shadow"))
            except Exception:
                ombre = False
            g = res["groupes"].setdefault(ca + " | " + c.get_class().get_name(), {"composants": 0, "instances": 0, "ombre": 0})
            g["composants"] += 1
            g["instances"] += n_inst
            g["ombre"] += 1 if ombre else 0
            tot["instances"] += n_inst
    res["totaux"] = tot
    pion = unreal.GameplayStatics.get_player_pawn(w, 0)
    if pion:
        l = pion.get_actor_location()
        res["vue"] = [l.x, l.y, l.z]
    json.dump(res, open(r"%(recensement)s", "w", encoding="utf-8"), indent=1)
def appliquer(e):
    etat["avant"] = {}
    for c in e[1]:
        nom = c.partition(" ")[0]
        etat["avant"][nom] = valeur(nom)
        cmd(c)
    etat["caches"], etat["comps"] = [], []
    classes = [k for k in e[2] if not k.startswith("maillage:")]
    dossiers = [k[len("maillage:"):] for k in e[2] if k.startswith("maillage:")]
    if classes or dossiers:
        for a in unreal.GameplayStatics.get_all_actors_of_class(monde(), unreal.Actor):
            if classes and a.get_class().get_name() in classes and not a.get_editor_property("hidden"):
                a.set_actor_hidden_in_game(True)
                etat["caches"].append(a)
            if dossiers:
                for c in a.get_components_by_class(unreal.InstancedStaticMeshComponent):
                    m = c.get_editor_property("static_mesh")
                    if m and c.is_visible() and any(m.get_path_name().startswith(d) for d in dossiers):
                        c.set_visibility(False)
                        etat["comps"].append(c)
def defaire():
    for nom, v in etat["avant"].items():
        if v is not None:
            cmd(nom + " " + (str(int(v)) if float(v).is_integer() else str(v)))
    for a in etat["caches"]:
        try:
            a.set_actor_hidden_in_game(False)
        except Exception:
            pass
    for c in etat["comps"]:
        try:
            c.set_visibility(True)
        except Exception:
            pass
    etat["caches"], etat["comps"] = [], []
def tic(dt):
    etat["t"] += dt
    if etat["phase"] == "chauffe":
        if etat["t"] < %(chauffe)s:
            return
        VUE = %(vue)s
        if VUE:   # vue imposée (x, y, z en cm, tangage, lacet) : joueur posé en vol, comme Tools/ville_neuve/photos_jeu.py
            w = monde()
            p = unreal.GameplayStatics.get_player_pawn(w, 0)
            if p:
                mv = p.get_component_by_class(unreal.CharacterMovementComponent)
                if mv:
                    mv.set_movement_mode(unreal.MovementMode.MOVE_FLYING)
                p.set_actor_location(unreal.Vector(VUE[0], VUE[1], VUE[2]), False, True)
                unreal.GameplayStatics.get_player_controller(w, 0).set_control_rotation(
                    unreal.Rotator(roll=0, pitch=VUE[3], yaw=VUE[4]))
        recenser()
        cmd("r.ProfileGPU.ShowUI 0")
        cmd("ProfileGPU")
        etat["phase"] = "fin" if %(recensement_seul)s else "suivante"
        return
    if etat["phase"] == "suivante":
        etat["i"] += 1
        if etat["i"] >= len(E):
            etat["phase"] = "fin"
        else:
            appliquer(E[etat["i"]])
            etat["phase"] = "repos"
            etat["attente"] = 0.0
            return
    if etat["phase"] == "repos":
        etat["attente"] += dt
        if etat["attente"] >= %(repos)s:
            etat["journal"].append({"nom": E[etat["i"]][0], "debut": time.time(),
                                    "caches": len(etat["caches"]) + len(etat["comps"])})
            cmd("CsvProfile Frames=%(images)s")
            etat["phase"] = "mesure"
            etat["images"] = 0
        return
    if etat["phase"] == "mesure":
        etat["images"] += 1
        if etat["images"] >= %(images)s + 15:
            etat["journal"][-1]["fin"] = time.time()
            ecrire_journal()
            defaire()
            etat["phase"] = "suivante"
        return
    if etat["phase"] == "fin":
        etat["phase"] = "quitter"
        ecrire_journal()
        open(r"%(fini)s", "w").write("fini")
        cmd("quit")
etat["h"] = unreal.register_slate_post_tick_callback(tic)
'''


def ecarts_gpu(base, exp, n=4):
    """Les passes de la carte graphique (colonnes GPU/...) qui changent le plus entre la base et l'expérience."""
    noms = [k for k in set(base) | set(exp) if k.startswith("GPU/") and k != "GPU/Total"]
    d = sorted(((exp.get(k, 0) - base.get(k, 0), k) for k in noms), key=lambda x: abs(x[0]), reverse=True)[:n]
    return ", ".join(f"{k[4:]} {v:+.2f}" for v, k in d if abs(v) >= 0.1)


def main():
    os.makedirs(SORTIE, exist_ok=True)
    global RESOLUTION
    RESOLUTION = next((tuple(a.split("=", 1)[1].split("x")) for a in sys.argv if a.startswith("--res=")), RESOLUTION)
    nom_liste = next((a.split("=", 1)[1] for a in sys.argv if a.startswith("--liste=")), "complete")
    global CHAUFFE_S
    CHAUFFE_S = float(next((a.split("=", 1)[1] for a in sys.argv if a.startswith("--chauffe=")), CHAUFFE_S))
    sys.path.insert(0, os.path.join(os.path.dirname(ICI), "style"))
    import lancer   # même garde que les outils du style : compilation, import de voitures, reconstruction de la carte
    if lancer.compilation_en_cours() or lancer.unreal_ouverts() >= 3:
        raise SystemExit("une compilation, un gel ou 3 Unreal en cours (FILE-UNREAL.md) : on attend")
    autres = lancer.unreal_ouverts()   # règle du 12/11 : jusqu'à 3 Unreal ; la mesure le dit (base juste avant chaque essai)
    experiences = [("base", [], [])]
    for e in LISTES[nom_liste]:
        experiences += [("base", [], []), e]
    experiences.append(("base (fin)", [], []))
    seul = "--recensement" in sys.argv
    # --vue=x,y,z,tangage,lacet (cm, degrés) : mesurer depuis une vue de la carte (ex. rue témoin de S9, vue 18)
    vue = next(([float(v) for v in a.split("=", 1)[1].split(",")] for a in sys.argv if a.startswith("--vue=")), None)
    heure = time.strftime("%Y%m%d_%H%M%S")
    temp = tempfile.mkdtemp(prefix="s15_")
    journal = os.path.join(temp, "jeu.log")
    fini = os.path.join(temp, "fini.txt")
    etapes_json = os.path.join(temp, "etapes.json")
    recensement = os.path.join(SORTIE, f"recensement_{heure}.json")
    script = os.path.join(temp, "experiences_jeu.py")
    with open(script, "w", encoding="utf-8") as f:
        f.write(JEU % {"experiences": json.dumps(experiences, ensure_ascii=False), "chauffe": CHAUFFE_S, "repos": REPOS_S,
                       "images": IMAGES, "recensement": recensement, "fini": fini, "etapes": etapes_json,
                       "recensement_seul": seul, "vue": vue})
    avant = set(glob.glob(os.path.join(CSV_DOSSIER, "*.csv")))
    ligne = [os.path.join(lancer_unreal.MOTEUR, "UnrealEditor.exe"), os.path.join(RACINE, "HotPoint.uproject"),
             "/Game/VilleNeuve/L_VilleNeuve?game=/Script/HotPoint.HotPointJeuGameMode", "-game", "-windowed",
             f"-ResX={RESOLUTION[0]}", f"-ResY={RESOLUTION[1]}", "-nosplash", "-NoSound", "-asyncstaticmeshcompilation=0",
             "-dpcvars=r.Shadow.Virtual.Enable=0,Editor.AsyncStaticMeshCompilation=0",
             "-ExecCmds=" + ", ".join(LANCEMENT + [f"py {script}"]), f"-abslog={journal}"]
    debut = time.time()
    jeu = subprocess.Popen(ligne)
    try:
        while time.time() - debut < ATTENTE_MAX_S and jeu.poll() is None and not os.path.exists(fini):
            time.sleep(3)
        time.sleep(5)
    finally:
        if jeu.poll() is None:
            try:
                jeu.wait(timeout=30)
            except subprocess.TimeoutExpired:
                jeu.kill()
                jeu.wait()
    if os.path.exists(journal):
        shutil.copy(journal, os.path.join(SORTIE, f"jeu_{heure}.log"))
    etapes = json.load(open(etapes_json, encoding="utf-8")) if os.path.exists(etapes_json) else []
    neufs = sorted(f for f in glob.glob(os.path.join(CSV_DOSSIER, "*.csv")) if f not in avant)
    rapport = os.path.join(SORTIE, f"experiences_{heure}.txt")
    lignes = [f"S15 expériences {heure} : L_VilleNeuve, {RESOLUTION[0]}x{RESOLUTION[1]}, {IMAGES} images par mesure, chauffe "
              f"{CHAUFFE_S:.0f} s, base mesurée juste avant chaque expérience ; {autres} autre(s) Unreal ouvert(s) au départ"
              + ("" if os.path.exists(fini) else " -- PARTIEL : la partie s'est arrêtée en route"),
              f"{'expérience':70s} {'img/s':>6s} {'pire1%':>6s} {'jeu':>5s} {'rendu':>5s} {'GPU':>5s} {'appels':>6s} | "
              f"{'Δjeu':>5s} {'Δrendu':>6s} {'ΔGPU':>5s} {'Δimg/s':>6s}  passes GPU qui bougent (ms)"]
    base, base_moy = None, {}
    for e, fichier in zip(etapes, neufs):
        moy, temps, _ = lire_csv.lire(fichier, ote=10)   # mesure lancée en pleine partie : seules 10 images ôtées
        if not temps:
            lignes.append(f"{e['nom'][:70]:70s} (aucune image)")
            continue
        fps = 1000 / (sum(temps) / len(temps))
        pire = 1000 / temps[int(0.99 * (len(temps) - 1))]
        val = (fps, pire, moy.get("GameThreadTime", 0), moy.get("RenderThreadTime", 0), moy.get("GPUTime", 0),
               moy.get("RHI/DrawCalls", 0))
        tete = f"{e['nom'][:70]:70s} {val[0]:6.1f} {val[1]:6.1f} {val[2]:5.1f} {val[3]:5.1f} {val[4]:5.1f} {val[5]:6.0f} | "
        if e["nom"].startswith("base"):
            if base is None:
                gros = sorted(((v, k) for k, v in moy.items() if k.startswith("GPU/") and k != "GPU/Total"), reverse=True)[:14]
                lignes.append(tete + " (première base) passes : " + ", ".join(f"{k[4:]} {v:.2f}" for v, k in gros))
            base, base_moy = val, moy
            continue
        lignes.append(tete + f"{val[2] - base[2]:+5.1f} {val[3] - base[3]:+6.1f} {val[4] - base[4]:+5.1f} "
                      f"{val[0] - base[0]:+6.1f}  " + ecarts_gpu(base_moy, moy)
                      + (f"  ({e['caches']} cachés)" if e.get("caches") else ""))
    if len(neufs) != len(etapes):
        lignes.append(f"ATTENTION : {len(neufs)} fichiers du profileur pour {len(etapes)} mesures (appariement par ordre)")
    lignes.append(f"recensement : {os.path.relpath(recensement, RACINE)} ; journal : Saved/Claude/S15/jeu_{heure}.log")
    with open(rapport, "w", encoding="utf-8") as f:
        f.write("\n".join(lignes) + "\n")
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    print("\n".join(lignes))


if __name__ == "__main__":
    main()
