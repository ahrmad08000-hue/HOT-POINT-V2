# T02u — Turbo encore doublé, et glisse à paliers façon Mario Kart

| Champ | Valeur |
| --- | --- |
| Statut | livraison 1 notée dans l'essai du 12/11 (conduite 17/20) ; S17 (12/11) : dérapage borné et boost « dessin animé » faits, **nouvel essai du créateur attendu** (`Tools\Essayer_poursuite.bat`) ; la glisse à paliers façon Mario Kart (livraisons 2 à 4) attend cet essai |
| Agent | Claude Code (session « Analyse jeux vidéo similaires »), fiche écrite par Claude Code |
| Modèle | Opus 5.5 |
| Réseau | Le serveur décide de tout : turbo, glisse, charge, palier et mini-turbo sont calculés au pas fixe de la physique avec les touches datées ; l'invité calcule la même chose chez lui (prédiction T02t) et il est recalé. Tests réseau à chaque livraison : `HotPoint.T02p.Reseau`, `HotPoint.T02t.Reseau`, `HotPoint.T02t.Prediction` (et un essai réseau propre à la glisse en livraison 3) |
| Branche | `agent/claude/T02u-glisse-turbo` (partie de `agent/claude/T02t-turbo-reseau`, avec `main` du 03/11 fusionnée) |
| Dépend de | T02p (conduite de poursuite), T02t (prédiction de l'invité) ; aucune tâche de l'autre ordinateur |
| Budget prévu | Grosse : environ 20 h en 4 livraisons, chacune essayée par le créateur avant la suivante |

## Objectif

Sur la conduite de départ (`Tools\Essayer_poursuite.bat`), le turbo MAJ pousse deux fois plus fort qu'au 03/11, et dans les virages le joueur peut lancer une glisse qu'il contrôle (serrer ou élargir) et qui lui rend de la vitesse à la sortie, comme dans Mario Kart, avec une règle sûre et fiable : même résultat à toutes les images par seconde, chez le serveur et chez l'invité, et aucun moyen de tricher en zigzaguant.

## Messages du créateur (03/11, mot pour mot)

- « la conduit s'améliore j'iame bien mais faut que le turbo soit enre doublé et que dans les virage ca soit possible de prednr de la vitesse ou de la controlé comme dans mario kart, trouvé une logique sure et fiable. mais pour ca faut peut etre cherché a comprendre d'autre jeux similaire a la notre pour apprendre et trouvé une meilleur version, »
- Ses choix, après l'étude (questions du 03/11, vers 22 h) : virages = « Glisse Mario Kart » ; turbo = « La poussée » (la vitesse de pointe sous turbo reste 384 km/h) ; conduite = « Celle du départ ».
- Consigne de la session : ne prendre aucune décision importante sans lui demander.

## L'étude des jeux (03/11)

Neuf sous-agents (3 chercheurs, 1 lecteur de notre code, 3 concepteurs, 2 juges). Résultats complets : `Saved/Claude/T02u/etude/etude_virages_turbo_03-11.json` (hors Git). Les deux juges ont choisi la proposition « glisse à paliers façon Mario Kart », avec des greffes des deux autres (plus bas).

Ce que les jeux apprennent, et d'où :

- **Mario Kart Wii / 8 Deluxe** : la glisse ne coûte pas de vitesse ; un compteur monte à chaque image tant qu'on glisse, 5 points par image en serrant contre 2 sinon (rapport 2,5) ; paliers bleu / orange / violet ; poussée au lâcher. MK8 Deluxe, statistique 10 : seuils 256 / 542 / 828 points, soit 0,85 / 1,8 / 2,8 s en serrant ; durées officielles des poussées 0,621 / 1,674 / 2,633 s. Lancer au-dessus de 55 % de la pointe, garder au-dessus de 50 %. Le côté reste fixé jusqu'au lâcher. Sources : MKWii TAS Wiki, pages « Miniturbo » (rév. 1278, 05/11/2025), « Manual drift » (rév. 1298), « Boost information » (rév. 1292) ; Super Mario Wiki, « Mini-Turbo », « Drift », « Mario Kart 8 Deluxe in-game statistics » ; Perfectly Nintendo (Lite_Agent, 13/04/2017).
- **Mario Kart DS** (contre-exemple) : la charge aux coups de volant a donné le « snaking », un zigzag en ligne droite qui a gâché le jeu en ligne ; Mario Kart Wii l'a supprimé en chargeant au temps (Super Mario Wiki, « Snaking » ; 3DJuegos, Jesús Bella, 02/03/2023).
- **SRB2Kart** (code publié, GPL, `k_kart.c`) : en glisse, « virage = base + angle × braquage » ; la glisse donne +25 % de pointe mais +400 % d'accélération : un boost se sent par la poussée ; le plus fort des boosts gagne, ils ne se multiplient pas ; la vitesse redescend en environ 0,5 s.
- **Disney Speedstorm** (journal des développeurs, Hunor Vizi, 01/02/2023) : l'arc serré coûte un peu de vitesse, l'arc large accélère normalement ; une lueur qui grandit montre la charge.
- **Need for Speed Hot Pursuit 2010 / Rivals / Unbound, Burnout, Ridge Racer** : la glisse remplit la réserve de nitro ; dans Rivals, la police recharge toute seule et les fuyards en prenant des risques ; Unbound : « burst nitrous » gagné en glisse, poussée dans l'axe du nez (jugée imprévisible par des joueurs).
- **Réseau** : Rocket League (GDC 2018, Jared Cone : pas fixe de 120 Hz, recalcul des images à chaque correction), Trackmania (simulation déterministe), « Fix Your Timestep » (Glenn Fiedler, 10/06/2004) : tout compter en pas de physique, et l'état de la glisse fait partie de ce que l'invité prédit et de ce qui est recalé.

## Plan de Claude Code (validé par le créateur le 03/11 : glisse Mario Kart, poussée seule, conduite de départ)

Quatre livraisons, une à la fois ; le créateur essaie chacune (note sur 20 et une phrase) avant la suivante.

1. **Turbo doublé (fait le 03/11)** : `turbo_bonus_pct` 60 → 120 (la poussée seule, ×2,2) ; nouvelle colonne `turbo_pointe_pct` = 60 (pointe sous turbo gardée à 384 km/h) ; nouvelle colonne `turbo_adherence_long_g` = 2,0 : le plafond d'adhérence en long tant que le turbo pousse en avant. Sans lui (constat des juges), la poussée doublée était rabotée à 1,4 g sous 90 à 120 km/h et le doublement ne se sentait pas en ville (0-100 sous turbo 2,15 s avec +60 %, 2,07 s avec +120 % au plafond de 1,4 g, environ 1,5 s avec 2,0 g, calcul de l'étude).
2. **La glisse** (lois pures, physique, essais `Logique` et `Plat` aux 3 cadences) : ESPACE + Z + Q ou D, au premier pas où tout est vrai (une glisse par appui), avec une entrée douce selon la vitesse (de 40 à 60 km/h) au lieu d'un seuil sec ; côté fixé jusqu'au lâcher ; Q/D serrent (vitesse tenue, charge rapide) ou élargissent (la voiture accélère, charge 2,5 fois plus lente) ; S ralentit sans casser la glisse ; charge au pas fixe, bornée par la rotation que la glisse demande × Dt (un mur, une bosse ou un recalage ne font pas gagner de palier) ; paliers bleu 0,85 s, orange 1,8 s, violet 2,8 s, et au moins 20 à 30° de cap vraiment tourné (anti-zigzag) ; au lâcher, un mini-turbo (montée en 0,1 s, descente en 0,3 s, jamais multiplié avec MAJ : le plus fort gagne) ; pas de charge pendant un turbo ; angle de caisse autour de 25° (la caméra 20/20 suit le nez à 70 %) et environ 0,5 s pour l'atteindre ; poussée qui suit la trajectoire à la sortie (leçon d'Unbound) ; ESPACE seul garde le frein à main d'aujourd'hui ; une ligne de télémétrie par glisse (vitesse d'entrée, durée, cap, palier, vitesse 1 s après).
3. **Le réseau** : l'état de la glisse (phase, côté, charge, palier, mini-turbo restant) prédit chez l'invité ; au recalage, rejouer la petite machine à états du pas du serveur jusqu'à maintenant (jamais copier la phase du serveur dans l'état d'aujourd'hui) ; signaux d'un seul pas par compteurs d'événements ; essais réseau et de divergence.
4. **Couleurs et sons** : fumée des roues arrière et lueur de la couleur du palier, « ding » par palier et souffle au lâcher, faits par notre son calculé, réutilisant `NS_FumeePneu` sans nouvel asset si possible.

