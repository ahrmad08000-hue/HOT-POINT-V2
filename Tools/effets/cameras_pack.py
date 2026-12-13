"""Les caméras du pack, voiture par voiture (fiche T02q, tâche 1) : écrit Data/CamerasVoitures.csv.

Lit, en lecture seule, dans D:\\ingenering\\PACK_CONDUITE :
  - CAMERA_ET_SENSATIONS\\cameras_par_voiture.csv (61 voitures : yeux, bras de poursuite, support avant) ;
  - vehicle_data\\Vehicles\\<voiture>\\<config>.json (la Config nommée dans la colonne config du CSV) pour les champs que ce CSV oublie :
    tangage du bras, longueur du bras de la vue poursuite, inclinaisons et hauteurs de bout de bras, hauteur de la tête dans la vue
    tableau de bord, tangage du support avant.
Seuls des NOMBRES sont repris (positions en cm, angles en degrés, repère de la voiture : X vers l'avant, Y vers la droite, Z vers le
haut). Aucun fichier média n'est lu ni copié.

Une cellule vide (la Config de la voiture n'écrit pas le réglage) est remplie :
  1. par le défaut du Blueprint de base du pack quand il l'écrit (DrivingData\\travaux\\physique_tmp\\dc_DVK_Pawn_Base_decode.json,
     entrées 151, 152, 157) : bras 450 cm, pivot du bras (0, 0, 115), tangage du bras -7°, yeux (0, 30, 100) tangage 0, support avant
     (140, 0, 90) ; le tangage du support avant, que la base n'écrit pas, vaut 0 (rotation d'un composant par défaut dans le moteur) ;
  2. sinon (le défaut de la base est inconnu) par la valeur la plus fréquente parmi les Config du pack qui écrivent ce réglage, quand
     au moins REPLI_MIN_VOITURES l'écrivent (pour un vecteur : le vecteur le plus fréquent) ;
  3. sinon par 0 (décalage absent).
Les vecteurs pare-chocs et bas de caisse (écrits dans le CSV du pack comme "{'X': …, 'Y': …, 'Z': …}") sont découpés en _x/_y/_z.

Les voitures écrites sont celles que le plugin de conduite sait construire (Plugins/DriftVehicleKit : lignes présentes dans
DVK_CarPresets.csv et DVK_CarGeometry.csv, dans l'ordre du premier) : nom exact du pack, ou emprunt (README_FR.md du plugin et fiche
T02q : Akina_* <- Cotes_*, GT86 <- Subaru_BRZ, Nissan_350Z_Skorpion <- Nissan_350Z). La première ligne, DEFAUT, est faite des seuls
défauts (règles 1 à 3) : le jeu la prend pour une voiture absente du fichier (la conduite neuve prend la ligne de la voiture choisie).

Depuis T02s (01/11), les lignes du plugin portent les noms du PluginPackage (car_0xx, Cotes_*…) et le CSV du pack les anciens noms :
pour chaque voiture du plugin, la ligne du pack est cherchée sous son nom du plugin, puis sous son ancien nom
(Tools/dvk/noms_voitures.csv), puis par EMPRUNTS de l'ancien nom, puis par la règle Akina_* <- Cotes_*. La ligne écrite garde le nom
du plugin ; « nom exact » veut dire : le nom du plugin ou son ancien nom (les Cotes_*, empruntées avant T02s, le restent).

Usage : python -X utf8 -I Tools/effets/cameras_pack.py [--sortie <chemin>]
"""
import ast
import csv
import glob
import json
import os
import re
import sys
from collections import Counter

PACK = r"D:\ingenering\PACK_CONDUITE"
CSV_PACK = os.path.join(PACK, "CAMERA_ET_SENSATIONS", "cameras_par_voiture.csv")
VOITURES_PACK = os.path.join(PACK, "vehicle_data", "Vehicles")
RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
PRESETS = os.path.join(RACINE, "Plugins", "DriftVehicleKit", "DVK_CarPresets.csv")
GEOMETRIES = os.path.join(RACINE, "Plugins", "DriftVehicleKit", "DVK_CarGeometry.csv")
SORTIE = os.path.join(RACINE, "Data", "CamerasVoitures.csv")
NOMS = os.path.join(RACINE, "Tools", "dvk", "noms_voitures.csv")

# Les trois supports de caméra d'une voiture du pack (noms des composants dans les Config)
YEUX, BRAS, AVANT = "DVKEyesCameraHolderComponent", "DVKSpringArmComponent", "DVKFrontCameraHolderComponent"

