# T13 et T15 — Les compétences ; la planque et le commissariat (25/12)

| Champ | Valeur |
| --- | --- |
| Statut | **en cours, arrêté le 25/12 au soir à la demande du créateur** ; pas encore dans le vrai jeu |
| Agent / modèle | Claude / Opus 5.6 |
| Branche | `agent/claude/T13-competences-planque`, copie `D:\Hot Point\HorsProjet\AtelierPolice` |
| Lire | `Docs/GDD-COMPLET/05`, `06` |
| Réseau | le joueur demande, le serveur décide ; ses rangs et sa planque ne partent qu'à lui |

Skills utilisés : balance-check, ue-data-assets-tables, ue-ui-umg-slate.
- **balance-check** : chaque valeur est comparée à sa cible du GDD ; un plafond par effet, toutes sources réunies (`Data/Competences/Effets.csv`).
- **ue-data-assets-tables** : aucun chiffre dans le code, contrôle croisé des tables (`Verifier`).
- **ue-ui-umg-slate** : l'écran montre et demande, il ne décide rien (`UI/HotPointPageCompetences.inl`, `HotPointPagePlanque.inl`).

## Point de reprise

1. *(Fait le 25/12 à minuit : dernier contrôle bon, onglets et bonus en ville. Il se refait par `Tools/joueur/controle.ps1 -Script controle_competences -Dossier t13b -Lanceur Saved\Claude\T13\Jouer_essai.bat -LigneEnPlus "-Lobby" -LimiteMin 4`.)*
2. Rejouer `HotPoint.T13+HotPoint.T15+HotPoint.TL3+HotPoint.T12` (le code a changé après leur passage), puis les groupes jamais passés : `T06a, T06s, T08a, T08c, T02*, S13, TM*, TC1, TP1, TJ1, L02, T07n, Reapparition, Personnage, Carrosseries`.
3. Réunir la branche de travail du jour, compiler le vrai jeu, y rejouer `HotPoint.TSA` et `HotPoint.SonsVoitures` (leurs sons manquent dans la copie), puis une partie de contrôle.
4. *(Fait le 26/12 pour les règles.)* Écrire les règles dans `GAME_DESIGN.md` (sections compétences et salon), mettre `_INDEX.md` et `_JOURNAL.md` à jour.
5. *(Fait le 26/12.)* `Tools/simulateur_progression.py` : section (e).

Lots d'essais : `Saved/Claude/T0815/lots.ps1`. Jamais par `Start-Job` : le démarrage du moteur y perd 7 min.

## (a) Ce qui existe

- **45 compétences sur 64** ont un effet dans le jeu ; les 19 autres ne se montrent pas (colonne `pret`, tâche qui les ouvrira). 3 points par niveau, 87 au niveau 30.
- **Une seule porte** : `HotPointCompetences::Bonus(joueur, effet)` additionne compétences et planque, sous le plafond.
- **Planque** : 8 installations du voleur, 6 du policier, 5 logements ; les travaux avancent par partie jouée (10 min au moins, ou une sortie).
- **Blanchir** : l'argent sale devient propre, 20 % perdus au départ, 5 % au mieux. Avant, un voleur ne pouvait plus gagner d'argent propre.
- **Projet** : l'installation préparée garde, à la sortie, les objets qui lui manquent au lieu de les vendre.
- Corrigé au passage : le salon ne voyait pas un niveau gagné depuis l'arrivée du joueur (police refusée au niveau 12).

## (b) Trous du GDD, décidés ici

| Trou | Décision | Raison |
|---|---|---|
| Porte à 18 et maîtrise à 50 points, mais des branches incomplètes | la même part de ce qui est construit | sinon une maîtrise serait hors d'atteinte |
| Rangs vides (Dos solide, Gestionnaire) | un petit effet à chaque rang | un point dépensé donne toujours quelque chose |
| Effets utiles à toute la police (zones, signalements) | le meilleur policier compte, sans addition | sept policiers ne rendent pas le voleur introuvable |
| Bonus sans plafond commun | plafond par effet, planque comprise | écarts de 5 à 30 %, 50 % pour relever un allié |
| Objets demandés pour les travaux | seulement ceux qu'on trouve en ville aujourd'hui | pas d'ordinateur ni de mallette en jeu |
| « Partir et revenir » et la planque | elle reste, mais dort jusqu'au niveau demandé | on ne perd pas sa maison, on ne triche pas non plus |
| Confiance des contacts | pas demandée | les contacts sont `T25` |

- **Abus** : entrer et sortir n'avance pas les travaux ; les pansements offerts ne s'entassent pas dans la réserve.
- **Perdant** : la valeur gardée pour la planque compte quand même pour son camp.
- **Identité** : vendre ou construire, spécialiste avant d'être complet.

## (c) Preuves

- Verts : T13 (2), T15 (1), T12 avec un tricheur à 100 ms / 1 %, et 204 essais voisins (TR1 : 77).
- **26/12** : tous les groupes jamais passés ont tourné : environ 220 verts. Trois rouges, réglés : `S13.ServeurDedie` et `TM2.Reseau` (PC trop chargé, verts rejoués seuls) ; `TP1.Reseau` (l'essai ne connaissait pas les barrettes de grade du 24/12 ; essai corrigé, vert).
- Rouges non dus à ce travail, à confirmer dans le vrai jeu : `TSA` (5), sons absents de la copie. `T04c` (2) et `TS.Charge14` : rouges à trois Unreal à la fois, verts rejoués seuls.
- Photos regardées, 16:9 et 21:9, voleur et policier (la barre d'onglets corrigée : vue en 16:9 seulement).
- En vraie ville, sur le personnage : vie 106 sur 106, sac de 8 places, 5 pansements, bonus de course 3 %, crochetage de 20 s ramené à 17 s : les valeurs attendues.

## (d) Pas fait, pas vérifié

- La course et le crochetage joués à la main ; les bonus du policier en ville ; le bilan de fin de partie avec la planque ; l'usage à la manette ; l'équilibre des prix.
- Suite prévue : T16 (modifications d'armes), T21 (marché noir), T25 (contacts).

## (e) Temps de progression (`Tools/simulateur_progression.py`, 26/12)

Les tables du jeu sont lues ; ce qu'un joueur fait en une partie est une **hypothèse** (en tête du script), à remplacer par des mesures de vraies parties.

| Voleur | Niveau 12 (police) | Niveau 30 | Points à 100 h (tout = 194) | Villa / Manoir / Domaine |
|---|---|---|---|---|
| occasionnel (3 parties par semaine) | 22 h | 104 h, 42 semaines | 84 | 164 / 546 / 1 379 h |
| régulier (8) | 13 h | 62 h, 9 semaines | 101 | 98 / 328 / 828 h |
| acharné (20) | 9 h | 41 h, 2 semaines | 123 | 62 / 205 / 518 h |

- **Bon** : le niveau 30 du régulier (74 parties) reste proche des 64 visées ; au niveau 30, 87 points paient une branche et demie : spécialiste d'abord, comme voulu.
- **À surveiller 1 : le policier monte 1,7 fois plus vite** (niveau 30 en 36 h contre 62) et garde 2,4 fois plus d'argent, car il ne perd pas son équipement. Cela dépend surtout du nombre d'arrestations par partie, jamais mesuré.
- **À surveiller 2 : le Domaine est trop loin** (828 h pour le régulier).
- **Décision** : aucun chiffre changé. Corriger une hypothèse par une autre ne vaut rien ; `Progression.csv`, `Experience.csv` et `Logements.csv` se règlent sur les 20 premières vraies parties.
