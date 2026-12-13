# Fiche 08 (p), calcul du serveur : lit le releve « stat dumpave -num=300 » ecrit par le serveur du banc (HotPointJoueurPack, 150 s apres
# la pose) et donne la repartition du temps du fil du jeu par systeme, pour un ou plusieurs bancs (avant / apres un levier).
#   python -I -B Tools/joueur/calcul_serveur.py banc_p_cpu banc_p_cpu3
import re
import sys
from pathlib import Path

RACINE = Path(__file__).resolve().parents[2]
POSTES = [
    ("fil du jeu, travail total", "GameEngine Tick - "),
    ("  monde : ticks des acteurs", "Tick Time - STAT_TickTime"),
    ("    avant physique (PrePhysics)", "TG_PrePhysics - "),
    ("    physique Chaos (pas)", "Physics Tick - "),
    ("      voitures : pas de conduite", "STAT_AsyncPhys_TickActors"),
    ("      rayons de roues (requetes)", None),
    ("    pendant physique (animations...)", "Start TG_DuringPhysics"),
    ("      squelette CharacterMesh0", "BP_RPG_Character_C.CharacterMesh0"),
    ("      squelette Body", "BP_RPG_Character_C.Body"),
    ("  reseau : reception (ServerMove...)", "Net Tick Time"),
    ("  reseau : envoi (repliquer)", "Net Broadcast Tick Time"),
    ("  objets a tick (sous-systemes)", "GT Tickable Time"),
    ("fil du jeu, attente (image a 30)", "Game thread idle time"),
]


def lire(dossier):
    lignes = (RACINE / "Saved/Claude/TJ1" / dossier / "journal_dedie.log").read_text(encoding="utf-8", errors="replace").splitlines()
    debut = [i for i, l in enumerate(lignes) if "frames, average" in l]
    if not debut:
        return None
    valeurs = {}
    dans_voitures = False
    for l in lignes[debut[0]:debut[0] + 8000]:
        m = re.search(r"LogStats:( +)([\d.]+)ms \(\s*(\d+)\)\s+-\s+(.*)", l)
        if not m:
            continue
        nom, ms = m.group(4), float(m.group(2))
        for titre, cle in POSTES:
            if cle and cle in nom and titre not in valeurs:
                valeurs[titre] = ms
        if "STAT_AsyncPhys_TickActors" in nom:
            dans_voitures = True
        elif dans_voitures and nom.startswith("SceneQueryTotal"):
            valeurs.setdefault("      rayons de roues (requetes)", ms)
            valeurs.setdefault("nombre de rayons par image", int(m.group(3)))
            dans_voitures = False
    return valeurs


def main():
    bancs = sys.argv[1:] or ["banc_p_cpu"]
    tables = [lire(b) for b in bancs]
    print(f"{'ms par image':40}" + "".join(f"{b:>16}" for b in bancs))
    for titre, _ in POSTES + [("nombre de rayons par image", None)]:
        print(f"{titre:40}" + "".join(f"{(t or {}).get(titre, float('nan')):>16.2f}" for t in tables))


if __name__ == "__main__":
    main()
