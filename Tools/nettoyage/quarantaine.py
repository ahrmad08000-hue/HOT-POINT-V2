"""Quarantaine du lot de nettoyage du 13/11 (consigne §19) : DÉPLACE (jamais n'efface) les fichiers inutiles vers
D:\\Hot Point\\HorsProjet\\quarantaine_1311\\, en gardant les chemins, avec un manifeste (taille, chemin d'origine).

  python -I -B Tools/nettoyage/quarantaine.py --liste            à blanc : calcule le lot, écrit lot_1311.tsv, ne bouge rien
  python -I -B Tools/nettoyage/quarantaine.py --deplacer         déplace le lot (refuse si un Unreal tourne)
  python -I -B Tools/nettoyage/quarantaine.py --remettre <chemin>  remet un fichier ou un dossier (chemin relatif au projet, ou /Game/...)

Le lot = paquets NON atteints (Saved/Claude/Nettoyage/atteignables.txt, calculé par ue_atteignables.py qui compte aussi les listes
« garder » des sessions) dans les dossiers de la consigne §19, moins les sirènes, plus les dossiers hors projet nommés.
"""
import os
import subprocess
import sys

PROJET = r"D:\Hot Point\HotPoint"
HORS = r"D:\Hot Point"
QUAR = r"D:\Hot Point\HorsProjet\quarantaine_1311"
N = os.path.join(PROJET, "Saved", "Claude", "Nettoyage")
MANIFESTE = os.path.join(QUAR, "MANIFESTE.tsv")
EXTS = (".uasset", ".umap", ".uexp", ".ubulk", ".uptnl")

# dossiers où tout ce qui n'est pas atteint part
ENTIERS = ["/Game/City", "/Game/Calysto", "/Game/PoliceAI", "/Game/Modular_Police", "/Game/CityStreets/WindowCubeMaps",
           "/Game/Fab_RunLikeHell", "/Game/RoadMarkings"]
EXTERNES = ["/Game/__ExternalActors__/", "/Game/__ExternalObjects__/"]
# jamais touchés (consigne §19, liste des interdits) même s'ils sont non atteints
JAMAIS = ["/Game/PoliceAI/Audio/Siren", "/Game/EasyGameUI", "/Game/FluidFlux", "/Game/Sons", "/Game/Audio", "/Game/Interact_Sound_Effects",
          "/Game/YI_Luggage", "/Game/Crash_and_Smash-Designed",
          "/Game/GoodSkyV3",   # ciel de S15 (13/11) : sa carte d'exemple reste
          # cartes utilisées par un outil de photos (Tools/ville_neuve/apercu_style.py) : doute, on les laisse
          "/Game/Modular_Police/Maps/Preview_Presets", "/Game/Soldier_03/Maps/Presentation_Scene"]
# nos dossiers : leurs cartes ne sont pas des démos
NOS = ["/Game/VilleNeuve", "/Game/Maps", "/Game/PNJ", "/Game/Personnages", "/Game/Prison", "/Game/Interieurs", "/Game/StyleTest",
       "/Game/ThirdPerson", "/Game/LevelPrototyping", "/Game/Vehicules", "/Game/Armes", "/Game/Police", "/Game/Donnees", "/Game/Joueur",
       "/Game/Sac", "/Game/Commerces", "/Game/HotPoint", "/Game/Fab_VilleNeuve", "/Game/Blueprints", "/Game/Characters", "/Game/Animations"]
HORS_PROJET = [r"Telechargements_itch", r"Telechargements_Fab", r"HorsProjet\Content_avant_base_blanche"]


def sous(p, prefixes):
    return any(p == x or p.startswith(x + "/") for x in prefixes)


def fichiers(pkg):
    base = os.path.join(PROJET, "Content", pkg[6:].replace("/", os.sep))
    return [base + e for e in EXTS if os.path.exists(base + e)]


def lire(nom):
    with open(os.path.join(N, nom), encoding="utf-8") as f:
        return [l for l in f.read().split("\n") if l]


def lot():
    att = set(lire("atteignables.txt"))
    tous = [p for p in lire("tous_paquets.txt") if p.startswith("/Game/")]
    cartes_demo = set()
    for p in tous:
        if p in att or sous(p, NOS) or sous(p, JAMAIS) or p.startswith(tuple(EXTERNES)):
            continue
        if any(f.endswith(".umap") for f in fichiers(p)):
            cartes_demo.add(p)
    choisis = []
    for p in tous:
        if p in att or sous(p, JAMAIS):
            continue
        if sous(p, ENTIERS) or p in cartes_demo:
            choisis.append(p)
            continue
        # acteurs et objets externes : ceux d'une carte du lot, ou sous un dossier « entier »
        for e in EXTERNES:
            if p.startswith(e):
                reste = "/Game/" + p[len(e):]
                if sous(reste, ENTIERS) or any(reste.startswith(c + "/") for c in cartes_demo):
                    if not sous(reste, JAMAIS):
                        choisis.append(p)
    # prudence : tout paquet d'une famille de pièces demandée par une session (MM00294…) reste, même ses variantes non atteintes
    import re
    familles = set()
    rep_g = os.path.join(N, "garder")
    if os.path.isdir(rep_g):
        for g in os.listdir(rep_g):
            familles |= set(re.findall(r"MM\d{5}", open(os.path.join(rep_g, g), encoding="utf-8", errors="replace").read()))
    lignes = []
    for p in sorted(set(choisis)):
        if any(fm in p for fm in familles):
            continue
        for f in fichiers(p):
            lignes.append((os.path.getsize(f), os.path.relpath(f, PROJET)))
    hors = []
    for h in HORS_PROJET:
        src = os.path.join(HORS, h)
        if os.path.isdir(src):
            t = sum(os.path.getsize(os.path.join(r, x)) for r, _, fs in os.walk(src) for x in fs)
            hors.append((t, h))
    return lignes, hors, cartes_demo


