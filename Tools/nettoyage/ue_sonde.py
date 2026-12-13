import unreal
n = [m for m in dir(unreal) if m.endswith(("Toolset", "ToolSet", "Tools"))]
out = ["toolsets: " + str(n)]
for nom in n:
    if any(k in nom for k in ("Blueprint", "UMG", "Level", "Object", "Widget", "Asset")):
        c = getattr(unreal, nom)
        out.append(nom + ": " + str([m for m in dir(c) if not m.startswith("_") and m[0].islower()][:60]))
open(r"D:\Hot Point\HotPoint\Saved\Claude\Nettoyage\sonde.txt", "w", encoding="utf-8").write("\n".join(out))
