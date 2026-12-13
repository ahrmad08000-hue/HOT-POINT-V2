# Recherche : arme, visée et saut — référentiel et méthode

> Étude documentaire écrite le 15/11/2026 à 23 h 30, pour la session chef, d'après `TASKS/GRILLE-arme-visee-deplacement.md`. Rien d'autre n'a été modifié : ni code, ni Unreal, ni compilation, ni téléchargement. Les packs du créateur n'ont pas été ouverts.
> **Légende** : **[V]** = fait vérifié avec une source (S1, S2… renvoient à la liste du §6) ; **[C]** = pratique courante, sans source précise ; **[A]** = mon avis. « non vérifié 5.8 » = la documentation trouvée ne couvre pas Unreal 5.8.
> **Conventions** : la **dispersion** (écart au hasard des balles autour du point visé) est donnée en **angle total du cône**, en degrés (à 10 m, 1° ≈ 17 cm de large) ; le **recul** (la visée qui monte à chaque tir) en degrés par tir ; vitesses en m/s ; 100 unités Unreal = 1 m.
> Beaucoup de chiffres de jeux viennent de la communauté (fichiers du jeu lus par des joueurs, mesures) et changent avec les mises à jour : ce sont des **repères**, pas des vérités.

## 0. L'essentiel

- **Le défaut « dispersion oubliée » ne dépend pas du pack** : c'est le cerveau de l'arme (notre code serveur et nos tables). Il faut le même modèle, quel que soit le corps du joueur : dispersion de base + « chaleur » (dispersion qui grossit à chaque tir puis redescend) + multiplicateurs selon l'état (immobile, marche, course, accroupi, en l'air) + recul en motif + même tirage au hasard chez le joueur et chez le serveur. C'est ce que font CS2, Valorant et l'exemple Lyra d'Epic (§3).
- **Le défaut « sauts pas naturels » dépend du corps** (composant de déplacement et animations). Un saut paraît naturel quand il dure environ **0,6 à 0,7 s** en l'air, descend plus vite qu'il ne monte, qu'on ne freine pas en plein vol, et que la réception se voit et se sent (§2).
- **Piste concrète [A]** : les gabarits d'Unreal 5.8 freinent fort en l'air (`BrakingDecelerationFalling` 1500, vérifié dans les fichiers du moteur, S42) et sautent haut et lentement (1,28 m, 1,02 s). Si le pack a gardé ces valeurs, c'est une cause probable du saut « pas naturel ». À mesurer dans l'essai du §5.

