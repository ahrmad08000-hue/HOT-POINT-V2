# Point Chaud · De la banque à la manche suivante

**1er janvier 2027 · Ville-Neuve · V1 en développement**

[Plan de production et critères de passage](URGENCES-POINT-CHAUD-0101.md) · [GDD maître](../Docs/GDD-COMPLET/24-GDD-MAITRE.md) · [Tir](T132-tir.md)

## Ce que voit le joueur

| Horloge du serveur | Déroulement |
|---|---|
| 0 min | Repérage. Quatre places par camp. Les agents ordinaires et les gardes de poste partagent les places des policiers humains. |
| 8 min | Gros coups. C’est le début de l’acte, les serrures des bâtiments conservent leurs propres règles. |
| 15 min | Commission du passeur réduite de 20 à 10 %. Les nouveaux arrivants attendent la manche suivante après ce seuil. |
| 20 min | Ville en feu. Renforts, commission nulle et prime de 25 % sur les extractions. Le serveur compte 1 250 $ pour 1 000 $ sortis. |
| 24 min 30 s | Avertissement de 30 secondes pour appeler le passeur. |
| 25 min | Fin des nouveaux appels. Les véhicules déjà appelés terminent leur trajet. |
| 27 min | Dernière chance. Arrivée des militaires et fin des réanimations dans le système actuel. Un seul passage de navette reste au calendrier. |
| 29 min | Dernière navette prévue, avec 30 secondes d’arrêt. Un retard physique en circulation reste possible. |
| 30 min | Bilan. Le butin resté en ville est perdu. La police gagne à égalité, y compris à 0–0. |
| 31 min | Fermeture, puis demande de rechargement deux secondes plus tard. Il faut se déclarer prêt pour repartir. |

L’horloge et la capacité viennent des [règles de partie](../Data/Partie/Partie.csv) et des [moments](../Data/Partie/PartieMoments.csv). Les valeurs de commission et l’heure du dernier appel sont des réglages proposés pour la V1. La fenêtre de deux minutes laisse 10 s d’appel, jusqu’à 50 s de route rapide visée et 60 s de prise en charge. La recherche d’une route libre, un blocage et une nouvelle tentative peuvent allonger le trajet.

## Ce qui a été rejoué

Parcours automatisé en mode jeu, en local, avec rendu 1 600 × 900 et un profil d’essai. La préparation place le personnage près des interactions et avance l’horloge entre les actes. Les touches lancent les actions. Aucun gain n’est injecté. Le délai de 90 secondes de la porte s’écoule réellement.

1. Premier essai. Le battant repousse le joueur. La salle reste inaccessible par cette tentative. L’écran de bilan affiche une égalité à 0–0.
2. Deuxième essai. Le joueur coupe les caméras, crochète le tiroir et entre le code. L’invite « Ouverture dans 0:09 · Reculez » apparaît. Après recul puis marche, le personnage se trouve à 1,91 m au-delà du plan de la porte. L’invite du coffre annonce 12 secondes de crochetage. Le journal enregistre le port du butin.
3. Le voleur reste volontairement sur place. À 30 min, la police gagne à 0–0. Le retour au salon indique « Pas sorti », 0 $ et +290 XP. Le personnage repart dans la rue à 0 min 04 s de la manche suivante.

Les 23 captures de cette deuxième passe précèdent les corrections du sous-titre du salon, de l’explication de l’égalité et du décompte des agents. Sur cette passe, « Police 4/4 » comprenait des places vides. Les captures ne prouvent ni huit participants actifs ni un trajet sans assistance.

### Reproduire sur la machine de développement

Depuis la racine du dépôt avec l’éditeur fermé, en respectant la file d’Unreal.

```powershell
.\Tools\joueur\essai_pc30.ps1 -Court
```

Le contrôle court refuse un journal sans les 20 étapes ordonnées, sans les captures ou avec plusieurs bilans. Sans `-Court`, l’horloge tourne normalement et les placements d’essai restent actifs. La variante longue demande une lecture des captures. Les données de la deuxième passe sont dans `Saved/Claude/TJ1/pc30_2`. Les fichiers 12 à 16 montrent la salle des coffres, les fichiers 21 à 23 le bilan et la reprise.

## Conduite et tir

- Une réception sur au moins deux roues peut rendre du turbo. Pour essayer, approcher la rampe à 40 km/h ou plus, relâcher le turbo avant le décollage et atterrir droit. Une demi-seconde de vol valide rend 10 points, avec un maximum de 20 et une limite à la capacité restante. Le tableau de bord affiche le gain effectif. Ces seuils sont provisoires. La direction, la suspension et les profils de conduite restent inchangés.
- Le banc de physique exécute huit cas à 30, 60 et 144 images/s avec les deux réglages TC4. Il couvre la réception normale, le rebond court, la simple chute, le turbo maintenu, l’impact violent, l’annulation des commandes et deux appuis prolongés sur une roue. Les tests de traces utilisent la charge du pneu concerné.
- Le contrôle de tir distingue le tir demandé pendant le sprint, qui part après la remontée de l’arme, du tir soumis au serveur alors que le joueur court encore. Dans le second cas, le serveur refuse le tir sans consommer de balle ni ajouter de tir en attente.

