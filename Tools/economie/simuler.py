"""Simulation de l'économie (fiche TASKS/T102-economie.md) : lit les tables de Data/, joue des milliers de carrières, compare aux objectifs.

    python -I -B Tools/economie/simuler.py [--carrieres 150] [--avant] [--gain 50] [--mesure]

Graine fixe : même résultat à chaque lancement. Les PRIX et les RÈGLES viennent du jeu ; la façon de jouer (PROFILS) est une hypothèse,
à recaler sur de vraies parties (Saved/HotPoint/Resultats).
"""
import argparse, csv, glob, json, os, random, re, statistics as st, subprocess, sys
from concurrent.futures import ProcessPoolExecutor
sys.stdout.reconfigure(encoding="utf-8")
RACINE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..")


def table(nom):
    with open(os.path.join(RACINE, "Data", nom), encoding="utf-8-sig", newline="") as f:
        return list(csv.DictReader(f))


R = {l["Name"]: float(l["valeur"]) for l in table("Economie/Regles.csv")}
P = {l["Name"]: float(l["valeur"]) for l in table("Progression.csv")}
R["gain_pct"] = float(os.environ.get("ECONOMIE_GAIN", R["gain_pct"]))
AVANT = os.environ.get("ECONOMIE_AVANT") == "1"  # les règles d'avant T102 : objets payés plein prix, aucun frais, fusil prêté, police payée en saisies
if AVANT:
    R.update(receleur_pct=100, gros_lot_1=1e9, gros_lot_2=1e9, immatriculation_pct=0, immatriculation_fixe=0, reprise_pct=0, entretien_pct=0, entretien_fixe=0,
             assurance_pct=0, frais_max_pct=100, assurance_fixe=0, franchise_pct=100, abimee_pct=0, fourriere_pct=10, detruite_pct=10, entretien_arme_pct=0, gilet_reparation_pct=0,
             charges_max_pct=0, police_solde_minute=0, police_prime_arrestation=0, police_part_saisie_pct=100, police_retenue_bavure=0)
PL = {l["Name"]: float(l["valeur"]) for l in table("Planque/Reglages.csv")}
SALON = {l["Name"]: float(l["valeur"]) for l in table("Salon.csv")}
BOUTIQUE = [l for l in table("Boutique.csv") if l["pret"] != "0"]
for a in BOUTIQUE:
    a["prix"], a["niveau"], a["valeur"] = float(a["prix"]), int(a["niveau"]), float(a["valeur"] or a["prix"])
LOGEMENTS = [(float(l["fortune_min"]), float(l["prix_propre"]), float(l.get("charges") or 0)) for l in table("Planque/Logements.csv")]
MODULES = {l["Name"]: l["camp"] for l in table("Planque/Modules.csv")}
TRAVAUX = {c: sorted((int(l["niveau_joueur"]), float(l["prix"]), l["monnaie"], l["module"], float(l["valeur"]))
                     for l in table("Planque/Niveaux.csv") if MODULES[l["module"]] == c) for c in ("VOLEUR", "POLICE")}


def voitures(camp):
    return sorted((a["niveau"], a["prix"] * R["prix_voiture_pct"] / 100, a["Name"], a["nom"]) for a in BOUTIQUE
                  if a["categorie"] == "VOITURE" and a["camp"] == camp and a["kit"] != "1")


VOITURES = {c: voitures(c) for c in ("VOLEUR", "POLICE")}
PERMANENT = sorted((a["niveau"], a["prix"]) for a in BOUTIQUE if a["camp"] == "POLICE" and a["categorie"] in ("ARME", "GILET", "MELEE", "NON_LETAL")
                   and a["prix"] > 0)
ARMES = sorted((a["niveau"], a["prix"]) for a in BOUTIQUE if a["categorie"] == "ARME" and a["camp"] == "VOLEUR" and a["prix"] > 0)
GILETS = sorted((a["niveau"], a["prix"]) for a in BOUTIQUE if a["categorie"] == "GILET" and a["camp"] == "VOLEUR" and a["prix"] > 0)