Valeurs de départ des paramètres qui comptent le plus pour la sensation [A, d'après les références du §1] :

| Paramètre | Fusil d'assaut | Pistolet | Repères |
|---|---|---|---|
| Recul vertical par tir, et son retour | 0,45–0,6° par tir ; retour de 60–70 % après 0,12 s | 1,2–1,8° par tir ; retour de 80 % entre deux tirs | CS2, Valorant, Tarkov |
| Dispersion à la hanche / en visée | 3° / 0,25° | 2,5° / 0,5° | Valorant Vandal 0,25 / 0,157 (jeu tactique, plus serré) |
| Dispersion selon l'état | marche ×1,5 ; course ×3 ; accroupi ×0,75 ; en l'air ×5 | idem, en l'air ×4 | CS2 : en mouvement ≈ 27 × immobile |
| Chaleur : croissance par tir et retour | +0,4° par tir (plafond 8°) à la hanche, +0,06° en visée (plafond 1,2°) ; retour complet en 0,4 s après 0,12 s | +0,6° (plafond 6°) ; retour 0,3 s | CS2 AK : retour 0,37 s |
| Temps de mise en joue ; course → tir | 230–280 ms ; 200–230 ms | 140–180 ms ; 120 ms | Warzone : 270–350 ms ; 190–252 ms |
| **Saut** : hauteur et montée | 1,0 m en 0,36 s → `JumpZVelocity` ≈ 555, `GravityScale` ≈ 1,57 | | CS2 ≈ 0,76 s en l'air |
| **Saut** : gravité à la descente | × 1,4 de la montée → 0,66 s en l'air au total | | Pittman (GDC 2016) |
| **Saut** : contrôle et freinage en l'air | `AirControl` 0,2 ; `BrakingDecelerationFalling` 200–400 | | Unreal : 0,05 / 0 par défaut |

## 1. Référentiel, ligne par ligne (les 65 lignes de la grille)

Chaque ligne : ce que font les grands jeux (avec chiffres quand ils existent), une valeur de départ pour un fusil d'assaut et pour un pistolet, les sources. Les valeurs de départ sont **[A]** sauf mention.

### A. Le tir

| n° | Référence (grands jeux) | Départ fusil | Départ pistolet | Sources |
|---|---|---|---|---|
| 1 | Cadence [V] : CS2 AK-47 600 coups/min ; Valorant Vandal 9,75 coups/s à la hanche ; Ghost 6,75/s ; Apex R-301 entre 672 et 816/min selon les saisons | 600–700/min | coup par coup, plafond serveur 5–6 coups/s | S1 S4 S6 S8 |
| 2 | Mode de tir [C] : automatique pour les fusils, coup par coup pour les pistolets, rafale rare (Fortnite) ; sélecteur dans PUBG et Tarkov | auto + coup par coup (touche) | coup par coup | S10 |
| 3 | Dégâts par zone [V] : CS2 tête ×4 ; Valorant Vandal 160/40/34 (tête ×4, jambes ×0,85), Ghost 105/30/26 (tête ×3,5) ; Fortnite fusil tête ×1,5 ; Apex R-301 28/14 (×2) ; Warzone AK-74 tête ×1,2 puis ×1,12 ; PUBG tête ×2,5, membres ×0,9 (guide non daté). [A] ×4 = jeu tactique « une balle » ; un jeu d'extraction à la 3e personne vise plutôt ×1,5–2 | tête ×1,75, corps ×1, membres ×0,85 | tête ×2–2,5, membres ×0,85 | S1 S5 S6 S9 S10 S12 S14 |
| 4 | Baisse avec la distance [V] : CS2 ×0,98 tous les 500 unités (≈ 12,7 m) ; Vandal aucune baisse ; Ghost 30 → 25 au-delà de 30 m ; PUBG plancher 75 % (5,56 vers 450 m) ; Lyra : courbe `DistanceDamageFalloff` | 100 % jusqu'à 30 m, puis 75 % à 80 m | 100 % jusqu'à 15 m, puis 70 % à 40 m | S1 S5 S6 S14 S17 |
| 5 | Portée utile [V] : Lyra borne le tracé par `MaxDamageRange` ; [C] en ville, combats sous 100 m | tracé 300 m, efficace 0–120 m | tracé 150 m, efficace 0–40 m | S17 |
| 6 | Balle instantanée ou projectile (balle qui voyage et tombe) [V] : fusils de Fortnite instantanés ; [C] CS2 et Valorant instantanés ; Apex, PUBG, Tarkov à projectile | instantanée [A : ville, distances courtes, compensation du retard plus simple] ; projectile plus tard pour un fusil de précision | instantanée | S11 |
| 7 | Traversée des matières [V] : CS2 pénétration 2 (AK) ; Valorant faible/moyenne/forte (Ghost moyenne) ; ARC Raiders : valeur par munition ; Lyra : `MaterialDamageMultiplier` par matière | une traversée : bois ×0,6, vitre ×0,9, tôle ×0,5, béton 0 | bois ×0,5, vitre ×0,9, tôle 0 | S1 S6 S15 S17 |
| 8 | **Dispersion de base** [V] : Valorant Vandal premier tir 0,25 (hanche) et 0,157 (visée), unité non publiée ; CS2 AK « inaccuracy » debout 0,0064 (unité du moteur) ; [C] Warzone, ARC Raiders : forte à la hanche, faible en visée | hanche 3°, visée 0,25° | hanche 2,5°, visée 0,5° | S4 S1 |
| 9 | **Selon l'état** [V] : CS2 AK en mouvement ≈ 27 × immobile, accroupi −25 % ; Valorant (9.10) marche 3, course 6 ; Valorant (2.02) fusils : course 5,0, marche 1,1, accroupi en marchant 0,8 ; CS2 : précis sous ≈ 34 % de la vitesse maximale (seuil mesuré par les joueurs) ; Lyra : un multiplicateur par état (visée, immobile, accroupi, en l'air) avec une vitesse de passage d'un état à l'autre | immobile ×1, marche ×1,5, course ×3, sprint = tir impossible, accroupi ×0,75, en l'air ×5, glissade ×2,5 ; passage en 0,15–0,25 s ; seuil « immobile » ≤ 30 % de la vitesse | idem, en l'air ×4 | S2 S3 S7 S23 S25 S18 |
| 10 | **Croît à chaque tir, puis revient** [V] : CS2 AK retour à la précision en 0,37 s debout, 0,31 s accroupi ; Lyra : « chaleur » à trois courbes (chaleur → dispersion, chaleur → chaleur ajoutée par tir, chaleur → refroidissement par seconde) et un délai avant refroidissement ; exemple d'un greffon pour Lyra : 2° → 12° | +0,4°/tir à la hanche (plafond 8°), +0,06°/tir en visée (plafond 1,2°) ; délai 0,12 s ; retour complet 0,35–0,45 s | +0,6°/tir (plafond 6°), visée +0,15° (plafond 1,5°) ; retour 0,3 s | S2 S18 S19 |
| 11 | Premier tir précis [V] : fusils de Fortnite « First Shot Accuracy » ; Valorant : le Vandal n'a volontairement pas de premier tir garanti ; Lyra : option de premier tir précis (nom `bAllowFirstShotAccuracy` de mémoire, à revérifier) | oui, en visée et immobile, après 0,3 s sans tirer | oui, après 0,25 s | S11 S22 |
| 12 | Recul vertical par tir [V] : CS2 AK « recoil magnitude » 30, variance 70 (unités du moteur) ; Valorant « Tap Efficiency » : quelques tirs précis avant que le recul monte ; Tarkov : recul vertical et horizontal notés par arme | 0,45–0,6°/tir pour les 5 premiers, puis 0,3° (palier) | 1,2–1,8°/tir | S1 S24 S30 |
| 13 | Recul de côté [C] : CS2 motif fixe qu'on apprend ; [V] Valorant motif « semi-aléatoire » ; [C] Apex motifs fixes | motif fixe par arme (table) ±15 % de hasard tiré sur la graine commune ; côté ±0,15–0,25°/tir | ±0,2° | S24 |
| 14 | Retour du recul à l'arrêt [V] : CS (réglages de la console) retour linéaire 18, retour de vitesse 4,5 ; CS2 : la secousse suit l'image, le retour suit le rythme du serveur (constat de joueurs) | après 0,12 s, la vue redescend de 60–70 % du recul à ≈ 10°/s ; ce que le joueur a compensé à la souris reste compensé | redescend de 80 % entre deux tirs | S26 |
| 15 | Visée contre hanche [V] : Valorant en visée : dispersion plus faible mais cadence −10 % (Vandal 9,75 → 8,78) ; [C] CoD, Apex : même recul, moins de dispersion | recul en visée ×0,85 ; dispersion en visée = 8 % de la hanche | recul ×0,9 | S4 |
| 16 | Secousse de l'écran [V] : CS « view punch » 0,055 par défaut ; [C] petite secousse que le joueur peut réduire | 0,15–0,3°, 0,08 s ; réglage joueur | 0,3° | S26 |
| 17 | Visée dérangée quand on est touché [V] : CS2 « aim punch » décidé par le serveur, réduit par l'armure ; Valorant « tagging » : ralentissement de 70 % (2020), 25 % à travers un mur | secousse 0,8° revenue en 0,2 s (moitié en visée) ; ralenti 25 % pendant 0,3 s | idem | S27 S28 |

### B. La visée

| n° | Référence (grands jeux) | Départ fusil | Départ pistolet | Sources |
|---|---|---|---|---|
| 18 | Temps de mise en joue [V] : Warzone AK-74 270 → 285 ms ; un autre fusil 300 → 350 ms ; [C] pistolets 150–200 ms | 230–280 ms | 140–180 ms | S12 S13 |
| 19 | Zoom selon le viseur [V] : Fortnite fusil à lunette ×2 ; [C] point rouge ×1,1–1,3, lunettes ×2 à ×4 | ×1,2 ; à la 3e personne, caméra rapprochée et champ de vision −15 % | ×1,1 | S10 |
| 20 | Sensibilité en visée [V] : CoD multiplicateur 1,00 par défaut ; mode « distance à l'écran 133 % » (règle de joueurs) | sensibilité relative au zoom, coefficient 1,33 ; c'est un réglage du joueur | idem | S29 |
| 21 | Balancement, respiration [V] : Tarkov, la prise en main (« ergonomie ») règle le balancement et la vitesse de visée ; [C] retenir sa respiration à la lunette | ≤ 0,05° immobile en visée, 0,2–0,3° en marchant ; cycle de 3–4 s | 0,1° | S30 |
| 22 | Ralenti en visée [V] : Warzone a une vitesse en visée séparée de la vitesse normale ; [C] Valorant ralentit en visée | 60–70 % de la course | 70–75 % | S31 |
| 23 | Arme sur l'œil [V] : le gabarit 1re personne d'Unreal 5.8 donne aux bras et à l'arme leur propre champ de vision (70°) et une échelle 0,6, pour qu'ils ne rentrent pas dans les murs ; [V] à la 3e personne, on trace depuis la caméra puis du canon vers ce point (*Monday Night Combat*) | 1re : viseur sur l'axe de la caméra ; 3e : tracé caméra puis tracé canon | idem | S42 S41 |
| 24 | Réticule qui montre la vraie dispersion [C] : Fortnite, CoD : le réticule s'ouvre avec la dispersion | rayon calculé depuis la même valeur que le serveur [A] | idem | S10 |
| 25 | Viseurs [C] : point rouge, holographique, hausse et guidon, lunettes ×2 à ×8 (accessoires dans Apex, Warzone) | point rouge ou hausse | hausse | — |
| 26 | Épaule gauche/droite [C] : The Division, Fortnite, PUBG, ARC Raiders ont une touche (non vérifié jeu par jeu) | touche, bascule en 0,2 s | idem | — |
| 27 | Arme qui se relève contre un mur [C] : Tarkov, Arma, Ready or Not ; [V] *Monday Night Combat* : si le canon est bloqué, la balle touche l'obstacle | tracé de 70 cm depuis l'épaule : arme relevée, tir sur l'obstacle | 50 cm | S41 |
| 28 | Aide à la visée manette [V] : Apex 0,4 sur PC et 0,6 sur console (mesures de joueurs), puis −25 % sur PC (saison 22) ; deux parties : ralentissement près de la cible et rotation qui suit | ralentissement 40 %, rotation 0,25, manette seulement | idem | S33 |

