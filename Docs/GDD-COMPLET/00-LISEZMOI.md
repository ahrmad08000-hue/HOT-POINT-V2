# POINT CHAUD — GDD COMPLET (19/12/2026) — À LIRE EN PREMIER

> **Statut** : propositions complètes, écrites d'après les réponses d'Ahrmad du 19/12. **Ahrmad a validé les 10 points du 19/12 (21:44)** (§7 A bis) et m'a laissé décider en autonomie pour les documents `11`, `12`, `13`. **Le 20/12** : il accepte **le principe** de la sortie à tout moment (ancien point 9) ; j'ai écrit le **système** (`14`), la **règle d'écran propre** (`15`) et l'**autocritique** avec l'**ordre de construction** (`16`). **Le 20/12 (14:33), Ahrmad m'a délégué la validation : après autocritique et 10 corrections (`16` §2), tout le GDD complet (`00` à `16`) est VALIDÉ.** Il est fusionné dans `GAME_DESIGN.md` **au fil de la construction** (T58) ; d'ici là, **une règle validée ici l'emporte** sur l'ancienne règle de `GAME_DESIGN.md` qu'elle remplace. Les chiffres restent des hypothèses.
> **Pour qui** : Claude Code (il construit), Ibrahim, Ahrmad (il juge).
> **Tous les chiffres sont des hypothèses à régler à l'essai** (`Data/`). Rien n'est mesuré.
> **Méthode** : 10 vrais jeux regardés avant de créer les idées (§4). Chaque règle passe les 3 questions : comment un malin en abuse, ce que vit le perdant, si elle sert l'identité du jeu.

## 1. Les décisions d'Ahrmad du 19/12 (à l'origine de ce GDD)

| # | Décision (ses mots, résumés) | Où c'est traité |
|---|---|---|
| 1 | **Le but du jeu** : être logique, comme dans la vraie vie. Un voleur vole pour **devenir riche**, **être un vrai criminel**, **être le plus fort**, **montrer sa puissance**. Donner un **sens réel** au voleur : se mettre dans la peau d'un criminel. | `01-BUT-ET-CARRIERE.md` |
| 2 | **Le jeu policier** : les **sens du policier** ; être aussi logique, le rôle d'un policier **comme dans la vraie vie**. | `02-POLICE-SENS-ET-METIER.md` |
| 3 | **Panneaux d'amélioration** : **au salon seulement**. | `05-PANNEAUX-AMELIORATION.md` |
| 4 | **Ne jamais créer une règle pour interdire un élément du jeu.** Si une interdiction semble utile : **demander à Ahrmad avant.** | §2 ci-dessous |
| 5 | Le GDD doit être **complet** : objets, personnages, jeu policier, panneaux, compétences, rien d'oublié, pour que Claude Code construise tout ce qui manque. | `03` à `07` |
| 6 (19/12, 21:10) | **Reconstruire les contradictions** pour que le jeu ait **un vrai sens, complexe et agréable** ; **chaque objet doit avoir des utilités** (ex. des **clés** qui ouvrent certaines choses), avec des **fonctions réfléchies et révolutionnaires** ; puis **construire le GDD**. | `08` (contradictions), `09` (clés, serrures, traces), `10` (usages de chaque objet) |
| 7 (19/12, 21:44) | **Valider** les 10 points proposés ; **« arme sortie = menace »** mais **la position n'est pas dévoilée tant qu'il n'a pas tiré** (logique) ; **radars et radios** pour les deux camps, **objets construits**, **armes équipées** ; s'inspirer de *Payday* et des jeux de braquage ; **créer un système innovant** ; **organiser le GitHub** pour que Claude Code construise ; **décider en autonomie**. | `11`, `12`, `13` |

## 2. Principe du GDD : des conséquences, jamais de murs

Dans la vraie vie, rien n'empêche de voler : **c'est la conséquence qui freine**. Le jeu fait pareil.

- Tout acte est **possible**. Chaque acte a une **conséquence lisible** : chaleur, trace, témoin, notoriété, coût, perte de points de service, rival.
- Si une idée peut être abusée, on ajoute **un coût, un risque ou une trace**. **Jamais un mur.**
- Si un mur semble vraiment utile, on écrit la question dans §7 et **on demande à Ahrmad avant**. Aucun mur n'est ajouté par ce GDD.

