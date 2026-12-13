# Tables de données proposées (lots 02 à 07)

> Session Production, 15-16/11/2026. Ce sont des tables **proposées** : rien n'est copié dans `Data/`. C'est la session qui construit chaque lot qui les reprend, les relit et les met dans `Data/`. Le lot 01 est fait à part par la session « Règles » (pas de table ici).
> **État au 16/11, fin de matinée** : tables des lots **02 à 07 toutes corrigées** (`A-CORRIGER.md` : sections 1 à 3 faites, vérification croisée faite). Les tables du lot 07 suivent le verdict du son (aucune voix, socle P) et peuvent être reprises. À revoir quand le créateur aura choisi la façon d'extraire (`../96_EXTRACTION-A-TOUT-MOMENT.md`) : `Annonces.csv`, `FilCentral.csv`, `Astuces.csv`, `Experience.csv`.

## Format

UTF-8 sans BOM, fins de ligne LF, virgule, première colonne `Name`, point décimal. **Règle L24** : un chiffre n'a qu'une table propriétaire ; ailleurs, la case vaut 0 ou reste vide, et la description dit « lu dans X.csv ». « MODIFIÉE » = une table de même nom existe dans `Data/` ; « NOUVELLE » = elle n'existe pas encore.

## Lot 02 — combat et arrestation (corrigé)

| Fichier | État | Ce qui change |
| --- | --- | --- |
| `02/Armes.csv` | MODIFIÉE | calibre et cadence (pistolet 3,33 tirs/s, socle M) |
| `02/Arrestation.csv` | MODIFIÉE | délivrance 5 s, non plaquable 5 s, menotté sur place 90 s, pareil aux trois difficultés |
| `02/Combat.csv` | NOUVELLE | à terre, relever, mort ; ce que devient le sac (`mort_porte_va`) ; la durée au sol est lue dans `05/Sac.csv` |
| `02/IssuesCombat.csv` | NOUVELLE | les 10 issues d'un combat ; la saisie par la police est lue dans `Arrestation.csv` |
| `02/Sante.csv`, `02/Tir.csv` | MODIFIÉES | vie, armure, soins ; tir décidé par le serveur |

## Lot 03 — chaleur et police (corrigé)

| Fichier | État | Ce qui change |
| --- | --- | --- |
| `03/ChaleurActes.csv` | MODIFIÉE | **seule** table des actes (32), avec `ALARME_N2` ; la police ne fait pas de délit (socle N) |
| `03/Chaleur.csv`, `03/Police.csv` | MODIFIÉES | paliers ; vue de base 40 m |
| `03/PoliceForces.csv` | MODIFIÉE | novices, SWAT, armée, bouclage : multiplicateur de vue seulement ; entrée et fin lues par phase dans `PolicePhases.csv` |
| `03/PolicePhases.csv` | NOUVELLE | **seule** table des instants des phases |
| `03/Piste.csv`, `03/Signalements.csv`, `03/PoliceService.csv` | NOUVELLES | piste chaude, signalements (les pièges donnent le lieu sans délai ; délais lus dans `04/Dispositifs.csv`), service du policier |

## Lot 04 — lieux, pièges et butin (corrigé le 16/11)

| Fichier | État | Ce qui change |
| --- | --- | --- |
| `04/TypesLieux.csv` | MODIFIÉE | sécurité, sorties, butin min et max ; bijouterie à 3 vitrines ; « une fois par partie » = recharge 0 ; fourgon : 2 passages lus dans `EvenementsMonde.csv` (lot 08) ; **seule** table du niveau requis et de la recharge |
| `04/Butin.csv` | MODIFIÉE | sommes refaites en Python : banque 2 000-4 200 $ (argent seul), bijouterie 1 200-1 800 $ (recette au coffre la nuit), maison 150-300 $ |
| `04/Lieux.csv` | MODIFIÉE | 20 lieux ajoutés, plus YACHT_QUAI et FOURGON ; banque : 2 vigiles + 2 gardes ; **seule** table des vigiles ; caméras lues dans `Dispositifs_Lieux.csv` |
| `04/Banque.csv` | MODIFIÉE | niveau, recharge et vigiles à 0 (lus dans `TypesLieux.csv` et `Lieux.csv`) ; coupure du coffret 180 s ; temporisation 180 s à la banque centrale ; **seule** table de la perceuse |
| `04/SacObjets.csv` | MODIFIÉE | **seule** table des objets : bijoux 150-300 $, 7 objets ajoutés, colonne `famille` (lot 05), ligne RADAR_POLICE |
| `04/Dispositifs.csv`, `04/Dispositifs_Lieux.csv` | NOUVELLES | catalogue des pièges ; un piège posé par ligne (seule source du nombre de caméras) ; le coffre minuté lit sa perceuse dans `Banque.csv` |
| `04/VilleNeuve/Batiments_VilleNeuve.csv`, `Distributeurs_VilleNeuve.csv` | MODIFIÉES | familles et toits (25 bâtiments-lieux sans famille, fiche 04 R9) ; noms français des distributeurs |

