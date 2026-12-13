# -*- coding: utf-8 -*-
"""Lot de la fiche TC1 (S2 voitures-police, 11/11) : nettoie dans Blender sans écran les 20 voitures jouables et la voiture de service
de la police, puis rend leur contrôle en image (4 angles). Rien n'est envoyé dans Git : sortie dans Saved/Claude/TC1/propres/<Nom>/.

  python -I Tools/voitures_3d/lot_voitures.py [--seulement=Volute_Boucle,Kestrane_Ronde] [--paralleles=3] [--sans-controle]

Sources (lues, jamais modifiées) :
  Data/Carrosseries.csv                                   voiture du paquet, nom inventé, camp, essieux
  D:/Maestro/Selection_Voitures/Top20/top20.csv           modèle 3D de chaque voiture (colonne fichier_3d)
  D:/Maestro/Selection_Voitures/Police/police.csv         livrée, feux, longueur de la rampe
  Saved/Claude/TC1/planches/Choix_B.json                  pièces de la version préparée (planche B, validée Q1 C)
  MODELES_3D/Police/Vehicule_Police.glb                   équipement de la voiture de police du dossier (sa rampe)
  MODELES_3D/Police/Vehicule_Police_Gyrophare.glb         gyrophare seul
"""
import csv
import json
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
BLENDER = r"C:\Program Files\Blender Foundation\Blender 5.2\blender.exe"
MODELES = r"C:\Users\Ahramd\Desktop\MODELES_3D"
SORTIE = os.path.join(RACINE, "Saved", "Claude", "TC1", "propres")
NETTOYER = os.path.join(RACINE, "Tools", "voitures_3d", "blender", "nettoyer.py")
RENDU = os.path.join(RACINE, "Tools", "voitures_3d", "blender", "rendu_planche.py")
TOP20 = r"D:\Maestro\Selection_Voitures\Top20\top20.csv"
POLICE = r"D:\Maestro\Selection_Voitures\Police\police.csv"

BLEU_POLICE = [0x1F / 255, 0x4F / 255, 0xB8 / 255]   # STYLE.md §4
BLANC = [0.96, 0.96, 0.96]

