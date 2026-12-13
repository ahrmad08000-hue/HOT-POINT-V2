# Ordre de construction (un seul Unreal à la fois)

> Session Production, 15/11/2026. Plan d'ensemble tiré des sections (j) des 8 fiches **corrigées**, mis à jour après la règle du créateur de 19 h 49 (perte totale et retour en jeu, socle section M : environ 47 h de plus, réparties par moi entre les jalons), puis le soir du 15/11 : règle de la police (socle N, +6 h), chargements, lanceur, cinématiques, voix et musique (socle O, +36 h au lot 07), et travail de la session Joueur du 15/11 retiré des heures (−10,5 h au lot 02 : le serveur décide déjà des tirs, des dégâts, du chargeur et de la recharge, d'après TJ1 ; essais non relancés ici). Les heures de J1 sont donc des **heures restantes**. Les numéros sont ceux des fiches : `02.13` = lot 02, chose n° 13. Heures = travail d'une session Claude Code avec Unreal, essais et capture compris ; ce sont des **estimations non mesurées** : compter **une marge de 50 %** (le passé du projet le montre : chaque base changée a coûté plus que prévu).
>
> **Mis à jour le 16/11** avec les réponses du créateur (socle Q) : **aucune heure ne change**. Salon en scène 3D confirmé (J4, `06.5`) ; outils à compte après le 21/11 et Steamworks avant le premier essai public (J5, `08.25`, `08.26`, `08.33`) ; serveurs payés par le créateur, coût montré avant toute location ; l'extraction « à tout moment » (Q8) est **à revoir** (`96`) : une fois décidée, `01.7` et `01.8` seront rechiffrées.

## Les règles du plan

1. **Une seule file d'Unreal** (`TASKS/CONSIGNE.md`) : une chose à la fois, compilée, essayée, capturée dans `Tools\Jouer.bat`, enregistrée, puis la suivante.
2. **Une chose finie** = son essai automatique vert **et** sa capture regardée. Les choses de **sensation** (tir, à terre, menottes, interface, salon, conduite, sons) attendent en plus la **note du créateur** ; les autres s'enchaînent sur preuve. Pour ménager son temps, le chef regroupe 3 à 5 choses par essai du soir.
3. **Le gel jusqu'au 21/11** (`PROCEDURE.md` §6) est respecté : avant le 21/11, seules les sessions Joueur, Carte et Lieux et police travaillent ; l'interface, les sons, le salon, le SWAT et les militaires, la circulation et les civils restent **en réserve** jusqu'au feu vert du chef.
4. **Les règles d'abord** : aucune chose qui change une règle n'est codée avant que le QG ait collé le texte de `92_POUR-LE-QG.md` dans `GAME_DESIGN.md`.
5. **Rien du combat n'est montré au créateur avant que l'essai du client tricheur soit vert** (L38).

## Les jalons

| Jalon | Ce qui est vrai à la fin | Heures (estimées) | Avec marge | Cumul avec marge | Preuve et note |
| --- | --- | --- | --- | --- | --- |
| **J1 — Un joueur complet** | à pied : tir juste et tenu par le serveur, une seule vie, armure, soins, à terre, relever, abandonner, plaquage, menottes, délivrance, arrestation ; sac ; voiture volée, dégâts et « moteur cassé » ; interface officielle ; banc 14 joueurs + 7 IA | **206,5 h** | 310 h | 310 h | note du créateur ≥ 18/20 sur le joueur ; `HotPoint.L02.Tricheur` vert |
| **J2 — Première partie complète à 2 PC** | lanceur et écran titre, chargements avec astuces, annonces en « flash info » écrit avec un signal court (aucune voix : verdict du créateur du 15/11, 23 h 20), horloge de 0:00 à 45:00, 4 vies, réapparition et écran « Retour en jeu », compteur des camps, annonces écrites, piste et alertes de lieu, supérette piégée, départ équipé, extraction et convoi, fin et bilan, XP, écrans de fin simples | **348 h** | 522 h | **832 h** | le créateur joue une partie entière à 2 PC (`01.17`), note ≥ 18/20 |
| **J3 — Partie 7 contre 7 avec IA** | 7 places tenues, novices, SWAT à 20:00, armée à 30:00, bouclage ; sources de la piste complètes ; pharmacie, armurerie, bijouterie, banque, fourgon ; bâtiments exploitables ; police IA en voiture ; circulation ; radar ; déconnexion, inactif ; relevé automatique des parties et des plantages ; charge à 14 joueurs | **415 h** | 623 h | 1 455 h | essai de charge vert (`01.18`, `03.18`, `04.25`) ; partie à plusieurs PC notée |
| **J4 — Salon habillé** | les 12 écrans de la maquette 20/20 sur le code du salon, scène 3D au crépuscule, compétences des deux camps branchées, receleur, blanchiment, garage, prime, insigne SWAT, commissariat | **307 h** | 461 h | 1 916 h | note ≥ 18/20 sur chaque écran ; simulateur de l'économie vert |
| **J5 — Version montrable** | grands coups (villa, port, yacht, banque centrale, musée), cinématiques en images animées et texte (sans narrateur), 5 langues, accessibilité, chaque action avec son retour, performances (60 images/s au pire 1 %), moteur compilé pour le serveur, Nakama, mise en relation, amis, chat vocal, signalement et sanctions, terrain d'entraînement | **295 h** | 443 h | **2 359 h** | les 10 critères de `00_VISION.md` tous verts |
| Après | serveur Linux, serveurs à la demande (payés par le créateur, coût montré avant toute location : 16/11), civils, saisons au-delà du niveau 30 | 82 h | 123 h | — | — |

