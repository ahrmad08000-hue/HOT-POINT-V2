"""Assemble Docs/Sons/SONNISS-tri.md : tete + tableaux mesures + fin. Controle le nombre de colonnes de chaque tableau."""
import sys, os, io, datetime
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from outils import TRAVAIL

M = os.path.join(TRAVAIL, "mesures")
h = datetime.datetime.now()
heure = "%d h %02d" % (h.hour, h.minute)
tete = io.open(os.path.join(M, "doc_tete.txt"), encoding="utf-8").read().replace("{HEURE_FIN}", heure)
corps = io.open(os.path.join(M, "tableau1.txt"), encoding="utf-8").read()
fin = io.open(os.path.join(M, "doc_fin.txt"), encoding="utf-8").read()
doc = tete + corps + fin
# controle des tableaux
nb = None
for n, l in enumerate(doc.split("\n"), 1):
    if l.startswith("|"):
        c = l.count("|")
        if nb is None:
            nb = c
        elif c != nb:
            print("ligne %d : %d barres au lieu de %d" % (n, c, nb))
    else:
        nb = None
sortie = r"D:\Hot Point\HotPoint\Docs\Sons\SONNISS-tri.md"
io.open(sortie, "w", encoding="utf-8", newline="\n").write(doc)
print(sortie, len(doc), "caracteres ;", doc.count("\n"), "lignes ;", heure)
