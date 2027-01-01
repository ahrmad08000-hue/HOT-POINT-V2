"""02/01 : à passer à un Blender avec fenêtre (--python) pour qu'il accepte le serveur MCP du dépôt ahujasid/mcp-for-blender,
sans rien installer ni changer dans les préférences : le module (addon.py, laissé hors du jeu dans HorsProjet) est chargé pour cette
fenêtre seulement. Collecte de données : non (réglage d'origine du module ; le serveur la coupe aussi)."""
import importlib.util
import os

import bpy

CHEMIN = "D:/Hot Point/HorsProjet/mcp-for-blender/addon.py"
os.environ["DISABLE_TELEMETRY"] = "true"
spec = importlib.util.spec_from_file_location("mcp_for_blender_addon", CHEMIN)
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)
module.register()
print("[mcp] module chargé :", os.path.getsize(CHEMIN), "octets")