def unreal_ouvert():
    r = subprocess.run(["tasklist", "/FO", "CSV", "/NH"], capture_output=True, text=True, errors="replace")
    return [l.split(",")[0].strip('"') for l in r.stdout.splitlines()
            if l.lower().startswith(('"unrealeditor', '"unrealbuildtool', '"hotpoint'))]


def resume(lignes, hors):
    par = {}
    for t, f in lignes:
        q = f.split(os.sep)
        k = os.sep.join(q[:3]) if q[1].startswith("__External") else os.sep.join(q[:2])
        par[k] = par.get(k, 0) + t
    for k, v in sorted(par.items(), key=lambda kv: -kv[1]):
        print("  %8.2f Go  %s" % (v / 1e9, k))
    for t, h in hors:
        print("  %8.2f Go  (hors projet) %s" % (t / 1e9, h))
    print("TOTAL %.2f Go, %d fichiers du projet + %d dossiers hors projet"
          % ((sum(t for t, _ in lignes) + sum(t for t, _ in hors)) / 1e9, len(lignes), len(hors)))


def main():
    mode = sys.argv[1] if len(sys.argv) > 1 else "--liste"
    if mode == "--remettre":
        cible = sys.argv[2].replace("/", os.sep)
        if cible.startswith(os.sep + "Game" + os.sep):
            cible = "Content" + cible[5:]
        n = 0
        for racine, base in ((os.path.join(QUAR, "projet"), PROJET), (os.path.join(QUAR, "hors_projet"), HORS)):
            src = os.path.join(racine, cible)
            cands = []
            if os.path.isdir(src):   # un dossier : fichier par fichier (le dossier d'origine existe encore)
                cands = [os.path.join(r, x) for r, _, fs in os.walk(src) for x in fs]
            else:
                cands = [src + e for e in ("",) + EXTS if os.path.isfile(src + e)]
            for c in cands:
                dst = os.path.join(base, os.path.relpath(c, racine))
                os.makedirs(os.path.dirname(dst), exist_ok=True)
                os.replace(c, dst)
                n += 1
                with open(MANIFESTE, "a", encoding="utf-8") as m:
                    m.write("REMIS\t0\t%s\n" % os.path.relpath(dst, base))
        print("remis : %d élément(s)" % n)
        return 0 if n else 1
    if mode == "--hors-projet":
        os.makedirs(QUAR, exist_ok=True)
        with open(MANIFESTE, "a", encoding="utf-8") as m:
            for h in HORS_PROJET:
                src = os.path.join(HORS, h)
                if not os.path.isdir(src):
                    continue
                t = sum(os.path.getsize(os.path.join(r, x)) for r, _, fs in os.walk(src) for x in fs)
                dst = os.path.join(QUAR, "hors_projet", h)
                os.makedirs(os.path.dirname(dst), exist_ok=True)
                os.replace(src, dst)
                m.write("HORS\t%d\t%s\n" % (t, h))
                print("  %.2f Go déplacés : %s" % (t / 1e9, h))
        return 0
    lignes, hors, cartes = lot()
    with open(os.path.join(N, "lot_1311.tsv"), "w", encoding="utf-8") as f:
        for t, p in lignes:
            f.write("%d\t%s\n" % (t, p))
        for t, h in hors:
            f.write("%d\tHORS:%s\n" % (t, h))
    print("cartes de démonstration dans le lot : %d" % len(cartes))
    resume(lignes, hors)
    if mode != "--deplacer":
        print("(à blanc : rien n'a bougé ; liste dans Saved/Claude/Nettoyage/lot_1311.tsv)")
        return 0
    ouverts = unreal_ouvert()
    if ouverts:
        print("REFUS : Unreal ou le jeu tourne (%s)" % ", ".join(sorted(set(ouverts))))
        return 2
    os.makedirs(QUAR, exist_ok=True)
    erreurs = 0
    with open(MANIFESTE, "a", encoding="utf-8") as m:
        for t, p in lignes:
            src = os.path.join(PROJET, p)
            dst = os.path.join(QUAR, "projet", p)
            try:
                os.makedirs(os.path.dirname(dst), exist_ok=True)
                os.replace(src, dst)
                m.write("PROJET\t%d\t%s\n" % (t, p))
            except OSError as e:
                erreurs += 1
                print("  erreur %s : %s" % (p, e.__class__.__name__))
        for t, h in hors:
            dst = os.path.join(QUAR, "hors_projet", h)
            try:
                os.makedirs(os.path.dirname(dst), exist_ok=True)
                os.replace(os.path.join(HORS, h), dst)
                m.write("HORS\t%d\t%s\n" % (t, h))
            except OSError as e:
                erreurs += 1
                print("  erreur %s : %s" % (h, e.__class__.__name__))
    # dossiers devenus vides
    for d in ENTIERS + ["/Game/__ExternalActors__", "/Game/__ExternalObjects__"]:
        racine = os.path.join(PROJET, "Content", d[6:].replace("/", os.sep))
        for r, _, _ in sorted(os.walk(racine), key=lambda x: -len(x[0])):
            try:
                os.rmdir(r)
            except OSError:
                pass
    print("déplacé ; erreurs : %d ; manifeste : %s" % (erreurs, MANIFESTE))
    return 1 if erreurs else 0


if __name__ == "__main__":
    sys.exit(main())
