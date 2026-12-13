# La communauté chiffre GTA V, pas sa sensation

> **Rapport n°2 du QG pour T02e (18/10/2026, soir).** Ressource : ce que la communauté a publié sur la conduite, la caméra et le retard de GTA V, avec méthode, date, source et fiabilité. À lire après `Conduite-GTA5-sources-publiques.md`. Règle sur les sources : `AGENTS.md` §7. Les valeurs sont dans les unités propres à GTA V : seuls les **rapports** et les **classements** se transposent dans Unreal.

**Des milliers de chiffres sur GTA V circulent, mais ce sont des réglages et deux chronos de piste, pas des mesures de ce que le joueur ressent.** Pour la conduite, seules la vitesse maximale et le meilleur tour de 768 véhicules sont mesurés de façon systématique, par le YouTubeur Broughy1322 ([GTACars.net](https://gtacars.net/gta5/topspeed), [GTA BOOM](https://www.gtaboom.com/vehicles/racing-analytics)) ; le reste vient de fiches de réglages lues dans les fichiers du jeu par des tiers et de déclarations de moddeurs. Rien n'est publié sur le rayon de braquage, le g latéral, la glissade, le 0-100, le freinage, le délai entre le volant et la rotation de la voiture, le retard de commande en millisecondes, ni sur la distance, la hauteur et le recentrage de la caméra ; il reste un intervalle de champ de vision (45 à 55° vertical, source faible) et des témoignages. Les repères utiles sont des rapports, pas des valeurs absolues : sur huit sportives, l'adhérence ne perd que **7 à 17 %** entre son plafond (le maximum) et son plancher (quand la voiture glisse), l'inertie de lacet est faible (**1,25 à 1,8**) et le classement des tours suit l'adhérence (calculs à partir des réglages publiés). Ces grandeurs ne s'obtiennent qu'en les mesurant soi-même.

## Deux séries mesurées et des fiches de réglages portent presque tous les repères

Les lettres de méthode servent seulement à juger la fiabilité : **M** = mesuré de l'extérieur (chronomètre, vidéo, lecture d'un menu), **F** = lu dans les fichiers du jeu par un tiers, puis publié, **D** = déclaration d'un auteur de guide ou de mod, sans données publiées, **E** = calcul ou déduction de ces notes. Toutes les mesures M de conduite viennent de Broughy1322. Pour la vitesse maximale, il chronomètre **0,2 mile** (environ 322 m, E) sur un tronçon plat et lisse, avec **5 passages** par voiture entièrement améliorée ; la vidéo est lue « to the frame (1/59.94th of a second) » et l'écart maximal est de **4 images** ([méthode](https://gtacars.net/gta5/topspeed)). Pour le tour : même pilote, même circuit, environ **10 tours** par voiture, sans kerb boost ni brake boost (astuces qui gagnent de la vitesse), sur l'édition « Expanded & Enhanced where fps has no impact on performance » ([méthode](https://gtacars.net/gta5/laptime)).

**Tableau 1. Huit sportives de série, améliorées au maximum, classées par temps de tour.** Le plafond est l'adhérence maximale ; le plancher est l'adhérence quand la voiture glisse ; le g est l'unité d'accélération (1 g = le poids du corps) ; le lacet est la rotation de la voiture sur elle-même, vue de dessus.

| Voiture | Vitesse max, km/h (M) | Meilleur tour (M) | Plafond → plancher, g environ (F) | Plancher / plafond (E) | Verrou de direction, ° (F) | Inertie de lacet z (F) |
|---|---|---|---|---|---|---|
| [Comet SR](https://gtacars.net/gta5/comet5) | 196,34 | 1:01.778 | 2,7 → 2,5 | 0,93 | 40 | 1,4 |
| [Elegy RH8](https://gtacars.net/gta5/elegy2) | 191,11 | 1:02.279 | 2,7 → 2,5 | 0,93 | 30 | 1,3 |
| [Sultan RS Classic](https://gtacars.net/gta5/sultan3) (déc. 2021) | 189,1 | 1:02.747 | 2,485 → 2,255 | 0,91 | 39 | 1,25 |
| [Jester](https://gtacars.net/gta5/jester) | 192,32 | 1:02.980 | 2,55 → 2,25 | 0,88 | 44,3 | 1,8 |
| [Comet](https://gtacars.net/gta5/comet2) | 192,72 | 1:03.846 | 2,6 → 2,15 | 0,83 | 43 | 1,6 |
| [Sultan RS](https://gtacars.net/gta5/sultanrs) | 190,30 | 1:04.030 | 2,5 → 2,15 | 0,86 | 40 | 1,6 |
| [Sultan](https://gtacars.net/gta5/sultan) | 187,09 | 1:04.982 | 2,35 → 1,95 | 0,83 | 35 | 1,6 |
| [Buffalo](https://gtacars.net/gta5/buffalo) | 181,45 | 1:08.135 | 2,45 → 2,2 | 0,90 | 40 | 1,6 |

Vitesse et tour : GTACars.net et [GTA BOOM](https://www.gtaboom.com/vehicles/racing-analytics), GTA Online, jeu de données « Enhanced » de mars 2026 ([fiche](https://www.gtaboom.com/vehicles/sultan-rs-classic-69e9)). Réglages : pages GTACars.net relevées le 18 octobre 2026 (pas de date par page).

La vitesse de pointe ne varie que de **181 à 196 km/h** (environ 8 %), alors que le meilleur tour va de **1:01.778 à 1:08.135** (environ 10 %, E). Le rythme dépend donc de l'adhérence, du braquage et du freinage, pas de la pointe, ce que dit l'auteur lui-même : « top speeds have very little impact on race performance » ([méthode](https://gtacars.net/gta5/topspeed)). Hors Sultan RS Classic, le classement des tours suit celui de l'adhérence maximale (corrélation de rang d'environ 0,92 sur sept voitures, E : trop peu pour être une preuve), et les deux voitures de tête sont aussi celles qui perdent le moins en glissant. Le classement relatif est fiable ; les valeurs absolues le sont moins (voitures améliorées, un pilote, un circuit, GTA Online). Les barres de la fiche en jeu (0 à 100) ne sont pas des mesures : « not the same as tested performance data » ([GTA BOOM](https://www.gtaboom.com/vehicles/sultan-rs-classic-69e9)).

**Mode d'emploi.** Les unités de GTA V sont propres au jeu : l'adhérence est exprimée « en g environ » ([Eddlm](https://eddlm.github.io/Handling-Tools/guide)), la masse ne sert qu'aux collisions et la force motrice est un rapport couple/poids ([GTAMods](https://gtamods.com/wiki/Handling.meta)). Un nombre de ces tableaux n'a de sens que dans le modèle de GTA V. Pour Unreal, on transpose des **rapports** (plancher sur plafond), des **ordres de grandeur** (verrou de 30 à 44°) et des **classements**, puis on vérifie sur nos propres mesures. Les quatre sportives de base de 2013 (Sultan, Elegy RH8, Buffalo, Comet), aux « drapeaux avancés » vides, forment le modèle classique et la meilleure référence (E, voir plus bas).

### Tableau des repères : conduite, caméra, fluidité

Les noms de paramètres sont ceux des sources.

**Conduite**

| Repère | Valeur et unité | Voiture | Méthode | Source | Date | Fiabilité |
|---|---|---|---|---|---|---|
| Angle d'adhérence `fTractionCurveLateral` | **22,5°** (22,7° Jester) ; pic à 11,25° (E) ou à 22,5° selon la source | 8 sportives | F ; sens : D | [GTACars.net](https://gtacars.net/gta5/sultan), [GTAMods](https://gtamods.com/wiki/Handling.meta) | 18 oct. 2026 ; wiki : 19 sept. 2025 | moyenne ; pic contesté |
| Force de rappel latérale `fTractionSpringDeltaMax` | **0,15 m** (six voitures sur huit), 0,12 m (RS Classic), 0,05 m (Elegy RH8) | 8 sportives | F ; sens : D | [GTACars.net](https://gtacars.net/gta5/elegy2), [GTAMods](https://gtamods.com/wiki/Handling.meta) | idem | moyenne ; sens contesté |
| Perte d'adhérence à basse vitesse `fLowSpeedTractionLossMult` | **1,0** (cinq voitures sur huit), 1,4 (Sultan), 1,8 (Elegy RH8), 0,5 (RS Classic) ; sans effet au-delà d'environ 20 mph (≈ 32 km/h, E) | 8 sportives | F ; D | [GTACars.net](https://gtacars.net/gta5/sultan), [tutoriel 5mods](https://github.com/5mods/tutorials/wiki/Handling-%E2%80%90-Understanding-and-editing-GTAV's-Handling) | 18 oct. 2026 ; tutoriel non daté | moyenne |
| Frein à main `fHandBrakeForce` | **0,45** (Jester) à **0,8** (Comet, Comet SR) | 8 sportives | F | [GTACars.net](https://gtacars.net/gta5/jester) | 18 oct. 2026 | moyenne |
| Freinage `fBrakeForce` et `fBrakeBiasFront` | force 0,4 (Sultan) à 1,2 (Comet SR) ; répartition avant 0,425 (Buffalo) à 0,7 (Elegy RH8), usuelle 0,55 à 0,7 (plus bas = survirage) | 8 sportives | F ; D | [GTACars.net](https://gtacars.net/gta5/buffalo), [Eddlm](https://eddlm.github.io/Handling-Tools/guide) | 18 oct. 2026 ; guide non daté (v0.3.5) | moyenne |
| Force motrice `fInitialDriveForce` | **0,26 à 0,34** de série, 0,32 à 0,41 améliorée ; masse de 1 150 à 1 700 kg sans effet sur la conduite | 8 sportives | F ; D | [GTACars.net](https://gtacars.net/gta5/comet2), [GTAMods](https://gtamods.com/wiki/Handling.meta) | idem | moyenne |
| Coupure de puissance en glissade | existe ; **aucune valeur ni seuil publié** ; les outils de compensation ajoutent plus de puissance quand l'angle (jusqu'à 90°) est grand et la vitesse basse | toutes | D (quatre outils) | [InversePower](https://github.com/ikt32/InversePower), [InverseTorque](https://www.gta5-mods.com/scripts/inversetorque), [Stop!Powercutting](https://www.gta5-mods.com/scripts/stop-powercutting) | 2016 à 2022 | élevée pour l'existence, nulle pour la loi |

**Caméra**

| Repère | Valeur et unité | Mode de caméra | Méthode | Source | Date | Fiabilité |
|---|---|---|---|---|---|---|
| Champ de vision par défaut | **45 à 55° vertical** (≈ 73 à 86° horizontal en 16:9, E) | non précisé, PC, jeu d'origine | D | [PCGamingWiki](https://www.pcgamingwiki.com/wiki/Grand_Theft_Auto_V) | page non datée | faible à moyenne |
| Options de caméra de véhicule | « Vehicle Camera Height » : Low ou High ; « First Person Vehicle Auto-Center » ; champ de vision réglable seulement à pied, en première personne ; aucune valeur | PS5, version de lancement | M (menus) | [Can I Play That?](https://caniplaythat.com/2022/03/16/gta-v-accessibility-menu-deep-dive-ps5/) | 16 mars 2022 | élevée pour les noms, aucune valeur |
| Zoom lié à la vitesse | peut exister (un mod offre un interrupteur « speed-zoom ») ; amplitude et courbe inconnues | voiture | E | [Extended Camera Settings](https://www.gta5-mods.com/vehicles/extended-camera-settings), [Cinematic V Camera PRO](https://www.gta5-mods.com/scripts/cinematic-v-camera) | v1.1.3 non datée ; août 2026 | faible |
| Recentrage | libre à basse vitesse, sans auto-centrage (Custom Camera V Plus v1.2) ; auto-centrage désactivable pour manette (Extended Camera Settings v1.1) ; délai « very small » (rRei) ; aucun chiffre | voiture, 3e personne | D | [Custom Camera V Plus](https://www.gta5-mods.com/scripts/custom-camera-v-plus), [rRei](https://www.gta5-mods.com/scripts/no-auto-rotation-camera-on-foot-no-autocentering) | 27 mai 2018 ; 20 sept. 2024 | faible à moyenne |

**Fluidité et retard de commande**

| Repère | Valeur et unité | Plateforme | Méthode | Source | Date | Fiabilité |
|---|---|---|---|---|---|---|
| Régularité d'image | médiane **≈ 13 ms**, « roughly below 14 ms », « no micro stutters recorded » (environ 30 s) | PC, jeu d'origine, Radeon R9 Fury ; réglages inconnus | M (FCAT) | [Guru3D](https://www.guru3d.com/review/asus-radeon-r9-fury-strix-review/page-31/) | 13 juil. 2015 | moyenne |
| Retard de commande | **aucune mesure en ms pour GTA V** ; plaintes sans chiffre, surtout en première personne ; GTA IV (autre jeu) : ≈ 166 ms | PS4, Xbox One ; GTA IV | D ; M | [Softpedia](https://games.softpedia.com/blog/Grand-Theft-Auto-V-Users-Are-Reporting-Rather-Nasty-Input-Lag-467441.shtml), [West](https://www.gamedeveloper.com/design/measuring-responsiveness-in-video-games) | 15 déc. 2014 ; 2008 | faible ; GTA IV : moyenne (non relu) |
| Physique et cadence | PC : gains de vitesse sur bosses et trottoirs **entre 60 et 90 images/s**, rattrapage qui « surcorrige » au-delà de **120** ; en ligne : à 30 images/s, vitesse max inférieure de plus de **15 mph** (≈ 24 km/h, E) à celle d'un joueur à 60, corrigé sur consoles nouvelle génération | jeu d'origine, GTA Online | D | [speedrun.com](https://www.speedrun.com/ru-RU/gtav/forums/21fd3), [Sportskeeda](https://sportskeeda.com/gta/rockstar-fixes-gta-online-bug-tied-vehicle-speeds-player-fps-next-gen-edition) | vers 2018 ; vers 2022 | moyenne à faible |
| Édition Enhanced PC | plafond de 120 Hz levé quand « Frame Limit » est sur Off ; Reflex (réduction du retard) et génération d'images DLSS pris en charge ; aucune mesure de latence | PC Enhanced | annonces | [Rockstar Intel](https://rockstarintel.com/gta-v-enhanced-first-update-patch-notes/), [NVIDIA](https://www.nvidia.com/en-us/geforce/news/senuas-saga-hellblade-2-enhanced-geforce-game-ready-driver) | 5 mars 2025 ; 12 août 2025 | élevée pour les faits |

## Six désaccords et quatre ruptures de version fragilisent les chiffres

Les sources se contredisent sur des points qui comptent pour le réglage. Une seule fois, une mesure a tranché.

| Question | Ce que disent les sources | Ce qui tranche |
|---|---|---|
| Où est le pic d'adhérence ? | À la moitié de `fTractionCurveLateral`, soit ≈ 11° ([GTAMods](https://gtamods.com/wiki/Handling.meta)) ; à sa valeur entière, 22,5° ([tutoriel 5mods](https://github.com/5mods/tutorials/wiki/Handling-%E2%80%90-Understanding-and-editing-GTAV's-Handling), [ikt](https://github.com/E66666666/GTAVManualTransmission/blob/master/doc/README.md)). L'éditeur [carmineos](https://github.com/carmineos/fivem-handling-editor/blob/master/dist/HandlingInfo.xml) dit aussi « à la valeur » et lit le minimum comme l'adhérence en accélération et freinage, non en glissade | Rien : deux lectures coexistent |
| Quelle unité pour `fInitialDriveMaxFlatVel` ? | Formule en km/h (GTAMods) contre « miles per hour » (5mods) | **La mesure** : Sultan réglée à 145, mesurée à 187,09 km/h, soit 97 % de la formule GTAMods (193,3 km/h) et très loin de 145 mph ; sept voitures : 91 à 97 % (E) |
| Quelle échelle d'adhérence ? | ≈ 2,5 d'origine ; 1,0 à 1,7 chez les moddeurs « réalistes » (5mods, [InversePower](https://www.gta5-mods.com/scripts/inversepower)) | Rien : seul le rapport plancher/plafond se transpose (E) |
| Quelle inertie de lacet ? | z > 2,0 conseillé pour éviter une réaction « arcade immediate » (GTAMods) ; 1,25 à 1,8 d'origine ; « way too twitchy » ([DSOGaming](https://www.dsogaming.com/mods/this-gta-5-enhanced-edition-mod-brings-realistic-physics-to-all-vehicles), mod de 2025) | Rien : à mesurer |
| La caméra se recentre-t-elle ? | Libre à basse vitesse (Custom Camera V Plus) ; revient toujours derrière (rRei) ; auto-centrage pour manette (Extended Camera Settings) | Compatibles si le recentrage dépend de la vitesse (E) ; à mesurer |
| Quel champ de vision ? | 45 à 55° vertical (PCGamingWiki) ; « normal » implicite de 65° ([Cfx.re](https://forum.cfx.re/t/request-better-fov-options/136417)), soit ≈ 97° horizontal s'il est vertical, ≈ 39° vertical s'il est horizontal (E) | Rien : à mesurer |

**Quatre ruptures rendent des valeurs périmées ou incomparables.** Le chrono de 1 km de février 2016 (Banshee 900R, 21,274 s) vient d'un auteur inconnu, sans méthode, et suit une correction de Benny's : à écarter ([GTA BOOM](https://www.gtaboom.com/gta-onlines-new-banshee-900r-fixed)). Avec le DLC de mars 2018, les « drapeaux avancés » donnent à 36 voitures des passages de rapport lents et une suspension qui rebondit, d'où la pétition de Broughy1322 en janvier 2019 ([Mein-MMO](https://mein-mmo.de/gta-5-online-youtuber-startet-petition/)). En décembre 2021, The Contract a retiré aux 17 voitures Tuners un gain de plus de 30 mph et le « hand-brake boost », avec un tour « slightly slower » ([Sportskeeda](https://www.sportskeeda.com/gta/gta-online-s-tuners-noticeably-worse-recent-nerf)) : toute valeur d'une Tuner antérieure est périmée. L'édition Enhanced de mars 2025 a ajouté des voitures sans que la presse lue dise que le modèle de conduite a changé ([Sportskeeda](https://www.sportskeeda.com/gta/big-differences-gta-5-legacy-enhanced-editions-pc)) ; aucune source ne compare l'ancien et le nouveau. Les chronos de Broughy (Enhanced, 2026) ne se comparent donc ni aux mods calibrés sur les versions 1.36 à 1.50 ([Realistic Driving V](https://www.gta5-mods.com/scripts/realistic-driving-v)) ni aux fils de 2015-2018, et les fiches GTACars.net sont un instantané sans historique. Les quatre sportives de 2013 restent la référence la plus sûre (E).

## Douze grandeurs qu'aucune source publique ne donne

Aucune de ces mesures n'apparaît dans la presse technique lue : Digital Foundry n'est cité que pour la fluidité de l'édition Enhanced (60 images/s stables en 1440p avec DLSS, selon un relais italien, [Multiplayer.it](https://multiplayer.it/notizie/gta-5-enhanced-offre-un-assaggio-di-gta-6-secondo-analisi-di-digital-foundry.html)), et aucun entretien de développeur de Rockstar sur la caméra de conduite de GTA V n'a été trouvé. Un script de mesure existe, [Vehicle Acceleration Monitor](https://www.gta5-mods.com/scripts/vehicle-acceleration-monitor) (0-100, freinage, quart de mile, au pas de 5 ms), mais sans résultat publié.

| Grandeur | Forme et unité |
|---|---|
| 1. Délai volant → voiture | ms entre l'appui et la première image où la voiture tourne ; ms jusqu'à 90 % de la vitesse de lacet ; dépassement (%) ; à trois vitesses |
| 2. Rayon de braquage | diamètre du plus petit cercle (m), à basse et à moyenne vitesse |
| 3. Adhérence latérale | accélération latérale maximale en virage stabilisé (g) |
| 4. Accélération, freinage | 0-100 km/h (s, m) ; 100-0 km/h (m) |
| 5. Glissade | durée tenue (s) ; vitesse perdue sur 2 s (km/h) ; angle de glisse stabilisé (°) ; temps de reprise (s) |
| 6. Frein à main | rotation obtenue (°) ; vitesse perdue (km/h) |
| 7. Clavier | durée de 0 à plein braquage et du retour (ms) ; angle des roues (°) à trois vitesses |
| 8. Caméra, champ de vision | ° à l'arrêt, à vitesse moyenne et maximale ; effet du freinage |
| 9. Caméra, placement | taille apparente de la voiture à l'écran ; inclinaison (°) |
| 10. Caméra, suivi | retard de suivi (ms) ; délai de recentrage (ms) |
| 11. Fluidité et retard total | durée d'image (moyenne et 99e centile, c'est-à-dire la durée dépassée par 1 image sur 100, en ms) ; ms de la touche à l'écran |
| 12. Physique | cadence (Hz) et dépendance aux images par seconde, selon l'édition |

## Ce que ces repères suggèrent : cinq hypothèses

Ces cinq hypothèses sont des déductions (E) tirées de valeurs publiées par d'autres ; aucune n'est testée. Elles ne fixent pas de nombres, car les unités de GTA V ne passent pas telles quelles dans Unreal. L'angle de glisse est l'écart entre la direction où pointe la voiture et celle où elle va.

**H1, glisser sans s'échapper : un plancher haut.** Sur les huit sportives, le plancher vaut 83 à 93 % du plafond, à 22,5° pour toutes (22,7° pour la Jester) : après le pic, la voiture perd 7 à 17 % de son grip, pas la moitié. Un pneu à pic net et chute franche fait l'inverse de ce que demande le créateur. Le pic se situe vers 11° ou à 22,5° selon la source (un angle plus petit rend l'adhérence « more responsive but less forgiving », [GTAMods](https://gtamods.com/wiki/Handling.meta)).

**H2, répondre tout de suite : inertie de lacet basse, rampe du volant à part.** Les sportives ont z de 1,25 à 1,8, sous les 2,0 que le wiki conseille : la réponse immédiate vient d'un réglage. Au clavier, A et D sont tout ou rien ; des joueurs trouvent la direction « jerky » ([Steam, 2015](https://steamcommunity.com/app/271590/discussions/0/604941528484655358)) ou « all over the place » ([gta5-mods, 2016](https://www.gta5-mods.com/vehicles/handling-for-keyboard)), et des mods de lissage existent jusqu'en 2024 ([Smooth Driving V](https://www.gta5-mods.com/scripts/smooth-driving-v-lieutenant-dan)). La rampe du volant est donc un réglage distinct de l'inertie. Ces témoignages concernent le clavier.

**H3, tourner serré : grand verrou à basse vitesse, loi de réduction libre.** Le verrou va de 30 à 44,3°, avec cinq voitures sur huit à 40° ou plus (E). GTAMods confirme que le jeu réduit le braquage avec la vitesse, en « a percentage of the original steering lock », sans loi publiée. Les modders pour clavier ont payé la douceur par un rayon « slightly larger » ([2015](https://www.gta5-mods.com/vehicles/steering-sensitivity)) ou des virages serrés « challenging » ([2016](https://www.gta5-mods.com/vehicles/handling-for-keyboard)). La loi de réduction est une variable libre : aucune forme n'est publiée.

**H4, garder sa vitesse sans s'échapper : deux demandes opposées.** Le seul essai publié est celui d'InversePower, outil qui compense la coupure de puissance en glissade : sa première version ajoutait de la puissance à grand angle et basse vitesse, et l'arrière des propulsions déjà en dérive « kick out considerably », « impossible to catch » au volant ; la v2 n'ajoute plus que du couple ([ikt, 19 août 2021](https://www.gta5-mods.com/scripts/inversepower)). Hypothèse : conserver la puissance en glissade fait s'échapper la voiture, sauf avec un stabilisateur (plancher haut, amortissement du lacet, angle de glisse borné). Raisonnement de ces notes, non publié : une force latérale forte à grand angle freine la voiture ; borner l'angle protège donc la vitesse.

**H5, rattraper : la force de rappel, inconnue.** GTAMods la décrit comme « a small force pulling the vehicle inwards of a corner, more noticeable as the sliding angle increases ». Pourtant l'Elegy RH8, à la courbe la plus plate (0,93), a la valeur la plus faible (0,05 m), et d'autres sources lui donnent un autre sens. Son effet dépend donc de la lecture retenue : aucun nombre n'est sûr.

## Chaîne d'affichage : sans cadence, V-Sync et mode d'affichage notés, rien ne se compare

La chaîne d'affichage est le chemin entre la touche pressée et l'image vue : clavier, calcul du jeu, carte graphique, écran. **Aucune source ne donne la cadence de la physique de GTA V**, et celles qui en parlent disent que, sur PC (jeu d'origine), la physique suit l'affichage : « the physics tickrate is tied to the render framerate » ([speedrun.com](https://www.speedrun.com/ru-RU/gtav/forums/21fd3)), le kerb boost est « even more effective » à haute cadence ([Kotaku, 2018](https://kotaku.com/gta-onlines-car-exploit-is-still-polarizing-players-1824264759)), et l'écart de vitesse entre 30 et 60 images/s a dû être corrigé en ligne sur consoles (tableau des repères). Un joueur plafonné à 130 images/s dit pourtant : « i didnt feel any advantage » ([speedrun.com](https://www.speedrun.com/ru-RU/gtav/forums/21fd3)). Broughy mesure sur une édition où, selon lui, la cadence n'a aucun impact ([méthode](https://gtacars.net/gta5/laptime)) ; **l'état de l'édition Enhanced PC n'est pas établi.**

Côté affichage, PCGamingWiki note un V-Sync « Half Refresh Rate », un double tampon en plein écran mais un triple tampon en fenêtre sans bordure (le tampon est une file d'images préparées d'avance ; un alt-tab peut basculer de l'un à l'autre, facteur connu de retard d'affichage) et une souris dépendante de la cadence sans « Raw Input » ([PCGamingWiki](https://www.pcgamingwiki.com/wiki/Grand_Theft_Auto_V)). Les jugements sur le « ressenti GTA V » ont été formulés à des cadences très différentes (30 images/s sur consoles, 60 ou plus sur PC) et ne se comparent pas entre eux.

**Ce qui rend deux essais incomparables.** Trois réglages changent le résultat d'un essai : la cadence, la synchronisation verticale et le mode d'affichage. Deux essais qui diffèrent sur l'un d'eux ne se comparent pas.

| Réglage | Valeurs possibles | Pourquoi il compte |
|---|---|---|
| Cadence | images/s moyennes et minimales ; plafond réglé ou non | la physique de l'ancienne version PC suit l'affichage |
| V-Sync (synchronisation de l'image avec l'écran) | désactivé, activé ou « Half Refresh Rate » ; fréquence de l'écran (Hz) | option du jeu qui change le rythme des images |
| Mode d'affichage | plein écran, fenêtre sans bordure ou fenêtre | double tampon contre triple tampon |

S'y ajoutent la génération d'images et Reflex (Enhanced, carte NVIDIA), l'édition (Legacy ou Enhanced) et, pour notre jeu, la version empaquetée ou l'éditeur.

## Limites

Les pages ont été lues par des outils automatiques (conversion en texte brut pour une partie, outil de résumé pour l'autre) : **chiffres, dates et citations courtes sont à revérifier dans l'original** avant tout usage. GTAForums, Reddit et GTA Wiki (Fandom) ont répondu par une erreur 403 ; Eurogamer et Digital Foundry, la page PCGamingWiki d'Enhanced et les fils Steam d'Enhanced n'ont pas pu être lus ; YouTube et la feuille de calcul de Broughy n'ont pas été exploités. Des tests y existent peut-être. Les fiches GTACars.net n'ont ni seconde source, ni historique, ni date par page, et quatre voitures n'ont été relevées que partiellement. La plateforme des chronos de Broughy n'est pas précisée. Le glossaire de gtacars.net n'est pas utilisé : la provenance de certaines entrées n'est pas établie. Le rapport précédent (« Conduite GTA V sources publiques ») couvre les jeux de données, les principes de conception et les points techniques signalés côté Unreal.

## Conclusion

Le fait le plus utile tient à la façon de lire ces chiffres. La seule fois où une mesure a tranché un désaccord entre guides (l'unité de la vitesse max), elle a donné raison au wiki contre le tutoriel : aucun guide ne se croit sur parole pour une unité, et chaque hypothèse ci-dessus reste une hypothèse jusqu'à une mesure. La meilleure preuve publiée sur « glisser sans s'échapper » n'est pas un nombre mais l'échec d'un modder, dont la première version, qui rajoutait de la puissance, rendait l'arrière des voitures impossible à rattraper.

Pour les neuf autres voitures, les huit sportives de GTA V tiennent dans 8 % de vitesse de pointe et 10 % de temps de tour, mais leur barre antiroulis (0,3 à 1,45), la hauteur de leur centre de roulis (0,06 à 0,40 m) et leur répartition de freinage (0,425 à 0,7) varient beaucoup (fiches GTACars.net du tableau 1 ; étendues calculées, E) : des voitures nettement différentes tiennent dans un écart de performance étroit. Délai, recentrage et champ de vision de GTA V ne se connaîtront que par une mesure sur le jeu lui-même, cadence, V-Sync et mode d'affichage notés.
