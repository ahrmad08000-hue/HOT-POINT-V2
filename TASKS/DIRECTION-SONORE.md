# Direction sonore de POINT CHAUD : musique, bruitages, règles techniques

- **Date** : 16/11/2026, 10 h (heure lue sur le PC : 09 h 58).
- **Demande du créateur** (16/11) : « les sons sont bons […] inspirés des vrais sons de la vie de tous les jours. Ne pas attendre mon accord. S'inspirer des célèbres musiques […] se renseigner avant de créer la musique et de la mettre en place. Je te laisse en décider. »
- **Nature** : étude sur internet, puis décisions. Rien n'a été changé dans le jeu, aucun son n'a été fait. Lus : `TASKS/RECHERCHE-musique-1511.md` (quand la musique joue : non refait ici), `TASKS/PRODUCTION-AAA/07_interface-son-sensation.md` (b, d, e, f, h), `TASKS/PRODUCTION-AAA/90_ORDRE-DE-CONSTRUCTION.md` (jalons J1, J2), les tables `Data/Sons*.csv`, `Data/Ambiances*.csv`, `Data/Pas.csv`, `Tools/son/analyse_son.py`, le haut de `TASKS/_JOURNAL.md`.
- **Repères de lecture** : **[V]** fait vérifié, avec sa source (section 6) ; **[P]** pratique courante (plusieurs articles, pas de règle officielle) ; **[A]** mon avis (décision à juger à l'écoute) ; **(p)** source faible.
- **Règles du créateur gardées telles quelles** : aucune voix humaine (annonces = bandeau écrit + court signal musical) ; pas de musique de fond pendant la partie, seulement des signaux courts aux bascules ; tout doit s'entendre sur un téléphone (rien qui ne vive que dans les graves). Horaires : SWAT 20:00, armée 30:00, bouclage 44:00, fin 45:00 (dossier 07).

## 0. L'essentiel

1. **Famille retenue : « funk de casse cinématique »** : une petite formation funk-jazz (basse, guitare, piano électrique, cuivres) posée sur une batterie hip-hop, renforcée par l'orchestre de film (cordes, grosses percussions) pour les grands moments. C'est exactement ce que le créateur a noté 20/20 ; on ne repart pas de zéro.
2. **Elle est cousine** de la musique de GTA V (funk + hip-hop + synthés), d'*Ocean's Eleven* (funk rétro, jazz, rythmes cassés), de *Lupin* (orchestre + rythmes hip-hop, série française) et de *Mélodie en sous-sol* (jazz du casse à la française). Inspiration de style seulement.
3. **Trois règles de constance** : même formation ; même tempo (92 battements par minute, confirmé par la mesure) ; même couleur : **sol mineur** (mesuré le 16/11 sur les morceaux validés, et non ré mineur comme supposé d'abord) et un **accord-signal de ré majeur** (la – ré – fa dièse), celui du flash info validé, qui revient partout. Voir « 0 bis ».
4. **Morceaux** : 8 faits, 11 à faire (surtout des signaux de 2 à 4 s), 3 plus tard, 1 hors V1 (radio).
5. **Bruitages** : 66 lignes ; 21 pour un joueur complet (J1), 24 pour la première partie complète (J2, dont 2 faits), 21 pour le reste. Source d'abord les packs du créateur, puis la banque Sonniss (vrais enregistrements), puis la génération.
6. **Cinq sons à faire en premier** : chute du corps (B01), balle dans le gilet (B02), cliquet des menottes (B08), bip discret de l'alarme silencieuse (B27), signal « vie perdue » (M14).
7. **Niveau visé** : environ -23 LUFS (volume moyen ressenti) sur une partie entière, crête sous -1 dBTP ; c'est déjà la cible de nos ambiances et c'est dans la fourchette de Sony (-24 ± 2).
8. **Ordre** : d'abord la structure de mélange dans Unreal (familles de volume, curseurs), puis ce qui se branche sans attendre (menus, salon, carillon, alarme, flash info en essai), puis les sons au rythme des systèmes de J1 et J2. Environ 52 h de travail et 5 500 crédits de génération.

## 0 bis. Mesures des morceaux validés (chef, 16/11, 10 h 20) : l'étape 0 est faite

Outil : `Tools/son/analyse_musique.py` (tempo, tonalité par répartition des notes, volume ressenti et crête vraie par le filtre `ebur128` de ffmpeg). Fichiers : `Docs/Sons/valides/`.

| Fichier | Tempo mesuré | Tonalité mesurée (les plus probables) | Volume (LUFS) | Crête vraie |
| --- | --- | --- | --- | --- |
| `MU_salon_45s` | 61,3 lu = **92** (l'outil accroche une noire pointée : 92 × 2/3) | **sol mineur** (0,61), si bémol majeur, ré mineur | -14,1 | -2,2 |
| `MU_chargement_45s` | 61,2 lu = **92** | si bémol majeur / **sol mineur** (même armure) | -14,1 | -1,5 |
| `MU_reussite_10s` | 96 (morceau court, peu précis) | **sol mineur**, ré majeur, sol majeur | -14,0 | -1,9 |
| `MU_echec_10s` | peu lisible (10 s) | si bémol majeur / **sol mineur** | -15,0 | -0,8 |
| `MU_action_30s` | **120** | **ré** (majeur 0,69, mineur 0,61) | -13,7 | -1,5 |
| `MU_depart_12s` | 134 (montée, peu précis) | autour de ré et la, pas de tonalité nette | -14,2 | -1,5 |
| `J_flash_info_4s` | — | **accord de ré majeur** : ré, la, fa dièse | -11,3 | **+0,3** |
| `J_partie_trouvee_3s` | — | **accord de sol majeur** : sol, ré, si | -16,2 | -1,2 |

Ce que cela change :
1. **La maison est en sol, pas en ré.** La bande (salon, chargement, réussite, échec) joue en sol mineur. Le flash info est un accord de **ré majeur**, c'est-à-dire l'accord « de tension » de sol mineur (il appelle une suite) ; « partie trouvée » est un accord de **sol majeur** (l'arrivée, la bonne nouvelle). La famille est donc cohérente sans qu'on l'ait cherché : **tension = ré majeur, maison = sol mineur, bonne nouvelle = sol majeur**.
2. **La sirène reste dans la couleur** : ses deux notes, la (435 Hz) et ré (580 Hz), sont deux des trois notes de l'accord du flash info.
3. **Le flash info n'est pas « trois coups »** : tout le son tient dans la première demi-seconde, puis c'est une résonance (-34 dB à 1 s, -50 dB à 2 s). La coupe de 2 s se fait donc sans rien perdre. Son niveau dépasse (crête +0,3) : à baisser à la conversion pour le jeu.
4. **Tempo** : 92 confirmé pour la bande ; l'action est à 120 (c'est un autre étage, le « renfort cinéma », on le garde).
5. **Niveaux** : ces fichiers d'écoute sont à -14 LUFS (réglés pour un téléphone). Les versions du jeu seront remises aux niveaux de la section 4b à la conversion en WAV.
6. **Contrôle de chaque nouveau morceau** (ajouté à la méthode des deux prises) : tonalité mesurée dans la famille de sol (sol mineur, si bémol majeur, accord de ré majeur, sol majeur), tempo 92 pour les boucles, graves sous 75 %.
7. **Le seuil « téléphone » de la section 2c ne tient pas** (graves sous 35 %, médium au-dessus de 20 %) : les morceaux que le créateur a validés sur son téléphone mesurent 56 à 60 % de graves et 6 à 9 % de médium (salon, réussite), et « partie trouvée » 90 % de graves. La règle reste donc celle du 15/11 : **écarter une prise au-dessus de 75 % de graves** (20-120 Hz) ; le reste se juge à l'écoute.
8. **Premiers sons faits le 16/11** (deux prises mesurées, 110 crédits) : B03, B09, B10, B27 et M14 (mesuré en sol mineur), rangés dans `Docs/Sons/valides/`. B01, B02 et B08 attendaient Sonniss : la banque est arrivée le 16/11 à 11 h 33 et ne les contient pas (tri : `Docs/Sons/SONNISS-tri.md`) ; ils ont donc été fabriqués le 16/11 à 12 h 35 (deux prises mesurées, 20 crédits) et rangés dans `Docs/Sons/valides/` (`SFX_corps_chute`, `SFX_gilet_impact`, `SFX_menottes_cliquet_boucle`). Les vrais enregistrements de la banque (tissu, choc sourd, mousquetons) restent disponibles pour les étoffer en couches.

Les sections 2c, 2d et les commandes de 2e sont corrigées en conséquence.

## 1. Quels types de musique dans les grands jeux

### 1a. Jeu par jeu

| Jeu | Qui a fait la musique | Genre (menus / action / fin) | Ce qui la rend reconnaissable | Sûreté |
| --- | --- | --- | --- | --- |
| GTA V | Tangerine Dream (Edgar Froese), Woody Jackson, The Alchemist, Oh No ; DJ Shadow au mixage | funk + hip-hop + synthés ; cuivres, guitares et basse pour les poursuites | 8 « pistes séparées » (couches) par mission, jamais toutes ensemble ; plus de 20 h de musique | [V] |
| GTA Online | même univers ; en 2023, DâM-FunK a réarrangé des musiques du jeu en album | électro-funk, hip-hop instrumental | thème de chargement ; musique de poursuite à 3 étoiles et plus ; compte à rebours de fin d'épreuve | [V] ; compositeurs des missions (p) |
| Payday 2 | Simon Viklund (et Gustaf Grefberg, Ulf Andersson) | électro : big beat, drum'n'bass, house, techno | chaque casse en 4 phases (discrétion, contrôle, anticipation, assaut) ; morceau tiré au hasard | [V] compositeur ; phases (p) (sources de joueurs) |
| Payday 3 | Gustavo Coutinho | mêmes genres électro | continuité de la série, morceaux d'assaut à part | [V] compositeur ; genres (p) |
| Mafia (refonte 2020) | Jesse Harlin (orchestre enregistré à Prague et Nashville) ; Mafia II : Matúš Široký et Adam Kuruc ; Mafia III : surtout du blues | orchestre « d'opéra » ; jazz pour un seul personnage | une phrase de **2 mesures** devenue l'idée centrale (« opéra des balles ») | [V] |
| Watch Dogs | Brian Reitzell | synthés analogiques sombres, rythmes serrés | ambiance de thriller technologique | [V] |
| Watch Dogs 2 | Hudson Mohawke | électro-hip-hop | album à part entière | [V] |
| Sleeping Dogs | Jeff Tymoschuk | instruments chinois traditionnels + percussions modernes | mélange Orient-Occident = la ville de Hong Kong | [V] |
| Saints Row: The Third (et 2022) | Malcolm Kirby Jr. | un thème par gang : orchestre sombre, hip-hop « gangster », metal | une couleur par camp | [V] |
| Need for Speed Heat | Pedro Bromfman (musique de *Narcos*) + chansons sous licence | percussions « tropicales » ; le morceau de poursuite accélère | la poursuite = percussions qui pressent | [V] |
| Need for Speed Unbound | 70 chansons sous licence de 25 pays, autour du hip-hop | hip-hop | A$AP Rocky en vedette | [V] |
| The Finals | Sailor & I (Alexander Sjödin) avec l'équipe d'Embark | électro voulue « joyeuse, excitante » ; bandes-annonces saturées | l'encaissement : son de casino qui monte puis **cloche** (bruitage signature) | [V] |
| ARC Raiders | Patrik Andrén, Johan Söderqvist | synthés analogiques rétro, arpèges | « années 80 », science-fiction des années 70 | [V] |
| Hunt: Showdown | Port Sulphur Band (groupe inventé pour le jeu) | chansons du Sud américain (piano, guitare, voix) (p) ; partie sans musique | un thème fredonné (« Rise Up Dead Man ») | [V] groupe ; genre (p) |
| CoD Warzone | Sarah Schachner (Modern Warfare 2019) | orchestre + électronique, voix traitées | en partie : musique en retrait, signal juste avant le gaz | [V] |
| Fortnite | Marco Beltrami et Pinar Toprak (2018), puis un compositeur par saison | orchestre dans les menus ; musique de victoire personnelle | le compositeur de la saison 7 a repris le motif de Beltrami | [V] |
| Valorant | thème principal : Lick (selon ESPN) ; équipe musique de Riot | électronique qui « cogne » | air de carte au début, victoire et défaite | (p) |
| Rainbow Six Siege | Paul Haslinger (thème), Ben Frost ; puis Jon Opstad et d'autres | électronique sombre (p) | musique de manche imposée (les joueurs s'en plaignent) | [V] crédits |

### 1b. Ce que ça nous apprend

- **Jeux de crime en ville** (GTA, Saints Row, Watch Dogs 2, Need for Speed) : funk, hip-hop et électro. C'est la musique « de la rue » [V].
- **Jeux de braquage** (Payday) : électro rapide découpée en phases qui suivent l'escalade du casse (p).
- **Grands moments, cinématiques** (Mafia, Fortnite, CoD) : l'orchestre de film [V].
- **Jeux de tir en ligne joueur contre joueur** : musique dans les menus, signaux courts en partie, silence le reste du temps (étude d'hier) [V].
- **Chaque série qui marque a UNE couleur qu'on reconnaît en deux secondes** : funk-hip-hop de GTA, électro de Payday, chansons du bayou de Hunt, synthés rétro d'ARC Raiders [A d'après le tableau].

### 1c. Les grands principes de la musique de jeu

| Principe | Ce que c'est | Exemple | Sûreté |
| --- | --- | --- | --- |
| **Leitmotiv** (motif court qui revient) | une phrase de quelques notes attachée à une idée, rejouée de mille façons | Mafia : 2 mesures deviennent tout le score ; Fortnite saison 7 reprend le motif de la saison 3 | [V] |
| **Musique en couches** (« verticale ») | on ajoute ou retire des instruments selon la tension | GTA V : 8 couches par mission | [V] |
| **Enchaînement de morceaux** (« horizontal ») | on passe d'un morceau à l'autre selon les actions, sur une fin de mesure | Payday : discrétion → assaut | [V] principe ; Payday (p) |
| **Signal court** (« stinger », ou jingle) | une phrase de 1 à 5 s, déclenchée par un événement, posée sur le reste | CS2 : bombe posée ; Warzone : gaz | [V] |
| **Boucle sans couture** | un morceau qui se répète sans clic ni « saut » | menus de tous les jeux | [P] |
| **Une seule palette** | mêmes instruments et même couleur partout, du logo à l'écran de fin | logos sonores de 3 à 5 s ; Mario garde son identité d'un jeu à l'autre | [P] |

## 2. La palette musicale de POINT CHAUD

### 2a. La famille : « funk de casse cinématique »

- **Ce qui est validé 20/20** (15 et 16/11) : salon « braquage » (batterie hip-hop, basse funk, guitare, piano électrique, cuivres, 92 battements par minute), montée de départ de 12 s, signal du flash info de 4 s (trois coups de cuivres), musique d'action (cordes, grosse batterie, cuivres), « partie trouvée », chargement, réussite, échec, alarme de commerce, carillon de porte [V journal].
- **Deux étages** [A] : (1) **la bande** (funk-jazz sur batterie hip-hop) = la ville, la ruse, le salon ; (2) **le renfort cinéma** (cordes, grosses percussions, cors) = ce qui est grand : vagues, fin, ouverture. Le renfort ne joue jamais seul : les cuivres de la bande font le lien.

### 2b. Ses parentés (inspiration de style seulement)

| Référence | Ce qu'on lui emprunte (le style, jamais une mélodie) | Sûreté |
| --- | --- | --- |
| GTA V | funk + hip-hop ; cuivres, basse et guitare pour les poursuites ; musique en couches | [V] |
| *Ocean's Eleven* (2001) | funk rétro, jazz et rythmes cassés : l'élégance du casse | [V] |
| *Lupin* (Netflix, Mathieu Lamboley) | orchestre + rythmes hip-hop : le casse **français** d'aujourd'hui | [V] |
| *Mélodie en sous-sol* (1963, Michel Magne) | jazz qui installe la tension d'un casse | [V] |
| *Mafia* (refonte) | un motif très court qui porte tout | [V] |
| *Need for Speed Heat* (« Cop Trouble ») | percussions qui pressent : modèle de la dernière minute (plus tard) | [V] |
| Ce qu'on ne prend pas | l'électro rapide de Payday (elle couvrirait les pas et casserait le funk) ; l'orchestre seul ; la synthwave | [A] |

**Interdits** [A] : jamais une mélodie existante ; jamais un nom d'artiste, d'œuvre ou de jeu dans une commande (on décrit le style ; un tutoriel sur l'outil conseille la même chose (p)).

### 2c. Ce qui reste constant partout

1. **Même formation** [A] : batterie hip-hop sèche ; basse électrique funk jouée aux doigts ; guitare funk claire (avec ou sans wah, un effet qui fait « oua-oua ») ; piano électrique (son du Rhodes) ; section de cuivres (deux trompettes, trombone, saxophone ténor). Renfort cinéma : cordes, grosses percussions, cors. Aucun autre instrument vedette.
2. **Même tempo** : **92 battements par minute** (BPM), en 4 temps ; les morceaux calmes en « demi-tempo » (même grille, sensation de 46). Une mesure dure 2,609 s ; toutes les boucles font un multiple de **4 mesures (10,43 s)** : 16 mesures = 41,74 s, 32 mesures = 83,48 s. L'outil de génération tient un tempo demandé [V doc de l'outil].
3. **Même couleur** (corrigé d'après les mesures du 16/11, « 0 bis ») : tonalité (note « maison » du morceau) de **sol mineur** pour tout ce qui reste à faire. **L'accord-signal « Point Chaud »** : **la – ré – fa dièse** (ré majeur), celui du flash info validé ; il crée une attente. Trois usages : (1) **alerte** = l'accord-signal seul, sans suite (flash info, menace, convoi) ; (2) **mauvaise nouvelle pour soi** = descente ré – si bémol – sol (on retombe en sol mineur) ; (3) **bonne nouvelle** = l'accord-signal puis l'arrivée en **sol majeur** (sol – si – ré, comme « partie trouvée »). Raison de garder cette couleur [V Bruitparif + mesure] : la sirène deux-tons de la police française joue **la (435 Hz) puis ré (580 Hz)**, deux des trois notes de l'accord-signal ; la musique et la sirène de la ville vont ensemble. L'outil de génération suit une tonalité demandée mais pas toujours les notes une à une : chaque prise est donc **mesurée** (tonalité dans la famille de sol) avant d'être gardée.

**Deux règles de sécurité en plus**
- **Téléphone** [A, d'après [P]] : le cœur de chaque morceau tient entre 300 Hz et 4 kHz (les cuivres, la guitare et le piano y sont) ; la basse a des harmoniques (doublée à l'octave ou légèrement saturée), jamais de coup fait seulement de graves. Contrôle avec `Tools/son/analyse_son.py` : ~~part « grave » sous 35 %, « médium » au-dessus de 20 %~~ **seuil corrigé le 16/11 d'après les morceaux validés : écarter au-dessus de 75 % de graves (20-120 Hz)** (voir « 0 bis », point 7).
- **Aucune voix** : chaque commande dit « instrumental only, no vocals » ; sans ces mots, l'outil met des paroles par défaut [V doc de l'outil].
- **Signaux de partie** : peu d'aigus brillants (pas de grande cymbale) ; les pas et les douilles vivent dans les aigus (étude d'hier) [A].

### 2d. Le socle de commande (à coller avant chaque description de morceau)

> Instrumental only, no vocals, no choir, no spoken words. Cinematic heist funk, 92 BPM, 4/4, G minor. Dry boom-bap hip-hop drum kit, fingered funk electric bass, clean funk guitar, Rhodes-style electric piano, tight brass section (two trumpets, trombone, tenor sax). Punchy midrange that stays clear on phone speakers; bass with audible upper harmonics; no sub-bass-only hits.

L'outil de musique ne fait pas moins de **3 s** [V doc] : un signal de 2 s se génère à 3 s puis se coupe.

### 2e. Tous les morceaux, moment par moment

| N° | Titre de travail | Moment | Durée | Boucle | Tempo | Ambiance | État |
| --- | --- | --- | --- | --- | --- | --- | --- |
| M01 | LOGO | écran de démarrage (logo POINT CHAUD, 2 s) | 2 à 3 s | non | 92 | le motif seul, net | **à faire** |
| M02 | SALON (= thème) | écran titre, salon, préparation, recherche de partie | 41,74 s (16 mesures) | oui | 92 | groove « braquage » malin | **fait** (essai 45 s validé) : couper la boucle à 16 mesures |
| M03 | PARTIE_TROUVEE | partie trouvée (joue même fenêtre réduite) | 3 s | non | — | montée de cuivres, coup final | **fait** (seul fichier gardé de la 1re série) |
| M04 | CHARGEMENT | entrée en partie (avec les cinématiques de début de camp, 12 s) et retour au salon | 45 s (boucle 41,74 s + fondu) | oui | 92 | tension douce qui monte | **fait** (v3) |
| M05 | OUVERTURE (« action ») | cinématique d'ouverture (28 s) | 30 s | non | à mesurer | cordes, grosse batterie, cuivres | **fait** (v2) |
| M06 | DEPART | mise en place, finit pile au « GO » | 12 s | non | à mesurer | montée qui finit sur un coup | **fait** (v2) |
| M07 | SIG_INFO | flash info ordinaire (extraction, yacht, fourgon, novices…) | 4 s, et une coupe de 2 s | non | — | trois coups de cuivres | **fait** (v2) ; faire la coupe de 2 s |
| M08 | SIG_RENFORT | SWAT et armée, côté police | 4 s | non | 92 | sûr de lui, majeur | **à faire** |
| M09 | SIG_MENACE | SWAT et armée, côté voleurs | 4 s | non | 92 | sombre, grave | **à faire** |
| M10 | SIG_CONVOI | dernier convoi (40:00) | 4 s | non | 92 | « dernière chance » | **à faire** |
| M11 | SIG_BOUCLAGE | bouclage (43:00 et 44:00) | 4 s | non | 92 | militaire, froid | **à faire** |
| M12 | SIG_ALERTE | police seule : alarme, brouillage, panne suspecte | 2 s | non | 92 | bref, discret | **à faire** |
| M13 | SIG_FIN | fin de partie (45:00), pour tous | 4 s | non | 92 | accord final | **à faire** |
| M14 | VIE_PERDUE | le joueur seul : mort ou arrêté | 2 s | non | — | résigné, doux | **à faire** |
| M15 | EXTRAIT | le joueur seul : extraction réussie | 3 à 4 s | non | 92 | fier, majeur | **à faire** |
| M16 | ELIMINE | le joueur seul : dernière vie perdue | 3 s | non | — | sombre, s'éteint | **à faire** |
| M17 | REUSSITE | victoire de son camp (aussi la cinématique de victoire, 8 s) | 10 s | non | 92 | fête funk | **fait** (v3) |
| M18 | ECHEC | défaite ou égalité (aussi la cinématique de défaite) | 10 s | non | 92 | funk triste | **fait** (v3) |
| M19 | RESULTATS | écran de résultats | 41,74 s | oui | 92 (demi-tempo) | calme, fin de nuit | **à faire** |
| M20 | SALON_LONG | salon en version longue A/B | 83,48 s | oui | 92 | comme M02 | plus tard (crédits) |
| M21 | SALON_POLICE | salon quand on joue policier | 41,74 s | oui | 92 | plus carré | plus tard |
| M22 | DERNIERE_MINUTE | 44:00 à 45:00, 4 couches de 15 s | 60 s | couches | 92 | pulsation sans mélodie | plus tard, réglable à 0, essai du créateur |
| M23 | RADIO | radio des voitures | — | — | — | — | hors V1 (règle du créateur) |

- Les fichiers de la première série du 15/11 (`J_SWAT_4s`, `J_ARMEE_4s`, `J_ARRETE_3s`, `J_ELIMINE_3s`, `J_EXTRACTION_REUSSIE_4s`, `J_FIN_PARTIE_4s`, `MU_*`) ont été refusés : ils ne servent pas.
- **Pourquoi des flash info de 2 s et de 4 s** [A] : le dossier 07 prévoit 1 à 3 s ; le signal validé fait 4 s. On garde 4 s pour les 6 bascules rares (SWAT, armée, convoi, bouclage, fin) et la coupe de 2 s pour les annonces fréquentes : la partie reste silencieuse.
- **Le menu n'a qu'une boucle (M02) jusqu'à la version longue** [A] : économie de crédits ; le titre et le salon s'enchaînent sans coupure.

**Commandes des morceaux à faire** (après le socle 2d) :
(Commandes corrigées le 16/11 après la mesure : maison en sol mineur, accord-signal de ré majeur.)
- **M01** : A 3-second sonic logo: three short staccato brass hits rising A, D, F-sharp (a D major chord), resolving on a held G minor chord with soft Rhodes, short cymbal swell, clean stop.
- **M08** : A 4-second brass sting: three rising brass hits A, D, F-sharp, then a bright full G major chord, confident, crisp snare roll, short string rise.
- **M09** : A 4-second threat sting in G minor: trombones and tuba play F-sharp, D, A descending over a low D pedal, one heavy cinematic drum hit under each note, low strings swelling, ends dark and unresolved.
- **M10** : A 4-second "last chance" sting: three rising brass hits A, D, F-sharp over a driving funk bass ostinato in G minor and tight hip-hop drums, rising string tremolo, ends on an open unresolved D chord.
- **M11** : A 4-second lockdown sting: military snare roll, low horns hit the note D three times then a cold G minor chord, heavy drum hit on the last note, no reverb tail.
- **M12** : A 3-second alert sting, very short and quiet: two muted trumpet stabs A then D with a dry rimshot, no cymbals, stops immediately.
- **M13** : A 4-second final sting: band and strings play three rising hits A, D, F-sharp, then a big held G minor chord with a final drum hit and a clean cut-off.
- **M14** : A 3-second soft personal sting in G minor: one muted trumpet plays D, B-flat, G descending, slow and resigned, over a single Rhodes G minor chord, quiet fade.
- **M15** : A 4-second victory sting in G major: punchy brass fanfare rising D, G, B, funk guitar lick and drum fill, proud and bright, clean ending.
- **M16** : A 3-second elimination sting in G minor: low trombone plays D, B-flat, G descending over a dark Rhodes G minor chord and a soft bass drum, fading to silence.
- **M19** : A calm seamless loop of exactly 16 bars in half-time feel: Rhodes chords, warm fingered bass, brushed hip-hop drums, gentle wah guitar, the three-note brass motif played softly once every 8 bars, late-night mood.
- **M20** : Seamless loop of exactly 32 bars of the lobby groove, A section then B section where the brass states the three-note motif; same instruments, same groove.
- **M21** : Same lobby groove but straighter and tighter: marching snare ghost notes, staccato brass, less wah guitar, disciplined and confident.
- **M22** : Four stackable 15-second layers with no melody, each looping on bar lines: (1) low pulse kick and bass ostinato, (2) tight hip-hop drums, (3) string ostinato, (4) brass hits on the three-note motif.

## 3. Les bruitages inspirés de la vraie vie

**Règles communes**
- **D'où vient le son** [A] : (1) les packs du créateur, déjà dans le projet (portes, outils, papiers, radio, pas, voitures, armes, ambiances de ville) ; (2) **Sonniss GDC** (vrais enregistrements gratuits, usage commercial, sans mention de l'auteur pour les bundles passés ; licence 2024 : interdit de s'en servir pour entraîner une IA) [V] : le créateur l'installe (16/11) ; (3) la **génération** (bruitages de 0,1 à 30 s, boucle possible, WAV 48 kHz seulement hors boucle) [V doc de l'outil]. La règle « 3 assets avant de créer » est tenue par famille : le créateur a tranché le 16/11 (Sonniss pour le corps, génération pour l'alarme et le carillon, « ne pas attendre mon accord »).
- **Aucun mot, aucun cri** ; les souffles du corps restent (dossier 07 B9). Foules lointaines sans paroles compréhensibles seulement, comme celles déjà dans les ambiances [A].
- **Socle des commandes de bruitage** (à coller devant) : « Realistic recording, no music, no voice, no words. »
- **Portée** = distance où le son s'éteint (colonne `portee_m` des tables). Tous ces sons sont **mono** (une seule piste, placée dans le monde) sauf mention.
- « Vérifier le pack » = ne le faire que si le pack du créateur ne l'a pas (on ne fouille pas ses fichiers : on écoute dans Unreal ce qui est déjà importé).

### 3a. Priorité 1 : un joueur complet (jalon J1 : corps, gilet, à terre, menottes, voiture volée, moteur cassé)

| N° | Clé | Repère de la vie réelle | Source | Durée | Boucle | Portée | Commande (anglais) |
| --- | --- | --- | --- | --- | --- | --- | --- |
| B01 | CORPS.CHUTE | un adulte équipé qui s'effondre sur le bitume | Sonniss | 0,8 s | non | 15 m | Adult body collapsing onto asphalt, clothing rustle and gear rattle, heavy thud, close and dry. |
| B02 | GILET.IMPACT | balle dans la plaque d'un gilet pare-balles : coup sec et mat | Sonniss, sinon génération | 0,3 s | non | 20 m | Bullet hitting a ceramic armor plate in a tactical vest, sharp dull crack with a short metallic ring. |
| B03 | GILET.BRISE | la plaque se fend | génération | 0,6 s | non | 25 m | Ceramic armor plate cracking and breaking inside a vest under a bullet impact, crunchy break, small debris. |
| B04 | CORPS.IMPACT | balle dans le corps à travers les vêtements | vérifier le pack d'armes, sinon Sonniss | 0,2 s | non | 20 m | Bullet impact on a human body through clothing, short dull thud. |
| B05 | CORPS.ESSOUFFLE | respiration après un sprint | génération | 4 s | oui | soi seul | Heavy breathing of an out-of-breath adult after sprinting, exhales only, no voice, seamless loop. |
| B06 | CORPS.VIE_BASSE | respiration lente d'un blessé (aucun battement de cœur : dossier 07) | génération | 4 s | oui | soi seul | Slow strained breathing of an injured adult, quiet exhales, no groans, seamless loop. |
| B07 | CORPS.PLAQUAGE | deux personnes plaquées au sol | Sonniss | 1 s | non | 20 m | Two people tackled onto pavement, body thumps, clothing scuffs, gear clatter. |
| B08 | MENOTTES.CLIQUET | menottes en acier qu'on serre : crans rapides (joué en boucle pendant les 8 s) | Sonniss, sinon génération | 1,5 s | oui | 10 m | Steel police handcuffs ratcheting closed around a wrist, quick metallic clicks, close-up, seamless loop. |
| B09 | MENOTTES.FERMEES | double verrouillage, clic net (remplace la clé à douille actuelle) | génération | 0,4 s | non | 10 m | Handcuffs locking with a final solid metallic click and a short chain jingle. |
| B10 | MENOTTES.OUVERTES | délivrance : petite clé dans la serrure, menotte qui s'ouvre | génération | 1,2 s | non | 10 m | Small handcuff key turning in the lock, then the cuff swinging open with a chain jingle. |
| B11 | SAC.ZIP | fermeture éclair d'un sac de sport en toile | Sonniss | 0,8 s | non | 8 m | Zipper of a canvas duffel bag pulled closed quickly, close. |
| B12 | BILLETS.LIASSE | liasse de billets fourrée dans le sac | génération | 0,7 s | non | 5 m | Bundle of paper banknotes grabbed and stuffed into a bag, crisp paper flutter, close. |
| B13 | BIJOUX.SAC | colliers et montres jetés dans un sac | génération | 0,8 s | non | 5 m | Handful of gold necklaces and watches dropped into a fabric bag, small metallic jingles. |
| B14 | VOITURE.VITRE | vitre latérale cassée pour voler : le verre trempé éclate en grains | Sonniss | 1,2 s | non | 60 m | Car side window smashed with a tool, tempered glass bursting into small pieces, outdoor. |
| B15 | VOITURE.ALARME | alarme d'une voiture garée : tons électroniques qui alternent | génération | 6 s | oui | 150 m | Parked car alarm, electronic warbling siren tones cycling, outdoor street, seamless loop. |
| B16 | VOITURE.MOTEUR_CASSE | moteur qui tousse, a des ratés et cale | vérifier le pack voitures, sinon génération | 2,5 s | non | 60 m | Car engine sputtering, misfiring and stalling to a stop, metallic knock, outdoor. |
| B17 | VOITURE.PNEU_ECLATE | pneu qui éclate sur une herse | Sonniss | 0,6 s | non | 80 m | Car tire bursting on a spike strip, loud pop then flapping rubber. |
| B18 | VOITURE.IMPACT_BALLE | balle dans une portière | vérifier le pack d'armes | 0,2 s | non | 40 m | Bullet striking a car door, sharp metallic punch. |
| B19 | ARME.PASSAGE_BALLE | balle qui passe tout près : claquement et sifflement | vérifier le pack d'armes | 0,3 s | non | 3 m autour de la trajectoire | Supersonic bullet passing very close, sharp crack and whizz. |
| B20 | ARME.TIR_LOINTAIN | tir lointain qui résonne entre les immeubles | vérifier le pack d'armes | 2 s | non | 600 m | Distant rifle shot echoing between city buildings, far away, slapback reflections. |
| B21 | ARME.DOUILLES | douilles qui tombent (béton, métal, bois) | vérifier le pack d'armes | 0,5 s | non | 5 m | Brass bullet casings dropping and bouncing on concrete. |

- **À terre** : pas de fichier ; c'est un réglage de mélange (la ville étouffée : filtre qui retire les aigus et -6 dB, 4h) [A].
- **Mort** : pas de « dernier souffle » (trop proche d'une voix) ; la chute B01 et le signal M14 suffisent [A].

### 3b. Priorité 2 : la première partie complète (jalon J2 : lanceur, flash info, supérette piégée, extraction, fin)

| N° | Clé | Repère de la vie réelle | Source | Durée | Boucle | Portée | Commande (anglais) |
| --- | --- | --- | --- | --- | --- | --- | --- |
| B22 | UI.ONGLET | changer d'onglet : petit déclic sec (stéréo, menus) | génération | 0,1 s | non | — | Short soft click of a sliding tab in a sleek menu, crisp, no reverb. |
| B23 | UI.CURSEUR | cran d'un curseur de réglage (stéréo) | génération | 0,05 s | non | — | Tiny tick of a slider notch, soft plastic click. |
| B24 | UI.EQUIPER | s'équiper au salon : cuir et métal (stéréo) | génération | 0,5 s | non | — | Leather holster strap and metal buckle snapping into place, close. |
| B25 | COMMERCE.CARILLON | carillon électronique deux notes d'une boutique | génération | 1,5 s | non | 25 m | **fait** (v3) |
| B26 | ALARME.N1 | sonnerie d'alarme de commerce ; en vrai : 105 dB, 3 min au plus dans plusieurs arrêtés locaux (Paris) | génération | boucle | oui | 150 m | **fait** (v3) |
| B27 | ALARME.SILENCIEUSE_BIP | petit bip piézo du boîtier quand le caissier appuie | génération | 0,15 s | non | 2 m | Single tiny piezo beep from a wall security keypad, close, quiet. |
| B28 | COMMERCE.PORTE_VITREE | porte vitrée de boutique et son ferme-porte | vérifier le pack (portes), sinon Sonniss | 1,5 s | non | 15 m | Glass shop door opening and swinging shut on a hydraulic closer, glass rattling in its aluminum frame. |
| B29 | COMMERCE.VITRINE | vitrine qui éclate et pleut sur le carrelage | Sonniss | 2 s | non | 80 m | Large shop window shattering, heavy glass shards raining onto a tiled floor. |
| B30 | RIDEAU.METAL | rideau de fer d'un commerce qu'on baisse (les lignes `RIDEAU.*` n'ont aucun son aujourd'hui) | Sonniss | 4 s | non | 40 m | Metal roller shutter of a small shop pulled down, rattling slats, final clang. |
| B31 | PIEGE.LASER | bourdon électrique d'une barrière laser | génération | 3 s | oui | 6 m | Low electric hum of a security laser emitter, steady, seamless loop. |
| B32 | PIEGE.CAMERA | petit moteur d'une caméra de surveillance qui pivote | génération | 1,2 s | non | 8 m | Small servo motor of a security camera panning, soft whir and stop. |
| B33 | PIEGE.COUPE | déclic, puis le bourdon qui cesse | génération | 0,6 s | non | 4 m | Electrical relay click followed by a hum powering down. |
| B34 | POLICIER.SIFFLET | sifflet de policier (sifflet à bille), deux coups brefs | Sonniss, sinon génération | 0,8 s | non | 40 m | Police pea whistle, two short sharp blasts, outdoor street. |
| B35 | RADIO.BIP | bip de fin d'émission d'un poste radio, sans voix | génération | 0,3 s | non | 3 m | Short two-way radio talk-permit chirp followed by a squelch tail. |
| B36 | SIRENE.DEUX_TONS | deux-tons de la police française : 435 puis 580 Hz, 50 à 60 cycles par minute | existe (synthèse, `SonsVoitures_Reglages.csv`) | — | oui | 600 m | écoute de contrôle seulement |
| B37 | GYROPHARE | dans la vraie vie, un gyrophare ne fait aucun bruit | — | — | — | — | rien à faire |
| B38 | CONVOI.MOTEUR | fourgon blindé diesel au ralenti | vérifier le pack voitures, sinon Sonniss | 6 s | oui | 100 m | Armored van diesel engine idling, heavy and steady, outdoor, seamless loop. |
| B39 | CONVOI.PORTE | porte latérale coulissante d'un fourgon | Sonniss | 1,2 s | non | 20 m | Sliding side door of a van slammed shut, heavy metal thud. |
| B40 | VILLE.CLOCHES | cloches d'église : heures et angélus de 7 h, 12 h et 19 h ([P] usage courant) | `CLOCHE` existe ; sinon Sonniss | 8 à 20 s | non | 600 m | Village church bells ringing the hour, outdoor, distant. |
| B41 | VILLE.SCOOTER | scooter 50 cm³ deux-temps qui passe | Sonniss (`PONC_MOTO` existe : ajouter des variantes) | 5 s | non | 150 m | Small two-stroke 50cc scooter passing by on a city street, buzzing engine. |
| B42 | VILLE.PIGEONS | pigeons qui s'envolent d'un coup après un tir | Sonniss | 2 s | non | 30 m | Flock of pigeons taking off at once, loud wing flaps, outdoor. |
| B43 | PAS.CARRELAGE | pas sur le carrelage d'une supérette | Sonniss | 8 variantes | non | 15 m | Single footstep of a sneaker on a tiled shop floor. |
| B44 | PAS.VERRE | pas sur des débris de vitrine | Sonniss | 6 variantes | non | 20 m | Single footstep crunching on broken glass. |
| B45 | PAS.FLAQUE | pas dans une flaque (pluie) | Sonniss | 6 variantes | non | 15 m | Single footstep splashing in a shallow puddle on pavement. |

- Les pigeons (B42) se branchent sur `SignalerBruitFort`, qui n'est appelé aujourd'hui que par l'ambiance (dossier 07 d) : le tir doit l'appeler.

### 3c. Priorité 3 : le reste (jalons J3 et suivants)

| N° | Clé | Repère de la vie réelle | Source | Durée | Boucle | Portée | Commande (anglais) |
| --- | --- | --- | --- | --- | --- | --- | --- |
| B46 | ALARME.N2 | sirène électronique de boutique (bijouterie) | génération | boucle | oui | 200 m | Electronic shop intrusion siren, rising and falling whoop, loud, seamless loop. |
| B47 | ALARME.N3 | sonnerie de banque : timbre électrique qui frappe une cloche | Sonniss, sinon génération | boucle | oui | 300 m | Old electric alarm bell ringing continuously on a bank facade, metallic clatter, seamless loop. |
| B48 | VITRINE.BLINDEE | verre feuilleté qui étoile sans tomber | génération | 1 s | non | 40 m | Laminated security glass struck hard, cracking into a web without falling. |
| B49 | COFFRE.PORTE | porte de coffre-fort qui pivote, volant de commande | Sonniss | 4 s | non | 30 m | Heavy bank vault door wheel turning, bolts retracting, massive door swinging open. |
| B50 | COFFRE.MINUTERIE | bip de minuterie, une fois par seconde | génération | 0,1 s | non | 10 m | Single short electronic timer beep. |
| B51 | PERCEUSE.CAROTTEUSE | vraie perceuse de coffre (remplace la clé à chocs) | Sonniss | 4 s | oui | 60 m | Heavy core drill grinding into steel, steady high-pitched whine, seamless loop. |
| B52 | BIJOUX.PRESENTOIR | plateau de velours, montres qu'on ramasse | génération | 0,8 s | non | 5 m | Velvet jewelry tray pulled out, watches and rings picked up, soft clinks. |
| B53 | SWAT.BELIER | porte enfoncée au bélier | Sonniss | 1,5 s | non | 80 m | Police battering ram smashing a wooden door open, splintering wood. |
| B54 | SWAT.GRENADE | grenade assourdissante, puis sifflement d'oreilles (réglage de mélange) | Sonniss | 2 s | non | 120 m | Stun grenade detonating indoors, sharp loud bang. |
| B55 | ARMEE.CAMION | camion militaire diesel | Sonniss | 6 s | oui | 200 m | Military truck diesel engine idling, heavy, seamless loop. |
| B56 | HELICO.ROTOR | hélicoptère au-dessus de la ville | Sonniss | 8 s | oui | 800 m | Helicopter hovering above a city, rotor thump, seamless loop. |
| B57 | RADAR.BIP | bip du boîtier radar (entendu par son porteur) | génération | 0,2 s | non | 3 m | Short electronic scanner ping, clean. |
| B58 | YACHT.CORNE | corne d'un grand bateau au port | Sonniss | 3 s | non | 1 000 m | Large ship horn blowing in a harbor, deep and long. |
| B59 | VILLE.TERRASSE | terrasse de café : tasses, cuillères, percolateur, sans paroles | Sonniss | 30 s | oui | 25 m | Cafe terrace ambience, cups and spoons, espresso machine hiss, no voices, seamless loop. |
| B60 | VILLE.MARCHE | marché : cagettes, bâches, chariots, sans paroles distinctes | Sonniss | 30 s | oui | 40 m | Open-air market setup, wooden crates, tarps flapping, cart wheels, no voices, seamless loop. |
| B61 | PORT.DRISSES | drisses qui tintent contre les mâts des voiliers | Sonniss | 30 s | oui | 60 m | Sailboat halyards clinking against metal masts in the wind, marina, seamless loop. |
| B62 | PORT.GOELANDS | cris de goélands | Sonniss | 3 s | non | 150 m | Seagulls calling over a harbor, outdoor. |
| B63 | VILLE.KLAXONS | klaxons lointains dans la circulation | Sonniss | 2 s | non | 300 m | Distant car horns in city traffic. |
| B64 | PAS.MOQUETTE | pas sur la moquette (banque, bijouterie) | Sonniss | 8 variantes | non | 8 m | Single footstep on thick carpet. |
| B65 | PAS.GRAVIER | pas sur le gravier | Sonniss | 8 variantes | non | 20 m | Single footstep on loose gravel. |
| B66 | PAS.HERBE | pas dans l'herbe | Sonniss | 8 variantes | non | 10 m | Single footstep on grass. |

**Comptes** : P1 = 21 sons (dont 6 seulement si les packs ne les ont pas) ; P2 = 24 lignes (2 faits, 2 sans rien à faire, 20 à faire) ; P3 = 21. Total à produire : 62 au plus.

## 4. Règles techniques pour un rendu de premier rang

### 4a. Formats

- **Livrer en WAV 48 kHz, 16 bits** [V Epic + A] : Unreal accepte wav, ogg, flac, aif, opus et mp3, en 16 ou 24 bits ; il range tout en 16 bits et ne « lisse » pas la conversion des 24 bits, donc Epic conseille le 16 bits [V].
- **MP3 seulement si rien d'autre** [A] : l'outil donne la musique en MP3 (44,1 kHz) et les boucles de bruitage en MP3 [V doc de l'outil]. Le MP3 ajoute un court silence au début et à la fin [P] : une boucle MP3 importée telle quelle « saute ». On la convertit en WAV et on coupe ces silences.
- **Mono** pour tout son placé dans le monde (objets, pas des autres, sirènes, alarmes, armes des autres) [P]. **Stéréo** pour la musique, les signaux, l'interface et les lits d'ambiance (fonds continus) [P]. Un son stéréo placé dans le monde demande le réglage « 3D Stereo Spread » et perd 6 dB [V Epic]. Ses propres pas et sa propre arme : mono, avec un « rayon non spatialisé » (près de soi, le son remplit les deux oreilles) [V réglage Epic, usage A].

### 4b. Niveaux sonores

- **Le jeu entier** : Sony (normes ASWG-R001) vise **-24 LUFS ± 2** sur console et **-18 ± 2** sur appareil portable, crête vraie (crête réelle après conversion) **≤ -1 dBTP**, mesurés sur 30 min [V, résumés de seconde main] ; un guide de l'association des sons de jeux (GANG) donne -16 pour le mobile (p). La norme européenne de la télévision (EBU R128) vise -23 ; c'est déjà la cible de nos ambiances (`Ambiances_Reglages.csv`, `cible_lufs -23`) [V projet].
- **Notre cible** [A] : **-23 LUFS sur une partie entière** (mesure de 30 min), crête ≤ -1 dBTP : dans la fourchette Sony et alignée sur l'existant.
- **Par famille** (LUFS-I = volume moyen d'un fichier long ; LUFS-M max = volume le plus fort sur 0,4 s, pour un son court) :

| Famille (Sound Class) | Préparation du fichier | Volume de départ dans le jeu | Sûreté |
| --- | --- | --- | --- |
| Musique des menus | -20 LUFS-I, crête -1 dBTP | 0 dB (seule à jouer, 3 dB au-dessus du jeu moyen) | [A] |
| Signaux de partie | -20 LUFS-M max | -4 dB (sous les tirs proches) | [A] ; dossier 07 B9 |
| Interface des menus | -24 LUFS-M max | -2 dB (environ 6 dB sous la musique) | [A] |
| Armes | crête -1 dBTP | 0 dB : le plus fort du jeu | [P] |
| Corps et pas | -20 LUFS-M max à 1 m | 0 dB, priorité haute (les pas ennemis passent avant) | [P] (Apex) |
| Objets | mesures existantes (`SonsInteraction_Mesures.csv`) | colonne `volume_db` | [V projet] |
| Police et alarmes | -18 LUFS-M max | -2 dB (`sirene_gain_db` existant) | [V projet] + [A] |
| Voitures | existant | existant (`SonsVoitures*.csv`) | [V projet] |
| Ambiance | -23 LUFS-I (déjà fait) | -8 à -17 dB (`Ambiances.csv`) | [V projet] |

- **Mesure** : `Tools/son/analyse_son.py` mesure le niveau moyen et l'équilibre grave/aigu, **pas les LUFS** [V lu] ; pour les LUFS et la crête vraie, le filtre `loudnorm` de ffmpeg suit la norme EBU R128 [P].
- **Écoute « téléphone »** : la plupart des haut-parleurs de téléphone perdent tout sous 100 à 200 Hz (p) ; astuce d'un concepteur sonore : réécouter le mélange à travers un filtre qui coupe sous 200, puis 400, puis 800 Hz [P].

### 4c. Boucles sans clic

1. Couper **sur une fin de mesure** : à 92 BPM, 16 mesures = 41,74 s ; 32 mesures = 83,48 s. L'essai du salon (45 s) se coupe donc à 41,74 s [A, d'après [P]].
2. Caler la coupe sur un **passage par zéro** (l'onde au repos, sinon « clic ») [P].
3. **Queue en tête** : copier la résonance de la fin et la poser sous le début, sinon la boucle « repart à sec » [P].
4. Pour les ambiances générées, l'option « loop » de l'outil donne une boucle sans début ni fin [V].
5. Dans Unreal : son en boucle, et musique réglée sur « Play When Silent » (elle continue même coupée, comme dans le jeu d'exemple d'Epic) [V].
6. Écouter **trois tours de suite dans Unreal**, pas seulement dans le lecteur [P].

### 4d. Variantes contre la répétition

- Sons fréquents : **3 à 5 prises différentes** (jusqu'à 8), jamais deux fois de suite la même, hauteur au hasard d'environ ±4 % et volume de ±1,5 dB [P] ; nos pas utilisent déjà 0,96 à 1,04 (`Pas.csv`) [V projet]. Sons rares : 1 ou 2 prises [P]. Empiler deux couches multiplie les combinaisons (5 × 5 = 25) [V].
- **Combien par son** [A] : pas 8 par sol ; tirs et impacts 4 à 6 ; chute, gilet, plaquage 4 ; cliquet des menottes 4 ; billets, bijoux, sac 3 ; portes 3 ; alarmes, sirènes : 1 boucle ; **signaux musicaux : 1 seule version** (le joueur doit les reconnaître à coup sûr).

### 4e. Familles de volume dans Unreal (« Sound Class »)

Une Sound Class (famille de volume) regroupe des sons pour régler leur volume, leur hauteur et leur filtre d'un coup ; une famille enfant hérite de son parent ; chaque famille a un « bus » de sortie par défaut (Submix, un tuyau de mélange) [V Epic]. **Aujourd'hui notre code n'en utilise aucune** (recherche dans `Source/` : seule la concurrence est créée, table par table) [V lu].

```
Maitre
├── Musique_Menus   → curseur « Musique des menus » (titre, salon, chargements, cinématiques, résultats)
├── Signaux_Partie  → curseur « Musique en partie » (flash info, départ, fin, signaux du joueur ; à 0 rien n'est perdu, tout est écrit)
├── Interface       → curseur « Interface » (clics des menus)
├── Effets          → curseur « Effets »
│   ├── Armes  ├── Corps (pas, souffles, gilet)  ├── Objets  ├── Police_Alarmes  └── Vehicules
├── Ambiance        → curseur « Ambiance »
└── (Chat vocal, plus tard, jalon J5)
```

- **Sound Mix** (réglage de mélange temporaire) [A] : `Mix_ATerre` (Effets et Ambiance : -6 dB et aigus coupés tant qu'on est à terre) ; `Mix_Signal` (Ambiance -6 dB pendant 2 s sous chaque signal : `ducking_signal_db -6`, `ducking_signal_duree_s 2`, dossier 07 f) [V projet].
- **Réglages du joueur** (étude d'hier) : un curseur par famille ; « couper le son quand la fenêtre n'est pas active » éteint d'office ; « partie trouvée » joue toujours.

### 4f. Atténuation selon la distance

- Epic [V] : une zone intérieure à plein volume, puis une zone de baisse ; courbes au choix (« Natural Sound » = entre la logarithmique et l'inverse ; « Linear » par défaut) ; **absorption de l'air** (les aigus disparaissent avec la distance) ; **occlusion** (un mur entre la source et l'oreille étouffe le son) ; « priorité selon la distance ».
- Nos choix [A] : « Natural Sound » pour les sources ponctuelles ; les portées des tables (sirène 600 m, klaxon et voitures 150 m, alarmes 150 / 200 / 300 m) [V projet] ; absorption de l'air partout dehors (un tir à 400 m doit sonner sourd) ; occlusion pour sirènes, alarmes et tirs (derrière les immeubles, plus sourds) [V projet, note de la sirène].

### 4g. Priorité quand trop de sons jouent

- Epic [V] : un réglage de **concurrence** (nombre de sons d'un groupe joués en même temps) fixe un maximum et une règle d'arrêt ; par défaut « le plus lointain, puis le plus vieux » ; un forum conseille « le plus faible » pour les boucles (p). Notre code crée déjà une concurrence par ligne de table (`max_simultanes`) [V lu].
- **Ordre de priorité** (dossier 07 B9) [V projet] : tirs et pas à moins de 30 m ; signaux des flash info ; sirènes et alarmes ; voitures ; ambiance.
- **Maximums** [A] : pas 10, tirs 16, impacts 12, corps 6, sirènes 4, alarmes 3, ponctuels d'ambiance 6, interface 2, signaux 1 (le bandeau garde sa file de 3).

### 4h. Baisse automatique (« ducking ») de l'ambiance sous les tirs

- Deux moyens dans Unreal [V Epic] : (1) un **réglage passif** attaché à une famille, qui s'active seul quand un de ses sons joue (avec un seuil de volume) ; (2) un **compresseur sur le bus Ambiance** commandé par le bus Armes (« Key Source » = un autre bus). Un forum signale un souci qui n'apparaît qu'après l'empaquetage : l'essayer dans le jeu compilé (p).
- Valeurs [A, d'après [P] -6 à -9 dB] : ambiance -6 dB sous un tir proche, montée de la baisse en 20 ms, retour en 1,5 s ; jamais les pas ni les sirènes.

### 4i. Noms des fichiers

- Repères [V] : guide de style Unreal répandu : sons `A_`, Sound Cue `A_…_Cue`, atténuation `ATT_`, mix `Mix_`, concurrence `…_SC`, Sound Class dans un dossier `SoundClasses` ; Epic : `[Type]_[Nom]_[Précision]_[Variante]`. Le projet suit déjà `A_` (`A_Lit_Ville_Tram`) [V projet].
- **Convention** [A] :
  - dans Unreal : `A_<Famille>_<Nom>_<NN>` avec Famille = `Mus`, `Sig`, `UI`, `Amb`, `Com`, `Pol`, `Corps`, `Arm`, `Veh`, `Ville` (ex. `A_Sig_Renfort_01`, `A_Corps_Chute_03`) ; MetaSound `MSS_<Nom>` ; atténuation `ATT_<portée>m` (ex. `ATT_150m`) ;
  - sur le disque : `<FAMILLE>_<NOM>_<NN>_<durée>s[_boucle].wav` (ex. `SIG_MENACE_01_4s.wav`, `ALARME_N1_01_6s_boucle.wav`) ;
  - dans les tables : la clé en capitales avec un point, comme aujourd'hui (`ALARME.N1`, `MENOTTES.CLIQUET`).

## 5. L'ordre de mise en place

Le code se branche par la file d'Unreal et respecte le gel du socle (jusqu'au 21/11) ; la **fabrication des fichiers** n'attend rien.

| Étape | Quoi | Attend quoi | Sons | Heures |
| --- | --- | --- | --- | --- |
| 0 | Mesurer les 8 morceaux validés (tempo, tonalité, LUFS) : **FAIT le 16/11, voir « 0 bis »** ; reste : couper les boucles du salon et du chargement à 16 mesures, coupe de 2 s du flash info (à faire à la conversion en WAV pour le jeu) | rien | 0 nouveau | 1,5 |
| 1 | Structure : Sound Classes, bus, `Mix_Signal`, `Mix_ATerre`, curseurs des réglages | file d'Unreal | 0 | 4 |
| 2 | **Sans attendre** : clics des menus dans le pack de menus (Blueprints : `git lfs lock` avant) ; salon, partie trouvée, chargement, départ, réussite, échec dans le salon actuel ; **carillon** (ligne `COMMERCE.CARILLON` de `SonsInteraction.csv` sur la porte de la supérette) ; **alarme N1** (ligne `ALARME.N1`, déclenchée par une commande console en attendant le piège 04.3) ; **flash info** (commande console d'essai, puis bandeau 07.7) | rien (alarme : piège 04.3 pour le vrai déclencheur) | 14 déjà faits | 4 |
| 3 | Bruitages P1 (corps, gilet, menottes, sac, voiture) | fabrication : rien ; branchement : 02.5, 02.6, 02.11 à 02.14, 08.6 à 08.10 | 21 au plus | 7 + 3 |
| 4 | Morceaux à faire (logo, 6 signaux, 3 signaux du joueur, résultats) | branchement : 07.7 annonces, 01.9 fin et bouclage, 01.10 éliminé, 06.8 écrans de fin | 11 | 6 |
| 5 | Bruitages P2 (supérette, pièges, police, convoi, ville, pas) | 04.3 à 04.5, 01.7, 01.8, 08.1 | 20 | 8 + 3 |
| 6 | Réglage du mélange sur une partie entière : mesure (-23 LUFS), écoute au téléphone, essai du créateur noté sur 20 | 01.17 (partie de 45 min) | 0 | 4 |
| 7 | Priorité 3 et « plus tard » (bijouterie, banque, forces, ville riche, salon long, salon police, dernière minute) | jalons J3 et suivants | 21 + 3 | 12 |
| | **Total** | | **≈ 76 fichiers** | **≈ 52 h** |

- **Crédits de génération** [V journal + doc] : la musique a coûté environ **15 crédits par seconde générée** (900 crédits pour deux prises de 30 s) ; les bruitages coûtent **40 crédits par seconde** quand la durée est imposée. Estimation [A] : morceaux à faire ≈ 82 s × 2 prises ≈ 2 500 crédits ; bruitages générés de P1 et P2 ≈ 25 sons × 1,5 s × 2 prises ≈ 3 000 crédits ; **≈ 5 500 sur les ≈ 12 900 restants** (journal du 16/11, à relire au compteur avant chaque lot ; jamais de dépassement). La priorité 3 attend le mois suivant.
- **Toujours deux prises**, mesurées, la meilleure gardée ; trois morceaux au plus par envoi au créateur (règle du chef, journal).
- **Signaux en partie** : déclenchés par le serveur à la seconde du bandeau, jamais avant (dossier 07) ; le départ (12 s) commence 12 s avant l'heure du « GO » envoyée par le serveur (si le chargement finit tard, il démarre au bon endroit du fichier) [A]. Dans les menus, « partie trouvée » peut se caler sur le temps suivant du salon avec Quartz (horloge musicale d'Unreal, « Play Quantized ») [V Epic].

## 6. Sources

**Jeux**
- GTA V : https://en.wikipedia.org/wiki/Music_of_Grand_Theft_Auto_V · https://factmag.com/2015/05/02/alchemist-and-oh-no-talk-grand-theft-auto · recherche à 3 étoiles : https://gta.wiki/wiki/Wanted_Level_in_GTA_V
- Payday : https://en.wikipedia.org/wiki/Simon_Viklund · https://gameranx.com/features/id/16480/article/payday-2-interview-with-simon-viklund-a-smoother-operation/ · phases (fans) : https://tvtropes.org/pmwiki/pmwiki.php/AwesomeMusic/PAYDAY2 · https://payday.fandom.com/wiki/PAYDAY_3_Official_Soundtrack · https://www.paydaythegame.com/news/payday3/2024/03/medicbag-update6/
- Mafia : https://www.pushsquare.com/news/2020/09/interview_talking_about_the_operatic_soundtrack_of_mafia_definitive_edition_with_composer_jesse_harlin · https://www.wshu.org/culture/2020-10-09/jesse-harlin-puts-a-little-of-the-old-world-in-his-mafia-definitive-edition-soundtrack
- Watch Dogs : https://www.invada.co.uk/products/watch_dogs-soundtrack-by-brian-reitzell-180gram-heavyweight-black-vinyl-lp · https://www.rollingstone.com/culture/culture-news/scottish-producer-hudson-mohawke-on-his-watch-dogs-2-soundtrack-105419/
- Sleeping Dogs : https://www.gamespot.com/articles/postmortem-making-kung-fu-right-in-sleeping-dogs/1100-6391774/
- Saints Row : https://vaguely-offensive.com/music/malcolm-kirby-jr-saints-row-the-third-score/
- Need for Speed : https://music.mxdwn.com/2019/11/06/news/mxdwn-premiere-pedro-bromfman-releases-thrilling-new-electronic-song-cop-trouble-from-need-for-speed-heat-original-soundtrack/ · https://ea.com/games/need-for-speed/need-for-speed-unbound/about/music-artists
- The Finals : https://thefinals.wiki/wiki/Meet_The_Makers%CB%90_Audio · https://www.thefinals.wiki/wiki/Soundtrack
- ARC Raiders : https://maintitles.net/reviews/arc-raiders-and-expansion/ · https://arcraiders.com/de/news/first-ost-release
- Hunt : https://vgmdb.net/album/140763 · https://betweenmusicandgaming.substack.com/p/hunt-showdown-and-the-port-sulphur
- Warzone : https://uproxx.com/gaming/call-of-duty-composer-sarah-schachner-modern-warfare · https://www.asoundeffect.com/call-of-duty-warzone-sound
- Fortnite : https://comicbook.com/gaming/news/fortnite-season-3-new-score-logan-justice-league · https://flickeringmyth.com/exclusive-interview-composer-cris-velasco-talks-darksiders-iii-fortnite-and-video-game-immersion
- Valorant : https://africa.espn.com/esports/story/_/id/29172151/how-made-valorant-industrial-electronic-beats-set-right-tone
- Rainbow Six : https://rainbowsix.fandom.com/wiki/Rainbow_Six_Siege:_Original_Soundtrack
- Quand la musique joue (16 jeux) : `TASKS/RECHERCHE-musique-1511.md` et ses sources.

**Films**
- *Ocean's Eleven* : https://en.wikipedia.org/wiki/Ocean%27s_Eleven_(soundtrack) · https://www.filmtracks.com/titles/oceans_eleven.html
- *Lupin* : https://www.netflix.com/tudum/articles/lupin-soundtrack-music-composer
- *Mélodie en sous-sol* : https://www.filmsdefrance.com/review/melodie-en-sous-sol-1963.html · https://www.unifrance.org/film/150/melodie-en-sous-sol

**Principes**
- Couches et enchaînements : https://blog.audiokinetic.com/how-to-use-interactive-music-to-score-gameplay/ · https://www.gamedeveloper.com/blogs/pure-vertical-layering-for-game-music-composers-from-spyder-to-sackboy-gdc-2021-
- Leitmotiv : https://gamedeveloper.com/audio/an-examination-of-leitmotifs-and-their-use-to-shape-narrative-in-undertale---part-1-of-2
- Boucles : https://bugnet.io/blog/how-to-loop-game-music-without-pops · https://creatorsoundspro.com/looping-audio-seamlessly-a-practical-guide-for-game-developers-video-editors
- Identité sonore : https://creativebrief.com/bite/playing-around-sounds-branding-lessons-video-game-industry
- Variantes : https://violetrecording.com/sound-design-for-video-games/ · https://gamedeveloper.com/audio/the-power-of-pitch-shifting · https://asoundeffect.com/game-audio-immersion/
- Mélange et baisse automatique : https://bugnet.io/blog/how-to-mix-game-audio-so-nothing-drowns-out · Apex : https://www.ea.com/games/apex-legends/apex-legends/news/showdown-audio-update

**Unreal (Epic)**
- Import : https://dev.epicgames.com/documentation/en-us/unreal-engine/importing-audio-files
- Sound Classes : https://dev.epicgames.com/documentation/unreal-engine/sound-classes-in-unreal-engine
- Atténuation : https://dev.epicgames.com/documentation/en-us/unreal-engine/sound-attenuation-in-unreal-engine
- Concurrence : https://dev.epicgames.com/documentation/unreal-engine/sound-concurrency-reference-guide · https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/SoundConcurrencySettings
- Compresseur de bus (« Key Source ») : https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/AudioMixer/FSubmixEffectDynamicsProcessorSe-
- Quartz : https://dev.epicgames.com/documentation/unreal-engine/overview-of-quartz-in-unreal-engine
- Jeu d'exemple Parrot : https://dev.epicgames.com/documentation/unreal-engine/unreal-engine-audio-implementation-in-parrot
- Noms : https://dev.epicgames.com/documentation/en-us/unreal-engine/recommended-asset-naming-conventions-in-unreal-engine-projects · https://github.com/Allar/ue5-style-guide

**Niveaux, téléphone, outils**
- Sony ASWG-R001 (résumé) : https://youlean.co/?p=26839 · GANG : https://www.audiogang.org/wp-content/uploads/2015/04/IESD-Mix-Ref-Levels-v03.02.pdf
- Basses au téléphone : https://blog.landr.com/make-bass-audible-phone-speakers · https://www.audiokinetic.com/en/loudness-and-frequency-response-on-popular-smart-phones/
- ffmpeg `loudnorm` : https://ffmpeg.org/ffmpeg-filters.html#loudnorm
- Sonniss : https://rekkerd.org/sonniss-releases-gdc-2026-game-audio-bundle/ · https://bedroomproducersblog.com/2024/06/27/sonniss-gdc-2024/
- Outil de génération : https://elevenlabs.io/docs/overview/capabilities/sound-effects · https://elevenlabs.io/docs/overview/capabilities/music · https://elevenlabs.io/docs/overview/capabilities/music/best-practices

**Vraie vie**
- Sirènes (Bruitparif) : https://www.bruitparif.fr/pages/Actualites/2021-12-15%20Documentation%20du%20bruit%20des%20sir%C3%A8nes%20des%20v%C3%A9hicules%20prioritaires/ · https://bruitparif.fr/pages/En-tete/400%20Nos%20publications/700%20Rapports%20d'%C3%A9tude/2023-03-31%20-%20Note%20de%20synth%C3%A8se%20-%20Documentation%20du%20bruit%20des%20avertisseurs%20sonores%20Pte%20d'Asni%C3%A8res%20Paris%2017.pdf
- Alarmes (105 dB, 3 min, arrêtés locaux) : https://selectra.info/domotique/securite/sirene-alarme · https://www.castorama.fr/idees-et-conseils/preparer-l-installation-d-une-alarme/CF_CC_npcart_100582.art

## 7. Ce que je n'ai pas pu vérifier

- **Les morceaux validés** : ~~ni leur tonalité, ni le tempo, ni leur niveau~~ **mesurés par le chef le 16/11** (« 0 bis ») : la maison est en sol mineur et non en ré mineur ; le flash info est un accord de ré majeur ; sections 2c, 2d et 2e corrigées.
- **Payday 2** : les 4 phases ne viennent que de sources de joueurs ; la page officielle de Payday 3 (entretien de Gustavo Coutinho) a refusé la lecture.
- **GTA Online** : la page de la musique officielle a refusé la lecture ; les compositeurs des missions restent incertains.
- **Valorant** (nom du compositeur, d'après un seul article) ; **Hunt** et **Rainbow Six** (genre exact) ; **The Finals** (musique dans les menus ou en partie).
- **Niveaux** : la norme Sony ASWG-R001 n'a pas été lue à la source (résumés de seconde main) ; le PDF du GANG était illisible ; la page d'Audiokinetic sur les téléphones a refusé la lecture.
- **Sonniss 2026** : texte exact de la licence non lu (les bundles passés : gratuits, usage commercial, sans mention, interdits pour entraîner une IA en 2024).
- **Outil de génération** : fréquence du WAV de musique, coût exact des bruitages sans durée imposée, et règle officielle sur les noms d'artistes.
- **Unreal 5.8** : pages d'Epic lues pour Unreal 5 en général, pas les en-têtes 5.8 ; nombre maximal de voix du projet non relevé ; aucune Sound Class cherchée dans `Content/` (fichiers binaires).
- **Packs du créateur** : je n'ai pas vérifié s'ils ont déjà la balle qui passe, le tir lointain, les douilles, l'impact dans la tôle, le moteur qui cale ou le fourgon (B04, B16, B18 à B21, B38) ; à écouter dans Unreal, sans fouiller ses fichiers.
- **Alarmes** : la limite de 3 min et 105 dB vient d'arrêtés locaux (Paris, 2000), pas d'une loi nationale.
