# Point Chaud • Précision de conduite en poursuite

## Méthode du 02/01/2027

Comparer les fonctions décrites par les studios aux commandes et aux forces de Point Chaud. Les seuils de contrôle sont nos choix pour les rues du jeu. Aucun relevé de télémétrie des autres jeux.

| Référence publique | Observation dans Point Chaud | Décision et risque à contrôler |
| --- | --- | --- |
| [Forza Horizon 5, direction et linéarité](https://support.forza.net/hc/en-us/articles/4409761195923-FH5-Wheel-Setup-and-Tuning) | L’aide Standard tient compte des changements rapides de direction. Notre limite de rotation écrête les petits braquages à vitesse élevée. | Répartir la rotation disponible sur la course du stick. Préserver le braquage maximal, les manœuvres, l’évitement au clavier et la dérive au frein à main. |
| [Gran Turismo 7, assistance au freinage](https://www.gran-turismo.com/gb/gt7/manual/drivingoption/03) | Le réglage ABS par défaut réserve de l’adhérence pour tourner. Chez nous, la priorité du frein sur les gaz dépend du modèle. | Supprimer la poussée concurrente, mesurer freinage et changement de cap simultanés. Vérifier la marche arrière. Le modèle arcade ne simule pas un ABS par roue. |
| [The Crew Motorfest, accessibilité](https://news.ubisoft.com/en-gb/article/OUUpCEKxrkfv6I5sGAeWz/the-crew-motorfest-accessibility-spotlight) | Le jeu propose des zones mortes et des courbes de commande. Nos seuils de conduite sont fixes, les obstacles peuvent faire sauter la caméra. | Régler le centre du stick et les gâchettes, conserver les extrêmes. Rendre le recul de la caméra progressif après un mur sans la faire passer au travers ni reprendre la main. |
| [Need for Speed Unbound, turbo](https://www.ea.com/games/need-for-speed/need-for-speed-unbound/news/the-world-is-your-canvas) | Le risque rapporte de la poussée et se voit. Nous avons déjà une prime de saut et une recharge de drift, sans indication du gain de drift. | Rendre la recharge réelle lisible, sans gain fictif à jauge pleine ou en vol. Contrôler que la relance reste disponible à la sortie du drift. |

## Contrôles prévus avant modification

- Comparer sur le même banc la consigne à 25, 50, 75 et 100 % à 80, 120 et 200 km/h. Viser quatre réponses distinctes, moins de 30 % de rotation à un quart de commande et toute la rotation à fond.
- Freiner depuis 100 km/h avec les deux pédales, à gauche et à droite, sur tout le catalogue. Viser zéro poussée parasite, un ralentissement net et la capacité de tourner.
- Vérifier les aides locales et le retour caméra à 30, 60 et 120 Hz. Repasser les parcours physiques, la prédiction, les coupures réseau et les essais de partie sur la boucle locale uniquement. Préserver les critères de conduite existants.

## Constats et corrections

Au départ, la voiture transformait le stick en angle de roue, puis écrêtait la rotation à la limite du pneu. À 120 km/h, cette limite était déjà atteinte à un quart de commande. Pour changer de file, un joueur ne pouvait donc presque plus doser la trajectoire. Le nouveau calcul détermine d’abord l’angle utile avec l’empattement, la vitesse et l’adhérence. Il répartit ensuite le mouvement du stick sur cet angle. Les roues du conducteur suivent cette même mesure quand sa machine prédit la voiture en réseau. Les autres véhicules vus à distance gardent une estimation fondée sur leur mouvement.

Le premier réglage progressif a passé le test isolé à 60 images/s. Le parcours complet a ensuite révélé un temps de virage limite à 30 images/s et un écart de glisse de 2,29 % entre cadences. Pour un évitement franc, la vitesse de braquage augmente maintenant progressivement après 70 % de commande, entre 30 et 65 km/h. Cette aide ne s’applique ni au lâcher ni à la dérive. Les limites de couple, les rayons de virage visés et la tolérance de 2 % restent inchangés.

Le frein principal interrompt immédiatement la poussée, y compris si le turbo était actif ou si le conducteur sortait d’une dérive. La marche arrière demande une pression supérieure à 10 % après filtrage, à très basse vitesse, sans accélérer. Le frein à main garde son rôle distinct.

Le jeu lit les axes bruts en voiture. Cela évite de cumuler le filtrage général d’Unreal et les réglages de la conduite. Dans **Conduite et compteur**, les choix sont de 5, 12 ou 20 % pour la direction et de 0, 3 ou 10 % pour les gâchettes. Les valeurs initiales sont de 12 et 3 %. Le stick droit utilise son propre seuil de 18 %. Les préférences sont locales.

En dérive, **DÉRIVE +… %** compte les points de jauge effectivement versés en plus de la recharge normale. Il faut au moins deux roues qui portent chacune plus de 1 % du poids, une charge cumulée supérieure au quart du poids et un angle suffisant. Un rebond sur une roue et une jauge déjà pleine ne donnent rien de plus. Le serveur fournit le chiffre au compteur.

La caméra rentre immédiatement devant un mur. Quand le passage se dégage, la distance manquante diminue de façon exponentielle. La vue reste libre pendant toute la manœuvre. Le conducteur récupère le suivi par clic molette ou pression sur le stick droit.

## Mesures dans Point Chaud

### Direction et freinage

Les pourcentages ci-dessous sont les moyennes des consignes de rotation sur les 75 profils. Chaque commande s’entend après retrait de la zone morte. Le test à 200 km/h est un point de calcul commun, y compris pour les modèles dont la pointe est inférieure.

| Vitesse | Avant à 25 / 50 / 75 / 100 % | Après à 25 / 50 / 75 / 100 % |
| --- | --- | --- |
| 80 km/h | 99,3 / 100 / 100 / 100 % | 23,8 / 48,3 / 73,7 / 100 % |
| 120 km/h | 100 / 100 / 100 / 100 % | 20,1 / 43,5 / 70,1 / 100 % |
| 200 km/h | 100 / 100 / 100 / 100 % | 19,0 / 42,0 / 69,0 / 100 % |

Le banc plan intègre les forces de conduite et la rotation de la caisse avec une charge statique. À 120 km/h, commander chaque amplitude pendant 400 ms puis mesurer le changement de cap à 500 ms donne quatre réponses croissantes dans les 450 séries (75 profils × deux sens × trois fréquences). À fond, la limite de rotation reste celle du modèle.

Pour le freinage, le banc démarre à 100 km/h avec 60 % de gaz, 100 % de frein et 60 % de direction pendant les premières 400 ms. Les résultats portent sur les deux sens.

| Fréquence | Poussées parasites avant → après | Vitesse moyenne à 500 ms avant → après | Cap parcouru après correction |
| --- | --- | --- | --- |
| 30 Hz | 142/150 → 0/150 | 83,79 → 78,78 km/h | 9,58° |
| 60 Hz | 142/150 → 0/150 | 83,62 → 78,75 km/h | 9,37° |
| 120 Hz | 142/150 → 0/150 | 83,54 → 78,74 km/h | 9,25° |

### Pneus et dérive

Le premier réglage de la vitesse de braquage a permis de retrouver le temps de virage, mais l’écart de glisse atteignait encore 3,75 %. Sur les quatre profils qui simulent le transfert de charge, les essieux se partageaient l’effort par moitié, même en cas de délestage. Le partage suit désormais progressivement la charge entre 85 et 115 km/h. Un contrôle impose 30, 50 puis 70 % du poids à l’avant. Les trois configurations transmettent les 75 % d’effort latéral demandés.

Le partage à lui seul laissait un écart de 3,53 % entre les cadences. À grande vitesse, la demande latérale dépendait aussi directement de la vitesse en travers. Désormais, à angle égal, l’effort est borné en proportion de l’adhérence, avec une saturation à 3° en conduite normale. Le frein à main et la dérive retrouvent progressivement leur loi propre.

- **Parcours physique de la Kestrane Verdict** à 30, 60 et 144 images/s. À 80 km/h, quart de tour en 1,53 à 1,57 s. Pleins gaz et volant à fond à partir de 120 km/h, pic de glisse de 2,325° et écart relatif maximal de 0,01 %. Le pic était d’environ 1,99° avant ce travail. Le gain recherché est le dosage. Le réglage reste arcade, environ 2,5 g en virage à 80 km/h.
- **Sorties de drift sous Chaos** à 30, 60 et 120 images/s. Sur la Volute Vrille, la sortie à 80 % des gaz conservait respectivement 5,6°, 5,1° et 4,6° après une seconde. Avec la fermeture plus rapide à gaz partiels, il reste 1,3°, 0,9° et 0,6°. Sur les quatre profils, 120 pivots et 120 sorties réussis, aucune amorce parasite sur 240 freinages.
- **Turbo sur banc plan** à 30, 60 et 120 Hz. Les 1 350 relances passent sous 5° en une demi-seconde, avec un maximum de 3,47°. La recharge de référence en une seconde vaut 10 points en ligne et 26 en dérive, soit 16 points de prime. Un frein à 5 % coupe la poussée au premier pas.
- **Caméra** à 30, 60, 120 et 144 images/s. Entre un mur à 1,50 m du pivot et une distance libre de 7 m, la caméra revient à 6,96 m après 500 ms. Le test porte sur le calcul du recul, le zoom et la conservation du cap.

Les essais du banc simplifié et les parcours du moteur physique ne remplacent pas une appréciation à la manette dans une rue encombrée. Les aides de conduite restent propres à Point Chaud.

## Contrôle final dans Unreal 5.9

Les 66 tests automatisés ciblés ont réussi en deux passages sur le même binaire. Les seuils de la suite existante ont été conservés.

| Journal local dans `Saved/ControleVille` | Résultat et périmètre |
| --- | --- |
| `testsRoute12.log` | Mesure initiale de la saturation de la direction et de la poussée au freinage, avant les corrections. |
| `testsRoute18.log` | 23 réussites, code de fin 0. Calcul de conduite, parcours physique, manœuvres, style, dérive, réglages, caméra. |
| `testsRoute19.log` | 43 réussites, code de fin 0. Turbo, effets, entrée et sortie de voiture, déplacements, prédiction réseau, sessions, coupures, reconnexion, règles des 59 minutes. |

Les essais réseau ont utilisé uniquement la boucle locale du PC, sur 127.0.0.1. Sur le slalom avec prédiction, le minimum de la jauge de turbo est de 49 % pour le serveur et le conducteur. L’écart moyen de position mesuré au même pas avant correction est de 0,44 cm, le maximum de 17,7 cm et 1,53°. Aucune extrapolation à une liaison Internet ni à une ville de quinze joueurs.

Les journaux de démarrage de l’éditeur contiennent aussi, comme avant cette intervention, des erreurs d’initialisation des outils Python de NarrativeArsenal et des messages « Condition failed » antérieurs au démarrage des tests. Ils restent à examiner séparément.

## Jeu installé et suite

Le 02/01/2027 à 16 h 25, le script de fabrication a actualisé l’installation unique `Jeu` à partir de `d5a729732`. Les deux vérifications du manifeste sont conformes. 24 898 paquets traités, 0 erreur et 515 avertissements pendant la cuisson, notamment des conversions de propriétés du pack de menus. Journal dans `Saved/Claude/Jeu_fabrication/empaquetage.log`.

L’exécutable installé a chargé le titre puis le QG hors écran avec un profil d’essai, sans joueur inscrit. Le personnage est apparu après 1,9 s avec un retard signalé pour les textures. Les commandes du menu ont confirmé les index des réglages puis leur retour aux valeurs par défaut. Extrait de `Saved/ControleVille/demarrage20.log` dans l’ordre du test.

```text
Partie : Attente à 0:00 (vitesse 1.0), 0 joueurs inscrits
TJ1 MENUS : réglage CentreVolant = 1.000
TJ1 MENUS : réglage SeuilPedales = 1.000
TJ1 MENUS : réglage CentreVolant = 2.000
TJ1 MENUS : réglage SeuilPedales = 0.000
TJ1 MENUS : réglage ActionsConduite = -1.000
TJ1 MENUS : réglage CentreVolant = 1.000
TJ1 MENUS : réglage SeuilPedales = 1.000
SCENE LOBBY : personnage montre apres 1.9 s (textures en retard, matieres en preparation 0, incompletes 0)
LogExit: Exiting.
```

Le contrôle a utilisé les commandes de réglage dans l’exécutable. La navigation avec une manette physique, la lisibilité de l’indicateur de dérive en pleine poursuite et le passage de la caméra dans une ruelle restent à évaluer en situation. Aucun service de jeu n’a été mis en ligne.
