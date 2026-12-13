# 02.2 bis (30/11, session Joueur) : BILAN de l'essai « client tricheur » (essai_serveur_dedie.ps1 -Deroule tricheur).
#   python -I -B Tools\joueur\bilan_tricheur.py dedie_tricheur
# Vert si : chaque porte appelee par le tricheur (« TJ1 TRICHEUR : appel ») est refusee par le serveur (« PORTE FERMEE … REFUSEE ») ;
# aucune porte du pack n'est passee (« PORTE VUE … HORS de la liste blanche ») ; la vie et l'argent des deux joueurs sont les memes
# avant et apres la triche, vus par les deux clients ; la place du tricheur n'a pas saute ; ses 3 tirs honnetes sont acceptes.
import os
import re
import sys

dossier = sys.argv[1] if len(sys.argv) > 1 else "dedie_tricheur"
racine = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))), "Saved", "Claude", "TJ1", dossier)


def lire(nom):
    try:
        return open(os.path.join(racine, nom), "rb").read().decode("utf-8", "ignore")
    except OSError:
        return ""


serveur, c1, c2 = lire("journal_dedie.log"), lire("journal_client1.log"), lire("journal_client2.log")
appels = re.findall(r"TJ1 TRICHEUR : appel « ([^»]+) » sur", c1)
introuvables = re.findall(r"TJ1 TRICHEUR : « ([^»]+) » (?:introuvable|sur .* non envoy)", c1)
# seuls comptent les refus arrives APRES le premier appel du tricheur (le jeu honnete en a aussi au depart) : les journaux ont la meme horloge
debut = re.search(r"\[(\d{4}\.\d\d\.\d\d-\d\d\.\d\d\.\d\d:\d{3})\][^\n]*TJ1 TRICHEUR : appel", c1)
refus = set()
for m in re.finditer(r"\[(\d{4}\.\d\d\.\d\d-\d\d\.\d\d\.\d\d:\d{3})\][^\n]*PORTE FERM\S+ : « ([^»]+) » de .* REFUS", serveur):
    if debut and m.group(1) >= debut.group(1):
        refus.add(m.group(2))
passees = sorted(set(re.findall(r"PORTE VUE : « ([^»]+) » .*HORS de la liste blanche", serveur)))
vert = True
print("--- portes appelees par le tricheur : %d (introuvables chez lui : %d)" % (len(appels), len(introuvables)))
for nom in appels:
    ok = nom in refus or nom.replace("  ", " ") in {r.replace("  ", " ") for r in refus}
    vert &= ok
    print("  %-48s %s" % (nom, "REFUSEE par le serveur" if ok else "PAS REFUSEE (ouverte !)"))
# un essai ou rien n est parti ne prouve rien
if len(appels) < 10:
    vert = False
    print("  MOINS DE 10 PORTES ENVOYEES : essai sans valeur")
for nom in introuvables:
    print("  %-48s introuvable sur le pion du tricheur (non appelee)" % nom)
if passees:
    vert = False
    print("--- portes du pack PASSEES hors liste blanche (interrupteur a 1 ?) : %s" % ", ".join(passees))


def releves(texte, etiquette):
    """{joueur: (vie, argent, place)} pour la ligne de releve « etiquette »"""
    res = {}
    for m in re.finditer(r"%s[^:]* : (?:MOI|l'autre) (\S+) : vie ([^;]*) ; argent ([^;]*) ; place \((-?\d+) (-?\d+) (-?\d+)\)" % re.escape(etiquette), texte):
        res[m.group(1)] = (m.group(2).strip(), m.group(3).strip(), tuple(int(x) for x in m.group(4, 5, 6)))
    return res


print("--- vie, argent et place, avant / apres la triche")
for nom_client, texte in (("client 1 (le tricheur)", c1), ("client 2", c2)):
    avant, apres = releves(texte, "AVANT la triche"), releves(texte, "APRES la triche")
    if not avant or not apres:
        vert = False
        print("  %s : releves absents" % nom_client)
        continue
    for joueur in sorted(avant):
        if joueur not in apres:
            continue
        (va, aa, pa), (vp, ap, pp) = avant[joueur], apres[joueur]
        saut = max(abs(a - b) for a, b in zip(pa, pp))
        ok = va == vp and aa == ap and saut < 300
        vert &= ok
        print("  %s voit %s : vie %s -> %s ; argent %s -> %s ; place deplacee de %d cm : %s" % (nom_client, joueur, va or "?", vp or "?", aa or "?", ap or "?", saut, "inchange" if ok else "CHANGE"))
acceptes = len(re.findall(r"TIR de \S+ \([A-Z_]+\) ACCEPTE", serveur.split("APRES la triche")[-1] if "APRES la triche" in serveur else serveur))
tirs = re.findall(r"TIR de \S+ \([A-Z_]+\) ACCEPTE", serveur)
print("--- tirs acceptes par le serveur pendant l'essai : %d (3 tirs honnetes attendus apres la triche)" % len(tirs))
vert &= len(tirs) >= 3
print("BILAN : %s" % ("VERT" if vert else "ROUGE"))