## Vérifications d’intégration

Sur la révision de jeu `0b1178cbe`, la sélection de 120 tests Unreal passe en une exécution sans rendu ni son. Le journal `Saved/Claude/PC30/tests6.log` se termine par le code 0. Les contrôles portent sur les règles de partie, les deux camps, le salon, l’économie, les renforts, la banque, le tir et une sélection d’essais de conduite. Les trois parcours historiques cités plus bas sont extérieurs à cette sélection.

- Sur le banc de police, la chaleur déclenche deux puis quatre agents. Le scénario de remplacement réduit ensuite volontairement le plafond à trois, avec un humain et deux agents. Quand la recherche s’arrête, tous les agents de poursuite repartent. Les places libres sont exclues du compteur. Un garde de poste occupe une place et un renfort spécial hors quota reste exclu.
- Le test de repérage attend au plus une seconde que l’invité reçoive le déplacement du policier. Il conserve la marge de 4 m. Le serveur a détecté le joueur à 1,0 s et la vérification chez l’invité a réussi à 1,1 s. Ce délai observé est propre à ce passage.
- Le passeur a atteint ses deux rendez-vous en 35,3 s et 25,0 s. La sélection de rue pouvait auparavant le faire ouvrir avant les 25 s annoncées. Le serveur vérifie désormais le minimum avant de proposer la montée.
- Le contrôle de livraison `python -I -B Tools/reseau/verifier_version_pc30.py <dossier Windows>` vérifie les fichiers Win64 et le manifeste UFS. Il refuse la copie du 6 décembre, où manquent notamment les 14 séquences T119. Une date de CSV trop ancienne demande une comparaison. La présence d’un fichier dans le manifeste ne prouve pas sa lecture par le jeu.

## Version Windows locale du 1er janvier

[Ouvrir la livraison](../Saved/Claude/PC30/Livraison5/Windows/) · Lancer `Jouer.bat`. Pour comparer deux machines, copier le dossier Windows entier (7,97 Gio), puis utiliser `Heberger.bat` et `Rejoindre.bat`. La livraison locale reste hors Git. Les sources et les données de fabrication sont enregistrées jusqu’à `a80119132`.

| Contrôle | Résultat et limite |
|---|---|
| Compilation et préparation | Win64 Development, 24 890 paquets traités, 0 erreur et 503 avertissements à trier dans `windows5.log`. Les appels réservés à l’éditeur sont isolés du jeu autonome. |
| Données | La quatrième copie manquait de cinq tables et de 77 ressources. La cinquième contient les cinq tables issues de 96 lignes CSV, les ressources, les deux tables de gestes, les 14 séquences T119 et les 40 sons de casse. Le script de fabrication vérifie le manifeste avant le remplacement de la copie jouable. |
| Démarrage en ville | Dans `demarrage2.log`, le client autonome charge Ville-Neuve sans titre, passe la mise en place et atteint le départ de la police. Deux commandes de salon sont sans effet dans ce mode qui le contourne. |
| Démarrage avec titre | Dans `demarrage3.log`, le salon accueille le joueur et le journal signale le titre à 11,6 s sur cette machine. Les deux lancements ont utilisé DirectX 12 hors écran, sans son, avec un profil isolé. Les deux processus se terminent avec le code 0, sans erreur de chargement détectée. |
| Nouvel essai Unreal | Après fabrication, 9 tests ciblés sur 9 réussissent dans `tests7.log` (T11, PC30, tables, annonces et salon). Certains recouvrent la sélection de 120. |

Les journaux sont dans `Saved/Claude/PC30/`. Pour vérifier à nouveau les fichiers depuis la racine du projet, exécuter `python -I -B Tools/reseau/verifier_version_pc30.py Saved/Claude/PC30/Livraison5/Windows`. Ces deux démarrages de l’exécutable ne couvrent ni la partie entière ni la synchronisation des gestes à distance.

## Ce qu’il reste à prouver

- Les trois anciens parcours `T02p.Plat.30/60/144` du diagnostic initial restent ouverts. Enregistrer la commande de turbo, la réserve, la vitesse du profil et les contacts des roues au premier décrochage. Comparer à conduite identique avant de changer la physique ou les tolérances.
- Vérifier les trajets de navigation vers la banque. Lors de l’avance à 20 min, le journal a signalé 24 candidats sur le maillage et aucun chemin idéal. Deux SWAT sont apparus à 131 et 133 m. Leur arrivée dans la banque reste à chronométrer.
- Mesurer la prise de coffre simultanée, la fuite, la saisie et l’arrestation sur deux PC. Les renforts spéciaux sont hors quota. Aucun remplacement automatique des voleurs absents n’a été ajouté ici.
- Le retour après la mort, les quatre choix en cellule, le Dossier et les renforts selon les preuves restent à construire ou à terminer. Les animations Blender existantes sont conservées. Le franchissement du joueur vu par les autres et les gestes sans action jouable restent ouverts.
