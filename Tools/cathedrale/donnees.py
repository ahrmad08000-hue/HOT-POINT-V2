"""TG1F : écrit les données du coup de la cathédrale dans Data/ (relançable : ôte d'abord ses anciennes lignes).
Repère du lieu : voir formes.py ; sol de l'église à 5,4 m. Fiche : TASKS/TG1F-cathedrale.md."""
import csv
import io
import os

R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
S = 5.4
L, T = "CATHEDRALE_1", "CATHEDRALE"
NOTE = "TG1F : Tools/cathedrale/donnees.py"


def table(chemin, lignes, cle, apres=None, colonnes=None):
    """Remplace dans un CSV les lignes dont cle(ligne) est vrai ; garde les fins de ligne et l'ordre du fichier."""
    p = os.path.join(R, "Data", chemin)
    brut = open(p, "rb").read()
    bom, nl = brut.startswith(b"\xef\xbb\xbf"), "\r\n" if b"\r\n" in brut else "\n"
    rangs = brut.decode("utf-8-sig").replace("\r\n", "\n").split("\n")
    while rangs and not rangs[-1]:
        rangs.pop()
    tete = next(csv.reader([rangs[0]]))
    if colonnes:                                            # colonnes nouvelles : nom -> valeur des anciennes lignes
        neuves = {k: v for k, v in colonnes.items() if k not in tete}
        if neuves:
            rangs = [r + "," + ",".join(neuves if i == 0 else neuves.values()) for i, r in enumerate(rangs)]
            tete += list(neuves)
    garde = [rangs[0]] + [r for r in rangs[1:] if not cle(dict(zip(tete, next(csv.reader([r])))))]
    for l in lignes:
        inconnues = set(l) - set(tete)
        assert not inconnues, (chemin, inconnues)
        b = io.StringIO()
        csv.writer(b, lineterminator="").writerow([l.get(k, "") for k in tete])
        garde.append(b.getvalue())
    texte = nl.join(garde) + nl
    open(p, "wb").write((b"\xef\xbb\xbf" if bom else b"") + texte.encode("utf-8"))
    print(f"{chemin} : {len(lignes)} ligne(s)")


OBJECTIFS = "TRONC;TRONC;RESERVE" + ";RELIQUAIRE" * 6
table("TypesLieux.csv", [dict(Name=T, objectifs="", hauteur_m="62.0", fouille_rapide_s=4, fouille_discrete_s=14, restock_s=3600, niveau_requis=0, butin_ecrit_par="grands-coups")], lambda r: r["Name"] == T)
table("Lieux.csv", [dict(Name=L, type=T, carte="L_VilleNeuve", nom_affiche="Cathédrale", x_m=175, y_m=-575, z_m=26.3, lacet_deg=121.5, longueur_m=88, largeur_m=43, objectifs=OBJECTIFS,
                         cameras=5, gardes=0, vigiles=6, alarme=1, alarme_bouton_muette=1, ouvert_de_h=8, ouvert_a_h=19)], lambda r: r["Name"] == L)
table("VilleNeuve/Lieux_VilleNeuve.csv", [dict(Name=L, type=T, carte="L_VilleNeuve", x_m=175.0, y_m=-575.0, z_m=26.3, lacet_deg=121.5, longueur_m=43, largeur_m=88, points_fouille=9,
                                               fouille_rapide_s=4, fouille_discrete_s=14, restock_s=3600, nom_affiche="Cathédrale")], lambda r: r["Name"] == L)
table("Banque.csv", [dict(Name=L, type=T, perceuse_pose_s=4, perceuse_s=180, perceuse_arret_s=2, perceuse_relance_s=4, code_entrer_s=3, temporisation_s=90, bureau_crocheter_s=14, bureau_forcer_s=4,
                          alarme_ouverture_nuit_s=60, ouvert_de_h=8, ouvert_a_h=19, guichets=0, vigiles=6, coffret_s=6, coffret_coupure_s=900, recharge_s=3600, jauge_zone_s=2, camera_portee_m=40,
                          niveau_requis=0, porte_modele="/Game/BankHeistBundlePack/Meshes/SM_VaultDoor", porte_mur="/Game/VilleNeuve/Cathedrale/SM_CAT_MurTresor", porte_ouverture_deg=100,
                          porte_mouvement_s=4, vigiles_nuit=2, vigile_ronde_s=24, postes_police=0, faisceaux=3, faisceau_long_m=5.2, faisceau_tour_s=5, tiroir_nom="le secrétaire du sacristain", code_ou="sacristie", tiroir_modele="/Game/VilleNeuve/Cathedrale/SM_CAT_Secretaire")],
      lambda r: r["Name"] == L, colonnes=dict(vigiles_nuit="0", vigile_ronde_s="0", postes_police="2", faisceaux="0", faisceau_long_m="5", faisceau_tour_s="5", tiroir_nom="", code_ou="", tiroir_modele=""))
