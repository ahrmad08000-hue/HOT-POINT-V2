"""Galerie locale autonome. Réutilise les contrôles de caméra, le curseur et les mesures de DA7."""
import base64
import json
from pathlib import Path
import subprocess
import sys

ICI = Path(__file__).resolve().parent
sys.path.insert(0,str(ICI))
import galerie_ville_da7 as G
import verifier_da7 as V

BASE = V.BASE.parent / "DA12"
LIEUX = {**G.LIEUX, "47_port":"Quais du port", "95_halles_dessus":"Île des Halles",
          "77_rue_du_port":"Faubourg du Port", "96_halles_marche_pignon":"Marché · pignon",
          "82_marche_dedans":"Marché · primeurs", "94_halles_carrefour":"Carrefour des Halles",
          "91_halles_avenue":"Avenue des Halles", "rue_10m":"Le Fournil · devanture",
          "rue_02m":"Le Fournil · seuil", "rue_20m":"Le Fournil · approche",
          "salle":"Le Fournil · salle", "comptoir":"Le Fournil · comptoir",
          "service":"Le Fournil · service", "etal":"Le Fournil · cagettes"}
CIEL = {**G.CIEL, "averse":"23 h · pluie", "brume":"10 h · brouillard", "orage":"17 h · orage",
        "couchant":"20 h · soleil"}


def image(p):
    data = subprocess.check_output(["ffmpeg","-v","error","-i",str(p),"-vf","scale=1720:720:flags=lanczos",
                                    "-q:v","2","-c:v","mjpeg","-frames:v","1","-f","image2pipe","-"])
    return "data:image/jpeg;base64,"+base64.b64encode(data).decode()


def galerie():
    items,photos,mesures=[],[{},{}],{}
    G.BASE=BASE
    for debut,fin in [("avant","final"),("bas_avant","bas_final")]:
        for lot in (debut,fin):
            V.controle(lot,BASE,"DA12")
        trajet=(BASE/debut/"parcours.json").read_bytes()
        assert trajet==(BASE/fin/"parcours.json").read_bytes()
        log=(BASE/fin/"visite.log").read_text(encoding="utf-8",errors="replace")
        assert "Halles DA12 : 2 lampes" in log and "216 poses, 27 séries sans collision" in log
        for nom,*_ in json.loads(trajet):
            meteo,lieu=nom.split("_",1)
            bas=lieu.startswith("q0_")
            lieu=lieu.removeprefix("q0_")
            note="Vue de contrôle. Les interventions sont limitées aux étals du marché et au Fournil."
            if lieu in ("salle","service","comptoir"):
                note="Deux étagères en chêne, cinq viennoiseries sur la tablette et des moulures sous le marbre. La présence des clients varie."
            elif lieu.startswith("rue_"):
                note="Comparer la vitrine à gauche de la porte et l’éclairage du bandeau central. La nouvelle source suit la nuit."
            elif lieu=="82_marche_dedans":
                note="La lumière des deux étals passe de 68 à 8 candelas. Observer les fruits, les faces des tonneaux et le contraste du lettrage."
            rect=None
            if lieu=="82_marche_dedans":
                rect=(1200,475,1040,200)
            if lieu=="rue_10m" and meteo in ("nuit","averse"):
                rect=(1220,860,130,165)
            if rect:
                valeurs=[G.plage(lot,nom,*rect) for lot in (debut,fin)]
                mesures[nom]={"rectangle_px":rect,"gris_median_sur_255":valeurs}
                note+=" Gris médian sur 255 dans la zone "+("du panneau" if lieu.startswith("82_") else "de gauche")+f" · {valeurs[0]:g} → {valeurs[1]:g}."
            items.append([nom,LIEUX[lieu],CIEL[meteo]+(" · Bas" if bas else " · Épique"),note])
            for photo,lot in zip(photos,(debut,fin)):
                photo[nom]=image(BASE/lot/(nom+"00000.png"))
    (BASE/"mesures.json").write_text(json.dumps(mesures,indent=2))
    t=(ICI/"galerie_ville_da7.html").read_text(encoding="utf-8")
    for a,b in [
        ('<a href="index.html#clients">Le Fournil ↗</a>','<small>DA12 · 02/01/2027</small>'),
        ('<a href="comparaison_tablier_salle.jpg">Tenue du vendeur ↗</a>',''),
        ('Original avant ↗','Télécharger avant'),('Original après ↗','Télécharger après'),
        ("TSR 100 %","TSR 100 % · copies JPEG à 50 %"),
        ("Centre ×7","Centre ×2"),("scale(7)","scale(2)"),
        ("Littoral","Marché"),("Joueur à 60 m","Comptoir"),
        ("jour_q3_mer","nuit_82_marche_dedans"),("nuit_pluie_q0_70_boulevard","averse_rue_10m"),
        ("visibilite_q0_joueur","soir_service"),
        ("debut+'/'+id+'00000.png'","debut[id]"),("fin+'/'+id+'00000.png'","fin[id]"),
        ("const cible=id.startsWith('visibilite');","el('a').download=id+'-avant.jpg'; el('b').download=id+'-apres.jpg'; const cible=false;"),
        ("el('rue').onclick();","el('loin').onclick(); tranche(0);"),
        ("<!--PROFILS-->",'<p>La validation du Fournil par le créateur reste ouverte. Les vues des autres secteurs servent de repères. Aucun quartier n’est déclaré terminé.</p>')]:
        assert a in t,a
        t=t.replace(a,b)
    t=t.replace("DONNEES",json.dumps([*photos,items],ensure_ascii=False))
    (BASE/"Ville-Neuve.html").write_text(t,encoding="utf-8")
    print(len(items),"comparaisons",mesures)


if __name__=="__main__":
    galerie()