Laissé de côté (à proposer au créateur plus tard) : la jauge MAJ rechargée par les paliers orange et violet (bonne idée de Speedstorm et Ridge Racer, mais risque de déséquilibre police / bandits) ; F6 pour comparer deux versions pendant l'essai (pas demandé : le créateur a choisi « la poussée »).

## Chiffres de départ (`Data/ConduitePoursuite.csv`, ligne DEFAUT)

| Colonne | Valeur | D'où |
| --- | --- | --- |
| `turbo_bonus_pct` | 120 | 60 (03/11, demande du créateur, autre session) × 2 : « encore doublé » |
| `turbo_pointe_pct` | 60 | nouvelle : la pointe sous turbo d'avant, 240 × 1,6 = 384 km/h (choix du créateur) |
| `turbo_adherence_long_g` | 2,0 | nouvelle : laisse passer 2,2 × 0,85 g = 1,87 g (étude, juges) |
| `turbo_vidage_s`, `turbo_recharge_s`, `turbo_minimum_pct` | 5, 10, 10 | inchangés (GAME_DESIGN §16, vérifiés par `HotPoint.T02p.Tables`) |
| `frein_main_entree_s` | 0,35 | nouvelle (03/11, nuit) : montée régulière ; Forza Horizon 4 au frein à main 20° en 0,34 s, le pack 0,6 s ; les coups brefs du créateur (médiane 0,4 s) gardent leur glisse |
| `frein_main_tenue_par_s` | 3 | nouvelle : 3 × 35° = 105 °/s en plus à glisse nulle, comme le plafond de 110 °/s d'avant ; l'angle se pose en environ 1/3 s |
| `frein_main_poussee_part` | 0,7 | nouvelle : l'élan gardé (choix du créateur) ; à régler à l'essai |
| `frein_main_decel_gaz_g` | 0,15 | nouvelle : freinage du frein à main gaz à fond (0,6 g sans gaz, inchangé pour les demi-tours) ; 0,2 laissait 69 % de la vitesse après 3 s de glisse |
| `frein_main_lacet_accel_max_rad_s2` | 4,2 | nouvelle : filet de sécurité de la glisse ≈ 240 °/s² (Forza Horizon 4 206, le pack 120 à 256, avant T02u 515) |
| glisse (livraison 2) | voir plan | Mario Kart 8 Deluxe et Wii (sources plus haut) ; à écrire dans le CSV à la livraison 2 |

