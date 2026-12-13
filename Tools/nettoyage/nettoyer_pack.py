#!/usr/bin/env python3
"""Nettoyage d'un pack (à son arrivée) ou d'un dossier du projet. Créé par S18 le 12/11.

Usage : python -I -B Tools/nettoyage/nettoyer_pack.py <dossier> [<dossier>...] [--corriger]
        [--sans-binaires] [--liste-binaires <fichier>] [--avec-git] [--liste <fichier>]

Ce que fait l'outil (recherche de motif et suppression, rien d'autre) :
  1. supprime les raccourcis internet .url (toujours, sans lire leur contenu) ;
  2. liste les fichiers TEXTE qui contiennent un motif de la liste ; avec --corriger, retire le motif
     (et le mot collé autour, jusqu'aux espaces) ; une ligne devenue vide est supprimée ;
  3. liste les noms de fichiers/dossiers qui contiennent un motif ; avec --corriger, les renomme ;
  4. liste les .uasset / .umap / .uexp qui contiennent un motif (octets ASCII ou UTF-16), SANS les modifier :
     ils se corrigent dans Unreal, par la session propriétaire.
Ne lit jamais le contenu d'un .rar, ne suit aucun lien. Le mot cherché n'est écrit que dans le fichier de liste
(MOTS_FILE, hors du dépôt) ; le rapport n'écrit jamais le mot : les chemins sont masqués.
"""
import argparse
import os
import re
import sys

MOTS_FILE = os.environ.get("NETTOYAGE_MOTS", r"D:\Hot Point\HorsProjet\nettoyage\mots_interdits.txt")
EXT_BINAIRES_UE = {".uasset", ".umap", ".uexp"}
EXT_ARCHIVES = {".rar", ".zip", ".7z"}
TAILLE_TEXTE_MAX = 200 * 1024 * 1024
BLOC = 32 * 1024 * 1024
RECOUVREMENT = 4096


def charger_motifs(chemin=None):
    chemin = chemin or MOTS_FILE
    motifs = []
    with open(chemin, "r", encoding="utf-8-sig") as f:
        for ligne in f:
            ligne = ligne.strip()
            if ligne and not ligne.startswith("#"):
                motifs.append(ligne)
    if not motifs:
        raise SystemExit("liste de motifs vide")
    return motifs


class Motifs:
    def __init__(self, motifs):
        alt = "|".join("(?:%s)" % m for m in motifs)
        self.re_txt = re.compile(alt, re.IGNORECASE)
        self.re_mot_colle = re.compile(r"[^\s\"'<>,;()\[\]{}]*(?:%s)[^\s\"'<>,;()\[\]{}]*" % alt, re.IGNORECASE)
        self.re_octets = re.compile(alt.encode("utf-8"), re.IGNORECASE)

    def masque(self, texte):
        return self.re_txt.sub("***", texte)


def decoder(donnees):
    """Renvoie (texte, encodage) ou None si le fichier est binaire."""
    if donnees[:2] in (b"\xff\xfe", b"\xfe\xff"):
        try:
            return donnees.decode("utf-16"), "utf-16"
        except UnicodeDecodeError:
            return None
    if b"\x00" in donnees[:8192]:
        return None
    bom = donnees.startswith(b"\xef\xbb\xbf")
    try:
        return donnees.decode("utf-8-sig" if bom else "utf-8"), ("utf-8-sig" if bom else "utf-8")
    except UnicodeDecodeError:
        return donnees.decode("latin-1"), "latin-1"


def nettoyer_texte(texte, m):
    """Retire le motif (et le mot collé) ; supprime les lignes devenues vides."""
    if not m.re_txt.search(texte):
        return texte
    sortie = []
    for ligne in texte.splitlines(keepends=True):
        if m.re_txt.search(ligne):
            fin = ligne[len(ligne.rstrip("\r\n")):]
            corps = m.re_mot_colle.sub("", ligne.rstrip("\r\n"))
            corps = re.sub(r"[ \t]{2,}", " ", corps).rstrip()
            if not corps.strip():
                continue
            ligne = corps + fin
        sortie.append(ligne)
    return "".join(sortie)


def binaire_contient(chemin, m):
    taille = os.path.getsize(chemin)
    with open(chemin, "rb") as f:
        reste = b""
        lu = 0
        while lu < taille:
            bloc = f.read(BLOC)
            if not bloc:
                break
            lu += len(bloc)
            donnees = reste + bloc
            if m.re_octets.search(donnees) or m.re_octets.search(donnees.replace(b"\x00", b"")):
                return True
            reste = donnees[-RECOUVREMENT:]
    return False


def nom_propre(nom, m, defaut):
    neuf = re.sub(r"[ _\-.]{2,}", "_", m.re_txt.sub("", nom)).strip(" _-.")
    return neuf or defaut


