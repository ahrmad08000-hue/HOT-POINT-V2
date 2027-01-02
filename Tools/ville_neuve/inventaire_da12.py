"""Audit en lecture seule du plan. Les états de production sont séparés du CSV régénéré."""
import csv
from collections import Counter
import json
import math
from pathlib import Path
import sys

ICI = Path(__file__).resolve().parent
sys.path.insert(0,str(ICI))
import plan as P

ROOT = ICI.parents[1]
SORTIE = ROOT / "Saved/Claude/DA12"
SUIVI = ROOT / "TASKS/DA12-suivi.json"
ZONES = {
    "1 Halles": "HALLES SQUARE_4",
    "2 Centre et plage": "CENTRE PLAGE SQUARE_0 SQUARE_1",
    "3 Gare": "GARE FAUBOURG_GARE",
    "4 Vieille ville et colline": "VIEILLE_VILLE COLLINE SQUARE_2 SQUARE_3",
    "5 Faubourg du Port": "FAUBOURG_PORT",
    "6 Port, entrepôts et parc de l'Arc": "PORT PORT_NORD PARC_ARC",
}
ETATS = ("Non commencé", "Audité", "Modélisé", "Importé", "Intégré", "Testé", "Corrigé", "Validé")


def identifier(xy,zones):
    hits = [n for n,poly in zones.items() if P.dans_polygone(xy,poly)]
    secteurs = [s for s,noms in ZONES.items() if set(noms.split()).intersection(hits)]
    if len(secteurs)!=1:
        raise ValueError(f"Vérifier le centre {xy}, polygones {hits}")
    return secteurs[0], "/".join(hits)


def recenser(fichier):
    with fichier.open(encoding="utf-8-sig",newline="") as f:
        lecteur = csv.reader(f)
        taille = len(next(lecteur))
        lignes = [len(r) for r in lecteur if r]
    return {"lignes":len(lignes),"largeur_differente":sum(n!=taille for n in lignes)}


def repetitions(lignes):
    """Candidats voisins à regarder, pas une mesure de ressemblance à l'écran."""
    for a in lignes:
        a["voisins_proches"] = ""
        a["alerte_volume"] = ""
    for i,a in enumerate(lignes):
        x,y=a["x_m"],a["y_m"]
        for b in lignes[:i]:
            if a["secteur"]!=b["secteur"] or a["famille"]!=b["famille"]:
                continue
            if math.hypot(x-b["x_m"],y-b["y_m"])>35:
                continue
            for u,v in ((a,b),(b,a)):
                u["voisins_proches"]=(u["voisins_proches"]+" "+v["id"]).strip()
            if a["niveaux"]!=b["niveaux"] or abs(float(a["hauteur_m"])-float(b["hauteur_m"]))>1:
                continue
            if any(abs(float(a[k])-float(b[k]))>2 for k in ("longueur_m","profondeur_m")):
                continue
            for u,v in ((a,b),(b,a)):
                u["alerte_volume"]=(u["alerte_volume"]+" "+v["id"]).strip()


