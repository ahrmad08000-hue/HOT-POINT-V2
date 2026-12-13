# Session Joueur (TJ1) : lecture compacte de Saved/Claude/TJ1/ecrans_sortie.txt (hors Unreal) : une ligne par element d'ecran.
#   python analyser_ecrans.py [mot]     seulement les ecrans dont le chemin contient « mot »
import io
import os
import re
import sys

RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
t = io.open(os.path.join(RACINE, "Saved", "Claude", "TJ1", "ecrans_sortie.txt"), encoding="utf-8").read()
mot = sys.argv[1].lower() if len(sys.argv) > 1 else ""
BS = chr(92)
NL = chr(10)
for bloc in t.split("##### ")[1:]:
    chemin, _, reste = bloc.partition(NL)
    if mot and mot not in chemin.lower():
        continue
    print("#####", chemin.split("/")[-1])
    i = reste.find('Description="')
    d = (reste[i + 13:] if i >= 0 else reste).replace(BS + "n", NL).replace(BS + '"', '"').replace(BS + "'", "'")
    for ligne in d.split(NL):
        if not ligne.strip():
            continue
        tete = re.match(r"(\s*)\[(\d+)\] (\S+) (\S+)", ligne)
        if not tete:
            print("   ?", ligne[:120])
            continue
        infos = []
        x = re.search(r'Text:NSLOCTEXT\([^,]+, [^,]+, "([^"]*)"\)', ligne)
        if x:
            infos.append("texte=« %s »" % x.group(1)[:60])
        x = re.search(r"ResourceObject=\"[^']*'([^']+)'", ligne)
        if x:
            infos.append("image=" + x.group(1).split(".")[-1])
        x = re.search(r"Visibility:(\w+)", ligne)
        if x:
            infos.append("vis=" + x.group(1))
        x = re.search(r"Offsets=\(Left=([-\d.]+),Top=([-\d.]+),Right=([-\d.]+),Bottom=([-\d.]+)\)", ligne)
        if x:
            infos.append("place=(%s ; %s) taille=(%s ; %s)" % tuple(str(int(float(v))) for v in x.groups()))
        x = re.search(r"Anchors=\(Minimum=\(X=([\d.]+),Y=([\d.]+)\),Maximum=\(X=([\d.]+),Y=([\d.]+)\)\)", ligne)
        if x:
            infos.append("ancres=%s,%s-%s,%s" % tuple((v.rstrip("0").rstrip(".") or "0") for v in x.groups()))
        x = re.search(r"Font:\(.*?Size=([\d.]+)", ligne)
        if x:
            infos.append("police=%s" % x.group(1).rstrip("0").rstrip("."))
        x = re.search(r"(?:ColorAndOpacity|FillColorAndOpacity):\((?:SpecifiedColor=\()?R=([\d.]+),G=([\d.]+),B=([\d.]+)", ligne)
        if x:
            infos.append("couleur=%.2f,%.2f,%.2f" % tuple(float(v) for v in x.groups()))
        print("%s%s %s  %s" % (tete.group(1), tete.group(3), tete.group(4), " | ".join(infos)))