## Fichiers autorisés

- `Source/HotPoint/Vehicles/Voiture/` : `HotPointConduitePoursuite.*`, `HotPointReglagesPoursuite.*`, `HotPointPredictionVoiture.*`, `HotPointVoiture.*`, `HotPointSonVoiture.*`, `HotPointTourEssai.*`
- `Source/HotPoint/Vehicles/Effets/` : `HotPointEffetsVoiture.*`, `HotPointTurboEcran.*`
- `Source/HotPoint/Tests/` : `HotPointT02pTest.cpp`, `HotPointT02tTest.cpp`, un nouveau `HotPointT02uTest.cpp`
- `Data/ConduitePoursuite.csv`, `Tools/Essayer_poursuite.bat`, cette fiche, `TASKS/_JOURNAL.md`

## Fichiers interdits

- Tout `.uasset` / `.umap` (sauf accord du créateur, avec `git lfs lock`)
- `Data/VoitureDVK.csv`, `Source/HotPoint/Vehicles/Voiture/HotPointVoitureDVK.*`, `Plugins/DriftVehicleKit/` : la conduite du pack et sa nitro (travail non commité de la session « Doubler le boost de la touche Maj », laissé tel quel)
- Les fichiers de l'autre session ouverte le 03/11 (voitures de `Selection_Voitures`, carrosseries de `Design/images/`), et les dossiers d'Ibrahim

## En-têtes Unreal 5.8 vérifiés

