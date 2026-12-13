# Script Unreal (lecture seule) : quels paquets de Content/Plugins sont atteignables depuis NOTRE jeu.
# Graines = paquets cités exactement dans Source/Data/Config + nos dossiers (pas les packs ni les cartes d'essai).
# Sortie : Saved/Claude/Nettoyage/atteignables.txt, tous_paquets.txt. Lancé par lancer_unreal_script.py ue_atteignables.
import os
import re
import unreal

RACINE = "D:\\Hot Point\\HotPoint"
SORTIE = RACINE + "\\Saved\\Claude\\Nettoyage"
SAUT = chr(10)
os.makedirs(SORTIE, exist_ok=True)

ar = unreal.AssetRegistryHelpers.get_asset_registry()
ar.search_all_assets(True)
ar.wait_for_completion()
tous = set(str(p.package_name) for p in ar.get_all_assets())

RX = re.compile(r"/(?:Game|NarrativePro|DriftVehicleKit|DVKPresentation)/[A-Za-z0-9_./\-]+")
EXT = (".h", ".cpp", ".cs", ".csv", ".ini", ".json", ".uproject", ".uplugin")
graines = set()
for sous in ("Source", "Data", "Config", "Plugins\\DriftVehicleKit\\Source", "Plugins\\DVKPresentation\\Source", "Plugins\\NarrativePro\\Source"):
    for rep, _, fs in os.walk(os.path.join(RACINE, sous)):
        for f in fs:
            if not f.lower().endswith(EXT):
                continue
            try:
                t = open(os.path.join(rep, f), encoding="utf-8", errors="replace").read()
            except OSError:
                continue
            for m in RX.finditer(t):
                s = m.group(0).rstrip("./-")
                if s in tous:
                    graines.add(s)
                elif "." in s and s.split(".")[0] in tous:
                    graines.add(s.split(".")[0])

NOS = ("/Game/VilleNeuve/", "/Game/Donnees/", "/Game/Joueur/", "/Game/Sac/", "/Game/Interieurs/", "/Game/PNJ/", "/Game/Personnages/",
       "/Game/Vehicules/", "/Game/Armes/", "/Game/Police/", "/Game/Prison/", "/Game/HotPoint/", "/Game/Commerces/", "/Game/Widgets/",
       "/Game/Input/", "/Game/Indices/", "/Game/Misc/", "/Game/World/", "/Game/Collections/", "/Game/Blueprints/", "/Game/Vehicles/",
       "/Game/__ExternalActors__/VilleNeuve/", "/Game/__ExternalObjects__/VilleNeuve/", "/Game/Fab_VilleNeuve/",
       "/NarrativePro/", "/DriftVehicleKit/", "/DVKPresentation/")
EXCLUS = ("/Tests/", "_Essai", "/Game/Maps/", "/Game/StyleTest/", "/Game/ThirdPerson/", "/Game/Variant_", "/Pro/Demo/")
for t in tous:
    if t.startswith(NOS) and not any(x in t for x in EXCLUS):
        graines.add(t)

# ce que les sessions demandent de garder (Saved/Claude/Nettoyage/garder/*.txt : /Game/... ou Content/..., dossier ou fichier)
GARDER = os.path.join(SORTIE, "garder")
demandes = []
if os.path.isdir(GARDER):
    for f in os.listdir(GARDER):
        if f.lower().endswith(".txt"):
            for l in open(os.path.join(GARDER, f), encoding="utf-8-sig", errors="replace"):
                l = l.split("#")[0].strip().strip("`").replace(chr(92), "/").rstrip("/")
                if not l:
                    continue
                if l.startswith("Content/"):
                    l = "/Game/" + l[len("Content/"):]
                l = re.sub(r"\.(uasset|umap|uexp|ubulk)$", "", l).split(".")[0]
                if l.startswith("/"):
                    demandes.append(l)
n_avant = len(graines)
for t in tous:
    for d in demandes:
        if t == d or t.startswith(d + "/") or t.startswith(d + "_") and "/" not in t[len(d):]:
            graines.add(t)
            break
unreal.log("NETTOYAGE demandes à garder : %d lignes, %d paquets ajoutés" % (len(demandes), len(graines) - n_avant))

opts = unreal.AssetRegistryDependencyOptions(include_soft_package_references=True, include_hard_package_references=True,
                                             include_searchable_names=False, include_soft_management_references=False,
                                             include_hard_management_references=False)
vus = set(graines)
file = list(graines)
while file:
    p = file.pop()
    try:
        deps = ar.get_dependencies(p, opts) or []
    except Exception:
        continue
    for d in deps:
        d = str(d)
        if d not in vus and d in tous:
            vus.add(d)
            file.append(d)
for nom, ens in (("graines", graines), ("atteignables", vus), ("tous_paquets", tous)):
    open(SORTIE + "/" + nom + ".txt", "w", encoding="utf-8").write(SAUT.join(sorted(ens)))
unreal.log("NETTOYAGE graines %d, atteignables %d sur %d" % (len(graines), len(vus), len(tous)))