# Règle 2 : au moins ce nombre de Config doit écrire un réglage pour que sa valeur la plus fréquente serve de repli
REPLI_MIN_VOITURES = 5

# Emprunts de noms : voiture du plugin (ancien nom, avant T02s) -> ligne du pack (en plus de la règle Akina_* <- Cotes_*)
EMPRUNTS = {
    "GT86": "Subaru_BRZ",
    "Nissan_350Z_Skorpion": "Nissan_350Z",
}

# Les colonnes de Data/CamerasVoitures.csv, dans l'ordre : (colonne, support, chemin du réglage dans la Config, colonne du CSV du pack
# ou None si ce CSV l'oublie, défaut du Blueprint de base ou None s'il est inconnu)
COLONNES = [
    # yeux du conducteur (vues yeux et tableau de bord)
    ("yeux_x_cm", YEUX, ("RelativeLocation", "X"), "eye_x", 0.0),
    ("yeux_y_cm", YEUX, ("RelativeLocation", "Y"), "eye_y", 30.0),
    ("yeux_z_cm", YEUX, ("RelativeLocation", "Z"), "eye_z", 100.0),
    ("yeux_tangage_deg", YEUX, ("RelativeRotation", "Pitch"), "eye_pitch", 0.0),
    ("yeux_tableau_avance_cm", YEUX, ("DashboardOffset",), "eye_dashboard_offset", None),
    ("yeux_tableau_hauteur_cm", YEUX, ("DashboardHeightOffset",), None, None),
    # bras de poursuite (vues poursuite, poursuite fixe, éloignée, GoPro)
    ("bras_x_cm", BRAS, ("RelativeLocation", "X"), "chase_x", 0.0),
    ("bras_z_cm", BRAS, ("RelativeLocation", "Z"), "chase_z", 115.0),
    ("bras_tangage_deg", BRAS, ("RelativeRotation", "Pitch"), None, -7.0),
    ("bras_poursuite_cm", BRAS, ("TargetArmLength",), None, 450.0),
    ("bras_fixe_cm", BRAS, ("BackStaticTargetArmLength",), "arm_back_static", None),
    ("bras_fixe_hauteur_cm", BRAS, ("BackStaticSocketHeight",), None, None),
    ("bras_fixe_inclinaison_deg", BRAS, ("BackStaticSocketLean",), None, None),
    ("bras_eloigne_cm", BRAS, ("FarTargetArmLength",), "arm_far", None),
    ("bras_eloigne_hauteur_cm", BRAS, ("FarSocketHeight",), "far_height", None),
    ("bras_eloigne_inclinaison_deg", BRAS, ("FarSocketLean",), None, None),
    ("bras_gopro_cm", BRAS, ("GoProTargetArmLength",), "arm_gopro", None),
    ("bras_gopro_hauteur_cm", BRAS, ("GoProSocketHeight",), "gopro_height", None),
    ("bras_gopro_inclinaison_deg", BRAS, ("GoProSocketLean",), None, None),
    # support avant (vue capot ; toit, pare-chocs et bas de caisse s'ajoutent à sa place)
    ("capot_x_cm", AVANT, ("RelativeLocation", "X"), "hood_x", 140.0),
    ("capot_z_cm", AVANT, ("RelativeLocation", "Z"), "hood_z", 90.0),
    ("capot_tangage_deg", AVANT, ("RelativeRotation", "Pitch"), None, 0.0),
    ("toit_x_cm", AVANT, ("RoofOffset", "X"), "roof_offset_x", None),
    ("toit_z_cm", AVANT, ("RoofOffset", "Z"), "roof_offset_z", None),
    ("pare_chocs_x_cm", AVANT, ("BumperOffset", "X"), ("bumper_offset", "X"), None),
    ("pare_chocs_y_cm", AVANT, ("BumperOffset", "Y"), ("bumper_offset", "Y"), None),
    ("pare_chocs_z_cm", AVANT, ("BumperOffset", "Z"), ("bumper_offset", "Z"), None),
    ("bas_caisse_x_cm", AVANT, ("SideSkirtOffset", "X"), ("sideskirt_offset", "X"), None),
    ("bas_caisse_y_cm", AVANT, ("SideSkirtOffset", "Y"), ("sideskirt_offset", "Y"), None),
    ("bas_caisse_z_cm", AVANT, ("SideSkirtOffset", "Z"), ("sideskirt_offset", "Z"), None),
]

