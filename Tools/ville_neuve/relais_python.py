"""Relais Python pour l'éditeur OUVERT (10/12, session Développement) : le MCP d'Unreal 5.8 n'exécute pas de Python libre.
Lancé au démarrage de SON éditeur seulement :  UnrealEditor.exe HotPoint.uproject -ExecCmds="py <ce fichier>"
Toutes les secondes, si Saved/Claude/relais/commande.py existe : il l'exécute dans l'éditeur, écrit la sortie (ou l'erreur) dans
resultat.txt, puis efface la commande. Rien d'autre ; s'arrête avec l'éditeur.
"""
import io
import os
import time
import traceback
from contextlib import redirect_stdout

import unreal

DOSSIER = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "Claude", "relais")
os.makedirs(DOSSIER, exist_ok=True)
COMMANDE = os.path.join(DOSSIER, "commande.py")
RESULTAT = os.path.join(DOSSIER, "resultat.txt")
_dernier = [0.0]
_espace = {"unreal": unreal}


def _tic(_dt):
    if time.time() - _dernier[0] < 1.0:
        return
    _dernier[0] = time.time()
    if not os.path.exists(COMMANDE):
        return
    with open(COMMANDE, encoding="utf-8") as f:
        code = f.read()
    os.remove(COMMANDE)
    sortie = io.StringIO()
    try:
        with redirect_stdout(sortie):
            exec(compile(code, COMMANDE, "exec"), _espace)
        texte = "OK\n" + sortie.getvalue()
    except Exception:
        texte = "ERREUR\n" + sortie.getvalue() + traceback.format_exc()
    with open(RESULTAT + ".tmp", "w", encoding="utf-8") as f:
        f.write(texte)
    os.replace(RESULTAT + ".tmp", RESULTAT)


unreal.register_slate_post_tick_callback(_tic)
unreal.log("RELAIS PYTHON pret : " + DOSSIER)
