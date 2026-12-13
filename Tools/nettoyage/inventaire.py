"""Inventaire (S18, 13/11) : pour chaque dossier de Content et de Plugins : taille, qui le cite (code, données, config, outils), qui en dépend (registre d'Unreal).
Lit Saved/Claude/Nettoyage/dossiers_deps.txt (ue_dossiers.py). Sortie : Saved/Claude/Nettoyage/matrice.txt. Ne modifie rien."""
import collections
import os
import re

RACINE = r"D:\Hot Point\HotPoint"
os.chdir(RACINE)
BS = chr(92)


def taille(p):
    t = 0
    for r, _, fs in os.walk(p):
        for f in fs:
            try:
                t += os.path.getsize(os.path.join(r, f))
            except OSError:
                pass
    return t


dirs = [d for d in os.listdir("Content") if os.path.isdir("Content/" + d)]
txt = {}
EXT = (".h", ".cpp", ".cs", ".csv", ".ini", ".py", ".json", ".ps1", ".bat")
for sous in ("Source", "Data", "Config", "Tools"):
    for r, _, fs in os.walk(sous):
        for f in fs:
            if f.lower().endswith(EXT):
                try:
                    txt[os.path.join(r, f).replace(BS, "/")] = open(os.path.join(r, f), encoding="utf-8", errors="replace").read()
                except OSError:
                    pass
deps = collections.defaultdict(list)
for l in open("Saved/Claude/Nettoyage/dossiers_deps.txt", encoding="utf-8"):
    a, b, n = l.rstrip("\n").split("\t")
    if b.startswith("/Game/"):
        deps[b[6:]].append((a.replace("/Game/", "").lstrip("/"), int(n)))
sortie = []
for d in sorted(dirs, key=lambda d: -taille("Content/" + d)):
    t = taille("Content/" + d)
    if t < 5e6:
        continue
    pat = re.compile("(?:/Game/|Content[/" + BS + BS + "]+)" + re.escape(d) + "(?![A-Za-z0-9_])")
    par = collections.Counter()
    for f, c in txt.items():
        if pat.search(c):
            p = f.split("/")
            par[p[0] if p[0] != "Tools" else "/".join(p[:2])] += 1
    ent = sorted(deps.get(d, []), key=lambda x: -x[1])[:5]
    sortie.append("%s\t%.0f Mo\tcite par: %s\tdépendent de lui: %s" % (
        d, t / 1e6, ", ".join("%s(%d)" % kv for kv in par.most_common(7)) or "-", ", ".join("%s:%d" % x for x in ent) or "-"))
open("Saved/Claude/Nettoyage/matrice.txt", "w", encoding="utf-8").write("\n".join(sortie))
