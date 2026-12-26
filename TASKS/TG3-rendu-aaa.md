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
