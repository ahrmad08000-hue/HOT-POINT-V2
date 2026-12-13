"""Relire le contrôle du véritable lanceur avec -Titre -VerifierFPS."""
import re
import sys
from pathlib import Path

dossier = Path(__file__).resolve().parents[2] / "Saved" / "Claude" / "TJ1" / sys.argv[1]
journal = (dossier / "journal_seul.log").read_text(encoding="utf-8", errors="replace")
etapes = re.findall(r"LANCEUR : etape (\d+)", journal)
menus = re.findall(r"TJ1 MENUS : disponible 1 \| ouvert (\d) .*?pause 0 \|", journal)
poses = [tuple(map(float, p)) for p in re.findall(
    r"TJ1 LANCEUR : FPS BP_BaseCharacter_C_\d+ vitesse=([\d.]+) distance_camera=([\d.]+) chargeur=(\d+) recharge=(-?[\d.]+)",
    journal)]
postures = re.findall(r"TJ1 LANCEUR : posture accroupie=(\d) vitesse_max=(\d+)", journal)
complet = len(poses) == len(postures) == 8
controles = {
    "mode FPS et personnage du pack": "Game class is 'HotPointModeFPS'" in journal and complet,
    "titre, menu puis ville": "".join(etapes) == "2233334444444" and "LANCEUR : JOUER" in journal,
    "ouverture et retour au titre puis en partie": "".join(menus) == "0000100000010"
    and journal.count("TJ1 MENUS : touche Escape (prise)") == 3,
    "deux vues et marche": complet and min(poses[0][1], poses[1][1]) < 100
    and max(poses[0][1], poses[1][1]) > 200 and poses[2][0] > 0
    and abs(poses[0][1] - poses[3][1]) < 5,
    "C ne baisse pas le joueur et Ctrl le baisse puis le relève": complet
    and "".join(p[0] for p in postures) == "00000010" and abs(poses[2][0] - float(postures[2][1])) < 1,
    "un tir et recharge terminée": complet and [p[2] for p in poses[:6]] == [30, 30, 30, 30, 29, 30]
    and 0 <= poses[4][3] < 1 and poses[5][3] < 0,
    "captures présentes": all((dossier / f"ecran_{n}.png").is_file() for n in range(1, 14)),
    "sonde sans erreur": "TJ1 LANCEUR : erreur" not in journal and "Fatal error" not in journal,
}
for nom, ok in controles.items():
    print("VERT" if ok else "ROUGE", nom)
sys.exit(0 if all(controles.values()) else 1)
