"""S9, 13/11 soir (ordre du chef après le plan d'une page) : brouillon des données de la ville à 1,5 km² (ville des 8 images),
SANS toucher Data/VilleNeuve (la carte en service) : copie dans ./donnees, puis contour, colline, quartiers, routes et lieux du
plan neuf (Saved/Claude/S9/plan_1311/plan_neuf.png). Repère de la carte : x nord, y est, en mètres."""
import csv
import io
import os
import shutil

ICI = os.path.dirname(os.path.abspath(__file__))
D = os.path.join(ICI, "donnees")
SOURCE = r"D:\Hot Point\HotPoint\Data\VilleNeuve"


def lire(nom):
    with open(os.path.join(D, nom), encoding="utf-8", newline="") as f:
        brut = f.read()
    return list(csv.reader(io.StringIO(brut)))


def ecrire(nom, lignes):
    out = io.StringIO()
    csv.writer(out, lineterminator="\n").writerows(lignes)
    with open(os.path.join(D, nom), "w", encoding="utf-8", newline="") as f:
        f.write(out.getvalue())


def pts(liste):
    return "|".join(f"{x:g}:{y:g}" for x, y in liste)


# 13/11 soir : la pointe nord de l'île est gardée telle qu'aujourd'hui (quais et pont de la pointe : tracé déjà contrôlé, 8 ponts) ;
# la surface est reprise sur la bande de mer (30 à 40 m au-delà de la côte, hors marina et jetée)
# et sur le bout est du port (100 m : la boucle du port passe de y = 1 040 à 930)
CONTOUR = [(80, -600), (115, -330), (195, -200), (275, -70), (290, 120), (305, 300), (230, 435), (150, 530), (125, 700), (105, 820),
           (20, 930), (-220, 975), (-500, 980), (-830, 985), (-830, 700), (-795, 450), (-790, 250), (-800, 120), (-905, -30), (-905, -100),
           (-800, -360), (-600, -600), (-470, -700), (-120, -705), (30, -670)]
VIEILLE = [(-182, -624), (-108, -400), (-140, -205), (-75, -200), (28, -160), (105, -80), (170, -45), (205, -30), (165, -120),
           (95, -240), (70, -300), (25, -400), (-10, -540), (-60, -640), (-130, -660)]
COLLINE = [(95, -300), (110, -240), (175, -110), (240, -90), (200, -200), (120, -330), (85, -600), (30, -670), (-60, -690),
           (-60, -655), (0, -540), (40, -400)]
FAUB_GARE = [(-295, 262), (-224, 290), (-75, 293), (23, 252), (99, 176), (200, 175), (215, 230), (160, 330), (105, 375), (-60, 375),
             (-60, 675), (-295, 675)]
GARE = [(-60, 375), (105, 375), (100, 675), (-60, 675)]
FAUB_PORT = [(-325, 250), (-410, 160), (-509, 120), (-650, 130), (-665, 660), (-430, 680), (-340, 680)]
PARC_ARC = [(-290, 740), (-60, 725), (90, 720), (95, 800), (20, 900), (-150, 925), (-260, 925), (-280, 850)]
PORT = [(-675, 700), (-690, 835), (-680, 880), (-790, 890), (-765, 740)]
PORT_NORD = [(-660, 695), (-668, 835), (-660, 900), (-540, 915), (-300, 915), (-388, 695)]


