"""Tailles utilisées / inutilisées par dossier d'après atteignables.txt (ue_atteignables.py). Sortie : Saved/Claude/Nettoyage/tailles.txt. Ne modifie rien."""
import collections
import os

RACINE = r"D:\Hot Point\HotPoint"
N = RACINE + r"\Saved\Claude\Nettoyage"
EXTS = (".uasset", ".umap", ".uexp", ".ubulk", ".uptnl")


def fichiers(pkg):
    if pkg.startswith("/Game/"):
        base = os.path.join(RACINE, "Content", pkg[6:].replace("/", os.sep))
    elif pkg.startswith("/Engine") or pkg.count("/") < 2:
        return []
    else:
        nom, _, reste = pkg[1:].partition("/")
        base = os.path.join(RACINE, "Plugins", nom, "Content", reste.replace("/", os.sep))
    return [base + e for e in EXTS if os.path.exists(base + e)]


def cle(pkg, niveau):
    q = pkg.split("/")
    if q[1] == "Game":
        return "/".join(q[:2 + niveau])
    return "/" + q[1] if niveau == 1 else "/".join(q[:2 + niveau - 1])


att = set(l for l in open(N + r"\atteignables.txt", encoding="utf-8").read().split("\n") if l)
tous = [l for l in open(N + r"\tous_paquets.txt", encoding="utf-8").read().split("\n") if l]
res = {1: collections.defaultdict(lambda: [0, 0, 0, 0]), 2: collections.defaultdict(lambda: [0, 0, 0, 0])}
for p in tous:
    fs = fichiers(p)
    if not fs:
        continue
    t = sum(os.path.getsize(f) for f in fs)
    for niv in (1, 2):
        r = res[niv][cle(p, niv)]
        if p in att:
            r[0] += t
            r[1] += 1
        else:
            r[2] += t
            r[3] += 1
sortie = []
for niv, titre in ((1, "NIVEAU 1"), (2, "NIVEAU 2 (> 150 Mo inutilisés)")):
    sortie.append("## " + titre + " : dossier | utilisé Mo (paquets) | non atteint Mo (paquets)")
    for k, (u, nu, i, ni) in sorted(res[niv].items(), key=lambda kv: -kv[1][2]):
        if (i > 150e6) if niv == 2 else (i + u > 20e6):
            sortie.append("%s | %.0f (%d) | %.0f (%d)" % (k, u / 1e6, nu, i / 1e6, ni))
open(N + r"\tailles.txt", "w", encoding="utf-8").write("\n".join(sortie))

# liste des fichiers non atteints, par paquet (pour une suppression ciblée plus tard ; rien n'est supprimé ici)
with open(N + r"\fichiers_non_atteints.txt", "w", encoding="utf-8") as out:
    for p in tous:
        if p in att or not p.startswith("/Game/"):
            continue
        for f in fichiers(p):
            out.write("%d\t%s\n" % (os.path.getsize(f), os.path.relpath(f, RACINE)))