def inventaire():
    plan = P.Plan()
    erreurs,remarques = plan.controler()
    graphe = json.loads((Path(P.DATA)/"Graphe_VilleNeuve.json").read_text(encoding="utf-8"))
    if erreurs or plan.graphe()!=graphe:
        raise ValueError(f"Vérifier le graphe routier et le plan {erreurs}")
    zones = {q["Name"]:q["poly"] for q in plan.quartiers}
    assert set(zones)==set(" ".join(ZONES.values()).split())
    suivi = json.loads(SUIVI.read_text(encoding="utf-8-sig"))
    lignes = []
    for r in P.lire_csv("Batiments_VilleNeuve.csv"):
        nom = r["Name"]
        x,y = float(r["x_m"]),float(r["y_m"])
        secteur,zone = identifier((x,y),zones)
        if not all(math.isfinite(float(r[c])) and float(r[c])>0 for c in
                   ("longueur_m","profondeur_m","hauteur_m","niveaux")):
            raise ValueError(nom)
        # sol.py découpe par face : la tuile du centre sert à retrouver le lot, jamais à certifier un acteur.
        i,j = [max(0,min(n-1,int((v-m)//P.TUILE_SOL_M))) for v,m,n in zip((x,y),(P.X_MIN,P.Y_MIN),P.TUILES_SOL)]
        lot = {"MODERNE":f"Halles_{i}{j}","MARCHE":"Marche","GARE":"Gare"}.get(r["style"],f"Batiments_{i}{j}")
        asset = "VilleNeuve/Maillages/SM_VN_"+lot
        a = dict(secteur=secteur,zone=zone,id=nom,famille=r["style"],usage=r["usage"],lieu=r["lieu"],
                 x_m=x,y_m=y,hauteur_m=r["hauteur_m"],niveaux=r["niveaux"],longueur_m=r["longueur_m"],
                 profondeur_m=r["profondeur_m"],etat="Audité",
                 perimetre="Données seules",bob="",version_bob="",source="Batiments_VilleNeuve.csv#"+nom,
                 lot_indicatif="/Game/"+asset,fichier_present="oui" if (ROOT/"Content"/(asset+".uasset")).is_file() else "non",
                 asset_verifie="",modele="Non contrôlé",matieres="Non contrôlées",collisions="Non contrôlées",
                 lumiere="Non contrôlée",tests="Centre et dimensions",captures="",defauts="À examiner",
                 validation="Non recueillie",suite="Contrôler en jeu les façades et accès")
        if nom in suivi:
            entree = suivi[nom]
            assert entree.keys()<=a.keys() and entree["famille"]==r["style"]
            assert math.dist((x,y),(entree["x_m"],entree["y_m"]))<.01, "Emprise déplacée "+nom
            a.update(entree)
        assert a["etat"] in ETATS
        if a["etat"]=="Validé":
            assert a["captures"] and a["validation"]!="Non recueillie"
        lignes.append(a)
    ids = {r["id"] for r in lignes}
    assert len(ids)==len(lignes) and set(suivi)<=ids
    repetitions(lignes)
    SORTIE.mkdir(parents=True,exist_ok=True)
    with (SORTIE/"batiments.csv").open("w",encoding="utf-8-sig",newline="") as f:
        csvout=csv.DictWriter(f,fieldnames=lignes[0],delimiter=";")
        csvout.writeheader()
        csvout.writerows(sorted(lignes,key=lambda r:(r["secteur"],r["id"])))
    bilan = {"batiments":len(lignes),"troncons":len(plan.troncons),"km":round(sum(t.longueur for t in plan.troncons)/1000,3),
             "remarques":remarques, "aretes":len(graphe["aretes"]), "noeuds":len(graphe["noeuds"]),
             "lots_absents":sorted({r["lot_indicatif"] for r in lignes if r["fichier_present"]=="non"}),
             "sources_csv":{f.name:recenser(f) for f in sorted(Path(P.DATA).glob("*.csv"))},
             "secteurs":{}}
    for secteur in ZONES:
        s=[r for r in lignes if r["secteur"]==secteur]
        etats=Counter(r["etat"] for r in s)
        bilan["secteurs"][secteur]={"total":len(s),"etats":{e:etats[e] for e in ETATS},
                                    "paires_proches":sum(len(r["alerte_volume"].split()) for r in s)//2,
                                    "familles":Counter(r["famille"] for r in s)}
        print(secteur,len(s),bilan["secteurs"][secteur]["familles"].get("CENTRE_ILOT_FERME",0))
    (SORTIE/"inventaire.json").write_text(json.dumps(bilan,ensure_ascii=False,indent=2),encoding="utf-8")
    print("Lots indicatifs absents",bilan["lots_absents"])


if __name__=="__main__":
    inventaire()
