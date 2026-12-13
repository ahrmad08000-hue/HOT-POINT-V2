"""Ecrit mesures/tableau1.txt : les tableaux des fichiers retenus, a partir des mesures (aucun chiffre recopie a la main)."""
import sys, os, json
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from outils import TRAVAIL

M = os.path.join(TRAVAIL, "mesures")
lignes = json.load(open(os.path.join(M, "tableau.json"), encoding="utf-8"))
infra = json.load(open(os.path.join(M, "infra.json"), encoding="utf-8"))
orig = json.load(open(os.path.join(M, "origines.json"), encoding="utf-8"))
cout = json.load(open(os.path.join(M, "coutures.json"), encoding="utf-8"))

CLES = {
    "CORPS_IMPACT": "B04 ; couche de B07",
    "CORPS_TAPE": "couche médium de B04 et B07",
    "CORPS_TISSU": "couche de B01 et B07",
    "CORPS_CHOC_SOURD": "couche de B01 et B07",
    "EQUIP_MOUSQUETON": "couche de B01 et B07 (équipement) ; B24",
    "UI_EQUIPER_VELCRO": "B24",
    "SAC_FERMOIR": "sac (à défaut du zip de B11) ; B24",
    "SAC_POIGNEE": "sac saisi (hors liste)",
    "SAC_FOUILLE": "couche de B12 et B13 (main dans le sac)",
    "SAC_VERROU": "mallette verrouillée (hors liste)",
    "SAC_VALISE_OUVRE": "mallette ouverte (hors liste)",
    "SAC_VALISE_FERME": "mallette fermée (hors liste)",
    "SAC_TOILE": "sac de toile (à défaut du zip de B11)",
    "SERRURE_CROCHET": "serrure ; couche de B10",
    "SERRURE_SEQUENCE": "serrure trifouillée, suite entière (hors liste)",
    "VERROU_CLIC": "couche de B09, B33 et B49",
    "BILLETS_COMPTEUSE": "compteuse de billets (hors liste)",
    "BILLETS_LIASSE_PAPIER": "couche de B12",
    "METAL_CHOC": "couche de B02 et B18",
    "UI_CRAN": "B23 (à essayer)",
    "UI_DECLIC_01": "B22 et B33 (à essayer)",
    "UI_DECLIC_02": "B22 (à essayer)",
    "PORTE_METAL_OUVRE": "porte de service en métal (hors liste)",
    "PORTE_METAL_FERME": "porte de service en métal (hors liste)",
    "VOITURE_PORTIERE_OUVRE": "portière de voiture volée ; à défaut pour B39",
    "VOITURE_PORTIERE_FERME": "portière de voiture volée ; à défaut pour B39",
    "VOITURE_CLE": "clé de contact ; couche de B10",
    "VILLE_KLAXONS": "B63",
    "COFFRE_MINUTERIE": "B50 ; autre choix pour B57",
    "MENOTTES_CLIQUET_01": "B08 : chariot de machine à écrire",
    "MENOTTES_CLIQUET_02": "B08 : chariot de machine à écrire",
    "MENOTTES_CLIQUET_03": "B08 : retour de cadran de téléphone",
    "SWAT_GRENADE": "B54 : feu d'artifice proche",
    "ARME_TIR_LOINTAIN": "B20 : feu d'artifice lointain",
    "VITRINE_BLINDEE": "B48 : glace qui se fissure",
    "VERRE_ECLATS": "couche de B14 et B29 : éclats de verre",
    "CONVOI_MOTEUR": "B38 et B55 : diesel de bateau",
    "PIEGE_LASER_01": "B31 : courant capté par une bobine",
    "PIEGE_LASER_02": "B31 : grésillement d'arc électrique",
    "VILLE_PLUIE": "pluie en ville (va avec B45)",
    "INTERIEUR_PLUIE_VITRE": "pluie entendue de l'intérieur (hors liste)",
    "VILLE_COUR": "lit de ville calme, jour",
    "VILLE_NUIT": "lit de ville, nuit",
    "VILLE_JOUR": "lit de ville, jour",
    "VILLE_CIRCULATION": "lit de circulation du centre",
    "VILLE_PARC": "parc (hors liste)",
    "PORT_VAGUES": "port et côte : vagues",
    "PORT_CLAPOTIS": "port, yacht : clapotis",
    "PORT_GRUE": "port : grue",
    "PORT_ATELIER": "port : atelier naval",
    "VILLE_TERRASSE": "B59",
    "VILLE_GALERIE": "galerie marchande ; autre choix pour B59",
    "COMMERCE_FRIGO": "frigo de supérette (hors liste)",
    "PORT_BATEAU_MOTEUR_01": "port, yacht : moteur au ralenti (brut)",
    "PORT_BATEAU_MOTEUR_02": "port, yacht : moteur au ralenti (filtré)",
    "CORPS_ESSOUFFLE": "B05",
    "VILLE_CLOCHES_PROCHE": "B40",
    "VILLE_CLOCHES_LOINTAIN": "B40",
    "VILLE_VOITURES_PASSAGE": "ponctuel de circulation",
    "VILLE_TRAM_PASSAGE": "ponctuel : tram",
    "VILLE_CAMION_PASSAGE": "ponctuel : camion",
    "VILLE_TRAIN_PASSAGE": "ponctuel : train (hors liste)",
    "VILLE_MOTO_PASSAGE": "B41 (variante de `PONC_MOTO`)",
    "VILLE_MOTO_ARRIVEE": "B41 (variante)",
    "VILLE_MOTO_DEPART": "B41 (variante)",
}