def main():
    os.makedirs(D, exist_ok=True)
    for n in os.listdir(SOURCE):
        if n.endswith((".csv", ".json")):
            shutil.copy2(os.path.join(SOURCE, n), os.path.join(D, n))

    # ---- relief : la colline de la basilique au nord-ouest ; la colline de la cité disparaît ----
    rel = lire("Relief.csv")
    t = rel[0]
    i_nom, i_cen, i_ray, i_h, i_pol = t.index("Name"), t.index("centre"), t.index("rayon_m"), t.index("hauteur_m"), t.index("polygone")
    neuf = [t]
    for r in rel[1:]:
        if r[i_nom] == "COLLINE_CITE":
            continue
        if r[i_nom] == "CONTOUR":
            r[i_pol] = pts(CONTOUR)
        if r[i_nom] == "MER":                               # ses sommets du large sont sur le bord du sol (decor.Relief) : y de -770 à 1 050
            r[i_pol] = "-970:-770|-970:1050|-843.3:1050|-838:900|-815:700|-800:550|-755:350|-770:150|-728:80|-728:-40|-735:-100|-703.7:-257.9|-656.8:-412.3|-565:-555|-476.1:-693.3|-442.8:-770"
        neuf.append(r)
    col = [""] * len(t)
    col[i_nom], col[t.index("type")], col[i_cen], col[i_ray], col[i_h] = "COLLINE_BASILIQUE", "COLLINE", "175:-575", "330", "26"
    neuf.insert(2, col)
    ecrire("Relief.csv", neuf)

    # ---- quartiers ----
    q = lire("Quartiers.csv")
    t = q[0]
    garder = {r[0]: r for r in q[1:]}

    def quartier(nom, type_, titre, poly, hmin, hmax, graine, motif, pas="", angle="", ecart="", centre="", ruelles=""):
        return [nom, type_, titre, pts(poly), str(hmin), str(hmax), str(graine), motif, str(pas), str(angle), str(ecart), centre,
                ruelles]
    ile = list(garder["AFFAIRES"])
    ile[0], ile[1], ile[2], ile[4], ile[5] = "HALLES", "CENTRE", "Île des Halles", "10.7", "17"
    ile[t.index("pas_m")] = "95"                             # îlots plus grands : la halle (60 x 35 m) y trouve sa place
    lignes = [t, garder["CENTRE"],
              quartier("VIEILLE_VILLE", "CENTRE", "Vieille ville", VIEILLE, 10.7, 13.8, 40, "COURBES", 55, 20, "", "175:-575"),
              quartier("COLLINE", "PARC", "Colline de la Cathédrale", COLLINE, 0, 0, 41, "AUCUN"),
              ile,
              quartier("FAUBOURG_GARE", "CENTRE", "Faubourg de la Gare", FAUB_GARE, 13.8, 20, 42, "GRILLE", 62, 0),
              quartier("GARE", "PARC", "Gare", GARE, 0, 0, 43, "AUCUN"),
              quartier("FAUBOURG_PORT", "RESIDENTIEL", "Faubourg du Port", FAUB_PORT, 9, 17.7, 44, "GRILLE", 95, 0),
              garder["PORT"][:3] + [pts(PORT)] + garder["PORT"][4:], garder["PORT_NORD"][:3] + [pts(PORT_NORD)] + garder["PORT_NORD"][4:],
              garder["PLAGE"],
              quartier("PARC_ARC", "PARC", "Parc de l'Arc", PARC_ARC, 0, 0, 45, "AUCUN")]
    ecrire("Quartiers.csv", lignes)

    # ---- routes ----
    r = lire("Routes.csv")
    t = r[0]
    idx = {n: k for k, n in enumerate(t)}

    def route(nom, type_, forme="LIGNE", points=None, notes="", **k):
        l = [""] * len(t)
        l[idx["Name"]], l[idx["type"]], l[idx["forme"]], l[idx["notes"]] = nom, type_, forme, notes
        if points:
            l[idx["points"]] = pts(points)
        for c, v in k.items():
            l[idx[c]] = str(v)
        return l
    retirer = {"AV_CITE", "AV_COMMERCES_EST_2", "RP_COMMERCES", "AV_COMMERCES_EST", "BLVD_RESIDENCES"}
    sortie = [t]
    for l in r[1:]:
        n = l[0]
        if n in retirer:
            continue
        if n == "AV_RESIDENCES":
            l[idx["points"]] = "-449:-580|-386.6:-660|-175:-640"
            l[idx["notes"]] = "ceinture : du bord de mer au pied de la colline (13/11 soir : la suite au nord sort de la carte)"
        if n == "AV_PORT_NORD":
            l[idx["points"]] = "-338:735|-280:930"
        if n == "AV_EST":
            l[idx["type"]] = "ROUTE"
            l[idx["points"]] = "-530:930|-280:930|-100:920|0:875|65:790|75:705"
            l[idx["notes"]] = "route de campagne : du port à la gare, au bord des vignes (13/11 soir)"
        if n == "BLVD_PORT":
            l[idx["points"]] = "-660:122|-675:400|-679:680|-680:780"
        if n == "BLVD_PORT_VIRAGE":                         # boucle du port : rayon 150 m, centre (-530 ; 780)
            l[idx["centre"]], l[idx["demi_ns_m"]], l[idx["demi_eo_m"]] = "-530:780", "150", "150"
            l[idx["type"]] = "AVENUE"                       # rayon de 150 m : avenue (110 m au moins), plus boulevard (200 m)
        if n == "QUAI_PORT":
            l[idx["points"]] = "-679:680|-780:740|-795:900|-700:935|-640:905"
        sortie.append(l)
    sortie += [
        route("ROUTE_COLLINE", "LACET", points=[(-175, -640), (-80, -645), (10, -605), (50, -520), (65, -400), (100, -250),
                                                (175, -120), (225.9, -7.6)], notes="montée de la basilique : du pied de la colline à la pointe nord"),
        route("AV_ARC", "AVENUE", points=[(-310, 242.5), (-310, 660)], notes="grande avenue de l'Arc : tram, platanes"),
        route("PLACE_ARC", "GIRATOIRE", "ELLIPSE", centre="-310:700", demi_ns_m=40, demi_eo_m=40, notes="place de l'Arc"),
        route("BLVD_ARC_PORT", "BOULEVARD", points=[(-679, 680), (-350, 700)], notes="du bord de mer à la place de l'Arc"),
        route("BLVD_GARE", "AVENUE", points=[(-270, 700), (-60, 703), (75, 705)], notes="boulevard de la gare : place de l'Arc -> gare"),
        route("BLVD_NORD", "AVENUE", points=[(238, 200), (243.8, 299.8), (195, 385), (130, 465), (90, 580), (75, 705)], notes="le long du bord nord, derrière la gare"),
    ]
    ecrire("Routes.csv", sortie)

    # ---- lieux ----
    lp = lire("LieuxPlan.csv")
    t = lp[0]
    ic, iq = t.index("cible"), t.index("quartier")
    deplacer = {"MAISON_1": ("-40:-430", "VIEILLE_VILLE"), "MAISON_2": ("-80:-520", "VIEILLE_VILLE"),
                "ARMURERIE_1": (None, "FAUBOURG_GARE"), "SUPERETTE_1": (None, "FAUBOURG_PORT"), "SUPERETTE_2": (None, "VIEILLE_VILLE"),
                "SUPERETTE_3": ("-150:560", "FAUBOURG_GARE"), "MAISON_4": ("30:800", "PARC_ARC"), "VILLA_1": ("60:-230", "VIEILLE_VILLE"),
                "BANQUE_INTERNATIONALE_1": ("-335:500", "FAUBOURG_PORT"), 
                "COMMISSARIAT_1": (None, "FAUBOURG_GARE"), "PLANQUE_4": ("-560:560", "FAUBOURG_PORT"),
                "EXTRACTION_NORD": ("10:870", "PARC_ARC"), "BAR_2": ("-110:450", "FAUBOURG_GARE"),
                "PHARMACIE_2": ("-120:600", "FAUBOURG_GARE"), "BOULANGERIE_3": (None, "VIEILLE_VILLE"),
                "BOULANGERIE_5": ("-520:420", "FAUBOURG_PORT"), 
                "TOUR_BUREAUX_2": (None, "FAUBOURG_PORT"), "PARKING_2": (None, "FAUBOURG_PORT"), "ENTREPOT_2": ("-735:880", "PORT"), "MUSEE_1": ("-180:745", "PARC_ARC")}
    retirer = {"TOUR_BUREAUX_3", "TOUR_BUREAUX_4", "HYPERMARCHE_1", "HYPERMARCHE_2"}
    sortie = [t]
    for l in lp[1:]:
        if l[0] in retirer:
            continue
        if l[0] in deplacer:
            c, qq = deplacer[l[0]]
            if c:
                l[ic] = c
            l[iq] = qq
        sortie.append(l)
    # S13 (19 h 50, fiche TBE) : hypermarchés retirés ; le marché couvert et la gare deviennent des lieux ; 1 supérette de plus
    # (au centre, le plus grand quartier sans supérette)
    sortie += [["MARCHE_1", "MARCHE", "-150:45", "3", "60", "35", "HALLES", "4", "2", "8", "600", "Marché couvert des Halles"],
               ["GARE_1", "GARE", "10:520", "3", "120", "45", "GARE", "3", "2", "8", "600", "Gare centrale"],
               ["SUPERETTE_4", "SUPERETTE", "-470:-230", "1", "12", "8", "CENTRE", "3", "2", "6", "600", "Supérette du Centre"]]
    ecrire("LieuxPlan.csv", sortie)
    print("brouillon écrit dans", D)


if __name__ == "__main__":
    main()