| Acte possible | Conséquence logique (pas une interdiction) |
|---|---|
| Voler un civil | Chaleur, témoin possible, notoriété (« voleur de rue ») |
| Tirer sur un civil | Posture « armé » : la police tire ; réputation « cruel » chez les civils |
| Trahir un allié | Inscrit au profil, étiquette « traître » visible, contacts qui se méfient |
| Policier : tirer sans sommation sur un suspect « à interpeller » | **Bavure** : points de service perdus, civils témoins moins coopératifs |
| Policier : frapper un civil | Bavure, intégrité en baisse au profil |
| Porter la tenue d'un policier volée | Possible. La chaleur monte ; les policiers IA te contrôlent de près |
| Se montrer riche (montre en or, voiture de collection) | Notoriété en hausse, mais **cible** pour tous |
| Laisser sa **signature** sur un coup | Notoriété en hausse, mais la police reconnaît ta méthode |
| Garder un objet rare au lieu de le vendre | Pas d'argent tout de suite ; trophée, notoriété |
| Cambrioler le commissariat | Possible (salle des scellés) ; chaleur maximale |

## 3. Légende des documents

| Signe | Sens |
|---|---|
| ✅ | Déjà dans le dépôt (fait, ou règle écrite et validée) |
| 🟡 | Écrit dans le dépôt, **pas validé** et/ou **pas construit** (`Docs/Propositions/`, `TASKS/PRODUCTION-AAA/`) |
| 🆕 | **Nouveau dans ce GDD** (à valider) |
| 🎨 | Demande un asset : règle d'Ahrmad, **3 choix notés sur 20 d'abord**, on crée seulement s'il ne peut pas fournir |

## 4. Les 10 jeux regardés avant de créer

| # | Jeu | Ce qu'on en prend (et réinvente) | Où |
|---|---|---|---|
| 1 | **GTA Online** | Plusieurs **voies de carrière criminelle** (Executive, Gunrunner, Nightclub, Biker), des propriétés qui grandissent avec la fortune, un rang gagné par les jobs | `01` motivations, `05` planque |
| 2 | **Payday 2** | Réputation à niveaux, **arbres à paliers** (4 tiers par sous-arbre), **Infamy** : repartir de zéro contre un rang visible | `06`, `01` Légende |
| 3 | **Need for Speed Heat** | La **chaleur** multiplie la récompense, mais **on ne l'encaisse qu'en rentrant sain à la planque** | `01` risque et gain |
| 4 | **The Division 2** (Dark Zone) | Statuts de **notoriété par paliers** (Rogue, Manhunt), **prime** sur la tête, butin contaminé à extraire | `01` notoriété |
| 5 | **Hunt: Showdown** | Le **son** décide : pièges sonores (corbeaux, verre), Dark Sight, indice qui trahit | `02` ouïe |
| 6 | **Rainbow Six Siege** | **L'information gagne** : drones, caméras, son ; un joueur renseigne, un autre agit | `02` caméras, radio |
| 7 | **Ready or Not** | Police **à procédure** : sommation avant la force, arrêter vivant, preuves à relever, **force non autorisée = points perdus** | `02` métier, bavure |
| 8 | **L.A. Noire** | **Scène de crime** : on cherche des indices, un carnet les garde, l'interrogatoire, points d'**intuition** | `02` toucher, mémoire, instinct |
| 9 | **Escape from Tarkov** | **Planque** à modules qu'on améliore avec objets et argent ; **confiance** des marchands par niveaux | `05`, `04` contacts |
| 10 | **Arc Raiders** | **Établis** à niveaux payés avec ce qu'on **extrait** ; arbre de 3 branches ; **Expédition** (repartir contre des gains permanents) | `05`, `06`, `01` Légende |

Sources vérifiées le 19/12 : Wikipédia et wikis de chaque jeu, blog PlayStation (NFS Heat), Ubisoft (Division 2, R6), Crytek (Hunt), Embark (Arc Raiders), Rockstar (GTA Online).

