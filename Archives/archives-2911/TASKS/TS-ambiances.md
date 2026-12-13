# TS — Les ambiances de la ville (le son de L_VilleNeuve)

| Champ | Valeur |
| --- | --- |
| Statut | **à relire** (11/11/2026, 20 h) : étude, fiche, données, 117 sons (59 tirés des packs, 7 fabriqués, 51 bruitages pour les autres sessions) importés, code relu par un agent indépendant (16 points corrigés), **compilation entière verte, essais `HotPoint.TSA.*` 8/8 verts** (dont la vraie carte `L_VilleNeuve` : démarrage seul, 0,05 ms par mise à jour) ; reste l'**essai à l'oreille du créateur** (étape 10) |
| Agent | Claude Code, ordinateur d'Ahrmad, sous-session **S12 ambiances** (lancée par « POINT CHAUD coordination », `TASKS/SOUS-SESSIONS-ASSETS-1111.md` §S12) |
| Modèle | Opus 5.5 |
| Réseau | **Rien à décider pour le serveur** : l'heure et la météo sont déjà décidées par le serveur et répliquées par le ciel (`AHotPointCiel`) ; la position est celle de l'auditeur local. Chaque machine qui a un joueur calcule son ambiance ; **0 octet réseau**, aucun appel du client, rien n'est créé sur un serveur dédié. |
| Branche | `agent/claude/TM3-ville-neuve`, par `python -I -B Tools/ville_neuve/enregistrer.py "…" --seulement=<chemins S12> --pousser` |
| Dépend de | Packs du créateur `D:\Hot Point\Telechargements_itch\gregor_quendel_ambiances` et `shapeforms_sfx` (intégrés seulement) ; ciel `Source/HotPoint/VilleNeuve/HotPointCiel.*` (lu, pas modifié) ; plan de la carte `Data/VilleNeuve/` (lu) ; sons de chantier du pack `Content/Interact_Sound_Effects` (S7, lus) |
| Fichiers à S12 | `Source/HotPoint/Ambiance/` (et ses essais `Ambiance/Tests/`), `Data/Ambiances*.csv`, `Tools/ambiances/`, `Content/Sons/Ambiances/` (hors Git : seul son `.gitignore`), cette fiche |

## Objectif

La ville **s'entend** : chaque quartier a sa voix (centre, affaires, zone commerciale, port, plage, cité, résidentiel, collines, village, campagne), qui change avec **l'heure** (jour, soir, nuit) et **la météo** (pluie, orage, vent, brouillard) ; la mer, le port, le fleuve, le barrage, la voie rapide, les city-stades, les chantiers, le relais radio et les yachts s'entendent **là où ils sont** ; des sons isolés passent **au loin** ; **dedans**, la ville devient sourde et chaque lieu a son fond (bar, grande surface, entrepôt, logement) ; la **pluie tape sur le toit** ; les ruelles, les ponts et le tunnel ont **leur écho**, pour tous les sons du jeu ; **un coup de feu fait taire** les oiseaux et la foule ; **l'église sonne les heures**. Barre : 18/20 face à un jeu triple A (repères : *GTA V*, *Watch Dogs 2*, *Cyberpunk 2077*, *Red Dead Redemption 2*), sans jamais couvrir les pas, les tirs et les sirènes des joueurs (*Rainbow Six Siege*).

## Tableau de suivi (cycle complet, `TASKS/_CYCLE_COMPLET.md`)

