#!/usr/bin/env python3
"""Purge de l'historique, PHASE 1 : clone miroir HORS du projet, réécriture, vérification. N'ENVOIE RIEN.

Usage : python -I -B Tools/nettoyage/miroir_reecrire.py [--url <depot>] [--dossier <dossier>]
Refait tout depuis un clone neuf de GitHub (à relancer le jour du « GO purge », pour reprendre les derniers commits).
Le mot cherché n'est lu que dans MOTS_FILE ; il n'est jamais affiché ni écrit dans le dépôt.
Nécessite : git, git-filter-repo (pip install git-filter-repo).
"""
import argparse
import os
import re
import shutil
import subprocess
import sys

MOTS_FILE = os.environ.get("NETTOYAGE_MOTS", r"D:\Hot Point\HorsProjet\nettoyage\mots_interdits.txt")
URL = "https://github.com/ahrmad41-hub/hot-point.git"
DOSSIER = r"D:\Hot Point\HorsProjet\nettoyage"
JETON = r"""[^\s"'<>,;()\[\]{}]*"""


def git(cwd, *a, **kw):
    return subprocess.run(["git", *a], cwd=cwd, capture_output=True, **kw)


def motifs():
    with open(MOTS_FILE, encoding="utf-8-sig") as f:
        return [l.strip() for l in f if l.strip() and not l.startswith("#")]


def verifier(miroir):
    """Renvoie le nombre d'occurrences restantes (messages, contenus, objets, noms de refs). Doit être 0."""
    alt = "|".join("(?:%s)" % m for m in motifs())
    rx = re.compile(alt.encode(), re.I)
    total = 0
    total += len(git(miroir, "log", "--all", "-i", "-G" + alt, "--format=%h").stdout.split())
    total += len(git(miroir, "log", "--all", "-i", "-E", "--grep=" + alt, "--format=%h").stdout.split())
    p = subprocess.Popen(["git", "cat-file", "--batch-all-objects", "--batch"], cwd=miroir, stdout=subprocess.PIPE)
    n = 0
    while True:
        h = p.stdout.readline()
        if not h:
            break
        _, _, taille = h.split()
        d = p.stdout.read(int(taille))
        p.stdout.read(1)
        if rx.search(d) or rx.search(d.replace(b"\x00", b"")):
            n += 1
    p.wait()
    total += n
    refs = git(miroir, "for-each-ref", "--format=%(refname)").stdout.split()
    total += sum(1 for r in refs if rx.search(r))
    return total


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--url", default=URL)
    ap.add_argument("--dossier", default=DOSSIER)
    a = ap.parse_args()
    miroir = os.path.join(a.dossier, "miroir")
    if os.path.exists(miroir):
        shutil.rmtree(miroir, onerror=lambda f, p, e: (os.chmod(p, 0o700), f(p)))
    env = dict(os.environ, GIT_LFS_SKIP_SMUDGE="1")
    subprocess.run(["git", "-c", "filter.lfs.required=false", "clone", "--mirror", a.url, miroir], check=True, env=env)
    regles = os.path.join(a.dossier, "remplacements.txt")
    alt = "|".join("(?:%s)" % m for m in motifs())
    with open(regles, "w", encoding="utf-8") as f:
        f.write("regex:(?i)%s(?:%s)%s==>\n" % (JETON, alt, JETON))
    subprocess.run(["git", "filter-repo", "--force", "--replace-text", regles, "--replace-message", regles],
                   cwd=miroir, check=True)
    reste = verifier(miroir)
    print("OCCURRENCES RESTANTES dans le miroir :", reste)
    return 0 if reste == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