# Composantes que le jeu ne lit pas, contrôlées nulles à 0,01 cm près (le bras et le support avant sont dans l'axe de la voiture)
NULLES = [(BRAS, ("RelativeLocation", "Y")), (AVANT, ("RelativeLocation", "Y")), (AVANT, ("RoofOffset", "Y"))]


def lire_json(chemin):
    """Une Config du pack ; quelques fichiers ont des valeurs vides ("D": suivi d'un retour à la ligne), lues comme null"""
    with open(chemin, encoding="utf-8-sig") as f:
        texte = f.read()
    return json.loads(re.sub(r":\s*(?=[,}\]])", ": null", texte))


def supports(chemin):
    """Les réglages des trois supports de caméra d'une Config : {composant: {réglage: valeur}}"""
    resultat = {}
    for element in lire_json(chemin):
        if isinstance(element, dict) and element.get("cls") in (YEUX, BRAS, AVANT) and element.get("props"):
            resultat.setdefault(element["cls"], {}).update(element["props"])
    return resultat


def valeur_config(reglages, support, chemin):
    """Le nombre au bout de `chemin` dans les réglages du support, ou None s'il n'est pas écrit"""
    objet = reglages.get(support, {})
    for cle in chemin:
        if not isinstance(objet, dict) or cle not in objet:
            return None
        objet = objet[cle]
    return float(objet) if isinstance(objet, (int, float)) else None


def valeur_csv(ligne, colonne):
    """Le nombre de la cellule du CSV du pack (une composante d'un vecteur écrit "{'X': …}"), ou None si la cellule est vide"""
    if colonne is None:
        return None
    nom, composante = (colonne, None) if isinstance(colonne, str) else colonne
    cellule = (ligne.get(nom) or "").strip()
    if not cellule:
        return None
    if composante is None:
        return float(cellule)
    return float(ast.literal_eval(cellule)[composante])


def trouver_config(voiture, config):
    """Le fichier de la Config `config` : dans le dossier de la voiture, sinon ailleurs dans vehicle_data (Honda_Civic_VI_Tiger)"""
    chemin = os.path.join(VOITURES_PACK, voiture, config + ".json")
    if os.path.exists(chemin):
        return chemin
    trouves = sorted(glob.glob(os.path.join(VOITURES_PACK, "*", config + ".json")))
    return trouves[0] if trouves else None


def anciens_noms():
    """Nom du plugin (PluginPackage) -> ancien nom, d'après Tools/dvk/noms_voitures.csv (colonnes ancien,nouveau)"""
    with open(NOMS, encoding="utf-8", newline="") as f:
        return {ligne["nouveau"]: ligne["ancien"] for ligne in csv.DictReader(f)}


def source_du_pack(voiture, ancien, pack):
    """La ligne du pack d'une voiture du plugin : son nom, son ancien nom, l'emprunt de l'ancien nom, la règle Akina_* <- Cotes_*"""
    candidats = [voiture, ancien, EMPRUNTS.get(ancien)]
    if ancien.startswith("Akina_"):
        candidats.append("Cotes_" + ancien[len("Akina_"):])
    for candidat in candidats:
        if candidat and candidat in pack:
            return candidat
    return None


def voitures_du_plugin():
    """Les voitures que le plugin sait construire : lignes des deux tableaux, dans l'ordre de DVK_CarPresets.csv"""
    def noms(chemin):
        with open(chemin, encoding="utf-8-sig", newline="") as f:
            lignes = list(csv.reader(f))
        return [ligne[0] for ligne in lignes[1:] if ligne and ligne[0]]
    geometries = set(noms(GEOMETRIES))
    return [nom for nom in noms(PRESETS) if nom in geometries]


def nombre(valeur):
    """Un nombre écrit court : 3 décimales au plus, sans zéros inutiles"""
    arrondi = round(float(valeur), 3)
    if arrondi == 0:
        return "0"
    if arrondi == int(arrondi):
        return str(int(arrondi))
    return f"{arrondi:.3f}".rstrip("0").rstrip(".")


