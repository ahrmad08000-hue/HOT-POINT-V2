# T04b — La piste : signalements, point chaud, appels radio, posture

> Fiche écrite par le QG le 20/10/2026, après la décision du créateur : **« le point chaud, c'est toi »** (`GAME_DESIGN.md` §5 ; genèse : `Docs/Propositions/Chaleur-point-chaud.md`).
> **Mise au cycle complet le 06/11/2026** par la session **piste** (règle du créateur, `TASKS/_CYCLE_COMPLET.md`) : tous les éléments du système sont listés, chacun avec ses 12 étapes. Étude de l'étape 1 : `TASKS/JEU-piste.md` (jeux comparés, sources, avis des joueurs, méthode Unreal 5.8 vérifiée).
> Règles plus récentes que la fiche du 20/10, appliquées ici (`CLAUDE.md`, « la règle la plus récente gagne ») : `TEMOIN` en J1 (`GAME_DESIGN.md` §5, « La piste », tableau des sources, 06/11) ; `TRACEUR_SAC` avec la balise du yacht en J2 (§6, « La carte vivante » (le yacht), 06/11) ; `CAMERA_LIEU` et `VU_VIGILE` (carte vivante validée le 06/11, `TASKS/TM3-fonctions-elements.md` l.43) ; gardes = policiers IA postés (même fiche, décision 2) ; tout vol remarqué sur un civil rend recherché (§6, « Les civils »).

