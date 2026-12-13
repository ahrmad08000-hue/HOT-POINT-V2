# Session Joueur (TJ1, 16/11) : BILAN CHIFFRE des sequences filmees par controle_corps_images.py (hors d'Unreal).
#   python -I -B Tools\joueur\bilan_reception.py corps_cadence2 [journal_seul.log]
# Pour chaque sequence : la tete au repos (1re image), l'instant du contact (1re image au sol apres le saut), la pose de la derniere
# image en l'air (tete et pieds par rapport au centre du joueur), et l'instant ou le joueur est de nouveau DEBOUT (tete revenue a moins
# de 4 cm de sa hauteur de repos, et qui y reste). Puis les mesures en temps vrai (recharge, tir, mise en joue) et les sauts du journal.
import io
import os
import re
import sys

RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
dossier = sys.argv[1] if len(sys.argv) > 1 else "corps_images"
journal = os.path.join(RACINE, "Saved", "Claude", "TJ1", dossier, sys.argv[2] if len(sys.argv) > 2 else "journal_seul.log")
texte = io.open(journal, encoding="utf-8", errors="ignore").read()
MOTIF = re.compile(r"TJ1 IMAGES : image (\d+) \| ([^|]+?) \| ([0-9.]+) s \| hauteur (-?[0-9.]+) cm \| vitesse verticale (-?[0-9.]+) cm/s"
                   r"(?: \| tete (-?[0-9.]+) cm \| pied gauche (-?[0-9.]+) cm \| pied droit (-?[0-9.]+) cm)?")
series = {}
for m in MOTIF.finditer(texte):
    series.setdefault(m.group(2), []).append(dict(n=int(m.group(1)), t=float(m.group(3)), h=float(m.group(4)), v=float(m.group(5)),
                                                  tete=float(m.group(6)) if m.group(6) else None,
                                                  pg=float(m.group(7)) if m.group(7) else None, pd=float(m.group(8)) if m.group(8) else None))
print("--- sequences (%s)" % journal)
for nom, im in series.items():
    h0, repos = im[0]["h"], im[0]["tete"]
    decolle = next((k for k, x in enumerate(im) if x["h"] > h0 + 5.0), None)
    if decolle is None:
        print("%-46s : pas de saut vu" % nom)
        continue
    contact = next((k for k in range(decolle, len(im)) if abs(im[k]["v"]) < 1.0 and im[k]["h"] <= h0 + 2.0), None)
    if contact is None:
        print("%-46s : pas de contact dans la serie" % nom)
        continue
    avant = im[contact - 1]
    ligne = "%-46s : contact a %.2f s (image %d)" % (nom, im[contact]["t"], im[contact]["n"])
    if repos is None:
        print(ligne + " | pose non chiffree")
        continue
    ligne += " | derniere image en l'air : tete %.0f, pieds %.0f et %.0f" % (avant["tete"], avant["pg"], avant["pd"])
    bas = min(x["tete"] for x in im[contact:])
    debout = None
    for k in range(contact, len(im)):
        if all(x["tete"] >= repos - 4.0 for x in im[k:k + 4]) and len(im[k:k + 4]) == 4:
            debout = k
            break
    if debout is None:
        ligne += " | repos %.0f, au plus bas %.0f | PAS DEBOUT a la fin de la serie (%.2f s, tete %.0f)" % (repos, bas, im[-1]["t"], im[-1]["tete"])
    else:
        ligne += " | repos %.0f, au plus bas %.0f | DEBOUT a %.2f s : %.2f s apres le contact" % (repos, bas, im[debout]["t"], im[debout]["t"] - im[contact]["t"])
    print(ligne)
print("--- mesures en temps vrai")
for m in re.finditer(r"TJ1 IMAGES : (MESURE \|[^\r\n]*|corps anime[^\r\n]*)", texte):
    print("  " + m.group(1)[:230])
print("--- accord de la recharge et sauts ecrits par le jeu")
for m in re.finditer(r"Joueur de la base : (recharge de [^\r\n]*)", texte):
    print("  " + m.group(1)[:200])
for m in re.finditer(r"TJ1 CORPS \(([^)]+)\) : (SAUT de [^\r\n]*)", texte):
    print("  %s : %s" % (m.group(1), m.group(2)[:260]))
