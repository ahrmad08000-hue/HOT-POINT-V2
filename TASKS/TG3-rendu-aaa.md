# TG3 — Rendu : lumière, reflets, ombres et image finale au niveau AAA (26/12)

> **Créateur, 26/12** : améliorer toute la chaîne de rendu (éclairage par image HDR, matières physiques avec relief et brillance, ombres de contact, profondeur d'air, reflets justes, rendu cinéma, bloom léger, antialiasing temporel, flou de mouvement), partout, sans toucher au jeu et en gardant la vitesse.

Skills utilisés : `ue-lighting` (corriger la scène avant les réglages ; noms vérifiés dans le code du moteur 5.9) ; `ue-performance` (un changement, une mesure ; budget écrit d'abord) ; `ue-materials-rendering` (chaque valeur d'image avec sa case `bOverride_` ; matières dynamiques créées une seule fois).

## Constat (lu dans le code et les réglages, 26/12)

| Demande | État avant | À faire |
| --- | --- | --- |
| Éclairage par image HDR | capture du ciel en temps réel, **mais le ciel peint que l'on voit n'y entre pas** : `M_HP_Nuages` est transparente, le moteur ne capture que les matières « Is Sky », opaques (`MaterialShared.cpp` l.6681) | un dôme opaque réservé à la lumière |
| Matières physiques | Substrate ; mur, sol, montagne ont relief et brillance ; mobilier, voitures, bijoux, étals n'ont pas de relief | relevé de toutes les matières de la carte, puis réparation |
| Ombres de contact | 12 cm | plus longues, à comparer |
| Profondeur d'air | brume de hauteur et en volume, `Air` = 3,2 | revoir une fois le ciel branché |
| Reflets | Lumen ; vitres et pare-brise sans vrais reflets (`FrontLayer.Enable` = 0) | à essayer, coût mesuré |
| Rendu cinéma | courbe Filmic par défaut, exposition locale 0,8 | comparer avec ACES 2.0 (nouveau en 5.9) |
| Bloom | 0,48 | à comparer |
| Antialiasing temporel | TSR, réglage Épique | rien, sinon un peu de netteté |
| Flou de mouvement | en voiture 0,15 (réglé avec le créateur), à pied à la 3e personne 0,5 (défaut du moteur) | 0,25 à pied ; **voiture et arme inchangées** |

## Règles

- Un ciel HDRI fixe ne convient pas : l'heure et la météo changent. L'image HDR est donc le ciel du jeu, capturé en direct.
- **Rien ne change dans la conduite, le tir ni le réseau** : tout est local à la machine qui dessine.
- Budget : jamais sous 60 images/s en 3440 × 1440 ; au plus 1,5 ms de plus par image au total. Un réglage sans gain visible est retiré.
- Chaque réglage a son interrupteur `HotPoint.Lumiere.*`.

## Fait (26/12, 19 h 45)

- **Le ciel que l'on voit éclaire la ville et s'y reflète** (`VouteEclairage` dans `HotPointCiel.cpp`, `Tools/graphismes/ciel_eclairage.py`) : dôme opaque réservé à la lumière, sans le disque du soleil. Son bleu, plus vif qu'un vrai ciel, bleuissait la route : adouci le jour seulement (`CielImageNeutre` 0,8). Nuit renforcée (`CielImageNuit` 5), pluie +40 %.
- **Ombre et soleil séparés** : soleil 1,05 → 1,5, remplissage du ciel 2,45 → 1,7, rebond 1,6 → 1,2, soleil haut à 6 000 K.
- **Ombres de contact** : 12 → 35 cm, force 0,85. Net au soleil (grille de la marina), sans effet à l'ombre.
- **Image finale** : courbe cinéma un peu plus dense (`FilmPied` 0,6), bloom 0,48 → 0,35, netteté 0,6 après le TSR, flou de mouvement à pied 0,25 au lieu de 0,5.
- **Matières** : relevé des 61 matières de la carte (`relever_matieres.py`) ; relief et brillance ajoutés aux six qui étaient lisses (`relief_commun.py`) : base de la ville, mobilier de rue, écorce, pavés, marquage, cathédrale unie. Vérifié dans ce que le moteur enregistre (vue « WorldNormal »). À l'œil, l'effet est léger.

## Essayé et refusé

| Essai | Raison |
| --- | --- |
| Courbe ACES 2.0 | image délavée |
| Reflets haute qualité des vitres (`FrontLayer`) | aucune différence visible |
| Occlusion sans rebond (`MaxMultibounceAlbedo` 0) | aucune différence visible |
| HDRI fixe | l'heure et la météo changent |

## Preuves

- Vitesse, 3440 × 1440, Unreal seul : boulevard 76, ruelle 79, cathédrale 70 images/s. Anciens et nouveaux réglages dans la même partie : 0,15 ms d'écart au plus. Le coût des six matières n'est pas isolé.
- Essais : 36 verts, 0 rouge (TM3.Ciel dont le nouveau `Eclairage`, TM3.Casse, TG1F, T86, T02t, T02q en partie, TM4, TJ8) ; les 20 premiers repassés après le dernier changement de matière.
- Images regardées : midi, soir, nuit, pluie ; boulevard, rue, ruelle, marina, nef, cathédrale. `Docs/Style/rendu_2612/avant_apres.jpg` (avant à gauche ; la nuit de cette planche est à force 5).

## Pas vérifié, et défauts vus

- **Pas vérifié** : partie jouée par `Tools\Jouer.bat`, flou de mouvement en marche, orage et brouillard, aube, autre carte graphique, jeu empaqueté. Photos prises avec le même jeu, sur la même carte, mais dans le mode de jeu des outils.
- **Vu, pas corrigé** : liseré vert autour des vitres d'une camionnette de circulation (ruelle, 18 h 30) ; montagne en aplat blanc derrière les arbres de la marina à midi ; toujours peu de noir sous les voitures à l'ombre.
- **Note honnête face aux AAA** : ruelle 12 → 13,5, boulevard 8 → 9. La lumière n'est plus le frein : ce sont les formes (façades plates, route vide, personnages).

## Reprendre

- Matières : éditeur ouvert, `ciel_eclairage.py` (après tout changement de `nuages_matiere.py`), puis `relief_commun.py`.
- Comparer en jeu : `HotPoint.Lumiere.CielImage 0` rend l'ancienne lumière du ciel.