def main():
    sys.stdout.reconfigure(encoding="utf-8")
    sortie = SORTIE
    if "--sortie" in sys.argv:
        sortie = os.path.abspath(sys.argv[sys.argv.index("--sortie") + 1])

    # ---- les voitures du pack : CSV, puis Config pour les champs oubliés (et contrôle que les deux disent la même chose) ----
    with open(CSV_PACK, encoding="utf-8-sig", newline="") as f:
        lignes_pack = list(csv.DictReader(f))
    pack = {}
    avertissements = []
    for ligne in lignes_pack:
        voiture = ligne["car"]
        chemin = trouver_config(voiture, ligne["config"])
        if chemin is None:
            avertissements.append(f"{voiture} : Config {ligne['config']} introuvable (seul le CSV du pack est lu)")
            reglages = {}
        else:
            reglages = supports(chemin)
        valeurs = {}
        for colonne, support, chemin_reglage, colonne_pack, _ in COLONNES:
            du_csv = valeur_csv(ligne, colonne_pack)
            de_config = valeur_config(reglages, support, chemin_reglage)
            if du_csv is not None and de_config is not None and abs(du_csv - de_config) > 1e-3:
                avertissements.append(f"{voiture} : {colonne} vaut {du_csv} dans le CSV et {de_config} dans la Config (le CSV gagne)")
            valeurs[colonne] = du_csv if du_csv is not None else de_config
        for support, chemin_reglage in NULLES:
            composante = valeur_config(reglages, support, chemin_reglage)
            if composante is not None and abs(composante) > 0.01:
                avertissements.append(f"{voiture} : {support}.{'.'.join(chemin_reglage)} = {composante} (non nul, ignoré)")
        pack[voiture] = valeurs

    # ---- les replis : défaut de la base, sinon valeur la plus fréquente, sinon 0 (les vecteurs ensemble) ----
    groupes = {}
    for colonne, support, chemin_reglage, _, _ in COLONNES:
        groupes.setdefault((support, chemin_reglage[0]), []).append(colonne)
    repli = {}
    origine_repli = {}
    for colonne, _, _, _, defaut_base in COLONNES:
        if defaut_base is not None:
            repli[colonne] = defaut_base
            origine_repli[colonne] = "base"
    for membres in groupes.values():
        inconnus = [colonne for colonne in membres if colonne not in repli]
        if not inconnus:
            continue
        ecrits = [tuple(valeurs[c] for c in inconnus) for valeurs in pack.values() if all(valeurs[c] is not None for c in inconnus)]
        if len(ecrits) >= REPLI_MIN_VOITURES:
            plus_frequent, fois = Counter(ecrits).most_common(1)[0]
            origine = f"le plus fréquent ({fois} sur {len(ecrits)})"
        else:
            plus_frequent, origine = tuple(0.0 for _ in inconnus), f"0 ({len(ecrits)} voiture(s) seulement l'écrivent)"
        for colonne, valeur in zip(inconnus, plus_frequent):
            repli[colonne] = valeur
            origine_repli[colonne] = origine

    def ligne_complete(valeurs):
        return [repli[c] if valeurs.get(c) is None else valeurs[c] for c, _, _, _, _ in COLONNES]

    # ---- les voitures du plugin : nom exact, emprunt, ou rien (la ligne DEFAUT servira) ----
    exactes, empruntees, sans_ligne = [], [], []
    lignes_sortie = [("DEFAUT", ligne_complete({}))]
    anciens = anciens_noms()
    for voiture in voitures_du_plugin():
        ancien = anciens.get(voiture, voiture)
        source = source_du_pack(voiture, ancien, pack)
        if source is None:
            sans_ligne.append(voiture)
            continue
        exacte = source == ancien or (source == voiture and ancien == voiture)
        (exactes if exacte else empruntees).append(voiture if exacte else f"{voiture} <- {source}")
        lignes_sortie.append((voiture, ligne_complete(pack[source])))

    with open(sortie, "w", encoding="utf-8", newline="") as f:
        ecrivain = csv.writer(f, lineterminator="\r\n")
        ecrivain.writerow(["Name"] + [c for c, _, _, _, _ in COLONNES])
        for nom, valeurs in lignes_sortie:
            ecrivain.writerow([nom] + [nombre(v) for v in valeurs])

    print(f"{len(lignes_sortie)} lignes écrites dans {sortie} : DEFAUT, {len(exactes)} voitures du plugin par leur nom exact, "
          f"{len(empruntees)} par emprunt ({', '.join(empruntees)}) ; {len(sans_ligne)} voitures du plugin prendront DEFAUT "
          f"({', '.join(sans_ligne)})")
    print("Replis (cellule vide) :")
    for colonne, _, _, _, _ in COLONNES:
        print(f"  {colonne} = {nombre(repli[colonne])} ({origine_repli[colonne]})")
    for avertissement in avertissements:
        print("Attention : " + avertissement)


if __name__ == "__main__":
    main()