B = "/Game/VilleNeuve/Cathedrale/SM_CAT_"
hab = dict(type=T, fx=0, fy=0, dx_m=0, dy_m=0, z_m=0, taille_m=0, nx=1, ny=1, nz=1, pas_x_m=0, pas_y_m=0, pas_z_m=0, collision=1)
table("Banque_Mobilier.csv", [dict(hab, Name=f"{T}_HABIT_{r}", role=f"HABIT_{r}", maillages=B + m, lacet_deg=a, notes=n)
                              for r, m, a, n in (("TRONC", "Tronc", 0, "tronc des dons"), ("RESERVE", "Calices", 90, "calices de la sacristie"), ("RELIQUAIRE", "Reliquaire", 90, "les six reliquaires du trésor"))],
      lambda r: r["type"] == T)
RELIQ = [(x, y, -90 if y > 0 else 90) for y in (6.1, -6.1) for x in (-31.6, -37.2, -39.6)]
REPERES = [("TRONC_1", 20.6, 10.9, S, 180, "tronc des dons, entrée du bas-côté"), ("TRONC_2", 20.6, -10.9, S, 180, "tronc des dons, entrée du bas-côté"),
           ("RESERVE_1", -24.6, 13.45, S, 90, "les calices, dans la sacristie")]
REPERES += [(f"RELIQUAIRE_{i + 1}", x, y, 0, a, "reliquaire du trésor") for i, (x, y, a) in enumerate(RELIQ)]
REPERES += [("PORTE_COFFRES", -28.0, 0, 0, 0, "porte blindée du trésor (+x : le couloir)"), ("ZONE_PRIVEE", -17.5, 0, 0, 0, "les zones sont des boîtes : Volumes_Interieurs.csv"),
            ("BUREAU_DIRECTEUR", -21.9, 19.95, S, 180, "le secrétaire du sacristain : le code du trésor"), ("COFFRET_ELECTRIQUE", -26.05, -6.6, 0, 0, "salle des gardes : caméras et faisceaux"),
            ("PORTE_SERVICE", -28.8, 16.6, S, 0, "porte arrière de la sacristie"),
            ("GARDE_3", -8.0, 0, 0, 180, "salle des gisants, face au couloir (jour et nuit)"), ("GARDE_4", -4.4, 2.6, S, 0, "croisée, face à la nef (jour et nuit)"),
            ("GARDE_5", 24.6, 3.2, S, 0, "narthex, face aux portes"), ("GARDE_6", -21.0, 9.6, S, -90, "déambulatoire, devant la sacristie"), ("GARDE_7", -7.4, -14.6, S, 90, "bras sud, près de l'escalier de la crypte"),
            ("GARDE_8", 24.2, 0, S + 9.5, 180, "tribune de l'orgue, au-dessus de la nef"),
            ("CAMERA_HALL", 21.3, -5.0, S + 7.0, 172, "la nef"), ("CAMERA_COFFRES", -6.0, 5.6, 2.9, -170, "salle des gisants, vers le couloir"), ("CAMERA_3", -18.7, 11.6, S + 4.2, 180, "déambulatoire et porte de la sacristie"),
            ("CAMERA_4", -27.3, -2.3, 2.75, 12, "le couloir des faisceaux"), ("CAMERA_5", -23.0, 13.4, S + 3.6, 135, "la sacristie"),
            ("FAISCEAU_1", -21.7, 0, 0, 0, "faisceau mobile"), ("FAISCEAU_2", -24.3, 0, 0, 0, "faisceau mobile"), ("FAISCEAU_3", -26.6, 0, 0, 0, "faisceau mobile"),
            ("CLIENT_1", 4.0, 0, S, 180, "un visiteur, dans l'allée"), ("CLIENT_2", -8.0, 4.0, S, 180, "un visiteur, à la croisée")]
table("Interieurs/Reperes_Interieurs.csv", [dict(lieu=L, type_lieu=T, nom=n, x_m=f"{x:.3f}", y_m=f"{y:.3f}", z_m=f"{z:.3f}", lacet_deg=f"{a:.1f}", notes=NOTE + " : " + t) for n, x, y, z, a, t in REPERES],
      lambda r: r["lieu"] == L)