Retirée le 16/11 : `04/ChaleurActes.csv` (la seule table des actes est `03/ChaleurActes.csv`, qui a `ALARME_N2`). Reste : le minimum de nuit des autres commerces (fiche 04, section f).

## Lot 05 — économie du voleur (corrigé ; `05/SacObjets.csv` retirée)

| Fichier | État | Ce qui change |
| --- | --- | --- |
| `05/Salon.csv` | MODIFIÉE | **seule** table du salon : réserve et plafond 300 $ + 100 $ par niveau au-dessus du 1er, 3 000 $ au plus (lot 05), plus les 8 lignes de l'insigne et des contrats (lot 06) |
| `05/Sac.csv` | MODIFIÉE | sac ; le sort de l'équipement à la mort est lu dans `02/Combat.csv` |
| `05/Boutique.csv` | MODIFIÉE | prix revus (F1 de la fiche 05) ; voitures du voleur recalées par le simulateur le 16/11 (150 à 2 150 $) ; voitures de police inchangées (elle ne perd rien) |
| `05/Blanchiment.csv`, `05/Filieres.csv`, `05/Radar.csv`, `05/EconomieCibles.csv` | NOUVELLES | receleur et blanchiment, filières, radar à police, cibles du joueur moyen par bande |
| `05/SacObjets.csv` | retirée le 16/11 | fondue dans `04/SacObjets.csv` (avec sa colonne `famille` et la ligne RADAR_POLICE) |

## Lot 06 — progression et salon (corrigé)

`06/Progression.csv` (32 clés en minuscules ; `xp_par_niveau` 235 depuis le 16/11), `06/Experience.csv`, `06/Competences.csv`, `06/Contrats.csv`, `06/Grades.csv`, `06/Recompenses.csv` : toutes NOUVELLES. La solde est lue dans `Grades.csv`.

## Lot 07 — interface et son (corrigé le 16/11 : aucune voix, socle P ; GD §19 lu)

| Fichier | État | Ce qui change |
| --- | --- | --- |
| `07/Interface/Annonces.csv` | NOUVELLE | 28 flash info : titre en capitales (`titre_fr`), une ligne, `signal` (court signal musical du chef) ; aucune colonne de voix ; SWAT, ARMEE, BOUCLAGE, FIN lus par phase dans `03/PolicePhases.csv` (`PHASE`, -1), préavis `PHASE_PREAVIS` |
| `07/Interface/FilCentral.csv` | NOUVELLE | fil **écrit** du central (police) et du scanner (voleur) : 27 lignes `FC_*`, textes exacts de la fiche 07 B11, paramètre `{il_y_a_s}` |
| `07/Interface/Musique.csv` | NOUVELLE | 11 moments (OUI / SIGNAL / NON) ; aucun fichier sauf `PARTIE_TROUVEE` (`J_PARTIE_TROUVEE_3s.mp3`) ; la musique est faite par le chef |
| `07/Interface/Cinematiques.csv` | NOUVELLE | 24 plans de `95_MONTAGE-CINEMATIQUES.md`, un texte par plan (clés `CIN_*`), aucune voix, `moment_musique` = CINEMATIQUES |
| `07/Interface/Astuces.csv` | NOUVELLE | 26 astuces ; aucune heure donnée à l'extraction (GD §19) |
| `07/Interface/Retours.csv`, `Interface_Regles.csv`, `Vibrations.csv` | NOUVELLES | retours sans voix (grésillement radio, sifflet, signaux) ; noms « fil central » et « signal » ; réglages du flash info |
| `07/Interface_Textes.csv` | NOUVELLE | 168 clés : `RISQUE_*` et `FIN_*` du lot 06, cartons `CIN_*`, deux réglages de musique ; plus de sous-titres |
| `07/SonsInteraction.csv`, `07/Ambiances.csv` | MODIFIÉES | sifflet du policier ajouté ; fête et pétards retirés |

## Tables retirées le 16/11

- `06/Salon.csv` : fondue dans `05/Salon.csv` (elle gardait les anciens plafonds 1 500 / 500 / 15 000).
- `07/Interface/Voix.csv` : retirée, aucune voix humaine (socle P1) ; les 50 mp3 restent dans `Saved/` sans servir.
- `07/Interface/AppelsRadio.csv` : remplacée par `07/Interface/FilCentral.csv` (fil écrit).

## Le simulateur

`../simulateur/simulateur.py` lit ces tables (lots 04, 05 et 06) ; résultat dans `../simulateur/RESULTAT.md` (tout y est non vérifié dans le jeu). Il tourne avec les tables du 16/11 ; ses réglages sont appliqués (`A-CORRIGER.md` §3, fait le 16/11).
