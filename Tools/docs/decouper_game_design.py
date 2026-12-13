"""Découpe GAME_DESIGN.md en un fichier par section (« ## n. Titre ») dans Docs/Regles/, sans perte.

Usage : python -I -B Tools/docs/decouper_game_design.py [--ecrire]
- sans --ecrire : vérifie seulement que la découpe redonne l'original octet pour octet ;
- avec --ecrire : écrit Docs/Regles/GD-00-entete.md, GD-nn-titre.md…, puis vérifie en relisant les fichiers.
Le sommaire qui remplace GAME_DESIGN.md est écrit par --ecrire aussi (GAME_DESIGN.md garde l'en-tête et renvoie aux fichiers).
"""
import pathlib
import re
import sys
import unicodedata

RACINE = pathlib.Path(__file__).resolve().parents[2]
SOURCE = RACINE / "GAME_DESIGN.md"
DOSSIER = RACINE / "Docs" / "Regles"
TITRE = re.compile(rb"^## (\d+)( bis)?\. (.*?)\r?$", re.M)


def nom_court(texte: str) -> str:
    t = unicodedata.normalize("NFKD", texte).encode("ascii", "ignore").decode().lower()
    t = re.sub(r"[^a-z0-9]+", "-", t).strip("-")
    return "-".join(t.split("-")[:5]) or "section"


def decouper(octets: bytes):
    debuts = [m.start() for m in TITRE.finditer(octets)]
    morceaux = [("GD-00-entete.md", "En-tête", octets[: debuts[0]])]
    for i, d in enumerate(debuts):
        fin = debuts[i + 1] if i + 1 < len(debuts) else len(octets)
        m = TITRE.match(octets, d)
        num = int(m.group(1))
        bis = "bis" if m.group(2) else ""
        titre = m.group(3).decode("utf-8")
        nom = f"GD-{num:02d}{bis}-{nom_court(titre)}.md"
        morceaux.append((nom, f"{num}{' bis' if bis else ''}. {titre}", octets[d:fin]))
    return morceaux


def main() -> int:
    ecrire = "--ecrire" in sys.argv
    octets = SOURCE.read_bytes()
    morceaux = decouper(octets)
    assert b"".join(m[2] for m in morceaux) == octets, "la découpe ne redonne pas l'original"
    noms = [m[0] for m in morceaux]
    assert len(set(noms)) == len(noms), "deux sections ont le même nom de fichier"
    if not ecrire:
        print(f"OK : {len(morceaux)} morceaux, concaténation identique ({len(octets)} octets)")
        return 0
    DOSSIER.mkdir(parents=True, exist_ok=True)
    for nom, _, contenu in morceaux:
        (DOSSIER / nom).write_bytes(contenu)
    relu = b"".join((DOSSIER / n).read_bytes() for n in noms)
    assert relu == octets, "les fichiers écrits ne redonnent pas l'original"
    nl = b"\r\n" if b"\r\n" in octets else b"\n"
    lignes = [morceaux[0][2].rstrip(b"\r\n"), b"",
              b"> **Les r\xc3\xa8gles sont rang\xc3\xa9es par section dans `Docs/Regles/`** (une section = un fichier, m\xc3\xaames num\xc3\xa9ros). "
              b"On corrige le fichier de la section. Texte complet d'avant le d\xc3\xa9coupage : `git show avant-5.9:GAME_DESIGN.md`.", b"",
              b"| Section | Fichier |", b"| --- | --- |"]
    for nom, titre, _ in morceaux[1:]:
        lignes.append(f"| {titre} | `Docs/Regles/{nom}` |".encode("utf-8"))
    SOURCE.write_bytes(nl.join(lignes) + nl)
    print(f"Écrit : {len(morceaux)} fichiers dans {DOSSIER}, relus identiques ; GAME_DESIGN.md devient un sommaire")
    return 0


if __name__ == "__main__":
    sys.exit(main())