# Les autres voitures de MODELES_3D (demande de la coordinatrice du 11/11 : tout asset utile sert ; fiche TC1 « Les 59 voitures
# restantes ») : fichier, nom inventé, voiture du paquet (réglages de conduite du plugin : Tools/dvk/car_rename_map.json ; noms gardés
# retrouvés par le nombre de triangles des fiches du pack), catégorie (description des signalements, E2).
RARES = [  # E19 : voitures rares à voler (10 par partie)
    ("AE86_Coupe", "Volute_Spirale", "car_003", "sportive"), ("FSO_Polonez", "Violane_Polka", "car_006", "classique"),
    ("GT_Sedan_A", "Garrick_Doyen", "RoebuckJetstream", "berline"), ("GT_Sport_A", "Garrick_Tonnerre", "Roebuck_Reaver_24", "muscle"),
    ("GT_Sport_B", "Garrick_Orage", "Roebuck_Reaver_69", "muscle"), ("Honda_Beat", "Volute_Grelot", "car_009", "citadine"),
    ("Honda_Civic_VI_Edition", "Volute_Etincelle", "car_012", "sportive"),
    ("Hyundai_Inster", "Embrun_Pepin", "car_018", "citadine"), ("Hyundai_Insteroid", "Embrun_Meteore", "car_019", "sportive"),
    ("MItsubishi_Lancer_EvoVIII", "Kestrane_Rafale", "car_032", "sportive"), ("Mazda_Miata", "Volute_Brise", "car_024", "sportive"),
    ("Mazda_Miata_NB", "Volute_Zephyr", "car_025", "sportive"), ("Mazda_Miata_ND", "Volute_Alize", "car_026", "sportive"),
    ("Mazda_RX7_FC", "Volute_Tourbillon", "car_027", "sportive"), ("Mazda_RX8", "Volute_Toupie", "car_029", "sportive"),
    ("Muscle_B", "Garrick_Belier", "HellFeather", "muscle"), ("Muscle_C", "Garrick_Taureau", "Honey_Badger", "muscle"),
    ("NIssan_Silvia_Qs", "Kestrane_Glissade", "car_044", "sportive"), ("Nissan_180SX_R", "Kestrane_Virage", "car_033", "sportive"),
    ("Nissan_350Z", "Kestrane_Eclair", "car_035", "sportive"), ("Nissan_370Z", "Kestrane_Foudre", "car_036", "sportive"),
    ("Nissan_Laurel_C35", "Kestrane_Notable", "car_040", "berline"), ("Nissan_Silvia_S14", "Kestrane_Derive", "car_045", "sportive"),
    ("Pickup_Classic", "Garrick_Ranch", "Hauler_69", "classique"), ("Retro_Coupe_B", "Garrick_Etalon", "Stalion_25", "muscle"),
    ("Sport_GT_A", "Garrick_Comete", "Vanquisher_TR", "sportive"), ("Subaru_BRZ", "Embrun_Bourrasque", "car_052", "sportive"),
    ("Subaru_Impreza_Bugeye", "Embrun_Orniere", "car_054", "sportive"), ("Subaru_Impreza_GR", "Embrun_Gravier", "car_055", "sportive"),
    ("Subaru_Impreza_GV", "Embrun_Ravine", "car_056", "berline"),
]
LEGERES = [  # E5, E6 : circulation (S3) et voitures garées ; noms de la planche D du 06/11 (+ 2 à la place des utilitaires)
    ("Nissan_Micra", "Volute_Pastille", "car_041", "citadine", "CITADINE_1"), ("Honda_N_One", "Volute_Bille", "car_013", "citadine", "CITADINE_2"),
    ("Nissan_Moco", "Volute_Moka", "car_042", "citadine", "CITADINE_3"), ("Honda_NBOX", "Embrun_Boitier", "car_014", "monospace", "CITADINE_4"),
    ("Nissan_Primera_P12", "Kestrane_Escale", "car_043", "berline", "BERLINE_1"), ("Toyota_Crown", "Garrick_Prelat", "car_058", "berline", "BERLINE_2"),
    ("Honda_Civic_VI", "Embrun_Ricochet", "car_011", "berline", "BERLINE_3"), ("Hyundai_Ioniq", "Embrun_Sillage", "car_020", "berline", "BERLINE_4"),
    ("Nissan_Stagea", "Kestrane_Cabotage", "car_049", "break", "BREAK_1"), ("Nissan_Stagea_260RS", "Kestrane_Remous", "car_050", "break", "BREAK_2"),
    ("Nissan_Elgrand", "Embrun_Caravelle", "car_038", "monospace", "BREAK_3"), ("Suzuki_Jimny", "Volute_Galet", "car_057", "petit_4x4", "BREAK_4"),
    # créateur (06/12) : la Saccade « ne va pas trop » en rare, « peut servir de voiture de déco ou de civile » : 5e citadine de la rue
    ("Honda_Civic_IV", "Volute_Saccade", "car_010", "citadine", "CITADINE_5"),
]
DECOR = [("Scooter_Custom", "Scooter_Frelon")]   # E20 : scooters garés, décor seulement
ECARTEES = {  # pourquoi chacune des 15 autres n'est pas prise (fiche TC1)
    "Mitsubishi_Bus_Aero_Star": "bus (exclu de la V1)", "Semi_Remorque": "camion (exclu)", "Isuzu_100": "camion (exclu)",
    "Isuzu_100_01": "camion (exclu)", "Food_Truck": "camion-snack (exclu)", "Daihatsu_Truck": "mini-camion (exclu)",
    "Daihatsu_Camper": "camping-car (exclu)", "Honda_Acty_Camper": "camping-car (exclu)", "Honda_Acty": "petit utilitaire (exclu)",
    "Truck_Decorated": "camion décoré (exclu)", "Toyota_Crown_Police": "livrée et plaque à inscriptions réelles peintes dans la texture",
    "Coupe_Sport_B": "variante de la caisse de l'Embrun Frisson (doublon)", "Coupe_Sport_C": "variante de la caisse de l'Embrun Frisson (doublon)",
    "Coupe_Sport_D": "variante de la caisse de l'Embrun Frisson (doublon)", "Nissan_180SX_X": "variante de la Kestrane Virage (doublon)",
}


def geometrie(nom_paquet):
    """Essieux de la voiture du paquet (DVK_CarGeometry.csv du plugin) : le modèle se pose sur ses roues."""
    for l in lire_csv(os.path.join(RACINE, "Plugins", "DriftVehicleKit", "DVK_CarGeometry.csv"), ","):
        if l.get("---") == nom_paquet or list(l.values())[0] == nom_paquet:
            return float(l["FrontAxleXCm"]), float(l["RearAxleXCm"]), float(l["FrontTrackCm"]), float(l["WheelCenterZCm"])
    raise SystemExit(f"{nom_paquet} absent de DVK_CarGeometry.csv")


