"""ANCIEN OUTIL (remplacé le 29/11 par Tools/enregistrer.py). Gardé pour les fiches anciennes : il traduit l'ancienne forme
  python -I -B Tools/ville_neuve/enregistrer.py "message" --seulement=a,b [--pousser]
en
  python -I -B Tools/enregistrer.py "message" a b [--pousser]
Sans --seulement, il refuse : on donne toujours ses fichiers."""
import os
import subprocess
import sys

OUTIL = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "enregistrer.py")
args = sys.argv[1:]
seulement = next((a.split("=", 1)[1] for a in args if a.startswith("--seulement=")), "")
if not args or args[0].startswith("--") or not seulement:
    raise SystemExit(__doc__)
chemins = [c.strip() for c in seulement.split(",") if c.strip()]
suite = ["--pousser"] if "--pousser" in args else []
print("(ancien outil : passe par Tools/enregistrer.py)")
sys.exit(subprocess.run([sys.executable, "-I", "-B", OUTIL, args[0], *chemins, *suite]).returncode)
