---
name: hotpoint-pnj-chaine-civils
description: Chaîne des civils PNJ (TRELLIS.2 → Blender → Unreal SK_Mannequin) et ses pièges découverts le 06/11
metadata:
  node_type: memory
  type: project
  originSessionId: 2230b662-f936-4192-b8ed-3dbfa0905cd0
  modified: 2026-11-06T15:58:09.089Z
---

Chaîne d'un civil (06/11, session PNJ, `TASKS/TM2-methode-civils.md` §6) : `Tools/ville_neuve/trellis2_objet.py --type 1024` (3 graines) → `Tools/pnj/choisir_graine.py` (recouvrement ≥ 0,90 ET IoU ≥ 0,85 : les « rideaux » passent le contrôle des arêtes mais pas l'IoU) → `Tools/pnj/nettoyer.py` (soudure des coutures glTF, calage des bras sur l'A-pose du mannequin, morceaux sans appui) → `Tools/pnj/poids_unreal.py` (Geometry Script Inpaint, sans écran) → `sortir_poids.py` + `etirement.py` (contrôle chiffré sans écran, mannequin témoin) → `photos_civils.py` (écran). `Tools/pnj/enchainer.sh` enchaîne en respectant la carte graphique partagée.

Pièges :
- l'import glTF de Blender laisse les points dédoublés le long des coutures de texture (7 625 morceaux) : sans soudure, l'Inpaint d'Unreal échoue (un morceau sans point apparié = système singulier) ;
- export FBX d'un Skeletal Mesh impossible sans écran (`FbxSkeletalMeshExport.cpp` prépare toujours la cuisson des matières) : passer par AnimPose + Geometry Script ;
- Interchange refuse l'image incluse dans un FBX de Blender : texture à part ;
- **TaskStop d'une tâche de fond bash ne tue pas le script bash lancé dedans (Windows)** : l'orphelin a relu le script modifié de travers et relancé une génération ; tuer aussi les processus bash (Get-CimInstance … CommandLine) ; ne jamais modifier un .sh pendant qu'il tourne ;
- une graine TRELLIS.2 peut partir en 39 M de faces (qamis, graine 7) : 40 min, carte pleine ; limite de 15 min dans enchainer.sh ;
- calage des bras : chez un civil corpulent, « point le plus loin de l'épaule » = haut de la cuisse (ballon) ; main = point le plus écarté sur le côté ; toujours regarder une superposition avec le mannequin, les chiffres moyens ne suffisent pas ;
- un moniteur `tail -f | grep | cut` reste muet (cut garde en tampon) ; un guetteur qui cherche un motif dans les lignes de commande se trouve lui-même ;
- Inpaint : Unreal coupe le maillage importé en bien plus de morceaux que Blender (146-217 contre 10-20) ; un seul morceau sans appui = échec total ; poids_unreal.py ressoude puis retire les morceaux sans appui avec le critère d'Epic refait dans Unreal (ne pas se fier au contrôle côté Blender) ;
- photos dans l'éditeur : OverrideAnimationData ne change pas l'animation d'un nœud existant (SetAnimation + SetPosition) ; le chargement de carte rappelle le tic de l'interface (état « en_chargement » d'abord) ; ne pas enregistrer une carte juste après destroy_actor.

**Why:** chaque piège a coûté un essai le 06/11. **How to apply:** relire avant de relancer la chaîne sur les 15 autres civils. Voir [[createur-methode-avant-essais]], [[hotpoint-outillage-pieges]].
