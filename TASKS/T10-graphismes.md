# T10 — Graphismes « dignes d'un triple A » (19/12)

> Demande du créateur (19/12) : « essaie d'améliorer les graphismes pour rendre digne d'un triple A, aide-toi de ChatGPT pour les images ».
> Cible : ses 8 images (`Saved/Claude/Style/references_createur_1311/`) et `STYLE.md` (dessin animé stylisé et mûr). Preuves : `Saved/Claude/T10/`.

## 1. Constat (photos prises en jeu à 18 h 30, 13 vues, `Saved/Claude/T10/avant/`)

Classé par effet à l'écran :

1. **Matières remplacées par du gris** : le journal du jeu écrit « missing usage flag … Default Material will be used in game » pour 97 matières (Nanite ou instances), plus 55 à corriger. Le passage à Unreal 5.9 ne les répare plus au vol. Voitures garées entièrement grises, armurerie, banque, commerces touchés.
2. **Sols en aplats** : route, trottoir et herbe (`M_HP_Sol`) n'ont aucune texture ; ils couvrent la moitié de l'écran.
3. **Joueurs en mannequin métallique** : nos tenues (TP1) ne se posent pas sur le joueur du pack FPS.
4. **Lumière** : ciel gris-violet, ombres presque noires, feuillage brun.

## 2. Méthode

- **Une chose à la fois, mesurée** (skill `ue-performance` : un changement, une mesure avant et après, jeu lancé seul) : images par seconde avant, puis après chaque étape.
- **Corriger la scène avant les réglages** (skill `ue-lighting` : « Fix the scene, not the cvars ») : d'abord les matières grises, ensuite la lumière.
- **Réglages de l'image avec leur case cochée** (skill `ue-materials-rendering` : chaque valeur a son `bOverride_`), dans `HotPointCiel.cpp` qui pose déjà l'étalonnage ; aucune matière dynamique créée à chaque image.
- **Sols** : texture peinte répétée en coordonnées du monde, deux échantillons tournés et mélangés par un bruit (« texture bombing », pour casser la répétition), variation large, relief et brillance tirés de l'image. Sources : [80.lv, texture cell bombing](https://80.lv/articles/tutorial-texture-cell-bombing-in-unreal-engine-5), [80.lv, éviter la répétition](https://80.lv/articles/how-to-avoid-noticeable-tiling-in-organic-textures-in-ue5).
- **Provenance des textures, 3 choix notés** : ChatGPT, demandé par le créateur (17/20, style maîtrisé) ; ses packs réalistes (13/20, aspect photo refusé le 13/11) ; bruit par programme, l'existant (8/20, aplats). Choix : ChatGPT.
- Budget : pas plus de 10 % d'images par seconde perdues à l'arrivée.

## 3. Étapes (toutes faites le 19/12)

- [x] A. **Matières grises** : 0 ligne « missing usage flag » (97 + 55 avant) ; `reparer_matieres.py`.
- [x] B. **Sols peints** (ChatGPT) : bitume, trottoir, dalle, bordure, pavés, herbe, rustines (`sols_textures.py`, remplace `Tools/style/creer_sols.py`). **Peinture au sol** : les passages piétons étaient à la hauteur exacte de la route et s'effaçaient ; corrigé à la source (`ouvrages.py`) et par la matière (`marquage_matiere.py`, +1,5 cm, usure).
- [x] C. **Ciel** : bleu et nuages peints (ChatGPT, `composer_nuages.py`, `nuages_matiere.py`), visibles dès la 1re image (avant : gris 12 s, le temps de charger le ciel du pack) ; lumière dorée (`Config/DefaultEngine.ini`) ; feuillage vert (`verdir_feuillage.py`).
- [x] D. **Joueurs habillés** (tenue tirée du camp, vue par tous) ; par les yeux : manches et gants sombres (`bras_matiere.py`). `HotPoint.Personnage.TenueFPS 0` rend le mannequin. **Piège** : `AlwaysTickPoseAndRefreshBones` garde la tête cachée dans le calcul et lève le coude devant l'œil en visée (`HotPointAssemblage::VueDesYeux`).
- [x] E. **Mesures** : 81 images/s à 3440×1440 (pire 1 % : 43), avant la correction des passages piétons ; dernière mesure notée : 82,6 le 13/11 ; aucune mesure prise juste avant T10. Réseau 2 joueurs, 100 ms, 1 % : FINI des deux côtés, viseur à 0,000 cm. Essais : 144 verts, 2 rouges déjà connus (`TM3.Vitres.Reseau`, `TP1.Donnees.Armes`). `test_formes.py` : 1 échec sur 21 (aire d'une boucle), fichiers non touchés par T10.
- [x] F. **Toutes les heures et la pluie** (19/12, après-midi) : le ciel peint couvre aube, couchant, nuit et pluie (teintes dans `PiloterNuagesPeints`) ; avant, aube lie-de-vin et nuages de deux styles. Photos regardées (`heures.jpg`, `Tools/graphismes/photos_heures.sh`), 4 essais `TM3.Ciel` verts. La lune et les étoiles du pack sont cachées par le ciel peint.
- [x] G. **Import des voitures** : `importer_voitures.py` pose lui-même les autorisations (plus de voitures grises après un nouvel import) ; écrit, pas essayé.

Preuves : `Saved/Claude/T10/aa1.jpg`, `aa2.jpg`, `aa3.jpg` (avant à gauche, après à droite), `joueurs.jpg`.

## 4. Note de reprise

- Skills : `ue-lighting`, `ue-materials-rendering`, `ue-performance`.
- **Pas fait** : tenue choisie à l'écran de création non reliée au joueur FPS (avec la session du lobby) ; pas de note du créateur ; un import de voitures n'a pas été relancé avec la correction ci-dessous.
- **Hors Git** : images sources (`D:\Hot Point\HorsProjet\codex_images\`) et retouches des packs (feuillage, matières) : sur le PC d'Ibrahim, relancer `Tools/graphismes/` éditeur ouvert.
- Verrous LFS tenus (voitures, sols, `MI_VN_Rustine`, `MI_VN_Peinture`) : à rendre après la fusion dans `main`.