ECOUTER = {
    "VILLE_PLUIE": "oui : rue de ville",
    "VILLE_COUR": "oui : enfants qui jouent d'après le nom",
    "VILLE_NUIT": "oui : voix allemandes d'après le nom",
    "VILLE_JOUR": "oui : voix espagnoles d'après le nom",
    "VILLE_CIRCULATION": "oui : brouhaha d'après le nom",
    "VILLE_PARC": "oui : parc de ville, promeneurs possibles",
    "PORT_CLAPOTIS": "oui, par prudence : ponton en été",
    "PORT_GRUE": "oui : chantier naval, voix possibles",
    "PORT_ATELIER": "oui : voix et alarme d'après le nom",
    "VILLE_TERRASSE": "oui : bar, voix probables",
    "VILLE_GALERIE": "oui : galerie marchande, voix probables",
    "CORPS_ESSOUFFLE": "oui : souffle d'homme, vérifier qu'aucun son de voix ne passe",
}

REMARQUES = {
    "CORPS_IMPACT": "coup de poing au corps (bruitage de film)",
    "CORPS_TAPE": "tape sur un tee-shirt : à poser sur `CORPS_IMPACT` pour lui donner du médium",
    "CORPS_TISSU": "frottement de tee-shirt",
    "CORPS_CHOC_SOURD_01": "étui posé sur du béton, avec ses deux petits rebonds",
    "CORPS_CHOC_SOURD_02": "pile de livres qui tombe (premier choc seul)",
    "EQUIP_MOUSQUETON": "virole de mousqueton : petit cliquetis de métal",
    "UI_EQUIPER_VELCRO": "la ligne B24 demande du stéréo : livré en mono comme les autres sons courts",
    "SAC_FERMOIR": "fermoir d'étui, deux clics",
    "SAC_VALISE_OUVRE": "ouverture supposée d'après l'ordre du nom (ouvrir puis fermer)",
    "SAC_VALISE_FERME": "fermeture supposée d'après l'ordre du nom",
    "SAC_TOILE": "vient d'un kit de sons de jeu d'aventure (sac de toile)",
    "SERRURE_SEQUENCE": "toute la suite d'origine, silences compris",
    "VERROU_CLIC": "clic grave de loquet",
    "BILLETS_COMPTEUSE": "très court ; le fichier d'origine commence et finit dans le son",
    "BILLETS_LIASSE_PAPIER_01": "feuille A4",
    "BILLETS_LIASSE_PAPIER_02": "page de papier glacé",
    "BILLETS_LIASSE_PAPIER_03": "journal froissé",
    "BILLETS_LIASSE_PAPIER_04": "journal froissé",
    "BILLETS_LIASSE_PAPIER_05": "paquet de cartes saisi",
    "METAL_CHOC": "lime frappée contre un démonte-pneu",
    "UI_CRAN": "cran d'une molette de vieille radio",
    "UI_DECLIC_01": "interrupteur mural",
    "UI_DECLIC_02": "bouton ancien, double clic",
    "PORTE_METAL_OUVRE": "porte de cage d'escalier (écho du lieu probable) ; sens supposé d'après l'ordre",
    "PORTE_METAL_FERME": "porte de cage d'escalier (écho du lieu probable) ; sens supposé d'après l'ordre",
    "VOITURE_PORTIERE_OUVRE": "sens supposé d'après l'ordre du nom",
    "VOITURE_PORTIERE_FERME": "sens supposé d'après l'ordre du nom",
    "VOITURE_CLE_01": "clé de moto mise au contact (sens supposé)",
    "VOITURE_CLE_02": "clé de moto retirée (sens supposé)",
    "VILLE_KLAXONS_01": "klaxon de moto, coup bref, pris de près",
    "VILLE_KLAXONS_02": "klaxon de moto, coup long, pris de près",
    "COFFRE_MINUTERIE_01": "bip de thermomètre médical",
    "COFFRE_MINUTERIE_02": "bip de thermomètre médical (celui qui suit l'appui du bouton)",
    "MENOTTES_CLIQUET_01": "environ 33 crans par seconde au début",
    "MENOTTES_CLIQUET_02": "second passage du chariot",
    "MENOTTES_CLIQUET_03": "environ 70 clics par seconde : plus un ronron qu'un cliquet",
    "SWAT_GRENADE": "une seule explosion, en extérieur",
    "ARME_TIR_LOINTAIN": "une détonation lointaine et sa queue",
    "VITRINE_BLINDEE": "son travaillé (bibliothèque « Designed Ice »)",
    "VERRE_ECLATS": "son travaillé (souffle d'éclats de verre), pas un vrai bris",
    "VILLE_PLUIE": "gouttes proches très pointues partout dans le fichier : avec la crête vraie tenue à −1 dB, le volume s'arrête avant −23 ; à régler 7 dB plus haut dans la table du jeu",
    "INTERIEUR_PLUIE_VITRE": "pluie forte sur une vitre",
    "VILLE_COUR": "cour calme, circulation lointaine",
    "VILLE_NUIT": "rue la nuit (Allemagne, d'après le nom)",
    "VILLE_JOUR": "rue d'une ville moyenne le jour (Espagne) ; le nom annonce aussi une débroussailleuse et des avions",
    "VILLE_CIRCULATION": "centre-ville, chantier au loin d'après le nom",
    "VILLE_PARC": "vent fort dans les arbres, circulation au loin",
    "PORT_VAGUES_01": "vagues moyennes sur des galets : le niveau monte et descend avec chaque vague, c'est normal",
    "PORT_VAGUES_02": "vagues douces au pied de falaises",
    "PORT_CLAPOTIS": "clapotis contre un ponton (lac)",
    "PORT_GRUE": "grue de chantier naval : moteurs et grincements",
    "PORT_ATELIER": "hall d'atelier naval",
    "VILLE_TERRASSE": "intérieur de bar ; la ligne B59 (portée 25 m) demandera peut-être du mono dans le jeu",
    "VILLE_GALERIE": "aire de restauration d'une galerie marchande",
    "COMMERCE_FRIGO": "bourdon de frigo à 100 Hz (secteur à 50 Hz, comme en France)",
    "PORT_BATEAU_MOTEUR_01": "87 % de l'énergie à 25 Hz : un téléphone ne le rendra pas",
    "PORT_BATEAU_MOTEUR_02": "même moteur sans ce qui est sous 45 Hz : les harmoniques (51, 76, 101 Hz…) restent",
    "CORPS_ESSOUFFLE": "3 cycles (souffle fort, puis souffle faible) ; coupes posées dans les silences de l'enregistrement, sans fondu enchaîné",
    "CONVOI_MOTEUR": "même diesel de bateau, 6 s, sans ce qui est sous 45 Hz",
    "PIEGE_LASER_01": "sifflement électrique aigu (autour de 6,3 kHz, raies tous les 100 Hz) : pas un bourdon grave",
    "PIEGE_LASER_02": "grésillement d'arc ; volume arrêté avant −23 LUFS par la crête vraie",
    "VILLE_CLOCHES_PROCHE_01": "première cloche : 10 coups repérés, puis la résonance",
    "VILLE_CLOCHES_PROCHE_02": "deuxième cloche : 5 coups repérés, puis la résonance",
    "VILLE_CLOCHES_PROCHE_03": "troisième partie : 16 coups repérés, au rythme moins régulier (peut-être plusieurs cloches ensemble) ; fin en fondu de 2 s dans la résonance",
    "VILLE_CLOCHES_LOINTAIN_01": "fin de la sonnerie ; les cloches ne dépassent le fond de campagne (oiseaux) que d'environ 5 dB",
    "VILLE_CLOCHES_LOINTAIN_02": "début du fichier, cloches déjà en train de sonner ; même remarque",
    "VILLE_VOITURES_PASSAGE": "flot continu de voitures, impossible à couper voiture par voiture",
    "VILLE_TRAM_PASSAGE": "un tram, montée et queue complètes",
    "VILLE_CAMION_PASSAGE": "un camion ; le fichier d'origine (5,2 s) est pris en entier",
    "VILLE_TRAIN_PASSAGE": "un train",
    "VILLE_MOTO_PASSAGE": "Kawasaki 1000 à pleine vitesse : pas un scooter 50 cm³",
    "VILLE_MOTO_ARRIVEE": "Honda 500 qui arrive vite et coupe le moteur",
    "VILLE_MOTO_DEPART": "Kawasaki 1000 : démarrage puis départ ; le fichier d'origine commence dans le son",
}


