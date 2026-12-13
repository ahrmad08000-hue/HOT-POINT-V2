# -*- coding: utf-8 -*-
"""Data/Peintures.csv (fiche TC1 E11, S2 du 11/11) : les peintures d'usine de chaque voiture jouable, tirées des 512 peintures décrites
de PACK_CONDUITE (PEINTURES/paints.csv : couleur, métal, rugosité du vernis, paillettes), sous des noms inventés (aucun nom de
constructeur ni de teinte commerciale : GAME_DESIGN §13), sans les couleurs interdites hors police (STYLE.md §4 : bleu, orange vif),
plus les livrées de la police.

  python -I Tools/voitures_3d/peintures.py            écrit Data/Peintures.csv, Data/CarrosseriesPolice.csv et les colonnes nom,
                                                      modele3d de Data/Carrosseries.csv ; affiche le bilan

Décisions (S2, 11/11) :
  - doublons (même couleur à 1/255 près) fusionnés ; peintures sans couleur lue (« Ignition Red » du BRZ II) retirées ;
  - moins de 4 couleurs permises après le filtre : complétées par blanc, noir, gris (répartition des ventes 2025, fiche TC1 E5) ;
  - finitions communes du pack (Common : chrome, caméléon, carbone…) non prises : sans texture ni graphe de matière dans le pack, et
    trop voyantes pour un jeu où l'on se fond dans la circulation (GTA Online réserve le chrome aux voitures de collection) ;
  - police : bleu #1F4FB8 et blanc (STYLE.md §4) ; banalisée : anthracite, noir, argent (repère : les banalisées de GTA V, Need for
    Speed Hot Pursuit, sombres et sans signe).
"""
import colorsys
import csv
import json
import os
import sys

RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
PAINTS = r"D:\ingenering\PACK_CONDUITE\PEINTURES\paints.csv"
LOT = os.path.join(RACINE, "Saved", "Claude", "TC1", "propres", "lot.json")
SORTIE = os.path.join(RACINE, "Data", "Peintures.csv")

# dossier de peintures du pack pour chaque modèle 3D quand le nom diffère (variant_to_base_car du pack)
SOURCE = {"Muscle_A": "DelrayVenom", "Retro_Coupe_A": "Stalion69", "Sport_Classic_A": "Thunderbolt_T40", "Sport_Exotic_A": "Taipan",
          "Coupe_Sport_A": "Cotes_Legend", "GT_Coupe_A": "RoebuckStriker", "Lexus_LFA": None, "Toyota_Crown": None,
          "AE86": ["AE86", "AE86_Coupe"],   # le coupé du même modèle a 15 teintes d'usine de plus
          # voitures rares (11/11) : dossiers de peintures du pack sous leur nom gardé (fiches du pack, nombre de triangles)
          "Muscle_B": "HellFeather", "Muscle_C": "Honey_Badger", "Retro_Coupe_B": "Stalion_25", "GT_Sedan_A": "RoebuckJetstream",
          "GT_Sport_A": "Roebuck_Reaver_24", "GT_Sport_B": "Roebuck_Reaver_69", "Sport_GT_A": "Vanquisher_TR", "Pickup_Classic": "Hauler_69",
          "Honda_Civic_VI_Edition": None, "AE86_Coupe": ["AE86_Coupe", "AE86"]}
LOT_AUTRES = os.path.join(RACINE, "Saved", "Claude", "TC1", "propres", "lot_autres.json")