def autres():
    lot = []
    for fichier, nom, paquet, categorie in RARES:
        av, ar, voie, cz = geometrie(paquet)
        lot.append({"Name": paquet, "nom": nom, "fichier": fichier, "camp": "rare", "categorie": categorie, "essieu_avant_cm": av,
                    "essieu_arriere_cm": ar, "voie_avant_cm": voie, "centre_roue_z_cm": cz, "taille_toutes": 1024})
    for fichier, nom, paquet, categorie, type_garee in LEGERES:
        lot.append({"Name": paquet, "nom": nom, "fichier": fichier, "camp": "legere", "categorie": categorie, "type_garee": type_garee,
                    "essieu_avant_cm": 100.0, "essieu_arriere_cm": -100.0, "taille_toutes": 1024, "leger": True})
    for fichier, nom in DECOR:
        lot.append({"Name": "", "nom": nom, "fichier": fichier, "camp": "decor", "categorie": "scooter",
                    "essieu_avant_cm": 50.0, "essieu_arriere_cm": -50.0, "taille_toutes": 1024, "leger": True,
                    "tourner_deg": 90})   # le scooter est rangé de travers dans son fichier
    return lot


def lire_csv(chemin, sep):
    with open(chemin, encoding="utf-8-sig", newline="") as f:
        return list(csv.DictReader(f, delimiter=sep))


def voitures():
    carr = [l for l in lire_csv(os.path.join(RACINE, "Data", "Carrosseries.csv"), ",") if l["Name"] not in ("POLICE", "BANDIT") and l.get("maillage")]   # sans maillage : lignes des packs (police, civiles)
    top = {l["id_jeu"]: l for l in lire_csv(TOP20, ";")}
    pol = {l["id_jeu"]: l for l in lire_csv(POLICE, ";")}
    planche_b = {v["nom"]: v for v in json.load(open(os.path.join(RACINE, "Saved", "Claude", "TC1", "planches", "Choix_B.json"), encoding="utf-8"))["voitures"]}
    lot = []
    for l in carr:
        dossier = l["maillage"].split("/")[4]               # 16_Volute_Boucle
        nom = dossier.split("_", 1)[1]                      # Volute_Boucle
        v = {"Name": l["Name"], "nom": nom, "fichier": top[l["Name"]]["fichier_3d"], "camp": l["camp"],
             "essieu_avant_cm": float(l["essieu_avant_cm"]), "essieu_arriere_cm": float(l["essieu_arriere_cm"])}
        if l["camp"] == "police":
            p = pol[l["Name"]]
            v["police"] = {"livree": p["livree"], "feux": p["feux"], "longueur_feux_m": float(p["longueur_feux_m"] or 0.85)}
        else:
            b = planche_b.get(nom.replace("_", " "))
            if b:
                v["pieces"] = [x.replace("/", os.sep) for x in b.get("pieces", [])]
                v["cacher"] = b.get("cacher", [])
        lot.append(v)
    return lot


def config(v):
    cfg = {"glb": os.path.join(MODELES, "Vehicules", v["fichier"] + ".glb"), "nom": v["nom"], "sortie": SORTIE,
           "essieu_avant_cm": v["essieu_avant_cm"], "essieu_arriere_cm": v["essieu_arriere_cm"], "taille_interieur": 1024}
    for k in ("taille_toutes", "leger", "tourner_deg"):
        if v.get(k):
            cfg[k] = v[k]
    if v.get("pieces"):
        cfg["pieces"] = v["pieces"]
        cfg["cacher"] = v["cacher"]
    if v.get("police"):
        p = dict(v["police"])
        p["equipement"] = os.path.join(MODELES, "Police", "Vehicule_Police.glb")
        p["gyrophare"] = os.path.join(MODELES, "Police", "Vehicule_Police_Gyrophare.glb")
        if p["livree"] in ("patrouille", "intercepteur", "classique"):
            p["texte"] = "POLICE"
            # intercepteur : caisse bleue, inscription blanche ; patrouille et classique : portes blanches, inscription bleue
            p["couleur_texte"] = BLANC if p["livree"] == "intercepteur" else BLEU_POLICE
        cfg["police"] = p
    return cfg


def nettoyer(v):
    os.makedirs(SORTIE, exist_ok=True)
    chemin = os.path.join(SORTIE, f"{v['nom']}.json")
    json.dump(config(v), open(chemin, "w", encoding="utf-8"), ensure_ascii=False, indent=1)
    journal = os.path.join(SORTIE, f"{v['nom']}.log")
    with open(journal, "w", encoding="utf-8", errors="replace") as f:
        r = subprocess.run([BLENDER, "-b", "--factory-startup", "--python", NETTOYER, "--", chemin], stdout=f, stderr=subprocess.STDOUT)
    texte = open(journal, encoding="utf-8", errors="replace").read()
    ok = r.returncode == 0 and "PROPRE" in texte and "Traceback" not in texte
    return v["nom"], ok, [l for l in texte.splitlines() if l.startswith("PROPRE") or "Error" in l][-3:]


