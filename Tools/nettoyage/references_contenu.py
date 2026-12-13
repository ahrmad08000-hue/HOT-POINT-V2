"""Tri du contenu (29/11) : quels fichiers de Content/ le jeu utilise vraiment, sans ouvrir Unreal.
Méthode : chaque .uasset/.umap garde en clair, dans sa table de noms, le chemin /Game/... de tout ce qu'il référence
(références dures et souples). On part des points d'entrée (chemins /Game/... cités par Config, Source, Data, Tools,
et les plugins), on suit les références de proche en proche, et on compte par dossier ce qui est atteint.
Les acteurs des cartes en monde ouvert (__ExternalActors__/__ExternalObjects__) suivent leur carte.
  python -I -B Tools/nettoyage/references_contenu.py   -> Saved/Claude/Tri_contenu_2911/ (rapport.md, fichiers.csv)"""
import os
import re
import subprocess

P = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
C = os.path.join(P, "Content")
SORTIE = os.path.join(P, "Saved", "Claude", "Tri_contenu_2911")
MOTIF = re.compile(rb"/Game/[A-Za-z0-9_\-/]+")
MOTIF_T = re.compile(r"/Game/[A-Za-z0-9_\-/]+")


def fichier_de(paquet):
    rel = paquet[len("/Game/"):]
    for ext in (".uasset", ".umap"):
        f = os.path.join(C, rel + ext)
        if os.path.isfile(f):
            return f
    return None


# tous les fichiers du contenu
tous = {}
for r, _, fs in os.walk(C):
    for f in fs:
        if f.endswith((".uasset", ".umap")):
            chemin = os.path.join(r, f)
            tous[os.path.normcase(chemin)] = os.path.getsize(chemin)

# points d'entrée : chemins cités en texte
entrees = set()
for dossier in ("Config", "Source", "Data", "Plugins") + (("Tools",) if os.environ.get("AVEC_OUTILS") else ()):
    for r, _, fs in os.walk(os.path.join(P, dossier)):
        for f in fs:
            chemin = os.path.join(r, f)
            if f.endswith((".ini", ".h", ".cpp", ".cs", ".csv", ".py", ".bat", ".ps1", ".json", ".txt")):
                try:
                    texte = open(chemin, encoding="utf-8", errors="ignore").read()
                except OSError:
                    continue
                entrees.update(m.rstrip("/") for m in MOTIF_T.findall(texte))
            elif f.endswith((".uasset", ".umap")) and dossier == "Plugins":
                try:
                    entrees.update(m.decode().rstrip("/") for m in MOTIF.findall(open(chemin, "rb").read()))
                except OSError:
                    pass

for b in ("Tools/Jouer.bat",):
    entrees.update(m.rstrip("/") for m in MOTIF_T.findall(open(os.path.join(P, b), encoding="utf-8", errors="ignore").read()))
vus, pile = set(), []
for e in entrees:
    f = fichier_de(e)
    if f:
        pile.append(f)
        continue
    d = os.path.join(C, e[len("/Game/"):])          # un dossier entier cité (chargement par dossier)
    if os.path.isdir(d):
        for r, _, fs in os.walk(d):
            pile += [os.path.join(r, x) for x in fs if x.endswith((".uasset", ".umap"))]
while pile:
    f = os.path.normcase(pile.pop())
    if f in vus or f not in tous:
        continue
    vus.add(f)
    try:
        donnees = open(f, "rb").read()
    except OSError:
        continue
    for m in set(MOTIF.findall(donnees)):
        cible = fichier_de(m.decode().rstrip("/"))
        if cible and os.path.normcase(cible) not in vus:
            pile.append(cible)
    if f.endswith(".umap"):                          # acteurs externes de la carte
        rel = os.path.relpath(f, os.path.normcase(C))[:-5]
        for ext in ("__ExternalActors__", "__ExternalObjects__"):
            d = os.path.join(C, ext, rel)
            if os.path.isdir(d):
                for r, _, fs in os.walk(d):
                    pile += [os.path.join(r, x) for x in fs]

suivis = set(os.path.normcase(os.path.join(P, l)) for l in subprocess.run(
    ["git", "ls-files", "Content"], cwd=P, capture_output=True, text=True).stdout.splitlines())
par = {}
for f, t in tous.items():
    haut = os.path.relpath(f, os.path.normcase(C)).split(os.sep)[0]
    d = par.setdefault(haut, [0, 0, 0, 0, 0])
    d[0] += 1; d[1] += t
    if f in vus:
        d[2] += 1; d[3] += t
    if f in suivis:
        d[4] += 1
os.makedirs(SORTIE, exist_ok=True)
with open(os.path.join(SORTIE, "fichiers.csv"), "w", encoding="utf-8") as s:
    s.write("fichier,octets,utilise,suivi_git\n")
    for f, t in sorted(tous.items()):
        s.write("%s,%d,%d,%d\n" % (os.path.relpath(f, os.path.normcase(P)), t, f in vus, f in suivis))
lignes = []
for haut, (n, t, nu, tu, ns) in sorted(par.items(), key=lambda x: -(x[1][1] - x[1][3])):
    lignes.append("| %s | %d | %.2f | %d | %.2f | %.2f | %s |" % (haut, n, t / 1e9, nu, tu / 1e9, (t - tu) / 1e9,
                  "oui" if ns == n else ("non" if ns == 0 else "en partie")))
total = sum(tous.values()); utile = sum(tous[f] for f in vus)
with open(os.path.join(SORTIE, "rapport.md"), "w", encoding="utf-8") as s:
    s.write("# Contenu utilisé par le jeu (29/11)\n\nPoints d'entrée : %d chemins cités. Fichiers atteints : %d sur %d ; "
            "%.1f Go utilisés sur %.1f Go.\n\n| Dossier | Fichiers | Go | Utilisés | Go utilisés | Go inutilisés | Dans Git |\n"
            "|---|---|---|---|---|---|---|\n" % (len(entrees), len(vus), len(tous), utile / 1e9, total / 1e9) + "\n".join(lignes) + "\n")
print("atteints %d / %d fichiers ; %.1f / %.1f Go" % (len(vus), len(tous), utile / 1e9, total / 1e9))
