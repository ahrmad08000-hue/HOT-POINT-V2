"""La maquette de la ville neuve, construite d'un coup dans Blender (fiche TASKS/TM3-ville-neuve.md, TM3d).

  blender.exe -b --factory-startup --python Tools/ville_neuve/blender/maquette.py -- [--fbx] [--glb]

Étapes : le sol (sol.py), les ouvrages (ouvrages.py), les bâtiments (batiments.py), la végétation (vegetation.py), le mobilier
(mobilier.py), le décor autour de la carte (decor.py).
Écrit Saved/Claude/TM3/blender/maquette.blend et maquette.json (bilan) ; --fbx : un FBX par objet dans fbx/ (pour Unreal) ;
--glb : maquette.glb compressée (aperçu Three.js).
"""
import json
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import commun as C  # noqa: E402

import plan as P  # noqa: E402
import sol as S  # noqa: E402
import ouvrages as O  # noqa: E402

# couches : nom -> (lisse, collision dans Unreal)
COUCHES = {"VN_Sol": (True, True), "VN_Tablier": (False, True), "VN_Eau": (False, False), "VN_Ouvrages": (False, True),
           "VN_Marquages": (False, False), "VN_Eclairage": (False, False)}


def objets(morceaux, coll):
    sortie = []
    for nom, morceau in morceaux.items():
        lisse = COUCHES.get(nom, (False, True))[0]
        for (i, j), t in sorted(morceau.tuiles.items()):
            if not t["faces"]:
                continue
            noms = sorted(set(t["mats"]))
            rang = {n: k for k, n in enumerate(noms)}
            textures = any(n in C.TEXTUREES for n in noms) or nom == "VN_Eau"     # l'eau : turquoise près du bord
            ob = C.maillage(f"{nom}_{i}{j}", t["liste"], t["faces"], [rang[m] for m in t["mats"]], noms, coll, lisse=lisse,
                            uv=t["uv"], couleurs=t["couleurs"] if textures and nom != "VN_Eau" else None,
                            couleurs_sommets=S.EP.couleurs_tuile(t) if nom == "VN_Eau" else None)
            sortie.append(ob)
    return sortie