| Champ | Valeur |
| --- | --- |
| Statut | étapes 1 et 2 faites (étude, fiche, relecture par un agent neuf) ; **4 questions au créateur répondues le 06/11 au soir** (« Oui, les 4 » : Q1 B, Q2 A, Q3 B, Q4 A) ; code après l'accord d'Ibrahim sur les ajouts de Core (section « Interfaces ») et un tour de code et d'Unreal donné par la session d'origine (remise à jour de `main` faite le 06/11, commit 6e4146ff) |
| Agent | Claude Code d'Ahrmad, **session piste** (dossier `Heat/`) |
| Modèle | Opus 5.5 |
| Réseau | **Le serveur décide de tout** : rapports, délais, points chauds, appels radio, description, posture. Un client ne fait que recevoir : son propre point chaud (au propriétaire), la posture et la description (à tous), les points chauds et les appels radio (aux policiers seulement). Un client n'envoie rien à la piste |
| Branche | tout sur la branche TM3, qui contient désormais la conduite, `main` et la ville neuve (fusion d194f68f, règle de la session d'origine du 06/11) : `enregistrer.py --seulement=<chemins> --pousser` ; chemins de code déjà prévus : `Source/HotPoint/Heat`, `Data/Signalements.csv`, `Piste.csv`, `Chaleur.csv`, `ChaleurActes.csv` ; ajoutés le 06/11 (commit cdef336) : `Data/Oubli.csv`, `Tests/HotPointT04bTest.cpp`, `Tests/HotPointT04Test.cpp`, les 5 tables `DT_*` (verrou LFS), `Source/HotPoint/Data/HotPointLignesPiste.h/.cpp` ; `Tests/HotPointT03Test.cpp` et `Tests/HotPointOutilsEditeur.cpp` à tour de rôle (demander le tour) ; les 3 structures existantes de `HotPointLignesJeu.h` (palier, acte, oubli) : accordées le 06/11, à tour de rôle ; compilation et Unreal à tour de rôle, créneau donné par la session d'origine |
| Dépend de | T04 (fait), T07a (fait) ; J1 : T06a (alarme de lieu), T09a (« vu par un policier humain », écran) ; J1 : TM2 (témoins) ; J2 : T05c (rafales), T07c (caméras, gardes), T06f (yacht, balise) ; TB1 (banque) |
| Taille | M pour le cœur et les sources de J1 (2 à 3 séances) ; chaque source de J2 et de la version 1 : S, avec le lot qui l'amène |

## Objectif

La police n'apprend un délit que par un **signalement** : une source réelle (alarme, témoin, caméra, garde, traceur, coup de feu, policier qui voit), un délai, une précision, une répétition, une description. Le **central** traite chaque signalement selon le **palier** du bandit, en fait un **point chaud** (cercle sur la carte de la police, qui vieillit puis disparaît) et un **appel radio** en texte pour les policiers humains. Le bandit voit **son propre point chaud** et ce qui le trahit. Un acte de violence signalé le rend **« armé »**. Les policiers IA reçoivent les mêmes zones qu'aujourd'hui (`OnZoneRecherche`), calculées autrement.

## Tableau de suivi (règle du cycle complet)

Légende : ✅ fait (preuve) ; ⏳ en cours ; ❓ question posée au créateur (date) ; ⬜ pas commencé. Étapes : 1 se renseigner ; 2 fiche ; 3 données ; 4 serveur ; 5 contenu ; 6 interface ; 7 camps et PNJ ; 8 liens ; 9 essais ; 10 essai du créateur ; 11 revue « rien ne manque » ; 12 clôture.

| Élément | Quand | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| C1 Le signalement (forme commune) | J1 | ✅ JEU-piste §2-§6 | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| C2 Traitement par le palier | J1 | ✅ JEU-piste §6 | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| C3 Le point chaud | J1 | ✅ JEU-piste §2, §6 | ✅ Q1 B (06/11) | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| C4 Vieillissement et rediffusion | J1 | ✅ JEU-piste §6 | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| C5 Piste perdue | J1 | ✅ JEU-piste §2, §6 | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| C6 Alerte du palier 3 et traque du palier 4 | J1 | ✅ JEU-piste §6 | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| C7 La description | J1 | ✅ JEU-piste §2, §6 | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| C8 La posture « armé » | J1 | ✅ JEU-piste §6 | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| C9 Ce que voit le bandit | J1 | ✅ JEU-piste §5 | ✅ Q2 A (06/11) | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| C10 Appels radio | J1 | ✅ JEU-piste §4 | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| C11 Carte de la police | J1 | ✅ JEU-piste §4 | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| C12 Ménage de `Chaleur.csv` | J1 | ✅ (fiche du 20/10, règle 8) | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| C13 Répartition des policiers IA | J1 (T07b) | ✅ JEU-piste §6 | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| C14 Plancher de chaleur de l'argent sale | V1 (billets, argent-sac) | ✅ GD §4 ; proposition du QG | ❓ argent chaud ou froid : proposition du QG à valider par le créateur (07/11) | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| S1 `ALARME_LIEU` | J1 ; J2 ; TB1 | ✅ JEU-piste §3, §6 | ✅ Q1 B (06/11) | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| S2 `ALARME_VOITURE` | J1 | ✅ JEU-piste §6 | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| S3 `VU_POLICIER_IA` | J1 | ✅ JEU-piste §2, §6 | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| S4 `VU_POLICIER_HUMAIN` | J1 (T09a) | ✅ JEU-piste §6 | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| S5 `COUP_DE_FEU`, `RAFALE` | J2 (`GAME_DESIGN.md` §5, « La piste », tableau des sources) | ✅ JEU-piste §2, §6 | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| S6 `TEMOIN` | J1 (TM2) | ✅ JEU-piste §2, §3, §6 | ✅ Q1 B, Q2 A (06/11) | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| S7 `CAMERA_LIEU` | J2 ; TB1 | ✅ JEU-piste §3, §6 | ✅ Q1 B (06/11) | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| S8 `VU_VIGILE` | J2 | ✅ JEU-piste §3, §6 | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| S9 `TRACEUR_SAC` et zones muettes | J2 ; TB1 ; V1 | ✅ JEU-piste §3, §6 | ✅ Q3 B, Q4 A (06/11) | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| S10 `ANNONCE` (appel sans suspect) | J2 | ✅ JEU-piste §4 | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| S11 `TRACEUR_VOITURE` | V1 | ✅ JEU-piste §3, §6 | ✅ Q3 B (06/11) | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| S12 `CAMERA_CARREFOUR` | V1 | ✅ JEU-piste §2, §6 | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| S13 `TEMOIN_VOITURE` | V1 | ✅ JEU-piste §6 | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| S14 Brouillage du relais radio | V1 | ✅ JEU-piste §6 | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| S15 Tenue signalée | V1 | ✅ JEU-piste §2 | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| S16 Traînée et direction | V1 | ✅ JEU-piste §4 | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| S17 La prime | V1 | ✅ JEU-piste §3, §6 | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| S18 `CACHETTE_VUE` | J2 (T06e) | ✅ JEU-piste §6 | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| S19 `APPEL_FIGURANT` | Après TM2 | ✅ JEU-piste §6 | ❓ question d'Ibrahim (plan §7, « Police ») | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| S20 Voix de la radio | V1 | ✅ JEU-piste §4 | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| S21 `ENREGISTREUR` (enregistreur des caméras d'un commerce) | J3 (T06c O12) | ✅ JEU-piste §6 | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| S22 `ALARME_SILENCIEUSE` (gros lieu) | J2 (armurerie grise, Q10 A de la fouille) ; V1 (autres gros lieux) | ✅ GD §4, §5 | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| S23 `BLANCHIMENT` | V1, après l'ARRÊT J2 | ✅ GD §16 | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| S24 `INDICE` (douilles d'une scène de tir) | V1 | ✅ pack `Crime_Scenes` ; qb-policejob | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| A1 Colonnes `violence` et `signalement` | J1 | ✅ JEU-piste §6 | ✅ | ✅ 07/11 | ✅ 07/11 | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ✅ T04b.Tables, T04b.Statut | ⬜ |
| A2 `PERCUTER_POLICIER`, `RENVERSER_POLICIER`, `VOL_VOITURE_POLICE` | J2 (T08b, T02g1) | ✅ JEU-piste §6 | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| A3 `CAMBRIOLAGE_DISCRET` | J1 (T06a) | ✅ JEU-piste §6 | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| A4 `VOL_CIVIL_DISCRET`, `VOL_CIVIL_REMARQUE`, `VOL_CIVIL_ARRACHE` | J1 (TM2) | ✅ JEU-piste §6 | ✅ Q5 B (créateur, 07/11) | ✅ 07/11 | ✅ 07/11 | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ✅ T04b.Tables, T04b.Statut | ⬜ |
| A5 Actes de la carte vivante | J2 ; V1 | ✅ JEU-piste §6 | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| A6 Actes des commerces, distributeurs, banque | J2 ; TB1 | ✅ JEU-piste §6 | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| A7 `BRAQUAGE_CIVIL` et `BRAQUAGE_GERANT` (menacer l'employé) | J2 (T06d-2, TM2) | ✅ JEU-piste §6 | ✅ décidé par le créateur (06/11 au soir) | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| A8 `CIVIL_TUE`, `GERANT_TUE` et source `CORPS_TROUVE` | Avec les civils (TM2) et les armes (J2) | ✅ JEU-piste §6 | ✅ « Vrai criminel gagne » (créateur, 07/11) | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| T1 Réseau, serveur dédié, client tricheur | J1 | ✅ JEU-piste §7 | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| T2 Arrivée en cours de partie | J1 | ✅ JEU-piste §7 | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| T3 Départ, arrestation, changement de camp | J1 | ✅ JEU-piste §7 | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| T4 Charge à 15 joueurs | J1 | ✅ JEU-piste §7 | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| T5 Mesures de partie | J1 (T10a) | ✅ JEU-piste §6 | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| T6 Trois versions (ARRÊT J1) | J1 | ✅ JEU-piste §6 | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| T7 Dispositifs de surveillance | J2 (3 lieux gris, Q10 A de la fouille) ; V1 (les autres) | ✅ GD §4 ; catalogue du QG | ✅ quartier gris validé (Q8 A de la fouille, 07/11) ; ❓ reste du catalogue à valider | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| T8 Ce que la piste donne aux autres systèmes (traqué, vu, piste perdue) | J1 ; V1 | ✅ GD §4, §16 | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |

## Ce qui existe déjà

- **Heat** (`Source/HotPoint/Heat/HotPointChaleur.*`, T04) : chaleur 0 à 100, 4 paliers, barre d'oubli, statut recherché. La **zone de recherche** est donnée à période fixe par palier (`DonnerLaZone`, `Chaleur.csv` : 300 m / 60 s, 150 m / 30 s, 50 m / 10 s, 10 m / 5 s). Heat écoute `OnCrime`, `OnMonte`, `OnVuParPolice`, `OnPlanque`, `OnButinPorte`.
- **Core** (`Source/HotPoint/Core/`) : `FHotPointCrime` (type, auteur, victime, lieu, butin, acte) ; `AHotPointEtatJoueur` (`Chaleur`, `Oubli`, `Reperage` répliqués au propriétaire avec `COND_OwnerOnly`, `HotPointEtatJoueur.cpp` l.87-89) ; le canal `UHotPointEvenements`.
- **Police** (T07a) : écoute `OnZoneRecherche`, envoie chaque policier IA chercher dans le cercle (`DefinirZone`), diffuse `OnVuParPolice` au premier policier qui voit et au dernier qui ne voit plus (`HotPointPolice.cpp` l.313-340).
- **Armes** (T05b) : chaque tir et chaque coup diffuse déjà `OnCrime` avec l'acte de `Armes.csv` (`HotPointArmes.cpp` l.490, l.676).
- **Crime** (T04) : statut recherché, alarme de la voiture volée (`OnCrime`, type `VolVoiture`).
- **Carte** : `Data/VilleNeuve/Quartiers.csv` (nom lisible de chaque quartier : « Centre-ville », « Cité Nord »…), `LieuxPlan.csv` (quartier de chaque lieu), `Reperes_VilleNeuve.csv` (`CAMERA_JETEE_RACINE`, `CAMERA_PONTON`, `CAMERA_PHARE`, `GUERITE_JETEE`, `COFFRET_PHARE`).
- Essais : `Tests/HotPointT04Test.cpp` (banc solo de Heat à temps fixe, `Avancer(DeltaS)`), `Tests/HotPointT07aTest.cpp`, bancs à 2 joueurs de `HotPointT05aTest.cpp` (50 ms par sens, 1 % de pertes) et serveur dédié simulé de `Personnages/Tests/HotPointTP1ReseauTest.cpp` (l.656, l.692).

## Les règles communes

1. **Rapport et signalement.** Une source envoie un **rapport** au central (ce qu'elle a vu, où, quand). Le central en fait un **signalement** après le délai de la source et le délai du palier. Rien d'autre ne donne une position à la police (`GAME_DESIGN.md` §5, « La piste », tableau des sources).
2. **Le délai compte deux fois** : délai de la source (le témoin met 15 s à appeler), puis délai de traitement du palier (20 / 10 / 5 / 2 s). La précision est celle de la source multipliée par celle du palier (× 2 / × 1,5 / × 1 / × 0,5). Exemple de `GAME_DESIGN.md` §5, « La piste », tableau des paliers : alarme de supérette au palier 1 = cercle de 60 m, 20 s plus tard.
3. **L'information la plus récente gagne.** Un signalement traité remplace le point chaud du bandit si ce qu'il a vu est **plus récent** que ce qu'avait vu le point chaud actuel. Sinon il ne change pas le cercle, mais il part quand même en appel radio (la police sait qu'il y a eu un témoin). Réel : on suit le dernier renseignement, pas le dernier appel reçu.
4. **Le centre.** Alarme, caméra, traceur : le centre est le lieu ou la position mesurée. Témoin et coup de feu : la position du bandit, décalée au hasard d'au plus la moitié de la précision (le témoin estime, le tir s'entend de loin) ; la **précision est un rayon** (pas un diamètre) ; avec un décalage d'au plus la moitié du rayon, le bandit est dans la moitié intérieure du cercle au moment où on l'a vu, ce qui laisse de la marge s'il court plus vite que la vitesse présumée (course à 6 m/s, `Joueur.csv`, contre 3 m/s présumés). Policier qui voit, traque : la position vraie. Colonne `decalage_pct` de `Signalements.csv` : 50 pour `TEMOIN`, `TEMOIN_VOITURE`, `COUP_DE_FEU`, `RAFALE`, 0 sinon (JEU-piste §6 : ps-dispatch, point exact pour un magasin, cercle décalé pour un tir).
5. **Une répétition par source et par bandit** : deux rapports de la même source pour le même bandit sont espacés d'au moins `repetition_s` ; un rapport plus rapproché est ignoré (ni cercle ni appel radio).
6. **Le point chaud est par bandit recherché** (« le point chaud, c'est toi »). Un joueur non recherché n'a jamais de point chaud ni de chaleur venue d'un rapport ; un rapport sur lui donne **seulement un appel radio**, sans cercle (exemple : gérant qui fuit parce qu'une arme est sortie dans son commerce, sans vol : « [Témoin] Individu armé, Bar-tabac du Port »). La police peut aller voir, mais ne peut rien faire tant qu'il n'est pas recherché (`GAME_DESIGN.md` §8). `VU_VIGILE` en zone privée (S8) passe par l'alarme du lieu, qui le rend recherché. **Un témoin, une caméra, un garde ou un policier ne signalent que les bandits qu'ils voient** (`GAME_DESIGN.md` §5, « La piste », tableau des sources). Seule l'alarme d'un lieu, qui ne voit personne, pose la question des complices présents : question Q1.
7. **Jamais de position en continu** : hors traque du palier 4, la position vraie n'est donnée que par un signalement, avec sa précision et son délai.
8. **Le serveur décide** : tout le calcul est dans `UHotPointPiste` (serveur). Les clients ne reçoivent que ce qui les concerne (T1). Aucun appel du client vers la piste.
9. **Aucun chiffre dans le code** : `Signalements.csv`, `Piste.csv`, `Chaleur.csv`, `ChaleurActes.csv`, `Oubli.csv`.
10. **D'où vient la source d'un crime** (`OnCrime`), selon son type, sans toucher Core. **Un acte sans type naturel** (vol sur un civil, dégradation, sabotage, braquage, menace, marqueurs) **se diffuse avec le type `ButinPorte`** : le type par défaut de `FHotPointCrime` est `Alarme` (`Core/HotPointTypes.h`), qui donnerait un signalement d'alarme et rendrait toujours recherché (lot 1, 07/11 : `UHotPointCrimes::RendRecherche`). Ensuite : type `Alarme` → `ALARME_LIEU` (sauf avec l'acte `CAMBRIOLAGE_DISCRET` : l'alarme silencieuse d'un gros lieu crocheté → `ALARME_SILENCIEUSE`, S22 ; l'émetteur n'envoie un crime `Alarme` que si le lieu **a** une alarme : colonne `alarme` de `Lieux.csv`, demandée à la session fouille ; colonne `signalement` de `Data/VilleNeuve/Fonctions.csv` pour la carte vivante, TMF l.331 : une station-service sans alarme ne donne que sa caméra, un restaurant rapide que ses témoins) ; type `VolVoiture` → `ALARME_VOITURE` ; type `Tir` → la colonne `signalement` de l'acte (`COUP_DE_FEU` ou `RAFALE`) ; les autres types (`Coup`, `ObjetIllegalSorti`, `ButinPorte`) → aucune source : ces délits ne sont connus que par un témoin, une caméra ou un policier.
11. **Chaleur 0** : le bandit n'est plus recherché (`GAME_DESIGN.md` §5, « Se faire oublier ») ; son point chaud et ses appels radio sont retirés tout de suite, même si la piste était encore active.
12. **Heure et météo** : aucun effet sur la piste (`GAME_DESIGN.md` §6, « L'heure et la météo »). Effets indirects seulement : moins de civils la nuit (densité de TM2), commerce fermé = pas de gérant ni de client.

## Les éléments

Forme de chaque élément : **Bandit** (ce qu'il fait), **Police** (humains et IA), **PNJ**, **Voit et entend**, **Si ça rate**, **Chiffres** (source), **Carte**, **Liens**, **Essais**.

### Le cœur de la piste

#### C1 — Le signalement (forme commune)

- **Bandit** : il déclenche des rapports par ses actes (forcer, tirer, voler, être vu) ; il les évite par son jeu (crocheter, éviter les témoins et les caméras, ne pas tirer).
- **Police** : reçoit le signalement traité (C3, C10, C11) ; les policiers IA reçoivent la zone (`OnZoneRecherche`).
- **PNJ** : témoins, gérants, gardes, caméras, traceurs : ils envoient des rapports (S1 à S13).
- **Voit et entend** : rien en propre (voir C9, C10, C11).
- **Si ça rate** : un rapport sur un joueur non recherché ne donne qu'un appel radio (règle 6) ; un rapport d'une source inconnue de `Signalements.csv` est refusé et écrit au journal (`LogHotPointPiste`).
- **Chiffres** : `Signalements.csv`, colonnes `Name, delai_s, delai_tenu_par_source, precision_m, decalage_pct, repetition_s, direction, description, muet_planque, muet_sous_terre, radio_libelle, radio_priorite, version`. Valeurs : JEU-piste §6 (une ligne par source, avec sa source).
- **Carte** : la position vient du rapport (lieu, caméra, bandit vu).
- **Liens** : chaleur (le palier fixe le traitement, C2) ; recherché (seul un recherché a un point chaud) ; sources des autres systèmes par `OnCrime` et l'événement d'entrée `OnRapport` (section « Interfaces »).
- **Essais** : `HotPoint.T04b.Tables` (lecture des 4 CSV, aucune colonne manquante) ; `HotPoint.T04b.Rapport` (source inconnue refusée ; répétition respectée ; rapport sur un non-recherché : appel radio, ni cercle ni chaleur).

#### C2 — Le traitement par le palier

- **Bandit** : plus il chauffe, plus vite et plus précisément la police apprend.
- **Police** : au palier 1, le cercle arrive 20 s après le rapport, deux fois plus grand ; au palier 4, 2 s après, deux fois plus petit.
- **PNJ** : aucun.
- **Voit et entend** : le bandit voit son cercle apparaître après le délai (C9) ; les policiers reçoivent l'appel radio **au moment du traitement** (C10).
- **Si ça rate** : le bandit change de palier pendant l'attente → le délai déjà commencé est gardé, la précision est celle du palier au moment du traitement (le central travaille avec ce qu'il sait quand il traite).
- **Chiffres** : `Chaleur.csv` : `traitement_delai_s` 20 / 10 / 5 / 2 ; `precision_mult` 2 / 1,5 / 1 / 0,5 (`GAME_DESIGN.md` §5, « La piste », tableau des paliers ; repères JEU-piste §6).
- **Carte** : aucune.
- **Liens** : chaleur (palier) ; police IA (zone).
- **Essais** : `HotPoint.T04b.Traitement` : alarme au palier 1 → rien avant 20 s, cercle de 60 m à 20 s ; au palier 4 → 15 m à 2 s ; palier qui monte pendant l'attente.

#### C3 — Le point chaud

- **Bandit** : il a au plus **un** point chaud ; un nouveau signalement le déplace (règle 3).
- **Police** : les policiers IA cherchent dans le cercle (T07a, inchangé) ; les policiers humains le voient sur leur carte (C11).
- **PNJ** : policiers IA (cherchent dans le cercle).
- **Voit et entend** : C9 (bandit), C11 (police).
- **Si ça rate** : deux signalements traités au même instant → le plus précis gagne ; à précision égale, le plus récent.
- **Chiffres** : forme `FHotPointPointChaud` : centre, rayon (cm), âge (s), heure de l'observation, source, description (voiture ou à pied), direction (si la source la donne).
- **Carte** : cercle au sol ; le rayon ne dépasse jamais `rayon_max_m`.
- **Liens** : police IA (`OnZoneRecherche`, signature inchangée) ; complices d'une alarme : Q1 B (décidé par le créateur le 06/11 au soir, « Oui, les 4 ») : l'alarme d'un lieu signale tous les bandits recherchés à moins de 30 m du lieu au moment où elle part.
- **Essais** : `HotPoint.T04b.PointChaud` : règle 3 (un témoin traité après un « vu » plus récent ne déplace pas le cercle mais donne un appel radio) ; règle 4 (décalage du témoin dans la moitié de la précision, 1 000 tirages).

#### C4 — Le vieillissement et la rediffusion

- **Bandit** : s'il reste invisible, le cercle grandit et la police s'éparpille.
- **Police** : le cercle grandit de 3 m/s (à pied) ou 12 m/s (en voiture, d'après la description), plafond 400 m ; la zone est rediffusée aux IA quand le rayon a pris 10 m, au plus toutes les 5 s ; la couleur pâlit avec l'âge (affichage T09a).
- **PNJ** : policiers IA (nouvelle zone).
- **Voit et entend** : les deux camps voient le cercle grandir (C9, C11).
- **Si ça rate** : un client qui perd un paquet reçoit l'état suivant (propriétés répliquées, pas de messages à rejouer).
- **Chiffres** : `Piste.csv` : `vitesse_presumee_pied_m_s` 3, `vitesse_presumee_voiture_m_s` 12, `rayon_max_m` 400 (`GAME_DESIGN.md` §5, « La piste » ; repères JEU-piste §6) ; `rediffusion_pas_m` 10 et `rediffusion_periode_s` 5 (fiche du 20/10) sont des réglages de débit réseau, sans effet de jeu visible : 5 s = l'attente par type d'alerte de ps-dispatch (JEU-piste §3) ; 10 m = deux fois la précision d'un policier qui voit (5 m), en dessous la différence ne change rien pour les IA.
- **Carte** : aucune.
- **Liens** : police IA ; description (C7 décide « à pied » ou « en voiture »).
- **Essais** : `HotPoint.T04b.Vieillissement` : 3 m/s à pied, 12 m/s en voiture, plafond, rediffusion par pas et par période.

#### C5 — La piste perdue

- **Bandit** : 90 s sans signalement : la police perd sa trace.
- **Police** : plus aucune zone diffusée pour ce bandit ; les policiers IA finissent le dernier cercle puis se retirent (règle de T07a) ; le point disparaît de la carte des policiers humains ; appel radio « [Piste perdue] <quartier du dernier cercle> » (C10).
- **PNJ** : policiers IA.
- **Voit et entend** : le bandit voit son cercle disparaître (C9).
- **Si ça rate** : la chaleur et le statut recherché ne changent pas (c'est la barre d'oubli qui les fait baisser, T04) ; le prochain signalement recrée un point chaud.
- **Chiffres** : `Piste.csv` : `piste_oubli_s` 90 (`GAME_DESIGN.md` §5, « La piste » ; repères JEU-piste §6).
- **Carte** : aucune.
- **Liens** : barre d'oubli (inchangée) ; police IA (retrait) ; renforts du palier 4 (proposition du créateur du 07/11, `GAME_DESIGN.md` §16 : +2 policiers IA par bandit, retirés 90 s après la piste perdue, plafond +6 ; Ibrahim, T11) : ils lisent la piste perdue dans le point chaud effacé (T8).
- **Essais** : `HotPoint.T04b.PistePerdue` : à 90 s plus aucune zone et un appel « [Piste perdue] » ; nouveau signalement → nouveau point chaud ; chaleur qui tombe à 0 pendant une piste active → point chaud et appels retirés tout de suite (règle 11).

#### C6 — L'alerte du palier 3 et la traque du palier 4

- **Palier 3, la ville en alerte** (décision du créateur du 07/11, « discret ou bruyant », `GAME_DESIGN.md` §5 ; ajout du QG à cette fiche) : une zone de **100 m** de rayon (hypothèse du QG ; la précision est un rayon, règle 4) toutes les **10 s**, même sans source : signalement `ALERTE`, sans délai de traitement. Son centre est **décalé** au hasard d'au plus la moitié du rayon (règle 4) : un cercle centré sur la vraie position la donnerait. Elle ne remplace le point chaud que s'il est plus vieux que 10 s ou plus large que 100 m (règle 3 : un « vu » de 5 m vieux de 3 s reste). Muette en planque et au point d'extraction, comme la traque. Appel radio « [Alerte] <quartier> », regroupé par la règle de fusion de C10. Raison (GD §5) : un joueur discret qui enchaîne les coups finit traqué. Un bandit qui atteint le palier 3 par des délits discrets seulement, donc sans être recherché (A4), le devient à ce moment : la zone d'alerte le concerne (règle 6).

- **Bandit** : au palier 4, la ville entière le suit : position presque exacte toutes les 5 s, sauf en planque ou au point d'extraction.
- **Police** : signalement `TRAQUE` (centre vrai, 10 m, palier 4 seulement, sans délai de traitement).
- **PNJ** : policiers IA.
- **Voit et entend** : le bandit voit son cercle se recaler toutes les 5 s ; appel radio « [Traque] », regroupé par la règle de fusion de C10 (pas une ligne toutes les 5 s).
- **Si ça rate** : en planque ou à l'extraction, la traque se tait ; le dernier point chaud vieillit normalement.
- **Chiffres** : `Chaleur.csv` : `traque_periode_s` 0 / 0 / **10** / 5, `traque_rayon_m` 0 / 0 / **100** / 10 et `traque_decalage_pct` 0 / 0 / 50 / 0 (palier 3 : `GAME_DESIGN.md` §5, décision du créateur du 07/11, chiffres du QG à tester à l'ARRÊT J2 ; palier 4 : `GAME_DESIGN.md` §5, « La piste », tableau des paliers : 5 s, « presque exacte » ; 10 m = l'actuelle ligne `PALIER_4` de `Chaleur.csv`, gardée ; repères : révélation de Hunt à ≈ 10 m, traceur réel toutes les 6 s, JEU-piste §3).
- **Carte** : planques et extractions (`Lieux_VilleNeuve.csv`, `OnPlanque`).
- **Liens** : planque (T08a, `OnPlanque`) ; barre d'oubli du palier 4 (en planque seulement, T04).
- **Essais** : `HotPoint.T04b.Traque` : toutes les 5 s au palier 4 ; au palier 3, zone de 100 m décalée toutes les 10 s, qui ne remplace pas un « vu » récent ; rien aux paliers 1 et 2 ; suspendue en planque.

#### C7 — La description

- **Bandit** : chaque signalement note sa voiture (ou « à pied »). Changer de voiture, ou en descendre, fait qu'il **ne correspond plus**.
- **Police** : `bCorrespondDescription` répliqué à tous ; quand il est faux, la jauge de repérage des IA est 2 fois plus lente et l'étiquette rouge n'apparaît qu'à 20 m (`Police.csv` et T09a : Ibrahim, colonnes `jauge_mult_hors_description`, `etiquette_hors_description_m`, demandées par cette fiche).
- **PNJ** : policiers IA (jauge).
- **Voit et entend** : le bandit voit l'icône « voiture signalée » (C9) tant qu'il est dans la voiture signalée ; elle s'éteint quand il en change.
- **Si ça rate** : une voiture détruite ou saisie compte comme « descendu ». Un nouveau signalement remet la description à jour (vrai).
- **Chiffres** : × 2 et 20 m (`GAME_DESIGN.md` §5, « La piste ») ; repères JEU-piste §2.
- **Carte** : aucune.
- **Liens** : conduite (`OnMonte`, `OnDescendu`) ; barre d'oubli (le bonus « changer de voiture » de T04 reste) ; tenue en V1 (S15).
- **Essais** : `HotPoint.T04b.Description` : monter dans une autre voiture → faux ; descendre → faux ; nouveau signalement → vrai.

#### C8 — La posture « armé »

- **Bandit** : un acte de violence signalé (coup, tir, percuter un policier, voler une voiture de police) le rend « armé » : la police IA lui tire dessus. Sans violence, il reste « à interpeller » (plaqué, menotté).
- **Police** : `bArmeSignalee` répliqué à tous ; la police IA ne tire que s'il est vrai (T07b, Ibrahim).
- **PNJ** : policiers IA.
- **Voit et entend** : le bandit voit son icône de posture (T09a) ; les policiers voient « armé » dans l'appel radio.
- **Si ça rate** : la posture est posée **au moment du rapport**, pas après le délai du palier (le policier visé n'attend pas 20 s pour savoir qu'on lui tire dessus ; réel : les agents sur place réagissent tout de suite). Elle retombe quand le bandit perd un palier sans nouvelle violence depuis. Un coup de couteau est signalé s'il est vu par un policier ou un témoin, ou s'il touche un policier.
- **Chiffres** : colonne `violence` de `ChaleurActes.csv` (A1).
- **Carte** : aucune.
- **Liens** : armes (T05b, `OnCrime`) ; police IA (T07b) ; arrestation (remise à faux, T3).
- **Essais** : `HotPoint.T04b.Posture` : tir → vrai tout de suite ; cambriolage → reste faux ; baisse de palier sans violence → faux ; baisse avec violence récente → reste vrai.

#### C9 — Ce que voit le bandit

- **Bandit** : il voit **son** point chaud (où on le cherche, à quelle précision, depuis quand), sa posture, et ce qui le trahit : « voiture signalée », « vu », « sac à traceur » (dès S9), « tenue signalée » (V1). Il ne voit ni les appels radio ni les points chauds des autres bandits (règle du créateur du 20/10 : **son** point chaud). Le témoin qui appelle : Q2 A (décidé par le créateur le 06/11 au soir, « Oui, les 4 ») : un téléphone se voit au-dessus du civil pendant son appel (15 s), pour tout joueur à moins de 30 m.
- **Police** : rien de plus.
- **PNJ** : aucun.
- **Voit et entend** : dessin par T09a (Ibrahim) ; un son court quand un nouveau cercle apparaît (session sons, TS3).
- **Si ça rate** : le client n'écrit rien ; ce qu'il croit voir chez lui n'a aucun effet.
- **Chiffres** : mis à jour au plus toutes les `rediffusion_periode_s` (5 s).
- **Carte** : sur la mini-carte ronde du bandit (`STYLE.md` l.57).
- **Liens** : interface T09a ; états `PointChaud`, `bCorrespondDescription`, `bArmeSignalee`, `bTraceurActif` dans `AHotPointEtatJoueur`.
- **Essais** : `HotPoint.T04b.Reseau` (le propriétaire reçoit son point chaud ; l'autre joueur ne le reçoit pas).

#### C10 — Les appels radio

- **Bandit** : aucun appel ne lui arrive (il voit son cercle, C9).
- **Police** : chaque signalement traité devient un appel radio en texte, chez **tous les policiers humains** : « [Alarme] Supérette, Centre-ville — il y a 20 s » ; « [Témoin] Sportive rouge, vers le nord, Cité Nord — il y a 15 s » (la catégorie et la couleur de la voiture viennent de la colonne `libelle_radio` de `Data/Carrosseries.csv` et de la couleur de la voiture, demandées à la session conduite ; sans elles : « voiture ») ; « [Coup de feu] Port — il y a 2 s — armé ». L'« il y a » se compte chez chaque joueur à partir de l'heure du serveur. Les derniers appels restent dans une liste ; une ligne disparaît quand elle a dépassé `radio_duree_s`, ou quand son bandit est arrêté, déconnecté, ou retombé à chaleur 0.
- **PNJ** : aucun (les policiers IA ont la zone, pas le texte).
- **Voit et entend** : liste en haut à droite et bip court (T09a ; son : TS3) ; voix en V1.
- **Si ça rate** : un policier qui arrive en cours de partie reçoit la liste en cours (T2). Un nom de lieu manquant : le quartier seul (« Centre-ville »).
- **Chiffres** : `Piste.csv` : `radio_appels_max` 4 (lignes visibles), `radio_duree_s` 120 (durée de vie d'une ligne), `radio_fusion_s` 45 et `radio_fusion_m` 50 (**seule règle contre la pluie d'appels**, pour toutes les sources : même source, même bandit, moins de 45 s depuis la dernière mise à jour de la ligne, et à moins de 50 m **ou** dans le même quartier → la ligne est mise à jour, position et heure comprises, au lieu d'en ajouter une ; ainsi un « vu » toutes les 2 s, une caméra toutes les 15 s ou la traque toutes les 5 s ne noient pas la liste, même pour une voiture rapide qui sort des 50 m en 4 s) ; repères ps-dispatch (4 alertes, repère 2 min, fusion 45 s / 50 m) et l'avis « les petites alertes noient les grosses » (JEU-piste §3, §6). Libellés : colonne `radio_libelle` ; son normal ou urgent : colonne `radio_priorite` de `Signalements.csv` (urgent pour un tir, un garde, et toute source qui rend « armé »).
- **Carte** : le texte prend le nom lisible du lieu (`nom_affiche`, par `HotPointLieuxGeometrie::LieuA`, module `Data`) et le quartier (`Quartiers.csv`, colonne `titre`) ; la direction en 8 points (nord, nord-est…).
- **Liens** : interface T09a ; « je prends l'appel » en V1 (TI1, Ibrahim).
- **Essais** : `HotPoint.T04b.Radio` : texte attendu pour chaque source ; liste limitée à 4 ; ligne retirée à 120 s, à l'arrestation, à la déconnexion, à chaleur 0 ; fusion (un « vu » répété 30 s = une seule ligne ; une voiture qui traverse un quartier à 12 m/s = une ligne) ; `HotPoint.T04b.Reseau` : seuls les policiers reçoivent la liste.

#### C11 — La carte de la police

- **Bandit** : il ne la voit pas.
- **Police** : tous les points chauds actifs, sans nom de joueur (un numéro par piste) : centre, rayon, âge, couleur du palier, description (icône voiture ou à pied), posture.
- **PNJ** : aucun.
- **Voit et entend** : dessin par T09a.
- **Si ça rate** : un client de bandit n'a jamais cette liste (l'acteur du central n'est pas pertinent pour lui).
- **Chiffres** : aucun en propre.
- **Carte** : coordonnées du monde.
- **Liens** : interface T09a ; carte de la ville en V1 (TI1).
- **Essais** : `HotPoint.T04b.Reseau` ; `HotPoint.T04b.ServeurDedie`.

#### C12 — Le ménage de `Chaleur.csv`

- **Bandit**, **Police**, **PNJ** : rien ne se voit ; les périodes fixes des paliers 1 à 3 disparaissent (remplacées par les signalements).
- **Si ça rate** : `HotPoint.T03.Livrees` signale une table qui ne correspond plus.
- **Chiffres** : colonnes retirées : `zone_rayon_m`, `zone_periode_s`, `zone_sur_dernier_delit`, `zone_decalage_pct` (règle « rien de mort dans le code ») ; Core n'en lit aucune (recherche du 06/11 : seuls `Heat/HotPointChaleur.cpp` et `Tests/HotPointT03Test.cpp` l.169-172, l.285 les lisent), donc le retrait est permis sans l'accord d'Ibrahim (règle de la session d'origine, `TASKS/SESSIONS-SYSTEME.md`) ; les champs que Core lit (`HotPointEtatJoueur.cpp` l.37 : palier, bornes de chaleur) ne changent pas ; essais de `HotPointT03Test.cpp` mis à jour à mon tour ; les 5 s et 10 m du palier 4 passent dans `traque_periode_s` et `traque_rayon_m`.
- **Liens** : essais T04 de zone à période fixe → deviennent des essais de piste.
- **Essais** : `HotPoint.T03.Livrees`, `HotPoint.T04.*` verts.

#### C13 — La répartition des policiers IA

- **Règle** (`GAME_DESIGN.md` §5, « Le central ») : chaque policier IA va sur le point chaud le plus **chaud et le plus frais** ; avec plusieurs bandits recherchés, les IA se répartissent **au prorata des paliers**. Conséquence voulue : la diversion entre bandits marche sans règle spéciale.
- **Qui fait quoi** : le **choix** est dans le central de police (`Police/`, T07b, Ibrahim) ; la piste lui donne tout ce qu'il faut sans nouvel événement : la zone (`OnZoneRecherche`, chaque mise à jour), le palier (état du joueur, Core), l'âge (heure de la dernière zone reçue).
- **Formule proposée à T07b** : score d'une piste = palier × fraîcheur, fraîcheur = 1 − âge / `piste_oubli_s` ; part des IA envoyées sur un bandit = son palier / somme des paliers des recherchés (arrondi, au moins 1 IA par piste active s'il y en a assez).
- **Bandit** : faire du bruit ailleurs attire une part des IA. **Police humaine** : rien de changé (elle choisit). **PNJ** : policiers IA. **Voit et entend** : rien en propre. **Si ça rate** : une seule IA pour deux pistes → elle va sur le meilleur score.
- **Chiffres** : aucun nouveau (palier, `piste_oubli_s`).
- **Carte** : aucune.
- **Liens** : T07b (Ibrahim) ; C3, C5 ; les renforts du palier 4 (version 1, C5) entrent dans la même répartition.
- **Essais** : `HotPoint.T04b.Repartition` (côté piste : deux bandits aux paliers 1 et 3 → les zones, paliers et âges attendus sont bien donnés) ; l'essai de la répartition elle-même (1/4 et 3/4 des IA) est demandé à T07b (`HotPoint.T07b.Repartition`).

#### C14 — Le plancher de chaleur de l'argent sale (version 1)

- **D'où ça vient** : décision du créateur du 07/11, « Ce qu'on porte » (`GAME_DESIGN.md` §4) : l'argent n'a pas de plafond, mais plus un bandit porte de billets, plus sa chaleur monte (« un plancher de chaleur qui grandit avec l'argent porté », hypothèse du QG). La chaleur est dans `Heat/`, le dossier de cette session.
- **Règle proposée** : plancher = argent porté ÷ 400, arrondi vers le bas, au plus 50 (`Docs/Propositions/Relais-cachettes-carte.md` §1 : 3 000 $ de banque → 7 ; 20 000 $ → 50, palier 2 au moins ; 300 $ → 0 : un petit coup ne compte pas). La barre d'oubli (T04) ne fait jamais descendre la chaleur sous le plancher ; un plancher plus haut que la chaleur la remonte. Il disparaît dès que l'argent est déposé (planque, dépôt direct, relais) ou blanchi (l'argent propre ne compte pas). Argent **chaud ou froid** (chaud ÷ 400, froid ÷ 1 600) : proposition du QG, à valider par le créateur ; d'ici là, tout l'argent volé compte comme chaud.
- **Bandit** : sa jauge ne descend plus sous un trait, celui du plancher (dessin : T09a). **Police** : rien de plus ; le plancher garde le bandit recherché, donc plaquable. **PNJ** : aucun.
- **Voit et entend** : le trait sur la jauge de chaleur.
- **Si ça rate** : argent saisi, lâché ou déposé → plancher recalculé tout de suite ; arrestation → chaleur 0 (T3) et argent saisi (T08a).
- **Chiffres** : `Chaleur.csv` : `plancher_diviseur_chaud` 400, `plancher_diviseur_froid` 1 600, `plancher_max` 50 (hypothèses du QG, à tester à l'ARRÊT J2).
- **Carte** : aucune.
- **Liens** : argent-sac (montant porté, chaud ou froid : lu sur le serveur par l'interface de Core `IHotPointPorteur`, `ArgentChaud()` et `ArgentFroid()`, justes après chaque prise, saisie, perte ou mise à l'abri ; l'argent à l'abri ou blanchi ne compte pas : accord d'argent-sac du 07/11, fiche T06s AS1, commit 7ef9d92 ; aucun événement de plus) ; barre d'oubli (T04) ; dépôt direct (T8) ; blanchiment (S23).
- **Essais** : `HotPoint.T04b.Plancher` (3 000 $ portés → la chaleur ne descend pas sous 7 ; dépôt → plancher 0 ; saisie → recalcul ; 300 $ → 0).

### Les sources

Chaque source dit qui envoie le rapport. Les chiffres de chaque ligne sont dans JEU-piste §6, avec leur source.

#### S1 — `ALARME_LIEU`

- **Bandit** : forcer (Maj + E) un point de fouille, une caisse, la porte ou le coffre d'un commerce fermé, un distributeur, le coffre de la banque ou du yacht ; être vu en crochetant par un policier.
- **Police** : signalement 0 s, 30 m, une fois par visite, centre = le lieu.
- **PNJ** : gérant qui appuie sur le bouton sous le comptoir (commerces, décision 4) ; guichetier (banque : **alarme silencieuse**, source à part depuis le 07/11, S22 ; délai de réaction du guichetier dans `Banque.csv`).
- **Voit et entend** : tout le monde entend l'alarme du lieu, sauf l'alarme silencieuse : elle sonne 3 min avec une lampe rouge et s'entend à 100 m (chiffres et sources de la session fouille, `TASKS/JEU-fouille.md` §4 ; son : TS3) ; appel radio « [Alarme] ». La description vient de l'état que la piste suit elle-même (`OnMonte`, `OnDescendu`) : on fouille toujours à pied.
- **Si ça rate** : **un seul signalement `ALARME_LIEU` par lieu tant que l'alarme sonne** (180 s, colonne `alarme_duree_s` de `Data/Fouille.csv` ; `GAME_DESIGN.md` §5, « La piste », tableau des sources « une fois »). La fouille envoie un crime `Alarme` à **chaque bandit** qui force (sa chaleur et son statut sont à lui, `GAME_DESIGN.md` §8) ; un deuxième forçage pendant que l'alarme sonne ne relance ni signalement ni appel radio, mais son auteur reçoit le cercle de cette alarme (il est sur le lieu). Une alarme qui part sur un forçage relâché compte de la même façon. Chaque bandit qui crochète sans être vu reçoit `CAMBRIOLAGE_DISCRET` une seule fois par visite (une visite dure jusqu'à la fin de la recharge de 10 min ; si l'alarme a sonné, la fouille ne l'envoie plus). Ce qui la déclenche, réponses des sessions du 06/11 : **fouille** : crime `Alarme` / `CAMBRIOLAGE` au **début** du maintien de Maj + E, ou quand `OnVuParPolice` arrive pendant un crochetage ; la fin d'une fouille (crime `ButinPorte`, acte `CAMBRIOLAGE_DISCRET` ou aucun) ne donne **aucun** signalement ; **commerces** : bouton du gérant, porte ou coffre forcé quand c'est fermé, portique de sortie des grandes surfaces (version 1 ; dans les petits commerces, c'est le gérant qui voit le vol et appelle : `TEMOIN`, `Qui` = `GERANT`) ; **distributeurs** : début du forçage ; **banque** : bouton du guichetier, caisse, coffre, perceuse ; **commissariat** (T08c) : bouton du comptoir de l'agent d'accueil (comme un gérant : crime `Alarme` sans acte) ; arme sortie dans le hall → l'agent d'accueil lance l'alarme, pas un simple appel radio (réponse 5.3 A du créateur, 06/11 au soir) ; agent d'accueil braqué, frappé ou tué → `BRAQUAGE_CIVIL`, `CIVIL_TUE` (5.8 A) ; armoire de la zone réservée → aucun acte de plus (5.9 A : déjà `CAMBRIOLAGE` en entrant, et vu par `CAMERA_LIEU`) ; 10 voitures volables dans la cour → `ALARME_VOITURE` et `VOL_VOITURE_POLICE` (5.2 A), intrus dans la zone réservée (`CAMBRIOLAGE`), piratage de la porte des cellules (version 1, `GAME_DESIGN.md` §9) ; **son commun à tous les lieux** : 3 min au plus avec une lampe, entendu à 100 m (fouille et distributeurs, mêmes sources). Le nom du lieu vient de `HotPointLieuxGeometrie::LieuA(Monde, Position)` (module `Data`, permis : fonction pure, pas le code de `Crime/`), qui rend le lieu fusionné de `Lieux_VilleNeuve.csv` (position) et `Lieux.csv` (`nom_affiche`, type, `alarme`, `zone_privee`). Un lieu avec `alarme` = 0 n'envoie jamais de crime `Alarme` : son forçage ne donne aucun signalement de lui-même (seulement caméra, témoin, policier) ; son acte `CAMBRIOLAGE` part avec le crime `ButinPorte` de fin (session fouille, T06a E4).
- **Chiffres** : 0 s / 30 m / une fois (`GAME_DESIGN.md` §5, « La piste », tableau des sources).
- **Carte** : lieux (`Lieux_VilleNeuve.csv`, quartier dans `LieuxPlan.csv`).
- **Liens** : fouille (T06a, `OnCrime` type `Alarme`), commerces, distributeurs, banque, yacht ; complices : **Q1 B** (décidé par le créateur le 06/11 au soir, « Oui, les 4 ») : chaque alarme signale **tous les bandits recherchés à moins de 30 m du lieu** au moment où elle part (un cercle par bandit, centre = le lieu, mêmes chiffres) ; un joueur non recherché présent n'a rien (règle 6). Repère : l'alarme de ps-dispatch et de qb-storerobbery signale le lieu, pas une personne (JEU-piste §3).
- **Essais** : `HotPoint.T04b.Sources` (alarme → signalement au bon centre, une fois ; deux bandits qui forcent le même lieu pendant que l'alarme sonne → un seul signalement et un seul appel radio, chacun a sa chaleur et le cercle de l'alarme).

#### S2 — `ALARME_VOITURE`

- **Bandit** : voler une voiture garée (E 2 s).
- **Police** : 0 s, 30 m, une fois ; description = cette voiture.
- **PNJ** : aucun.
- **Voit et entend** : l'alarme de la voiture (T02c ; son : TS3) ; appel radio « [Alarme voiture] ».
- **Si ça rate** : voiture de police volée (dans la rue ou dans la cour du commissariat, T08c E13) : même source, plus l'acte `VOL_VOITURE_POLICE` (A2), qui rend « armé » ; appel radio « [Alarme voiture] Voiture de police volée, Commissariat ».
- **Chiffres** : 0 s / 30 m / une fois (`GAME_DESIGN.md` §5, « La piste », tableau des sources).
- **Carte** : voitures garées (`VoituresGarees_VilleNeuve.csv`).
- **Liens** : crime (T04, type `VolVoiture`) ; description (C7).
- **Essais** : `HotPoint.T04b.Sources`.

#### S3 — `VU_POLICIER_IA`

- **Bandit** : être vu par un policier IA (jauge de repérage pleine, T07a).
- **Police** : 0 s, 5 m, toutes les 2 s tant que vu ; centre = position vraie.
- **PNJ** : policiers IA.
- **Voit et entend** : le bandit voit la jauge (T09a) puis l'icône « vu » ; appel radio « [Vu] », regroupé par la fusion de C10.
- **Si ça rate** : `OnVuParPolice` faux → plus de rapport.
- **Chiffres** : 0 s / 5 m / 2 s (`GAME_DESIGN.md` §5, « La piste », tableau des sources).
- **Carte** : aucune.
- **Liens** : police IA : `OnVuParPolice` est diffusé par le central de police **pour les seuls policiers IA** (au premier qui voit, au dernier qui ne voit plus, `HotPointPolice.cpp` l.313-340) ; la piste le lit donc comme `VU_POLICIER_IA` et répète elle-même le rapport toutes les 2 s tant qu'il est vrai ; barre d'oubli (figée quand vu, T04).
- **Essais** : `HotPoint.T04b.Sources` (vu répété toutes les 2 s à 5 m).

#### S4 — `VU_POLICIER_HUMAIN`

- **Bandit** : être vu par un policier humain (étiquette rouge affichée 1 s).
- **Police** : 0 s, 10 m, toutes les 5 s tant que vu ; automatique, le policier n'a rien à faire.
- **PNJ** : aucun.
- **Voit et entend** : comme S3.
- **Comment ça arrive** : `OnVuParPolice` ne dit pas qui voit et n'est diffusé qu'au premier et au dernier policier IA : il ne peut pas servir aux humains. Le serveur de T09a (Ibrahim) diffuse donc, tant que l'étiquette rouge est affichée chez un policier humain, un rapport `OnRapport(VU_POLICIER_HUMAIN)` toutes les 5 s, après avoir vérifié la distance et la ligne de vue. La piste s'en sert aussi pour la barre d'oubli : un bandit est « vu » si `OnVuParPolice` est vrai **ou** si un rapport `VU_POLICIER_HUMAIN` est arrivé dans les 6 dernières secondes (répétition de 5 s plus une seconde de marge pour les pertes du réseau).
- **Si ça rate** : le client du policier ne décide pas qu'il voit : c'est le serveur de T09a qui vérifie (essai demandé à T09a : `HotPoint.T09a.VuTricheur`, un client qui prétend voir un bandit derrière un mur n'envoie aucun rapport). Un humain qui voit pendant qu'une IA voit déjà : les deux sources partent, chacune avec sa précision ; le plus récent gagne (règle 3).
- **Chiffres** : 0 s / 10 m / 5 s (`GAME_DESIGN.md` §5, « La piste », tableau des sources) ; 6 s de marge (ci-dessus) : `Piste.csv`, colonne `vu_humain_marge_s`, **seule source** de cette définition de « vu » ; la session argent-sac la lit aussi pour l'arrachage d'une balise (fiche T06s B1 ; accord du 06/11 au soir, au lieu d'un champ de Core ou d'une colonne à elle).
- **Carte** : aucune.
- **Liens** : interface T09a (diffuse `OnRapport`) ; barre d'oubli.
- **Essais** : `HotPoint.T04b.Sources` (rapport humain toutes les 5 s à 10 m ; humain et IA en même temps : deux sources, rien de perdu ; barre d'oubli figée par un rapport humain, libérée 6 s après le dernier).

#### S5 — `COUP_DE_FEU` et `RAFALE`

- **Bandit** : tirer (pistolet, mitraillette, mitrailleuse). Quand : J2, comme le dit `GAME_DESIGN.md` §5, « La piste », tableau des sources (« J2 ») ; le pistolet existe déjà (T05b), mais le passage en J1 n'a pas été décidé par le créateur : en J1, un tir donne sa chaleur et sa posture (C8), sans cercle.
- **Police** : 0 s ; 60 m (pistolet) ou 40 m (rafale) ; au plus toutes les 5 s ; posture « armé » tout de suite (C8).
- **PNJ** : les civils proches fuient (TM2).
- **Voit et entend** : le tir s'entend (son des armes, T05d) ; appel radio « [Coup de feu] … — armé ».
- **Si ça rate** : un tir de policier ne donne aucun rapport (les policiers ne sont jamais recherchés). Une arme silencieuse (colonne `silencieux` de `Armes.csv` : aujourd'hui le couteau seulement) ne donne pas de `COUP_DE_FEU`, comme dans ps-dispatch (JEU-piste §3) ; une arme du pack à venir marquée `silencieux` = 1 suit la même règle sans code de plus.
- **Tir d'un civil ou d'un PNJ** (décision du créateur du 06/11 au soir, « Comme un vrai criminel » (`GAME_DESIGN.md` §6, « Comme un vrai criminel », tableau des sortes §5 ; écrit par la session distributeurs, commit fbd88b2) : « parfois le volé sort une arme et tire » ; question de la session distributeurs) : un coup de feu s'entend, quel que soit le tireur. Le PNJ qui tire envoie `OnRapport{Source=COUP_DE_FEU, Qui=CIVIL, Bandit=le voleur visé, Lieu=position du tir}` : mêmes chiffres (0 s, 60 m, décalage 50 %, 5 s par bandit), point chaud pour le bandit visé (il est là), **ni chaleur ni posture** (il n'a pas tiré : la posture ne vient que de ses propres actes, C8) ; appel radio « [Coup de feu] <lieu> », sans « armé ». Visé non recherché (rare : tout vol rend recherché) → appel seul (règle 6). Un civil qui **frappe** le voleur ne fait aucun signalement (rien ne s'entend au loin) et reste un témoin ordinaire (S6). Aucun repère publié trouvé pour ce cas : la règle découle de « jamais d'information magique » (`GAME_DESIGN.md` §6, « La carte vivante ») : la police apprend seulement qu'on tire à cet endroit. Fréquence et armes des PNJ : sessions des civils et des lieux (GD §6, « Comme un vrai criminel »).
- **Chiffres** : 0 s / 60 m / 5 s et 0 s / 40 m / 5 s (`GAME_DESIGN.md` §5, « La piste », tableau des sources).
- **Carte** : aucune (position du tireur, décalée, règle 4).
- **Liens** : armes (`OnCrime` type `Tir`, actes `TIR_PISTOLET`, `RAFALE_*` ; règle 10) ; pnj-civils et sessions des lieux (tir d'un PNJ, par `OnRapport`).
- **Essais** : `HotPoint.T04b.Sources` (dont le tir d'un PNJ : cercle pour le visé, ni chaleur ni posture), `HotPoint.T04b.Posture`.

#### S6 — `TEMOIN`

- **Bandit** : voler un civil, forcer, tirer, voler une voiture devant des civils. Le témoin met du temps à appeler : le bandit a le temps de partir.
- **Police** : le rapport arrive quand l'appel aboutit (15 s), 50 m + direction de fuite, une fois par témoin, 30 s au moins entre deux témoins pour le même bandit ; centre décalé (règle 4). Le délai reste écrit dans `Signalements.csv` (`GAME_DESIGN.md` §5, « La piste ») : `TEMOIN` 15 s, et une ligne `TEMOIN_SAUVETEUR` 5 s (TMF l.129) ; une colonne `delai_tenu_par_source` = 1 dit que c'est le témoin qui attend (son appel) : le propriétaire du témoin lit ce délai dans `DT_Signalements` (donnée partagée), et la piste ne l'ajoute pas une deuxième fois. Chaque type de civil dit dans `Data/PNJ/Civils.csv` quelle ligne il utilise (colonne `source_temoin`, demandée à pnj-civils au lieu d'un `delai_appel_s`). L'heure d'observation est celle où le témoin a **vu**, pas celle de la fin de l'appel.
- **PNJ** (réponses des sessions du 06/11) :
  - **civils** (pnj-civils) : un seul « bruit de crime » au moment du délit ; deviennent témoins ceux qui le voient (30 m, cône de 120°, ligne de vue) ou l'entendent (cri du vol à l'arraché, 20 m) ; un vol à l'arraché, ou en douce devant un témoin, est remarqué **tout de suite** par le volé ; en douce, de dos et sans témoin, il ne l'est pas du tout (Q5 B, créateur, 07/11 ; A4) (décision du créateur du 06/11 au soir, « Comme un vrai criminel » (`GAME_DESIGN.md` §6, « Comme un vrai criminel », tableau des sortes §5 ; écrit par la session distributeurs, commit fbd88b2) ; remplace les 20 s du vol discret de `TASKS/TM3-fonctions-elements.md` l.183) ; parfois le volé frappe le voleur ou tire sur lui (S5) ; le témoin fuit en appelant (boucle de 15 s), un civil sans téléphone n'appelle pas ; le sauveteur du poste de secours appelle en 5 s (TMF l.129, ligne `TEMOIN_SAUVETEUR`) ;
  - **commerces** : le gérant qui s'enfuit par la porte de service, et chaque client qui a vu, appellent une fois ; le gérant a toujours un moyen d'appeler (bouton ou téléphone qu'on ne vole pas) ;
  - **distributeurs** : les civils qui retirent ou passent et voient le forçage ;
  - **banque** : les clients du hall.
- **Voit et entend** : le civil crie (son : TS3) ; pendant l'appel, **un téléphone se voit au-dessus du civil (15 s)** pour tout joueur à moins de 30 m (la distance à laquelle un civil voit un délit : qui peut être vu peut voir) ; on ne l'arrête qu'en lui arrachant son téléphone (nouveau vol) ou en le tuant ; s'approcher à 5 m ne l'annule pas (**Q2 A**, décidé par le créateur le 06/11 au soir, « Oui, les 4 » ; la proposition « 5 m » de pnj-civils était la réponse B) ; appel radio « [Témoin] Gérant, Bar-tabac du Port, sportive rouge, vers le nord ».
- **Si ça rate** : le civil est retiré par le jeu (hors de la zone des joueurs) avant la fin de l'appel → l'appel part quand même (il a déjà composé le numéro) ; son téléphone lui est arraché pendant l'appel → l'appel est coupé (`OnRapport` jamais envoyé) et ce vol est un nouveau délit (`VOL_CIVIL_ARRACHE`) ; le témoin (civil, client, gérant) est **tué** pendant l'appel → l'appel s'arrête, `OnRapport` ne part pas, et `CIVIL_TUE` compte (demande de la session commerces, 06/11 au soir, suite à « Comme un vrai criminel » ; Mafia III et Watch Dogs : un coup ou un désarmement avant la fin de l'appel l'arrête, `TASKS/JEU-commerces.md` §8 bis [G21][G25]). La police n'apprend alors rien par ce témoin : seulement par un autre témoin, une caméra ou le corps trouvé (`CORPS_TROUVE`, A8). Un témoin frappé sans être tué continue d'appeler en fuyant. Le témoin ne note la voiture que s'il la voit (un gérant enfui à l'arrière ne la voit pas : champ « voiture » vide = description inchangée).
- **Chiffres** : 15 s / 50 m / 30 s (`GAME_DESIGN.md` §5, « La piste », tableau des sources) ; 20 m (TMF l.183 ; ses 20 s du vol discret sont tombées le 06/11 au soir) ; 5 s (TMF l.129) ; 30 m et 120° (pnj-civils, étape 1 de TM2) ; repères JEU-piste §2 et §3. Ce que le témoin note : la voiture **s'il la voit**, sinon rien (description inchangée) ; un témoin ne signale que le bandit qu'il a vu (règle 6).
- **Carte** : civils autour des joueurs (TM2) ; commerces, distributeurs, banque.
- **Liens** : civils (TM2) ; commerces (T06c), distributeurs (T06d), banque (TB1) ; événement de Core `OnRapport` (demandé à Ibrahim, section « Interfaces ») ; heure du jeu (moins de civils la nuit : densité de TM2 ; commerce fermé : pas de gérant) ; ia-du-jeu (`TASKS/TIA-ia-du-jeu.md`, IA10, accord du 06/11 au soir) : un policier qui interroge un témoin n'obtient que le rapport `TEMOIN` déjà envoyé (voiture, direction, objet, heure de l'observation ; tenue en version 1, S15) ; appel pas encore parti ou coupé → « J'ai rien vu » ; le modèle ne reçoit jamais `Bandit` (l'identité connue du seul serveur), ni pseudo, ni `PlayerId` ; l'IA ne désigne jamais un joueur (désigner est un signalement, règle 6).
- **Essais** : `HotPoint.T04b.Temoin` (15 s, direction, une fois par témoin, 30 s, téléphone volé = pas d'appel).

#### S7 — `CAMERA_LIEU`

- **Bandit** : être filmé par la caméra d'un lieu (yacht, commerces, banque, armurerie…) en étant recherché ou dans une zone privée ; couper les caméras au coffret électrique (yacht : 120 s).
- **Police** : rapport 2 s après, 10 m + direction, répété toutes les 15 s tant que la caméra le voit (même règle que la caméra de carrefour, `GAME_DESIGN.md` §5, « La piste », tableau des sources ; JEU-piste §6).
- **PNJ** : aucun (le « voir » de la caméra : T07c, Ibrahim, avec la jauge de T07a).
- **Voit et entend** : le bandit voit la caméra (modèle : carte-tm3) et un voyant rouge quand elle le filme (T09a) ; appel radio « [Caméra] ».
- **Si ça rate** : caméra coupée (coffret électrique du phare ou de la banque, acte `SABOTAGE` 10) → aucun rapport pendant la coupure ; 30 s après la coupure, la brique SABOTER de la carte vivante (qui coupe les caméras, pour la banque comme pour le yacht ; session carte-vivante, T06e) envoie un rapport `COUPURE_CAMERAS` (`Qui` = `CENTRAL`, sans cercle) : appel radio « [Central] Caméras coupées, <lieu> », comme la panne du relais (TMF l.293 ; demande de la session banque, 06/11). Caméra d'une **zone privée** qui voit un bandit non recherché : jauge pleine → rapport `CAMERA_LIEU` (appel seul, règle 6) puis l'alarme du lieu (`ALARME_LIEU`, acte du lieu), qui le rend recherché (règle du yacht, TMF l.205 ; même règle que S8). En J1, la caméra note la voiture ou « à pied », pas la tenue ; la tenue est ajoutée en V1 (S15). **Carte volée en opposition** (distributeurs, T06d-2) : le retrait est refusé et le distributeur envoie lui-même un rapport `CAMERA_LIEU` (ce n'est pas une vision : pas besoin de T07c).
- **Chiffres** : 2 s / 10 m (TMF l.43) ; 15 s (GD §5, « La piste », tableau des sources, JEU-piste §6).
- **Carte** : `Reperes_VilleNeuve.csv` (`CAMERA_*` du yacht) ; caméras déclarées par leurs sessions : commerces (tabac, pharmacie, station-service, hypermarché ; ouverts et fermés), distributeurs (une par distributeur), banque (hall et salle des coffres), commissariat (couloir réservé ; en V1, 3 caméras aux scellés : T08c E10, E16). Depuis le 07/11, une seule liste pour toutes les caméras des lieux : `Data/Dispositifs.csv` (session fouille, une ligne par caméra, `signal` = `CAMERA_LIEU`) ; la colonne `cameras` de `Lieux.csv` disparaît au lot 2 de la fouille, et la piste ne la lit pas.
- **Liens** : police (T07c) ; grands coups (coffret) ; tenue notée en V1 (S15).
- **Essais** : `HotPoint.T04b.Sources` (rapport caméra simulé ; caméra coupée).

#### S8 — `VU_VIGILE`

- **Bandit** : entrer dans une **zone privée** et y être vu par un garde posté. Zones privées prévues (chacune déclarée par la session de son lieu, colonne `zone_privee` de `Lieux.csv` ou de `Fonctions.csv`) : ponton et yacht (grands coups, J2) ; salle des coffres de la banque (TB1) ; hall gardé de la banque internationale, réserve de l'hypermarché, quai des conteneurs, villa du collectionneur (version 1, TMF l.99, l.114-115, l.271, l.306) ; couloir réservé et salle des scellés du commissariat (T08c).
- **Police** : la jauge du garde pleine → rapport 0 s, 5 m, toutes les 2 s, puis l'alarme du lieu part : crime `Alarme` avec **l'acte du lieu** (`CAMBRIOLAGE` en général, `ALARME_GRAND_COUP` seulement pour un coup annoncé comme le yacht, `GAME_DESIGN.md` §6, « La carte vivante »), qui rend recherché. Dans la partie **publique** d'un lieu (salle de l'hypermarché, hall de la banque), le garde est un policier IA comme les autres : il ne voit que les recherchés (S3), et un non-recherché armé ne donne qu'un appel radio (règle 6).
- **PNJ** : le garde = un policier IA posté (TMF, décision 2), seulement s'il reste une place de police libre (décision 7 du plan). (L'agent d'accueil du commissariat n'est pas un garde : il prévient par le bouton du comptoir, voir S1.)
- **Voit et entend** : jauge du garde (comme T07a) ; appel radio « [Garde] Yacht, ponton du phare ».
- **Si ça rate** : aucune place libre → aucun garde : seules les caméras et l'alarme restent.
- **Chiffres** : 0 s / 5 m / 2 s (TMF l.43, comme un policier IA).
- **Carte** : `GUERITE_JETEE` et les postes du yacht (`Reperes_VilleNeuve.csv`) ; zones privées : colonne `zone_privee` des lieux (sessions fouille, grands-coups, banque, commissariat ; carte vivante).
- **Liens** : police (T07c) ; décision 7.
- **Essais** : `HotPoint.T04b.Sources` (vu en zone privée → rapport puis alarme).

#### S9 — `TRACEUR_SAC` et les zones muettes

- **Bandit** : porter un objet à balise (caisses du yacht en J2 ; sacs de la banque en TB1 ; bijoux en V1). Il la fait taire en planque, au point d'extraction ou sous terre (tunnel). **L'enlever** (Q3 B, décidé par le créateur le 06/11 au soir, « Oui, les 4 ») : E maintenu **10 s**, à l'arrêt et hors de vue de la police ; la balise émet une **dernière fois** à l'arrachage (la police sait où elle a été jetée), puis plus jamais. Le geste est celui de l'objet : argent-sac le tient (fiche T06s B1, commit 2ed3cf5) et diffuse une seule fois `OnBalise(…, PositionFixe=position du bandit, Etat=ARRACHEE, bActive=false)` ; la piste fait la dernière émission (sauf en zone muette), puis cet `IdObjet` n'émet plus jamais, même posé, repris ou mis au coffre. Une balise par geste (l'objet en mains, puis le dernier objet balisé du sac, puis les poches) ; l'objet garde sa valeur. Geste à pied, à l'arrêt (moins de 10 cm/s, `Joueur.csv`) ; il ne commence pas tant que le bandit est « vu » par la police, avec la définition de S4.
- **Police** : 0 s, 30 m, toutes les 30 s. La balise suit l'**objet**, pas le joueur (réponse d'argent-sac, 06/11) : porté → position du porteur (point chaud du porteur) ; dans un coffre de voiture → position de la voiture (point chaud du conducteur s'il est recherché, sinon appel seul) ; au sol ou dans une corbeille → appel radio « balise immobile » sans point chaud de joueur (la police peut aller le saisir) ; en planque → muette ; mis à l'abri ou saisi → l'objet n'existe plus, plus de balise. Objets à balise : colonne `traceur` de `Data/Sac.csv` (caisses de lingots, tableau, bijoux, liasses de banque, sacs du fourgon).
- **PNJ** : aucun.
- **Voit et entend** : le bandit voit l'icône « sac à traceur » et un bip discret à chaque émission (TS3) ; appel radio « [Balise] ».
- **Si ça rate** : la balise d'un objet saisi par la police s'éteint ; arrachage interrompu (le bandit bouge ou un policier le voit) → les 10 s recommencent, aucune émission de plus.
- **Chiffres** : 0 s / 30 m / 30 s (`GAME_DESIGN.md` §5, « La piste », tableau des sources) ; arrachage 10 s (`Piste.csv`, colonne `balise_arrachage_s` ; Q3 B) ; repères JEU-piste §3.
- **Carte** : zones muettes (tunnel de 665 m) : liste de volumes demandée à carte-tm3 (`Data/VilleNeuve/ZonesMuettes.csv`).
- **Liens** : « balisé » vient du **type d'objet** (colonne `traceur` de `Data/Sac.csv` : `CAISSE_LINGOTS`, `TABLEAU`, `BIJOUX`, `PIECES_TRACEES`, `SAC_BILLETS`) ; la banque et le yacht donnent ces objets-là, sans rien poser d'autre ; chaque objet a un numéro unique tiré par le serveur d'argent-sac (`IdObjet`). La piste tient la minuterie, les zones muettes et l'émission. argent-sac diffuse l'événement de Core `OnBalise` (accord d'argent-sac et de la banque, 06/11 ; section « Interfaces ») ; barre d'oubli : le ×0,5 du butin reste, en J1 et en V1 : la balise ne le remplace pas, on garde les deux ; une poche pleine ne compte pas, seuls le sac et l'objet lourd diffusent `OnButinPorte` (Q5 A de la session argent-sac, 06/11 au soir, fiche T06s P1) (Q4 A, décidé par le créateur le 06/11 au soir, « Oui, les 4 »). Sauvegarde : aucune (une balise ne vit que le temps d'un butin porté).
- **Essais** : `HotPoint.T04b.Traceur` (30 s ; muet en planque et sous terre ; suit la voiture ; objet posé = appel sans point chaud ; arrachage 10 s → une dernière émission puis silence ; arrachage interrompu → rien).

#### S10 — `ANNONCE`

- **Bandit** : rien (c'est le jeu qui annonce).
- **Police** : appel radio sans point chaud : « [Annonce] Le yacht du milliardaire est au ponton du phare ».
- **PNJ** : aucun.
- **Voit et entend** : corne de brume pour tous (TS3) ; appel radio pour la police.
- **Si ça rate** : rien.
- **Chiffres** : aucun (le rythme du yacht est celui des grands coups : 12 min toutes les 40 min, `GAME_DESIGN.md` §6, « La carte vivante » (le yacht)).
- **Carte** : `PONTON_YACHT`.
- **Liens** : grands coups (T06f) par `OnRapport` sans bandit.
- **Essais** : `HotPoint.T04b.Radio` (annonce : appel sans cercle).

#### S11 — `TRACEUR_VOITURE` (version 1)

- **Bandit** : voler une sportive, une voiture de muscle ou la voiture d'exposition de la concession ; couper le traceur au garage (E 10 s) ou passer par le tunnel.
- **Police** : 0 s, 20 m, toutes les 20 s tant qu'un bandit recherché est dedans ; appel radio « [Traceur] Sportive rouge, <quartier> ».
- **PNJ** : aucun.
- **Voit et entend** : icône « voiture à traceur » chez le conducteur ; bip discret à chaque émission (TS3).
- **Si ça rate** : la voiture est garée, vide → appel « balise immobile » sans cercle (comme S9) ; traceur coupé au garage (10 s, TMF l.286) ou arraché comme une balise de butin (Q3 B : E 10 s, à l'arrêt, hors de vue, dernière émission) ; voiture détruite ou saisie → balise éteinte.
- **Chiffres** : 0 s / 20 m / 20 s (`GAME_DESIGN.md` §5, « La piste », tableau des sources ; repère boosting 20 s, JEU-piste §3) ; garage 10 s (TMF l.286).
- **Carte** : garages de la zone d'activités, tunnel (zones muettes de S9).
- **Liens** : conduite (carrosseries marquées « traceur » dans `Data/Carrosseries.csv`) ; argent-sac n'y est pour rien : c'est la voiture qui diffuse `OnBalise` (session conduite) ; sauvegarde : aucune.
- **Essais** : `HotPoint.T04b.Traceur` (même essai, voiture).

#### S12 — `CAMERA_CARREFOUR` (version 1)

- **Bandit** : passer sous un feu à caméra dans une voiture recherchée ; casser le feu coupe sa caméra.
- **Police** : 2 s, 10 m + direction, un feu toutes les 15 s ; appel radio « [Caméra] Sportive rouge, carrefour du <quartier>, vers l'est ».
- **PNJ** : aucun (le « voir » de la caméra : T07c, comme S7).
- **Voit et entend** : le feu à caméra porte un petit boîtier visible (modèle : carte-tm3) ; le bandit voit le voyant rouge quand elle le filme (T09a).
- **Si ça rate** : feu cassé (TM3e) → caméra coupée jusqu'au retour du feu (180 s, `GAME_DESIGN.md` §6, « Les objets qui cassent ») ; voiture non recherchée → rien.
- **Chiffres** : 2 s / 10 m / 15 s (`GAME_DESIGN.md` §5, « La piste », tableau des sources).
- **Carte** : feux marqués « caméra » (TMF l.158 ; colonne demandée à carte-tm3).
- **Liens** : casse (TM3e : feu cassé), police (T07c) ; sauvegarde : aucune.
- **Essais** : `HotPoint.T04b.Sources` (version 1).

#### S13 — `TEMOIN_VOITURE` (version 1)

- **Bandit** : commettre un délit devant la circulation civile.
- **Police** : comme `TEMOIN` : ligne `TEMOIN_VOITURE` de `Signalements.csv`, 15 s tenues par la circulation (`delai_tenu_par_source`), 50 m + direction, centre décalé ; appel radio « [Témoin] Conducteur, … ».
- **PNJ** : la voiture civile ralentit puis repart ; son conducteur appelle (pas d'animation : on ne le voit pas).
- **Voit et entend** : rien de plus que S6 (la voiture qui ralentit).
- **Si ça rate** : la voiture civile disparaît (hors de la zone des joueurs) → l'appel part quand même, comme S6.
- **Chiffres** : ceux de `TEMOIN` (`GAME_DESIGN.md` §5, « La piste », tableau des sources ; JEU-piste §6).
- **Carte** : routes de la circulation (TM2).
- **Liens** : circulation (TM2, diffuse `OnRapport`) ; sauvegarde : aucune.
- **Essais** : `HotPoint.T04b.Temoin` (version 1).

#### S14 — Le brouillage du relais radio (version 1)

- **Bandit** : saboter le pylône radio (grand coup).
- **Police** : pendant 60 s, dans toute la ville, chaque signalement arrive 15 s plus tard et 1,5 fois moins précis ; une fois toutes les 20 min. Après 30 s de brouillage, le central dit « panne du relais » par radio (TMF l.138) ; un policier humain peut réparer au pylône (E 10 s, TMF l.293), ce qui finit le brouillage tout de suite.
- **PNJ** : aucun.
- **Voit et entend** : les policiers voient « [Central] Panne du relais radio » ; le bandit ne voit rien de plus (son cercle arrive plus tard).
- **Si ça rate** : saboter pendant la recharge de 20 min → rien ne se passe (message « relais déjà réparé, trop surveillé » côté bandit, T09a).
- **Chiffres** : 60 s, + 15 s, × 1,5, 20 min, panne annoncée à 30 s, réparation 10 s (TMF l.138, l.292-293) ; repères Mafia III (lignes coupées 2 à 7 min), qb-bankrobbery (10 min) : JEU-piste §6.
- **Carte** : pylône radio de la colline des villas (`Reperes_VilleNeuve.csv`).
- **Liens** : grands coups (diffuse `OnRapport` de source `BROUILLAGE`) ; `Piste.csv` (`brouillage_*`) ; sauvegarde : aucune.
- **Essais** : `HotPoint.T04b.Brouillage`.

#### S15 — La tenue signalée (version 1)

- **Bandit** : changer de tenue (planque, boutique, linge des balcons) fait qu'il ne correspond plus.
- **Police** : la description note aussi la tenue (témoin, caméra) ; mêmes effets que C7 (jauge × 2 plus lente, étiquette à 20 m).
- **PNJ** : le gérant qui reconnaît une tenue signalée (version 1, `TASKS/JEU-COMPLET.md` §7 « Commerces ») : il appuie sur le bouton dès l'entrée (session commerces).
- **Voit et entend** : icône « tenue signalée » chez le bandit (T09a), qui s'éteint quand il change de tenue.
- **Si ça rate** : changer de tenue sans être vu (planque, boutique) → ne correspond plus ; être vu en train de se changer → la nouvelle tenue est notée.
- **Chiffres** : ceux de C7 (`GAME_DESIGN.md` §5, « La piste »).
- **Carte** : planques, boutique, linge des balcons (TMF l.90).
- **Liens** : personnages joueurs (TP1 : tenue choisie, répliquée), carte vivante (linge), commerces (gérant) ; barre d'oubli (+1/3 en changeant de tenue, T04).
- **Essais** : `HotPoint.T04b.Description` (version 1).

#### S16 — La traînée et la flèche de direction (version 1)

- **Bandit** : il ne voit pas sa traînée (il ne voit que son point chaud, C9).
- **Police** : les points précédents restent 30 s, pâles ; la direction des témoins et des caméras s'affiche en flèche.
- **PNJ** : aucun.
- **Voit et entend** : dessin par TI1 (Ibrahim).
- **Si ça rate** : plus de 30 s → le point disparaît ; un nouveau bandit sur la même zone a sa propre traînée.
- **Chiffres** : 30 s (`GAME_DESIGN.md` §5, « La piste »).
- **Carte** : aucune.
- **Liens** : interface (TI1) ; l'acteur du central garde les 30 dernières secondes de points par piste.
- **Essais** : `HotPoint.T04b.Reseau` (version 1).

#### S17 — La prime (version 1)

- **Bandit** : la prime apparaît au palier 3 et monte avec le temps passé aux paliers 3 et 4 et le butin porté ; il voit son montant (T09a).
- **Police** : voit le montant dans la ligne de la piste (C11) ; partagée entre les policiers qui l'arrêtent (session arrestation, T08d P6).
- **PNJ** : aucun.
- **Voit et entend** : le montant à côté de la jauge du bandit et sur le cercle de la police.
- **Si ça rate** : le bandit retombe sous le palier 3 → la prime ne monte plus mais reste ; chaleur 0 → prime remise à 0 ; arrestation → versée puis remise à 0.
- **Carte** : aucune.
- **Sauvegarde** : aucune (elle vit avec la chaleur, qui n'est pas sauvegardée pendant J1 ; en V1, ce que garde la reconnexion est la règle de la session réseau).
- **Chiffres** : `Piste.csv` : `prime_fixe` 50, `prime_par_minute` 10 (aux paliers 3 et 4), `prime_pct_butin` 10, `prime_plafond_pct_butin` 100 ; repères Jailbreak (400 $ par arrestation plus la prime) et Need for Speed Most Wanted (la prime monte avec le temps et la chaleur) : JEU-piste §6.
- **Liens** : arrestation (T08a, T08d), progression (V1-C) ; prime de cavale : décision du créateur du 20/10, après le test du système (`GAME_DESIGN.md` §16).
- **Essais** : `HotPoint.T04b.Prime`.

#### S18 — `CACHETTE_VUE`

- **Bandit** : cacher son sac dans une corbeille (E 2 s, 3 min au plus, TMF l.154) pendant qu'un policier le voit.
- **Police** : appel radio sans cercle : « [Cachette] Sac caché dans une corbeille, <lieu> » ; la police peut aller le fouiller (V1, carte vivante).
- **PNJ** : aucun.
- **Voit et entend** : le bandit voit l'icône « vu » ; les policiers, l'appel.
- **Si ça rate** : personne ne voit → aucun appel ; le sac caché garde sa balise s'il en a une (S9).
- **Chiffres** : aucun en propre (0 s ; position exacte de la corbeille).
- **Carte** : corbeilles (`Fonctions.csv`, carte vivante).
- **Liens** : carte vivante (T06e : diffuse `OnRapport` de source `CACHETTE_VUE`), argent-sac (état `CORBEILLE`).
- **Se cacher** (décision du créateur du 07/11, `GAME_DESIGN.md` §6 : arbre, buisson, conteneur, benne) : entrer sans être vu ne donne rien ; vu en entrant → `VU_POLICIER_*` ordinaire, et le dernier point chaud tombe sur la cachette ; la police peut fouiller les cachettes (`Docs/Propositions/Relais-cachettes-carte.md` §4). Aucune source de plus.
- **Essais** : `HotPoint.T04b.Radio` (cachette vue : appel sans cercle).

#### S19 — `APPEL_FIGURANT`

- **Règle** : quand aucun bandit n'agit, de petits délits de figurants donnent des appels radio à la police (`GAME_DESIGN.md` §16, après TM2). La forme pour la piste est prête : un `OnRapport` sans bandit, comme une annonce (S10), avec la ligne `APPEL_FIGURANT` (0 s, 50 m, pas de cercle).
- **Bloqué par** la question du plan à Ibrahim (`TASKS/JEU-COMPLET.md` §7, « Police (Ibrahim) : délits de figurants ») : exception à `GAME_DESIGN.md` §6, « Les civils », ou figurant qui s'enfuit et disparaît.
- **Bandit** : rien. **Police** : un appel à suivre, sans suspect à arrêter. **PNJ** : le figurant (Ibrahim). **Voit et entend** : l'appel. **Si ça rate** : rien. **Carte** : celle des civils. **Liens** : police (Ibrahim), civils (TM2).
- **Essais** : `HotPoint.T04b.Radio` (appel de figurant sans cercle).

#### S20 — La voix de la radio (version 1)

- **Règle** : `GAME_DESIGN.md` §5, « Le central » : « texte en J1, voix en V1 ». La piste fournit le texte de chaque appel (C10) ; la voix est faite à partir de ce texte, sans voix d'un autre jeu.
- **Qui** : la session ia-du-jeu lit chaque appel à voix haute avec la voix locale du central (`TASKS/TIA-ia-du-jeu.md`, IA13 et IA14 : gratuite, sans service en ligne) ; la session sons (TS3) pour le bip et l'effet radio ; Ibrahim (TI1) pour l'affichage. Le central qui répond aux questions d'un policier (TIA-2) ne donne jamais plus que ce que la piste a déjà rendu visible (dernier point chaud, appels reçus : règles 3 et 7). **Bandit** : n'entend pas la radio de la police. **Police** : entend l'appel en plus du texte. **PNJ** : aucun. **Si ça rate** : sans voix, le texte reste. **Chiffres** : aucun. **Carte** : aucune. **Liens** : ia-du-jeu (IA14), sons, interface.
- **Essais** : à la charge de TS3 et TI1 ; côté piste, `HotPoint.T04b.Radio` vérifie que chaque appel a un texte complet.

#### S21 — `ENREGISTREUR` (l'enregistreur des caméras d'un commerce, J3)

- **D'où ça vient** : proposition 1 de la session commerces, 06/11 au soir (`TASKS/JEU-commerces.md` §8 ter ; fiche T06c, partie S4, commit d372b0d), acceptée ici ; fiche T06c, O12.
- **Police** : un policier consulte l'enregistreur du commerce (E 3 s, une fois par délit filmé) ; le commerce envoie `OnRapport{Source=ENREGISTREUR, Qui=POLICIER, Bandit, Voiture, HeureObservation}` : la voiture où le bandit filmé a été vu monter ou descendre (caméra de l'entrée, ligne de vue, 5 dernières minutes). **Ni position, ni cercle, ni chaleur** : seule la description change (C7), et seulement si cette observation est plus récente que la description actuelle (règle 3). Appel radio « [Enregistreur] <lieu> : <voiture> », priorité 1. En version 1, la tenue filmée aussi (S15).
- **Bandit** : sa description change (icône de C9) s'il est encore dans la voiture filmée ; changer de voiture avant la consultation suffit (la nouvelle voiture est plus récente).
- **PNJ** : aucun. **Voit et entend** : la ligne radio chez les policiers ; chez le bandit, seulement la description.
- **Si ça rate** : enregistreur cassé (Maj + E 2 s, acte `DEGRADATION`, A5) → plus de consultation ; bandit non recherché → appel seul (règle 6) ; deuxième consultation du même délit → rien.
- **Chiffres** : `Signalements.csv` : ligne `ENREGISTREUR` (0 s, aucune précision, une fois par délit filmé, `description` = 1, `radio_priorite` 1) ; 3 s et 5 min : `Data/Commerces.csv` (session commerces). Repères : l'enregistreur des caméras de Hitman, qu'on détruit pour effacer les images (JEU-piste [S47]) ; règle 3.
- **Carte** : commerces à caméra (session commerces).
- **Liens** : commerces (T06c O12) ; caméras (S7) ; description (C7).
- **Essais** : `HotPoint.T04b.Description` (enregistreur plus récent → description changée ; plus ancien → rien ; jamais de cercle ni de chaleur).

#### S22 — `ALARME_SILENCIEUSE` (alarme silencieuse d'un gros lieu ; J2 pour l'armurerie grise, version 1 pour les autres)

- **D'où ça vient** : décision du créateur du 07/11, « discret ou bruyant » (`GAME_DESIGN.md` §4 et §5 ; ajout du QG à cette fiche). Réel : alarme reliée au central ; comme la banque de *Payday 2* (GD §4).
- **Quand** (réponses du créateur aux questions Q8, Q9 et Q10 de la session fouille, 07/11 (14 h 37) : « A partout ») : dès J2, pour l'**armurerie** du quartier gris, qui devient un gros lieu (`alarme_silencieuse` = 1, Q9 A) ; les autres gros lieux en version 1.
- **Bandit** : dans un **gros lieu** (armurerie grise ; puis bijouterie, banque, banque internationale, entrepôt, yacht : colonne `alarme_silencieuse` de `Lieux.csv`, demandée à la session fouille), forcer **ou crocheter** prévient la police ; il n'entend rien. Parades : menacer l'employé qui la tient (A7, validée le 07/11) ; en version 1, couper le boîtier de ligne ou brouiller le relais (T7, proposition du QG à valider).
- **Police** : **crocheté** : la ligne `ALARME_SILENCIEUSE` de `Signalements.csv` (20 s, 60 m, « × 2 »), une fois par visite, centre = le lieu, appel radio « [Alarme silencieuse] <lieu> », priorité 1 ; la fouille l'envoie au premier crochetage de la visite par le crime `OnCrime{Type=Alarme, Acte=CAMBRIOLAGE_DISCRET, Auteur, Lieu}` (fiche T06a E20 et E21, commit dc804b97) : la chaleur du crochetage (2) part avec ce crime, et la fin de fouille n'a plus d'acte. **Forcé** : le crime `Alarme` / `CAMBRIOLAGE` habituel, donc `ALARME_LIEU` (0 s, 30 m : les mêmes chiffres que le « 0 s si forcé » de GD §5 ; le lieu choisit s'il sonne). Un employé qui appuie après une menace (A7) : `ALARME_LIEU` aussi. Comme toute alarme, elle signale tous les bandits recherchés à moins de 30 m du lieu quand elle part (Q1 B). `CAMBRIOLAGE_DISCRET` n'est donc compté qu'une fois, avec l'alarme.
- **PNJ** : lieu **ouvert** : l'employé la tient (guichetier, bijoutier) ; la menace l'en empêche, et il appuie 3 s après la fin de la menace (A7). Lieu **fermé** : c'est la ligne automatique, que seul le boîtier de ligne coupé arrête (T7). Même lecture que la session fouille (T06a, 07/11).
- **Voit et entend** : rien chez le bandit avant son point chaud (C9) ; chez les policiers, la ligne radio.
- **Si ça rate** : lieu sans alarme silencieuse → règle du petit lieu (crocheter : aucun signalement, A3) ; deuxième déclenchement pendant la même visite → rien ; dispositif coupé → rien (T7).
- **Chiffres** : 0 s / 30 m (forcé : `ALARME_LIEU`) et 20 s / 60 m (crocheté : `ALARME_SILENCIEUSE`), une fois  (`GAME_DESIGN.md` §5, tableau des sources, 07/11 ; à tester à l'ARRÊT J2). Les 20 s sont un délai de la source que la piste ajoute (`delai_tenu_par_source` = 0), avant le délai du palier.
- **Carte** : gros lieux (`Lieux.csv`).
- **Liens** : fouille (`OnCrime` type `Alarme`), banque (TB1), grands coups (T06f) ; menace (A7) ; dispositifs (T7).
- **Essais** : `HotPoint.T04b.Sources` (gros lieu crocheté → cercle de 60 m après 20 s plus le délai du palier ; forcé → 30 m tout de suite ; petit lieu crocheté → rien).

#### S23 — `BLANCHIMENT` (version 1, après l'ARRÊT J2)

- **D'où ça vient** : « Butin chaud et blanchiment », idée du 07/11 validée par le créateur (`GAME_DESIGN.md` §16) : une tranche blanchie dans une filière ne donne un signal à la police **qu'au-dessus de 1 000 $ et selon le palier**.
- **Règle proposée** : une tranche de plus de 1 000 $ déposée dans une filière envoie `OnRapport{Source=BLANCHIMENT, Lieu=la filière}` si le bandit qui la dépose est au **palier 2 ou plus** à ce moment (« selon le palier » : hypothèse à tester). **Appel radio seul, sans cercle** : la tranche tourne seule, le bandit est souvent parti ; le signal dit « où », comme `CORPS_TROUVE`. « [Blanchiment] <filière> », priorité 1. La police peut alors perquisitionner la filière (20 min, une à la fois : session des filières).
- **Bandit** : déposer moins de 1 000 $ par tranche, ou au palier 1, ne prévient pas. **Police** : l'appel. **PNJ** : le receleur de la filière (version 1).
- **Voit et entend** : la ligne radio chez les policiers seulement.
- **Si ça rate** : filière perquisitionnée ou fermée → pas de dépôt, pas d'appel ; deux tranches de suite → un appel par tranche, regroupés par C10.
- **Chiffres** : 1 000 $ (GD §16) ; palier 2 (hypothèse) ; `Signalements.csv` : ligne `BLANCHIMENT` (0 s, aucune précision, une fois par tranche).
- **Carte** : les 3 filières (bijoutier, casse auto, galerie-bar ; GD §16).
- **Liens** : session des filières et du receleur (version 1, à créer), argent-sac (billets) ; perquisition (police).
- **Essais** : `HotPoint.T04b.Sources` (tranche de 1 200 $ au palier 2 → appel ; 800 $ → rien ; palier 1 → rien).

#### S24 — `INDICE` : les douilles d'une scène de tir (version 1)

- **D'où ça vient** : pack `Content/Crime_Scenes` (08/11 : douilles par calibre `SM_Cartridge_Case_Caliber_*`, cônes et plaquettes de preuve numérotés, sachets, craie ; catalogue `Saved/Claude/Ressources/Packs_0811/Crime_Scenes.md`). Tranché par la piste le 08/11 (règle « Décider soi-même »). Repère : la police de qb-policejob (serveurs de jeu de rôle GTA) trouve des douilles tombées au hasard pendant les tirs et les ramasse comme preuves (docs.qbcore.org, « qb-policejob »).
- **Bandit** : chaque tir laisse une douille à sa place (calibre de son arme), visible de tous pendant 10 min ; il peut la ramasser (E 1 s) pour l'effacer.
- **Police** : un policier qui ramasse une douille (E 2 s, sachet de preuve, cône numéroté posé) envoie `OnRapport{Source=INDICE, Qui=POLICIER, Bandit=le tireur, PositionVue=la douille, Objet=le calibre, HeureObservation=l'heure du tir}`. **Appel radio seul, sans cercle ni chaleur** : l'information est vieille (règle 3 : elle ne remplace jamais un point chaud plus récent). « [Indice] Douilles de 9 mm, <lieu>, il y a 3 min ». Une fois par scène (les douilles d'un même tireur à moins de 20 m).
- **PNJ** : aucun. **Voit et entend** : les douilles et les cônes au sol, pour tous ; la ligne radio chez les policiers.
- **Si ça rate** : douille ramassée par le bandit, ou plus vieille que 10 min → rien ; tireur non recherché → appel seul (règle 6), comme toujours.
- **Chiffres** : 10 min, E 1 s / 2 s, 20 m : choix de la piste, à régler à l'essai ; `Signalements.csv` : ligne `INDICE` (0 s, aucune précision, une fois par scène).
- **Carte** : là où l'on a tiré. La craie autour d'un corps retiré (`M_Chalk_Bodie_*`) est un décor de la session des civils après `CORPS_TROUVE` (A8), sans signalement de plus.
- **Liens** : armes (Ibrahim : douille au tir, calibre dans `Armes.csv`) ; commissariat (sachets et boîtes de scellés) ; C10.
- **Essais** : `HotPoint.T04b.Sources` (douille ramassée → appel sans cercle ; plus vieille que 10 min → rien ; ramassée par le bandit → rien).

### Les actes de chaleur (`ChaleurActes.csv`, propriétaire : la piste)

#### A1 — Colonnes `violence` et `signalement`

- `violence` (0 ou 1) : `COUP_COUTEAU` 1, `TIR_PISTOLET` 1, `RAFALE_MITRAILLETTE` 1, `RAFALE_MITRAILLEUSE` 1, `CAMBRIOLAGE` 0, `BUTIN_PAR_100_PIECES` 0, `VOL_VOITURE` 0 (`GAME_DESIGN.md` §5, « La chaleur »).
- `rend_recherche` (0 ou 1, ajoutée le 07/11) : 1 par défaut ; 0 pour les délits discrets, connus seulement si quelqu'un les voit (`VOL_CIVIL_DISCRET`, `CAMBRIOLAGE_DISCRET`, `DEGRADATION`, `SABOTAGE`) et pour les marqueurs à 0 point (A4).
- `signalement` : rempli seulement pour les tirs (`TIR_PISTOLET` → `COUP_DE_FEU`, `RAFALE_*` → `RAFALE`) ; pour les autres crimes, la source vient du **type** du crime (règle 10 : l'alarme vient du lieu, pas de l'acte). Ainsi Core ne change pas pour chaque nouvelle source.
- **Si ça rate** : une colonne absente ou une valeur inconnue → la table est refusée au démarrage et écrite au journal (`HotPoint.T03.Livrees` rouge). Un acte à **0 point** est permis : c'est un marqueur que d'autres systèmes lisent (`BRAQUAGE_GERANT_REUSSI`, A7) ; il ne change ni la chaleur ni la posture.
- **Liens** : chaleur (T04), posture (C8).
- **Essais** : `HotPoint.T04b.Tables`.

#### A2 — `PERCUTER_POLICIER` et `VOL_VOITURE_POLICE`

- Violence 1 ; `VOL_VOITURE_POLICE` **20** (GTA V : 2 étoiles contre 1 pour une voiture ordinaire, donc le double de `VOL_VOITURE`) ; `PERCUTER_POLICIER` **10** par choc fort contre une voiture de police occupée (GTA V : 1 étoile, comme un vol de voiture ; aucune pour un frottement) ; `RENVERSER_POLICIER` **20** (GTA V : renverser un policier à pied = 2 étoiles, comme voler une voiture de police) ; JEU-piste §6. Les 5 et 15 de la fiche du 20/10 n'avaient pas de source : remplacés. **Choc fort** = un choc qui retire au moins 5 % de vie à la voiture de police (dégâts de T02h) ; en dessous, c'est un frottement (`GAME_DESIGN.md` §14 : un frottement à 60 km/h abîme « de quelques pour cent »). Un même choc ne compte qu'une fois (1 s au moins entre deux actes `PERCUTER_POLICIER` du même bandit sur la même voiture). Diffusés par la conduite (T08b : chocs ; T02g1 : vol d'une voiture de police). Une violence contre un policier est toujours signalée (le policier la subit) : la posture « armé » se pose tout de suite.
- **Si ça rate** : un choc de police contre un bandit ne donne rien (seuls les bandits sont recherchés). **Liens** : conduite (T08b, T02g1), dégâts (T02h), posture (C8).
- **Essais** : `HotPoint.T04b.Posture` (actes simulés : vol de voiture de police, choc fort, choc faible sans effet, policier renversé).

#### A3 — `CAMBRIOLAGE_DISCRET`

- Délit ; points : **2** (décision du créateur du 07/11, « discret ou bruyant », `GAME_DESIGN.md` §4 : un petit lieu crocheté donne « +1 ou +2 » et aucun signalement ; plus récent que le 5 de T06a ; GTA V ne donne rien pour un délit non signalé, JEU-piste §6 ; jamais 0, sinon le porteur du sac perdrait son statut recherché) ; aucun signalement de lui-même. Dans un **gros lieu**, crocheter déclenche quand même l'alarme silencieuse (S22).
- **Si ça rate** : l'alarme a sonné pendant la visite → la fouille n'envoie plus cet acte (pas de double compte) ; une seule fois par bandit et par visite, pas à chaque point (règle de la session fouille, T06a R6). **Liens** : fouille (T06a), chaleur.
- **Essais** : `HotPoint.T04b.Tables`.

#### A4 — `VOL_CIVIL_DISCRET`, `VOL_CIVIL_REMARQUE` et `VOL_CIVIL_ARRACHE`

- **Règle** (réponse du créateur du 07/11 à la question Q5, posée aussi par la session des civils : « Ne s'aperçoit de rien » (`GAME_DESIGN.md` §6 et §16, commit 86dafca)) : trois actes, tous des délits, choisis par le serveur des civils au moment du vol (il sait qui voit) :
  - `VOL_CIVIL_DISCRET` **2** : en douce, de dos, **sans aucun témoin** : le volé ne s'aperçoit de rien ; ni cri, ni fuite, ni appel, **aucun signalement**, et il **ne rend pas recherché** (« un peu de chaleur seulement ») ;
  - `VOL_CIVIL_REMARQUE` **2** : en douce mais **devant un témoin** (un autre civil qui voit le vol : vue, distance et angle de TM2) : remarqué tout de suite par le volé ; témoins (`TEMOIN`, S6) et **recherché** ;
  - `VOL_CIVIL_ARRACHE` **5** : à l'arraché, de face : remarqué tout de suite ; le volé crie, fuit et appelle ; **recherché**.
  Points : `GAME_DESIGN.md` §6, « La carte vivante », l.418 ; repères GTA V : frapper ou renverser un piéton = 1 étoile, tenter de voler un civil = 1 étoile (JEU-piste §6, [S2]).
- **Ne pas rendre recherché** : colonne `rend_recherche` de `ChaleurActes.csv` (A1). Le statut recherché vient d'un acte qui a 1, ou d'un crime des types que cite `GAME_DESIGN.md` §8 (alarme, tir, coup, arme sortie dehors, butin porté : un crime `ButinPorte` seulement si `ValeurButin` > 0, car les marqueurs et le sabotage passent aussi par ce type avec une valeur nulle). Le code qui pose ce statut, `UHotPointCrimes::SurCrime` (`Source/HotPoint/Crime/HotPointCrimes.cpp` l.71-84, écrit en T04), le pose aujourd'hui pour **tout** crime : il doit lire cette colonne. Ce fichier est à cette session depuis le 07/11 (coordinatrice, commit efc90e1) : lot 1 du plan de code. Un bandit discret qui atteint le **palier 3** devient recherché (C6).
- **Le sac et le vol discret** (réponse du créateur à la question Q12 de la session argent-sac, 07/11 : B ; fiche T06s S1, commit 7ef9d92) : le sac ne rend recherché (`OnButinPorte(vrai)`, × 0,5 à l'oubli) qu'**au-delà de 200 $ de butin** (argent et valeur des objets volés), ou avec un objet lourd ; en dessous, ni l'un ni l'autre. Le petit vol en douce sans témoin reste donc discret. Seuil : `Joueur.csv`, `sac_butin_visible_min` 200 (session argent-sac) ; la piste n'a rien à calculer, elle écoute `OnButinPorte`.
- **Si ça rate** : vol raté (civil qui s'éloigne) → aucun acte. **Liens** : civils (TM2, diffuse `OnCrime` et choisit l'acte), argent-sac (emplacement du sac ; plus de poches depuis le 07/11), témoins (S6), statut recherché (`Crime/HotPointCrimes.cpp`).
- **Essais** : `HotPoint.T04b.Tables` (colonne `rend_recherche`), `HotPoint.T04b.Temoin` (vol de dos sans témoin → chaleur 2, pas recherché, aucun signalement ; devant un témoin → recherché et `TEMOIN` ; à l'arraché → recherché et `TEMOIN`).

#### A5 — Actes de la carte vivante

- `DEGRADATION` 2, `SABOTAGE` 10, `ALARME_GRAND_COUP` 20, `CAISSE_LINGOTS` 15 par caisse (`GAME_DESIGN.md` §6, « La carte vivante ») ; tous des délits. `DEGRADATION` sert aussi pour l'enregistreur des caméras d'un commerce cassé (Maj + E 2 s ; proposition 5 de la session commerces, 06/11 au soir (`TASKS/JEU-commerces.md` §8 ter ; fiche T06c, partie S4, commit d372b0d)) : il n'y a plus d'`ENREGISTREUR` à consulter (S21). Idem pour la caméra d'un distributeur masquée (E 2 s ; session distributeurs, 07/11, fiche T06d D18). Comme tout acte, il compte qu'on le voie ou non ; il n'est signalé que si un témoin, une caméra ou un policier le voit.
- **Vitre ou vitrine brisée** (vitres cassables, demande du créateur du 07/11, système de la casse ; tranché par la piste le 07/11, règle « Décider soi-même ») : une vitrine de lieu brisée à pied, au coup ou à la balle, donne l'acte `VITRE_BRISEE` (nom choisi par la casse), **2 points, délit** (une chose, pas une personne : `GAME_DESIGN.md` §5, « La chaleur »), `rend_recherche` 1 : le bruit s'entend, ce n'est pas un délit discret. Les civils à moins de **20 m** l'entendent et deviennent témoins (`TEMOIN`, comme le cri du vol à l'arraché : session pnj-civils). Dans un lieu à **capteur de bris de vitre** (dispositif, T7 : bijouterie, vitrines), ligne `BRIS_VITRE` de `Signalements.csv` : **0 s / 30 m**, une fois par visite, puis le lieu sonne (`ALARME_LIEU`). Repères : *Payday 2*, une vitre brisée alerte (repère donné par la coordinatrice) ; capteur du catalogue du QG, « tout de suite / 30 m » (`Docs/Propositions/Dispositifs-de-surveillance.md` §2). Une vitre cassée par une voiture, ou par une balle qui visait autre chose, ne donne pas d'acte (le tir a déjà son `COUP_DE_FEU`). **Fait le 07/11 (18 h)** : ligne `VITRE_BRISEE,2,0,,1` de `ChaleurActes.csv`, `DT_ChaleurActes` réimportée (27 lignes) ; la casse diffuse `OnCrime{Type=Coup, Acte=VITRE_BRISEE, Auteur, Lieu}` (`VilleNeuve/CasseMonde.cpp`) : le type `Coup` rend recherché, et l'acte donne la sorte (délit) ; essais verts : `HotPoint.T04b.*`, `HotPoint.T03.*`, `HotPoint.T04.*`, `HotPoint.TM3.Vitres.Reseau`. La ligne `BRIS_VITRE` de `Signalements.csv` (capteur) vient avec le lot 3.
- **Si ça rate** : un acte inconnu de la table → refusé et écrit au journal, aucune chaleur. **Liens** : carte vivante (T06e), grands coups (T06f : `ALARME_GRAND_COUP`, `CAISSE_LINGOTS` quand la caisse quitte le yacht), argent-sac (aucun acte pour ramasser, poser, ranger : accord du 06/11).
- **Essais** : `HotPoint.T04b.Tables`.

#### A6 — Actes des commerces, des distributeurs et de la banque

- Réponses du 06/11 :
  - **commerces** : vol de caisse ouvert = `CAMBRIOLAGE` + `BUTIN_PAR_100_PIECES` (aucun acte nouveau) ; crochetage fermé = `CAMBRIOLAGE_DISCRET` ; **nouveau** : `VOL_ETALAGE` (délit, 2 points proposés, même niveau que `VOL_CIVIL_DISCRET` ; `signalement` vide : le gérant qui voit passe par `TEMOIN`) ;
  - **distributeurs** : forcer = `CAMBRIOLAGE` + `BUTIN_PAR_100_PIECES` ; **nouveau** : `RETRAIT_CARTE_VOLEE` (délit ; `signalement` vide : une carte encore valide, personne ne le sait) ;
  - **banque** : aucun acte nouveau (`CAMBRIOLAGE` ou `CAMBRIOLAGE_DISCRET` + `BUTIN_PAR_100_PIECES` ; `ALARME_GRAND_COUP` reste aux coups annoncés).
  - **arme du gérant prise dans l'étui** (proposition 6 de la session commerces, 06/11 au soir (`TASKS/JEU-commerces.md` §8 ter ; fiche T06c, partie S4, commit d372b0d)) : pas d'acte à part, les règles existantes suffisent : gérant tué → fouille du corps, aucun acte (A8, accord avec argent-sac) ; gérant braqué → compris dans `BRAQUAGE_GERANT` ; arme laissée sous le comptoir → `VOL_ETALAGE` 2 ; prise sur un gérant vivant et non braqué → `VOL_CIVIL_ARRACHE` 5. Dehors, elle rend recherché comme toute arme sortie (`ObjetIllegalSorti`).
- Valeurs fixées ici (la piste est propriétaire de `ChaleurActes.csv`) : `VOL_ETALAGE` **2** (confirmé par l'étude de la session commerces, `TASKS/JEU-commerces.md` §7 : vol à l'étalage de GTA V et GTA Online, rayons vidés de RDR2 qui alertent la loi ; aucune recharge du commerce après un vol à l'étalage) et `RETRAIT_CARTE_VOLEE` **2**, délits, `signalement` vide : deux petits vols sans violence ni alarme, au niveau de `VOL_CIVIL_DISCRET` (`GAME_DESIGN.md` §6, « La carte vivante ») ; l'argent retiré ou volé s'ajoute par `BUTIN_PAR_100_PIECES`. Si l'étude d'une de ces sessions trouve un repère qui donne autre chose, elle le dit et la ligne change (envoyé aux deux sessions le 06/11).
- **Si ça rate** : comme A5. **Liens** : commerces (T06c), distributeurs (T06d-2), banque (TB1).
- **Essais** : `HotPoint.T04b.Tables`.

#### A7 — `BRAQUAGE_CIVIL` et `BRAQUAGE_GERANT`

- **D'où ça vient** : décision du créateur du 06/11 au soir, « Comme un vrai criminel » (`GAME_DESIGN.md` §6, « Comme un vrai criminel », tableau des sortes §5 ; écrit par la session distributeurs, commit fbd88b2) : tout civil et tout PNJ peut être menacé arme au poing pour obtenir ce qu'il porte (portefeuille, code de sa carte : question 2 de la session distributeurs, `TASKS/T06d-distributeurs.md`). `BRAQUAGE_CIVIL` sert pour un civil de la rue et pour un client dans un lieu ; **`BRAQUAGE_GERANT`** pour le PNJ qui tient la caisse d'un lieu (gérant ou caissier d'un commerce ; guichetier si la session banque le demande). Acte à part, demandé par la session fouille (06/11 au soir) : braquer un client ne doit pas vider la caisse, et menacer l'employé a ses propres règles (ci-dessous).
- **Règle** : **10 points**, sorte **violence** (`violence` = 1), `signalement` vide. **Un seul acte par braquage, envoyé au début** (première mise en joue d'un PNJ pour obtenir quelque chose, ou premier « À terre ! » crié arme en main), **qu'il réussisse ou non** : braquer est une violence dès la menace (`GAME_DESIGN.md` §5 ; GTA V donne déjà 1 étoile pour « tenter de voler un civil », JEU-piste [S2] ; proposition 3 de la session commerces, 06/11 au soir (`TASKS/JEU-commerces.md` §8 ter ; fiche T06c, partie S4, commit d372b0d)). Pas de `VOL_CIVIL_ARRACHE` en plus ; le code donné n'est pas un acte. **Crier « À terre ! » arme en main** est une menace, donc le début d'un braquage (proposition 4 de la session commerces) : `BRAQUAGE_GERANT` dans un lieu où se tient un gérant, `BRAQUAGE_CIVIL` ailleurs ; cri, puis mains levées, puis remise = un seul acte. Dehors, l'arme sortie rend déjà recherché (crime `ObjetIllegalSorti`, sans chaleur : `Source/HotPoint/Weapons/HotPointArmes.cpp` l.295-306).
- **`BRAQUAGE_GERANT`** : **20 points**, violence, `signalement` vide (les cas de la menace sont cités dans `GAME_DESIGN.md` §4, « Menacer l'employé ») : menacer un employé est un braquage (réponse du créateur du 07/11 (14 h 40), « Vrai criminel gagne » (`GAME_DESIGN.md` §4, commit 329b13f) ; le « +2 sans signalement » du QG est retiré) ; envoyé une fois, **au début** du braquage (règle ci-dessus), même s'il est arrêté ensuite ; à la fin d'un braquage réussi, les commerces envoient un second crime `OnCrime{Type=ButinPorte, Acte=BRAQUAGE_GERANT_REUSSI, Auteur=bandit, Victime=gérant, Lieu=position du gérant, ValeurButin=0}` : un **acte marqueur à 0 point**, ni violence ni signalement (la chaleur du braquage est déjà comptée au début). Il dit au lieu de remettre la caisse et ne se confond ni avec un vol sur un client (pnj-civils) ni avec une fin de fouille ; le butin et sa chaleur partent ensuite du lieu (`ButinPorte` avec `ValeurButin`), comme une fin de fouille (accord de la session fouille, 06/11 au soir, fiche T06a E19, commit 6e6e344d ; même butin que la fouille : réponse A du créateur à sa Q7). **Pourquoi 20** : GTA V donne **2 étoiles** pour le braquage d'une supérette (JEU-piste [S2] ; [S50] : 1 étoile quand la caisse est vidée, 2 en sortant), soit 20 chez nous (`VOL_VOITURE_POLICE`, `RENVERSER_POLICIER`) ; plus que forcer la caisse (`CAMBRIOLAGE` 15), car c'est une violence. Supérette braquée : 20 + 6 (200 $, `BUTIN_PAR_100_PIECES`) = 26, palier 2 ; forcée : 15 + 6 = 21, palier 1. **La menace (GD §4, 07/11)** : arme pointée à moins de **8 m**, l'employé (caissier, pharmacien, gérant) n'appuie pas sur l'alarme ; au bout de **6 s**, il donne la clé ou le code de la réserve ou du coffre : les commerces envoient alors le crime marqueur `MENACE_EMPLOYE_CLE` (0 point) et le lieu ouvre (session fouille, T06a E22). Si le bandit baisse l'arme, s'éloigne à plus de 8 m ou tire, l'employé appuie sur l'alarme **3 s** plus tard (`ALARME_LIEU`), et cette alarme signale aussi la menace : posture « armé » au rapport (C8). Un témoin qui voit la menace la signale aussi (`TEMOIN`). Blessé ou tué avant la fin des 6 s, l'employé ne donne ni clé ni code (hypothèse du QG, GD §4). Les employés et le gérant sont là **dès la version grise (J2)** : réponse B du créateur aux commerces, 07/11 (`GAME_DESIGN.md` §4, commit 74ed8de) ; le braquage du gérant et la menace de l'employé arrivent donc en J2. Pas de `CAMBRIOLAGE_DISCRET` pour ce bandit pendant la visite (règle de la session fouille : le lieu le note dès `BRAQUAGE_GERANT`, même si le braquage échoue, pendant `restock_s`) ; s'il force ensuite un autre point : `CAMBRIOLAGE` et alarme, comme d'habitude. Ce crime n'est **pas** de type `Alarme` : le braquage ne fait aucun signalement par lui-même ; le gérant signale en appuyant sur le bouton (crime `Alarme` **sans acte** → `ALARME_LIEU`, aucune chaleur de plus) ou en appelant une fois sorti (`TEMOIN`), selon les réactions de la session commerces.
- **Pourquoi 10** : GTA V donne **1 étoile** pour « tenter de voler un civil » (JEU-piste [S2]) et 1 à 2 pour le braquage d'une supérette ([S50]) ; chez nous 1 étoile = 10 points (`VOL_VOITURE`, A2). Au-dessus de `VOL_CIVIL_ARRACHE` (5, sans arme), au-dessous de `CAMBRIOLAGE` (15, un lieu entier avec alarme). La règle de la menace (8 m, 6 s) vaut aussi pour un civil dans la rue (session distributeurs, fiche T06d) : `BRAQUAGE_CIVIL` 10 ; pour un employé dans un lieu : `BRAQUAGE_GERANT` 20.
- **Pourquoi « violence »** : la posture « armé » imite le réel « suspect armé et dangereux » (`GAME_DESIGN.md` §5, « La chaleur ») : un civil braqué arme au poing signale un homme armé. La police IA tire donc sur lui dès que le signalement arrive (posture posée au rapport, C8). C'est écrit dans le tableau des sortes de `GAME_DESIGN.md` §5 (commit fbd88b2) ; la règle « pas de civil menacé avec une arme » de `TASKS/JEU-COMPLET.md` l.248 est remplacée par GD §6, « Comme un vrai criminel » (mise à jour du plan : session d'origine).
- **Bandit** : son icône de posture passe à « armé » à l'arrivée du rapport du civil (C9). **Police** : appel « [Témoin] braquage à main armée, <lieu> », priorité 2 (toute source qui rend « armé »). **PNJ** : le civil braqué fuit puis appelle comme après un vol à l'arraché (`TEMOIN`, 15 s tenues par lui) ; les témoins à 20 m aussi (session pnj-civils).
- **Voit et entend** : rien de plus que pour un témoin (S6).
- **Si ça rate** : le téléphone du civil lui est arraché pendant l'appel → pas de rapport (S6), mais l'acte reste (la chaleur monte au braquage ; le signalement attend un autre témoin) ; un policier qui voit le braquage → `VU_POLICIER_*`, posture tout de suite.
- **Chiffres** : `ChaleurActes.csv` : `BRAQUAGE_CIVIL,10,1,`, `BRAQUAGE_GERANT,20,1,`, `BRAQUAGE_GERANT_REUSSI,0,0,` et `MENACE_EMPLOYE_CLE,0,0,` (JEU-piste §6).
- **Liens** : pnj-civils et sessions des lieux (commerces, banque, distributeurs : envoient l'acte ; mains levées, fuite, appel), argent-sac (poche : comme `VOL_CIVIL_ARRACHE`), fouille (caisse remise au bandit sur `BRAQUAGE_GERANT_REUSSI`), posture (C8).
- **Essais** : `HotPoint.T04b.Tables` (ligne présente) ; `HotPoint.T04b.Posture` (braquage signalé par un témoin → « armé » à l'arrivée du rapport, pas avant ; braquage arrêté après la menace → l'acte compte ; « À terre ! » puis mains levées puis remise → un seul acte).

#### A8 — `CIVIL_TUE`, `GERANT_TUE` et la source `CORPS_TROUVE`

- **D'où ça vient** : même décision du créateur du 06/11 au soir, « Comme un vrai criminel » (`GAME_DESIGN.md` §6, « Comme un vrai criminel », tableau des sortes §5 ; écrit par la session distributeurs, commit fbd88b2) : civils et PNJ peuvent être blessés et tués (GD §6 ; §13 mis à jour) ; corps fouillé (E 4 s, session distributeurs) ; appel quand un civil trouve le corps.
- **Règle** : `CIVIL_TUE` **10 points**, violence, `signalement` vide ; les coups ou tirs qui tuent comptent en plus (`COUP_COUTEAU` 1 par coup ; `TIR_PISTOLET` 2 avec `COUP_DE_FEU`) : tuer coûte donc plus que braquer. Repère : GTA V, « attaquer ou tuer un civil » = **1 étoile** (JEU-piste [S2]) → 10.
- **`GERANT_TUE`** (proposition 2 de la session commerces, 06/11 au soir (`TASKS/JEU-commerces.md` §8 ter ; fiche T06c, partie S4, commit d372b0d)) : **20 points**, violence, pour le PNJ qui tient la caisse d'un lieu (les mêmes que `BRAQUAGE_GERANT`). Tuer ne doit jamais coûter moins que menacer : avec `CIVIL_TUE` 10, tuer le gérant (10 + un tir 2 = 12) coûterait moins que le braquer (20) ; avec 20, tuer (20 + coups ou tirs) coûte toujours plus. C'est un principe, sans chiffre publié : GTA V ne distingue pas un commerçant d'un autre piéton (1 étoile, JEU-piste [S2]).
- **Décidé (07/11)** : réponse du créateur du 07/11 (14 h 40), « Vrai criminel gagne » (`GAME_DESIGN.md` §4, commit 329b13f) : l'employé peut être frappé, blessé ou tué comme tout civil ; `GERANT_TUE` reste à 20, au moins autant que `BRAQUAGE_GERANT` (20).
- **`CORPS_TROUVE`** (nouvelle ligne de `Signalements.csv`) : un civil qui voit le corps (même cône que les témoins, S6) appelle **tout de suite**, sans attendre comme pour un vol discret ; son rapport arrive à la fin de l'appel, 15 s comme tout témoin (`delai_tenu_par_source` = 1). Le corps dit « où », pas « qui » ni « où est le tueur » : **appel radio seul, sans cercle** (comme `CACHETTE_VUE`), « [Corps] civil tué, <lieu> » ou « [Corps] commerçant tué, <lieu> » (rôle de la victime : champ `RoleVictime` du rapport, aussi pour un témoin qui a vu le meurtre), priorité 2 ; une fois par corps. Le point chaud ne vient que d'un témoin qui a **vu** le meurtre (`TEMOIN`, avec la description). Repère : RDR2, un meurtre devant témoin donne une prime tout de suite, un délit sans témoin qui identifie le joueur n'en donne pas (JEU-piste [S51]).
- **Bandit** : rien ne s'affiche pour lui à l'appel du corps (aucun cercle). **Police** : va au lieu. **PNJ** : le civil qui trouve le corps fuit en appelant (session pnj-civils).
- **Voit et entend** : la ligne radio chez les policiers seulement.
- **Si ça rate** : corps retiré avant d'être trouvé (plafond des civils, session pnj-civils) → pas d'appel ; deux civils trouvent le même corps → un seul appel.
- **Fouille du corps et ramassage** (accord avec la session argent-sac, 06/11 au soir, fiche T06s S5) : aucun acte de plus. Ce qui se voit tombe au sol (`OnButinLache`), le reste se prend en fouillant le corps (E 4 s à 2 m), comme la règle « aucun acte pour ramasser, poser, ranger » (A5) ; porter ce butin donne `OnButinPorte` comme d'habitude.
- **Version 1, la « marque du boucher »** (fiche T06c, P6) : la description gardée par la piste (C7, S15) retient aussi le **motif le plus grave** signalé avec elle (`GERANT_TUE` en tête) ; le serveur des commerces le lit, et le commerçant qui reconnaît la tenue refuse de servir. Rien chez le client, rien de magique : seulement ce qui a été signalé.
- **Chiffres** : `ChaleurActes.csv` : `CIVIL_TUE,10,1,` et `GERANT_TUE,20,1,` ; `Signalements.csv` : `CORPS_TROUVE` (15 s tenues par le civil, aucune précision, une fois par corps, `radio_priorite` 2).
- **Liens** : distributeurs (T06d), commerces (gérant tué, marque du boucher P6), pnj-civils (mort, corps, découverte : envoie `OnRapport{Source=CORPS_TROUVE}`), Ibrahim (dégâts des armes sur les civils et PNJ).
- **Essais** : `HotPoint.T04b.Tables` ; `HotPoint.T04b.Sources` (corps trouvé : appel radio sans cercle ; un seul appel pour deux civils).

### Ce qui traverse tout le système

#### T1 — Réseau, serveur dédié, client tricheur

- Tout le calcul est sur le serveur ; les clients ne font que recevoir (règle 8).
- **Essais** : `HotPoint.T04b.Reseau` (hôte + invité, 50 ms par sens, 1 % de pertes : `PointChaud` reçu par son seul propriétaire ; `bArmeSignalee` et `bCorrespondDescription` par tous ; `bTraceurActif` par son seul propriétaire ; liste radio chez le policier seulement) ; `HotPoint.T04b.ServeurDedie` (même chose avec un serveur séparé, sur le modèle de `HotPoint.TP1.ServeurDedie`) ; `HotPoint.T04b.Tricheur` (l'invité écrit chez lui un faux point chaud et une fausse posture : le serveur et l'autre joueur ne voient rien changer ; un client de bandit n'a jamais l'acteur du central).

#### T2 — Arrivée en cours de partie

- Un policier qui arrive reçoit les points chauds actifs et les appels de la liste ; un bandit qui arrive n'a pas de point chaud (chaleur 0).
- **Essais** : `HotPoint.T04b.Arrivee`.

#### T3 — Départ, arrestation, changement de camp

- **Départ** (déconnexion) : son point chaud et ses appels sont retirés. La piste n'est **jamais sauvegardée** (elle dure au plus 90 s sans signalement) : rien à garder pour TR1. Ce que devient la chaleur à la reconnexion : session réseau (Ibrahim, V1-A).
- **Arrestation** (`OnArrestation`) : point chaud retiré, posture et description remises à leur valeur de départ ; appel radio « [Arrestation] <bandit> arrêté par <policier>, <lieu> » (après l'arrestation, l'identité n'est plus un secret) ; **chaleur remise à 0** et statut « recherché » retiré, par Heat, donc par cette session (réponse A du créateur à la question 1 de T08a, 06/11 ; `TASKS/T08a-arrestation.md` A7, A13). Aucune protection à la réapparition : un non-recherché ne se plaque pas, et un nouveau délit le rend de nouveau recherché par les règles ordinaires de la piste.
- **Changement de camp** : le joueur qui quitte la police perd l'acteur du central au bout de `RelevantTimeout` (5 s, `BaseEngine.ini` l.1864) ; la règle d'attente du changement de camp (réseau, Ibrahim) doit dépasser ces 5 s.
- **Essais** : `HotPoint.T04b.Arrivee` (départ, arrestation simulée). La session arrestation attend que l'écoute de `OnArrestation` soit en ligne pour passer son essai `HotPoint.T08a.Chaleur` (chaleur à 0 ; son code diffuse déjà l'événement) : la prévenir à ce moment.

#### T4 — Charge à 15 joueurs

- 5 bandits recherchés avec toutes les sources actives, 10 policiers : débit de l'acteur du central et des états de joueur.
- **Seuil** : la piste ne doit pas prendre plus de **1 %** du débit maximal d'un client dans le moteur, soit **1 000 octets par seconde** en moyenne par client policier (`MaxInternetClientRate=100000`, `Engine/Config/BaseEngine.ini` l.1861) : elle n'est qu'un système parmi une quinzaine, et ses données changent au plus toutes les 2 s.
- **Essais** : `HotPoint.T04b.Charge` (5 recherchés avec toutes les sources, 10 clients policiers simulés, 5 min : débit moyen par client écrit dans `Saved/Claude/T04b/charge.log` ; rouge au-dessus de 1 000 octets/s).

#### T5 — Mesures de partie

- Pour T10a (session arrestation), format commun convenu le 06/11 (`TASKS/T08a-arrestation.md` A17) : fichier `Saved/Mesures/piste.csv`, UTF-8, virgule, point décimal, une ligne d'en-tête, **une ligne par événement** (les moyennes sont calculées par le résumé de la session arrestation) ; serveur seulement.
- Colonnes : `partie` (`FApp::GetSessionId()`, `Engine/Source/Runtime/Core/Public/Misc/App.h` l.292), `temps_s` (heure du serveur), `joueur` (`PlayerId`), `evenement`, `source`, `precision_m`, `palier`.
- Événements : `POINT_CHAUD` (à chaque signalement traité : source, précision), `PISTE_PERDUE`, `SOURCE_ARRESTATION` (à chaque arrestation : source du dernier signalement). De quoi calculer le temps moyen avant la piste perdue, la part des évasions et la source qui fait arrêter ; but : environ 50 % de victoires par camp (`GAME_DESIGN.md` §10).
- **Fin de cavale** : `RECHERCHE_DEBUT` et `RECHERCHE_FIN` sont écrits par la session arrestation dans `arrestation.csv` (victoire du bandit quand la chaleur revient à 0 sans arrestation, victoire de la police à l'arrestation : réponse C du créateur à la question 4 de T08a, 06/11) ; la piste ne les répète pas dans `piste.csv`.
- **Essais** : `HotPoint.T04b.Mesures` (un scénario fixe écrit les lignes attendues).

#### T6 — Les trois versions de l'ARRÊT J1

- **Règle** (`GAME_DESIGN.md` §8, « Plaquage », le plan actuel d'essai d'arrestation dans `TASKS/JEU-COMPLET.md` ; demande de la session arrestation, 06/11, T08a A16) : trois jeux de chiffres, **FACILE** (pour le bandit), **MOYEN** (par défaut : `GAME_DESIGN.md`) et **DUR**, changés en jeu par la commande commune `HotPoint.Version FACILE|MOYEN|DUR`, **dont la piste est propriétaire** (décision de la session d'origine, 06/11) : écrite dans `Heat/`, elle diffuse le changement et chaque système abonné choisit sa ligne de CSV (arrestation : `Arrestation.csv` ; Ibrahim : vitesse et vue des IA) ; absente de la version livrée ; touche : T09a.
- **Ce qui change** (trois leviers seulement, pour que l'essai se lise) : délai de traitement du palier × 1,5 / × 1 / × 0,5 (palier 1 : 30 / 20 / 10 s) ; piste perdue après 60 / 90 / 120 s ; barre d'oubli pleine en 45 / 60 / 90 s par palier.
- **Chiffres** : `Piste.csv` : trois lignes `FACILE`, `MOYEN`, `DUR` (au lieu d'une ligne `PISTE`), colonnes `traitement_mult` et `piste_oubli_s` ; `Oubli.csv` : trois lignes, `duree_palier_s` 45 / 60 / 90, le reste identique. Repères : GTA V perd les étoiles en 30 à 90 s selon le niveau ; ps-dispatch garde un repère 2 min ; « la police n'a pas le temps de réagir » à 30 s (JEU-piste §6).
- **Bandit, police, PNJ** : rien ne change dans les règles, seulement les chiffres. **Voit et entend** : la version en cours s'affiche dans le coin de l'écran pendant l'essai (T09a). **Si ça rate** : une version inconnue est refusée, la version en cours reste.
- **Liens** : arrestation (mêmes trois noms), police IA (Ibrahim : vitesse et vue).
- **Essais** : `HotPoint.T04b.Versions` (chaque version change les trois leviers et rien d'autre ; le serveur seul change de version, un client qui l'écrit chez lui n'a aucun effet).

#### T7 — Les dispositifs de surveillance (J2 pour les 3 lieux gris, version 1 pour les autres)

- **D'où ça vient** : décision du créateur du 07/11 (`GAME_DESIGN.md` §4, système noté 17/20) : chaque lieu a ses **dispositifs** (voisin, caméra, alarme silencieuse, garde, coffre à balise), chacun **source de signalement** et **neutralisable** ; un dispositif neutralisé revient après un temps (hypothèse : 15 min). Catalogue détaillé : `Docs/Propositions/Dispositifs-de-surveillance.md` (proposition du QG, **à valider par le créateur**, sauf la parade « menace », validée le 07/11).
- **Quand** (réponses du créateur aux questions Q8, Q9 et Q10 de la session fouille, 07/11 (14 h 37) : « A partout ») : les dispositifs du QG viennent **dès J2** sur les 3 lieux gris et s'essaient à l'ARRÊT J2 : **supérette** : caméra fixe et coffret ; **maison** : voisin fixe (`TEMOIN`, `Qui` = `VOISIN`, le lieu tient les 15 s) ; **armurerie** : caméra fixe, détecteur de mouvement, coffret et boîtier de ligne (gros lieu : alarme silencieuse, S22). Le reste du catalogue attend la validation du créateur.
- **Règle pour la piste : une seule source des chiffres.** Chaque dispositif de `Data/Dispositifs.csv` (session fouille, avec T06a ; accord du 07/11, T06a E20 à E22) nomme sa ligne de `Signalements.csv` dans sa colonne `signal` et envoie `OnRapport{Source = signal, Bandit, Lieu}` quand il voit le bandit ; son délai et sa précision viennent de cette ligne, jamais d'une copie (les colonnes `delai_s` et `precision_m` du catalogue du QG sont à retirer). Correspondance :

| Dispositif | Ligne de `Signalements.csv` | Élément |
| --- | --- | --- |
| Voisin ou témoin | `TEMOIN` (`Qui` = `VOISIN`) ; le voisin fixe d'une maison (une fenêtre, sans PNJ en J1) aussi : le lieu tient lui-même les 15 s de l'appel (`delai_tenu_par_source` = 1) ; le catalogue propose 10 s / 60 m, GD §5 garde 15 s / 50 m tant que le créateur ne l'a pas validé | S6 |
| Caméra fixe ou tournante | `CAMERA_LIEU` (2 s / 10 m, comme le catalogue) : une seule ligne pour les deux, mêmes chiffres ; le type reste dans `Dispositifs.csv` (colonne `type`) | S7 |
| Alarme silencieuse | `ALARME_SILENCIEUSE` (crocheté) ; `ALARME_LIEU` (forcé, ou employé qui appuie) | S22 |
| Garde posté | `VU_VIGILE` (0 s / 5 m / 2 s, comme le catalogue) | S8 |
| Coffre à balise, traceur de sac | `TRACEUR_SAC` ; le catalogue propose 20 s / 20 m / 20 s, GD §5 garde 0 s / 30 m / 30 s tant que le créateur ne l'a pas validé | S9 |
| Détecteur de mouvement, lasers, bris de vitre, vibrations, poids, porte à code forcée | lignes nouvelles, ajoutées ici quand le créateur aura validé le catalogue ; **décidé pour le détecteur de mouvement** (Q8 A de la fouille, 07/11) : ligne `DETECTEUR_MOUVEMENT`, 5 s / 30 m (chiffres du QG), une fois par visite, appel radio « [Détecteur] <lieu> », puis le lieu sonne (`ALARME_LIEU`) ; J2 (armurerie grise) (chiffres du QG : 5 s / 30 m ; 0 s / 15 m ; 0 s / 30 m ; 0 s / 30 m ; 0 s / 15 m ; 0 s / 30 m) | T7 |

- **Neutraliser** : caméras coupées au coffret → le lieu envoie `OnCrime{Type=ButinPorte, Acte=SABOTAGE, ValeurButin=0, Auteur, Lieu}` (10 points, délit, `rend_recherche` 0) puis `OnRapport{Source=COUPURE_CAMERAS}` ; la piste tient les 30 s, et l'appel radio est seul, sans cercle (accord avec la session fouille, T06a E21, 07/11) ; caméra d'un distributeur masquée (E 2 s, T06d D18) → `DEGRADATION` 2, puis plus rien jusqu'à son retour ; relais brouillé → `BROUILLAGE` (S14) ; garde neutralisé → il ne voit plus (police IA, T07c) ; menace de l'employé (A7). Un dispositif neutralisé n'envoie rien jusqu'à son retour (`revient_apres_s`, hypothèse 900 s).
- **Bandit, police, PNJ** : ceux de chaque source. **Voit et entend** : ceux de chaque source ; un voisin ou un garde qui voit le bandit note sa **tenue** (S15).
- **Si ça rate** : dispositif sans ligne de `Signalements.csv` → refusé au démarrage, écrit au journal ; dispositif neutralisé qui revient pendant un casse → il envoie normalement.
- **Chiffres** : ceux des sources (`Signalements.csv`) ; retour 900 s (`Dispositifs.csv`, hypothèse de GD §4).
- **Carte** : les lieux (`Lieux.csv`, `Dispositifs.csv`).
- **Liens** : fouille (T06a, `Dispositifs.csv`), banque (TB1), commerces (T06c), carte vivante (T06e), grands coups (T06f), Ibrahim (T07c : caméras, gardes).
- **Essais** : `HotPoint.T04b.Tables` (chaque dispositif a sa ligne de source) ; `HotPoint.T04b.Sources` (dispositif neutralisé : rien ; revenu : il envoie).

#### T8 — Ce que la piste donne aux autres systèmes

- **« Traqué »** (dépôt direct au QG, décision du créateur du 07/11, `GAME_DESIGN.md` §4 et §10 : « aucune piste active sur lui (pas de point chaud sur sa position) et aucun policier en vue ») : un bandit est traqué si son point chaud est actif (moins de `piste_oubli_s`) **et** que son cercle contient sa position, **ou** s'il est « vu » (définition de S4, marge `vu_humain_marge_s`). Le serveur du dépôt (session argent-sac, élément D1, J2) le lit dans `AHotPointEtatJoueur.PointChaud` (Core) avec la règle de S4 : aucun appel vers `Heat/` (règle des modules).
- **Appel au début d'un dépôt** (décidé le 07/11 par la session d'origine, règle du créateur « Décider soi-même », `TASKS/SESSIONS-SYSTEME.md`, commit 909b034) : quand un dépôt commence, argent-sac envoie `OnRapport{Source=DEPOT, Lieu=le point de dépôt}` ; le central annonce par radio « [Dépôt] Activité suspecte au point de dépôt <nom> », **le nom du point seulement, sans aucune zone sur le bandit** (il n'est pas traqué, sinon le dépôt est refusé). La police a ainsi une chance d'intervenir pendant les 10 s du dépôt : un moment de tension plutôt qu'une formalité. Repère : la fusée d'extraction de la Dark Zone de *The Division* prévient tous les joueurs de la zone, sur leur écran et leur carte, pendant les 90 s d'attente de l'hélicoptère (JEU-piste [M42][M43]). `Signalements.csv` : ligne `DEPOT` (0 s, aucune précision, une fois par dépôt, priorité 1). J2, avec le dépôt (D1).
- **Piste perdue** (renforts du palier 4, C5 ; Ibrahim, T11) : le point chaud effacé est le signal ; aucun événement de plus.
- **« Vu »** : la définition de S4, une seule source (argent-sac s'en sert déjà pour l'arrachage d'une balise).
- **Si ça rate** : un client ne lit jamais ces états pour décider (le serveur décide). **Chiffres** : ceux de C5 et S4. **Liens** : argent-sac et relais (dépôt), Ibrahim (renforts, T11).
- **Essais** : `HotPoint.T04b.Traque` étendu (cercle actif qui contient le bandit → traqué ; cercle qui ne le contient plus → pas traqué ; vu → traqué).

## Interfaces utilisées ou fournies

- **Core, ajouts déclarés par cette fiche** (déjà prévus par la fiche du 20/10, section « Interfaces » ; à confirmer par Ibrahim par le créateur, `TASKS/SESSIONS-SYSTEME.md` « Règles ») :
  - `AHotPointEtatJoueur` : `bArmeSignalee` et `bCorrespondDescription` (à tous) ; `FHotPointPointChaud PointChaud` et `bTraceurActif` (au propriétaire, `COND_OwnerOnly`, comme `Reperage`).
  - `UHotPointEvenements` : `OnSignalement(AActor* Joueur, FName Source, const FVector& Centre, float RayonCm)` (sortie : au moment du traitement) ; **`OnRapport(const FHotPointRapport&)`** (entrée : une seule forme pour toutes les sources hors `OnCrime` et `OnVuParPolice` : témoin, policier humain qui voit, caméra, enregistreur, garde, corps trouvé, tir d'un PNJ, carte signalée, cachette vue, annonce, figurant, brouillage ; `FHotPointRapport` = `Source` (ligne de `Signalements.csv`), `Qui` (`CIVIL`, `VOISIN`, `GERANT`, `CLIENT`, `SAUVETEUR`, `CONDUCTEUR`, `POLICIER`, `CAMERA`, `GARDE`, `CENTRAL` ; pour le texte radio), `Temoin` (l'acteur qui rapporte, peut être nul), `Lieu` (nom de ligne de lieu, facultatif), `Bandit` (peut être nul : annonce), `PositionVue`, `Direction`, `Voiture` (nulle = à pied ou pas vue), `Objet` (facultatif : objet volé), `RoleVictime` (facultatif : rôle de la victime d'un meurtre, `CIVIL`, `GERANT`…, pour le texte radio « commerçant tué » et la marque du boucher de la version 1 ; ajouté le 06/11 au soir), `HeureObservation` (heure du serveur au moment où la source a vu) ; formats convenus avec pnj-civils, commerces, distributeurs et banque le 06/11) ; **`OnBalise(FName IdObjet, AActor* Porteur, const FVector& PositionFixe, FName Etat, bool bActive)`** (traceurs ; diffusé par argent-sac à chaque changement d'état : `PORTE` (porteur = joueur), `COFFRE` (porteur = voiture), `SOL` et `CORBEILLE` (porteur nul, position fixe), `PLANQUE`, mis à l'abri, saisi (inactif) ; proposé à argent-sac et à la banque le 06/11, à la place d'un appel direct de Heat vers `Crime/Sac/`, interdit par la règle des modules).
  - `OnZoneRecherche` garde sa signature.
- **Heat, fourni** : `UHotPointPiste` (`Heat/Piste/`) : `DernierPointChaud(Etat, Out)` (remplace `DerniereZone`), `Signaler(...)` pour les essais ; `AHotPointCentralRadio` (`Heat/Piste/`) : points chauds et appels radio, pertinent pour les seuls policiers.
- **Lu** : `OnCrime` (type du crime ; `violence` et `signalement` de l'acte), `OnVuParPolice` (policiers IA seulement), `OnMonte`, `OnDescendu`, `OnPlanque`, `OnChaleurChangee`, `OnStatutRechercheChange`, `OnArrestation`, `OnRapport`, `OnBalise`.
- **Demandé à Ibrahim** (par le créateur ; regroupé dans la liste unique de la fiche T08a, tableau des demandes, commit 28101dab) : les 3 ajouts de Core ci-dessus ; `Police.csv` : `tire_si_arme_seulement`, `jauge_mult_hors_description` (2), `etiquette_hors_description_m` (20) ; T07c (caméras, gardes : diffusent `OnRapport`) ; T07b (répartition des IA, C13, essai `HotPoint.T07b.Repartition`) ; T09a (dessin de C9, C10, C11 ; `OnRapport(VU_POLICIER_HUMAIN)` toutes les 5 s, vérifié par le serveur, essai `HotPoint.T09a.VuTricheur`).
- **Demandé aux autres sessions** (06/11) : fouille (`nom_affiche`, `alarme`, `zone_privee` dans `Lieux.csv` : **faits**, et `HotPointLieuxGeometrie::LieuA` ; 07/11 : colonne `alarme_silencieuse` dans `Lieux.csv`, crime `Alarme` aussi pour un gros lieu crocheté, `Dispositifs.csv` avec la colonne `signal`) ; carte-tm3 (`ZonesMuettes.csv`, feux à caméra) ; pnj-civils (témoins, `OnRapport`, colonne `source_temoin` dans `Civils.csv`) ; argent-sac (`OnBalise` ; 07/11 : argent porté, chaud ou froid, par `IHotPointPorteur`, C14) ; commerces, distributeurs, banque, commissariat (rapports, caméras, zones privées, actes A6) ; conduite (`libelle_radio` dans `Carrosseries.csv`, couleur de la voiture, actes A2, `OnBalise` des voitures à traceur) ; grands coups et carte vivante (annonce, brouillage, cachette vue) ; sons (alarme, bip radio, bip de balise, voix V1).

## Fichiers autorisés

- `Source/HotPoint/Heat/` (dont `Heat/Piste/` et la commande `HotPoint.Version`) ; `Source/HotPoint/Data/HotPointLignesPiste.h/.cpp` (structures nouvelles : `Signalements`, `Piste`) ; dans `HotPointLignesJeu.h` (l.127, l.161, l.172) et `HotPointTablesJeu.cpp` (l.92-94), seulement les 3 structures et les 3 lignes de `Chaleur`, `ChaleurActes`, `Oubli` (accord de la session d'origine du 06/11 : à tour de rôle, compiler et enregistrer aussitôt, ajouts libres, aucun retrait d'un champ lu par Core sans l'accord d'Ibrahim) ; `Source/HotPoint/Core/HotPointEtatJoueur.*`, `Core/HotPointEvenements.*`, `Core/HotPointTypes.h` (les seuls ajouts ci-dessus, après l'accord d'Ibrahim) ; `Source/HotPoint/Tests/HotPointT04bTest.cpp` (nouveau), `Tests/HotPointT03Test.cpp` (liste des tables ; à tour de rôle, tour demandé à la session d'origine), `Tests/HotPointT04Test.cpp` (essais de zone devenus essais de piste).
- `Data/Signalements.csv`, `Data/Piste.csv` (nouveaux), `Data/Chaleur.csv`, `Data/ChaleurActes.csv`, `Data/Oubli.csv` (lu par Heat depuis T04 : lignes des trois versions, T6).
- `Content/Donnees/DT_Signalements.uasset`, `DT_Piste.uasset` (nouveaux), `DT_Chaleur.uasset`, `DT_ChaleurActes.uasset`, `DT_Oubli.uasset` (réimportées) : `git lfs lock` avant, `unlock` après l'envoi.
- `Source/HotPoint/Crime/HotPointCrimes.h/.cpp` (le statut recherché, écrit en T04 ; donné à cette session le 07/11 par la coordinatrice, commit efc90e1 : il lit `rend_recherche`, A4). Le code qui touche `Crime/` ne s'enregistre sur la branche TM3 qu'après une compilation seule, pendant un tour d'Unreal.
- Cette fiche, `TASKS/JEU-piste.md`, `TASKS/_JOURNAL_TM3.md`, `Saved/Claude/T04b/` (hors Git).

## Fichiers interdits

- `Source/HotPoint/Police/`, `Weapons/`, `Net/`, `UI/`, `Data/Police.csv` (Ibrahim) ; le reste de `Crime/` (sessions fouille et argent-sac) ; `Player/`, `Vehicles/` ; tout autre `.uasset` ou `.umap` ; les documents de règles (session documents).

## Questions au créateur (posées le 06/11, en une seule fois)

**Réponses du créateur (06/11 au soir) : « Oui, les 4 »** : Q1 B, Q2 A, Q3 B, Q4 A. Écrites dans C3, C9, S1, S6, S9 et S11.

Les décisions générales du plan (`TASKS/JEU-COMPLET.md` §7) ne sont pas reposées ici. Celles qui bloquent ce système : **1** (carte : places des caméras et des lieux), **2** (Core et interface sur l'ordinateur d'Ibrahim), **4** (le gérant donne une alarme ou un témoin), **5** (lieux de J2, donc sources de J2), **7** (gardes postés, donc `VU_VIGILE`).

- **Q1** — L'alarme d'un lieu (qui ne voit personne) : qui est signalé ? A : le seul auteur ; **B (recommandé)** : tous les bandits recherchés à moins de 30 m du lieu à ce moment ; C : un cercle de groupe. (Un témoin, une caméra, un garde ne signalent que ceux qu'ils voient : règle 6.) Touche C3, S1.
- **Q2** — Le témoin qui appelle se voit-il, peut-on l'en empêcher ? **A (recommandé)** : téléphone visible au-dessus du civil 15 s, arrêt seulement en arrachant le téléphone (nouveau vol) ou en tuant le témoin (suite de « Comme un vrai criminel », 06/11 au soir) ; B : A + s'approcher à 5 m coupe l'appel ; C : rien ne se voit. Touche C9, S6.
- **Q3** — La balise d'un butin s'enlève-t-elle ? A : non (muette en planque, à l'extraction, sous terre) ; **B (recommandé)** : E maintenu 10 s, à l'arrêt, hors de vue, une dernière émission à l'arrachage ; C : brouillée en roulant vite. Touche S9, S11.
- **Q4** — En version 1, la balise remplace-t-elle le « ×0,5 » de la barre d'oubli quand on porte du butin (`GAME_DESIGN.md` §5, « Se faire oublier ») ? **A (recommandé)** : non, on garde les deux ; B : oui, seul le butin à balise ralentit l'oubli. Touche S9.
- **Q5** (posée le 07/11) — Le vol en douce sur un civil : le QG a écrit le 07/11 « vol sur un civil en douce sans témoin : aucun signalement » (GD §5) ; toi, le 06/11 au soir : « si il le vole le PNJ s'en rend compte tout de suite » (GD §6). **A (recommandé)** : le volé s'en rend toujours compte et appelle (`TEMOIN`) ; « discret » ne vaut que pour crocheter un petit lieu ; B : volé de dos sans autre témoin = rien, le volé ne remarque pas ; C : le volé remarque au bout de 20 s (l'ancienne règle de la carte vivante), puis appelle. Touche A4, S6. → **Réponse du créateur (07/11) : B**, « Ne s'aperçoit de rien » (question posée aussi par la session des civils) ; écrite dans A4 et S6.
- Texte complet, sources et raisons : `TASKS/JEU-piste.md` §8.

## Plan de code (après les réponses)

1. **Fait le 07/11 (tour d'Unreal de 15 h 17)** pour `ChaleurActes.csv` et le statut : colonnes `violence`, `signalement`, `rend_recherche`, 26 actes, `DT_ChaleurActes` réimportée, `UHotPointCrimes::RendRecherche` ; compilation complète verte ; essais verts : `HotPoint.T04b.Tables`, `HotPoint.T04b.Statut`, `HotPoint.T04.*`, `HotPoint.T07a.*`, `HotPoint.T03.*`. `Signalements.csv`, `Piste.csv`, les colonnes nouvelles de `Chaleur.csv` et les trois versions d'`Oubli.csv` viennent avec le lot 3, quand le code qui les lit change (un changement à la fois). Prévu au départ : données et statut recherché (sans Core, donc sans attendre Ibrahim) : les 5 CSV (dont `ChaleurActes.csv` avec `violence`, `signalement`, `rend_recherche` et les actes nouveaux), les structures de lignes et les tables livrées (`git lfs lock` des 5 `DT_*` avant la réimportation) ; `UHotPointCrimes::SurCrime` lit `rend_recherche` ; essais `HotPoint.T04b.Tables`, `HotPoint.T03.Livrees`, et un essai du statut (vol discret : pas recherché ; vol remarqué : recherché). Pendant un tour d'Unreal demandé à la session d'origine.
2. Core (après l'accord d'Ibrahim) : champs de l'état du joueur, `FHotPointRapport`, `OnRapport`, `OnSignalement`, `OnBalise`.
3. `UHotPointPiste` : file d'attente des rapports (heure du serveur), point chaud, vieillissement, traque, description, posture ; `DonnerLaZone` retiré de `UHotPointChaleur` ; essais solo à temps fixe (`Avancer(DeltaS)`, comme T04).
4. `AHotPointCentralRadio` : tableaux répliqués, `IsNetRelevantFor` ; essais réseau, serveur dédié, tricheur, arrivée, charge.
5. Sources J1 (S1 à S5), puis S6 avec TM2, puis S7 à S10 avec J2, puis la version 1.

## Terminé quand

- Chaque élément a ses 12 cases ✅ dans le tableau de suivi.
- `Build.bat` code 0 ; `HotPoint.T04b.*`, `HotPoint.T04.*`, `HotPoint.T07a.*`, `HotPoint.T03.Livrees` et `HotPoint.T02.Reseau.Scenarios` verts.
- Preuves dans `Saved/Claude/T04b/` ; une ligne par étape dans `TASKS/_JOURNAL_TM3.md` ; `GAME_DESIGN.md` §5 mis à jour par la session documents.

## Ajout du 07/11 (décision du créateur : discret ou bruyant)

- Un délit discret (crochetage d'un petit lieu, vol civil en douce sans témoin) ne produit **aucun signalement** ; la chaleur monte quand même.
- Nouvelle source **alarme silencieuse d'un gros lieu** (`GAME_DESIGN.md` §4 et §5) : 0 s si forcé, 20 s si crocheté (précision × 2), 30 m de base. Elle arrive avec les gros lieux (version 1) ; la source est prévue dans `Signalements.csv` dès T04b.
- **Palier 3** : zone de 100 m toutes les 10 s même sans source (hypothèse) ; palier 4 : traque inchangée.
- → **Intégré le 07/11** par la session piste : C6 (palier 3, centre décalé), A3 (`CAMBRIOLAGE_DISCRET` 2), S22 (alarme silencieuse) ; avec les autres règles du QG du 07/11 : A7 (menacer l'employé : braquage à 20, après la réponse du créateur), C14 (plancher de l'argent sale), S18 (se cacher), S23 (blanchiment), T7 (dispositifs), T8 (traqué, renforts) ; le vol en douce sur un civil : Q5, réponse B (A4).

## Rapport (10 lignes au plus)

- Fait (06/11) : étapes 1 et 2 (étude avec 2 agents de recherche, fiche de 46 éléments) ; besoins recensés auprès de 9 sessions (fouille, commerces, distributeurs, banque, civils, argent-sac, arrestation, commissariat, documents) ; relecture par un agent neuf : 15 manques trouvés, tous corrigés (dont la répartition des IA C13, le « vu » des policiers humains par `OnRapport`, la source par le type du crime, les sources S18 à S20, les 3 versions T6) ; 4 questions posées au créateur, répondues le 06/11 au soir (Q1 B, Q2 A, Q3 B, Q4 A) ; réponses intégrées aux demandes de 12 sessions (« Comme un vrai criminel », commissariat, commerces, fouille, arrestation, ia-du-jeu).
- Fait (07/11) : règles du QG du 07/11 intégrées (discret ou bruyant, alarme silencieuse, palier 3, menacer l'employé, dispositifs, argent sale, blanchiment, se cacher, dépôt direct, renforts) : 53 éléments ; question Q5 répondue (B : un vol en douce sans témoin n'est pas remarqué) ; menacer un employé = braquage à 20, l'employé peut être tué (« Vrai criminel gagne », 07/11).
- Preuve : `TASKS/JEU-piste.md` (sources [S1]-[S51], [M1]-[M43], en-têtes du moteur 5.8).
- Reste : étapes 3 à 12, après l'accord d'Ibrahim sur les ajouts de Core (par le créateur) et un tour de code et d'Unreal donné par la session d'origine.
- Risques : trop d'indices pour la police en version 1 (chaque source s'ajoute une par une et se mesure, T5) ; Core et interface dépendent d'Ibrahim.
- Temps et modèle : Opus 5.5.
