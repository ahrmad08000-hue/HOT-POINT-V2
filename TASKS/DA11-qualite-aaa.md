# DA11 — Passer au niveau AAA : diagnostic, plan, actions (02/01/2027)

Demande du créateur : « on veut vraiment bosser les graphismes » ; diagnostic, plan court / moyen / long terme, un ou deux axes, actions concrètes et leur effet.
La direction reste [DA3](DA3-charte-fortnite-robrun.md) ; la rue témoin reste [DA4](DA4-plan-graphique.md) ; les éléments notés restent [DA10](DA10-refonte-blender.md). Cette fiche ne les remplace pas : elle dit **dans quel ordre** et **avec quels réglages d'Unreal**.

Skills utilisés : `ue-lighting` (lire la configuration d'abord, vérifier chaque nom de réglage dans la source 5.9, un niveau de qualité par machine) ; `ue-performance` (mesurer, changer une chose, re-mesurer ; le premier lancement qui compile ne compte pas).

## 1 · Diagnostic (photos du 01/01, `Saved/Claude/seances/audit_0101`)

| Ce qui manque | Ce qu'on voit | Effet sur la qualité perçue |
| --- | --- | --- |
| **Ombres fines coupées** (`r.Shadow.Virtual.Enable=0`, depuis le 23/10 : plantage sous 5.8, jamais réessayé sur 5.9) | balcons, corniches, mobilier sans ombre fine ; lointain plat | très fort : tout l'écran |
| **Lancer de rayons coupé** (`r.RayTracing=False`, RTX 4080 inutilisée) et détail de Lumen coupé (`r.Lumen.TraceMeshSDFs=0`) | peu d'ombre sous les stores, les voitures, dans les coins ; vitres et peintures sans vrais reflets | très fort |
| **Nuit** | chaussée noire, lampadaires qui n'éclairent presque pas, sans ombres | fort |
| **Intérieurs** | commissariat : plafond brûlé, sol bleu, aucun meuble | fort |
| **Rue vide** (constaté aux Halles : 1 passant sur une dizaine marche, personne devant le commissariat) | aucune voiture garée, trottoirs nus | très fort : c'est la première différence avec GTA, Watch Dogs, Spider-Man |
| Sol, herbe, arbres | herbe = plan vert ; le même arbre répété ; trottoir uni | moyen |
| Personnages | modèles réalistes sombres dans une ville dessinée ; gestes raides (remarque du créateur) | moyen à fort |
| Effets (tir, impacts, pluie, fumée) | pauvres | moyen |

Non examiné cette fois : son, menus, sensations au tir et au volant (ils ont leurs fiches et les notes du créateur).

## 2 · Les deux axes retenus

1. **Lumière et rendu** : touche chaque image, sans refaire un seul objet, et la machine a la réserve.
2. **Vie de la rue** : ce qui sépare le plus nos rues de celles des jeux connus.

## 3 · Plan

### Court terme — lumière
| N° | Action concrète | Pourquoi | Effet attendu |
| --- | --- | --- | --- |
| L1 | Ombres virtuelles : `r.Shadow.Virtual.Enable=1`, après 10 lancements sans plantage | ombre précise à toute distance, jusqu'aux barreaux des balcons | relief des façades |
| L2 | Lancer de rayons : `r.RayTracing=True`, `r.Lumen.HardwareRayTracing=1` ; Lumen logiciel gardé pour les niveaux de qualité bas | Lumen suit la vraie géométrie au lieu d'un champ de distance grossier | profondeur, reflets |
| L3 | MegaLights (`r.MegaLights.EnableForProject=1`) : lampadaires et devantures avec ombres à coût fixe | des dizaines de lampes la nuit | une vraie nuit de ville |
| L4 | Commissariat : luminaires, exposition intérieure | lieu où le joueur passe | plus de « salle vide » |
| L5 | Nuit : flaques de lumière au sol, reflets sous la pluie | lisibilité et ambiance | nuit jouable et belle |

### Moyen terme — vie de la rue
| N° | Action | Pourquoi | Effet |
| --- | --- | --- | --- |
| V1 | Passants qui marchent : trouver pourquoi presque tous restent plantés, puis densité par quartier | une rue vide lit comme une maquette | le plus grand saut |
| V2 | Voitures garées le long des bordures (copies sans physique, modèles du jeu) | peu coûteux, très visible | ville habitée |
| V3 | Mobilier fait dans Blender par MCP : terrasses, bancs, poubelles, jardinières (remplace les objets en boîte) | échelle et détail au niveau des yeux | finition |
| V4 | Herbe en touffes, trois silhouettes d'arbres par essence | parcs aujourd'hui plats | nature crédible |
| V5 | Vitrines à profondeur | 180 boutiques visibles à pied | rues riches |

### Long terme
Personnages à la charte DA3 et réactions ; effets Niagara (tir, impacts, étincelles, pneus, pluie) ; passe de son ; niveaux de qualité et mesures sur version empaquetée (à 80–90 % de construction, DA4 §5).

## 4 · Essai des réglages de lumière (avant d'installer)

Quatre versions, mêmes six vues, même lancement : **A** aujourd'hui · **B** ombres virtuelles · **C** lancer de rayons · **D** les deux avec MegaLights.
Outil : `Tools/joueur/seance_photos.py` (`HP_SEANCE_CVARS`, `HP_SEANCE_ARGS`) ; images dans `Saved/Claude/DA11`.

### Où on en est (02/01, 00 h 45 ; arrêt demandé par le créateur)

| Version | État | Image aux Halles, jour | Centre, nuit |
| --- | --- | --- | --- |
| A, aujourd'hui | photographiée et mesurée (`Saved/Claude/DA11/vue_A_avant.jpg`, `seances/DA11_A`) | 8,7 ms (carte graphique 7,6) | 6,0 ms (5,1) |
| B, C, D | **pas jugées** : aucune photo | — | — |

Mesures en 1920 × 1080 sans fenêtre, RTX 4080. Le premier lancement avec `r.RayTracing=True` a tourné plusieurs minutes, lancer de rayons et MegaLights allumés, sans plantage ; coupé avant sa photo. **Rien n'est changé dans les réglages du jeu.**

### À reprendre

1. `python -I -B Tools/graphismes/essai_rendu/seances.py <dossier>`, puis le lancement de préparation et la séance `rendu_RT` (mode d'emploi en tête de `seances.py`).
2. Comparer A à D côte à côte, noter, installer la meilleure ; mesurer avec `essai_rendu/lire_csv.py`.
3. 10 lancements sans plantage avant de garder les ombres virtuelles (`Jouer.bat` et `seance_photos.py` les coupent aussi).
4. Puis L4 (commissariat), L5 (nuit), et l'axe « vie de la rue ».

**Blender** : le connecteur officiel est installé côté Claude Code, mais Blender 5.3 n'a pas son module, et le connecteur ne trouve pas `blender.exe` (variable `BLENDER_PATH`). Module : dans Blender, Préférences → Get Extensions → Repositories, ajouter `https://lab.blender.org/`, puis installer « MCP ». En attendant, `Tools/mcp_blender.py` (dépôt communautaire) marche.