# Hypothèses de jeu. butin = ce qu'il a sur lui par bande de niveau (TASKS/PRODUCTION-AAA/tables/05/EconomieCibles.csv, équipe de 2,5) ;
# sortie = chance de sortir libre ; risque voiture = cassée, saisie, abîmée. Vraies parties du créateur (5, du 24 au 27/12) : 2 sorties, 202 $ de moyenne.
BUTIN = [(5, 380), (11, 740), (19, 1320), (99, 2080)]
PROFILS = {
    "faible": dict(butin=0.65, sortie=0.40, minutes=26, actes=150, voiture=(0.15, 0.12, 0.25), assure=True, arrestations=0.20, saisie=700, bavures=0.4),
    "moyen": dict(butin=1.00, sortie=0.55, minutes=32, actes=350, voiture=(0.10, 0.08, 0.25), assure=True, arrestations=0.50, saisie=900, bavures=0.2),
    "fort": dict(butin=1.45, sortie=0.72, minutes=38, actes=650, voiture=(0.06, 0.05, 0.20), assure=False, arrestations=1.00, saisie=1200, bavures=0.05),
}
PART_OBJETS = 0.25   # part du butin en objets à revendre (Butin.csv : banque, bijouterie, cathédrale)
COMMISSION = 0.08    # commission du réseau moins bonus du dernier convoi, en moyenne (Partie/Extraction.csv)
MAX_PARTIES = 900


def niveau(xp):
    n, reste = 1, xp
    while n < P["niveau_max"] and reste >= P["xp_base"] + P["xp_par_niveau"] * (n - 1):
        reste -= P["xp_base"] + P["xp_par_niveau"] * (n - 1)
        n += 1
    return n


def gros_lot(d):
    a, b = R["gros_lot_1"], R["gros_lot_2"]
    return min(d, a) + max(0, min(d, b) - a) * R["gros_lot_1_pct"] / 100 + max(0, d - b) * R["gros_lot_2_pct"] / 100


def facture_voiture(prix):
    return prix * (1 + R["immatriculation_pct"] / 100) + R["immatriculation_fixe"]