def main():
    args = C.arguments()
    debut = time.time()
    C.scene_vide()
    plan = P.Plan()
    plan.analyser()
    bilan = {}
    r = S.construire(plan)
    bilan["sol"] = r["bilan"]
    morceaux = {"VN_Sol": r["sol"], "VN_Tablier": r["tab"], "VN_Eau": r["eau"]}
    ouv, b = O.construire(plan, r["tranchees"])
    C.note(f"ouvrages : {b}")
    bilan["ouvrages"] = b
    morceaux.update(ouv)
    il = S.ilots(plan, r["xy"], r["tris"], r["sol_g"], r["sol_m"], r["formes"], r["origines"])
    os.makedirs(C.SORTIE, exist_ok=True)
    with open(os.path.join(C.SORTIE, "ilots.json"), "w", encoding="utf-8") as f:
        json.dump(il, f)
    import batiments as B
    if True:
        bat, b = B.construire(plan, il, r)
        if b["trop_pres_d_une_route"]:
            raise RuntimeError(f"bâtiments trop près d'une route : {b['trop_pres_ou']}")
        b["climatiseurs"] = B.ecrire_facades(os.path.join(C.SORTIE, "facades.csv"))   # 06/11 : objets des façades en instances
        b["batiments_csv"] = B.ecrire_batiments(os.path.join(P.DATA, "Batiments_VilleNeuve.csv"))   # 07/11 : usages et portes
        b["vitres_csv"] = B.ecrire_vitres(os.path.join(P.DATA, "Vitres.csv"))   # 07/11 : vitres cassables (session casse)
        b["moderne"] = B.ecrire_moderne(os.path.join(C.SORTIE, "moderne.json"))  # 28/12 : DA2, les Halles
        # S9 (11/11) : objets fournis posés en instances par Unreal (Data/VilleNeuve/Packs.csv : VN_Pack_<type>)
        with open(os.path.join(C.SORTIE, "packs.csv"), "w", newline="", encoding="utf-8") as f:
            f.write("type,x_m,y_m,z_m,lacet_deg,echelle\n")
            for g, x, y, z, l, e in B.DERNIER.get("packs", []):
                f.write(f"{g},{round(x, 2)},{round(y, 2)},{round(z, 2)},{round(l % 360, 1)},{e}\n")
        b["packs"] = len(B.DERNIER.get("packs", []))
        with open(os.path.join(C.SORTIE, "kits.csv"), "w", newline="", encoding="utf-8") as f:     # 12/11 : bâtiments des packs
            f.write("lieu,type,x_m,y_m,z_m,lacet_deg,longueur_m,largeur_m\n")
            for nom_, ty_, x_, y_, z_, l_, lg_, la_ in B.DERNIER.get("kits", []):
                f.write(f"{nom_},{ty_},{round(x_, 2)},{round(y_, 2)},{round(z_, 3)},{round(l_, 2)},{lg_},{la_}\n")
        C.note(f"bâtiments : {b}")
        bilan["batiments"] = b
        morceaux.update(bat)
        import rampes as Ra                 # étape 1 (12/11) : rampes de cascade, réservées comme des lieux (arbres, mobilier, plage)
        boites_r, reperes_r, b = Ra.construire(plan, r, morceaux["VN_Ouvrages"], B.DERNIER["lieux"])
        B.DERNIER["lieux"] = B.DERNIER["lieux"] + boites_r
        B.DERNIER.setdefault("reperes", []).extend(reperes_r)
        bilan["rampes"] = b
    coll = C.collection("Maquette")
    if True:
        import vegetation as V
        b = V.construire(plan, r, il, B.DERNIER["boites"], B.DERNIER["lieux"], C.collection("Arbres"),
                         C.collection("Modeles"))
        C.note(f"arbres : {b}")
        bilan["vegetation"] = b
        import mobilier as M
        b = M.construire(plan, r, B.DERNIER["boites"], B.DERNIER["lieux"], C.collection("Mobilier"), C.collection("Modeles"))
        C.note(f"mobilier : {b}")
        bilan["mobilier"] = b
        if b["sur_chaussee"]:
            raise RuntimeError(f"{b['sur_chaussee']} objet(s) de mobilier sur une chaussée")
        # TM3g : la plage habillée (écume, parasols, transats, postes de secours) : rejoint Mobilier_VilleNeuve.csv
        import plage as Pl
        b = Pl.construire(plan, r, B.DERNIER["lieux"], C.collection("Plage"), C.collection("Modeles"))
        C.note(f"plage : {b}")
        bilan["plage"] = b
        # TM3g lot F : voitures garées sur les parkings de la zone commerciale (voitures.csv) et traits des places
        import voitures as Vo
        b = Vo.construire(plan, r, il, B.DERNIER["boites"], C.collection("Parkings"), C.collection("Modeles"))
        C.note(f"voitures : {b}")
        bilan["voitures"] = b
        # TM3g : ronds-points fleuris (giratoires.py)
        import giratoires as Gi
        b = Gi.construire(plan, C.collection("Giratoires"))
        C.note(f"ronds-points : {b}")
        bilan["giratoires"] = b
        # TM3g : la mer habitée (jetée et phare, porte-conteneurs, voiliers : marine.csv)
        import marine as Ma
        b = Ma.construire(plan, C.collection("Marine"), C.collection("Modeles"))
        C.note(f"marine : {b}")
        bilan["marine"] = b
        # 06/11 (carte vivante, TASKS/TM3-fonctions-elements.md §5) : les positions des bateaux et des voitures garées servent au
        # jeu (vol de voiture, yachts, vedettes) : copiées dans Data/VilleNeuve (suivi par Git) ; Saved reste la sortie de travail
        import shutil
        for source, cible in (("marine.csv", "Marine_VilleNeuve.csv"), ("voitures.csv", "VoituresGarees_VilleNeuve.csv")):
            shutil.copyfile(os.path.join(C.SORTIE, source), os.path.join(P.DATA, cible))
        # TM3g lot B : le décor autour de la carte (mer jusqu'à l'horizon, côte, montagnes) ; ses arbres rejoignent arbres.csv
        import decor as Dc
        _, plantes, b = Dc.construire(plan, C.collection("Decor"))
        with open(os.path.join(C.SORTIE, "arbres.csv"), "a", newline="", encoding="utf-8") as f:
            for g, x, y, z, l, e in plantes:
                f.write(f"{g},{round(x, 2)},{round(y, 2)},{round(z, 2)},{round(l, 1)},{round(e, 2)}\n")
        C.note(f"décor : {b}")
        bilan["decor"] = b
    obs = objets(morceaux, coll)
    bilan["objets"] = len(obs)
    bilan["faces"] = sum(len(ob.data.polygons) for ob in obs)
    bilan["faces_par_couche"] = {n: sum(len(ob.data.polygons) for ob in obs if ob.name.startswith(n + "_")) for n in morceaux}
    bilan["duree_s"] = round(time.time() - debut, 1)
    C.enregistrer_blend(os.path.join(C.SORTIE, "maquette.blend"))
    # la table des matières, pour Unreal (construire.py) : couleur, rugosité, métal, lumière, texture
    table = {n: {"couleur": c, "rugosite": r_, "metal": m_, "lumiere": C.LUMINEUSES.get(n, 0.0)} for n, (c, r_, m_) in C.MATIERES.items()}
    for n, (chemin, r_, m_) in C.TEXTUREES.items():
        table[n] = {"texture": chemin, "rugosite": r_, "metal": m_, "lumiere": 0.0}
    import facades as Fa
    for n, d in table.items():
        if d.get("texture") in Fa.MASQUES:
            d["masque"], d["relief"] = Fa.MASQUES[d["texture"]]      # TM3g lot E : vitres lisses, fenêtres en creux
    import objets3d as O3
    for n, t in O3.TEINTES.items():
        table[n]["teinte"] = list(t)          # TM3g : objets 3D TRELLIS.2 : peinture x teinte (construire.py)
    for n in C.SOMMETS_COLORES:
        table[n]["feuillage"] = True          # TM3g lot D : couleur des sommets, deux faces, Nanite (construire.py)
    for n in C.FEUILLAGES_CARTES:
        table[n]["carte_feuilles"] = True     # TM3g : texture à transparence x couleur des sommets, masquée, deux faces
    # TM3g lot C : grain et relief des sols et de l'eau (textures peintes par programme), posés par Unreal
    import textures as T
    familles, macro = T.construire()
    for n, d in table.items():
        if n in T.PHOTOS and T.photo(T.PHOTOS[n][0]):
            ident, taille, cible, gris = T.PHOTOS[n]
            d["photo"] = dict(T.photo(ident), id=ident, taille_m=taille, teinte="#FFFFFF", macro=macro)
            d["photo"]["couleur"] = T.photo_recoloree(ident, cible, gris, n)
            d["photo"]["fab"] = ident.startswith(T.FAB)       # S9 : textures fournies, rangées hors Git dans Unreal
        elif n in T.SOLS:
            grain, relief, taille = familles[T.SOLS[n]]
            d["sol"] = {"grain": grain, "relief": relief, "taille_m": taille, "macro": macro, "moyenne": T.MOYENNE,
                        "couleur2": T.TEINTES2.get(n, d["couleur"])}
        elif n in T.EAUX:
            _, relief, taille = familles[T.EAUX[n]]
            d["eau"] = {"relief": relief, "taille_m": taille}
    with open(os.path.join(C.SORTIE, "matieres.json"), "w", encoding="utf-8") as f:
        json.dump(table, f, indent=1, ensure_ascii=False)
    if "--fbx" in args:
        for ob in obs:
            C.exporter_fbx([ob], os.path.join(C.SORTIE, "fbx", ob.name + ".fbx"))
    if "--glb" in args:
        C.exporter_glb(os.path.join(C.SORTIE, "maquette.glb"))
    with open(os.path.join(C.SORTIE, "maquette.json"), "w", encoding="utf-8") as f:
        json.dump(bilan, f, indent=1, ensure_ascii=False)
    C.note(f"fini : {json.dumps(bilan, ensure_ascii=False)}")


if __name__ == "__main__":
    main()
