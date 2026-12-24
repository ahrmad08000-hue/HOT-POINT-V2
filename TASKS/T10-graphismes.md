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

## 5. Rendu cartoon de la ville existante (20/12/2026)

- **Vérifié en jeu** — ciel, sols, végétation, ombres et lumière des salons. Le niveau 2 est actif au démarrage. F8 fait défiler les niveaux 3, 0, 1 et 2. Le niveau 0 coupe le filtre et conserve les nouvelles matières et la lumière.
- **Preuves** — comparatif local `Saved/Claude/T10/comparatif_cartoon.html`, 12 captures en jeu et 14 tests Unreal réussis dans `Saved/Claude/T10/verification_cartoon_final.log`.
- **Intégration** — `Config/DefaultGame.ini` inclut les matières de `/Game/HotPoint/Style` dans les données à préparer pour la distribution. Les huit PNG de `Data/Images/` sont locaux, hors Git. Originaux conservés dans `Saved/Claude/T10/avant_cartoon_*.png`.
- **Budget** — 1 816 crédits indiqués par ElevenLabs pour les huit illustrations du titre, des salons et des chargements. Détail dans `Docs/Licences/LISTE.md`.
- **Limites** — géométrie des personnages et des véhicules inchangée. Restent à valider le ressenti du créateur, la version distribuable et les droits des illustrations avant diffusion.


## 20/12/2026 — Première passe sur les interfaces de POINT CHAUD

- Menu principal à gauche de la poursuite, sélection jaune et pause assortie. Illustration d’ouverture conservée.
- Au volant, compteur Slate lié à la voiture, régime, rapport et nitro. Décompte sous la boussole, rappel de descente masqué dès 12 km/h. Un seul avertissement de repérage à la fois.
- Marché en liste, objet agrandi et solde près de l’achat. Après relecture indépendante, validation sécurisée au changement de page, raccourcis droite/gauche et capitales accentuées corrigés.
- Compilation HotPointEditor Win64 Development réussie. 33 tests Unreal réussis dont TL3.NavigationMarche et T86.Couverture dans Saved/Claude/T10/tests_interface_final.log.
- Avec le compteur réel dans le test, le HUD au départ couvre 7,31 % en 1920 × 1080 et 5,42 % en 3440 × 1440. En conduite courante, 6,28 % et 4,64 %.
- Comparatif local Saved/Claude/T10/interfaces_avant_apres.html, six paires de captures en jeu. Trajets différents à vitesse et décompte identiques.
- Limites de cette passe, les aperçus du marché utilisent les icônes 2D existantes. Restent les modèles et les matières, la vérification à la manette physique et le test de la version distribuable.
- Budget supplémentaire de cette passe, 0 crédit ElevenLabs.


## 21/12/2026 — Centre et quais, première passe sur la carte existante

- Dans HotPointCiel.cpp, repères soleil et vagues, noms de résidences espacés de 55 m par nom, lanternes, plantations, châssis et présentoirs selon les pièces déjà placées. Aucun changement de terrain ou de réseau routier.
- Décor local sans collisions, sans effet sur la navigation. Les groupes d’objets utilisent les modèles du projet. Les pièces de façade sont incluses dans DefaultGame.ini. HotPoint.Ville.Facades à 0 avant chargement désactive ces ajouts.
- Relecture indépendante suivie de corrections sur les appuis hauts, les doublons des plaques et le lierre. Le verre reste très lumineux sous certains angles.
- Saved/Claude/T10/atlas_ville.html réunit 12 comparaisons de 9 jeux avec liens et crédits. Les références en ligne sont réservées à l’étude. Les propositions de carte, de conduite et de santé sont à tester.
- Vérification dans la ville existante, 5 cadrages jour et pluie, 10 captures finales en 1920 × 1080. Au crépuscule le premier essai précède la reprise des vitrines. Journal capture_facades_final.log.
- Compilation HotPointEditor Development réussie et 25 tests Unreal passés dans tests_facades_final.log. La couverture visuelle des façades a été vérifiée sur les captures.
- Prochaines priorités, volumes de toiture, vues sur le fleuve et relief. Mesurer le coût sur les cartes graphiques visées et vérifier la version distribuable avant validation.
- Budget supplémentaire de cette passe, 0 crédit ElevenLabs.

## 24/12/2026 — Claude : suite de la liste de Codex (toits, bord de l'eau)

