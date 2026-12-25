"""25/12 : envoie un script Python à un éditeur Unreal ouvert, par son serveur MCP, sur le port de son choix.

Utile quand deux Unreal tournent : lancer l'éditeur avec -ModelContextProtocolPort=18770, puis
  python -I -B Tools/mcp_unreal.py 18770 "D:/Hot Point/HorsProjet/AtelierVille/HotPoint" script.py
Le deuxième argument est le projet attendu : si l'éditeur au bout du port en a ouvert un autre, rien n'est exécuté.
Rend la main tout de suite ; le résultat se lit dans le journal de l'éditeur.
"""
import json
import sys
import urllib.request

port, projet, script = int(sys.argv[1]), sys.argv[2].replace("\\", "/").rstrip("/") + "/", open(sys.argv[3], encoding="utf-8").read()
URL, session = f"http://127.0.0.1:{port}/mcp", {}


def envoyer(methode, params, ident=None, delai=30):
    corps = dict(jsonrpc="2.0", method=methode, params=params)
    if ident is not None:
        corps["id"] = ident
    entetes = {"Content-Type": "application/json", "Accept": "application/json, text/event-stream", **session}
    r = urllib.request.urlopen(urllib.request.Request(URL, json.dumps(corps).encode(), entetes), timeout=delai)
    if r.headers.get("Mcp-Session-Id"):
        session["Mcp-Session-Id"] = r.headers["Mcp-Session-Id"]
    return r.read().decode("utf-8", "replace")


garde = ("import unreal\n_r = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())\n"
         f"assert _r.lower() == {projet.lower()!r}, 'autre projet ouvert : ' + _r\n")
print(envoyer("initialize", dict(protocolVersion="2025-06-18", capabilities={}, clientInfo=dict(name="hotpoint", version="1")), 1)[:200])
envoyer("notifications/initialized", {})
try:
    print(envoyer("tools/call", dict(name="call_tool", arguments=dict(
        toolset_name="editor_toolset.toolsets.python_scripting.PythonScriptingTools", tool_name="execute_python",
        arguments=dict(script=dict(language="Python", content=garde + script)))), 2, 15)[:1500])
except TimeoutError:
    print("envoyé, en cours")