### C. Le maniement

| n° | Référence (grands jeux) | Départ fusil | Départ pistolet | Sources |
|---|---|---|---|---|
| 29 | Sortir et ranger [V] : Valorant Vandal 1,0 s (fiche) mais 0,6 s mesuré par des joueurs | sortir 0,7 s, ranger 0,4 s | sortir 0,4 s, ranger 0,3 s | S34 |
| 30 | Changement d'arme [C] : touches 1-2-3, molette, « arme précédente » ; changer annule la recharge | délai = ranger + sortir | — | — |
| 31 | Recharge [V] : CS2 AK 2,5 s ; Valorant Vandal 2,5 s ; Apex R-301 2,4 s chargeur entamé ; [C] plus long si vide, annulable | entamé 2,3 s, vide 2,9 s ; balles comptées à 70 % de l'animation ; annulable avant | 1,5 s / 1,9 s | S1 S4 S8 |
| 32 | Chargeur et réserve [V] : CS2 AK 30 + 90 ; Ghost 15 ; R-301 18 | 30 ; réserve selon l'inventaire (extraction) | 12–15 | S1 S6 S9 |
| 33 | Course → tir [V] : Warzone AK-74 190 → 215 ms ; CR-56 252 → 200 ms | 200–230 ms | 120 ms | S12 |
| 34 | Tir en saut, élan, glissade [V] : Lyra a un multiplicateur « en l'air » ; CS et Valorant punissent fort le tir en l'air ; [A] appliquer les règles du projet du 15/11 par-dessus | en l'air ×5 (hanche), ×2 en visée ; glissade ×2,5 | ×4 | S18 |
| 35 | Poids et vitesse [V] : CS2 215 unités/s avec l'AK contre 250 au couteau (−14 %, valeur connue) ; Apex 6,5 m/s arme sortie contre 7,4 rangée (−12 %) ; Tarkov : le poids compte autant que la prise en main | −8 à −10 % | −0 à −3 % | S1 S32 S30 |
| 36 | Corps à corps : **non trouvé** (chiffres) ; [C] coup de crosse dans Apex et CoD | 0,6 s, 35–50 dégâts, 1,5 m | idem | — |

### D. Les retours (ce qu'on voit et ce qu'on entend)

| n° | Référence (grands jeux) | Départ | Sources |
|---|---|---|---|
| 37 | Flamme, trait, impacts [V] : Lyra joue un effet de tir chez le tireur et un effet d'impact par cible (« GameplayCue », un effet déclenché par un nom) ; [C] impact selon la matière | effets par matière, dans une table | S16 |
| 38 | Douilles [C] : présentes dans Tarkov, CoD | une par tir, 3 s, sans collision en réseau | — |
| 39 | Sons : **non trouvé** (chiffres) ; [C] couches près / loin, écho en intérieur, « queue » du tir, clic à vide | près < 30 m, moyen 30–150 m, loin > 150 m | — |
| 40 | Marque de touche [V] : Lyra affiche la marque tout de suite chez le tireur, puis garde celles que le serveur confirme | marque immédiate, couleur confirmée par le serveur, marque spéciale à l'élimination | S16 |
| 41 | Flèche d'origine du tir reçu [C] : tous les jeux cités | 1,5 s autour du réticule | — |
| 42 | Vibration de la manette [C] | courte au tir, forte quand on est touché | — |
| 43 | Recul de l'arme à l'image [C] : mouvement calculé (en arrière et vers le haut) | 2–3 cm et 1,5° (fusil), 1,5 cm et 3° (pistolet), retour 0,12 s | — |
| 44 | Réticule, point rouge [C] | réticule caché en visée, le viseur prend le relais | — |

### E. Le réseau

| n° | Référence (grands jeux) | Départ | Sources |
|---|---|---|---|
| 45 | Le serveur décide [V] : Valorant a un serveur maître « pour limiter les triches » ; [V] Lyra laisse le joueur décider de ses touches (le contrôle serveur est réglé sur « toujours vrai ») | cadence, munitions, tracé et dégâts au serveur | S36 S20 |
| 46 | Compensation du retard (le serveur remonte le temps pour voir ce que le tireur voyait) [V] : jeux Source : 1 s d'historique, positions et boîtes de touche remontées, retard d'affichage 100 ms ; Valorant : remontée plafonnée ; Unreal n'en a pas d'intégrée (communauté) | historique 0,5 s des boîtes de touche ; plafond 200 ms ; au-delà, pas de remontée | S37 S36 S40 |
| 47 | Tir affiché tout de suite [V] : Lyra joue l'effet localement ; Valorant prédit le mouvement chez le joueur et le corrige rarement | flamme, son et munition affichés au clic | S16 S36 |
| 48 | **Même dispersion chez le joueur et le serveur** [V] : moteur Source : le hasard part d'une graine (nombre de départ du tirage) égale au numéro de la commande du joueur, donc même résultat des deux côtés ; Garry's Mod : `util.SharedRandom` | graine = numéro du tir + arme + « sel » de partie donné par le serveur | S38 |
| 49 | Bornes contre la triche [A] | cadence +10 % au plus ; départ du tir à moins de 1 m de la position serveur ; munitions ; angle comparé à la dernière visée connue ; plafond de remontée | — |

### F. Le déplacement