def fr(v, n=1):
    return ("%.*f" % (n, v)).replace(".", ",").replace("-", "−")


def bases(f):
    b2 = f.split("_boucle")[0].rsplit("_", 1)[0]
    return b2, b2.rsplit("_", 1)[0]


def cherche(d, f, defaut=""):
    b2, b1 = bases(f)
    return d.get(b2, d.get(b1, defaut))


def remarque(l):
    f = l["fichier"]
    r = []
    t = cherche(REMARQUES, f)
    if t:
        r.append(t)
    if l["grave"] > 75:
        r.append("**graves à %d %% : au-dessus de la règle des 75 %%**" % round(l["grave"]))
    m = l.get("methode", "")
    if "canal" in m:
        c = "droit" if "droit" in m else "gauche"
        perte = m.split(": ")[-1].split(" dB")[0].replace(".", ",")
        r.append("canal %s seul : additionnés, les deux canaux s'annulaient en partie (%s dB perdus)" % (c, perte))
    if "coupe a la main" in m:
        r.append("coupe posée à la main sur un creux de niveau, pas par les silences")
    if l.get("marge_ms") is not None and l["marge_ms"] < 4.5:
        r.append("l'origine commence sur le son (marge de %s ms au lieu de 5)" % fr(l["marge_ms"]))
    if l.get("gain_db") is not None and l["gain_db"] > 12:
        r.append("origine faible, montée de %d dB" % round(l["gain_db"]))
    if l.get("bruit_db") is not None and l["bruit_db"] > -56 and l["genre"] == "courts":
        r.append("fond de l'origine à %s dB dans le fichier" % fr(l["bruit_db"], 0))
    if l.get("note"):
        r.append("filtre passe-haut à 45 Hz")
    i = infra.get(f)
    if i and i[0] > 20:
        r.append("%d %% d'énergie inaudible sous 20 Hz" % round(i[0]))
    o = orig.get(f)
    if o and o["colles"] > 0:
        r.append("origine saturée (%d échantillons collés au maximum)" % o["colles"])
    return " ; ".join(r)