**Troisième série (19/12 soir, détection, radars, radios, braquage)** : *Payday 2* et *Payday 3* (brouilleur, repérage, passage furtif → bruyant), *Rainbow Six Siege* (capteur à travers les murs, batterie), *Alien: Isolation* (détecteur de mouvement seul), *Dead by Daylight* (rayon de proximité), *Metal Gear Solid* (brouillage du radar), *Splinter Cell* (jauges de lumière et de bruit), *GTA 5* et *GTA 6* (la police apprend par un chemin), *Hunt: Showdown*, *Ready or Not*, *L.A. Noire* (déjà cités). Liens vérifiés : `11` §9.

**Deuxième série de 10 jeux (19/12 soir, clés, serrures et usages des objets)** : *Escape from Tarkov* (clés à usages), *Hitman* (déguisement = clé), *Deus Ex : Human Revolution* (plusieurs entrées, codes dans le décor), *Payday 2* (porteur de clé, deux clés, minuterie), *Rust* (cartes à passages, serrure changée), *Resident Evil 2* (objets-clés, places limitées), *Fallout : New Vegas* (clé ou crochet ou terminal), *Prey* (recycleur, matières), *GTA Online Cayo Perico* (équipement qui change l'entrée), *Dishonored 2* (codes au hasard) : tableau et sources dans `09` §2 et §16.

## 5. Carte des documents

| Fichier | Contenu |
|---|---|
| `00-LISEZMOI.md` | Ce document : décisions, principe, jeux, état, questions |
| `01-BUT-ET-CARRIERE.md` | **Le but** : pourquoi on vole, les 3 jauges, rangs, notoriété, plan du coup, patrimoine, signature ; le but du policier |
| `02-POLICE-SENS-ET-METIER.md` | Les **6 sens** du policier, le métier réel (procédure, scène, enquête, grades, ordres de mission), police IA |
| `03-OBJETS.md` | **Catalogue complet** des objets (armes, mods, soins, outils, tenues, valeurs, objets de police…) |
| `04-PERSONNAGES.md` | Joueur (parcours, gestes, rôles d'équipe), contacts du salon, forces IA, civils, PNJ de métier |
| `05-PANNEAUX-AMELIORATION.md` | **Tous les panneaux du salon** : planque, commissariat, atelier d'armes, protection, garage, contacts, carrière |
| `06-COMPETENCES.md` | **64 compétences** (4 branches par carrière), règles, points, maîtrises, légende |
| `07-MANQUE-ET-TACHES.md` | Ce qui manque, **tâches pour Claude Code** (T12 à T93), tables `Data/` à créer, assets à demander, questions |
| `08-CONTRADICTIONS-RECONSTRUITES.md` | Les **15 contradictions** trouvées, **reconstruites** (règle de départage, décision, raison, 3 questions, `Data/`) |
| `09-ACCES-CLES-SERRURES.md` | **Clé, Voie, Trace** : serrures à 4 voies au moins, clés uniques avec une vie, Trousseau, codes à déduire, courant, journal d'accès, Mandat |
| `10-USAGES-DES-OBJETS.md` | **Les 7 vies d'un objet** : usage, détournement, valeur, matière (Établi, 14 recettes), échange, trace, accès ; **tous les objets de `03`** |
| `11-DETECTION-RADARS-ET-RADIOS.md` | **Comment les voleurs sont repérés** ; **arme sortie = menace locale** ; détecteurs de la police ; échelle de détection du voleur (radar, radio, ondes) |
| `12-LA-SIGNATURE.md` | **Le système innovant** : 5 canaux (bruit, vue, mouvement, chaleur, ondes), une table « action × canal », spectre personnel, recoupement, masques de météo, pouls du lieu |
| `13-FABRIQUER-EQUIPER-ET-PLUS-DE-PLAISIR.md` | **Armes équipées**, **objets construits**, 30 questions, Récit du coup, événements de ville, commandes du Receleur |
| `14-SORTIR-A-TOUT-MOMENT.md` | **Sortir à tout moment** : Fourgon du passeur (route vivante), Navette (3 quais), Trappe (secrète) ; l'appel est une émission |
| `15-ECRAN-PROPRE.md` | **L'écran propre** : l'information est dans le monde ou dans la main (poignet, téléphone, carte papier) ; couverture d'écran mesurée |
| `16-VERDICT-ET-ORDRE-DE-CONSTRUCTION.md` | **Autocritique** (10 défauts corrigés), **validation**, **révélation par le niveau**, **ordre en 3 couches** avec « portes », Q20 à Q22 décidées |
| `22-20-MECANIQUES.md` | **30/12 : les 20 mécaniques décidées par Ahrmad** (tâches T111 à T130, ordre en 4 vagues, prompt pour Claude Code). Les détails et les chiffres sont des hypothèses |

## 6. État du jeu au 19/12 (lu dans le dépôt, branche `agent/claude/TM3-ville-neuve`, commit `92ccf7f`)

| Domaine | Fait ✅ | Écrit, pas construit 🟡 | Manque ⛔ |
|---|---|---|---|
| Boucle de partie | départs d'extraction, bilan, profil serveur, mise en place 20 s, rejouer | extraction « à tout moment » : **système proposé** (`14`) | critères de victoire **sens du voleur** (`01`) |
| Joueur à pied | nouveau joueur FPS, 5 armes en main, personnage 3D au lobby | note sur 20 d'Ahrmad | — |
| Lobby / salon | camp, équipe de 1 à 4, équipement, réserve, marché, garage, carrière | 12 écrans de la maquette (la plupart) | **panneaux d'amélioration** (`05`) |
| Police | police IA, SWAT, militaires, piste à l'écran, indices (douilles, carnet) | grades, armoire, lecteur de plaques, balise, caméra portable | **6 sens**, chien, procédure, bavure, ordres de mission (`02`) |
| Objets | 13 armes, 4 gilets, 4 munitions, soins, 5 outils, 20 voitures (boutique) ; grenades frag, fumée, choc | ~100 objets de `Objets-du-jeu.md` | mods d'armes, non-létal, tenues de métier, signes de richesse, objets de police (`03`) |
| Personnages | création (tenue, peau, cheveux, barbe), 17 civils, forces IA, tenues police/SWAT/armée | — | parcours, rôles, contacts du salon, civils manquants (`04`) |
| Progression | niveaux 1 à 30 (`Progression.csv`), XP par acte, réputation après 30 | anciennes propositions (**48 compétences**, niveaux 1 à 100), **remplacées** par `08` R1 à R3 | **compétences en jeu** (aucun `Competences.csv`), branches **RÉSEAU** et **FLAIR** (`06`), **Savoir-faire** (`08` R2) |
| Détection | signalements (`Signalements.csv`, 17 lignes), paliers de chaleur, point chaud, caméras, témoins, tir ; **statut « recherché »** quand l'arme est sortie (`GAME_DESIGN.md` §8) | **radar du voleur** (idée du 15/11, `TASKS/PRODUCTION-AAA`), scanner radio, brouilleur | détecteurs de la police, échelle de détection du voleur, **Signature**, masques de météo (`11`, `12`) |
| Accès et serrures | dispositifs (`Dispositifs.csv` : contourner, couper), badge, manifeste, pied-de-biche, crochets | — | **clés uniques, Trousseau, codes, journal d'accès, courant, Mandat** (`09`) |

## 7. À demander à Ahrmad (aucun mur ajouté sans son accord)

**A. Contradictions : reconstruites le 19/12 soir (`08`)**. Règle de départage : (1) la décision datée d'Ahrmad la plus récente, (2) sinon la valeur de `Data/`, (3) sinon la plus logique. **15 cas**, aucune décision d'Ahrmad modifiée :
1. **Niveau max** : 30 + **Légende** (`08` R1). 2. **Compétences** : **64** + **Savoir-faire** à l'usage (R2). 3. **Points par niveau** : 1 → **3** (R3, **validé le 19/12**). 4. **Victoire** : **trois victoires emboîtées** (R4). 5. **Menottes** : durée **selon l'état de la cible** (R5). 6. **Voiture de départ** : **la tienne, avec ta clé** (R6). 7. **Vies** : voleur 0, policier 2 (R7). 8. **SWAT et armée** : 40:00 et 44:00 (R8). 9. **Militaires** : voleurs seuls (R9). 10. **Police** : **min (7 ; voleurs + 2)** (R10, **validé le 19/12**). 11. **Lieux** : 13 grands lieux (R11). 12. **Débutant** : niveau ≤ 3 (R12). 13. **Police** : niveau 12, **ou 5 par l'Académie** (R13, **validé le 19/12**). 14. **Ménage** des documents (R14). 15. **Zone du point chaud** : dès le palier 1 (le CSV gagne, R15).

**A bis. Les 10 points validés par Ahrmad le 19/12 (21:44)** : 1. **3 points de compétence par niveau** · 2. **égalité de fin de partie = police** · 3. **police engagée = min (7 ; voleurs + 2)** · 4. **police au niveau 12, ou 5 par l'Académie** · 5. **annonces radio** à 20:00 et 30:00 (information seulement, pas de vagues SWAT) · 6. **badge et manifeste dans le Trousseau** · 7. **Mandat** avec bavure légère (jamais un blocage) · 8. **clé balisée** (appât de la police) · 9. **objet chaud** (×0,8 tout de suite, ×1,0 après une partie au casier de refroidissement) · 10. **« arme sortie = menace »**, **modifiée** : **la position n'est pas dévoilée tant qu'il n'a pas tiré** (`11` §2) ; **Établi du policier** (atelier du parc) aussi validé.

**A quater. Le 20/12 : tout est validé par délégation** (`16`) : la sortie à tout moment (`14` : Fourgon, Navette, Trappe), l'écran propre (`15`), l'ordre en trois couches, la révélation par le niveau, **Q20** (mutateurs : oui, partie spéciale au choix, couche 3), **Q21** (balancer : oui, comme une conséquence inscrite au profil, couche 3), **Q22** (radar écrit dans `GAME_DESIGN.md`, T63). Les questions des §7 A et C prennent **mon défaut** (`07` §7).

**B. Décisions déjà prises par Ahrmad qui interdisent quelque chose** (gardées telles quelles ; dis-moi lesquelles lever) :
la police ne vole pas de voiture · deux armes au plus, couteau compris · pas de tir en voiture · aucune circulation de bus ni camion, voitures civiles non volables · pas de dépôt direct du butin · rien ne s'achète en partie · aucun sang · aucune voix humaine ni musique de fond · protection du débutant (niveau 3 et moins) · banque dès le niveau 20 · militaires invincibles qui ne tirent pas · tous les véhicules ont les mêmes points de vie · conduite gelée.

**C. Idées où un coût pourrait ne pas suffire** (je propose un coût ; dis-moi si tu veux un mur) :
la dette du Parrain avec intérêts (`01` §2) · le chien policier (`02` §2.6) · les journalistes qui font monter la notoriété (`04` §4.2) · la tenue de police volée (`03` §M). La liste complète des questions est dans `07` §7.

## 8. Ordre de construction (résumé, détail dans `07`)

1. **Données** : toutes les tables `Data/*.csv` (une ligne = un objet, un sens, une compétence).
2. **Serveur** : règles décidées par le serveur (jamais le client), essais réseau 100 ms / 1 % à chaque changement police, arrestation, tir, voiture.
3. **Panneaux du salon** (`05`) et **compétences branchées** (`06`).
4. **Sens du policier** (`02`) et **but du voleur** (`01`).
5. **Accès** (`09`) : serrures, voies, clés, Trousseau, codes, journal, courant, Mandat (tâches T47 à T57, `07`).
6. **Objets** par vagues (`03`) **avec leurs usages** (`10`), **personnages** (`04`).
7. **Assets** : liste unique (`07` §6), 3 choix notés sur 20 par asset.
8. **Détection et Signature** (`11`, `12`) puis **fabrication, armes équipées, plaisir** (`13`) : tâches **T58 à T78** (`07` §3, vague G). Les **données** de la Signature (T65) viennent **avant** les détecteurs (T61, T62).
9. **Sortir à tout moment** (`14`) et **écran propre** (`15`) : tâches **T79 à T93** (`07` §3, vague H).

**Ordre décidé le 20/12 (`16` §4)** : **couche 1 « le noyau »** → **porte 1** (une partie de 45 min jouée et notée sur 20 par Ahrmad) → **couche 2 « le relief »** → porte 2 → **couche 3 « l'éclat »**. Le message de départ de Claude Code : `TASKS/DEMARRAGE-GDD.md`.
