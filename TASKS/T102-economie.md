# T102 à T108 — L'économie du jeu (27/12)

> Demande du créateur (27/12) : « il est trop facile […] définir le coût que ça représenterait de changer de voiture, difficulté élevée comparable à des vrais jeux où chaque objet a une vraie coût ».
> Règles à jour : `Docs/GDD-COMPLET/19-ECONOMIE.md` ; prix : `20-PRIX.md`. Chiffres : `Data/Economie/Regles.csv`. Simulation : `Tools/economie/simuler.py` (quelques secondes).

Skills utilisés : `balance-check` (chaque prix comparé à un objectif écrit, stratégies qui dominent cherchées) ; `ue-data-assets-tables` (règles dans une table, aucun chiffre dans le code) ; `ue-networking` (le client demande, le serveur décide ; état répliqué au seul propriétaire).

## 1. Pourquoi c'était trop facile (relevé dans le jeu)

| Constat | Preuve | Corrigé |
|---|---|---|
| **De l'argent d'essai était dans le profil du créateur** : 22 100 $ sales et 12 500 $ propres au 26/12, niveau 18, pour environ 1 000 $ vraiment gagnés. Cause : les contrôles et photos automatiques (`Tools/joueur/controle.ps1`) écrivaient dans son vrai profil | journaux de profil `_AAAC` du 19 au 27/12 ; ses seuls gains relevés dans les résultats de parties : 212 et 800 $ | **oui** : cause corrigée, profil remis à zéro (§8) |
| **Toutes les armes étaient prêtées** par `Tools/Jouer.bat` | `HotPoint.Lobby.ArmesOuvertes 1` | oui |
| **Un fusil d'assaut gratuit** pour chaque nouveau joueur, le même que celui à 750 $ du niveau 10 | `ARME_FUSIL_PRET` | oui, retiré |
| **Posséder ne coûtait rien** : ni papiers, ni entretien ; 10 % du prix si cassée | `Salon.csv` | oui |
| **Un voleur seul pouvait encaisser 10 200 $** (banque, bijouterie, cathédrale), sans limite | `Butin.csv` | oui, gros lot |
| **Un policier ne touchait rien pour une arrestation**, ni pour son service : 0 $ sans saisie, 100 % du sac sinon (deux amis pouvaient se passer l'argent) | `HotPointCompteurPartie`, `HotPointProfilPartie` | oui, solde |
| Deux voitures plus chères étaient **moins bonnes** que la précédente (Frisson, Alibi) | vitesse, 0 à 100 et ch/t de `VoituresJouables.csv` | oui, rang échangé |

Sur le papier, les prix du 26/12 n'étaient pas trop faciles pour un joueur moyen (210 parties pour tout le garage) : ce sont ces fuites qui vidaient le jeu de son enjeu.

## 2. Vrais jeux regardés

| Jeu | Chiffre | Source |
|---|---|---|
| GTA Online | Supervoiture (Krieger) 2 875 000 $ ; 150 000 à 220 000 $ par heure sans gros braquage, environ 500 000 avec de bonnes affaires : **6 à 19 h la voiture** ; tous les véhicules : plus de 600 h | [gtaboom](https://www.gtaboom.com/gta-online-make-money-guide/), [sportskeeda](https://www.sportskeeda.com/gta/5-expensive-super-cars-gta-online), [mein-mmo](https://mein-mmo.de/en/alle-fahrzeuge-in-gta-5-online-kaufen,202406) |
| GTA Online | Voiture détruite : franchise de 1,25 % du prix ; sans assurance, perdue pour toujours | [gta.wiki](https://gta.wiki/w/Mors_Mutual_Insurance) |
| Gran Turismo 7 | Voitures jusqu'à 20 millions ; 0,95 à 2,3 millions par heure : **8 à 21 h** ; gains remontés d'environ 100 % en avril 2022 après la colère des joueurs | [simracingsetup](https://simracingsetup.com/gran-turismo/best-races-to-grind-credits-in-gran-turismo-7/), [videogameschronicle](https://www.videogameschronicle.com/news/gran-turismo-7s-big-rebalancing-update-is-out-significantly-increasing-credit-payouts) |
| Payday 2 | Environ 20 % du butin seulement est dépensable | [wikiwand](https://wikiwand.com/en/articles/Payday_2) |
| Escape from Tarkov | Assurance : environ 15 % de la valeur par sortie | [eft-ammo](https://www.eft-ammo.com/wiki/escape-from-tarkov-insurance-guide) |
| Hunt: Showdown | Équipement simple 65 à 230 $, une très bonne partie environ 850 $ (avis de joueurs) | [progameguides](https://progameguides.com/hunt-showdown/best-budget-loadouts-in-hunt-showdown) |
| The Division | Mort en Dark Zone : on perd ce qu'on n'a pas extrait, l'argent ordinaire est à l'abri | [pcgamer](https://www.pcgamer.com/the-best-ways-to-make-money-in-the-division) |

Les durées en heures sont mes divisions (prix ÷ gain). Ce sont des guides de joueurs, pas des chiffres officiels.

## 3. Objectifs

Une partie = 50 min. « Changer de voiture » = revendre l'ancienne et acheter la suivante.

- **Première voiture** : 5 parties. Ensuite, chaque voiture demande à peu près un tiers d'effort de plus que la précédente.
- **La toute dernière est un graal** : environ 65 parties (55 h) après l'avant-dernière pour un joueur moyen, 26 (22 h) pour un joueur fort, le haut de Gran Turismo 7. C'est volontairement dur ; rien n'oblige à l'avoir.
- **Tout le garage** : environ 235 parties (moyen). Le fort met 35 à 70 % de ce temps ; le faible, 1,3 à 3,5 fois.
- Jamais bloqué, jamais ruiné : une facture ne prend que sur le gain de la partie.

## 4. Résultat de la simulation (2 700 carrières, environ un million de parties)

Parties jouées avant l'achat, joueur du milieu.

| Voleur | Prix | Objectif | Faible | **Moyen** | Fort | | Policier | Prix | Faible | **Moyen** | Fort |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Violane Riff | 600 | 5 | 13 | **5** (4 h) | 3 | | Volute Schuss | 2 500 | 7 | **5** (4 h) | 3 |
| Violane Tremolo | 1 100 | 14 | 35 | **15** (13 h) | 8 | | Embrun Furet | 4 000 | 16 | **10** (8 h) | 7 |
| Volute Rebond | 3 000 | 24 | 60 | **28** (23 h) | 16 | | Kestrane Cordon | 6 000 | 30 | **19** (16 h) | 12 |
| Volute Boucle | 4 500 | 40 | 88 | **42** (35 h) | 22 | | Violane Fanfare | 9 000 | 51 | **32** (27 h) | 19 |
| Garrick Boucan | 6 500 | 58 | 116 | **60** (50 h) | 32 | | Embrun Fauve | 13 000 | 80 | **51** (43 h) | 31 |
| Embrun Frisson | 9 000 | 82 | 158 | **82** (68 h) | 42 | | Kestrane Vigie | 18 000 | 121 | **76** (63 h) | 46 |
| Garrick Fournaise | 12 000 | 112 | 212 | **107** (89 h) | 54 | | Garrick Molosse | 25 000 | 180 | **112** (93 h) | 67 |
| Kestrane Alibi | 17 000 | 162 | 306 | **151** (126 h) | 72 | | Embrun Masque | 35 000 | 263 | **164** (137 h) | 98 |
| Violane Toccata | 25 000 | 235 | 477 | **217** (181 h) | 98 | | Kestrane Verdict | 50 000 | 387 | **242** (202 h) | 144 |

- **Autres objets, voleur moyen** : fusil d'assaut (750 $ sales) = un peu plus de 2 parties gagnées au niveau 10 ; mitrailleuse (1 500) = environ 2 au niveau 18 ; gilet lourd (500 propres) = 2. Policier moyen, payé environ 630 $ par partie : pistolet lourd 3 parties, mitraillette 6, fusil d'assaut 14, fusil de précision 19, gardés pour toujours.
- **Voitures, installations et logements ensemble** : 588 parties pour un voleur moyen, 267 pour un fort ; voitures, installations et matériel : 458 pour un policier moyen.
- **Avant, mêmes joueurs simulés** : 210 parties (voleur moyen), 85 (fort) ; policier moyen 385, faible jamais. Pour un voleur moyen la durée totale change donc peu (217) ; ce qui change : chaque partie coûte (443 $ de frais sur 984 au plus haut niveau), le butin d'un joueur seul est plafonné, et rien n'est plus donné.
- **Un joueur seul qui vide banque, bijouterie et cathédrale** : 7 140 $ propres avant, 3 535 maintenant. À quatre : 1 768 chacun, presque inchangé.

**Balance check : CONCERNS.** Rien ne domine tout et rien ne bloque dans la simulation ; mais les gains réels ne sont pas mesurés (§7).

## 5. Les règles, et les trois questions

| Règle | Un malin en abuse ? | Le perdant | Identité |
|---|---|---|---|
| **Receleur** : un objet volé paie 50 % de sa valeur (60 à 90 % avec l'installation) ; les billets, tout | Non : l'XP et le score du camp comptent la valeur entière | Rien à vendre, rien à payer | Marché noir |
| **Gros lot** : par personne et par partie, tout jusqu'à 2 500 $, puis 50 %, puis 25 % après 5 000 | Il partage avec son équipe : c'est le but | Sans effet | Braquer à plusieurs |
| **Papiers** 8 % + 100, **livraison** après une vraie partie (ou +10 %) | Entrer et sortir ne compte pas | Voiture gratuite en attendant | La voiture se mérite |
| **Reprise** 45 % (30 % abîmée) ; équipement 40 %, même monnaie | Acheter puis revendre perd toujours ; on ne blanchit pas ainsi | Récupère une part | Oui |
| **Entretien** 0,2 % + 10 et **assurance** 1 % + 10, au plus 25 % du gain | Assurer après l'accident ne marche pas : la couverture est notée au moment du choc | **Rien gagné, rien à payer** | Vraie vie |
| **Casse** : abîmée 1 %, fourrière 2 %, moteur cassé 4 % (assuré : 20 % de cela), le plus grave seul | L'assurance ne verse jamais d'argent | Paie au garage, roule avec la gratuite | Conduire proprement paie |
| **Arme** 2 % et **gilet abîmé** 20 %, s'ils reviennent | Sortir avec le gratuit : permis, moins fort | Déjà perdu, rien de plus | Le risque |
| **Charges du logement** 0 à 100 $, 10 % du gain au plus | Rester au loft : permis | Rien | Le luxe coûte |
| **Police** : 10 $ la minute, 250 $ l'arrestation, 25 % des saisies | Deux amis ne se passent plus l'argent (100 % avant) ; inactif, retiré | Payé même sans arrestation | Un métier |
| **Retenues police** : 200 $ la bavure, entretien, casse, 30 % au plus | — | Garde 70 % au moins | Procédure |
| **Débutant** (niveau 3 et moins) | Dure trois niveaux | Aucun frais | Accueil |
| **Molettes** `gain_pct`, `prix_voiture_pct` | — | — | Tout régler d'un chiffre |

### Ce que j'ai changé dans le document validé, et pourquoi

- **Assurance** : à 0,4 % contre 5 à 15 % de casse, s'assurer était toujours gagnant. À 1 % contre 1 à 4 %, elle arrange un joueur faible (66 $ au lieu de 109 par partie pour une voiture à 10 000 $) et moyen (77 au lieu de 81), pas un bon conducteur (90 au lieu de 54).
- **Casse** : 15 % du prix demandait environ 5 parties de gain pour un seul accident. 4 % en demande une à deux.
- **Riff 900 → 600, Tremolo 2 000 → 1 100** : elles roulent comme la voiture gratuite.
- **Frisson ↔ Fournaise, Alibi ↔ Toccata** : prix et niveaux échangés, la conduite n'est pas touchée.
- **Blanchiment** : installation 26 / 23 / 20 % (au lieu de 25 / 20 / 15), pour que la compétence Blanchisseur serve encore. Plancher : 15 %.
- **Police** : le document disait « salaire inchangé », mais aucun salaire n'existait.
- **Voitures d'occasion (T106) : pas construites.** Elles demandent que la police lise les plaques, ce qui n'existe pas encore.
- **« Marché Soleil »** : butin gardé (200 $ en moyenne), la moitié du butin d'un débutant pour un lieu bien gardé.
- **Les 75 voitures de TC3** : 20 sont en vente ; les 55 autres ont une valeur de référence dans `20-PRIX.md`, prête si on les vend un jour.

## 6. Dans le jeu

- `Source/HotPoint/Economie/` : calculs, garage, facture. Tout se décide sur le serveur ; l'écran lit les mêmes calculs.
- Écrans regardés le 27/12 (`Tools/joueur/controle_t102.py`, captures `Saved/Claude/TJ1/t102` et `t102b`) : garage (facture, papiers, livraison, assurance, casse, revente), réserve (revendre), bilan (« La facture »), logements (charges).
- Commandes : `HotPoint.Lobby.Demander express|revendre|assurer ARTICLE`.

**Essais** : `HotPoint.T102.Regles`, `.Garage`, `.Facture`, et voisins : 146 verts, dont l'achat en réseau (`TL1.Reseau` et `TL1.ServeurDedie`, 100 ms, 1 % de pertes) et `Revue.Tricheur` : acheter, assurer et revendre demandés par un joueur distant, le serveur refuse ce qui n'est pas à lui et ne paie qu'une fois une revente demandée trois fois. 3 rouges, sans lien avec l'argent : `T08a.Tables` et `T08a.DeplacementsReseau` (attendent la marche et la course d'avant `6021a5a92`), `T0815.Obstacles` (en cours de modification par la session de la police).

## 7. Pas vérifié

- **Les gains réels.** La façon de jouer des trois joueurs simulés est une hypothèse. Si une vraie partie rapporte deux fois moins, un voleur moyen ne finit pas son garage en 900 parties ; deux fois plus, il le finit en 86. Après une dizaine de vraies parties : `python -I -B Tools/economie/simuler.py --mesure`, puis régler `gain_pct`.
- Aucune partie complète jouée avec ces règles ; la facture de fin est essayée par calcul, sans vraie partie de 45 min.
- Le **niveau demandé pour la banque** (20, `GAME_DESIGN.md` §4) n'est appliqué nulle part : colonne lue par aucun code. Le gros lot limite le gain, pas l'accès.

## 8. Le profil du créateur

- **Le 27/12 à 19 h 43, mes photos des écrans ont réécrit son profil** (niveau 18, 21 559 $ propres, voitures Riff et Tremolo, fusil d'assaut) avec un profil d'essai. La même chose était déjà arrivée les 20 et 26/12 ; ce profil venait donc déjà presque entièrement d'un essai. La version d'avant 19 h 43 n'existe plus.
- **Cause corrigée** : un lancement avec `-ProfilPersonnage=essai…` écrit maintenant dans un profil à part (`HotPointSalon_Essai_…`, `UHotPointSalon::CaseSauvegarde`).
- **Copies gardées** dans `D:\Hot Point\HorsProjet\profil_2712\` : `copie_du_26-12_13h17.sav` (avant l'essai du 26/12 à 15 h 29, avec ses gains réels) et `apres_photos_T102_27-12_19h44.sav`.
- **Décidé par lui le 27/12 : repartir à zéro.** Sa sauvegarde est déplacée dans le même dossier (`avant_remise_a_zero_27-12.sav`) ; le jeu en crée une neuve au prochain lancement (niveau 1, 500 $ propres). Son personnage (tenue, visage) est gardé.
