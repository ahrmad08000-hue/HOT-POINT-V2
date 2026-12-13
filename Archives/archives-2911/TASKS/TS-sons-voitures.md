# TS — Sons des voitures (S1 sons-voitures)

| Champ | Valeur |
| --- | --- |
| Statut | ✅ code, banques et essais automatiques (10/10 verts, 11/11 18 h 18) ; **essai du créateur attendu** (note sur 20) |
| Session | S1 sons-voitures (sous-session de « POINT CHAUD coordination », 11/11), Opus 5.5 |
| Pack | `D:\ingenering\PACK_CONDUITE\SONS` (7 584 WAV, 143 banques) + chocs de `Content/Crash_and_Smash-Designed` |
| Fichiers | `Source/HotPoint/Vehicles/Voiture/HotPointSonVoiture*` (composant, banques, mélangeur), deux appels dans `HotPointVoiture.cpp`, `Source/HotPoint/Tests/HotPointSonsVoituresTest.cpp`, `Data/SonsVoitures.csv`, `Data/SonsVoitures_Reglages.csv`, `Data/SonsVoitures_Chocs.csv`, `Tools/sons_voitures/`, `Tools/Essayer_sons_voitures.bat`, banques `Content/Sons/Voitures/Banques/` (hors Git) |
| Réseau | Le son ne décide rien : chaque machine qui a un écran le calcule d'après l'état répliqué. Klaxon et sirène : états décidés par le serveur (seul le conducteur demande ; sirène : policier au volant d'une voiture de police), répliqués. Rien sur un serveur dédié |

## Tableau de suivi (cycle complet, `TASKS/_CYCLE_COMPLET.md`)

Cases : ✅ fait (preuve), ⏳ en cours, ❓ question au créateur, — sans objet (dit pourquoi).

| Élément | 1 Rens. | 2 Fiche | 3 Données | 4 Serveur | 5 Contenu | 6 Interface | 7 Camps/PNJ | 8 Liens | 9 Essais | 10 Créateur | 11 Revue | 12 Clôture |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| E1 Moteur + échappement, 20 voix | ✅ §1 | ✅ | ✅ `SonsVoitures.csv` | ✅ état répliqué | ✅ 20 banques | ✅ le son lui-même | ✅ police d'usine / bandits préparés | ✅ §8 | ✅ `HotPoint.SonsVoitures.*` 10/10 (11/11) | ⏳ | ✅ relecture indépendante (23 points, tous corrigés) | ⏳ |
| E2 Turbo, compresseur, soupape | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ `HotPoint.SonsVoitures.*` 10/10 (11/11) | ⏳ | ✅ relecture indépendante (23 points, tous corrigés) | ⏳ |
| E3 Pets, crépitements, limiteur, rapports, admission | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ `HotPoint.SonsVoitures.*` 10/10 (11/11) | ⏳ | ✅ relecture indépendante (23 points, tous corrigés) | ⏳ |
| E4 Démarrage, calage, toux | ✅ | ✅ | ✅ | ✅ moteur cassé = serveur | ✅ | ✅ signal avant la panne | ✅ | ✅ T02h (usure) | ✅ `HotPoint.SonsVoitures.*` 10/10 (11/11) | ⏳ | ✅ relecture indépendante (23 points, tous corrigés) | ⏳ |
| E5 Pneus (sol, pluie), glisse, freins | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ | — | ✅ météo, sol | ✅ `HotPoint.SonsVoitures.*` 10/10 (11/11) | ⏳ | ✅ relecture indépendante (23 points, tous corrigés) | ⏳ |
| E6 Vent, pluie sur la caisse, essuie-glaces, marche arrière | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ | — | ✅ météo | ✅ `HotPoint.SonsVoitures.*` 10/10 (11/11) | ⏳ | ✅ relecture indépendante (23 points, tous corrigés) | ⏳ |
| E7 Nitro et flammes | ✅ | ✅ | ✅ | ✅ `Tableau.bTurbo` | ✅ | ✅ | — | ✅ T02q (flamme) | ✅ `HotPoint.SonsVoitures.*` 10/10 (11/11) | ⏳ | ✅ relecture indépendante (23 points, tous corrigés) | ⏳ |
| E8 Portes | ✅ | ✅ | ✅ | ✅ conducteur répliqué | ✅ | ✅ | ✅ | ✅ vol (E maintenu) | ✅ `HotPoint.SonsVoitures.*` 10/10 (11/11) | ⏳ | ✅ relecture indépendante (23 points, tous corrigés) | ⏳ |
| E9 Chocs | ✅ | ✅ | ✅ `SonsVoitures_Chocs.csv` | ✅ `MulticastChoc` | ✅ 174 + Crash_and_Smash | ✅ | ✅ | ✅ casse, T02h | ✅ `HotPoint.SonsVoitures.*` 10/10 (11/11) | ⏳ | ✅ relecture indépendante (23 points, tous corrigés) | ⏳ |
| E10 Klaxon (3 voix) | ✅ | ✅ | ✅ | ✅ RPC + règle | ✅ | ✅ touche F | ✅ tous | ✅ T02i | ✅ `HotPoint.SonsVoitures.*` 10/10 (11/11) | ⏳ | ✅ relecture indépendante (23 points, tous corrigés) | ⏳ |
| E11 Sirène (deux-tons, hurlement, yelp) | ✅ | ✅ | ✅ | ✅ policier seulement, tricheur refusé | ✅ | ✅ touche G | ✅ bandits l'entendent, circulation prévenue | ✅ T02i, S2, S3 | ✅ `HotPoint.SonsVoitures.*` 10/10 (11/11) | ⏳ | ✅ relecture indépendante (23 points, tous corrigés) | ⏳ |
| E12 Distance : détail, effet de passage, habitacle, occlusion | ✅ | ✅ | ✅ | — (local) | ✅ banques LOD | ✅ | — | ✅ caméra K (vues intérieures) | ✅ `HotPoint.SonsVoitures.*` 10/10 (11/11) | ⏳ | ✅ relecture indépendante (23 points, tous corrigés) | ⏳ |
| E13 Circulation (33 banques pour S3) | ✅ | ✅ | ✅ | — (S3) | ✅ | — | ✅ S3 | ✅ note à S3 | ✅ `HotPoint.SonsVoitures.*` 10/10 (11/11) | — (S3) | ✅ relecture indépendante (23 points, tous corrigés) | ⏳ |
| E14 Repli : son calculé | ✅ (T02z) | ✅ | ✅ | ✅ | ✅ | ✅ | — | ✅ | ✅ `HotPoint.SonsVoitures.*` 10/10 (11/11) | — | ✅ relecture indépendante (23 points, tous corrigés) | ⏳ |

## 1. Se renseigner

### Comment les jeux appréciés font sonner leurs voitures

| Jeu | Méthode | Ce qu'on en retient | Source |
|---|---|---|---|
| *GTA V / Online* | Moteur « granulaire » (enregistrements en roulant, micros omnidirectionnels), moteur et échappement séparés ; couches proche, moyenne et lointaine ; voitures de la circulation en boucles simples ; sirènes par service, plusieurs tons ; klaxon pendant la sirène = autre ton | Moteur + échappement séparés, détail selon la distance, deux familles de sirène, yelp au klaxon | MacGregor, *The Sound of Grand Theft Auto V*, GDC 2014 (diapositives) |
| *Forza Horizon 5* | Passé entièrement au granulaire, au moins 8 micros par voiture | Le son du moteur est un argument de vente ; plusieurs points d'écoute | GTPlanet, vidéo technique FH5 (2021) ; `TASKS/JEU-voitures-3d.md` [32] |
| *Forza Motorsport 5* | FMOD Studio ; régimes séparés (moteur, turbo, compresseur, transmission), charge, couple, pression, rapport ; crachements et retours de flamme à la décélération | Turbo, compresseur, pets : couches pilotées par l'état | designingsound.org, 11/08/2014 |
| *Project CARS* | FMOD ; « bien plus de cent » fichiers par voiture, fondus selon la physique | Beaucoup de boucles par voiture, fondues | designingsound.org, 11/08/2014 |
| *Assetto Corsa* | FMOD ; boucles pied au plancher et pied levé, intérieur et extérieur, échappement à part | Exactement la forme de nos banques (on/off par régime) | `JEU-voitures-3d.md` [34] ; forums de modding AC |
| *rFactor* | Toute la plage de régimes avec 4 à 5 enregistrements | Peu de boucles suffisent si le fondu est bon | `JEU-voitures-3d.md` [35] |
| *BeamNG.drive* | Mélange pied levé / pied au plancher réglable (`minLoadMix`, `maxLoadMix`) | Le pied levé doit rester audible | documentation BeamNG, « Engine Sound Tuning » |
| Wwise (méthode « à boucles ») | Assets distincts pied au plancher / pied levé, fondus réglés du haut vers le ralenti | Pied levé = timbre propre, pas une copie atténuée | Audiokinetic, *Loop-Based Car Engine Design with Wwise* (partie 2) |
| *Need for Speed Heat / Unbound* | Turbo, soupape et pétarades exagérés, voitures « préparées » | Les voitures des joueurs sonnent préparées | observation des jeux (pas de source technique publique trouvée) |
| *CarX Street* (référence du créateur) | Turbo et soupape bien audibles en dérive | Soupape forte sur la voiture de dérive | essais du créateur (mémoire) ; non trouvé en source technique |

**Avis des joueurs** (forums officiels de Forza, sujets « Engine sounds are wrong and shared across manufacturers », « All Cars have Synthetic Engine & Tire Sounds, and Missing Transmission Noises », « Hood camera engine sound is too muffled », « Please change the R34 GT-R sounds ») : les joueurs reprochent surtout **des voitures qui partagent le même son**, **des sons de moteur et de pneus qui sonnent faux ou synthétiques**, l'absence de bruit de transmission et **une vue capot trop étouffée** ; d'autres messages tiennent Forza pour la meilleure référence face à *Project CARS* ou *The Crew*. D'où nos règles : 20 voix distinctes vérifiées par un essai, sons enregistrés (moteur et pneus), bruit de boîte aux rapports, habitacle filtré sans excès (réglable : `interieur_passe_bas_hz`).

### Chiffres repères (sources)

- **Niveau d'une voiture** : 68 à 75 dB(A) à 7,5 m (règlement UE 540/2014) → elle passe sous le fond d'une ville (≈ 55 dB) vers 130 à 200 m : `portee_m = 150`.
- **Moteur, ralenti → limiteur** : 25 à 30 dB dans la réalité (loi de Priede, bruit de combustion ∝ 30 à 50 log du régime) ; les jeux compriment à 6 à 12 dB : `niveau_ralenti_db = -9`.
- **Pied levé** : 5 à 10 dB de moins sur un moteur à essence papillon fermé : `-8` près du ralenti, `-4` au limiteur.
- **Sirène de la police française (deux-tons)** : **435 Hz et 580 Hz**, **50 à 60 cycles par minute** (ambulances : 20 à 30) ; Bruitparif, *Documentation du bruit des sirènes des véhicules prioritaires* (Paris 17e, 2021), arrêtés des 30 octobre, 2 et 3 novembre 1987 ; niveau 110 à 120 dB à 1 m → `sirene_portee_m = 600` avec occlusion.
- **Effet de passage** : vitesse du son 343 m/s ; à 100 km/h, rapport 1,088 en approche, 0,925 en éloignement.

### Méthode technique dans UE 5.8 (en-têtes vérifiés, chemins depuis `C:\Program Files\Epic Games\UE_5.8\Engine\Source\`)

| Besoin | Choix | En-tête |
|---|---|---|
| Un son calculé par voiture, placé dans le monde | `USynthComponent` + `ISoundGenerator` (déjà la méthode du son calculé) | `Runtime/AudioMixer/Public/Components/SynthComponent.h` l.79, 112-124 (Start, Stop, IsPlaying, SetVolumeMultiplier), 219-245 (atténuation), 354 (`CreateSoundGenerator`) ; `Runtime/Engine/Classes/Sound/SoundGenerator.h` l.18, 32, 39, 42 |
| Lire les boucles sur le fil du son | Banques maison (PCM 16 bits mono), pas d'assets `SoundWave` : le lecteur de `SoundWave` est déprécié en 5.8 et son remplaçant est interne | `Runtime/Engine/Classes/Sound/SoundWaveProxyReader.h` l.19 (`UE_DEPRECATED(5.8)`) ; `SoundWaveProxyPlayer.h` l.19 (`UE_INTERNAL`) ; `Runtime/Core/Public/Misc/CoreMiscDefines.h` l.336 |
| Atténuation naturelle, air, occlusion de la sirène | `FSoundAttenuationSettings` : `NaturalSound`, `dBAttenuationAtMax`, filtre passe-bas par distance, occlusion | `Runtime/Engine/Classes/Engine/Attenuation.h` l.16-22, 64, 78 ; `Runtime/Engine/Classes/Sound/SoundAttenuation.h` l.162, 174, 281-293, 345-353 |
| Débris des gros chocs | `UGameplayStatics::SpawnSoundAtLocation` (Sound Cue du pack Crash_and_Smash, les 8 variantes déjà cuites pour la casse) | `Runtime/Engine/Classes/Kismet/GameplayStatics.h` l.754 ; `Config/DefaultGame.ini` (CasseSon) |
| Klaxon, sirène : état serveur | Composant répliqué (`SetIsReplicatedByDefault`), RPC `Server, Reliable`, `DOREPLIFETIME` | `Runtime/Engine/Classes/Components/ActorComponent.h` l.1471 |
| Touches | `APlayerController::IsInputKeyDown` (touches à la même place sur tous les claviers : `FHotPointClavier`) ; position de l'oreille `GetAudioListenerPosition` | `Runtime/Engine/Classes/GameFramework/PlayerController.h` l.1594, 1951 |
| CSV | `FCsvParser` (guillemets) | `Runtime/Core/Public/Serialization/Csv/CsvParser.h` l.12-27 |
| Banques dans la version jouable | `DirectoriesToAlwaysStageAsUFS` (comme `Data/`) | `Developer/DeveloperToolSettings/Classes/Settings/ProjectPackagingSettings.h` l.591 |

**Écartés (après examen)** : *MotoSynth* (`Plugins/Experimental/MotoSynth`) fait du granulaire à partir d'une **rampe** d'accélération enregistrée : nos sons sont des boucles à régime fixe. *AudioMotorSim* (`Plugins/Runtime/AudioMotorSim`) simule un régime et une boîte pour MetaSounds : le régime vient déjà du serveur. MetaSounds : un lecteur par boucle (40 à 70 par voiture) décode en continu ; notre mélangeur ne lit que les 2 boucles voisines par couche. FMOD : inutile (les sons sont déjà en WAV, `SOUS-SESSIONS-ASSETS-1111.md`). Le composant audio du plugin `DVKPresentation` crée un composant audio Unreal **par boucle**, tous gardés en vie à volume nul (des centaines de voix pour 14 voitures) : non utilisé.

## 2. Méthode retenue (décisions, raisons, jeux de référence)

1. **Boucles par régime fondues** (méthode *Assetto Corsa*, *Forza Motorsport*, *Project CARS*), car c'est la forme exacte de nos 7 584 sons ; le granulaire de *GTA V* et *FH5* demande des rampes enregistrées que le pack n'a pas.
2. **Une seule voix par voiture** : tout est mélangé dans notre générateur (comme un événement FMOD), puis placé dans le monde : 14 voitures + circulation tiennent sur un cœur ; l'effet de passage s'applique à tout d'un coup.
3. **Couches** : moteur + échappement (pied au plancher et pied levé, fondu à puissance égale par régime et par charge), turbo (sifflement selon la pression, qui suit la charge et le régime avec un temps de réponse), compresseur (selon le régime), limiteur (boucle enregistrée + coupures 16 par seconde), fond mécanique ; pneus (roulement selon le sol : bitume sec ou mouillé, terre, herbe, gravier ; glisse en travers, en long, sous la pluie ; freins à petite vitesse), vent, pluie sur la caisse, nitro et flammes.
4. **Sons ponctuels** décidés d'après l'état répliqué : passage de rapport (avec coupure du moteur en charge), soupape (lever de pied brusque avec pression), pets et crépitements (lever de pied au-dessus de 55 % du régime maximal, 1,4 s, selon le caractère de la voiture), admission (coup de pied franc), démarrage (coup de gaz), calage (moteur cassé : ratés, perte de tours, dernier pet, silence), portes (on monte, on descend), chocs (matière reconnue, 3 forces, débris Crash_and_Smash au-delà de 30 km/h, verre au-delà de 55 km/h).
5. **Deux camps reconnaissables à l'oreille** : police = réglage d'usine (voix plus sage, peu de pets) ; bandits = moteur préparé et échappement sport (plus de pets). Référence : voitures de flotte de *GTA V*, voitures préparées de *NFS* et *GTA Online*.
6. **20 voix distinctes** : chaque voiture jouable prend la banque de sa voiture du plugin ; cinq exceptions décidées : n° 02 (sa banque RX-7 n'a aucune boucle sous 3 300 tr/min ni ralenti : muette au ralenti au 1er essai ; voix rotative RX-8 d'usine, 1 400 à 8 900 tr/min, avec le turbo et la soupape de la banque RX-7), n° 05 (sa voiture n'a pas de banque : la voix libre qui monte le plus haut, « Ayumi », 2 000 à 9 100 tr/min avec ralenti, pour un V10 qui monte à 9 000 tr/min), n° 07 (sa banque n'a qu'un échappement sans régimes : gros V8 grave amcar_06), n° 19 (sa banque est identique à celle de la n° 13 : voix américaine libre amcar_01, soupapes de sa banque d'origine), n° 13 et n° 15 (même moteur, échappements différents). L'essai `HotPoint.SonsVoitures.Banques` vérifie que les 20 paires moteur + échappement diffèrent.
7. **Sirène** : le **deux-tons de la police française** par défaut (435 / 580 Hz, 55 cycles par minute, Bruitparif ; la ville du jeu est française), fait par le jeu (onde carrée sans repliement, comme le haut-parleur d'une sirène électronique) ; la sirène **mécanique du pack** (« hurlement ») en second mode, avec son ralentissement à l'arrêt ; **yelp** quand on klaxonne sirène allumée (comme *GTA V*). Touche **G** : éteinte → deux-tons → hurlement → éteinte. Elle porte à 600 m, plus sourde derrière les immeubles.
8. **Klaxon** : touche **F** maintenue (E est l'interaction, H l'outil d'essai des effets) ; manette : stick gauche enfoncé (comme *Forza Horizon* et *GTA V*) ; 3 voix (A, B, C) réparties entre les voitures (`klaxon`).
9. **Distance** : tout le détail jusqu'à 40 m, boucles « LOD » enregistrées pour le loin au-delà de 70 m, fondu entre les deux ; son éteint au-delà de 150 m ; atténuation naturelle (−60 dB au bout) et air qui mange les aigus ; effet de passage réel.
10. **Habitacle** (vues intérieures du rig K) : moteur +2 dB, échappement −6 dB, filtre à 3,5 kHz, pluie plus forte, essuie-glaces, feux de détresse au moteur cassé.
11. **Repli** : si une banque manque sur un PC (pas encore construite), le son calculé d'avant prend le relais (essais `HotPoint.T02z.Son` inchangés).

12. **Fondu sans grosse transposition** (règle des jeux à boucles : chaque boucle jouée près de son régime d'enregistrement) : la place entre deux boucles se compte sur l'échelle des notes (logarithme du régime) ; un grand trou dans un jeu (deux boucles voisines à plus d'un rapport 1,5) est bouché par les boucles de l'autre état de charge qui tombent dedans ; un jeu qui n'a que le ralenti compte comme vide. Mesure (essai `Moteur`) : transposition moyenne des boucles du moteur au plus ½ octave en conduite (de 2 000 tr/min au limiteur) et 1 octave du ralenti au limiteur. Avant ces règles : jusqu'à 1,1 octave (GTO : rien entre le ralenti et 3 800 tr/min pied au plancher ; Stalion : aucune boucle pied levé, le ralenti joué 2,4 octaves trop haut).

**Préparation des sons** (`Tools/sons_voitures/construire_banques.py`) : mono, continu retiré ; boucles rendues sans raccord audible (point de fin choisi par corrélation avec le début, fondu de 40 ms) ; même niveau efficace pour chaque boucle de moteur, corrigé de 30 dB au plus (certains ralentis sont enregistrés à −52 dB : avec 12 dB au plus, celui de la n° 01 restait inaudible ; le jeu applique ses courbes de niveau, les courbes FMOD d'origine n'étant pas lisibles) ; contrôle de chaque raccord (`--verifier`). 52 banques : 20 jouables (105 Mo), commune (88 genres), 33 de circulation ; 367 Mo en tout, hors Git (comme les packs ; refaites par l'outil sur chaque PC).

## 3. Les éléments

Pour chacun : ce que fait le bandit, la police, le PNJ ; ce que chacun entend ; si ça rate ; ses chiffres ; sa place sur la carte.

- **E1 Moteur et échappement** — Bandit et police : leur voiture a sa voix ; tout joueur à moins de 150 m l'entend, plus présente de derrière (échappement) que de devant (moteur). PNJ : la circulation a ses propres voix (E13). Rate : banque absente → son calculé. Chiffres : `Data/SonsVoitures.csv`, `Data/SonsVoitures_Reglages.csv`. Partout sur la carte.
- **E2 Turbo, compresseur, soupape** — voitures suralimentées (colonne `turbo`, `soupape`, `compresseur`). On entend le turbo monter, la soupape au lever de pied. Chiffres : `turbo_*`, `soupape_*`.
- **E3 Pets, crépitements, limiteur, rapports, admission** — chaque lever de pied à haut régime peut pétarader (bandits 0,4 à 0,6, police 0,1 à 0,2) ; au limiteur, coupures ; à chaque rapport, le bruit de la boîte et une coupure en charge.
- **E4 Démarrage, calage, toux** — monter dans une voiture : portière, puis le moteur prend (coup de gaz). Le serveur casse le moteur : il tousse, perd ses tours, un dernier pet, silence (règle primordiale « moteur cassé », signal sonore). La toux avant la panne suit l'usure donnée par T02h (`DefinirUsure`) quand les points de vie des voitures existeront.
- **E5 Pneus** — bitume sec, mouillé (la météo mouille le sol : `HotPointCiel`), terre, herbe, gravier (matériau physique sous la voiture) ; glisse en travers (dérive) ou en long (patinage, blocage) d'après le crissement du serveur et l'angle de la trajectoire ; freins qui crissent dans un gros freinage sous 25 km/h.
- **E6 Vent, pluie, essuie-glaces, marche arrière** — vent ∝ vitesse² ; pluie sur la caisse de sa propre voiture ; essuie-glaces dans l'habitacle sous la pluie ; sifflement des pignons en marche arrière (calculé : aucun enregistrement).
- **E7 Nitro et flammes** — Maj : départ, souffle, flammes, fin (`Tableau.bTurbo`, la flamme de T02q).
- **E8 Portes** — à chaque montée et descente (aussi au vol d'une voiture garée).
- **E9 Chocs** — matière reconnue (`Data/SonsVoitures_Chocs.csv` : voiture, mur, sol, poteau, panneau, glissière, grillage, barrière, métal, poubelle, bois, pierre…), force 1 à 3 selon la vitesse du choc, débris Crash_and_Smash au point (≥ 30 km/h), verre (≥ 55 km/h). Les objets de la casse jouent leur propre son (TM3e).
- **E10 Klaxon** — tout conducteur (F) ; tout joueur à moins de 150 m l'entend ; le serveur le lâche si le conducteur descend.
- **E11 Sirène** — policier au volant d'une voiture de police seulement (le serveur refuse les autres : client tricheur compté) ; éteinte quand il descend ou que le moteur casse ; tout le monde l'entend jusqu'à 600 m (bandits compris : « la police arrive ») ; événement serveur `OnSirene` pour que la circulation dégage (S3, T02i). Pas d'effet sur la chaleur (GAME_DESIGN §6).
- **E12 Distance** — détail, effet de passage, habitacle, occlusion de la sirène.
- **E13 Circulation** — 33 banques `CIRC_*` et l'entrée `MettreAJourLibre` pour S3 (note `S1-sons-voitures-pour-S3.md`).
- **E14 Repli** — son calculé.

**Sons du pack non joués, et pourquoi** (décisions) : `truck_exh_on`, `M47_exh_on`, klaxon de poids lourd (`veh_horn_dekatora`) : aucun camion ni bus en V1 (GAME_DESIGN §6) ; ils restent dans la banque commune. Vibreurs (`common_racetrack_kerb`) : pas de vibreurs de circuit dans la ville. Chocs « ballon mou » : aucun objet de la ville. Guide et données FMOD : inutiles (sons déjà en WAV). Tout le reste est joué.

## 4. Ce qui manque au pack (demandé dans `DEMANDES-ASSETS.txt`, partie S1)

Un vrai enregistrement du deux-tons français (le nôtre est fait par le jeu), un klaxon / « deux-tons » court de police, un démarreur (le démarrage est aujourd'hui un coup de gaz), une radio de police dans la voiture. Trois choix et une note chacun dans le fichier.

## 5. Essais

- Sans Unreal : `py -3.14 -I Tools/sons_voitures/construire_banques.py --verifier` (VERT le 11/11 : 52 banques lisibles, voix moteur et échappement, raccords sous le seuil).
- Unreal (sans écran) : `HotPoint.SonsVoitures.*` (Tables, Banques, Moteur, Evenements, Signaux, Doppler, Charge, Reseau, Dedie) et `HotPoint.T02z.Son`.
  - Tour n° 15 (11/11, 17 h 16 - 17 h 24) : compilation entière verte (code 0, aucun avertissement) ; **9/10 verts** : Tables, Banques (20 voix distinctes), Charge (**34 voitures mélangées = 8,1 % d'un cœur**, banques en mémoire 297 Mo ; budget T02i : 25 %), Dedie (rien ne joue sur le serveur dédié ; une voiture de police posée sirène allumée arrive chez l'invité avec sa sirène), Doppler, Evenements, Reseau (50 ms, 1 % : sirène d'un bandit refusée, policier : sirène et klaxon décidés par le serveur et vus des deux côtés, éteinte quand il descend ; circulation prévenue), Signaux (deux-tons 435 / 580 Hz, hurlement, yelp, klaxons A-B-C), `T02z.Son` (son calculé de repli inchangé). Rouge : `Moteur` (transposition au-delà du seuil pour la n° 03, n° 08 et n° 09) : corrigé par le comblement (point 12).
  - 2e tour (11/11, 18 h 17 - 18 h 19) : compilation entière verte ; **`HotPoint.SonsVoitures.*` 10/10 verts** et `HotPoint.T02z.Son` vert (`Saved/Claude/S1/essais2/tests.log`). Les 20 voix : ralenti audible (0,021 à 0,043), pied au plancher en haut 3 à 7 fois plus fort, jamais saturé (crête ≤ 0,87), aucun clic, transposition en conduite 0,11 à 0,47 octave (au plus 0,95 du ralenti au limiteur), 10 à 19 voix lues à la fois, 2,7 ms de calcul par seconde de son et par voiture.
  - Relecture indépendante du code et des essais (agent neuf, avant le 1er tour) : 5 erreurs de compilation, 10 défauts, 7 essais fragiles, **tous corrigés** : en particulier la sirène refusée à tout policier joueur (son personnage n'est plus possédé au volant : l'état du joueur passe par la voiture), l'état « actif » du composant répliqué qui coupait le son des invités, les sons ponctuels perdus au démarrage du son, le mélangeur lu sous verrou par le fil du son, les débris des chocs sans atténuation, le klaxon qui annulait la sirène, les faux démarrages et calages à la première vue d'une voiture. Coût d'une voiture : 2,9 ms de calcul par seconde de son (0,3 % d'un cœur), 11 à 20 voix lues à la fois.
- Fichiers à écouter : `Saved/Claude/SonsVoitures/ecoute/` (les 20 voitures, les sons ponctuels, sirènes, klaxons).

## 6. Essai du créateur

`Tools/Essayer_sons_voitures.bat` (ville neuve, au volant). À écouter et noter sur 20 : (1) le moteur de 3 voitures (une de police, deux de bandits : Tab pour changer) au ralenti, pied au plancher jusqu'au limiteur, au lever de pied (pets, soupape) ; (2) une dérive (crissement), un choc contre un mur et une voiture ; (3) la sirène (G) et le klaxon (F), et l'effet de passage d'une voiture qui croise ; (4) sous la pluie si elle tombe. Une note sur 20 et une phrase.

## Journal de la fiche

- 11/11 (18 h 20) : 2e tour, comblement des trous de boucles, 10/10 essais verts ; enregistré (code avec S2 : 54ed6ad7 ; données et outils : b25fcd19 ; mélangeur : ce commit).
- 11/11 : décision de la coordinatrice (doublon avec S2) : S1 = état serveur et son de la sirène et du klaxon ; S2 = gyrophares, lus sur `GetSon()->GetSirene()` (nom et sens gardés stables).
- 11/11 (15 h - 17 h) : inventaire du pack, recherche, méthode ; outil des banques (52 banques, vérification verte) ; code (banques, mélangeur, composant, klaxon et sirène répliqués, chocs) ; essais écrits ; code gardé hors du dossier partagé jusqu'au tour d'Unreal n° 15.

## Reprise du 12/11 — notes du créateur : moteur 20/20, chocs « pas cohérents »

- **Moteur : validé 20/20, on n'y touche plus.**
- **Cause des chocs incohérents** (relue dans `UHotPointSonVoiture::Choc` et `FamilleChoc`) : (1) la chose touchée était reconnue par *morceau de nom* : « street » contenait « tree » (bois), « spot » contenait « pot » (céramique), « standard » contenait « stand » (bois léger) ; (2) du **verre brisé** se jouait à chaque choc au-delà de 55 km/h, même contre un mur ; (3) des débris de **métal** se jouaient pour tout objet inconnu ; (4) chaque contact rejouait un choc complet (frottement = rafale de fracas).
- **Correction** : reconnaissance par **mots entiers** (nom coupé aux chiffres, signes, soulignés ; mot-clé = un mot, ou début de mot s'il a 5 lettres ou plus) ; débris seulement si la famille touchée en a (colonne `casse`), le verre seulement pour la famille VITRE (nouvelle, `Data/SonsVoitures_Chocs.csv`) ; jamais pour le sol ni un objet inconnu ; un choc complet toutes les 0,5 s au plus, les contacts rapprochés à −9 dB ; mots-clés avec soulignés corrigés (`feu`, `pneu`, `garde`).
- **Preuve** : compilation entière verte, `HotPoint.SonsVoitures.*` 9/9 verts (`Saved/Claude/S1/essais3/tests.log`). **Non vérifié** : l'écoute en jeu (le créateur juge) ; à réécouter : choc contre un mur, une voiture, un poteau, une vitrine, un frottement le long d'un mur.

## PAUSE 13/11 : fait / reste / prochaine étape

- **Fait** : sons enregistrés des 20 voitures (moteur noté 20/20 par le créateur), klaxon F et sirène G décidés par le serveur, chocs corrigés (mots entiers, débris seulement si la chose en a, verre pour les vitres seulement) ; `HotPoint.SonsVoitures.*` 9/9 verts ; tout enregistré et poussé.
- **Reste** : (1) les 2 sirènes du pack de police IA (MotifA = `Cue_PoliceSiren_01`, MotifB = `Cue_PoliceSiren_02`, 3e et 4e modes de G) sont en **brouillon, non compilées** : `Saved/Claude/S1/brouillon_sirenes/Source/HotPoint/Vehicles/Voiture/HotPointSonVoiture.h/.cpp` (à recopier sur la version de `Source/` si elle a changé, puis compiler) ; non vérifié : que `Cue_PoliceSiren_02` correspond bien à `SW_PoliceSiren_03` et que les cues bouclent ; (2) les 3 chocs `SW_Impact_1..3` du pack de police IA : comparaison à l'oreille seulement si le créateur trouve encore les chocs incohérents ; (3) `Config/DefaultGame.ini` (coordinatrice) : `+DirectoriesToAlwaysStageAsUFS=(Path="Sons/Voitures/Banques")` ; (4) toux avant la panne : `DefinirUsure` attend les points de vie des voitures (T02h).
- **Prochaine étape** : à la reprise, après « S9 CARTE finie » dans `FILE-UNREAL.md` : poser le brouillon des sirènes dans `Source/`, compiler (`-DisableAdaptiveUnity`), relancer `HotPoint.SonsVoitures.*`, enregistrer ; puis attendre la note du créateur sur les chocs.

## 13/11 — sirènes du pack de police IA branchées

Touche G : éteinte → deux-tons → hurlement du pack → **MotifA** (`Cue_PoliceSiren_01`) → **MotifB** (`Cue_PoliceSiren_02`) → éteinte ; seul un policier au volant d'une voiture de police les allume (règle du serveur inchangée). Compilation entière verte, `HotPoint.SonsVoitures.*` 9/9 verts (`Saved/Claude/S1/essais4/tests.log`). **Non vérifié** (assets du créateur, non ouverts) : que `Cue_PoliceSiren_02` est bien le motif `SW_PoliceSiren_03` et que les cues bouclent ; pas d'essai automatique du son des motifs (joués par des Sound Cue, pas par notre mélangeur) ; à écouter par le créateur.