NOMS = {  # noms inventés par famille
    "rouge": ["Braise", "Carmin", "Grenat", "Coquelicot", "Cerise", "Rubis", "Vermillon", "Corail"],
    "bordeaux": ["Lie-de-vin", "Pourpre", "Prune", "Cassis"],
    "jaune": ["Soufre", "Mimosa", "Citron", "Moutarde", "Ocre"],
    "verte": ["Sapin", "Mousse", "Bouteille", "Amande", "Jade", "Lichen", "Émeraude"],
    "violette": ["Améthyste", "Aubergine", "Lilas"],
    "beige": ["Sable", "Lin", "Dune", "Champagne"],
    "brune": ["Cuivre", "Noisette", "Bronze", "Cognac"],
    "blanche": ["Nacre", "Craie", "Givre", "Ivoire", "Porcelaine"],
    "noire": ["Nuit", "Charbon", "Onyx", "Encre", "Jais"],
    "grise": ["Ardoise", "Acier", "Graphite", "Brume", "Plomb", "Granit"],
    "argent": ["Lune", "Platine", "Mercure", "Étain"],
    "orange": ["Abricot", "Rouille"],
    "bleue": ["Police"],
}
FAMILLE_FR = {"rouge": "Rouge", "bordeaux": "Bordeaux", "jaune": "Jaune", "verte": "Vert", "violette": "Violet", "beige": "Beige",
              "brune": "Brun", "blanche": "Blanc", "noire": "Noir", "grise": "Gris", "argent": "Argent", "orange": "Orange", "bleue": "Bleu"}


def famille(rgb):
    """Famille de couleur (signalements de la piste, E2) et couleurs interdites hors police (STYLE.md §4, seuils de la fiche TC1 E11)."""
    h, s, v = colorsys.rgb_to_hsv(*rgb)
    h *= 360
    if v < 0.16:
        return "noire", False
    if s < 0.12:
        if v > 0.85:
            return "blanche", False
        return ("argent" if v > 0.5 else "grise"), False
    interdit = (180 <= h <= 255 and s > 0.35) or (15 <= h <= 40 and s > 0.5)
    if h < 12 or h >= 345:
        return ("bordeaux" if v < 0.45 else "rouge"), interdit
    if h < 45:
        if s < 0.45 and v > 0.55:
            return "beige", interdit
        return ("brune" if v < 0.5 else "orange"), interdit
    if h < 70:
        return ("beige" if s < 0.45 else "jaune"), interdit
    if h < 170:
        return "verte", interdit
    if h < 260:
        return ("grise" if s < 0.25 else "bleue"), interdit
    if h < 345:
        return "violette", interdit
    return "rouge", interdit


def hex_rgb(t):
    t = t.strip().lstrip("#")
    return tuple(int(t[i:i + 2], 16) / 255 for i in (0, 2, 4))


def nombre(t, defaut):
    try:
        return float(t)
    except (TypeError, ValueError):
        return defaut