def renommer(rep, ancien, neuf):
    cible = os.path.join(rep, neuf)
    n = 1
    while os.path.exists(cible):
        cible = os.path.join(rep, "%d_%s" % (n, neuf))
        n += 1
    os.rename(os.path.join(rep, ancien), cible)
    return cible


def passer(dossiers, m, corriger=False, binaires=True, sans_git=True):
    r = {"url_supprimes": [], "texte": [], "texte_corriges": [], "noms": [], "noms_renommes": [],
         "binaires": [], "scannes": 0, "erreurs": []}
    for racine in dossiers:
        if not os.path.exists(racine):
            r["erreurs"].append("absent : " + racine)
            continue
        for rep, sous, fichiers in os.walk(racine, topdown=False):
            if sans_git and ".git" in rep.split(os.sep):
                continue
            for nom in fichiers:
                p = os.path.join(rep, nom)
                try:
                    if nom.lower().endswith(".url"):
                        os.remove(p)
                        r["url_supprimes"].append(p)
                        continue
                    ext = os.path.splitext(nom)[1].lower()
                    r["scannes"] += 1
                    if ext in EXT_BINAIRES_UE:
                        if binaires and binaire_contient(p, m):
                            r["binaires"].append(p)
                    elif ext not in EXT_ARCHIVES and os.path.getsize(p) <= TAILLE_TEXTE_MAX:
                        with open(p, "rb") as f:
                            donnees = f.read()
                        d = decoder(donnees)
                        if d is not None and m.re_txt.search(d[0]):
                            r["texte"].append(p)
                            if corriger:
                                neuf = nettoyer_texte(d[0], m)
                                with open(p, "wb") as f:
                                    f.write(neuf.encode(d[1]))
                                r["texte_corriges"].append(p)
                    if m.re_txt.search(nom):
                        r["noms"].append(p)
                        if corriger:
                            neuf_nom = nom_propre(nom, m, "fichier")
                            if not os.path.splitext(neuf_nom)[1] and ext:
                                neuf_nom += ext
                            r["noms_renommes"].append(renommer(rep, nom, neuf_nom))
                except OSError as e:
                    r["erreurs"].append("%s : %s" % (m.masque(p), e.__class__.__name__))
            for nom in sous:
                if sans_git and nom == ".git":
                    continue
                if m.re_txt.search(nom):
                    r["noms"].append(os.path.join(rep, nom))
                    if corriger:
                        try:
                            r["noms_renommes"].append(renommer(rep, nom, nom_propre(nom, m, "dossier")))
                        except OSError as e:
                            r["erreurs"].append("renommage : " + e.__class__.__name__)
    return r


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("dossiers", nargs="+")
    ap.add_argument("--corriger", action="store_true", help="nettoie les textes et renomme les noms (jamais les .uasset)")
    ap.add_argument("--sans-binaires", action="store_true", help="ne scanne pas les .uasset/.umap/.uexp")
    ap.add_argument("--avec-git", action="store_true", help="n'ignore pas les dossiers .git")
    ap.add_argument("--liste-binaires", help="écrit la liste des .uasset/.umap trouvés dans ce fichier")
    ap.add_argument("--liste", help="écrit toutes les listes (chemins masqués) dans ce fichier")
    a = ap.parse_args(argv)
    m = Motifs(charger_motifs())
    r = passer(a.dossiers, m, a.corriger, not a.sans_binaires, not a.avec_git)
    restes_txt = len(r["texte"]) - len(r["texte_corriges"])
    restes_noms = len(r["noms"]) - len(r["noms_renommes"])
    print("scannés %d | .url supprimés %d | textes avec motif %d (corrigés %d, restants %d) | noms %d (renommés %d, restants %d) | .uasset/.umap %d | erreurs %d"
          % (r["scannes"], len(r["url_supprimes"]), len(r["texte"]), len(r["texte_corriges"]), restes_txt,
             len(r["noms"]), len(r["noms_renommes"]), restes_noms, len(r["binaires"]), len(r["erreurs"])))
    for cle in ("texte", "noms", "binaires", "erreurs"):
        for p in r[cle][:30]:
            print("  [%s] %s" % (cle, m.masque(p)))
        if len(r[cle]) > 30:
            print("  [%s] ... et %d autres" % (cle, len(r[cle]) - 30))
    if a.liste_binaires:
        with open(a.liste_binaires, "w", encoding="utf-8") as f:
            f.write("\n".join(r["binaires"]) + ("\n" if r["binaires"] else ""))
    if a.liste:
        with open(a.liste, "w", encoding="utf-8") as f:
            for cle in ("texte", "noms", "binaires", "erreurs"):
                for p in r[cle]:
                    f.write("%s\t%s\n" % (cle, m.masque(p)))
    return 0 if (restes_txt == 0 and restes_noms == 0 and not r["binaires"]) else 1


if __name__ == "__main__":
    sys.exit(main())