| n° | Référence (grands jeux, Unreal) | Départ | Sources |
|---|---|---|---|
| 50 | Vitesses [V] : Apex marche 3,8 m/s, sprint 7,4 (6,5 arme sortie) ; Warzone sprint ≈ 7 m/s (record 7,71) ; CoD MW III : base 4,8, sprint 5,5, sprint tactique 6,8 ; Valorant couteau 6,75 m/s ; CS2 AK 215 unités/s ; Unreal 6 m/s par défaut, gabarit 3e personne 5 m/s | marche lente 1,8 ; course 4,8 ; sprint 6,5 ; accroupi 2,2 (m/s) ; pistolet +3 % | S32 S31 S34 S1 S42 |
| 51 | Accélération et freinage [V] : Valorant arrêt complet en 0,16 s depuis la course, précision « marche » en 0,055 s ; Unreal par défaut : accélération 20,48 m/s², freinage 20,48 m/s², frottement 8 | course atteinte en 0,25 s ; arrêt en 0,15 s | S21 S42 |
| 52 | **Saut : hauteur et durée** [V, calculé] : CS2 (impulsion 301,99, gravité 800) ≈ 57 unités (≈ 0,8 × la taille du joueur), 0,76 s en l'air ; Unreal 5.8 par défaut (`JumpZVelocity` 420) : 0,90 m et 0,86 s ; gabarit 3e personne 5.8 (500) : 1,28 m et 1,02 s. Repère physique : un humain qui saute de 0,5 m reste 0,64 s en l'air | 0,95–1,05 m ; 0,62–0,68 s en l'air | S43 S42 |
| 53 | **Gravité montée / descente** [V] : Pittman (GDC 2016) règle le saut par sa hauteur et son temps, avec une gravité plus forte à la descente ; Mario triple la gravité après le sommet (Swink, cité) ; Unreal : `GravityScale` 1 par défaut, 2,5 dans la variante « plateforme » du gabarit 5.8 | montée : `GravityScale` 1,57, `JumpZVelocity` 555 ; descente ×1,4 | S44 S42 |
| 54 | Contrôle en l'air [V] : Unreal `AirControl` 0,05 par défaut, 0,35 (gabarit 3e), 0,5 (gabarit 1re) ; `BrakingDecelerationFalling` (freinage en chute) 0 par défaut, 1500 dans les gabarits ; Tarkov a ajouté de l'inertie aux sauts | `AirControl` 0,2 ; freinage en chute 200–400 | S42 S30 |
| 55 | Saut mis en mémoire, tolérance au bord [V] : Celeste fait les deux (Maddy Thorson) ; 5 images ≈ 83 ms d'après le wiki des joueurs ; guides : 100–150 ms | tolérance 0,1 s ; mémoire 0,12 s | S45 |
| 56 | Hauteur selon l'appui [V] : Unreal `JumpMaxHoldTime` 0 par défaut (hauteur fixe) ; [C] les jeux de tir gardent une hauteur fixe | fixe | S42 |
| 57 | **Réception** [V] : l'exemple d'Epic (GASP) choisit une réception légère ou lourde selon la vitesse d'arrivée ; CS2 : courte perte de précision et de vitesse à l'atterrissage (guides) | légère : 85 % de vitesse pendant 0,12 s ; lourde (chute > 2,5 m) : 50 % pendant 0,35 s ; dispersion ×2 pendant 0,2 s | S47 S25 |
| 58 | Double saut, élan, glissade [V] : Warzone sprint tactique court qui se recharge ; [C] glissade dans Apex et CoD ; [A] pas de double saut (ton réaliste) ; règles du projet du 15/11 | glissade 0,7 s si elle est gardée | S31 |
| 59 | Franchissement [V] : GASP sait enjamber, grimper et descendre ; il choisit l'animation par « motion matching » (à chaque instant, le moteur prend dans une grande base le bout d'animation le plus proche du mouvement voulu) et la recale par « motion warping » (déformer l'animation pour qu'elle arrive pile sur le rebord) | enjamber ≤ 1,1 m ; grimper ≤ 2,2 m | S47 S48 |
| 60 | Pentes et escaliers [V] : Unreal marche franchie 45 cm, pente marchable ≈ 45° par défaut | 40–45 cm, 45° | S42 |
| 61 | Caméra à la marche et à la réception [C] : 1re personne : léger balancement (désactivable), creux à la réception | creux 4 cm ; balancement ≤ 1 cm | — |
| 62 | Pas et sons de pas [V] : Valorant : la course s'entend, la marche est silencieuse ; CS2 : chute de 9 unités ou moins silencieuse | course audible ≈ 25 m, marche ≈ 5 m | S35 S43 |
| 63 | Endurance [V] : Warzone sprint tactique limité ; [C] Apex sprint illimité ; Tarkov endurance | sprint illimité + sprint rapide de 4 s [A] | S31 |
| 64 | **Transitions** (départ, arrêt, demi-tour) [V] : « motion matching » (Ubisoft, GDC 2016 ; Fortnite depuis le chapitre 5 ; GASP) ; [C] sinon animations de départ, arrêt, demi-tour, calées sur la distance parcourue | départ 0,2–0,3 s ; arrêt 0,2 s ; demi-tour 0,3 s | S50 S51 S47 |
| 65 | Déplacement en réseau [V] : le composant de déplacement d'Unreal (« CMC ») prédit chez le joueur et corrige ; GASP n'est pas prévu pour le réseau : saccades signalées en 5.5, trajectoire à répliquer (greffon tiers) ; « Mover » (son successeur) encore expérimental, incompatible avec Iris (forums 5.8) | garder le CMC ; nos états (sprint, visée) passés par ses « drapeaux compressés » (petits bits envoyés à chaque mouvement) | S53 S55 |

## 2. Les sauts « naturels »

