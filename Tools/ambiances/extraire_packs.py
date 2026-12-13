# S12 ambiances : extrait les WAV des deux .zip du créateur (D:\Hot Point\Telechargements_itch) dans Saved/Claude/S12/brut.
#   py -3.14 -I -B Tools/ambiances/extraire_packs.py
# Seuls les .wav sont lus (ni texte, ni lien, ni PDF : règle du créateur sur ses assets). Gregor Quendel -> brut/GQ ;
# shapeforms -> brut/SF/<premier mot du dossier> pour les dossiers repris (DOSSIERS_SF).
import os
import zipfile

ICI = os.path.dirname(os.path.abspath(__file__))
RACINE = os.path.normpath(os.path.join(ICI, "..", ".."))
SORTIE = os.path.join(RACINE, "Saved", "Claude", "S12", "brut")
TELECHARGEMENTS = r"D:\Hot Point\Telechargements_itch"
ZIP_GQ = os.path.join(TELECHARGEMENTS, "gregor_quendel_ambiances", "Gregor Quendel - Free General Ambience Sounds.zip")
ZIP_SF = os.path.join(TELECHARGEMENTS, "shapeforms_sfx", "Shapeforms Audio Free Sound Effects.zip")
DOSSIERS_SF = ("Dystopia", "Hit and Punch", "The Mint", "Type Preview", "Glitch", "Hack and Slash")


def main():
    n = 0
    with zipfile.ZipFile(ZIP_GQ) as z:
        for i in z.infolist():
            if i.filename.lower().endswith(".wav") and "__MACOSX" not in i.filename:
                d = os.path.join(SORTIE, "GQ", os.path.basename(i.filename).replace(":", "-"))
                os.makedirs(os.path.dirname(d), exist_ok=True)
                with open(d, "wb") as f:
                    f.write(z.read(i))
                n += 1
    with zipfile.ZipFile(ZIP_SF) as z:
        for i in z.infolist():
            f = i.filename
            if not f.lower().endswith(".wav") or "__MACOSX" in f:
                continue
            parties = f.split("/")
            if len(parties) < 3 or not any(k in parties[1] for k in DOSSIERS_SF):
                continue
            d = os.path.join(SORTIE, "SF", parties[1].split(" ")[0], os.path.basename(f))
            os.makedirs(os.path.dirname(d), exist_ok=True)
            with open(d, "wb") as g:
                g.write(z.read(i))
            n += 1
    print(n, "fichiers dans", SORTIE)


if __name__ == "__main__":
    main()