def carriere(args):
    camp, profil, vie, reprise, graine = args
    h, q = random.Random(graine), PROFILS[profil]
    xp, sale, propre, rang = 0.0, 0.0, SALON["argent_propre_depart"], 0
    achats, gains, depenses, blanchi, recel, travaux, logement, perm, serie, pire = {}, {}, {}, 0.0, 0.0, 0, 0, 0, 0, 0
    etat = None  # voiture : None ou prix de la réparation
    sans_kit = 0
    for partie in range(1, MAX_PARTIES + 1):
        n = niveau(xp)
        police, debutant = camp == "POLICE", n <= R["debutant_niveau"]
        bande = 0 if n <= 5 else 1 if n <= 11 else 2 if n <= 19 else 3
        prix_v = VOITURES[camp][rang - 1][1] if rang else 0.0
        frais = 0.0
        kit = arme = 0.0
        # se préparer : jamais plus d'un quart de ce qu'il a, ni du plafond du niveau
        if not police:
            plafond = min(SALON["plafond_max"], SALON["plafond_base"] + SALON["plafond_par_niveau"] * (n - 1))
            espoir = BUTIN[bande][1] * q["butin"] * q["sortie"] / 0.55  # il dépense selon ce qu'il ramène vraiment
            for niv, p in [] if AVANT else ARMES:
                if niv <= n and p <= min(sale, plafond * 0.6, max(espoir * 0.25, 180)):
                    arme = p
            sale -= arme
            gilet = 0.0
            for niv, p in GILETS:
                if niv <= n and p <= min(propre * 0.3, plafond - arme, max(espoir * 0.12, 80)):
                    gilet = p
            propre -= gilet
            soins = min(propre * 0.2, espoir * 0.06)
            propre -= soins
            kit = arme + gilet
            frais += soins
            if kit == 0 and n > 3 and not AVANT:
                sans_kit += 1
                serie += 1
                pire = max(pire, serie)
            else:
                serie = 0
        # la voiture : réparée d'abord, sinon celle de départ
        sort = rang > 0
        if etat:
            if propre >= etat:
                propre -= etat
                frais += etat
                etat = None
            else:
                sort = False
        # la partie
        if police:
            arrestations = 0
            while h.random() < q["arrestations"] / (1 + q["arrestations"]):
                arrestations += 1
            minutes = min(45, max(10, h.gauss(q["minutes"] + 8, 6)))
            saisi = sum(max(0, h.gauss(q["saisie"], q["saisie"] * 0.5)) for _ in range(arrestations))
            brut = minutes * R["police_solde_minute"] + arrestations * R["police_prime_arrestation"] + saisi * R["police_part_saisie_pct"] / 100
            brut *= R["gain_pct"] / 100
            retenue = R["police_retenue_bavure"] * (h.random() < q["bavures"])
            if sort and not debutant:
                retenue += prix_v * R["entretien_pct"] / 100 + R["entretien_fixe"]
                for part, cout in zip(q["voiture"], ("detruite_pct", "fourriere_pct", "abimee_pct")):
                    if h.random() < part:
                        retenue += prix_v * R[cout] / 100
                        break
            retenue = min(retenue, brut * R["police_retenue_max_pct"] / 100)
            propre += brut - retenue
            frais += retenue
            net_xp = arrestations * 500 + saisi * 0.5 + minutes * 10 + q["actes"] * 2
        else:
            pris = BUTIN[bande][1] * q["butin"] * h.lognormvariate(-0.18, 0.6)
            sortie = min(0.92, q["sortie"] + 0.03 * (arme > 0) + 0.03 * (kit > arme) + 0.004 * rang)
            libre = h.random() < sortie
            brut = 0.0
            if libre:
                d = pris * (1 - COMMISSION)
                objets = d * PART_OBJETS
                brut = gros_lot(d - objets + objets * min(100, R["receleur_pct"] + recel) / 100) * R["gain_pct"] / 100
                sale += brut + arme * (1 - R["entretien_arme_pct"] / 100)  # l'arme revient : revendue ou gardée, même valeur d'usage
                propre += kit - arme - (kit - arme) * R["gilet_reparation_pct"] / 100
                frais += arme * R["entretien_arme_pct"] / 100 + (kit - arme) * R["gilet_reparation_pct"] / 100
            else:
                frais += kit
            if sort and not debutant:
                f = prix_v * R["entretien_pct"] / 100 + R["entretien_fixe"]
                if q["assure"]:
                    f += prix_v * R["assurance_pct"] / 100 + R["assurance_fixe"]
                f = min(f, brut * R["frais_max_pct"] / 100)
                frais += f
                sale -= f  # tout est retiré du gain de la partie, jamais de ses économies
                for part, cout in zip(q["voiture"], ("detruite_pct", "fourriere_pct", "abimee_pct")):
                    if h.random() < part:
                        etat = prix_v * R[cout] / 100 * (R["franchise_pct"] / 100 if q["assure"] else 1)
                        break
            if not debutant and brut > 0:
                c = min(LOGEMENTS[logement][2], brut * R["charges_max_pct"] / 100)
                sale -= c
                frais += c
            net_xp = (pris * 0.5 + 300) * libre + q["minutes"] * 10 + q["actes"]
        xp += net_xp
        g = gains.setdefault(bande, [0, 0.0, 0.0, 0])
        g[0] += 1
        g[1] += brut
        g[2] += frais
        # au salon : garder une arme d'avance en sale, blanchir le reste
        if not police:
            garde = 1.2 * max([p for niv, p in ARMES if niv <= n and p <= BUTIN[bande][1] * q["butin"] * q["sortie"] / 0.55 * 0.25], default=0)
            if vie:
                garde += next((p * 1.2 for i, (niv, p, m, *_r) in enumerate(TRAVAUX[camp][travaux:]) if m == "SALE" and i == 0 and niv <= n and (rang == 9 or p < VOITURES[camp][rang][1])), 0)
            if sale > garde:
                perte = max(PL["blanchir_min_pct"], PL["blanchir_pct"] - blanchi)
                propre += (sale - garde) * (1 - perte / 100)
                sale = garde
        # la vie complète : une fois sur deux, l'argent va à la planque, au logement ou au matériel de police avant la voiture
        if vie:
            if travaux < len(TRAVAUX[camp]):
                niv, p, m, mod, val = TRAVAUX[camp][travaux]
                if niv <= n and (sale if m == "SALE" else propre) >= p * 1.1 and p < (VOITURES[camp][rang][1] if rang < 9 else 1e9):
                    if m == "SALE": sale -= p
                    else: propre -= p
                    travaux += 1
                    if mod == "BLANCHIMENT": blanchi = val
                    if mod == "RECELEUR": recel = val
            if police and perm < len(PERMANENT) and PERMANENT[perm][0] <= n and propre >= PERMANENT[perm][1] * 1.2 and PERMANENT[perm][1] < (VOITURES[camp][rang][1] if rang < 9 else 1e9):
                propre -= PERMANENT[perm][1]
                perm += 1
            if not police and logement + 1 < len(LOGEMENTS) and propre >= LOGEMENTS[logement + 1][1] * 1.2 and LOGEMENTS[logement + 1][1] < (VOITURES[camp][rang][1] if rang < 9 else 1e9):
                logement += 1
                propre -= LOGEMENTS[logement][1]
        if rang < 9:
            niv, p, nom, _ = VOITURES[camp][rang]
            rendu = prix_v * R["reprise_pct"] / 100 if reprise and rang and not etat else 0
            reserve = [40, 120, 250, 400][bande] if not police else 0
            if niv <= n and propre + rendu >= facture_voiture(p) + reserve:
                propre += rendu - facture_voiture(p)
                rang += 1
                etat = None
                achats[nom] = partie
        if n >= 12 and "niv12" not in achats: achats["niv12"] = partie
        if n >= 30 and "niv30" not in achats: achats["niv30"] = partie
        fini = rang == 9 and "niv30" in achats
        if fini and (not vie or (travaux == len(TRAVAUX[camp]) and (police and perm == len(PERMANENT) or not police and logement + 1 == len(LOGEMENTS)))):
            achats["tout"] = partie
            break
    return achats, gains, pire, sans_kit / partie