**Ce qui fait qu'un saut paraît naturel** (sources S43 à S47, S42) :
1. **La durée en l'air plus que la hauteur.** [A] On juge un saut à son temps : 0,6–0,7 s paraît humain, même si la hauteur (1 m) est plus forte que dans la réalité. Un saut de 1 s (gabarit 5.8) « flotte ». Repère calculé : CS2 0,76 s.
2. **Descendre plus vite que monter.** [V] Pittman (GDC 2016) : choisir la hauteur et le temps de montée, en tirer la vitesse de départ et la gravité ; une gravité plus forte à la descente. Formules [V, S44] : `vitesse = 2 × hauteur / temps de montée` ; `gravité = 2 × hauteur / temps de montée²`. Pour 1,0 m en 0,36 s : vitesse 5,55 m/s, gravité 15,4 m/s² (`GravityScale` 1,57). Descente ×1,4 : 0,30 s. Total 0,66 s.
3. **Pas de freinage en plein vol.** [A] Un corps qui saute garde son élan. Avec `BrakingDecelerationFalling` 1500 et `AirControl` 0,35 (gabarits 5.8), lâcher la touche arrête presque le personnage en l'air : c'est très « jeu vidéo ». Départ : `AirControl` 0,2 et freinage en chute 200–400. Attention [V, S42] : Unreal double le contrôle en l'air quand on va lentement (`AirControlBoostMultiplier` 2 sous 25 cm/s) ; le mettre à 1 si le saut sur place paraît trop dirigeable.
4. **Tolérance au bord et saut mis en mémoire.** [V, S45] Sauter 0,1 s après avoir quitté un rebord ; appuyer 0,12 s avant d'atterrir et sauter dès le contact. Le joueur ne les voit pas, mais il sent que « le jeu obéit ».
5. **Hauteur fixe** dans un jeu de tir [C] : plus lisible pour viser ; `JumpMaxHoldTime` reste à 0.
6. **Une réception qui se voit et se sent.** [V, S47] GASP sépare réception légère et lourde selon la vitesse. [A] Court ralenti (0,12 s à 85 %), plus fort après une grande chute ; dispersion ×2 pendant 0,2 s ; à la 1re personne, la caméra plonge de 3–6 cm et l'arme descend un peu ; un son de réception selon le sol.
7. **Des transitions sans coupure.** [C] À la 3e personne : départ immédiat au clic (on ne retarde jamais le décollage pour l'animation), boucle en l'air, réception choisie d'après le temps qui reste avant le sol (le moteur peut le prédire). [V, S47 S49] Le « motion matching » de GASP le fait sans écrire chaque transition à la main.

**Comment on le règle dans Unreal** (vérifié dans les fichiers du moteur 5.8, S42) :
- Dans le composant de déplacement : `JumpZVelocity` (vitesse de départ, 420 par défaut), `GravityScale` (1), `AirControl` (0,05), `AirControlBoostMultiplier` (2) et `AirControlBoostVelocityThreshold` (25), `BrakingDecelerationFalling` (0), `FallingLateralFriction` (0) ; sur le personnage : `JumpMaxHoldTime` (0) et `JumpMaxCount` (1).
- **La gravité plus forte à la descente** demande du C++ : une classe fille du composant qui réécrit `GetGravityZ()` (fonction « virtuelle », donc remplaçable : `CharacterMovementComponent.h` ligne 1331) quand la vitesse verticale devient négative. **La tolérance au bord** se fait en réécrivant `CanJumpInternal_Implementation()` (`Character.h` ligne 873) avec l'heure de sortie du rebord notée dans `OnWalkingOffLedge` (ligne 973).
- **Piège réseau [A]** : ces règles doivent tourner dans le code de déplacement prédit, des deux côtés, à l'identique. Changer `GravityScale` depuis un Blueprint seulement chez le joueur donne des corrections du serveur (saccades). Le saut voyage déjà dans le « drapeau » de saut du mouvement envoyé au serveur ; la mémoire de saut doit rester dans ce chemin.
- **Piège du pack [A]** : un Blueprint ne peut pas changer la classe du composant de déplacement qu'il hérite. Pour mettre notre composant C++ sous le pack, il faut lui donner un parent C++ à nous (« reparenter ») : c'est un point clé de l'essai du §5.
- **Motion warping** [V, S48] : déforme une animation à mouvement intégré (« root motion ») pour arriver sur une cible (rebord, fenêtre). Utile pour enjamber et grimper, pas pour le saut simple.

## 3. Comment les grands jeux et les bons projets Unreal construisent le tir

**Tables par arme.** [V] CS2 garde chaque arme dans un fichier de réglages (S1) ; Lyra met les réglages dans des données et des courbes (S16 S17). Chez nous : une ligne par arme dans un CSV de `Data/` [A], avec : cadence, mode, dégâts par zone, baisse avec la distance, portée, traversée par matière ; dispersion de base (hanche, visée), multiplicateurs par état et vitesse de passage ; chaleur (ajout par tir, plafond, délai, retour) ; premier tir précis ; recul (motif, hasard, retour, facteur en visée) ; temps (visée, course → tir, sortir, ranger, recharge entamée et vide, moment où les balles comptent) ; balancement ; zoom ; ralenti en visée ; vitesse du joueur.

**Le modèle de dispersion de Lyra** (exemple de tir multijoueur d'Epic). [V, S18 S19] Après chaque tir réussi, l'arme ajoute de la « chaleur » ; trois courbes lisent la chaleur : dispersion, chaleur ajoutée par tir, refroidissement par seconde ; le refroidissement attend un court délai. La dispersion finale = valeur de la courbe × multiplicateurs d'état (visée, immobile, accroupi, en l'air), chacun atteint progressivement. Un exposant concentre les tirs au centre du cône. Noms de mémoire, confirmés en partie par un greffon qui les reprend (S18) : `HeatToSpreadCurve`, `HeatToHeatPerShotCurve`, `HeatToCoolDownPerSecondCurve`, `SpreadRecoveryCooldownDelay`, `bAllowFirstShotAccuracy`, `SpreadAngleMultiplier_Aiming / _StandingStill / _Crouching / _JumpingOrFalling`, `SpreadExponent`. [V, S24] Valorant fait la même chose avec son « Error Power » (tirs attirés vers le centre).

**Recul et dispersion sont deux choses.** [C] Le recul déplace la visée (le joueur le corrige à la souris, c'est la compétence) ; la dispersion écarte la balle autour de la visée (le hasard). CS2 : motif fixe ; Valorant : motif semi-aléatoire avec quelques tirs précis au début (S24). Le recul s'applique à la caméra du joueur ; le serveur reçoit la direction de visée et la compare à la dernière qu'il connaît.

**Même tirage chez le joueur et chez le serveur.** [V, S38] Les jeux Source tirent le hasard d'une graine égale au numéro de la commande du joueur : la dispersion prédite à l'écran est exactement celle du serveur. [A] Chez nous : graine = numéro du tir + arme + sel de partie envoyé par le serveur (pour qu'un tricheur ne puisse pas la prévoir longtemps à l'avance).

**Prédiction et décision.** [V, S16] Lyra : le joueur calcule ses touches, les envoie au serveur, joue l'effet de tir tout de suite ; [V, S20] mais le serveur ne refait pas le tracé (contrôle réglé sur « vrai ») et il n'y a pas de compensation du retard. **On ne copie donc pas Lyra sur ce point.** [A] Notre chemin : chez le joueur, flamme, son, recul et munition affichés tout de suite ; message au serveur (numéro du tir, heure, départ, direction) ; le serveur vérifie la cadence, les munitions et la position, refait la dispersion avec la graine, **remonte le temps** des cibles (plafond 200 ms) et trace ; il applique les dégâts et confirme la marque de touche.

**Compensation du retard.** [V, S37] Jeux Source : le serveur garde 1 s de positions et remonte boîtes de touche et animations de la latence du tireur, en tenant compte du retard d'affichage (100 ms par défaut). [V, S36] Valorant : serveur maître, 128 calculs par seconde, remontée plafonnée (sinon un joueur à 500 ms tuerait quelqu'un déjà à couvert). [V, S39] Overwatch : « avantage au tireur ». [V, S40] Unreal n'a rien d'intégré : démonstration publique (boîtes attachées aux os, historique) et tutoriel qui coupe la remontée au-delà d'une latence. [A] C'est la ligne 46 la plus chère : à prévoir quelle que soit la base.

## 4. Trois bases possibles pour le joueur à pied

Rappel : notre cœur (santé, tir, munitions, chaleur, voiture) est déjà à nous et côté serveur ; il passe d'une base à l'autre. La vraie question est **le corps** : déplacement, animations, vue 1re et 3e personne.

**(A) Garder le pack RPG_Engine comme corps.** [A, faute de pouvoir l'ouvrir] Pour : le pistolet est déjà à 19,5/20, la visée refaite marche, rien à reconstruire. Contre : c'est un cadre de jeu de rôle, pas de tir de précision ; un gros Blueprint (fichier binaire qui ne se fusionne pas, à verrouiller, difficile à tester automatiquement) ; ses animations de saut et de déplacement fixent le plafond ; [C, S57] les kits Blueprint du commerce ont souvent des bugs de réplication et des limites d'une version du moteur à l'autre. Inconnu : ses réglages de déplacement et la façon dont son animation suit la vitesse verticale.

**(B) Garder notre cœur, changer le corps : personnage standard + animations GASP + nos tables d'armes.** Pour : [V, S47 S49 S51] GASP (déjà dans le projet) donne transitions, réception légère ou lourde et franchissement par « motion matching », la technique de Fortnite depuis le chapitre 5, qui la fait tourner pour 100 joueurs sur toutes les machines. Contre : [V, S53] GASP n'est pas prêt pour le réseau (saccades chez les clients en 5.5, trajectoire à répliquer par un greffon tiers, souci signalé avec Mover en 5.7.1) ; [V, S52] coût mesuré par un seul développeur en 5.7, sur un seul personnage : ≈ 0,25 ms par personnage pour choisir l'animation (contre 0,008 ms avec un automate classique), ≈ 0,5 ms au total sur les fils de calcul ; pour 14 joueurs et la police IA [A], prévoir l'automate classique pour les IA lointaines et une mise à jour moins fréquente au loin ; [V, S47] GASP est à la 3e personne et sa rotation sur place en visée est « en cours » : il faut lui ajouter une couche haute du corps avec l'arme (visée, recharge, sortir) et refaire la vue 1re personne. Les animations d'arme du pack peuvent sans doute être reciblées (non vérifié).

**(C) Repartir d'une base de tir en réseau.** Lyra [V, S56] : complet, multijoueur dès le premier jour, mais « une bête » : système de capacités (GAS) très complexe, interface CommonUI qui change à chaque version, beaucoup de Blueprints ; [V, S20] tir décidé par le joueur, pas de compensation du retard, donc à refaire pour « le serveur décide » ; version 5.8 de Lyra non vérifiée (Epic dit la mettre à jour à chaque version majeure). Un kit du commerce : mêmes risques que A, avec un deuxième Blueprint à auditer ; je n'ai pas évalué les deux kits du créateur (non ouverts, règle du créateur). [V, S56] Conseil répété sur les forums : garder son projet et **emprunter** des idées à Lyra.

| Base | Plafond de qualité | Effort relatif [A] | Risques principaux | Ce qu'on garde |
|---|---|---|---|---|
| A — pack | moyen à bon, fixé par ses animations (inconnu) | faible : 1 à 3 jours pour les lignes d'arme ; saut : selon l'essai | Blueprint binaire, logique cachée, saut lié aux animations du pack, chaque correction réseau à refaire dans le Blueprint | tout, y compris le pistolet 19,5/20 |
| B — personnage standard + GASP | haut (technique de Fortnite) | moyen à fort : 5 à 10 jours pour retrouver l'état d'aujourd'hui | réseau de GASP à finir, coût du motion matching, couche d'arme et vue 1re personne à refaire | le cœur serveur, les tables, la caméra, l'interface ; on perd l'intégration du corps du pack |
| C — Lyra ou kit | haut sur le papier, mais tir à refaire | très fort : plusieurs semaines | GAS, CommonUI, compatibilité 5.8 inconnue, tir client à reprendre | peu : les règles sont à réécrire dans le cadre choisi |

**Mon classement** : **1. B, 2. A, 3. C.** Raison principale : B traite la cause probable des sauts et des transitions (le corps) en gardant tout notre cœur, avec un plafond connu (Fortnite, GASP) ; A reste le bon choix si l'essai du §5 montre qu'on atteint les cibles sans toucher aux animations du pack, car il coûte bien moins. C est le dernier : on y referait le tir serveur et on paierait le poids de Lyra. **Certitude** : moyenne (≈ 60 %) entre B et A, l'essai doit trancher ; forte (≈ 85 %) que C est le moins bon ici. Rappel : `ARCHITECTURE.md` §5 et le socle gelé jusqu'au 21/11 : seul le créateur, avec le chef, change une base ; l'essai ne fait que fournir des preuves.

## 5. La méthode recommandée

Une équipe sérieuse fait dans cet ordre (c'est aussi la leçon du projet : un changement à la fois, et l'essai du créateur juge) :
1. **Grille complète** : remplir « Chez nous » et « Bloqué par le pack ? » des 65 lignes, avec une preuve par ligne (fichier, valeur, capture).
2. **Valeurs de départ tirées des références** (§1), écrites dans la table d'armes et une table de déplacement, avec la raison et le jeu de référence.
3. **Banc de mesure automatique** (sur une carte d'essai, 2 clients, latence simulée 100 ms et 1 % de pertes) qui mesure chaque paramètre et compare à la table (vert si à ±5 %) : 100 tirs sur un mur à 10 m avec graine fixe (taille du cône, croissance par tir, temps de retour) ; recul cumulé sur 10 tirs ; temps de mise en joue, course → tir, recharge, sortir et ranger ; **même impact chez le joueur et chez le serveur** (écart attendu : 0 cm) ; touche sur une cible qui court à 5 m/s avec et sans remontée du temps ; saut : hauteur, temps de montée, temps en l'air, distance en courant, ralenti à la réception ; départ et arrêt ; saccades vues par l'autre client.
4. **Seulement ensuite, l'essai de sensation du créateur**, une famille de réglages à la fois, note sur 20.
5. Réglage fin d'après ses notes, le banc gardant les valeurs sous contrôle.

**Essai de deux heures pour trancher entre A et B, avec des preuves** (sur une carte d'essai, hors `main`) :
- **0 h 00 – 0 h 15 — mesurer le pack tel qu'il est** : relever ses réglages de déplacement (`JumpZVelocity`, `GravityScale`, `AirControl`, `BrakingDecelerationFalling`) et mesurer hauteur, temps en l'air, freinage en l'air, réception. Hypothèse à vérifier : valeurs des gabarits (1,28 m ; 1,02 s ; arrêt net en l'air).
- **0 h 15 – 0 h 50 — A : atteindre les cibles sur le pack.** D'abord par les seuls réglages (`JumpZVelocity` 555, `GravityScale` 1,57, `AirControl` 0,2, freinage en chute 300). Puis gravité de descente ×1,4, tolérance 0,1 s et mémoire 0,12 s par notre composant C++ : il faut reparenter le Blueprint du pack sur notre classe C++. Noter : le reparentage marche-t-il, en réseau aussi ? L'animation suit-elle (pieds qui glissent, réception trop tôt ou trop tard) ? Si le pack joue un saut de durée fixe ou à mouvement intégré qu'il faudrait modifier, **c'est un argument pour B**.
- **0 h 50 – 1 h 25 — B : les mêmes cibles sur un personnage nu** (notre classe C++ et le même composant) avec l'animation de GASP déjà dans le projet. Mêmes mesures ; deux clients avec 100 ms : saccades chez l'autre joueur ? Coût par personnage dans l'outil de profilage d'Unreal (Unreal Insights).
- **1 h 25 – 2 h 00 — essai du créateur, à l'aveugle (A puis B, sans dire lequel)** : courir, s'arrêter, faire demi-tour, sauter, sauter par-dessus un muret, tomber de 3 m. Une note sur 20 pour chaque.
- **Règle de décision** : **A gagne** si (1) les cibles sont atteintes à ±10 % sans toucher aux animations du pack, (2) le reparentage tient en réseau, (3) la note de A ≥ note de B − 1. **Sinon B.** Si B saccade en réseau, l'écrire comme risque chiffré (réplication de la trajectoire) avant de décider.

## 6. Sources

Jeux (chiffres de communauté sauf mention) :
- S1 CS2 AK-47, fiche chiffrée : https://csdb.gg/weapon/ak-47
- S2 CS2, accroupi et temps de retour : https://csdb.gg/crouch-when-shooting/
- S3 CS2, mouvement ≈ 27 × : https://csdb.gg/how-to-aim-in-cs2/
- S4 Valorant Vandal (dispersion 0,25 / 0,157 ; cadence 9,75 / 8,775 ; recharge 2,5 s) : https://dotesports.com/valorant/guides/valorant-vandal-vs-phantom-vs-warden
- S5 Valorant, Riot (160 à la tête à toute distance) : https://playvalorant.com/en-us/news/dev/valorant-data-drop-phantom-vs-vandal/
- S6 Valorant Ghost : https://invenglobal.com/articles/11061/valorant-weapon-guide-the-ghost ; https://www.pcgamer.com/valorant-guns-damage-recoil-guide
- S7 Valorant 9.10, marche 3 / course 6 : https://www.hotspawn.com/?p=91749
- S8 Apex R-301 (saison 9) : https://forums.ea.com/discussions/apex-legends-feedback-en/apex-legends-r-301-carbine-stats-season-9-damage-handling-and-more/8498396
- S9 Apex dégâts (R-301 14/28, chargeur 18) : https://esports.gg/guides/apex-legends/apex-legends-gun-damage-cheat-sheet-for-season-18-all-weapons
- S10 Fortnite, armes et multiplicateurs : https://fortnite.fandom.com/wiki/Weaponry_(Battle_Royale)
- S11 Fortnite, premier tir précis, balle instantanée : https://fortnite.fandom.com/wiki/Hammer_Assault_Rifle ; https://fortnite.fandom.com/wiki/Combat_Assault_Rifle
- S12 Warzone, notes de mise à jour (AK-74, CR-56) : https://insider-gaming.com/all-weapon-buffs-nerfs-in-warzone-black-ops-6-season-3-reloaded/
- S13 Warzone, saison 4 rechargée : https://widgets.sportskeeda.com/call-of-duty-game/warzone-season-4-reloaded-every-weapon-buff-nerf
- S14 PUBG, multiplicateurs et chute de dégâts (guide non daté) : https://gurugamer.com/mobile-games/a-pubg-guide-for-assault-rifles-tips-tricks-and-strategies-5545
- S15 ARC Raiders, pénétration par munition : https://arcraiders.wiki/wiki/Weapon
- S21 Valorant, temps d'arrêt mesurés par un concepteur de Riot : https://devtrackers.gg/valorant/p/f29d0021-walking-running-accuracy-too-high
- S22 Valorant, premier tir du Vandal volontairement aléatoire : https://mein-mmo.de/en/valorant-players-encounter-problem-with-a-top-weapon-but-this-is-apparently-intentional,539541
- S23 Valorant 2.02, erreurs de mouvement : https://twinfinite.net/news/valorant-patch-2-02-nerfs-running-accuracy-improves-ranked-systems/
- S24 Valorant, recul semi-aléatoire, Tap Efficiency, Error Power : https://www.esportstales.com/valorant/how-to-improve-your-aim-training-accuracy-recoil-pattern-crosshair-placement ; https://www.sportskeeda.com/esports/valorant-how-rng-first-shot-accuracy-can-ruin-competitive-integrity-game
- S25 CS2, seuil 34 %, pénalité à l'atterrissage : https://metabot.gg/en/cs2/guides/cs2-counter-strafing-movement-accuracy ; https://csdb.gg/guides/movement-guide/
- S26 CS, réglages de recul : https://totalcsgo.com/commands/weaponrecoilscale ; https://totalcsgo.com/commands/weaponrecoilviewpunchextra ; https://totalcsgo.com/commands/weaponrecoildecay2lin
- S27 CS2, « aim punch » décidé par le serveur : https://csdb.gg/guides/how-to-remove-screen-shake-cs2/
- S28 Valorant, « tagging » : https://turbosmurfs.gg/?p=7691 ; https://dotesports.com/valorant/news/valorant-has-a-stagger-effect-that-briefly-slows-you-down-when-shot
- S29 CoD, sensibilité en visée : https://allthings.how/modern-warfare-4-mouse-sensitivity-and-ads-multiplier-settings-pc-defaults/ ; https://mouse-sensitivity.com/forums/topic/3502-call-of-duty-series-100-mm-instead-of-00
- S30 Tarkov, ergonomie, recul, inertie : https://escapefromtarkov.fandom.com/wiki/Performance_modifiers ; https://automaton-media.com/articles/newsjp/20260501-440928/
- S31 Warzone et MW III, vitesses : https://mein-mmo.de/en/maximum-speed-in-cod-warzone-how-to-run-faster-than-the-train,729680 ; https://finalboss.io/call-of-duty-modern-warfare-iii-movement-hipfire-gunsmith-kill-block-guide ; https://www.dbltap.com/posts/truegamedata-reveals-how-to-get-the-fastest-movement-possible-in-warzone-01fh0z438ed8
- S32 Apex, vitesses : https://www.gamerevolution.com/guides/494517-apex-legends-run-speed-quickest-character-legend-fov-fastest ; https://dexerto.com/apex-legends/apex-legends-how-do-different-legends-abilities-weapons-affect-movement-speed-353298
- S33 Apex, aide à la visée : https://upcomer.com/apex-legends-aim-assist-for-controller-is-supposedly-stronger-on-consoles-than-pc ; https://esports.gg/news/apex-legends/apex-legends-aim-assist-getting-nerfed-on-pc-in-season-22
- S34 Valorant, vitesse au couteau et temps de sortie : https://vlr.gg/post/4240306 ; https://www.metasrc.com/valorant/weapon/vandal ; https://www.vlr.gg/post/6375415
- S35 Valorant, marche et course (Riot) : https://support-valorant.riotgames.com/hc/en-us/articles/4414682724755-Walking-Running-and-Crouching

Réseau :
- S36 Riot, « Peeking into VALORANT's Netcode » et serveurs 128 : https://www.riotgames.com/en/news/peeking-valorants-netcode ; https://technology.riotgames.com/node/112
- S37 Valve, compensation du retard et réseau Source : https://developer.valvesoftware.com/wiki/Lag_Compensation ; https://developer.valvesoftware.com/wiki/Source_Multiplayer_Networking
- S38 Valve, prédiction (graine) et Garry's Mod : https://developer.valvesoftware.com/wiki/Prediction ; https://wiki.facepunch.com/gmod/util.SharedRandom
- S39 Overwatch (GDC 2017, « avantage au tireur ») : https://gdcvault.com/play/1024001 ; https://www.pcgamesn.com/overwatch/cute-stickers-and-little-cups-help-explain-the-overwatch-netcode
- S40 Unreal, remontée du temps (communauté) : https://forums.unrealengine.com/t/community-tutorial-server-side-rewind-in-unreal-engine-5-and-when-you-should-switch-it-off/2843403 ; https://github.com/marcohenning/ue5-server-side-rewind ; https://forums.unrealengine.com/t/is-lag-compensation-possible-with-unreal-engine-4/385475
- S41 Tir à la 3e personne (*Monday Night Combat*) : https://www.forrestthewoods.com/blog/adventures_with_guns_in_a_third_person_shooter/

Lyra :
- S16 Système d'armes de Lyra (communauté) : https://x157.github.io/UE5/LyraStarterGame/Weapons
- S17 Membres de l'arme Lyra (via un greffon) : https://alemdarlabs.gitbook.io/adaptiverecoilandspread/advanced/lyra-integration.md
- S18 Courbes de chaleur, multiplicateur « en l'air » (via un greffon) : https://alemdarlabs.gitbook.io/adaptiverecoilandspread/basics/sprea-system
- S19 Ajout de dispersion après le tir : https://forums.unrealengine.com/t/where-is-the-aim-shoot-logic-in-lyra/751822/7
- S20 Lyra, touches décidées par le joueur : https://forums.unrealengine.com/t/is-lyra-doing-bullet-hit-detection-incorrectly-incompletely/1665779
- S56 Lyra, pour et contre : https://x157.github.io/UE5/LyraStarterGame/Pros-and-Cons ; https://forums.unrealengine.com/t/best-practices-to-build-upon-lyra/515743 ; https://forums.unrealengine.com/t/c-using-gameplay-ability-system-in-a-straightforward-fps-is-it-overkill/2032910 ; https://dev.epicgames.com/documentation/en-us/unreal-engine/upgrading-the-lyra-starter-game-to-the-latest-engine-release-in-unreal-engine
- S57 Kits du commerce : https://forums.unrealengine.com/t/generic-shooter-support-thread/32678?page=25 ; https://docs.unrealengine.com/marketplace/en-US/product/multiplayer-toolkit/reviews

Saut, animation, moteur :
- S42 Fichiers du moteur 5.8 (lus sur le PC) : `C:\Program Files\Epic Games\UE_5.8\Engine\Source\Runtime\Engine\Private\Components\CharacterMovementComponent.cpp` l. 677-737 et 682 ; `...\Private\Character.cpp` l. 89-90 ; `...\Classes\GameFramework\CharacterMovementComponent.h` l. 1331 ; `...\Classes\GameFramework\Character.h` l. 873, 973 ; `C:\Program Files\Epic Games\UE_5.8\Templates\TP_ThirdPerson\Source\TP_ThirdPerson\TP_ThirdPersonCharacter.cpp` l. 31-36 ; `...\Variant_Platforming\PlatformingCharacter.cpp` l. 43-56 ; `C:\Program Files\Epic Games\UE_5.8\Templates\TP_FirstPerson\Source\TP_FirstPerson\TP_FirstPersonCharacter.cpp` l. 31-44
- S43 Saut de CS : https://kz-rush.com/en/page/bhop-physics ; https://developer.valvesoftware.com/wiki/Sv_gravity ; https://swap.gg/blog/player-jump-height-in-cs2
- S44 Pittman, « Building a Better Jump » (GDC 2016, accès abonné) : https://gdcvault.com/play/1023148 ; formules : https://www.gdquest.com/library/kinematic_jump_formulas
- S45 Celeste, tolérances : https://maddymakesgames.com/articles/celeste_and_forgiveness/ ; https://bugnet.io/blog/coyote-time-and-input-buffering-explained
- S46 Saut qui flotte dans Unreal : https://forums.unrealengine.com/t/default-jump-too-floaty/6237 ; https://uhiyama-lab.com/en/notes/ue/character-movement-component-guide/
- S47 GASP, documentation d'Epic : https://dev.epicgames.com/documentation/unreal-engine/game-animation-sample-project-in-unreal-engine
- S48 Motion warping : https://dev.epicgames.com/documentation/unreal-engine/motion-warping-in-unreal-engine
- S49 Motion matching : https://dev.epicgames.com/documentation/unreal-engine/motion-matching-in-unreal-engine
- S50 Clavet, Ubisoft (GDC 2016) : https://www.gdcvault.com/play/1022985/Motion-Matching-and-The-Road
- S51 Fortnite et motion matching : https://80.lv/articles/enjoy-improved-animations-in-fortnite-chapter-5 ; https://forums.unrealengine.com/t/talks-and-demos-unreal-engine-5-4-animation-deep-dive-gdc-2024/1815528
- S52 Coût du motion matching (une mesure, 5.7) : https://forums.unrealengine.com/t/state-machine-vs-motion-matching-demo-performance-analysis-share/2721152
- S53 GASP en réseau : https://forums.unrealengine.com/t/how-can-i-replicate-the-movements-from-motion-matching-sample/1910546 ; https://forums.unrealengine.com/t/updated-game-animation-sample-project-5-5-client-jitter-on-multiplayer-latency/2127597 ; https://docs.unrealengine.com/marketplace/ja/product/replicated-character-trajectory-component ; https://forums.unrealengine.com/t/idle-animations-are-not-being-replicated-with-the-mover-character-in-game-animation-sample-project-gasp-5-7-1/2684721 ; https://forums.unrealengine.com/t/game-animation-sample/2744906
- S54 GASP 5.7 et 5.8 (articles d'Epic, accès refusé à la lecture, connus par les extraits de recherche) : https://www.unrealengine.com/en-US/tech-blog/explore-the-updates-to-the-game-animation-sample-project-in-ue-5-7 ; https://www.unrealengine.com/tech-blog/download-the-latest-game-animation-sample-project-now-updated-for-ue-5-8
- S55 Mover et réseau : https://dev.epicgames.com/documentation/en-us/unreal-engine/mover-in-unreal-engine ; https://forums.unrealengine.com/t/requesting-an-eta-on-iris-mover-network-prediction-plugin-compatibility-ue-5-8-2/2841863 ; https://forums.unrealengine.com/t/5-8-3-regression-listen-server-sees-slow-client-animations-on-default-template-movable-ground/2834054

## 7. Ce que je n'ai pas pu vérifier

- Les noms exacts des réglages d'arme de Lyra (code non public sur internet ; noms de mémoire, confirmés en partie par S18) et l'existence d'une Lyra pour 5.8.
- Le contenu de GASP 5.8 (article d'Epic illisible, accès refusé) : animations d'arme présentes ou non, réglages de saut, état du réseau.
- Le coût du motion matching à 14 joueurs : une seule mesure publique, en 5.7, sur un personnage.
- Les unités exactes de dispersion de Valorant et de CS2 ; beaucoup de chiffres dépendent de la version du jeu.
- Aucun chiffre trouvé pour ARC Raiders, The Finals et GTA Online (dispersion, mise en joue, vitesses), ni pour la hauteur de saut de Valorant, Apex et Fortnite, ni pour le corps à corps et les distances des sons.
- La conférence de Pittman n'a pas été lue directement (accès abonné) : formules prises chez GDQuest, idée confirmée par plusieurs résumés.
- Le pack RPG_Engine n'a pas été ouvert (règle du créateur) : ses réglages et la façon dont il anime le saut sont inconnus ; l'hypothèse « valeurs des gabarits » reste à mesurer dans l'essai.