BOITES = [("DEDANS_NEF", -4.0, 0, S - 0.1, 52, 26, 21, 1), ("DEDANS_CLOCHERS", 27.0, 0, S - 0.1, 10, 34, 41, 1), ("DEDANS_TRANSEPT", -12.0, 0, S - 0.1, 13, 42, 21, 1), ("DEDANS_ABSIDE", -36.2, 0, S - 0.1, 12.6, 25, 21, 1),
          ("DEDANS_SACRISTIE", -24.4, 17.1, S - 0.1, 11.6, 8.2, 5, 1), ("DEDANS_GISANTS", -11.5, 0, -0.1, 13.6, 40, 5.4, 1), ("DEDANS_COULOIR", -23.2, 0, -0.1, 10, 23.4, 5.4, 1), ("DEDANS_TRESOR", -35.2, 0, -0.1, 14.8, 15.6, 5.4, 1),
          ("DEDANS_PASSAGE", -37.6, 9.6, -0.1, 20, 2.6, 5.4, 1), ("PRIVEE_SACRISTIE", -24.4, 17.4, S - 0.1, 11.6, 7.6, 5, 0), ("PRIVEE_GISANTS", -11.5, 0, -0.1, 13.6, 31, 4.6, 0), ("PRIVEE_COULOIR", -23.2, 0, -0.1, 10, 23.4, 4.6, 0),
          ("COFFRES_TRESOR", -35.2, 0, -0.1, 14.0, 14.4, 4.8, 0)]
table("Interieurs/Volumes_Interieurs.csv", [dict(carte="L_VilleNeuve", lieu=L, type_lieu=T, boite=n, x_m=x, y_m=y, z_m=round(z, 2), longueur_m=a, largeur_m=b, hauteur_m=h, lacet_deg=0, dedans=d) for n, x, y, z, a, b, h, d in BOITES],
      lambda r: r["lieu"] == L)
BUTIN = [("RELIQUAIRE_PIECES", "RELIQUAIRE", "PIECES", "PIECES", 750, 1050, 100, ""), ("RELIQUAIRE_LINGOT", "RELIQUAIRE", "OBJET", "LINGOT", 1, 1, 8, "VALEUR"), ("RELIQUAIRE_BIJOUX_PRESTIGE", "RELIQUAIRE", "OBJET", "BIJOUX_PRESTIGE", 1, 1, 15, "VALEUR"),
         ("RESERVE_PIECES", "RESERVE", "PIECES", "PIECES", 200, 350, 100, ""), ("TRONC_PIECES", "TRONC", "PIECES", "PIECES", 30, 75, 100, "")]
table("Butin.csv", [dict(Name=f"{T}_{n}", lieu=T, objectif=o, categorie=c, objet=q, quantite_min=a, quantite_max=b, chance_pct=p, groupe=g) for n, o, c, q, a, b, p, g in BUTIN], lambda r: r["lieu"] == T)
SER = [dict(Name=f"{T}_TRONC", nom="Tronc des dons", type="CADENAS", niveau=0, durete=1, cles="CLE_PORTE", code=0, porteurs="", cachettes="", methodes_en_plus="FORCER=3", objectif="TRONC"),
       dict(Name=f"{T}_CALICES", nom="Meuble des calices", type="CLE", niveau=0, durete=1.5, cles="CLE_PORTE;PASSE_PARTOUT", code=0, porteurs="VIGILE", cachettes="", methodes_en_plus="", objectif="RESERVE"),
       dict(Name=f"{T}_TRESOR", nom="Porte du trésor", type="MINUTERIE", niveau=0, durete=1, cles="CLE_COFFRE", code=1, porteurs="", cachettes="", methodes_en_plus="", objectif="PORTE_COFFRES"),
       dict(Name=f"{T}_RELIQUAIRE", nom="Reliquaire", type="PETIT_COFFRE", niveau=0, durete=1, cles="CLE_COFFRE", code=0, porteurs="", cachettes="", methodes_en_plus="CROCHETER=14;FORCER=4;PIED_DE_BICHE=4", objectif="RELIQUAIRE")]
table("Acces/Serrures.csv", [dict(s, type_lieu=T) for s in SER], lambda r: r["type_lieu"] == T)
table("Interface/CarteLieux.csv", [dict(Name=T, nom="Cathédrale", rang=1, camp="TOUS", teinte="OR")], lambda r: r["Name"] == T)
table("GrandsCoups.csv", [dict(Name=T, rang=4, description="+9 %")], lambda r: r["Name"] == T)
table("Ambiances_Interieurs.csv", [dict(Name=T, echo="EGLISE", toit="TOIT_BOIS", notes="la cathédrale : l'écho le plus long")], lambda r: r["Name"] == T)
