# Session Joueur (TJ1) : a quelles FAMILLES DE SON (SoundClass) et a quels groupes de sortie (Submix) appartiennent les sons du jeu ?
# Sert a savoir sur quoi un reglage de volume peut agir. Rien n'est modifie. Sortie : Saved/Claude/TJ1/classes_de_son.txt
#   .\Tools\joueur\lancer_script.ps1 -Nom lire_classes_de_son -Motif "TJ1 SON"
import io

import unreal

NL = chr(10)
registre = unreal.AssetRegistryHelpers.get_asset_registry()
par_dossier, par_classe = {}, {}
sortie = []
filtre = unreal.ARFilter(class_paths=[unreal.TopLevelAssetPath("/Script/Engine", "SoundCue"), unreal.TopLevelAssetPath("/Script/Engine", "SoundWave"),
                                      unreal.TopLevelAssetPath("/Script/MetasoundEngine", "MetaSoundSource")], package_paths=["/Game"], recursive_paths=True)
donnees = registre.get_assets(filtre)
for d in donnees:
    haut = "/".join(str(d.package_name).split("/")[:3])
    par_dossier[haut] = par_dossier.get(haut, 0) + 1
sortie.append("##### SONS PAR DOSSIER (%d)" % len(donnees))
for k, v in sorted(par_dossier.items(), key=lambda x: -x[1]):
    sortie.append("  %5d  %s" % (v, k))
# la famille de chaque son du pack du joueur et de nos dossiers (les autres packs ne sont pas charges : trop nombreux)
VOULUS = ("/Game/RPG_Engine", "/Game/HotPoint", "/Game/Sons", "/Game/Audio", "/Game/Armes", "/Game/Vehicules", "/Game/VilleNeuve")
for d in donnees:
    chemin = str(d.package_name)
    if not chemin.startswith(VOULUS):
        continue
    a = unreal.EditorAssetLibrary.load_asset(chemin)
    if a is None:
        continue
    try:
        c = a.get_editor_property("sound_class_object")
        s = a.get_editor_property("sound_submix_object")
    except Exception:
        continue
    cle = ("/".join(chemin.split("/")[:3]), c.get_path_name() if c else "(aucune)", s.get_name() if s else "(sortie par defaut)")
    par_classe[cle] = par_classe.get(cle, 0) + 1
sortie.append("##### FAMILLE ET SORTIE DES SONS (dossier | SoundClass | Submix | nombre)")
for k, v in sorted(par_classe.items(), key=lambda x: (x[0][0], -x[1])):
    sortie.append("  %s | %s | %s | %d" % (k[0], k[1], k[2], v))
classes = registre.get_assets(unreal.ARFilter(class_paths=[unreal.TopLevelAssetPath("/Script/Engine", "SoundClass"), unreal.TopLevelAssetPath("/Script/Engine", "SoundSubmix"),
                                                           unreal.TopLevelAssetPath("/Script/Engine", "SoundMix")], package_paths=["/Game"], recursive_paths=True))
sortie.append("##### FAMILLES, SORTIES ET MELANGES DU PROJET (%d)" % len(classes))
for d in sorted(classes, key=lambda d: str(d.package_name)):
    sortie.append("  %s  %s" % (str(d.asset_class_path.asset_name), str(d.package_name)))
p = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Saved/Claude/TJ1/classes_de_son.txt"
io.open(p, "w", encoding="utf-8", newline=NL).write(NL.join(sortie) + NL)
unreal.log_warning("TJ1 SON : %d sons ; %d lignes : %s" % (len(donnees), len(sortie), p))