**Jusqu'à la première partie complète : environ 555 heures estimées (554,5), 832 avec la marge** (− 10 h de voix retirées le 15/11 à 23 h 30 : 4 h en J2, 6 h en J5).

## J1 — Un joueur complet (dans l'ordre)

| Ordre | Chose | h | Remarque |
| --- | --- | --- | --- |
| 1 | `02.1` Fusil : un seul point rouge dans le viseur, arme stable | 1 | réglage fait par la session Joueur le 15/11, pas encore montré (L38) |
| 2 | `02.2` Une seule vie (notre santé sur le joueur du pack, mort du pack coupée) | 9 | nos dégâts arrivent déjà à notre santé ; la vie du joueur reste celle du pack (TJ1, 15/11) |
| 3 | `02.2 bis` Fermer les appels « - Server » du pack qui restent (vie « HealthChanged », réserve, inventaire), essai du client tricheur | 12 | **porte de tout le lot** (L38) ; portes de dégâts et chargeur déjà fermés (TJ1, 15/11) |
| 4 | `02.3` Tir tenu par le serveur : ce qui reste (réserve de munitions, dispersion tirée par le serveur, pistolet à 3,33 tirs/s) | 5 | fait d'après TJ1 : dégâts, chargeur, recharge, retard compensé (0,5 s), trait arrêté par le décor et les personnages |
| 5 | `05.3` Pont entre l'inventaire du pack et notre sac ; `05.5` sac tenu par le serveur | 20 | |
| 6 | `02.5` armure, `02.16` soins, `02.17` tirs à la tête | 14 | |
| 7 | `02.6` à terre, `02.7` relever, `02.8` abandonner, `02.9` mort | 17 | note du créateur sur l'à-terre |
| 8 | `02.11` plaquage, `02.12` menottage, `02.13` délivrance et se rendre, `02.14` arrestation confirmée, `02.22` perte de tout ce qu'on porte (règle du créateur, 19 h 49) | 22 | note du créateur sur les menottes et la perte |
| 9 | `08.10` monter et voler une voiture garée avec le joueur du pack ; `08.35` la police ne vole pas de voiture (règle du créateur, 21 h 30) | 12 | |
| 10 | `08.5` à `08.8` points de vie des voitures, états, moteur cassé, balles | 30 | ne pas toucher aux réglages de conduite (20/20, gelés) |
| 11 | `08.19` banc 14 joueurs + 7 IA en serveur dédié ; `08.21` client tricheur des voitures | 22 | |
| 12 | **après le 21/11** : `07.3` interface au dessin officiel, `07.4` sons d'armes, `07.8` à `07.10` écrans à terre, menottes, marques | 34 | réserve : feu vert du chef |

## J2 — Première partie complète à 2 PC (dans l'ordre)

1. `08.1` carte remise au vert (relevé, casse) — `01.0` tables de la partie — `01.1` horloge côté serveur.
2. `07.29` lanceur et écran titre — `07.24` écrans de chargement avec astuces — `01.3` vies — `08.2` points d'apparition et intérieur du commissariat (3 sorties) — `01.4` réapparition — `05.7 bis` choix dans la réserve côté serveur + `07.20 bis` écran « Retour en jeu : choisis dans ta réserve » + `01.4 bis` minuteur (règle du créateur, 19 h 49).
3. `01.5` compteur des camps + `07.6` bandeau de partie — `07.7` annonces (table unique, écrites) (flash info écrit et signal court ; les voix `07.26` et `07.26 bis` sont retirées, socle P1).
4. `03.21` la police fait la loi mais ne vole pas (règle du créateur, 21 h 30) — `03.2` cœur de la piste — `03.3` premières sources — `03.4` et `03.5` ce que voient la police et le voleur.
5. `04.3` brique « piège » — `04.4` alerte au lieu exact — `08.32` coques de la supérette et de la bijouterie (assets du créateur) — `04.5` supérette piégée complète.
6. `05.4` départ équipé — `08.11` voiture de départ — `01.7` extraction — `01.8` convoi et +25 % (règle à revoir : extraction à tout moment, `96`) — `07.14` « ce que tu risques ».
7. `01.9` fin et bouclage — `02.9 bis`, `02.15`, `02.18` (mort du décor, malus et sac à 50 %, déconnexion) — `01.10` éliminé + `07.20` écrans.
8. `06.3` salon TL1 remis à niveau — `06.7` XP calculée par le serveur — `01.11` victoire et bilan — `06.8` écrans de fin simples — `05.6` retours et pertes — `01.12` mise en place avec les recherchés présents.
9. `07.13` mini-carte — `08.13` voiture de police — `08.14` voiture saisie — `08.9` feu et explosion — `08.3` heure de départ.
10. `01.16` fin et serveur remis à neuf — `08.23` essai privé à 2 PC (créateur et Ibrahim) — **`01.17` partie entière de 45 min jouée par le créateur**.

