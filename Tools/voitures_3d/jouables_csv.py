# -*- coding: utf-8 -*-
"""Data/VoituresJouables.csv (fiche TC1 E23, S2, 12/11 soir) : les 20 voitures jouables pour le salon et la boutique (S14, Data/Boutique.csv).
Une ligne par voiture : identifiant du jeu (celui de ChoisirVoiture), nom inventé, camp, catégorie de performance, rang dans le camp,
chiffres du catalogue du plugin (DVK_CarPresets.csv : CatalogPS, vitesse maximale, 0 à 100), masse, transmission, turbo, nombre de peintures
et version préparée. Niveaux et prix : à fixer par S14 (ce fichier n'en met pas).

    python -I -B Tools/voitures_3d/jouables_csv.py
"""
import csv
import io
import os

ICI = os.path.dirname(os.path.abspath(__file__))
RACINE = os.path.abspath(os.path.join(ICI, "..", ".."))


def categorie(ps):
    if ps <= 250:
        return "debutante"
    if ps <= 500:
        return "sport"
    if ps <= 700:
        return "haute_performance"
    return "supercar"


def main():
    pre = {r["---"]: r for r in csv.DictReader(open(os.path.join(RACINE, "Plugins", "DriftVehicleKit", "DVK_CarPresets.csv"), encoding="utf-8"))}
    peintures = {}
    for r in csv.DictReader(open(os.path.join(RACINE, "Data", "Peintures.csv"), encoding="utf-8")):
        peintures[r["voiture"]] = peintures.get(r["voiture"], 0) + 1
    police = {r["nom"]: r for r in csv.DictReader(open(os.path.join(RACINE, "Data", "CarrosseriesPolice.csv"), encoding="utf-8"))}
    lignes, vus = [], set()
    for r in csv.DictReader(open(os.path.join(RACINE, "Data", "Carrosseries.csv"), encoding="utf-8")):
        if r["camp"] not in ("police", "bandit") or r["nom"] in vus:
            continue
        vus.add(r["nom"])
        p = pre.get(r["Name"], {})
        ps = float(p.get("CatalogPS") or 0)
        lignes.append({"id": r["Name"], "nom": r["nom"], "camp": r["camp"], "ps": ps, "categorie": categorie(ps),
                       "masse_kg": p.get("MassKg", ""), "transmission": "integrale" if p.get("DriveLayout") == "2" else "propulsion",
                       "vmax_kmh": p.get("CatalogTopSpeedKph", ""), "zero_cent_s": p.get("CatalogAccel0To100", ""),
                       "turbo": "1" if p.get("MaxTurboBoost") else "0", "peintures": peintures.get(r["nom"], 0),
                       "livree": (police.get(r["nom"]) or {}).get("livree", ""), "version_preparee": "1" if r["camp"] == "bandit" else "0"})
    for camp in ("police", "bandit"):
        for rang, l in enumerate(sorted([x for x in lignes if x["camp"] == camp], key=lambda x: x["ps"]), 1):
            l["rang_dans_le_camp"] = rang
    lignes.sort(key=lambda x: (x["camp"], x["rang_dans_le_camp"]))
    colonnes = ["id", "nom", "camp", "categorie", "rang_dans_le_camp", "ps", "vmax_kmh", "zero_cent_s", "masse_kg", "transmission", "turbo",
                "peintures", "livree", "version_preparee"]
    tampon = io.StringIO()
    w = csv.writer(tampon, lineterminator="\n")
    w.writerow(colonnes)
    for l in lignes:
        w.writerow([int(l[c]) if c == "ps" else l[c] for c in colonnes])
    open(os.path.join(RACINE, "Data", "VoituresJouables.csv"), "w", encoding="utf-8", newline="").write(tampon.getvalue())
    print(f"{len(lignes)} voitures -> Data/VoituresJouables.csv")


if __name__ == "__main__":
    main()