| Élément | 1 Renseigné | 2 Fiche | 3 Données | 4 Serveur | 5 Contenu | 6 Interface | 7 Camps, PNJ | 8 Liens | 9 Essais | 10 Créateur | 11 Revue | 12 Clôture |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| E1 Fonds de quartier, jour et nuit | ✅ §1 | ✅ | ✅ `Ambiances.csv` (8 fonds) | ✅ ciel répliqué seul | ✅ 3 enregistrements de ville | ✅ console | ✅ §7 | ✅ ciel, carte | ✅ `TSA.Calcul`, `TSA.Solo` | ⏳ | ✅ relu (§11) | ⏳ |
| E2 Météo (pluie, chaussée mouillée, orage, vent, brouillard) | ✅ | ✅ | ✅ 7 couches | ✅ | ✅ | — | — | ✅ ciel | ✅ `TSA.Solo`, `TSA.Reseau` | ⏳ | ✅ relu (§11) | ⏳ |
| E3 Tonnerre après l'éclair vu | ✅ | ✅ | ✅ `tonnerre_distance_*` | ✅ | ✅ 3 coups | — | — | ✅ éclairs du ciel | ✅ `TSA.Calcul`, `TSA.Solo` | ⏳ | ✅ relu (§11) | ⏳ |
| E4 Sources de la carte (mer, port, fleuve, barrage, voie rapide, stades, relais, yachts) | ✅ | ✅ | ✅ 10 couches POINT | ✅ | ✅ | — | — | ✅ `Data/VilleNeuve` | ✅ `TSA.Donnees`, `TSA.Solo` | ⏳ | ✅ relu (§11) | ⏳ |
| E5 Sons au loin (scooter, perruches, fête, pétards, musicien, chantier, but au stade) | ✅ | ✅ | ✅ 7 couches | ✅ | ✅ | — | ✅ D1 | ✅ S7 (chantier) | ✅ `TSA.Donnees` | ⏳ | ✅ relu (§11) | ⏳ |
| E6 Intérieurs (fonds par usage, pluie sur le toit, ville sourde, ascenseur, télé du bar) | ✅ | ✅ | ✅ `Ambiances_Interieurs.csv`, 11 couches | ✅ | ✅ | — | ✅ | ✅ bâtiments, TM3i | ✅ `TSA.Calcul`, `TSA.Solo` | ⏳ | ✅ relu (§11) | ⏳ |
| E7 Écho (ruelle, rue, dessous de pont, tunnel, pièces) pour tous les sons | ✅ | ✅ | ✅ `Ambiances_Echo.csv` | ✅ | — | — | ✅ | ✅ S1, S7, S8 (envoi d'écho par défaut) | ✅ `TSA.Calcul`, `TSA.Solo` | ⏳ | ✅ relu (§11) | ⏳ |
| E8 Toits et hauteur (vent, rue assourdie) | ✅ | ✅ | ✅ | ✅ | ✅ | — | ✅ courses sur les toits | ✅ toits accessibles | ✅ `TSA.Calcul` | ⏳ | ✅ relu (§11) | ⏳ |
| E9 Silence après un bruit fort | ✅ | ✅ | ✅ `reaction_*` | ✅ (appel local) | — | — | ✅ | ✅ S8 prévenue (appel `SignalerBruitFort` à placer dans son code de tir) | ✅ `TSA.Solo` | ⏳ | ✅ relu (§11) | ⏳ |
| E10 L'église sonne les heures | ✅ | ✅ | ✅ | ✅ | ✅ fabriquée | ✅ l'heure à l'oreille | — | ✅ ciel | ✅ `TSA.Solo` | ⏳ | ✅ relu (§11) | ⏳ |
| E11 Mélange et coût (sonie, niveaux, priorités, voix, lissage, 14 joueurs) | ✅ | ✅ | ✅ `Ambiances_Sons.csv`, réglages | ✅ 0 octet | ✅ | ✅ `HotPoint.Ambiance.Volume` | — | ✅ | ✅ `TSA.Charge14`, `TSA.VilleNeuve`, `TSA.Reseau`, `TSA.ServeurDedie` | ⏳ | ✅ relu (§11) | ⏳ |
| E12 Sons fabriqués et demandes d'assets | ✅ | ✅ | ✅ | — | ✅ 7 sons | — | — | ✅ `DEMANDES-ASSETS.txt` | ✅ `TSA.Sons` | ⏳ | ✅ relu (§11) | ⏳ |
| E13 Bruitages de shapeforms (pour les autres sessions) et écartés | ✅ | ✅ | ✅ | — | ✅ 51 convertis | — | — | ✅ notes envoyées | ✅ `TSA.Sons` | — | ✅ relu (§11) | ⏳ |

## 1. Se renseigner

### Comment les jeux appréciés font leurs ambiances (recherche du 11/11, sources)

| Jeu | Ce qu'on retient | Source |
|---|---|---|
| *GTA V* | **Zones d'ambiance** (boîte, sphère, ligne) à deux volumes (activation, position) ; **règles** : son, `MinDist`/`MaxDist`, fenêtre d'heures en minutes, répétition `MinRepeatTime` + écart, hauteur d'apparition, instances au plus, conditions ; **émetteurs fixes** avec coupe-haut, coupe-bas, fuite d'un intérieur vers dehors, horaires ; **pièces d'intérieur** avec ton de pièce, type de pluie, audibilité de l'extérieur ; vent selon l'altitude (`WindElevationSounds`). 949 zones et 1 210 règles | [CodeWalker RelFile.cs](https://github.com/dexyfex/CodeWalker/blob/master/CodeWalker.Core/GameFiles/FileTypes/RelFile.cs) ; [GDC 2014](https://gta.com.ua/img/news/sound-of-gta5-gdc2014.pdf) |
| *Cyberpunk 2077* | Mêmes types de couches dans chaque quartier, d'autres sons et d'autres proportions ; queues de tir selon l'environnement (ruelle, **sous les ponts**, toits) ; réverb mêlée selon la géométrie | [A Sound Effect](https://www.asoundeffect.com/cyberpunk-2077-sound/) |
| *Prototype* (New York) | Fond selon la position (« 50 % parc, 50 % ville » en bordure) ; **sur un toit, fondu selon la hauteur et coupe-haut sur les sons du sol** ; rayons pour régler la réverb (tunnel) | [Game Developer 2009](https://gamedeveloper.com/audio/dynamic-game-audio-ambience-bringing-i-prototype-i-s-new-york-city-to-life) |
| *DayZ* | Sons courts en 3D autour du joueur sur des fonds 2D ; boucles mêlées selon la zone, l'heure, le vent ; **le vent pilote tout** (346 sons 3D, 19 boucles) | [DayZ, semaine 34](https://dayz-servers.org/blog/184/dayz-frostline-expansion-progress-report-week-34/) |
| *The Division 2* | Réverb d'intérieur précalculée par pièce ; « slapback » par rayons (écho des façades) | [Ubisoft 2021](https://news.ubisoft.com/en-us/article/6ArQkb9jpo9w7gCvh61bVA/how-nextgen-audio-improvements-in-snowdrop-could-mean-realtime-raytracing-audio) |
| *Hitman* | « Fake crowd » : un son de foule là où il y a des PNJ | [A Sound Effect](https://asoundeffect.com/hitman-season-one-sound-design) |
| *Far Cry 5* | Un paysage sonore par région ; escarmouches lointaines selon l'état du jeu | [A Sound Effect](https://www.asoundeffect.com/far-cry-5-sound) |
| *Red Dead Redemption* | Insectes, oiseaux, animaux réglés selon la météo et l'heure | [Designing Sound 2010](https://designingsound.org/2010/08/20/red-dead-redemption-exclusive-interview-with-audio-director-jeffrey-whitcher/) |
| *L.A. Noire* | Plus de 100 boucles de 1 min 30 à 3 min, centrées sur 350 Hz-2 kHz pour rester en fond ; échos étouffés au-dessus de 1,2 kHz | [Game Developer](https://www.gamedeveloper.com/audio/creating-ambient-audio-for-la-noire-the-banner-saga) |
| *Rainbow Six Siege* | **Ambiance volontairement retenue pour laisser passer les sons des autres joueurs** : la leçon d'un jeu joueurs contre joueurs | [Game Developer](https://gamedeveloper.com/design/game-design-deep-dive-dynamic-audio-in-destructible-levels-in-i-rainbow-six-siege-i-) |
| *City Sample* (Epic, UE 5) | Soundscape + points de couleur ; **bruit d'autoroute près de la voie rapide**, circulation sur les grandes rues | [doc Epic](https://dev.epicgames.com/documentation/en-us/unreal-engine/city-sample-project-unreal-engine-demonstration) |

Chiffres repères : sonie d'une partie **-24 LUFS ±2** (PlayStation 2024, d'après [Audiokinetic](https://audiokinetic.com/en/mastering-a-game-with-wwise-part1) ; ITU BS.2434) ; référence de préparation **-23 LUFS** (EBU R 128, ancienne norme Sony ASWG-R001) ; fonds d'ambiance vers **-30 LUFS** (avis de professionnels, [r/GameAudio](https://lr.eu.psf.lt/r/GameAudio/comments/1l8icg8/whats_a_good_lufs_level_for_ambience), repère faible). Unreal : 32 voix par défaut. Écho : préréglages EAX publiés par OpenAL Soft ([efx-presets.h](https://github.com/kcat/openal-soft/blob/master/include/AL/efx-presets.h)), dont `UReverbEffect` reprend exactement les champs et les valeurs par défaut (« GENERIC »). Aucune norme publiée pour la distance de fondu entre zones, la coupure des aigus derrière un mur ou un budget de voix d'ambiance : chiffres décidés en §2 avec leur raison.

### Méthode technique retenue (UE 5.8, en-têtes vérifiés)

- **Modèle GTA V en données** : une ligne de `Data/Ambiances.csv` = une couche (LIT, POINT, PONCTUEL, TONNERRE, CLOCHE) avec quartiers, heures, météo, dedans/dehors, source, distances, intervalles. Calculs purs dans `Ambiance/HotPointAmbianceDonnees.*`, joués par un `UTickableWorldSubsystem` (`Ambiance/HotPointAmbiance.*`), 10 mises à jour par seconde.
- **Fonds 2D** : `UGameplayStatics::CreateSound2D` (`Kismet/GameplayStatics.h` l.715), volume par `UAudioComponent::SetVolumeMultiplier` (l.626) lissé (1,2 s), coupe-haut par `SetLowPassFilterEnabled/Frequency` (l.702, l.715). Une boucle à 0 s'arrête (voix rendue) et reprend à un point tiré au hasard.
- **Sources de la carte** (POINT) : une boucle 3D posée au **point le plus proche** de la côte, des quais, du fleuve, du barrage, de la voie rapide ou du repère (`SpawnSoundAtLocation`, l.754 ; atténuation « son naturel », aigus perdus avec la distance, étalement stéréo : `Sound/SoundAttenuation.h` l.148-353, `Engine/Attenuation.h` l.64-95), qui glisse le long de la ligne (30 m/s au plus) : la méthode des émetteurs linéaires (City Sample, voie rapide).
- **Sons isolés** : tirés autour de l'auditeur dans un quartier où ils ont lieu (6 essais de place), ou à leur source (stade, grue) ; jamais deux fois de suite le même ; hauteur et volume variés (±1,5 dB).
- **Écho** : 8 rayons horizontaux et 1 vers le haut tous les quarts de seconde (`LineTraceSingleByChannel`, canal Visibility) ; ruelle (deux murs à moins de 9 m), rue (26 m), dessous de pont ou tunnel (plafond à moins de 16 m), sinon plein air ; dedans : l'écho de l'usage du bâtiment. Appliqué par `UGameplayStatics::ActivateReverbEffect` (l.1002) à la réverbération principale du mélangeur (`AudioMixer/Private/AudioMixerEffectsManager.cpp` l.17 ; `Engine/Private/AudioDevice.cpp` l.4058) : **tous les sons 3D du jeu** l'ont, l'envoi d'écho étant actif par défaut (`Engine/Private/SoundAttenuation.cpp` l.23, l.73-74). Préréglages `UReverbEffect` (`Sound/ReverbEffect.h` l.10-80) = valeurs EAX.
- **Dedans** : le bâtiment qui contient l'auditeur (boîte orientée de `Batiments_VilleNeuve.csv`, grille de 50 m) ; au-dessus de son toit = dehors, sur un toit.
- **Tonnerre** : l'éclair vu est lu sur la lumière du ciel (`AHotPointCiel::Appliquer` ajoute 3 × flash ; `USkyLightComponent::Intensity`) ; le coup part après **distance / 343 m/s** (400 à 4 000 m : 1,2 à 12 s), plus fort et plus clair s'il est proche ; sans ciel lisible, au rythme du ciel (6 à 18 s).
- **Coût** : rien sur le serveur ; chez chaque joueur, un auditeur. Mesuré par `HotPoint.TSA.Charge14` (14 auditeurs) et `HotPoint.Ambiance.Etat`.
- Écartés : *Soundscape* (expérimental, son cassé signalé après la 5.3, [forum](https://forums.unrealengine.com/t/city-sample-missing-audio-with-5-3/1319651)) ; *Audio Gameplay Volumes* (bêta, volumes à poser à la main dans la carte refaite par programme) ; `AAudioVolume` (même raison) ; MetaSounds pour la mer (synthèse en temps réel inutile : un fichier préparé coûte moins).

## 2. Les éléments, et les décisions

Chiffres de mélange : chaque son est ramené à **-23 LUFS** (mesure UIT-R BS.1770-4, `Tools/ambiances/audio_outils.py`, vérifiée sur un sinus de 997 Hz : -3,05 LUFS pour -3,01 attendus), crête -1 dBFS ; `volume_db` fait le mélange. Un fond plein est à **-8 dB** (≈ -31 LUFS : la recommandation « vers -30 », **sous les sons des joueurs**, comme *Rainbow Six Siege*).

| # | Élément | Ce que chaque joueur entend | Chiffres (raison) |
|---|---|---|---|
| E1 | Fonds de quartier | Centre et affaires : rue, passants, tramway lointain ; zone commerciale, activités, port : grands axes, trains de fret ; résidentiel, collines, village, cité, parc, champs, forêt : oiseaux, voitures au loin ; cité : le boulevard derrière les barres ; entre les quartiers : avenues ; la nuit : la ville gronde au loin (filtrée à 1,2 kHz) ; plage : foule par beau temps ; cigales (10 h-19 h 30, soleil) ; grillons la nuit | Fondu **35 m** de part et d'autre du bord (≈ une demi-rue : îlots de 58 à 120 m, `Quartiers.csv` pas_m) à puissance constante (deux fonds se croisent sans creux : *Prototype*, « 50 % parc, 50 % ville ») ; aube 6 h 30 et crépuscule 21 h 30 avec 1 h de fondu (soleil de `HotPointCiel` : lever 6 h 30, coucher 20 h 30) |
| E2 | Météo | Pluie autour ; pneus sur chaussée mouillée (suit l'humidité, le sol sèche lentement) ; orage enregistré et grondements lointains (aussi dedans) ; vent dans les feuilles (toujours un peu, plus sous les nuages, la pluie, l'orage) ; brouillard : souffle froid du large | Vent : 0,25 + 0,3 × nuages + 0,35 × pluie + 0,4 × éclairs (*DayZ* : le vent pilote) ; les fonds secs baissent avec la pluie (1 - pluie) |
| E3 | Tonnerre | Un coup après chaque éclair vu, retardé comme dans la vie | 400 à 4 000 m → 1,2 à 12 s (343 m/s) ; proche : plein et clair (9 kHz), loin : 30 %, sourd (800 Hz) |
| E4 | Sources de la carte | Vagues sur la plage (25 m plein, 320 m) ; la mer au loin depuis la ville (900 m) ; clapot contre les quais du port (140 m) ; l'eau le long du fleuve (110 m) ; déversoir du barrage (350 m) ; grondement de la voie rapide (650 m, filtré à 900 Hz) ; les jeunes au city-stade (160 m, 10 h-18 h, sec), puis le match du soir avec ses spectateurs (200 m, 18 h-21 h 30) ; relais radio (45 m) ; groupes électrogènes des yachts (70 m) | Portées : un fond se perd vers -60 dB à la portée ; chaque stade et chaque fontaine a sa variante (tirée par sa position) |
| E5 | Sons au loin | Scooter qui démarre et s'éloigne (cité, centre, village, résidentiel, commerces ; 40-180 m ; toutes les 35-90 s ; 7 h-1 h) ; perruches des parcs (comme à Marseille ou Nice) ; musicien de rue applaudi (soir) ; fête au loin (nuit) ; pétards et mortiers dans la cité (22 h-2 h, 250-600 m, toutes les 5-12 min) ; chantier au pied des 5 grues (7 h 30-17 h 30, sec : enclume, cloueur, scie, clé à chocs) ; but au city-stade | Intervalles et distances comme les règles de GTA V (répétition min + écart, distances min/max) ; jamais deux fois de suite le même son |
| E6 | Intérieurs | La ville à 30 % (-10,5 dB) et sourde (900 Hz) ; grande surface : foule ; boutiques : quelques clients ; bar, tabac, snack : brouhaha et match à la télé (son de poste 300-3 400 Hz), un but de temps en temps ; entrepôts, parkings, bureaux, banque, commissariat : ventilation ; logements : frigo très bas ; ascenseur dans les immeubles de bureaux et les tours ; pluie sur la tôle (entrepôt, grande surface), sur les tuiles (maisons), contre les fenêtres (béton) ; trois étages plus bas que le toit : la pluie à 35 % | -10,5 dB et 900 Hz (doc Unreal « Ambient Zones » : volume extérieur 0,5 en exemple ; *L.A. Noire* étouffe au-dessus de 1,2 kHz ; un mur coupe surtout les aigus) |
| E7 | Écho | Ruelle (EAX ALLEY), rue bordée (CITY_STREETS), plein air (CITY, 15 %), dessous de pont (CITY_UNDERPASS, 3,6 s), tunnel (CITY_SUBWAY, 3 s), pièce (ROOM), maison (LIVINGROOM), grande salle (FACTORY_SMALLROOM), entrepôt (CITY_ABANDONED, 3,3 s), parking (PARKINGLOT), église (CHAPEL, 4,6 s) | Un écho doit tenir 0,6 s avant d'être appliqué (pas de clignotement) ; fondu 0,4 à 1,2 s |
| E8 | Toits | Sur un toit : le vent monte (plein à 30 m), la rue perd ses aigus (2,5 kHz à 30 m) : *Prototype*, *GTA V* (vent selon l'altitude) ; les courses sur les toits (*ROB RUN*) s'entendent en hauteur | |
| E9 | Silence après un bruit fort | Oiseaux, foule, enfants, perruches, applaudissements se taisent (-20 dB) dans 120 m, puis reviennent en 25 s ; la circulation, le vent et la pluie continuent | Comme la faune de *Red Dead Redemption 2* ou de *Far Cry* |
| E10 | Cloche | L'église sonne l'heure (un coup par heure, 1 à 12) de 7 h à 21 h, à 1,1 km ; une heure de jeu = 5 min : les joueurs entendent passer le temps | Coups toutes les 2,4 s |
| E11 | Mélange et coût | Lissage 1,2 s ; voix des ambiances **14 au plus** sur 32 (les sons du jeu d'abord : priorités 0,6 et 0,4 contre 1,0) ; volume général `volume_general_db` et console `HotPoint.Ambiance.Volume` | Coût mesuré (11/11) : **0,001 ms par auditeur** (14 auditeurs : 0,015 ms), mise à jour complète **0,04 à 0,05 ms** en moyenne (10 par seconde), 0,45 ms au pire (création des sons) ; 7 à 8 voix ; **0 octet réseau** ; rien sur le serveur dédié |
| E12 | Sons fabriqués | Mer (2 ressacs, mer au loin), clapot du port, cigales, grillons, cloche (`Tools/ambiances/synthese.py`, méthodes de A. Farnell, *Designing Sound*) | Les vrais enregistrements sont demandés (`DEMANDES-ASSETS.txt`, partie S12) |
| E13 | Bruitages de shapeforms | Convertis pour les autres sessions (`/Game/Sons/Ambiances/Bruitages/`) : coups de poing (S5, S11), pièces et billets (S6, S13), claviers (S10, S13), parasites radio (S10), couteau (S8) | Écartés (§5) |

### Décisions de S12 (règle du créateur : décider soi-même, d'après de vrais jeux)

- **D1 — Pas de fausses sirènes ni de faux coups de feu dans l'ambiance** (la consigne citait « sirènes » parmi les bruits lointains). Raison : dans POINT CHAUD la sirène **est un signal de jeu** (« la police arrive », `GAME_DESIGN.md` §6) et un coup de feu aussi ; une sirène ou un tir d'ambiance tromperait les deux camps. Repères : *Rainbow Six Siege* (rien ne doit masquer ni imiter les sons des joueurs), *Payday 2/3* (les sirènes sont celles de l'assaut). Les vraies sirènes portent déjà loin (S1). Dit à la coordinatrice ; à porter dans `GAME_DESIGN.md` §6 « Ambiance sonore » (session documents).
- **D2 — Chiens, mouettes, cloches d'enregistrement, chantier réel, cour de récréation, terrasse de café, scooter 50 cm³, pigeons** : absents des deux packs ; demandés au créateur (`DEMANDES-ASSETS.txt`, 3 choix notés chacun) ; en attendant : chantier fait avec les outils du pack de S7, scooter fait avec la moto du pack (plus aiguë : ×1,05 à ×1,35), cloche, mer et insectes fabriqués.
- **D3 — Fonds retenus à -31 LUFS** (sous les pas, les tirs, les sirènes), comme *Rainbow Six Siege*.
- **D4 — Le tramway de l'enregistrement du centre est gardé** : une ville côtière française de cette taille a souvent un tramway (Nice, Montpellier) ; il est loin et sous la circulation.
- **D5 — Pétards dans la cité la nuit** (comme dans les vraies cités, réveillon, 14 juillet) : rares (5 à 12 min), loin (250 à 600 m) et filtrés ; un mortier se distingue d'un tir par son sifflement et ses crépitements. Si l'essai du créateur les confond avec des tirs : `PONC_PETARDS` à `volume_db` -40 suffit à les couper.
- **D6 — L'église sonne les heures** : l'heure du jeu (déjà visible à l'écran) s'entend aussi ; repère de village français.
- **D7 — Les enregistrements de glace (« Walking on ice », 5 fichiers) sont écartés** : il n'y a ni neige ni glace dans le jeu.

## 3. Données (étape 3)

- `Data/Ambiances.csv` : 47 couches (colonnes : genre, sons, volume_db, zones, heures, fondu_h, meteo, lieu, usages, source, distances, intervalles, hauteurs, passe_bas_hz, reaction, max_simultanes, notes). Météo : SEC, PLUIE, HUMIDE, ORAGE, BROUILLARD, VENT, SOLEIL, CALME. Lieu : DEHORS, DEDANS, PARTOUT, COUVERT. Source : COTE, PORT, FLEUVE, BARRAGE, AUTOROUTE, REPERE:<type>, BATIMENT:<usage>, MARINE:<type>.
- `Data/Ambiances_Reglages.csv` (25 réglages commentés), `Data/Ambiances_Echo.csv` (11 échos EAX), `Data/Ambiances_Interieurs.csv` (27 usages et styles : écho, toit), `Data/Ambiances_Sons.csv` (117 sons : dossier, source, traitement, durée, sonie avant et après, crête ; écrit par `preparer_sons.py`).
- Carte lue (sans la modifier) : `Data/VilleNeuve/Quartiers.csv`, `Relief.csv` (MER), `Fleuve.csv`, `Graphe_VilleNeuve.json` (tronçons AUTOROUTE, BARRAGE), `Batiments_VilleNeuve.csv` (700 boîtes), `Reperes_VilleNeuve.csv` (CITY_STADE ×5, GRUE ×5, RELAIS_RADIO), `Marine_VilleNeuve.csv` (YACHT ×6).

## 4. Serveur et réseau (étape 4)

Rien à décider de plus : heure et météo viennent du ciel du serveur (propriétés répliquées de `AHotPointCiel`) ; un client qui force son ciel n'y change rien (`ForcerMeteo`/`ForcerHeure` refusent sans autorité) ; le sous-système n'a aucune propriété répliquée ni aucun appel réseau ; sur un serveur dédié il ne démarre pas. Essais : `TSA.Reseau`, `TSA.ServeurDedie` (tricheur et arrivée compris).

## 5. Contenu (étape 5)

- **Chaîne** (rejouable sur un autre PC) : `Tools/ambiances/extraire_packs.py` (les .wav des deux .zip seulement) → `preparer_sons.py` (boucles sans coupure, son de télé, morceaux, sonie) → `synthese.py` (sons fabriqués) → `lancer_import.py` (dans Unreal : boucle, chargement à la demande pour les boucles, premier morceau gardé pour les sons isolés, qualité 50) → `/Game/Sons/Ambiances/{Lits, Meteo, Interieurs, Points, Ponctuels, Synthese, Bruitages}` (hors Git).
- **gregor_quendel_ambiances (46 fichiers)** : 41 utilisés (les 3 villes, la pluie de rue, le vent, les 4 pluies, l'orage, les 3 tonnerres, la galerie, les 11 foules, l'ascenseur, la moto, les perruches, le feu d'artifice, les 10 ruisseaux) ; 5 écartés (glace, D7).
- **shapeforms_sfx (360 fichiers)** : pour les ambiances, 5 boucles « Dystopia » (machines, courant d'air du tunnel, relais radio, cale, souffle froid) ; pour les autres sessions, 51 bruitages convertis (coups 16, argent 14, claviers 12, parasites 3, couteau 6) ; **écartés** (style science-fiction ou magie, hors du semi-réaliste de `STYLE.md`) : armes futuristes (50), coups « électriques » (2), lame magique, grésillement électrique, vaisseaux, vols, distorsion, activations magiques, interface futuriste, ballons, disquettes, cassette, les 4 effets dramatiques « Dystopia » (battement de cœur, déchirure, effet de cinéma, chute de basses : à l'interface de l'assaut de 40:00 si elle les veut, S10 prévenue).
- `Docs/Licences/LISTE.md` : nom, dossier, usage.

## 6. Interface (étape 6)

Ce que le joueur entend est l'interface. Réglage du joueur : volume des ambiances par la console aujourd'hui (`HotPoint.Ambiance.Volume <dB>`) ; le menu de réglages du joueur (son, musique) prendra la même valeur. Outils : `HotPoint.Ambiance.Etat` (quartiers, dedans, écho, couches et gains), `HotPoint.Ambiance.Actif 0/1`.

## 7. Les deux camps et les PNJ (étape 7)

Les deux camps entendent la même ville (rien ne trahit un camp). Un coup de feu fait taire les oiseaux et la foule autour : un policier qui arrive dans un quartier silencieux sait qu'il s'est passé quelque chose (*Red Dead Redemption 2*). Les sirènes et les tirs restent ceux des joueurs (D1). Les civils (TM2) ont leurs propres voix : l'ambiance n'en imite pas.

## 8. Liens avec le reste du jeu (étape 8)

- Ciel (`AHotPointCiel`) : heure, météo, éclairs, lus seulement.
- S8 armes-tir : appeler `UHotPointAmbiance::SignalerBruitFort(this, Lieu)` chez chaque machine qui joue un tir (note `s12-ambiances-pour-s8-armes-tir.md`).
- S1 sons-voitures, S7 sons-interaction, S8 : leurs sons 3D prennent l'écho de l'endroit sans rien changer (envoi d'écho par défaut).
- Carte (S9) : rien à poser ; les sources viennent de ses CSV ; une nouvelle grue, un stade, une église ou un yacht s'entendent seuls.
- Intérieurs (TM3i), tous les bâtiments exploitables (`GAME_DESIGN.md` §17) : chaque bâtiment a déjà son fond, d'après son usage.
- Version jouable : `+DirectoriesToAlwaysCook=(Path="/Game/Sons/Ambiances")` dans `Config/DefaultGame.ini` (fichier de la coordinatrice : demandé) ; les CSV de `Data/` sont déjà copiés.

## 9. Essais (étape 9)

`Source/HotPoint/Ambiance/Tests/HotPointAmbianceTest.cpp` — **8/8 verts le 11/11 à 19 h 55** (tour n° 30 de `FILE-UNREAL.md`, compilation entière verte avec `-DisableAdaptiveUnity`, éditeur sans écran ; journaux `Saved/Claude/S12/essais_HotPoint_TSA/tests.log` et `essais_HotPoint_TSA_VilleNeuve/tests.log`) :

| Essai | Ce qu'il prouve | Résultat |
|---|---|---|
| `HotPoint.TSA.Donnees` | 47 couches lues sans erreur, chaque son préparé, chaque écho défini, chaque source sur la carte (stades, grues, relais, yachts, église, mer, fleuve, barrage, voie rapide) | vert |
| `HotPoint.TSA.Calcul` | heures (minuit, rampes), poids des quartiers (cœur du centre = 1 ; bord du village 0,71 + 0,71, puissance 1), bar (dedans, toit, devant), écho (ruelle, rue, plein air, pont, tunnel), gains (jour, nuit, averse, bar, toit) | vert |
| `HotPoint.TSA.Sons` | les 117 sons importés se chargent, les boucles bouclent | vert |
| `HotPoint.TSA.Solo` | centre à midi, à 2 h, sous l'averse ; bar (brouhaha, pluie sourde, écho de pièce) ; plage (vagues, pas de clapot) ; église (10 coups à 10 h) ; tonnerre 1,2 s après l'éclair ; oiseaux qui se taisent après un tir (la circulation continue) ; plein air, ruelle, tunnel, dessous de pont faits de murs posés ; voix ≤ 14 ; 0,04 ms en moyenne | vert |
| `HotPoint.TSA.Reseau` | hôte + invité (50 ms, 1 % de pertes) : même heure, même pluie (ciel du serveur) ; l'invité qui force son ciel ne change rien ; l'invité qui arrive entend tout de suite la pluie ; 0 propriété répliquée | vert |
| `HotPoint.TSA.ServeurDedie` | le serveur dédié ne démarre pas (et refuse) ; l'invité entend la pluie du serveur | vert |
| `HotPoint.TSA.Charge14` | 14 auditeurs : 0,0011 ms chacun par mise à jour ; mise à jour complète 0,045 ms en moyenne, 0,40 au pire ; 8 voix | vert |
| `HotPoint.TSA.VilleNeuve` | la vraie carte : démarrage seul, heure du vrai ciel (19 h 55), auditeur du vrai joueur entre le centre et le résidentiel (centre 0,27, résidentiel 0,83, hors 0,48 : puissance 1), 7 voix (fonds du centre, du résidentiel, des avenues, cigales, vent, mer au loin, voie rapide), 0,05 ms | vert |

## 10. Essai du créateur

À faire dans `L_VilleNeuve` : se promener au centre, au port, sur la plage, dans la cité, sur un toit, sous un pont, dans le bar-tabac ; `HotPoint.Heure 2`, `HotPoint.Meteo ORAGE` ; note sur 20 et une phrase. Réglages : `Data/Ambiances.csv` (volume_db) et `HotPoint.Ambiance.Volume`.

## 11. Revue « rien ne manque »

**Relecture indépendante du code avant compilation (agent séparé, 11/11, 18 h 40)** : en-têtes 5.8 vérifiés, données rejouées en Python. 16 points, **tous corrigés** dans le brouillon :
1. variable `Carte` qui masquait le membre (avertissement C4458 traité en erreur) → `NomCarte` ;
2. `using namespace` global : dangereux quand Unreal compile plusieurs fichiers ensemble (ambiguïté avec `Circulation/` et `Vehicles/`) → noms qualifiés, aides dans `HotPointAmbiancePrive` ;
3. **poids des quartiers inversés** (`SmoothStep` à l'envers) → `1 - SmoothStep(-F, F, D)` ;
4. ciel trouvé seulement après 2 s → cherché dès l'activation ;
5. le clapot du port ne jouait jamais (la côte passe à 54 m des quartiers PORT) → quai = à moins de 80 m d'un quartier PORT ;
6. une boucle coupée par le budget de voix redémarrait aussitôt → la plus faible ne cède sa place qu'à une plus forte ;
7. une boucle arrêtée seule (voix prise) n'était jamais relancée → refaite ;
8. l'église prenait l'écho d'une maison (style VILLAGE avant l'usage) → l'usage d'abord, le style pour les logements ;
9. tout saut d'heure faisait sonner la cloche → seulement quand l'heure avance d'une heure ;
10. priorité posée après le départ du son, double départ des sources → composants créés sans démarrer (`FAudioDevice::CreateComponent`), réglés, puis lancés ; état remis à zéro à l'arrêt ; un auditeur en l'air n'est plus « sur un toit » ;
11-16. essais : attente juste pour 21 h 30 (0,75), mesures de coût remises à zéro à la 1re étape, « sec » éteint par une vraie pluie (0,7), cloche et port essayés pour la bonne raison.
Après les essais verts : la fiche, le code et les essais ont été relus contre les 12 étapes ; restent ouverts seulement l'essai du créateur (étape 10) et la mise à jour de `GAME_DESIGN.md` §6 par la session documents (étape 12, demandée à la coordinatrice).

## 12. Clôture

Journal (`TASKS/_JOURNAL_TM3.md`), enregistrement poussé par `enregistrer.py` (11/11). `GAME_DESIGN.md` §6 « Ambiance sonore » : demandé à la coordinatrice pour la session documents (D1 pas de fausse sirène ni de faux tir, la cloche sonne les heures, la faune se tait après un tir, l'écho des ruelles, ponts et tunnel). La version jouable attend la ligne `/Game/Sons/Ambiances` de `Config/DefaultGame.ini` (coordinatrice).
