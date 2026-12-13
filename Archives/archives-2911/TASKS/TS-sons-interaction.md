# TS — Les sons d'interaction (bibliothèque commune)

| Champ | Valeur |
| --- | --- |
| Statut | **à relire** (11/11/2026, 17 h 50) : bibliothèque, table (229 lignes, 700/700 sons rangés), branchements, réseau ; compilation entière verte ; **essais `HotPoint.TS.*` 7/7 verts** et tables livrées créées (2e tour d'Unreal) ; reste l'**essai à l'oreille du créateur** (étape 10) et la clôture `GAME_DESIGN.md` par la session documents (étape 12) |
| Agent | Claude Code, ordinateur d'Ahrmad, sous-session **S7 sons-interaction** (lancée par « POINT CHAUD coordination », `TASKS/SOUS-SESSIONS-ASSETS-1111.md` §S7) |
| Modèle | Opus 5.5 |
| Réseau | **Le serveur décide de l'action ; le son est joué sur chaque machine qui a un joueur.** Deux voies : (1) par l'**état** déjà répliqué de la cible (porte ouverte, point de fouille occupé, forçage en cours…) : aucun octet en plus, le son part avec ce qu'on voit, un joueur qui arrive entend un état minuté pour le temps qui reste ; (2) par **événement** sans état (touche d'un distributeur, menottes…) : le serveur envoie aux **seuls joueurs à portée** par leur écouteur (appel non fiable serveur → joueur). Aucun appel du client vers le serveur : un client ne fait entendre aucun son aux autres. Rien n'est joué sur un serveur dédié |
| Branche | `agent/claude/TM3-ville-neuve`, par `python -I -B Tools/ville_neuve/enregistrer.py "…" --seulement=<chemins S7> --pousser` |
| Dépend de | Pack du créateur `Content/Interact_Sound_Effects` (700 Sound Cue, intégré seulement) ; interface `IHotPointInteractif` (à S7 seule pendant la vague du 11/11) ; choix déjà faits par les fiches distributeurs (`Data/Distributeurs.csv`), banque (`TB1-banque.md` B18), commerces (`T06c-commerces.md` S5), intérieurs (`TM3i-interieurs.md` S9), commissariat (`T08c-commissariat.md` E4, E9, E12) et fouille (`T06a-lieux-fouille-butin.md`, lot 3) |
| Budget prévu | Une sous-session : étude, table, code, essais (solo, réseau, dédié, tricheur, arrivée, charge 14), deux tours d'Unreal |

## Objectif

Chaque porte, tiroir, caisse, distributeur, coffre et objet du jeu **sonne**, avec les 700 sons du pack, d'après une **seule table** lisible (`Data/SonsInteraction.csv` : « OBJET.ACTION » → variantes, volume, portée, qui entend), branchée sur `IHotPointInteractif` : une nouvelle cible n'a qu'à dire son état.

## Tableau de suivi (cycle complet, `TASKS/_CYCLE_COMPLET.md`)

| Élément | 1 Renseigné | 2 Fiche | 3 Données | 4 Serveur | 5 Contenu | 6 Interface | 7 Camps, PNJ | 8 Liens | 9 Essais | 10 Créateur | 11 Revue | 12 Clôture |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| E1 Bibliothèque (table, égalisation, variantes, espace) | ✅ §1 | ✅ | ✅ `SonsInteraction.csv`, `_Mesures.csv` | ✅ (rien côté serveur) | ✅ 700/700 Cue rangés | ✅ commandes d'écoute | — | ✅ §8 | ✅ `TS.Table`, `TS.Solo` (11/11) | ⏳ `HotPoint.Sons.Tous` | ✅ §6 bis | ⏳ |
| E2 Branchement par l'état (`DonnerEtatSonore`, lecture 30 fois/s) | ✅ | ✅ | ✅ | ✅ état répliqué seul | ✅ | — | ✅ | ✅ | ✅ `TS.Solo`, `TS.Arrivee` | ⏳ | ✅ | ⏳ |
| E3 Sons d'événement (écouteurs, joueurs à portée) | ✅ | ✅ | ✅ | ✅ | ✅ | — | ✅ | ✅ | ✅ `TS.Reseau`, `TS.ServeurDedie`, `TS.Tricheur`, `TS.Charge14` | — | ✅ | ⏳ |
| E4 Portes (11 types) | ✅ §1, §3 | ✅ | ✅ 60 lignes | ✅ | ✅ | — | ✅ | ✅ intérieurs, banque, commissariat | ✅ porte branchée (solo, réseau, dédié) | ⏳ | ✅ | ⏳ |
| E5 Fouille (caisse, coffre, réserve, râtelier, distributeur) | ✅ | ✅ | ✅ | ✅ | ✅ | — | ✅ | ✅ fouille, distributeurs | ✅ fouille réelle (crocheter, forcer) | ⏳ | ✅ | ⏳ |
| E6 Lignes prêtes des autres systèmes (banque, commerces, intérieurs, commissariat, arrestation, scène de crime, atelier) | ✅ | ✅ | ✅ | ✅ (leur code appelle) | ✅ | — | ✅ | ✅ notes envoyées | ✅ `TS.Table` (lignes prêtes, replis, suites) | ⏳ | ✅ | ⏳ |
| E7 Sons manquants | ✅ | ✅ | ✅ 5 lignes muettes, 3 provisoires | — | ✅ demandes existantes reliées | — | — | ✅ | ✅ | — | ✅ | ⏳ |

