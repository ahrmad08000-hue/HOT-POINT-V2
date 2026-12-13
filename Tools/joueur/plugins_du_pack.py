# Session Joueur (TJ1), revue du chef point 5 : QUELS PLUGINS DU MOTEUR le joueur du pack demande-t-il vraiment ? (hors Unreal)
# Les 13 plugins ajoutes au .uproject pour le pack sont chacun reconnus par le nom de leurs modules, que les assets citent en clair
# (« /Script/<Module> ») quand ils s en servent. On compte, dans NOTRE copie du pack, les fichiers qui citent chaque plugin.
#   python -I -B Tools/joueur/plugins_du_pack.py [dossier a lire, par defaut Content/RPG_Engine]
# Un plugin cite par aucun fichier peut etre retire du .uproject ; un plugin cite reste (retirer un plugin cite casse le chargement).
import os
import sys

ICI = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
DOSSIER = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ICI, "Content", "RPG_Engine")
PLUGINS = {
    "AnimationLocomotionLibrary": ["AnimationLocomotionLibraryRuntime", "AnimationLocomotionLibraryEditor"],
    "AnimationWarping": ["AnimationWarpingRuntime"],
    "Chooser": ["/Script/Chooser", "/Script/ProxyTable"],
    "ConsoleVariables": ["ConsoleVariablesEditorRuntime", "ConsoleVariablesEditor"],
    "ContextualAnimation": ["/Script/ContextualAnimation"],
    "HairStrands": ["/Script/HairStrandsCore", "/Script/HairStrandsRuntime", "/Script/HairStrandsDeformer"],
    "HairStrandsMutable": ["/Script/HairStrandsMutable"],
    "MotionTrajectory": ["/Script/MotionTrajectory"],
    "MotionWarping": ["/Script/MotionWarping"],
    "MotoSynth": ["/Script/MotoSynth"],
    "Mutable": ["/Script/CustomizableObject", "/Script/MutableRuntime", "/Script/MutableTools"],
    "PoseSearch": ["/Script/PoseSearch"],
    "RigLogic": ["/Script/RigLogicModule", "/Script/RigLogicLib"],
}
motifs = {n: [m.encode("ascii") for m in ms] for n, ms in PLUGINS.items()}
compte = {n: 0 for n in PLUGINS}
exemples = {n: [] for n in PLUGINS}
fichiers = 0
for racine, _, noms in os.walk(DOSSIER):
    for nom in noms:
        if not nom.lower().endswith((".uasset", ".umap")):
            continue
        fichiers += 1
        try:
            with open(os.path.join(racine, nom), "rb") as f:
                # les noms cites sont dans la table des noms, au debut du fichier : 2 Mo suffisent et gardent la lecture courte
                tete = f.read(2 * 1024 * 1024)
        except OSError:
            continue
        for n, ms in motifs.items():
            if any(m in tete for m in ms):
                compte[n] += 1
                if len(exemples[n]) < 3:
                    exemples[n].append(os.path.relpath(os.path.join(racine, nom), DOSSIER).replace(os.sep, "/"))
print("%d fichiers lus dans %s" % (fichiers, DOSSIER))
for n in sorted(PLUGINS):
    print("%-28s %5d fichier(s)  %s" % (n, compte[n], " ; ".join(exemples[n])))
print("SANS AUCUNE CITATION : " + (", ".join(sorted(n for n in PLUGINS if compte[n] == 0)) or "aucun"))