## J3, J4, J5

L'ordre détaillé est dans la section (j) de chaque fiche (colonne « dépend de »). Grandes lignes :
- **J3** : d'abord les forces (`03.6` à `03.9`), puis les lieux N2 et N3 (`04.9` à `04.18`), les bâtiments exploitables (`04.14` à `04.16`), la circulation (`08.16`), la police IA en voiture en trois marches (`08.15a` à `08.15c`, repli à pied si la 2e est notée moins de 14/20), le radar (`05.12`), le relevé automatique des parties et des plantages (`08.37`, angle mort relevé par le chef dans `94`), puis les essais de charge.
- **J4** : kit de style et scène 3D (`06.4`, `06.5` ; salon 3D décidé par le créateur le 16/11), accueil (`06.6`), puis un écran à la fois avec son système : équipement, réserve, boutique, garage, compétences, receleur, commissariat, carrière ; le simulateur de l'économie (`05.1`) vérifie les prix avant chaque écran d'argent.
- **J5** : moteur compilé et Nakama (`08.25`, `08.26` ; accords du créateur du 16/11 : lien Epic-GitHub et Docker après le 21/11, Steamworks avant le premier essai public), mise en relation (`08.27`), amis et vocal (`08.33`, `08.34`), signalement et sanctions (`08.36`), terrain d'entraînement (`06.26`), grands coups (`04.19` à `04.24`), langues et accessibilité (`07.22` à `07.24`), performances (`08.24`), puis la passe « chaque action a son retour » (`07.25`) et l'essai « première partie sans explication » (`07.27`).

## Ce qui se prépare en parallèle, sans Unreal

Ces choses ne prennent pas la file d'Unreal ; elles peuvent avancer pendant que la file travaille :

| Chose | Lot | h | Quand |
| --- | --- | --- | --- |
| Coller `92_POUR-LE-QG.md` dans `GAME_DESIGN.md` | QG | — | **tout de suite** (condition de tout le reste) |
| Réponses aux questions 1 à 10 | créateur | — | **faites le 16/11** (`GAME_DESIGN.md` §19) ; reste la façon d'extraire à tout moment (`96`) |
| Tables CSV des lots (partie, combat, piste, pièges et butin revu, économie, progression, interface, monde) | 01.0, 02.0, 03.1, 04.1, 05.2, 06.1, 07.1, 08.0 | ≈ 18 | dès que le QG a écrit les règles |
| Simulateur de l'économie (Python) | 05.1 | 5 | dès que les tables 04 et 06 existent |
| Textes des appels radio et des annonces | 03.17, 07.1 | 3 | tout de suite |
| Pictogrammes SVG du salon | 06.2 | 5 | tout de suite |
| Demandes d'assets (3 choix par besoin) : coques, musée, gestes de menottage, tenue des novices, sons manquants, décor du salon | 07.2, 08.32 (demande), lots 02, 03, 04, 06 | ≈ 3 | tout de suite, en une seule liste (`TASKS/ASSETS-A-FOURNIR.md`) |
| Traduction en 5 langues | 07.22 | 8 | quand les textes français sont stables (J4) |

## Ce qui peut faire dérailler le plan

1. **Le pack du joueur** (RPG_Engine) : le client y décide encore de la vie et des munitions ; tant que `02.2` et `02.2 bis` ne sont pas finies, tout ce qui suit se pose sur le mauvais personnage. Si ces deux choses dépassent 40 h, le chef réexamine la base (`ARCHITECTURE.md` §5) avec le créateur.
2. **Le réseau jamais vu en vrai** : aucun essai à 2 PC ni à 14 joueurs réels à ce jour ; `08.19` (banc 14 + 7 IA) passe tôt, dans J1, pour le découvrir avant de construire la partie.
3. **La police IA en voiture** (46 h en trois marches) : repli prévu sur la police à pied.
4. **Les assets manquants** (coques, musée, décor du salon) bloquent des essais : les demandes partent dès maintenant.
5. **L'usage de la semaine** de Claude Code : les heures ci-dessus ne disent pas combien de jours ; à 6 h de file d'Unreal par jour, J2 demande environ quatre mois et demi avec la marge. Le chef ajuste le rythme.