Skills utilisés : `ue-testing-debugging` (essai qui décrit la règle, attentes alignées sur les réglages voulus) ; `ue-mcp` (lecture seule d'abord, `appliquer_moulures.lancer(False)`, puis écriture ; travail précédent enregistré avant).

- **Moulures en l'air (vue 50)**. Cause : sur les lots en pointe, `Batiments_VilleNeuve.csv` décrit un rectangle, pas le vrai mur. Défaut du 13/11, pas de Codex. Règle unique `reliefs.avec_mur` : pas de mur derrière, pas de moulure ; appelée aussi par `construire.reliefs` (une reconstruction ne les remet pas ; ce chemin n'a pas été lancé). Carte : 41 corniches et 9 bandeaux ôtés, 1 111 moulures gardées. Outil : `appliquer_moulures.py`.
- **Panneaux d'ardoise (vue 34) : fausse alerte.** L'appareil photo était à l'intérieur du comble. Du dehors (vue 56), les toits sont fermés.
- **Berges** : `rives.py`, un seul acteur `VN_Rives` (le supprimer rend la carte d'avant) sur 3,8 km de pelouse : 138 massifs, 408 arbustes, 73 bancs tournés vers l'eau, 91 arbres ; la moitié du bord reste ouverte. Boîtes invisibles pour les troncs et les bancs ; les arbustes se traversent. Modèles déjà dans le projet.
- **Mesure au bord de mer** (3440 × 1440, 1 505 images après chauffe) : avec 87 images/s (pire 1 % : 76), carte graphique 10,8 ms ; sans 84 (79), 10,6 ms. Écart dans le bruit. `mesurer_fps.py` accepte `TM3_FPS_VUE` et `TM3_FPS_CACHER`.
- Preuves regardées : `Saved/Claude/TM3/photos_jeu/*_apres2412.png` et `*_apres2412b.png` (vues 42, 50, 54 à 57).
- **Pas fait** : relief des montagnes, pignons nus (vue 50), grande pelouse de la marina encore vide au milieu, coût sur d'autres cartes graphiques, version distribuable. Pas vérifié : une voiture contre les nouveaux arbres et bancs, la nuit et la pluie sur les berges. Pas de note du créateur.
- **Essais** : `TM3.Casse`, `TM3.Ciel`, `TM3.Reseau`, `T06a.Pose`, `T06a.Reperes` verts ; `test_outils.py`, `test_rues.py` verts. Rouges d'avant, identiques sur la version précédente : `TM3.Vitres.Reseau`, `test_packs.py` (2), `test_decalques.py` (1), `test_vitrines.py` (module `ambiance_vitrines` introuvable).

## 24/12/2026, soir — Claude : « Finir la ville » (murs de côté, pelouse du bord de mer, montagnes)

Skills appliqués : `ue-mcp` (écriture par l'éditeur ouvert, un acteur par ajout, enregistré seul), `ue-testing-debugging` (preuve par rayon avant de corriger, témoin sans obstacle dans l'essai de choc).

- **Murs de côté** (`pignons.py`, acteur `VN_Pignons`) : le kit laisse toujours ses côtés droit et gauche aveugles. 263 côtés dégagés sur 5 m ou plus reçoivent des fenêtres aux couleurs de leur immeuble (elles s'allument la nuit) ; 159 petits morceaux reçoivent du lierre. En bas, mur plein : aucune fausse porte. Deux premiers essais rejetés : partis des anciens murs cuits, puis posés 37 cm dans le mur (dans Unreal, le dehors d'une pièce du kit est +Y).
- **Pelouse du bord de mer** (`marina.py`, `VN_Marina`) : 43 motifs (bosquets, ronds de repos) ; troncs, bancs et massifs solides, pour s'abriter pendant une poursuite.
- **Montagnes** (`foret.py`, `VN_Foret_Montagnes`) : 9 856 arbres légers, plus clairsemés en montant ; les carrés de forêt aux bords nets ont disparu. `VN_Arbre_Pin_loin` (3 030 arbres en forme de soucoupe) prend le modèle du feuillu lointain ; une reconstruction complète de la carte le remettrait : relancer `foret.appliquer()` après.
- **Preuves** : photos 02, 18, 42, 50, 55, 58, 60, 61, 62 (jour), 50, 55, 58, 60 (22 h et pluie). `choc_decor.py` : voiture à 100 km/h, témoin 30 m parcourus, arrêtée net par l'arbre, le banc et le massif. Images par seconde du haut des toits (3440 x 1440) : 60 (pire 1 % : 54), GPU 16,2 ms ; sans la forêt 15,7 ms ; sans les murs 15,9 ms.
- **Essais** : `TM3.Casse`, `TM3.Ciel`, `TM3.Reseau`, `T06a.Pose`, `T06a.Reperes`, `TSA.VilleNeuve`, `test_outils.py` (9) verts. `TM3.Vitres.Reseau` rouge, comme avant.
- **Pas fait** : deux murs de pierre étroits de la rue témoin (photo 50, à droite) restent nus ; relief des sommets lui-même inchangé ; autres cartes graphiques et version à distribuer non essayées ; pas encore de note du créateur.

## 24/12/2026, nuit — Claude : `HotPoint.TM3.Vitres.Reseau` réparé

Skills appliqués : `superpowers:systematic-debugging` (cause prouvée au journal avant de corriger), `ue-networking` (le serveur décide de la position ; essai avec retard et pertes).

- **Cause** : l'essai, pas le jeu. Son sol était « mobile » dans une carte jamais enregistrée. La correction de position du serveur est alors relative à ce sol, que l'invité ne sait pas nommer : Unreal jette la correction (436 lignes « ignoring server correction », `CharacterMovementComponent.cpp` 5.9, l.11290 à 11297). L'invité restait à 14 m du lampadaire.
- **Correction** : sol et mur fixes ; l'essai vérifie d'abord que l'invité a bien reçu son déplacement.
- **Preuve** : vert 3 fois sur 3, 0 correction jetée, invité arrêté à 49 cm du poteau chez lui et sur le serveur (50 ms par sens, 1 % de pertes). `TM3.Reseau` et `TM3.Casse` (7) verts.
- **En passant** : compilation cassée selon le regroupement des fichiers (`Fond` déclaré deux fois, `HotPointLanceur.cpp`) : variable renommée, rien ne change à l'écran.
- **À savoir** : `TM3.Reseau`, `S13.Reseau` et `S13.ServeurDedie` ont le même sol mobile et jettent aussi des corrections ; ils sont verts (S13 : le 20/12), mais mesurent moins bien la position de l'invité.
