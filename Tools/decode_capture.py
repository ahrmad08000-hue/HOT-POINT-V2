"""Decode une capture MCP (JSON avec image base64) en fichier PNG.
Usage : python Tools/decode_capture.py <fichier_json_ou_texte> <sortie.png>
"""
import base64, json, re, sys

src, dst = sys.argv[1], sys.argv[2]
raw = open(src, "r", encoding="utf-8", errors="replace").read()
try:
    data = json.loads(raw)
    # cherche récursivement un champ "data" base64
    def trouve(o):
        if isinstance(o, dict):
            if "data" in o and isinstance(o["data"], str) and len(o["data"]) > 1000:
                return o["data"]
            for v in o.values():
                r = trouve(v)
                if r: return r
        elif isinstance(o, list):
            for v in o:
                r = trouve(v)
                if r: return r
        elif isinstance(o, str):
            try:
                return trouve(json.loads(o))
            except Exception:
                return None
        return None
    b64 = trouve(data)
except Exception:
    m = re.search(r'"data"\s*:\s*"([A-Za-z0-9+/=]+)"', raw)
    b64 = m.group(1) if m else None
if not b64:
    sys.exit("Aucune image trouvée")
open(dst, "wb").write(base64.b64decode(b64))
print("OK", dst)