def origine(l):
    n = os.path.splitext(l["origine"])[0]
    if len(n) > 62:
        n = n[:60] + "…"
    return "%s : `%s`" % (l["bibli"], n)


def duree(l):
    return fr(l["duree"], 2 if l["duree"] < 10 else 1) + " s"


def ecouter(l):
    if l["dossier"] == "candidats":
        return "oui : remplacement à juger"
    return cherche(ECOUTER, l["fichier"], "non")


def table(sel, boucle):
    out = []
    if boucle:
        out.append("| Fichier produit | Clé du jeu | Origine (bibliothèque : fichier) | Durée | Canaux | Volume et crête vraie (niveau moyen ; crête) | Grave / médium | Boucle vérifiée | À écouter par le créateur | Remarque |")
        out.append("| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |")
    else:
        out.append("| Fichier produit | Clé du jeu | Origine (bibliothèque : fichier) | Durée | Canaux | Niveau moyen ; crête (dB) | Grave / médium | À écouter par le créateur | Remarque |")
        out.append("| --- | --- | --- | --- | --- | --- | --- | --- | --- |")
    for l in sel:
        gm = "%d %% / %d %%" % (round(l["grave"]), round(l["medium"]))
        cle = cherche(CLES, l["fichier"], l["cle"])
        if boucle and "lufs" in l:
            niv = "%s LUFS, %s dBTP (%s ; %s)" % (fr(l["lufs"]), fr(l["crete_vraie"]), fr(l["niveau"]), fr(l["crete"]))
            c = cout[l["fichier"]]
            if "ESSOUFFLE" in l["fichier"]:
                bv = "écart %s dB : le critère ne s'applique pas ici (fin et début dans le silence : moins de −90 dB sur les 50 dernières et les 50 premières ms)" % fr(l["couture_db"], 2)
            else:
                bv = "écart %s dB" % fr(l["couture_db"], 2)
            out.append("| `%s` | %s | %s | %s | %s | %s | %s | %s | %s | %s |" % (
                l["fichier"], cle, origine(l), duree(l), l["canaux"].replace("stereo", "stéréo"), niv, gm, bv, ecouter(l), remarque(l)))
        elif boucle:
            niv = "%s ; %s" % (fr(l["niveau"]), fr(l["crete"]))
            out.append("| `%s` | %s | %s | %s | %s | %s | %s | pas une boucle | %s | %s |" % (
                l["fichier"], cle, origine(l), duree(l), l["canaux"].replace("stereo", "stéréo"), niv, gm, ecouter(l), remarque(l)))
        else:
            niv = "%s ; %s" % (fr(l["niveau"]), fr(l["crete"]))
            out.append("| `%s` | %s | %s | %s | %s | %s | %s | %s | %s |" % (
                l["fichier"], cle, origine(l), duree(l), l["canaux"].replace("stereo", "stéréo"), niv, gm, ecouter(l), remarque(l)))
    return "\n".join(out)


courts = [l for l in lignes if l["dossier"] == "courts"]
boucles = [l for l in lignes if l["dossier"] == "boucles"]
passages = [l for l in lignes if l["dossier"] == "passages"]
candidats = [l for l in lignes if l["dossier"] == "candidats"]
txt = []
txt.append("### 1a. Sons courts (dossier `sons/courts`, %d fichiers)\n\n%s\n" % (len(courts), table(courts, False)))
txt.append("### 1b. Boucles (dossier `sons/boucles`, %d fichiers)\n\n%s\n" % (len(boucles), table(boucles, True)))
txt.append("### 1c. Passages et cloches (dossier `sons/passages`, %d fichiers)\n\n%s\n" % (len(passages), table(passages, False)))
txt.append("### 1d. Remplacements à juger à l'oreille (dossier `sons/candidats`, %d fichiers)\n\n%s\n" % (len(candidats), table(candidats, True)))
open(os.path.join(M, "tableau1.txt"), "w", encoding="utf-8", newline="\n").write("\n".join(txt))
print(len(courts), len(boucles), len(passages), len(candidats))