def controle(v):
    dossier = os.path.join(SORTIE, v["nom"])
    glb = os.path.join(dossier, v["nom"] + ".glb")
    pol = v.get("police")
    peinture = BLEU_POLICE if pol and pol["livree"] != "banalisee" else ([0.23, 0.24, 0.26] if pol else [0.79, 0.07, 0.0])
    angles = [(-55, "3/4 avant"), (125, "3/4 arrière, plaque inventée"), (0, "flanc"), (-90, "face avant")]
    cfg = {"sortie": os.path.join(dossier, "controle.jpg"), "colonnes": 2, "largeur": 960, "hauteur": 540, "echantillons": 24, "fils": 4,
           "voitures": [{"glb": glb, "nom": v["nom"].replace("_", " "), "sous_titre": s, "peinture": peinture, "garder_logos": True, "angle": a}
                        for a, s in angles]}
    chemin = os.path.join(SORTIE, f"controle_{v['nom']}.json")
    json.dump(cfg, open(chemin, "w", encoding="utf-8"), ensure_ascii=False, indent=1)
    r = subprocess.run([BLENDER, "-b", "--factory-startup", "--python", RENDU, "--", chemin], capture_output=True, text=True, errors="replace")
    return os.path.exists(cfg["sortie"]) and r.returncode == 0


def main():
    seulement = next((a.split("=", 1)[1].split(",") for a in sys.argv if a.startswith("--seulement=")), None)
    paralleles = int(next((a.split("=", 1)[1] for a in sys.argv if a.startswith("--paralleles=")), "3"))
    tous = voitures() + (autres() if "--autres" in sys.argv or seulement else [])
    lot = [v for v in tous if not seulement or v["nom"] in seulement]
    if "--autres" in sys.argv and not seulement:
        lot = autres()
    print(f"{len(lot)} voitures", flush=True)
    with ThreadPoolExecutor(paralleles) as ex:
        resultats = list(ex.map(nettoyer, lot))
    for nom, ok, lignes in resultats:
        print(("OK  " if ok else "ÉCHEC ") + nom, " | ".join(lignes), flush=True)
    bons = [v for v, (_, ok, _) in zip(lot, resultats) if ok]
    # gros plans des logos (8 vues, rendu rapide) : la preuve qu'aucun logo réel ne reste (fiche TC1 E12)
    def logos(v):
        d = os.path.join(SORTIE, v["nom"])
        r = subprocess.run([BLENDER, "-b", "--factory-startup", "--python", os.path.join(os.path.dirname(NETTOYER), "controle_logos.py"), "--",
                            os.path.join(d, v["nom"] + ".glb"), os.path.join(d, "logos.png")], capture_output=True, text=True, errors="replace")
        return "CONTROLE" in r.stdout
    # règle du créateur du 11/11, 16 h (« ses assets sont déjà fonctionnels ») : aucune image par défaut ; --images pour les refaire
    if "--images" in sys.argv:
        with ThreadPoolExecutor(paralleles) as ex:
            for v, ok in zip(bons, ex.map(logos, bons)):
                print(("logos " if ok else "logos ÉCHEC ") + v["nom"], flush=True)
    if "--images" in sys.argv and "--sans-controle" not in sys.argv:
        with ThreadPoolExecutor(max(1, paralleles - 1)) as ex:
            for v, ok in zip(bons, ex.map(controle, bons)):
                print(("image " if ok else "image ÉCHEC ") + v["nom"], flush=True)
    json.dump([{k: v[k] for k in ("Name", "nom", "fichier", "camp")} | ({"police": v["police"]} if v.get("police") else {})
               for v in voitures()], open(os.path.join(SORTIE, "lot.json"), "w", encoding="utf-8"), ensure_ascii=False, indent=1)
    json.dump(autres(), open(os.path.join(SORTIE, "lot_autres.json"), "w", encoding="utf-8"), ensure_ascii=False, indent=1)
    json.dump(ECARTEES, open(os.path.join(SORTIE, "ecartees.json"), "w", encoding="utf-8"), ensure_ascii=False, indent=1)
    return 0 if all(ok for _, ok, _ in resultats) else 1


if __name__ == "__main__":
    sys.exit(main())