def main():
    lot = json.load(open(LOT, encoding="utf-8"))
    if os.path.exists(LOT_AUTRES):   # les voitures rares (11/11) ont leurs peintures d'usine, comme les voitures des bandits
        lot += [v for v in json.load(open(LOT_AUTRES, encoding="utf-8")) if v["camp"] == "rare"]
    pack = {}
    with open(PAINTS, encoding="utf-8-sig", newline="") as f:
        for l in csv.DictReader(f, delimiter=";"):
            pack.setdefault(l["voiture"], []).append(l)
    lignes = []
    bilan = []
    for v in lot:
        nom = v["nom"]
        if v["camp"] == "police":
            if (v.get("police") or {}).get("livree") == "banalisee":
                cs = [("Anthracite", "grise", "#3A3D42", 0.55, 0.30, 0.03), ("Noir Encre", "noire", "#111214", 0.35, 0.25, 0.02),
                      ("Argent Étain", "argent", "#8C8F94", 0.7, 0.30, 0.03)]
            else:
                # 12/11 soir (calage du style, *ROB RUN*) : caisse noire brillante, portes blanches, barre rouge et bleue
                cs = [("Noir Police", "noire", "#0E0E12", 0.30, 0.25, 0.02), ("Blanc Police", "blanche", "#F2F2F0", 0.10, 0.30, 0.02)]
            for i, (n, fam, hx, met, rug, ver) in enumerate(cs):
                lignes.append([nom, i, n, fam, hx, met, rug, ver, 0, "livree"])
            # 12/11 soir : la même voiture hors service (au salon, au départ d'un essai, volée par un bandit) : 3 peintures vives et vernies,
            # après la livrée (n = 2 à 4)
            vives = [] if (v.get("police") or {}).get("livree") == "banalisee" else [
                ("Rouge Vif", "rouge", "#D11A1A", 0.30, 0.25, 0.02), ("Jaune Vif", "jaune", "#F2C40D", 0.25, 0.25, 0.02),
                ("Vert Vif", "verte", "#1FAF3A", 0.30, 0.25, 0.02)]
            for i, (n, fam, hx, met, rug, ver) in enumerate(vives, len(cs)):
                lignes.append([nom, i, n, fam, hx, met, rug, ver, 0, "usine"])
            bilan.append(f"{nom}: livrée {len(cs)} + {len(vives)} vives")
            continue
        src = SOURCE.get(v["fichier"], v["fichier"])
        sources = src if isinstance(src, list) else [src]
        vus, garde, retirees = set(), [], 0
        for p in [p for s in sources for p in pack.get(s, [])]:
            if not p["couleur_sRGB"].strip():
                retirees += 1
                continue
            rgb = hex_rgb(p["couleur_sRGB"])
            cle = tuple(round(x * 255) for x in rgb)
            if cle in vus:
                continue
            vus.add(cle)
            fam, interdit = famille(rgb)
            if interdit:
                retirees += 1
                continue
            garde.append((rgb, fam, nombre(p["metal"], 0.4), nombre(p["rugosite_vernis"], 0.03), nombre(p["paillettes"], 0.0)))
        for rgb, fam in (((0.95, 0.95, 0.94), "blanche"), ((0.06, 0.06, 0.07), "noire"), ((0.42, 0.43, 0.45), "grise")):
            if len(garde) >= 4:
                break
            if not any(g[1] == fam for g in garde):
                garde.append((rgb, fam, 0.45, 0.03, 0.0))
        compte = {}
        for i, (rgb, fam, met, ver, pai) in enumerate(garde):
            k = compte.get(fam, 0)
            compte[fam] = k + 1
            liste = NOMS[fam]
            n = f"{FAMILLE_FR[fam]} {liste[k % len(liste)]}" + (f" {k // len(liste) + 1}" if k >= len(liste) else "")
            hx = "#%02X%02X%02X" % tuple(round(x * 255) for x in rgb)
            # rugosité de la couche de base : métallisée plus douce (repère : peintures de Forza Horizon, base 0,3 à 0,45)
            rug = round(0.30 + 0.15 * (1 - min(met, 1)), 3)
            lignes.append([nom, i, n, fam, hx, round(min(met, 1), 3), rug, round(min(max(ver, 0.005), 0.2), 3),
                           round(min(pai / 500.0 if pai > 5 else pai / 5.0, 1.0), 3), "usine"])
        bilan.append(f"{nom} ({src}): {len(garde)} gardées, {retirees} retirées")
    with open(SORTIE, "w", encoding="utf-8", newline="") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(["voiture", "n", "nom_couleur", "famille", "srgb", "metal", "rugosite", "rugosite_vernis", "paillettes", "sorte"])
        w.writerows(lignes)
    print("\n".join(bilan))
    print(f"{len(lignes)} peintures -> {SORTIE}")
    return 0