- Livraison 1 : aucune nouvelle classe ni fonction d'Unreal (seulement `FMath::Max`, déjà utilisé dans le fichier).
- Livraisons 2 à 4 : à vérifier dans `C:\Program Files\Epic Games\UE_5.8\Engine\` avant usage, chemins cités ici.

## Critères de fin (tous obligatoires)

- [ ] Compilation `Build.bat` : code de sortie 0 (à chaque livraison)
- [ ] Tests : `HotPoint.T02p` (Tables, Logique, Plat 30/60/144), `HotPoint.T02t`, `HotPoint.T02p.Reseau` ; puis les essais de la glisse (livraisons 2 et 3)
- [ ] Livraison 1 : 0-100 km/h sous turbo en 1,8 s au plus (`HotPoint.T02p.Plat.*`, étape « 0-100 turbo ») ; pointe sous turbo 384 km/h (`HotPoint.T02p.Logique.Poussee`)
- [ ] Livraison 2 : zigzag en ligne droite sans palier ; mêmes paliers à 30, 60 et 144 images/s
- [ ] Livraison 3 : même palier et même mini-turbo chez l'invité et chez le serveur, avec 50 ms de retard et 1 % de pertes
- [ ] Essai du créateur à chaque livraison (note sur 20 et une phrase), dans `L_Ville`

## Résultats

### Livraison 1 — turbo doublé (03/11)

- Code : `HotPointPoursuiteCalcul::PousseeN` sépare la poussée (`turbo_bonus_pct`) et la pointe (`turbo_pointe_pct`) ; dans `FHotPointConduitePoursuite::Pas`, le plafond d'adhérence en long devient `turbo_adherence_long_g` tant que le turbo pousse en avant (`HotPointConduitePoursuite.cpp`, cercle d'adhérence). Lanceur : texte du turbo mis à jour.
- Compilation : `Build.bat` code 0 en 25 s (`Saved/Claude/T02u/build.log`).
- Essais : `HotPoint.T02p` (19) et `HotPoint.T02t` (7) : 26 verts, 0 rouge, en 748 s (`Saved/Claude/T02u/livraison1/`). Les avertissements sont ceux du moteur, déjà là avant (réseau de l'éditeur, fréquence du son, pas de navmesh, essai HTTP).
- Mesures (30 / 60 / 144 images/s) : 0-100 sous turbo **1,587 / 1,589 / 1,603 s** (visé 1,8 s au plus ; sans turbo 3,44 s, inchangé) ; 3 s de turbo depuis 40 km/h : **+60,7 km/h** (181,7 contre 121,0 km/h ; le dossier d'étude calculait +33,5 avec l'ancien +60 %) ; pointe sans turbo 236,2 km/h (inchangée) ; jauge 99 % → 40 % en 3 s (inchangée) ; nouvel essai : poussée de départ sous turbo 1,87 g, sous le plafond de 2,0 g, et pointe sous turbo 384 km/h (`HotPoint.T02p.Logique.Poussee`).
- Réseau : `HotPoint.T02p.Reseau`, `HotPoint.T02t.Reseau`, `HotPoint.T02t.Prediction` verts (l'invité calcule le même turbo chez lui).
- Reste : l'essai du créateur (`Tools\Essayer_poursuite.bat`, MAJ en ligne droite : note sur 20 et une phrase), puis la livraison 2 (la glisse).

### Entrée en dérapage fluide (03/11, soir, avant la livraison 2)

- Le créateur, après l'essai du turbo, mot pour mot : « le dérapage etait plus fluide au début la dee rentré en dérapage elle doit etre fluide comment une vrais voiture trouvé un moyuen de optimisé la conduite », puis « trouver et comparer via les célèbre jeux de voiture pour avoir le meilleur rendu possible les meilleur expériance possbile ». Ses réponses : « au début » = la conduite du pack (F7) ; correction = « Progressive, comparable » (F6) ; vitesse = « Oui, garder l'élan ».
- Enquête (méthode « débogage méthodique ») : le doublement du turbo n'a rien changé au frein à main (essai « frein à main 70 » identique avant et après : 80° en 1,38 à 1,40 s, glisse 44,5°). Dans ses enregistrements (`Saved/Claude/T02z/telemetrie/`, 10 mesures par seconde), la conduite de départ atteint 20° de glisse en 0,3 s avec un à-coup de rotation de 450 à 550 °/s², contre 0,6 s et 120 à 250 °/s² pour la conduite du pack. Trace pas à pas (60 Hz) : deux coups secs, (1) à l'entrée, le plafond de rotation passait de l'adhérence à 110 °/s en un pas (le frein à main tout ou rien, en 0,05 s), (2) à la fin, la rotation était coupée net au-delà de `glisse_max_deg` (110 → 13 °/s en 0,3 s, au plafond de couple de 9 rad/s²). Et la voiture perdait l'élan : moteur coupé et 0,6 g de freinage (70 → 19 km/h).
- Corrigé (conduite neuve ; F6 garde l'entrée d'avant, serveur, répliquée pour l'invité) : l'effet du frein à main arrive en `frein_main_entree_s` = 0,4 s en courbe douce en S (rotation permise, accroche, freinage, poussée) ; la glisse se pose en douceur (`frein_main_tenue_par_s` = 3 : la rotation en plus de la trajectoire diminue avec les degrés qui restent jusqu'à 35°, le jeu contre-braque) ; l'élan : `frein_main_poussee_part` = 0,7 de la poussée gardée, freinage de 0,6 g sans gaz (demi-tour) à `frein_main_decel_gaz_g` = 0,2 g gaz à fond. Nouvel essai `HotPoint.T02p.Plat.*` « entrée en glisse » (la nouvelle puis celle d'avant, mêmes conditions) ; télémétrie : colonne `entree_ancienne`.
- Mesures à 60 images/s (depuis 80 km/h, Z + Espace + volant à fond) : nouvelle entrée 20° en 0,52 s, à-coup ≈ 280 °/s² sur 0,1 s, 92 % de la vitesse gardée, glisse qui se pose vers 35 à 39° ; entrée d'avant 0,40 s, 515 °/s², 32 %. Frein à main sans gaz à 70 km/h : 81° en 1,40 s, glisse 41,6°, redressée 0,40 s après.
- Comparaison avec les jeux célèbres (03/11, nuit ; 5 sous-agents : jeux arcade, jeux de drift et vraie voiture, mesures sur télémétrie publique, synthèse, vérification sceptique ; `Saved/Claude/T02u/etude/entree_derapage_jeux_celebres_03-11.json`, hors Git). Mêmes définitions que nos mesures (t20, à-coup sur 0,1 s, vitesse gardée) :

| Qui | 20° de glisse en | À-coup (sur 0,1 s) | Vitesse gardée | Angle tenu | Source |
| --- | --- | --- | --- | --- | --- |
| Nous avant T02u (F6) | 0,3 à 0,4 s | 450 à 550 °/s² | 69 % en jeu (créateur, Z), 32 % à l'essai sans gaz | 41 à 45° | enregistrements du créateur, essais |
| Notre pack DriftVehicleKit | 0,57 s (gaz) à 0,71 s | ≈ 256 (120 à 256) | 62 % | — | 5 entrées, enregistrements du créateur |
| Forza Horizon 4, frein à main | 0,34 s | 206 (153 à 286) | 63 à 65 % | ≈ 31° | geeooff/forza-data-web (Apache-2.0), 11 coups de frein à main, relu en entier |
| Assetto Corsa (MX-5, volant) | 0,64 s | 31 | 70 % | 21° | dasgringuen/assettoCorsaGym (CC-BY-4.0), 1 entrée |
| Forza Horizon 6 | — | — | — | 30 à 35° idéal, 40° au plus | Gameswelt, D. L. Brown, 18/05/2026 |
| Need for Speed Heat / 2015 | — | « trop de couple : la voiture claque en dérive » | — | — | moddeur cité par le dossier arcade |
| **Nous maintenant** | **0,46 à 0,50 s** | **178 à 240** | **92 à 96 % (1,5 s), 74 à 79 % (3 s)** | **≈ 39°** | `HotPoint.T02p.Plat.*` aux 3 cadences |

- Ce que la vérification a changé : le créateur donne des coups brefs (77 appuis : médiane 0,4 s, 70 % sous 0,45 s, déjà en virage 88 fois sur 100) ; une courbe en S les affaiblissait (14° pour 0,3 s) : remplacée par une montée régulière de `frein_main_entree_s` = 0,35 s (0,3 s → 20 à 23°, 0,4 s → 33 à 34°). Filet de sécurité ajouté : `frein_main_lacet_accel_max_rad_s2` = 4,2 (≈ 240 °/s²) dès que le frein à main agit (sans frein à main, la vivacité du volant ne change pas) ; `frein_main_decel_gaz_g` 0,2 → 0,15 (glisse de 3 s à 80 km/h : 69 → 75 %). Gardés : `frein_main_poussee_part` 0,7, `frein_main_tenue_par_s` 3, `frein_main_adherence` 0,65 (la monter ferait perdre de l'élan). La vitesse gardée de 85 % et plus est un choix du créateur (« garder l'élan ») : aucun jeu mesuré n'en garde autant.
- Essais ajoutés (`HotPoint.T02p.Plat.*`) : « entrée en virage » à 50, 80, 120 et 160 km/h (déjà en virage, Espace 1,5 s : 20° entre 0,40 et 0,65 s, à-coup ≤ 250, vitesse ≥ 85 %, 80 % à 50 km/h), « coup bref » 0,3 s (≥ 20°) et 0,4 s (≥ 30°), « glisse longue » 3 s à 80 et 120 km/h (≥ 70 %). L'à-coup se mesure sur 6 pas de physique (`NombrePas` des mesures du pas), la même fenêtre à toutes les cadences (à 144 images/s, une fenêtre en temps d'images comptait parfois 7 pas : +16 %).
- Série complète `HotPoint.T02p` + `HotPoint.T02t` : 26 verts d'un seul passage (739 s, `Saved/Claude/T02u/entree_final/`) ; réseau : plus grand saut chez l'invité 43 à 44 cm, 0 téléportation ; `Build.bat` 0.
- Idées pour plus tard (dossier) : aide douce au contre-braquage au clavier (direction Standard de Forza) ; glisse entretenue au gaz après le lâcher d'Espace (rejoint la livraison 2) ; glisse qui remplit le turbo (Burnout, Hot Pursuit, Unbound).

## S17 (12/11) : dérapage borné et boost

- Note du créateur (12/11) : « le dérapage fait trop déraper la voiture ; l'effet de boost doit être vraiment beau, là ce n'est pas le cas » ; « une conduite très arcade ». L'entrée PROGRESSIVE (F6) est validée et reste.
- **Dérapage** (détail et mesures : `TASKS/T02p-conduite-poursuite.md`, « S17 conduite arcade ») : la cause mesurée était l'après-Espace (la voiture continuait de pivoter : 71° de glisse, 1,5 s pour revenir). Fait : contre-braquage automatique après le lâcher (`sortie_glisse_par_s` 8, `sortie_glisse_seuil_deg` 8, nouvelles colonnes de `Data/ConduitePoursuite.csv`) ; `frein_main_adherence` 0,65 → 0,3 (l'élan, avec l'adhérence en virage passée à 2,8 g) ; `glisse_max_deg` 35 → 25 (angle tenu 32° au lieu de 39°) ; `frein_main_decel_g` 0,6 → 0,8 (demi-tour sans gaz : 81° en 1,5 s) ; `frein_main_entree_s` 0,35 → 0,4 (20° en 0,42 à 0,50 s, à-coup ≤ 240 °/s²). Résultat : sortie sous 10° en 0,40 à 0,58 s, 87 à 99 % de la vitesse gardés.
- **Boost** (repères : *Rocket League*, *Mario Kart 8*, *NFS Heat* / *Unbound*, *Burnout Paradise*, *Forza Horizon*, *Fortnite*, *ROB RUN*) : le créateur jouait avec « H effets NON », donc **sans la flamme** : il ne voyait que 48 traits de 2 px à 35 % et un tremblement de 1 cm. Fait par le code, sans nouvel asset (`UHotPointTurboEcran`, `Data/Effets.csv`) : champ de vision +10° (+6° de coup au départ, en 0,35 s), anneau blanc du centre vers les bords au départ, 72 pointes blanches façon manga (9 px au bord, 75 %), aberration chromatique 2,5, vignette 0,6, flou de mouvement 0,5, saturation 1,2 au niveau des lignes ; flamme `NS_FlammeTurbo` visible même avec H NON (`turbo_flamme_toujours`) ; le lanceur part en « effets du pack NON » (`-HotPointEffetsPackNon`). Tout suit `Tableau.bTurbo`, décidé par le serveur. Essai `HotPoint.T02t.Turbo.Boost` (champ plein en 0,15 s, rendu en 0,6 s, coup de 6° sans saut de plus de 0,67° par image). Demande d'assets non bloquante (flamme et traînées dessin animé) : `TASKS/ASSETS-A-FOURNIR.md`, étape 0.

## Rapport de l'agent (10 lignes maximum)

- Fait : livraison 1 (turbo doublé, 03/11) ; entrée en glisse progressive (03/11, validée le 12/11) ; S17 (12/11) : dérapage borné qui se referme seul, boost « dessin animé » (section S17 plus haut).
- Preuve : `HotPoint.T02p.Plat.*` (« dérapage borné 80 », coups brefs, entrées en virage), `HotPoint.T02t.Turbo.*` (dont `Boost`), `T02t.Reseau`, `T02q` verts le 12/11 ; mesures dans `TASKS/T02p-conduite-poursuite.md` (Résultats S17).
- Reste : l'essai du créateur (`Tools\Essayer_poursuite.bat`) ; ensuite seulement la glisse à paliers (livraisons 2 à 4).
- Risques : le boost à l'écran n'a été vérifié que par les essais (sans rendu) ; la flamme `NS_FlammeTurbo` reste simple (demande d'assets ouverte).
- Budget consommé : S17, une soirée (4 compilations, une trentaine de passages d'essais).
