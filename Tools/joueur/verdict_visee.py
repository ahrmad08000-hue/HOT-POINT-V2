# Session Joueur (TJ1) : VERDICT de la visee et de la vue, hors Unreal. Lit le journal d un passage de controle_visee.py
# (Saved/Claude/TJ1/<dossier>/*.log) et dit VERT ou ROUGE pour chaque critere du chef (15/11) :
#   - en visee : canon a 0,5 degre au plus de l axe du regard ; roulis 0,5 degre au plus ; centre de la mire a 2 pixels au plus du
#     centre de l ecran ; arme centree (3 % de la largeur au plus) ; fusil et pistolet, 3e et 1re personne ;
#   - l oeil ne descend pas quand on vise : hauteur de l oeil en visee = hauteur a la hanche (1re personne) a 3 cm pres ;
#   - apres une rafale : tout est revenu en moins de 0,3 s (arme et regard a 0,5 degre au plus, point rouge a 1 pixel au plus) ;
#   - stabilite (essai du createur du 15/11) : en visee au repos le point rouge et la mire ne quittent pas le centre de plus de
#     1 pixel, image par image ; en marche, 3 pixels au plus ;
#   - l oeil ne bouge pas avec les mains : 2 cm au plus en marche, en course, en recharge, en visee en marche.
#   python -I -B Tools/joueur/verdict_visee.py mire
import glob
import io
import os
import re
import sys

DOSSIER = sys.argv[1] if len(sys.argv) > 1 else "mire"
ICI = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
texte = ""
for f in glob.glob(os.path.join(ICI, "Saved", "Claude", "TJ1", DOSSIER, "*.log")):
    texte += io.open(f, encoding="utf-8", errors="replace").read()

cas = {}
for m in re.finditer(r"TJ1 MESURE VISEUR : (.*?) \| vue .*?ecart axe-centre du viseur (-?[\d.]+) cm \| guidon (-?[\d.]+) cm \| canon a (-?[\d.]+) deg du regard \| coup (-?[\d.]+) cm (-?[\d.]+) deg", texte):
    cas.setdefault(m.group(1).strip(), {}).update(ecart=float(m.group(2)), guidon=float(m.group(3)), canon=float(m.group(4)), recul=float(m.group(5)), leve=float(m.group(6)))
for m in re.finditer(r"TJ1 MESURE CADRE : (.*?) \| roulis (-?[\d.]+) deg \| oeil avant (-?[\d.]+) cote (-?[\d.]+) haut (-?[\d.]+) cm \| regard (-?[\d.]+) deg de hauteur \| (.*)", texte):
    c = cas.setdefault(m.group(1).strip(), {})
    c.update(roulis=float(m.group(2)), oeil=(float(m.group(3)), float(m.group(4)), float(m.group(5))), regard=float(m.group(6)))
    reste = m.group(7)
    for cle, motif in (("px", r"centre de la mire a ([\d.]+) px"), ("point", r"point rouge a ([\d.]+) px"), ("milieu", r"milieu de l'arme a (-?[\d.]+) %"), ("boitier", r"\(boitier\) ([\d.]+) %")):
        t = re.search(motif, reste)
        if t:
            c[cle] = float(t.group(1))
# la stabilite image par image : « stable au repos <arme vue> image N » et « stable en marche ... image N »
series = {}
for nom in list(cas):
    m = re.match(r"(stable (?:au repos|en marche) .*?) image \d+$", nom)
    if m:
        c = cas.pop(nom)
        s2 = series.setdefault(m.group(1), {"point": [], "px": []})
        if "point" in c:
            s2["point"].append(c["point"])
        if "px" in c:
            s2["px"].append(c["px"])
    elif nom.startswith("fondu "):
        cas.pop(nom)
yeux = {}
for m in re.finditer(r"OEIL (.*?) : \d+ images ; .*?\(ecart ([\d.]+) / ([\d.]+) / ([\d.]+)\)", texte):
    yeux[m.group(1).strip()] = max(float(m.group(2)), float(m.group(3)), float(m.group(4)))

rouges = 0


def dire(nom, valeur, borne, unite, ok=None):
    global rouges
    bon = (abs(valeur) <= borne) if ok is None else ok
    rouges += 0 if bon else 1
    print("%-5s %-58s %8.2f %-4s (au plus %s)" % ("VERT" if bon else "ROUGE", nom, valeur, unite, borne))


hanche = cas.get("fusil 1re personne a la hanche", {}).get("oeil")
for nom in sorted(cas):
    c = cas[nom]
    if nom.endswith("clic droit tenu") and "canon" in c:
        dire(nom + " : canon / regard", c["canon"], 0.5, "deg")
        dire(nom + " : roulis", c.get("roulis", 99.0), 0.5, "deg")
        dire(nom + " : centre de la mire", c.get("px", 99.0), 2.0, "px")
        dire(nom + " : arme centree", c.get("milieu", 99.0), 3.0, "%")
        if hanche and "oeil" in c and "accroupi" not in nom:
            dire(nom + " : hauteur de l oeil, visee - hanche", c["oeil"][2] - hanche[2], 3.0, "cm")
    if nom.endswith("0.3 s apres la rafale") and "canon" in c:
        avant = cas.get(nom.replace("0.3 s apres la rafale", "clic droit tenu"), {})
        if "point" in c:
            dire(nom + " : point rouge", c["point"], 1.0, "px")
        dire(nom + " : canon / regard", c["canon"], 0.5, "deg")
        dire(nom + " : nez de l arme encore leve", c["leve"], 0.5, "deg")
        if "regard" in c and "regard" in avant:
            dire(nom + " : regard, ecart avec avant la rafale", c["regard"] - avant["regard"], 0.5, "deg")
# cibles du chef (15/11, apres l essai du createur) : au repos en visee le point ne quitte pas le centre de plus de 1 pixel ; en marche, 3 au plus
for nom in sorted(series):
    borne = 1.0 if "au repos" in nom else 3.0
    for cle, titre in (("point", "point rouge (axe du canon)"), ("px", "centre de la mire")):
        v = series[nom][cle]
        if v:
            dire("%s : %s, pire de %d images" % (nom, titre, len(v)), max(v), borne, "px")
for nom in sorted(yeux):
    if "temoin" not in nom:
        dire("oeil " + nom + " : deplacement", yeux[nom], 2.0, "cm")
for nom in sorted(cas):
    c = cas[nom]
    if "en visee en marche" in nom and "px" in c:
        print("NOTE  %-58s %8.2f px   (la mire balance en marche, voulu) ; canon %.2f deg" % (nom + " : centre de la mire", c["px"], c.get("canon", -1.0)))
    if nom.endswith("clic droit tenu") and "boitier" in c:
        print("NOTE  %-58s %8.2f %%    (boitier entier du viseur ; la fenetre se lit sur la capture)" % (nom + " : hauteur du viseur", c["boitier"]))
print("VERDICT : %s (%d cas lus)" % ("TOUT VERT" if rouges == 0 and cas else "%d ROUGE(S)" % rouges, len(cas)))
