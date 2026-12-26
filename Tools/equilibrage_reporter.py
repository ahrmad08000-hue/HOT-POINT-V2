"""Reporte dans Data/ les prix, le butin des lieux hors cible et la courbe d'XP des tables du plan (lancer depuis la racine)."""
import csv
import io
import sys

sys.stdout.reconfigure(encoding="utf-8")
T = "TASKS/PRODUCTION-AAA/tables/"


def lire(p):
    brut = io.open(p, encoding="utf-8", newline="").read()
    fin = "\r\n" if "\r\n" in brut else "\n"
    return brut, fin, brut.split(fin)


def champs(ligne):
    return next(csv.reader([ligne]))


def ecrire_ligne(valeurs, modele):
    # on garde les guillemets là où la ligne d'origine en avait
    s = io.StringIO()
    csv.writer(s, lineterminator="").writerow(valeurs)
    return s.getvalue()


def reporter(data, plan, colonne, noms=None):
    """Recopie une colonne du plan sur les lignes de Data de même nom ; seules les lignes changées sont réécrites."""
    _, fin, lignes = lire(data)
    h = champs(lignes[0])
    p = {r["Name"]: r for r in csv.DictReader(io.open(plan, encoding="utf-8-sig"))}
    n = 0
    for k in range(1, len(lignes)):
        if not lignes[k]:
            continue
        c = champs(lignes[k])
        if c[0] in p and (noms is None or c[0] in noms) and c[h.index(colonne)] != p[c[0]][colonne]:
            c[h.index(colonne)] = p[c[0]][colonne]
            lignes[k] = ecrire_ligne(c, lignes[k])
            n += 1
    io.open(data, "w", encoding="utf-8", newline="").write(fin.join(lignes))
    print(data, colonne, ":", n, "ligne(s)")


# T101 : les prix de Boutique.csv viennent de Docs/GDD-COMPLET/20-PRIX.md (Tools/economie/appliquer_prix.py)
reporter("Data/Salon.csv", T + "05/Salon.csv", "valeur", {"plafond_base", "plafond_par_niveau", "plafond_max"})
reporter("Data/SacObjets.csv", T + "04/SacObjets.csv", "valeur_min", {"BIJOUX"})
reporter("Data/SacObjets.csv", T + "04/SacObjets.csv", "valeur_max", {"BIJOUX"})
reporter("Data/Progression.csv", T + "06/Progression.csv", "valeur", {"xp_par_niveau"})
reporter("Data/Progression.csv", T + "06/Progression.csv", "description", {"xp_par_niveau"})

# butin : les lignes des lieux hors de leur cible sont remplacées par celles du plan, à la même place
LIEUX = ("MAISON", "ARMURERIE", "PHARMACIE", "TABAC", "BIJOUTERIE")
_, fin, lignes = lire("Data/Butin.csv")
_, _, plan = lire(T + "04/Butin.csv")
assert champs(lignes[0]) == champs(plan[0]), "colonnes différentes"
sortie, faits = [lignes[0]], set()
for l in lignes[1:]:
    if not l:
        continue
    lieu = champs(l)[1]
    if lieu not in LIEUX:
        sortie.append(l)
    elif lieu not in faits:
        faits.add(lieu)
        sortie += [p for p in plan[1:] if p and champs(p)[1] == lieu]
io.open("Data/Butin.csv", "w", encoding="utf-8", newline="").write(fin.join(sortie) + fin)
print("Data/Butin.csv :", len(lignes) - 1, "->", len(sortie) - 1, "lignes ; lieux remplacés :", sorted(faits))