# Objectifs (fiche T102 §4) : parties jouées avant chaque voiture, joueur moyen qui revend l'ancienne pour acheter la suivante
CIBLE = [5, 14, 24, 40, 58, 82, 112, 162, 235]
MARGE = 0.20
HEURES = 50 / 60


def mesurer():
    """Ce que rapportent les vraies parties : à comparer à BUTIN, sortie et saisie de PROFILS."""
    par = {}
    for nom in sorted(glob.glob(os.path.join(RACINE, "Saved", "HotPoint", "Resultats", "*.json"))):
        with open(nom, encoding="utf-8") as f:
            r = json.load(f)
        for j in r["joueurs"]:
            if r["heure_fin_s"] >= 120 and not re.fullmatch(r"(Voleur|Policier|Client|Joueur)[0-9]*", j["nom"]):
                par.setdefault((j["camp"], j["niveau_avant"]), []).append((j["dollars"], j["extractions"] > 0, j["arrestations"], os.path.basename(nom)))
    for (camp, niv), l in sorted(par.items()):
        print(f"{camp}, niveau {niv} : {len(l)} partie(s), {st.mean(x[0] for x in l):.0f} $ en moyenne, sorti avec du butin {100 * st.mean(x[1] for x in l):.0f} %, {st.mean(x[2] for x in l):.1f} arrestation(s) ; dernière : {l[-1][3]}")
    print("Attention : les essais automatiques au nom de ce PC y sont aussi ; regarder les dates.")
    return 0


