"""Enregistre des fichiers sur la branche de travail et, au choix, l'envoie sur GitHub (29/11).

  python -I -B Tools/enregistrer.py "message" chemin1 [chemin2 ...] [--pousser]

- Seuls les chemins donnés partent (fichier ou dossier ; ajouts, changements et suppressions). Ce que d'autres sessions ont
  préparé ou modifié ailleurs n'est jamais emporté : chaque session donne SES fichiers, un par un ou par dossier à elle.
- Le dossier doit être sur la branche de travail (BRANCHE ci-dessous). Le commit se fait dans un index à part, puis la branche
  avance d'un coup (refus si elle a bougé entre-temps : on recommence, trois essais). L'index du dossier est ensuite recalé
  pour ces chemins : `git status` reste juste.
- --pousser : envoie la branche (quatre essais ; vérifie sur GitHub si un autre envoi l'a déjà emportée).
- Remplace Tools/ville_neuve/enregistrer.py (séparation TM3 / conduite, retirée le 29/11).
"""
import os
import subprocess
import sys
import tempfile
import time

RACINE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BRANCHE = "agent/claude/TM3-ville-neuve"
INDEX = os.path.join(RACINE, ".git", "index-enregistrer")
SIGNATURE = "Co-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>"


def git(*args, index=None, sans_erreur=False):
    env = dict(os.environ)
    if index:
        env["GIT_INDEX_FILE"] = index
    r = subprocess.run(["git", "-c", "core.safecrlf=false", *args], cwd=RACINE, env=env, capture_output=True)
    if r.returncode and not sans_erreur:
        raise SystemExit(f"ERREUR : git {' '.join(args)} : {r.stderr.decode('utf-8', 'replace').strip()}")
    return r.stdout.decode("utf-8", "replace").strip()


def enregistrer(message, chemins):
    tete = git("symbolic-ref", "-q", "HEAD", sans_erreur=True)
    if tete != f"refs/heads/{BRANCHE}":
        raise SystemExit(f"ERREUR : le dossier est sur « {tete or 'aucune branche'} », pas sur {BRANCHE}. Rien n'est fait.")
    for essai in range(3):
        parent = git("rev-parse", "HEAD")
        if os.path.exists(INDEX):
            os.remove(INDEX)
        git("read-tree", parent, index=INDEX)
        for c in chemins:
            if os.path.exists(os.path.join(RACINE, c)):
                git("add", "-A", "--", c, index=INDEX)
            else:
                git("rm", "-r", "-q", "--cached", "--ignore-unmatch", "--", c, index=INDEX)
        arbre = git("write-tree", index=INDEX)
        os.remove(INDEX)
        if arbre == git("rev-parse", f"{parent}^{{tree}}"):
            print("Rien de neuf à enregistrer pour ces chemins.")
            return False
        with tempfile.NamedTemporaryFile("w", delete=False, encoding="utf-8", suffix=".txt") as f:
            # une signature déjà dans le message (le modèle de la session) reste seule
            f.write(message.rstrip() + ("" if "Co-Authored-By:" in message else "\n\n" + SIGNATURE) + "\n")
            fichier = f.name
        commit = git("commit-tree", arbre, "-p", parent, "-F", fichier)
        os.remove(fichier)
        r = subprocess.run(["git", "update-ref", f"refs/heads/{BRANCHE}", commit, parent], cwd=RACINE, capture_output=True)
        if r.returncode == 0:
            changes = git("diff-tree", "-r", "--name-status", parent, commit).splitlines()
            # l'index du dossier, recalé pour ces chemins seulement (un autre index.lock peut gêner : on réessaie)
            for _ in range(5):
                if subprocess.run(["git", "reset", "-q", "--", *chemins], cwd=RACINE, capture_output=True).returncode == 0:
                    break
                time.sleep(1)
            print(f"{BRANCHE} : {commit[:9]} ({len(changes)} fichier(s))")
            for c in changes[:40]:
                print("  ", c)
            if len(changes) > 40:
                print(f"   … et {len(changes) - 40} autres")
            return True
        time.sleep(2)
    raise SystemExit("ERREUR : la branche a bougé trois fois pendant l'enregistrement ; relancer.")


def pousser():
    for essai in range(4):
        r = subprocess.run(["git", "push", "origin", f"refs/heads/{BRANCHE}:refs/heads/{BRANCHE}"], cwd=RACINE,
                           capture_output=True)
        sortie = (r.stdout + r.stderr).decode("utf-8", "replace")
        if r.returncode == 0:
            print("envoyé sur GitHub")
            return
        if "LFS budget" in sortie or "exceeded its LFS" in sortie:
            raise SystemExit("ERREUR : GitHub refuse les gros fichiers (quota LFS dépassé, à régler par le créateur). "
                             "Le commit reste en local. Ne pas enregistrer de .uasset/.umap sur la branche de travail "
                             "tant que le quota n'est pas rétabli (voir TASKS/_JOURNAL.md).")
        time.sleep(5 + 5 * essai)
        subprocess.run(["git", "fetch", "-q", "origin", BRANCHE], cwd=RACINE)
        dedans = subprocess.run(["git", "merge-base", "--is-ancestor", "HEAD", f"origin/{BRANCHE}"], cwd=RACINE)
        if dedans.returncode == 0:
            print("envoi : déjà sur GitHub (un autre envoi l'a emporté)")
            return
    raise SystemExit("ERREUR : envoi refusé après 4 essais :\n" + sortie[-600:])


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    if len(args) < 2:
        raise SystemExit(__doc__)
    message, chemins = args[0], [c.replace("\\", "/").rstrip("/") for c in args[1:]]
    for c in chemins:
        if os.path.isabs(c) or c.startswith(".."):
            raise SystemExit(f"ERREUR : chemin hors du projet : {c}")
    enregistrer(message, chemins)
    if "--pousser" in sys.argv:
        pousser()


if __name__ == "__main__":
    main()
