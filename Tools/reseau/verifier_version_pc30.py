"""Vérifie la liste de livraison Win64 d'une version de développement avant copie."""
import argparse
from datetime import datetime
from pathlib import Path


def verifier(dossier):
    projet = Path(__file__).resolve().parents[2]
    manifeste = dossier / "Manifest_UFSFiles_Win64.txt"
    if not manifeste.is_file():
        return ["Manifeste Win64 introuvable"]
    fichiers = {}
    for ligne in manifeste.read_text(encoding="utf-8-sig").splitlines():
        nom, _, date = ligne.partition("\t")
        fichiers[nom.replace("\\", "/").casefold()] = date
    erreurs = []
    for nom in ("HotPoint.exe", "HotPoint/Binaries/Win64/HotPoint.exe",
                "HotPoint/Content/Paks/HotPoint-Windows.pak",
                "HotPoint/Content/Paks/HotPoint-Windows.ucas",
                "HotPoint/Content/Paks/HotPoint-Windows.utoc"):
        cible = dossier / nom
        if not cible.is_file() or not cible.stat().st_size:
            erreurs.append("Absent ou vide : " + nom)
    sequences = [f"Content/Animations/Reciblees/PointChaud/T119/AS_PC_{nom}{vue}.uasset"
                 for nom in ("GRENADE", "MATRAQUE", "MELEE", "PLAQUAGE", "SPRAY_POIVRE", "TASER", "TIR_IA")
                 for vue in ("", "_FP")]
    ressources = ["Content/VilleNeuve/L_VilleNeuve.umap",
                   "Content/VilleNeuve/Modeles/SM_VN_Mob_Verre_brise.uasset",
                   "Content/MultiplayerFPSKIT/Blueprints/BP_BaseCharacter.uasset",
                   "Content/UltimateMenu/Blueprints/Framework/UMS_GameInstance.uasset",
                   "Content/Joueur/DT_Joueur.uasset", "Content/Donnees/DT_Police.uasset",
                   "Content/Donnees/DT_Armes.uasset", "Content/Armes/Donnees/DT_ArmesTir.uasset",
                   "Content/Police/Donnees/DT_PoliceForces.uasset", "Data/Images/TITRE.png",
                   "Content/Commerces/Donnees/DT_CommercesGestes.uasset",
                   "Content/PNJ/Donnees/DT_PnjGestes.uasset",
                   "Plugins/DriftVehicleKit/DVK_CarGeometry.csv",
                   "Plugins/DriftVehicleKit/DVK_CarPresets.csv",
                   "Data/Partie/Partie.csv", "Data/Partie/PartieMoments.csv",
                   "Data/Partie/Extraction.csv", "Data/Interface/Annonces.csv",
                   "Data/VilleNeuve/Reperes_VilleNeuve.csv", "Data/PoliceCommissariat.csv",
                   "Data/Butin.csv", "Data/Boutique.csv",
                   "Data/Interface/Astuces.csv", "Data/Salon.csv", "Data/Plans.csv",
                   "Data/Reanimation.csv", "Data/Economie/Regles.csv"]
    config = (projet / "Config/DefaultEditor.ini").read_text(encoding="utf-8-sig")
    for nom in ("Arrestation", "CamerasVoitures", "ConduitePoursuite", "Effets", "PiloteIA"):
        ressources.append("Content/Donnees/DT_" + nom + ".uasset")
    def paquets(section):
        bloc = config.partition("[" + section + "]")[2].split("[", 1)[0]
        return {"Content/" + ligne[len("+Map=/Game/"):] + ".uasset" for ligne in bloc.splitlines()
                if ligne.startswith("+Map=/Game/")}
    sons = paquets("SonsCasse")
    dynamiques = paquets("RessourcesJeuPC30")
    if not dynamiques:
        erreurs.append("Aucun paquet de jeu chargé par chemin")
    ressources.extend(sorted(dynamiques))
    if len(sons) != 40:
        erreurs.append("La sélection doit contenir 40 sons de casse")
    for nom in sequences + ressources + sorted(sons):
        cle = ("HotPoint/" + nom).casefold()
        if cle not in fichiers:
            erreurs.append("Absent du manifeste : " + nom)
        elif nom.endswith(".csv"):
            try:
                date = datetime.fromisoformat(fichiers[cle].replace("Z", "+00:00"))
                if date.timestamp() + 2 < (projet / nom).stat().st_mtime:
                    erreurs.append("CSV à comparer, source locale plus récente : " + nom)
            except (ValueError, OSError):
                erreurs.append("Date ou source locale indisponible : " + nom)
    return erreurs


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dossier", type=Path, help="Dossier contenant HotPoint.exe et le manifeste UFS")
    erreurs = verifier(parser.parse_args().dossier)
    if erreurs:
        print("\n".join(erreurs))
        raise SystemExit(1)
    print("Manifeste PC30 conforme (carte, 14 animations, 40 sons, 2 tables de gestes, données et paquets).")
    print("Reste à tester le chargement effectif en jeu.")