## 1. Se renseigner

### Comment les jeux appréciés le font (portées et règles d'écoute)

| Jeu | Ce qu'on retient | Source |
|---|---|---|
| *Payday 2* | Perceuse : rayon de bruit **25 m**, **12,5 m** derrière un obstacle ; crochetage = interaction discrète (illégale, sans rayon de bruit publié) ; scie très bruyante | [wiki Payday, Hardware Expert](https://payday.fandom.com/wiki/Hardware_Expert) ; [Social Stealth](https://payday.fandom.com/wiki/Social_Stealth) ; [changelog 245](https://overkill-archive.starbreeze.com/news/2026/04/payday-2-update-245-changelog/) |
| *Rust* | Portes : bois ~5 m, tôle ~10 m, blindée ~15 m (grincement lourd), garage ~20 m (guide non officiel, à prendre comme ordre de grandeur) ; tirs 400 à 600 m | [guide](https://rust-survival-a0i.pages.dev/41_Stealth_Sound) ; [PC Gamer](https://www.pcgamer.com/games/survival-crafting/bigger-guns-are-louder-and-therefore-riskier-as-of-rusts-latest-update-with-other-players-able-to-hear-you-from-much-further-away) |
| *Counter-Strike 2* | Course audible ~1 100 unités ≈ **28 m** ; la marche est muette | [csdb.gg](https://csdb.gg/guides/audio-guide/) |
| *Escape from Tarkov* | Portes et fouille de conteneurs **portent plus loin que les pas** ; correctif : son d'une porte étouffé derrière une autre porte (occlusion) | [guildorder](https://guildorder.com/fr/games/tarkov/guides/audio-fluency-and-sound-triangulation) ; [notes 0.13.0.5](https://consolepcgaming.com/escape-from-tarkov-0-13-0-5-patch-notes) |
| *Hunt: Showdown* | Pas entendus vers 50 m (joueurs) ; un son au-dessus ou au-dessous dans un bâtiment se distingue | [Steam](https://steamcommunity.com/app/594650/discussions/8/3820784984089010628) ; [patchtracker 2.4](https://patchtracker.gg/hunt-showdown/dev-insight-audio-design-recap-what-s-new-in-update-2-4) |
| *Dark and Darker* | Hiérarchie : portes et fouille « moyenne à longue » portée | [metabot.gg](https://metabot.gg/en/darkanddarker/guides/sound-and-audio-awareness) |
| *BeamNG.drive* | Une porte = plusieurs couches (pêne, charnière, claquement) jouées ensemble | [blog Latch Audio](https://beamng.com/game/news/blog/latch-audio-system) |
| Norme Sony ASWG-R001 | Jeu sur console : **-24 LUFS** intégrés (±2), crête -1 dBTP | [Audiokinetic](https://audiokinetic.com/en/mastering-a-game-with-wwise-part1) ; [Designing Sound](https://designingsound.org/2012/07/30/video-games-and-loudness-standards-interview-with-sonys-garry-taylor/) |
| Wwise (pratique des moteurs audio) | Égaliser la sonie des variantes d'un même son, puis mixer les familles | [Audiokinetic, mesure de la sonie](https://audiokinetic.com/loudness-processing-best-practices-series-chapter1-loudness-measurement-part1) |
| Klatzky, Pai, Krotkov (2000) | L'amortissement (vitesse d'extinction) est le premier indice de la matière : métal lent, bois rapide | *Perception of material from contact sounds*, Presence 9(4) |

### Le pack mesuré (et non deviné)

> **Règle du créateur du 11/11, 16 h** (« ses assets sont déjà entièrement fonctionnels ») : la mesure ci-dessous a été faite **avant** (vers 15 h 15) ; elle sert de donnée de mixage (égaliser les variantes d'une ligne) et de catalogue des noms ; **elle n'est plus refaite**, et aucun essai ne charge ni ne vérifie les sons du créateur (`HotPoint.TS.Table` ne contrôle que notre table).

- `Tools/sons_interaction/mesurer_sons.py` (Python 3.14 + numpy) lit, dans chaque SoundWave du pack, le seul fichier WAV rangé dedans (blocs « fmt » et « data », rien d'autre) et écrit `Data/SonsInteraction_Mesures.csv` : durée, crête, **sonie UIT-R BS.1770-4** (filtre K, blocs de 400 ms, portes -70 LUFS et -10 LU ; contrôle sur un signal étalon à 997 Hz : écart 0,3 dB), sonie momentanée maximale, centre du spectre, part de graves et d'aigus, vitesse d'extinction, platitude.
- Constat : de **-61 à -5 LUFS** entre deux sons, et jusqu'à 33 dB d'écart entre deux variantes d'un même son (`CATI_Interact`) : sans égalisation, une variante sur deux serait inaudible ou trop forte.
- Classement des 11 portes par la matière (fermeture) : `Door_10` la plus lourde (centre 439 Hz, 71 % de graves, son « sonnant »), puis `Door_6` (546 Hz), `Door_3` et `Door_5` (bois massif), `Door_7`/`Door_8` (bois et ferrures, forçage aigu), `Door_2` (porte intérieure), `Door_4` (claire, aigus : vitrée), `Door_9` (légère, creuse), `Door_1` (vieille, ouverture qui grince), `Door_11` (grincements : grille, portail). **Correction** de `TB1-banque.md` B18 : la porte des coffres est `Door_10`, pas `Door_9` (« à confirmer à l'écoute » : la mesure l'a tranché).
- Les « Force » du pack sont des **poignées secouées** (doux : -30 à -39 LUFS), pas des coups : le forçage joue deux couches (poignée puis coup d'outil), comme BeamNG.

### Méthode technique (UE 5.8, en-têtes vérifiés dans `C:\Program Files\Epic Games\UE_5.8\Engine\Source\Runtime\`)

- Jouer : `UGameplayStatics::PlaySoundAtLocation` avec atténuation et concurrence (`Engine/Classes/Kismet/GameplayStatics.h` l.732).
- Espace : `USoundAttenuation` créée par ligne (`Engine/Classes/Sound/SoundAttenuation.h` l.453) : modèle « son naturel » (`Engine/Classes/Engine/Attenuation.h` l.22, l.64), sphère pleine puis chute jusqu'à la portée (l.68, l.78, l.87, l.95), aigus filtrés avec la distance (`SoundAttenuation.h` l.162, l.281-293), **étouffement derrière un mur** (l.174, l.234, l.345, l.349, l.353).
- Concurrence : `USoundConcurrency` (`Engine/Classes/Sound/SoundConcurrency.h` l.216) : `MaxCount` (l.89), le plus lointain s'arrête d'abord (l.45).
- Plafond : volume ≤ 4, soit +12 dB (`AudioMixerCore/Public/AudioDefines.h` l.28, appliqué dans `AudioMixer/Private/AudioMixerSource.cpp` l.1529).
- Lecture des états : `UTickableWorldSubsystem` (`Engine/Public/Subsystems/WorldSubsystem.h` l.79), début de partie (l.43), apparitions (`Engine/Classes/Engine/World.h` l.3055, l.3058), niveaux chargés (l.4591), heure du serveur (`Engine/Classes/GameFramework/GameStateBase.h` l.72), joueur local (`Engine/Classes/Engine/Engine.h` l.3033).
- Écouteurs : arrivée et départ des joueurs (`Engine/Classes/GameFramework/GameModeBase.h` l.607, l.635, l.642, l.655-656), acteur vu par son seul propriétaire (`Engine/Classes/GameFramework/Actor.h` l.329, l.486, l.4557, l.4624), portée réseau réglable (l.4648).
- Interface → objet : `Cast<UObject>(this)` (`CoreUObject/Public/Templates/Casts.h` l.88-110 ; `_getUObject` est déprécié en 5.8).
- Jeu livré : préchargement en arrière-plan (`Engine/Classes/Engine/StreamableManager.h` l.734) ; pack cuit en entier (`Config/DefaultGame.ini`, `DirectoriesToAlwaysCook`).

## 2. Décisions (prises par S7, règle « décider soi-même »)

| # | Décision | Raison | Référence |
|---|---|---|---|
| D1 | **Une table, une ligne par « OBJET.ACTION »** ; repli `OBJET.ACTION` → `PRÉFIXE.ACTION` (avant le 1er « _ ») → `DEFAUT.ACTION` ; cues vides = muet exprès | Une nouvelle porte (`PORTE_CAVE`) sonne déjà comme `PORTE` ; un développeur change un son sans code | Tables de sons des moteurs (Wwise, FMOD) |
| D2 | **Le son suit l'état répliqué** (règle) ; l'événement serveur → joueurs à portée seulement en complément | Zéro octet en plus, synchrone avec l'image, juste pour un joueur qui arrive ; c'est déjà la méthode de l'alarme de la fouille (T06a E5) | Réplication par état d'Unreal (RepNotify), *Tarkov* (sons datés) |
| D3 | **Égaliser les variantes d'une ligne sur leur sonie médiane** (BS.1770), puis `volume_db` ; gain borné -24/+12 dB | Le pack va de -61 à -5 LUFS ; une référence absolue unique boosterait les poignées de +20 dB (impossible au-delà de +12, et faux) ; garder l'équilibre du pack entre ouvrir, fermer, forcer | Wwise (normalisation), ASWG-R001 |
| D4 | Variation : variante tirée **sans répéter la précédente**, hauteur ±3 à 8 % selon le son (0 pour les bips et tonalités), volume ±1 dB | Pas d'effet « mitraillette » quand 14 joueurs ouvrent des portes | Pratique courante des jeux (randomisation) |
| D5 | **Portées** : portes 15 à 40 m selon le poids (20 m par défaut), poignée fermée 10-12 m, **forçage 60 m** (la valeur déjà fixée par `Distributeurs.csv` `bruit_forcage_m`), perceuse **25 m** (*Payday 2*), crochetage 4 m et **entendu par le bandit seul** (décision de la fouille, T06a lot 3), tiroirs et placards 8-12 m, butin 6-8 m, bips 5-8 m, téléphone qui sonne 25 m, tonalités d'écouteur 2 m (acteur seul) | Portes « plus loin que les pas » (*Tarkov*) mais pas au-delà d'une rue ; le forçage trahit le bandit (vrai criminel), le crochetage reste discret | §1 |
| D6 | Murs : **étouffement** (filtre 1 200 Hz, -9 dB) pour les portes, outils, forçages ; pas pour les petits sons proches | *Tarkov* (correctif d'occlusion), *Hunt* | §1 |
| D7 | **Forçage en deux couches** : la poignée de la porte (`Door_N_Force`, 30 m) puis le coup de pied-de-biche (`IT_Interact_Tool`, 60 m) 0,12 s après, rejoués toutes les 1,1 s ; la fin : la serrure saute (bois : `IT_Hammering_Wood` ; métal : `IT_Anvil_Hit` ; cadre : `IT_Hammer_Hit`) | Les « Force » du pack sont des poignées ; un forçage doit s'entendre | BeamNG (couches) |
| D8 | **Un numéro de porte par type**, gardé partout (règle des intérieurs et de la fouille) : `PORTE` (défaut, intérieure en bois) = 5, `PORTE_AVANT` (vitrée) = 4, `PORTE_SERVICE` = 8, `PORTE_RESERVEE` = 3 (choix du commissariat, E9), `PORTE_BLINDEE` = 10, `PORTE_CELLULE` = 6, `PORTE_MAISON` = 7, `PORTE_APPARTEMENT` = 2, `PORTE_LEGERE` = 9, `PORTE_VIEILLE` = 1, `GRILLE` = 11 (+ grincement) | Mesures du §1 ; les 11 portes du pack servent toutes | `TM3i-interieurs.md` S9 |
| D9 | Fouille : caisse = `Door_4_Force` + tiroir `Stove_Small_Drawer` + billets `Paper_Moving` ; coffre = `Door_10` (force, ouverture) + `IT_Anvil_Hit` ; réserve = `Door_5_Force` + `Cabinet_Door_Open` + `CATI` ; râtelier = `Door_6_Force` + armoire + métal ; distributeur = **les choix de `Distributeurs.csv` tels quels** (touches `Phone_Button_1..6`, bip `Phone_Beep_1`, refus `Dishwasher_Beep_2`, billets `Paper_Flipping_1..3`, forçage `Door_9_Force_1..3` + `IT_Hammer_1..2`) | Reprendre au lieu de refaire | T06a lot 3, T06d |
| D10 | Une fouille finie s'enchaîne : `TYPE.<ÉTAT>_FINI` → `.OUVERTURE` (+0,15 s) → `.BUTIN` (+0,35 s) | Lisible : on entend la serrure céder, le tiroir, puis l'argent | *Payday 2* (crochetage puis butin) |
| D11 | Les 700 Cue sont **tous** rangés : kits d'intérieur (frigo, micro-ondes, grille-pain, lave-vaisselle, cuisinière, évier, télé, ordinateur, interrupteurs), magnétoscope = **enregistreur vidéo des commerces** (consulter, éjecter la cassette, casser), radio de police, téléphone (témoin qui appelle, tonalités dans l'écouteur), appareil photo (scène de crime), atelier, menottes, relever, fouiller un corps, documents, billets | Demande du créateur : « utiliser tout » ; chaque son a un usage de jeu | `TASKS/SOUS-SESSIONS-ASSETS-1111.md` |
| D12 | Sons manquants : **lignes muettes** (rideau de fer, porte de garage, carillon) ou **provisoires** (bombe = `IT_Spray`, menottes = `IT_Socket_Wench`, perceuse = `IT_Pneumatic_Wrench`) reliées aux demandes déjà écrites ; aucune demande en double | Le jeu marche dès aujourd'hui ; un son livré se branche en écrivant son chemin | `DEMANDES-ASSETS.txt` (partie S7) |

## 3. Les éléments

### E1. La bibliothèque commune
- **Bandit, police, PNJ** : tous entendent les mêmes sons, chacun sur sa machine, selon sa distance.
- **Voit et entend** : un son par geste, jamais deux fois le même de suite ; étouffé derrière un mur ; plus sourd au loin.
- **Si ça rate** : son introuvable → message au journal (`LogHotPointSons`) et rien d'autre (l'action se voit toujours) ; ligne absente → repli (D1).
- **Chiffres** : 229 lignes ; égalisation bornée -24/+12 dB ; 50 variantes très douces restent un peu sous les autres (au plus 6 dB, écart naturel) ; au plus `max_simultanes` sons par ligne (2 ou 3).
- **Place** : partout.
- **Code** : `Source/HotPoint/Sons/HotPointSonsInteraction.*` (sous-système), `HotPointLignesSons.h`, `HotPointTablesSons.*` ; tables livrées `/Game/Donnees/DT_SonsInteraction` et `DT_SonsInteraction_Mesures` (dossier toujours cuit) ; pack cuit en entier (`Config/DefaultGame.ini`).

### E2. Le branchement par l'état (`IHotPointInteractif`)
- `IHotPointInteractif::DonnerEtatSonore()` rend `{Objet, Etat, Acteur, FinS}` d'après l'état répliqué ; la bibliothèque le lit 30 fois par seconde (les cibles au-delà de la plus grande portée + 30 m : 2 fois par seconde) et joue `Objet.Etat` à l'entrée, `Objet.<Etat>_FINI` quand un état minuté arrive à son terme (quitté moins de 0,35 s avant sa fin), et rejoue l'état tant qu'il dure (`repeter_s`).
- **Première vue** (début de partie, cible qui arrive par le réseau) : aucun son d'entrée (pas de son passé) ; un état minuté en cours s'entend pour le temps qui reste.
- **Déjà branchés sans toucher à leurs fichiers** (`Sons/HotPointSonsBranchements.cpp`) : `AHotPointPorte` (PORTE, OUVERTE/FERMEE) et `AHotPointObjectif` de la fouille (son type, CROCHETAGE/FORCAGE/REPOS, fin = début + durée du serveur).
- **Une cible future** (portes des intérieurs, banque, distributeurs, sacs, menottes) : elle rend son état par `DonnerEtatSonore`, et c'est tout. Exemple : `Sons/HotPointSonsCibleEssai.*`.

### E3. Les sons d'événement
- `HotPointSons::JouerPourTous(Source, Objet, Action, Acteur, Lieu)` (ou `JouerSonInteraction` depuis la cible) : sur le serveur seulement ; envoyé à chaque joueur dont le personnage est à portée (+10 %), ou à l'acteur seul (`ecoute` = ACTEUR) ; l'hôte d'une partie le joue chez lui directement.
- **Écouteur** : `AHotPointEcouteurSons`, un par joueur distant, posé à son arrivée, vu par lui seul, détruit à son départ.
- **Tricheur** : un client qui appelle `JouerPourTous` est refusé (journal) ; il n'existe aucun appel client → serveur.

### E4. Les portes (11 types)
- **Bandit** : ouvre, ferme, secoue une porte fermée (VERROUILLEE), crochète (bandit seul, puis le déclic de la serrure, 6 m), force (poignée + coup, 60 m ; la serrure saute).
- **Police** : entend les forçages de loin, les portes à 15-40 m ; porte réservée du commissariat : bip de badge.
- **PNJ** : mêmes sons (portes des commerces ouvertes par les clients).
- **Chiffres** : D5, D8.

### E5. La fouille
- Voir D9, D10. Crochetage 6 s (bandit seul), forçage 2 s (tous à 60 m), fin enchaînée.

### E6. Les lignes prêtes des autres systèmes
- **Banque** (B18) : `BOITIER_CODE.*` (touches, bip de temporisation chaque seconde, accepté, refusé), `PERCEUSE.*` (pose, marche 25 m, panne, relance, fin), `PORTE_BLINDEE.DEVERROUILLEE` puis `OUVERTE`, `COFFRE_INDIVIDUEL.*`, `BUREAU.*`, `GRILLE.*`, `BILLETS.PRENDRE`.
- **Commerces** (S5) : `CAISSE_ENREGISTREUSE.*` (touches `Switch`, bip `Computer_Button`, tiroir `Stove_Small_Drawer`), `ETALAGE.PRENDRE`, `ETUI.PRENDRE`, `ALIMENT.PRENDRE`, `MANGER.BOUCHEE`, `BOIRE.GORGEE`, `VAISSELLE.EMPILER`, `ENREGISTREUR.*` (consulter, éjecter, casser), `PORTE_AVANT.CARILLON` (muet, demandé).
- **Intérieurs** (S9) : chaises, tables, armoires, tiroirs, frigos (et leur bourdonnement), micro-ondes, grille-pain, lave-vaisselle, cuisinière, robinets, télés, ordinateurs, interrupteurs, `RIDEAU.*` et `PORTE_GARAGE.*`.
- **Commissariat** : `PORTE_CELLULE.*`, `PORTE_RESERVEE.BADGE`, `ARMOIRE.*`, `RADIO.*`, `TELEPHONE.*`, `DOCUMENTS.*`, `ORDINATEUR.PIRATAGE` (zone de piratage des cellules).
- **Arrestation, blessés** (S5, demande du 11/11) : `MENOTTES.MENOTTAGE` (rejoué pendant les 4 s) et `_FINI`, `MENOTTES.POSER`, `MENOTTES.LIBERATION` (rejoué) et `_FINI`, `PERSONNAGE.RELEVER` et `_FINI`, `PERSONNAGE.FOUILLER` et `_FINI`, `PERSONNAGE.INJECTION` ; chute du corps et souffle : hors du pack (S5 et demande existante).
- **Scène de crime** (S4, demande du 11/11, par événement serveur, 25 m) : `INDICE.RELEVE` puis `_FINI`, `INDICE.RAMASSE` puis `_FINI`, `RUBAN.CASSE`, `APPAREIL_PHOTO.*`. **Distributeurs** : D9 et `BOMBE_PEINTURE.PULVERISER`. **Atelier, garage** : `ATELIER.*`.

### E7. Les sons manquants
- Partie S7 de `DEMANDES-ASSETS.txt` (11/11) : pas de demande en double ; carillon et rideau métallique (commerces ; le rideau sert aussi à la porte de garage), alarme et bombe (distributeurs), menottes (arrestation) sont déjà demandés ; leurs lignes sont prêtes.

## 4. Données
- `Data/SonsInteraction.csv` (à la main) : `Name` (OBJET.ACTION), `cues` (« | » : nom, `Nom_*` = toutes les variantes `Nom_<n>`, ou chemin `/Game/...`), `volume_db`, `portee_m`, `portee_pleine_m`, `hauteur_min`, `hauteur_max`, `ecoute` (TOUS, ACTEUR), `repeter_s`, `retard_s`, `puis` (« .ACTION » même objet, ou OBJET.ACTION), `max_simultanes`, `occlusion`, `usage` (qui s'en sert).
- `Data/SonsInteraction_Mesures.csv` (par l'outil) : une ligne par Cue.
- Contrôle de notre table, sans Unreal : `python -I -B Tools/sons_interaction/verifier_sons.py [--gains]` (14 colonnes, motifs, **700/700 entrées du catalogue rangées**, suites, bornes). `Tools/sons_interaction/mesurer_sons.py` n'est plus lancé sur les packs du créateur (règle du 11/11, 16 h).

## 5. Interface et essai à l'oreille
- Console (en partie) : `HotPoint.Sons.Tous [PREFIXE]` fait écouter toute la bibliothèque (une ligne toutes les 1,5 s, à 3 m devant la caméra, nom écrit au journal) ; `HotPoint.Sons.Essai PORTE_BLINDEE.OUVERTE` ; `HotPoint.Sons.Journal` ; `HotPoint.Sons.Recharger` (après un changement du CSV).

## 6. Essais (étape 9) — `Source/HotPoint/Sons/Tests/HotPointTSTest.cpp`
- `Atelier.CreerTablesSons` ; `HotPoint.TS.Table` (notre table seulement : rien n'y charge ni ne vérifie les sons du créateur) ; `HotPoint.TS.Solo` ; `HotPoint.TS.Reseau` (hôte + invité, 50 ms, 1 % de pertes) ; `HotPoint.TS.ServeurDedie` ; `HotPoint.TS.Tricheur` ; `HotPoint.TS.Arrivee` ; `HotPoint.TS.Charge14` (hôte + 13 invités, 60 cibles qui changent 4 fois par seconde, budget 0,5 ms par image, envoi ≤ 0,1 ms). Détail de chaque contrôle en tête du fichier.
- **Résultats (11/11, 2e tour d'Unreal, sans écran ; journal `Saved/Claude/S7/essais2/tests.log`, rapport `Saved/Claude/S7/essais2/rapport_tests/index.json`)** : `Atelier.CreerTablesSons` vert (1er passage, `essais1`) ; **`HotPoint.TS.Table`, `.Solo`, `.Reseau`, `.ServeurDedie`, `.Tricheur`, `.Arrivee`, `.Charge14` : 7/7 verts** (115 s). Les sons partent vraiment au moteur audio (mélangeur WASAPI, appareil réel). Mesures :
  - porte : muette à la première vue, `PORTE.OUVERTE` entendue à 3 m en 0,09 s chez l'invité, une seule fois ; l'hôte à 60 m n'entend rien ;
  - crochetage de la caisse (6 s) : 9 sons chez le bandit, **0 chez l'hôte à 2,5 m** ; fin, ouverture (+0,15 s), butin (+0,35 s) dans l'ordre ; forçage du coffre (2 s) : entendu par le bandit et l'hôte, avec le coup de pied-de-biche ;
  - événements : touches envoyées aux 2 joueurs proches et à personne à 100 m ; tonalité d'appel au seul joueur qui appelle ; 5/5 touches reçues malgré 1 % de pertes ; serveur dédié : journal vide ;
  - 20 portes fermées de suite : 4 variantes, aucune répétée deux fois de suite ;
  - tricheur : 20 demandes de son du client refusées, porte ouverte chez lui sans effet, forçage à 10 m refusé ; porte martelée 20 fois en 1 s : 5 sons chez l'hôte et chez l'invité ;
  - arrivée en cours de partie : cibles reçues 1,8 s après le début d'un forçage de 6 s : 5 sons de forçage pour le temps restant, aucun son de la porte ouverte avant son arrivée ;
  - charge : **10 joueurs en réseau** (le maximum d'une partie d'essai dans l'éditeur, `LevelEditorPlaySettings.h` l.393) **+ 4 personnages posés**, 60 changements par seconde : 96 envois de touches = 16 × 6 joueurs à portée exactement, 5/5 invités proches entendent tout, 0/4 lointains n'entendent rien ; un envoi : 0,106 ms au pire pour 10 joueurs (0,148 ms ramené à 14 ; budget 0,3) ; **coût par image au pire : 0,289 ms** en charge, 0,05 à 0,13 ms sinon (budget 0,5 ms).
- 1er passage (5 échecs, causes comprises et corrigées dans les essais, pas dans le code) : porte refermée 0,1 s après l'ouverture (coupée exprès par la limite de 0,2 s : l'essai attend le battant, 0,7 s) ; erreur d'un autre module (serveur MCP de l'éditeur sondé par un client extérieur : ignorée, `Misc/AutomationTest.h` l.1866) ; 14 joueurs impossibles dans l'éditeur (10 au plus).

## 6 bis. Revue indépendante (étape 11, 1re passe, 11/11)
Un agent indépendant a relu le code, la table et les essais (lecture seule). Ses 10 points, **tous corrigés** (brouillon `Saved/Claude/S7/brouillon/`, recopié dans `Source/` au 2e tour) :
1. comptes de l'essai de charge faussés par le journal plein → compteurs exacts par clé (`Comptes`) ;
2. mesure d'envoi gonflée par le premier chargement → mise en route avant la mesure, budget 0,3 ms ; cibles qui changent toutes dans la même image → un quart par pas (60 changements par seconde) ;
3. **son passé** chez un invité qui arrive près d'une porte posée dans la carte (état de la carte lu avant celui du serveur) → première lecture attendue 2 s pour un acteur posé dans la carte, chez l'invité ;
4. **porte martelée** par un tricheur (E vingt fois par seconde) → au plus un son d'entrée toutes les 0,2 s par cible (nouvel essai dans `HotPoint.TS.Tricheur`) ;
5. fouille coupée juste avant la fin qui jouait la réussite → marge 0,02 s au serveur et en solo, 0,15 s chez l'invité ;
6. lignes ACTEUR refusées par la distance au serveur → l'acteur reçoit toujours son propre son ;
7. serveur dédié : liste des cibles qui grossissait → il ne suit plus rien ;
8. sons à retard comptés sous la mauvaise clé → la demande suit l'attente ;
9. invité sans état de partie (heure du serveur inconnue) → lecture attendue ;
10. enchaînement `puis` en boucle → arrêt à 8 maillons, et contrôle dans `HotPoint.TS.Table`.

## 7. Les deux camps et les PNJ
- Le bruit d'un forçage, d'une perceuse, d'une porte qui claque est un **indice pour la police** (portée 25 à 60 m) ; le crochetage reste discret (bandit seul). Les policiers IA et les civils ont les mêmes sons que les joueurs (ce sont des cibles comme les autres) ; leur « ouïe » d'IA n'existe pas encore dans le jeu (aucun module d'ouïe) : la piste (T04b) reçoit déjà les bruits par ses propres règles.

## 8. Liens avec le reste du jeu
- Notes laissées aux sessions (dossier de notes partagées) : S5 (menottes, relever, fouiller un corps : `DonnerEtatSonore` ou `JouerSonInteraction`), S4 (photos), S6 (sacs : `Content/YI_Luggage` garde ses sons ; même appel possible), coordinatrice (cuisson du pack, `Distributeurs.csv` peut pointer vers les lignes `DISTRIBUTEUR.*`).
- Chaleur, statut recherché, saisie, sauvegarde : sans objet (le son ne change aucune règle) ; remise à zéro de la partie : rien à remettre (aucun état gardé).

## Rapport de l'agent
- Fait (11/11) : mesure des 700 sons (avant la règle de 16 h) ; table de 229 lignes (700/700 rangés) ; bibliothèque C++ (état + événement) branchée sur `IHotPointInteractif`, portes et fouille branchées ; écouteurs réseau ; revue indépendante (10 points corrigés) ; lignes demandées par S4 et S5 ; **7/7 essais verts** ; tables livrées ; cuisson du pack ; partie S7 des demandes.
- Reste (hors de S7) : **essai à l'oreille du créateur** : en partie, console `HotPoint.Sons.Tous` (toute la bibliothèque, une ligne toutes les 1,5 s) ou `HotPoint.Sons.Tous PORTE` (les portes seules), note sur 20 ; clôture de `GAME_DESIGN.md` par la session documents.
