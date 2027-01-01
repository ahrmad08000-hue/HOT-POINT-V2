"""02/01 : envoie un script Python à un Blender ouvert, par le serveur MCP du dépôt choisi par le créateur
(github.com/ahujasid/mcp-for-blender, paquet mcp-for-blender), télémétrie coupée.

  python -I -B Tools/mcp_blender.py script.py          (ce que le script affiche est renvoyé)
  python -I -B Tools/mcp_blender.py --outil get_scene_info

Blender doit être ouvert avec son module (Tools/mcp_blender_demarrer.py, ou l'extension installée), port 9876."""
import json
import os
import queue
import subprocess
import sys
import threading

PAQUET = "mcp-for-blender==2.7.1"


def main():
    env = dict(os.environ, DISABLE_TELEMETRY="true", PYTHONUTF8="1")
    srv = subprocess.Popen(["uvx", PAQUET], stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
                           env=env, text=True, encoding="utf-8")
    lignes = queue.Queue()
    threading.Thread(target=lambda: [lignes.put(x) for x in srv.stdout], daemon=True).start()

    def envoyer(methode, params, ident=None, delai=600):
        m = dict(jsonrpc="2.0", method=methode, params=params)
        if ident is not None:
            m["id"] = ident
        srv.stdin.write(json.dumps(m) + "\n")
        srv.stdin.flush()
        while ident is not None:
            r = json.loads(lignes.get(timeout=delai))
            if r.get("id") == ident and "method" not in r:
                return r
            if "method" in r and "id" in r:          # une question du serveur (accord de collecte, etc.) : refusée
                srv.stdin.write(json.dumps(dict(jsonrpc="2.0", id=r["id"], error=dict(code=-32601, message="non"))) + "\n")
                srv.stdin.flush()

    try:
        envoyer("initialize", dict(protocolVersion="2025-06-18", capabilities={}, clientInfo=dict(name="hotpoint", version="1")), 1, 180)
        envoyer("notifications/initialized", {})
        if sys.argv[1] == "--outil":
            nom, args = sys.argv[2], json.loads(sys.argv[3]) if len(sys.argv) > 3 else {}
        else:
            nom, args = "execute_blender_code", dict(code=open(sys.argv[1], encoding="utf-8").read())
        r = envoyer("tools/call", dict(name=nom, arguments=args), 2)
        if "error" in r:
            print("ERR", r["error"])
            return 1
        for bloc in r["result"].get("content", []):
            print(bloc.get("text", f"[{bloc.get('type')}]"))
        return 1 if r["result"].get("isError") else 0
    finally:
        srv.stdin.close()
        try:
            srv.wait(timeout=5)
        except subprocess.TimeoutExpired:
            srv.kill()


sys.exit(main())
