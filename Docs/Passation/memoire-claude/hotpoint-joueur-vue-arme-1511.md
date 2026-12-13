---
name: hotpoint-joueur-vue-arme-1511
description: "Joueur à pied (pack RPG_Engine) — menu du pack de menus en service, et leçons sur la vue et l'arme (ne jamais lier la caméra à la tête ou aux mains du pack)"
metadata:
  node_type: memory
  type: project
  originSessionId: 2396645b-a0e9-4a3f-ad3d-f0352a65b9fd
  modified: 2026-11-15T13:33:07.677Z
---

Session Joueur (fiche TASKS/TJ1-joueur-rpg-engine.md), état au 15/11/2026 (paliers 99d94af1c, ef46721e0 puis d4f25efe2, branche agent/claude/TM3-ville-neuve).

- Le menu ÉCHAP est celui du pack de menus du créateur (Content/UltimateMenu, hors Git), relié à nos réglages par Source/HotPoint/UI/HotPointMenusPack ; une seule source des valeurs (HotPointReglages, HotPointTouches). Notre page faite à la main est retirée. La pause du 14/11 est terminée.
- Les poses d arme du pack sont faites pour etre vues de l exterieur : en visee le canon pointe a 6-7 degres du regard, l arme est basse et tourne autour du buste.
- Regle retenue (palier d4f25efe2, UHotPointChampDeVision) : L OEIL EST UN POINT FIXE DU CORPS (166 cm au-dessus des pieds, 118 accroupi) et L ARME VIENT A L OEIL par un deplacement rigide du corps visible du joueur local (composant Body, qui porte l arme ; CharacterMesh0, cache, garde les boites de touche). Pas d IK, pas de Blueprint d animation. Un premier jet qui amenait l oeil a l arme a ete refuse par le chef (la vue descendait en visee, la camera partait jusqu a 43 cm en avant).
- L animation du pack fait plonger la tete de 28 cm a chaque depart de course et bouger les mains de 18 cm en recharge : ne jamais lier la camera a la tete ni aux mains.
- Le « mode premiere personne » du pack (ABP_FP_Mode, SK_Mannequin_Arms) ne sert qu a ses lunettes : une animation de fusil au repos, rien d autre.
- Outils : Tools/joueur/controle_visee.py (jeu sans fenetre), verdict_visee.py (VERT/ROUGE par critere du chef), planche_reference.ps1 (planche sans bandes ; les images de jeux du commerce ne sont pas recopiees, seulement leurs proportions tracees).

- 5e essai du createur (15/11) : 19/20 ; pistolet 19,5/20 (NE PLUS Y TOUCHER) ; fusil 14/20 (« seulement un point rouge dans le viseur, pas dans l ecran ; pas stable »). Corrige au palier 0a8a5b46b : plus rien sur l ecran en visee, un seul point rouge sur la vitre (styler_pack_17_point_rouge.py ; la matiere du pack lit une texture ou ce qui brille est BLANC et OPAQUE), oeil cale sur l axe optique par mesure sur l image (mesurer_point.py, fond de ciel). Ce qui faisait « pas stable » : deux reticules qui ne coincidaient pas.
- Table du tir (regle du 15/11) : tir et recharge permis en saut simple ; en double saut le tir n est interdit que 0,30 s a partir de l impulsion (etiquette HotPoint.ImpulsionDoubleSaut posee par le code, regler_pack_13).
- NE JAMAIS remplacer Content/RPG_Engine sans creneau donne par le chef : le createur peut lancer Tools/Jouer.bat a tout moment (recopie du 15/11 a 15 h 28 annulee, jeu brut montre 6 minutes). Garde : Saved/Claude/TJ1/GEL_PACK.txt fait refuser le lancement ; Tools/joueur/recopie_restaurer.ps1 -Attendre remet la copie mise de cote.

**Why:** le créateur a noté 15/20 quatre fois sur la visée (« l'arme n'est pas droite », « pas de façon naturelle ») ; une mesure « réticule au centre » ne voyait pas le défaut.

**How to apply:** avant de présenter une vue d'arme, regarder les captures (arme vue de derrière, canon sur l'axe) et mesurer la place de l'œil image par image en marche, course et recharge (Tools/joueur/controle_visee.py). Voir [[createur-verdict-conduite-style]] et [[hotpoint-outillage-pieges]].
