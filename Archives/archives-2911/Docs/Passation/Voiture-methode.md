# POINT CHAUD — La voiture : comment je m'y suis pris

Ce que je visais : une voiture très rapide, qui tourne très vite, qui répond tout de suite et qui glisse sans s'échapper. Je voulais qu'elle tourne en pivotant, pas en penchant. Elle devait être légère à calculer et jouable à 15 en réseau.

## La démarche

1. **Partir d'une base vide.** J'ai retiré tout l'ancien code de conduite avant de recommencer, pour ne pas empiler des corrections sur un modèle qui ne plaisait pas.
2. **Mesurer avant de régler.** J'ai fait rouler une conduite existante sur un banc, pour voir où elle pèche. Les défauts relevés :
   - la glisse change avec les images/s ;
   - elle part en tête-à-queue quand on accélère en braquant ;
   - le volant est lent.

   Ces défauts ont guidé les choix ci-dessous.
3. **Écrire un modèle arcade plutôt qu'une simulation.** Le but est le contrôle et la sensation, pas le réalisme des pneus.
4. **Garder deux conduites dans la même voiture**, interchangeables en roulant d'une touche, pour comparer à l'essai. La personne qui essaie tranche.
5. **Régler en boucle courte** :
   1. un essai au volant, noté sur 20 avec une phrase ;
   2. un seul changement dans les fichiers de réglages ;
   3. une mesure automatique ;
   4. un nouvel essai.

## Les choix techniques

- **Pas fixe** : la physique tourne à 60 pas par seconde, quelle que soit la cadence d'image. Le comportement ne dépend donc pas de la machine.
- **Le serveur décide** : le joueur envoie ses touches, le serveur calcule la voiture, et les autres machines ne calculent que les suspensions pour l'affichage. Il n'y a pas encore de prédiction côté joueur, ce qui donne un petit retard ressenti en invité.
- **Le modèle de conduite** n'a pas de modèle de pneu ni de boîte de vitesses. Le calcul rend une force et un couple appliqués au centre de la voiture :
  - **rotation pilotée** : le volant et la vitesse donnent une vitesse de rotation visée, et la voiture y est amenée. C'est ce qui la fait tourner sans pencher ;
  - **accroche latérale** plafonnée et prioritaire sur l'accélération : l'arrière ne part que quand on le demande (frein à main) ;
  - **volant** qui va à fond en 0,12 s ;
  - **turbo** qui agit à toutes les vitesses ;
  - **roues** : 4 sondes avec ressort et amortisseur.
- Les réglages peuvent se faire dans des fichiers texte (CSV), des paramètres, des panneaux de réglage ou d'autres outils selon les besoins du jeu.
- **Le reste ne dépend pas de la conduite** : la caméra, le son, les effets et le tableau de bord lisent seulement un petit état partagé (vitesse, régime, charge, glisse). On peut changer la conduite sans toucher au reste.

## Caméra

- Elle est placée 5,25 m derrière la voiture et 2,05 m au-dessus du sol. Cette place a été choisie à l'essai parmi plusieurs autres.
- Elle suit le cap avec un léger retard, et le champ de vision s'ouvre avec la vitesse.
- On peut regarder librement à la souris.
- Elle est calculée seulement sur la machine du joueur. Les autres vues se posent par-dessus et la retrouvent sans saut.

## Son

- Il n'y a aucun fichier audio : le son est calculé en direct.
  - Le moteur suit le nombre de cylindres et devient plus clair sous la charge.
  - S'y ajoutent le limiteur, le crissement des pneus et le vent.
- Il ne lit que l'état partagé : on peut le remplacer par des sons enregistrés sans toucher à la conduite.

## Vérifier

- **Les essais automatiques** tournent à cadence fixe (30, 60 et 144 images/s) et mesurent :
  - le 0 à 100 km/h ;
  - la vitesse de pointe ;
  - le rayon de virage ;
  - la glisse ;
  - l'écart entre le serveur et le joueur en réseau.
- Avant de compter sur un essai, je le fais d'abord échouer exprès, pour prouver qu'il détecte vraiment un problème.
- **Leçon principale** : des essais automatiques tous réussis ne garantissent pas la sensation. Seul l'essai au volant juge.

## Où est la conduite (seulement ce qui la concerne)

- **`Source/HotPoint/Vehicles/Voiture/`** contient tout le code de la voiture :
  - `HotPointVoiture.*` : la voiture elle-même (pas de physique, réseau, entrées) ;
  - `HotPointConduitePoursuite.*` : notre conduite, c'est-à-dire le calcul de la force et du couple ;
  - `HotPointReglagesPoursuite.*` : la lecture de ses réglages ;
  - `HotPointVoitureDVK.*` : le branchement de la deuxième conduite ;
  - `HotPointEntreesVoiture.h` : les touches ;
  - `HotPointCameraVoiture.*` et `HotPointCameraLibre.*` : la caméra ;
  - `HotPointSonVoiture.*` : le son ;
  - `HotPointTourEssai.*` : le tour d'essai (touches R et F7, télémétrie).
- **`Plugins/DriftVehicleKit/`** est la deuxième conduite (touche F7) : sa physique, et ses tableaux de voitures `DVK_CarPresets.csv` et `DVK_CarGeometry.csv`.
- **`Data/ConduitePoursuite.csv`** : les réglages de notre conduite.
- **`Data/VoitureDVK.csv`** et **`Data/VoitureDVK_Moteurs.csv`** : les réglages de la deuxième conduite (voiture de départ, cylindres).
- **`Config/DefaultEngine.ini`**, section `PhysicsSettings` : la cadence de la physique (60 pas par seconde).
- **`Source/HotPoint/Tests/HotPointT02pTest.cpp`** et **`HotPointT02zTest.cpp`** : les essais automatiques des deux conduites.
- **`Tools/Essayer_poursuite.bat`**, **`Tools/dvk/`** et **`Tools/lancer_tests.ps1`** : les lanceurs, le banc de mesure et le lancement des essais.

Le reste du dépôt (effets, police IA, carte, personnages) ne concerne pas la conduite.

## Pour démarrer

- **Compiler**, sans aucun Unreal ouvert :
  `Build.bat HotPointEditor Win64 Development HotPoint.uproject`
- **Essayer** : `Tools\Essayer_poursuite.bat`. Touches :
  - E pour monter ;
  - F7 pour changer de conduite ;
  - R pour revenir au départ.
- **Les fichiers à ouvrir d'abord** : `HotPointVoiture.cpp`, puis `HotPointConduitePoursuite.cpp`.