def police_et_carrosseries():
    """Data/CarrosseriesPolice.csv (livrée, feux, motif, sirènes de D:/Maestro/Selection_Voitures/Police/police.csv ; sons de sirène
    vides, remplis par la session des sons) et, dans Data/Carrosseries.csv, les colonnes nom (inventé) et modele3d (DA_<Nom>)."""
    police = os.path.join(RACINE, "Data", "CarrosseriesPolice.csv")
    anciens = {}
    if os.path.exists(police):
        with open(police, encoding="utf-8", newline="") as f:
            anciens = {l["Name"]: l for l in csv.DictReader(f)}
    with open(r"D:\Maestro\Selection_Voitures\Police\police.csv", encoding="utf-8-sig", newline="") as f:
        source = list(csv.DictReader(f, delimiter=";"))
    with open(os.path.join(RACINE, "Data", "Carrosseries.csv"), encoding="utf-8", newline="") as f:
        noms = {l["Name"]: l["maillage"].split("/")[4].split("_", 1)[1] for l in csv.DictReader(f)}
    with open(police, "w", encoding="utf-8", newline="") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(["Name", "nom", "livree", "feux", "motif_feux", "sirene_patrouille", "sirene_poursuite"])
        for l in source:
            a = anciens.get(l["id_jeu"], {})
            w.writerow([l["id_jeu"], noms.get(l["id_jeu"], ""), l["livree"], l["feux"], l["motif_feux"], l["sirene_patrouille"],
                        l["sirene_poursuite"]])
    chemin = os.path.join(RACINE, "Data", "Carrosseries.csv")
    with open(chemin, encoding="utf-8", newline="") as f:
        lignes = list(csv.DictReader(f))
    colonnes = list(lignes[0].keys())
    for c in ("nom", "modele3d"):
        if c not in colonnes:
            colonnes.append(c)
    for l in lignes:
        nom = l["maillage"].split("/")[4].split("_", 1)[1]
        l["nom"] = nom
        l["modele3d"] = f"/Game/Vehicules/Modeles3D/{nom}/DA_{nom}.DA_{nom}"
    with open(chemin, "w", encoding="utf-8", newline="") as f:
        w = csv.DictWriter(f, fieldnames=colonnes, lineterminator="\n")
        w.writeheader()
        w.writerows(lignes)
    print(f"{len(source)} polices -> {police} ; colonnes nom, modele3d -> {chemin}")
    autres_tableaux()


def autres_tableaux():
    """Data/CarrosseriesRares.csv (mêmes colonnes que Data/Carrosseries.csv : lu par HotPointCarrosserie, voiture détaillée DA_<Nom> ;
    camp « rare ») et Data/CarrosseriesLegeres.csv (contrat de la circulation de S3, TASKS/TM4-circulation.md §5 : modèle d'un seul
    tenant, roue, cotes ; pour les voitures garées aussi)."""
    if not os.path.exists(LOT_AUTRES):
        return
    autres = json.load(open(LOT_AUTRES, encoding="utf-8"))
    propres = os.path.join(RACINE, "Saved", "Claude", "TC1", "propres")
    rares = os.path.join(RACINE, "Data", "CarrosseriesRares.csv")
    with open(rares, "w", encoding="utf-8", newline="") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(["Name", "maillage", "camp", "essieu_avant_cm", "essieu_arriere_cm", "voie_avant_cm", "centre_roue_z_cm", "nom",
                    "modele3d", "categorie", "fichier"])
        for v in autres:
            if v["camp"] == "rare":
                n = v["nom"]
                w.writerow([v["Name"], "", "rare", v["essieu_avant_cm"], v["essieu_arriere_cm"], v["voie_avant_cm"], v["centre_roue_z_cm"],
                            n, f"/Game/Vehicules/Modeles3D/{n}/DA_{n}.DA_{n}", v["categorie"], v["fichier"]])
    legeres = os.path.join(RACINE, "Data", "CarrosseriesLegeres.csv")
    with open(legeres, "w", encoding="utf-8", newline="") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(["nom", "type_garee", "categorie", "modele", "roue_modele", "longueur_m", "largeur_m", "hauteur_m", "empattement_m",
                    "voie_m", "rayon_roue_m", "voiture_paquet", "teintes", "fichier"])
        for v in autres:
            if v["camp"] not in ("legere", "decor"):
                continue
            n = v["nom"]
            r = json.load(open(os.path.join(propres, n, f"{n}.json"), encoding="utf-8")).get("leger", {})
            d = f"/Game/Vehicules/Modeles3D/Legeres/{n}"
            roue = f"{d}/Roue/SM_{n}_Roue.SM_{n}_Roue" if r.get("rayon_roue_m") else ""
            w.writerow([n, v.get("type_garee", ""), v["categorie"], f"{d}/Caisse/SM_{n}_Caisse.SM_{n}_Caisse", roue, r.get("longueur_m", ""),
                        r.get("largeur_m", ""), r.get("hauteur_m", ""), r.get("empattement_m", ""), r.get("voie_m", ""),
                        r.get("rayon_roue_m", ""), v["Name"], "COMMUNES" if v["camp"] == "legere" else "", v["fichier"]])
    print(f"-> {rares}, {legeres}")


if __name__ == "__main__":
    code = main()
    police_et_carrosseries()
    sys.exit(code)