def mediane(resultats, cle):
    v = sorted(r[0].get(cle, MAX_PARTIES + 1) for r in resultats)
    return v[len(v) // 2]


def main():
    a = argparse.ArgumentParser()
    a.add_argument("--carrieres", type=int, default=150)
    a.add_argument("--sortie", default="Saved/Claude/T102/simulation.json")
    a.add_argument("--processus", type=int, default=6)
    a.add_argument("--avant", action="store_true", help="les règles d'avant T102, avec les prix actuels")
    a.add_argument("--gain", type=float, help="essai de sensibilité : tous les gains à ce pourcentage")
    a.add_argument("--mesure", action="store_true", help="ne simule rien : les gains des vraies parties enregistrées")
    o = a.parse_args()
    if o.mesure:
        return mesurer()
    if o.gain and "ECONOMIE_GAIN" not in os.environ:
        os.environ["ECONOMIE_GAIN"] = str(o.gain)
        return subprocess.call([sys.executable, "-I", "-B", os.path.abspath(__file__), "--gain", str(o.gain), "--carrieres", str(o.carrieres), "--sortie", o.sortie.replace(".json", f"_gain{o.gain:.0f}.json")])
    if o.avant and not AVANT:
        os.environ["ECONOMIE_AVANT"] = "1"
        return subprocess.call([sys.executable, "-I", "-B", os.path.abspath(__file__), "--avant", "--carrieres", str(o.carrieres), "--sortie", o.sortie.replace(".json", "_avant.json")])
    cas = [(c, p, vie, rep) for c in ("VOLEUR", "POLICE") for p in PROFILS for vie, rep in ((0, 0), (0, 1), (1, 1))]
    taches = [(*k, 1511 + i) for k in cas for i in range(o.carrieres)]
    with ProcessPoolExecutor(o.processus) as ex:
        tout = list(ex.map(carriere, taches, chunksize=25))
    res = {k: tout[i * o.carrieres:(i + 1) * o.carrieres] for i, k in enumerate(cas)}
    parties = sum(sum(g[0] for g in r[1].values()) for r in tout)
    print(f"{len(tout)} carrières, {parties} parties simulées\n")
    sortie, echecs = {}, []
    for camp in ("VOLEUR", "POLICE"):
        print(f"== {camp} : parties avant l'achat (joueur du milieu)")
        print(f"{'voiture':22}{'niv':>4}{'prix':>8} | {'objectif':>8} | " + " | ".join(f"{p:>8}" for p in PROFILS) + " | moyen, garde tout | moyen, vie complète")
        for i, (niv, p, nom, affiche) in enumerate(VOITURES[camp]):
            v = {q: mediane(res[(camp, q, 0, 1)], nom) for q in PROFILS}
            rep, vie = mediane(res[(camp, "moyen", 0, 0)], nom), mediane(res[(camp, "moyen", 1, 1)], nom)
            print(f"{affiche:22}{niv:>4}{p:>8.0f} | {CIBLE[i]:>8} | " + " | ".join(f"{v[q]:>8}" for q in PROFILS) + f" | {rep:>17} | {vie:>8}")
            sortie[nom] = dict(objectif=CIBLE[i], garde_tout=rep, vie=vie, **v)
            if abs(v["moyen"] - CIBLE[i]) > max(5, CIBLE[i] * MARGE): echecs.append(f"{affiche} : {v['moyen']} parties pour {CIBLE[i]} visées")
        for cle in ("niv12", "niv30"):
            print(f"{cle:22} " + " | ".join(f"{q} {mediane(res[(camp, q, 0, 1)], cle)}" for q in PROFILS))
        print("vie complète finie : " + " | ".join(f"{q} {mediane(res[(camp, q, 1, 1)], 'tout')}" for q in PROFILS))
        for q in PROFILS:
            r = res[(camp, q, 0, 1)]
            ligne = []
            for b in range(4):
                nb = sum(x[1].get(b, [0])[0] for x in r) or 1
                ligne.append(f"{sum(x[1].get(b, [0, 0])[1] for x in r) / nb:.0f}/{sum(x[1].get(b, [0, 0, 0])[2] for x in r) / nb:.0f}")
                sortie[f"{camp}_{q}_bande{b}"] = ligne[-1]
            serie = sorted(x[2] for x in r)
            print(f"  {q:7} gagné/dépensé par partie, bandes 1-5, 6-11, 12-19, 20-30 : " + "  ".join(ligne) + f" ; pire série sans équipement {serie[len(serie) // 2]} (95 % : {serie[int(len(serie) * .95)]}), {100 * st.mean(x[3] for x in r):.0f} % des parties")
        der = VOITURES[camp][-1][2]
        m, f, w = (sortie[der][q] for q in ("moyen", "fort", "faible"))
        if not 0.35 <= f / m <= 0.70: echecs.append(f"{camp} : le fort finit en {f / m:.0%} du moyen (35 à 70 % voulus)")
        if not 1.3 <= w / m <= 3.5: echecs.append(f"{camp} : le faible finit en {w / m:.1f} fois le moyen (1,3 à 3,5 voulus)")
        print()
    # une bonne équipe qui vide la ville, et un joueur seul qui sort tout
    for nom, d in (("équipe de 4 : banque, bijouterie, cathédrale", 10200 / 4), ("le même butin, une seule personne", 10200)):
        print(f"{nom} : {d:.0f} $ sortis -> {gros_lot(d):.0f} $ payés -> {gros_lot(d) * 0.7:.0f} $ propres")
    for nom, q in PROFILS.items():
        attendu = sum(p * R[c] for p, c in zip(q["voiture"], ("detruite_pct", "fourriere_pct", "abimee_pct")))
        print(f"{nom}, voiture à 10 000 $, par partie : sans assurance {attendu * 100:.0f} $ en moyenne, avec {(R['assurance_pct'] * 100 + R['assurance_fixe']) * q['sortie'] + attendu * R['franchise_pct']:.0f} $")
    print("\n" + ("OBJECTIFS TENUS" if not echecs else "HORS OBJECTIF :\n  " + "\n  ".join(echecs)))
    os.makedirs(os.path.dirname(os.path.join(RACINE, o.sortie)), exist_ok=True)
    with open(os.path.join(RACINE, o.sortie), "w", encoding="utf-8") as f:
        json.dump(dict(parties=parties, resultats=sortie, echecs=echecs), f, ensure_ascii=False, indent=1)
    return 1 if echecs else 0


if __name__ == "__main__":
    sys.exit(main())
