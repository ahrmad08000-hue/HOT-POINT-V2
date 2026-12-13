# TJ1 : lecture compacte de Saved/Claude/TJ1/lire_sortie.txt (hors Unreal).
#   python analyser.py graphes                 liste des graphes lus
#   python analyser.py flux "<nom du graphe>"  le fil d'execution du graphe, un noeud par ligne (titres), depuis chaque evenement
#   python analyser.py amont "<titre>"         d'ou vient l'execution qui arrive a ce noeud (remonte le fil)
#   python analyser.py noeud "<titre>"         les noeuds de ce titre, avec leurs broches
import io
import os
import re
import sys

RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
t = io.open(os.path.join(RACINE, "Saved", "Claude", "TJ1", "lire_sortie.txt"), encoding="utf-8").read()
graphes = []   # (blueprint, graphe, {nom: (titre, entrees, sorties)})
bp = ""
for bloc in re.split(r"(?m)^(?=#####|===)", t):
    if bloc.startswith("#####"):
        bp = bloc[5:].split(":")[0].strip().split("/")[-1]
        continue
    if not bloc.startswith("==="):
        continue
    tete, _, corps = bloc.partition("\n")
    noeuds = {}
    for n in re.split(r"(?m)^(?=  K2Node)", corps)[1:]:
        l = n.split("\n")
        nom, _, titre = l[0].strip().partition(" = ")
        ins = l[1].strip()[5:] if len(l) > 1 else ""
        outs = l[2].strip()[5:] if len(l) > 2 else ""
        noeuds[nom] = (titre, ins, outs)
    graphes.append((bp, tete[4:].strip(), noeuds))


def liens(texte):
    """« broche->Noeud.broche,Noeud2.broche ; ... » -> [(broche, [(noeud, broche)])]"""
    r = []
    for morceau in texte.split(" ; "):
        if "->" not in morceau:
            continue
        b, _, c = morceau.partition("->")
        r.append((b.strip(), [tuple(x.rsplit(".", 1)) for x in c.split(",") if "." in x]))
    return r


EXEC_IN = ("execute", "exec", "Exec", "Enter", "then")


def flux(nom_graphe):
    for bpn, g, noeuds in graphes:
        if nom_graphe.lower() not in g.lower():
            continue
        print("##", bpn, "|", g, "(%d noeuds)" % len(noeuds))
        cibles = set()
        for nom, (titre, ins, outs) in noeuds.items():
            for b, cs in liens(ins):
                if b in EXEC_IN or b.lower().startswith("exec"):
                    cibles.add(nom)
        departs = [n for n in noeuds if n not in cibles and any(not re.search(r"^(ReturnValue|Output|self)", b) and re.match(r"(then|Completed|LoopBody|True|False|Out|exec)", b, re.I) for b, _ in liens(noeuds[n][2]))]
        vus = set()

        def suivre(nom, niveau):
            if nom in vus or nom not in noeuds:
                print("  " * niveau + "(-> %s deja vu)" % (noeuds[nom][0][:40] if nom in noeuds else nom))
                return
            vus.add(nom)
            titre, ins, outs = noeuds[nom]
            donnees = "; ".join("%s<-%s" % (b, ",".join(noeuds[c[0]][0][:28] if c[0] in noeuds else c[0] for c in cs)) for b, cs in liens(ins) if b not in EXEC_IN)[:170]
            print("  " * niveau + "%s  [%s]" % (titre[:70], donnees))
            suites = [(b, cs) for b, cs in liens(outs) if any(c[1] in EXEC_IN or c[1].lower().startswith("exec") for c in cs)]
            for b, cs in suites:
                for c in cs:
                    if c[1] in EXEC_IN or c[1].lower().startswith("exec"):
                        if len(suites) > 1:
                            print("  " * niveau + " <%s>" % b)
                        suivre(c[0], niveau + (1 if len(suites) > 1 else 0))
        for d in departs:
            suivre(d, 0)
            print()


def amont(titre_cherche):
    for bpn, g, noeuds in graphes:
        for nom, (titre, ins, outs) in noeuds.items():
            if titre_cherche.lower() not in titre.lower():
                continue
            print("##", bpn, "|", g)
            cour = nom
            for _ in range(60):
                titre, ins, outs = noeuds[cour]
                print("   %s  [%s]" % (titre[:70], ins[:200]))
                e = [cs for b, cs in liens(ins) if b in EXEC_IN or b.lower().startswith("exec")]
                if not e or not e[0] or e[0][0][0] not in noeuds:
                    break
                cour = e[0][0][0]


def noeud(titre_cherche):
    for bpn, g, noeuds in graphes:
        for nom, (titre, ins, outs) in noeuds.items():
            if titre_cherche.lower() in titre.lower():
                print("## %s | %s | %s = %s\n   IN : %s\n   OUT: %s" % (bpn, g, nom, titre, ins[:500], outs[:500]))


if __name__ == "__main__":
    if sys.argv[1] == "graphes":
        for bpn, g, noeuds in graphes:
            print(bpn, "|", g, "|", len(noeuds))
    else:
        {"flux": flux, "amont": amont, "noeud": noeud}[sys.argv[1]](sys.argv[2])
