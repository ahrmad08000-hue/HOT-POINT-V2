# PROMPT POUR CLAUDE CODE — Les 20 mécaniques dans POINT CHAUD (30/12/2026)

> **01/01/2027 :** en cas de désaccord, `24-GDD-MAITRE.md` gagne (partie de 30 min : le bouclage va de 20 à 27 min).
>
> Ahrmad : donne ce fichier entier à Claude Code.

## 0. La mission

Tu travailles sur POINT CHAUD. **Ahrmad a décidé le 30/12 : les 20 mécaniques du document « Game Mechanics That Make Games Fun » doivent toutes être dans le jeu.** Construis-les avec les tâches **T111 à T130** (T111 = page 1, T130 = page 20). Les noms et les chiffres ci-dessous sont des **hypothèses** à régler en jouant.

## 1. Avant de commencer

1. Lis `CLAUDE.md`, `TASKS/_JOURNAL.md`, `TASKS/CONSIGNE.md`. Git comme d'habitude.
2. Vérifie que les numéros T111 à T130 et le document 22 sont libres.
3. Copie ce fichier dans `Docs/GDD-COMPLET/22-20-MECANIQUES.md`. Ajoute T111 à T130 dans `GDD-COMPLET-VAGUES.md` et `_INDEX.md`, et une ligne au journal.
4. Cette mission passe devant l'ordre de `REPRISE-2612.md`. Le reste du journal attend.
5. Ce fichier dit ce qui existe d'après le dépôt au 29/12 : **vérifie dans le code** avant de construire. Une seule base par système (`ARCHITECTURE.md` §5).

## 2. Règles valables pour les 20

- Le **serveur décide** de tout. Essai réseau **100 ms / 1 %** pour police, tir, arrestation, voiture, et tout gain.
- Chiffres dans `Data/Mecaniques/*.csv`, jamais dans le code.
- **Écran propre** (doc 15) : l'info est dans le monde ou dans la main. Un message à la fois. Couverture ≤ 10 % (18 % en combat).
- **Son** : aucune musique, aucune voix. Seulement des bruits naturels.
- **Aucun mur** : une limite est une conséquence. **Aucun argent réel.**
- Aucun atout n'augmente les dégâts des armes à feu. Aucune mécanique ne donne la position exacte d'un joueur.
- Asset manquant : 3 choix notés sur 20 à Ahrmad d'abord.
- Une tâche = une fiche, les skills utiles ouverts, un essai vert, une preuve regardée par `Tools\Jouer.bat`. Une sensation n'est finie qu'après la note d'Ahrmad.

## 3. Les 20 mécaniques, page par page

### Page 1 · T111 — La bonne porte (risque et récompense)

- **Règle :** chaque lieu a au moins 2 routes. **Sûre** : la caisse, l'entrée ouverte, lente, petit gain. **Risquée** : réserve ou coffre, avec caméra, alarme ou gardien, **plus rapide** et gain **×3**. Le butin est **à côté du danger**. La route sûre existe toujours.
- **Voir avant de choisir :** voyant de la caméra, silhouette du gardien, boîtier d'alarme, taille du coffre. Sur la carte (M), chaque lieu montre 1 à 5 billets (gain) et 1 à 5 gyrophares (danger). Le danger change avec l'heure, la chaleur et la police proche. Le détail exact se gagne en repérant.
- **En voiture :** frôler une voiture ou rouler à contresens recharge le turbo (comme le drift). Petit changement de conduite : faire noter sur 20.
- **Piège :** la route sûre ne vaut plus rien. Parade : si elle est choisie moins de 20 % ou plus de 80 % sur 30 parties, régler l'écart.
- **3 questions :** abus = vider seulement les routes sûres à la chaîne → un lieu vidé reste vide. Perdant = pris sur la route risquée, il perd le sac. Identité = oui.
- **Réutiliser :** `Butin.csv`, `Lieux.csv`, `TypesLieux.csv`, carte T89.
- **Essai `T111` :** chaque lieu a une cible sûre ; gain risqué ÷ gain sûr entre 2,5 et 3,5 ; danger affiché avant l'entrée.

### Page 2 · T112 — La Mise (quitte ou double)

- **Règle :** chaque lieu vidé sans sortir de la ville monte un multiplicateur sur l'argent du sac : **×1 → 1,10 → 1,25 → 1,45 → 1,70 → 2,00**.
- **Encaisser :** **un seul bouton, à tout moment** : T appelle le fourgon (aussi navette, trappe). L'argent est à toi une fois sorti. **Jamais automatique.** Pas sorti à la fin = perdu.
- **La faute :** à terre ou menotté puis libéré → la Mise retombe à ×1. Arrestation confirmée ou mort → tout est perdu.
- **Voir :** le montant sur la montre quand on la regarde ; le sac gonfle ; bruit de billets à chaque cran.
- **Piège :** encaisser tout seul. Interdit par l'essai.
- **3 questions :** abus = 5 petits distributeurs pour monter vite → un cran demande au moins 150 $. Perdant = perd gros, mais l'a choisi. Identité = « rien n'est gagné avant de sortir ».
- **Réutiliser :** `Source/HotPoint/Sac`, `HotPointExtractionPartie`, `Regles.csv` (la Mise s'applique avant les seuils « gros lot »). Relancer `Tools/economie/simuler.py` : la Mise fait monter les gains.
- **Essai `T112` :** les 6 valeurs ; retour à ×1 ; rien payé sans sortie ; un client qui envoie un multiplicateur est refusé.

### Page 3 · T113 — L'Enchaînement (combo)

- **Actions voleur :** coup qui touche, plaquage évité, écart, obstacle franchi, frôlement, contresens, drift de 1 s, serrure sans casse, allié relevé sous le feu, police semée.
- **Actions police :** coup qui touche, sommation réussie, plaquage, constat, menottes, collègue relevé.
- **Règle :** chaque action monte le multiplicateur (**×1, ×2, ×3…**) et relance un minuteur de **2 s** (gelé pendant un geste long). À zéro, le combo s'arrête. Rangs **D (×2), C (×4), B (×6), A (×8), S (×10)**.
- **Plus fort :** le chiffre grossit, les couleurs montent ; le même bruit naturel (clés, souffle) sonne **un ton plus aigu** à chaque cran.
- **Piège :** un geste répété tient le combo. Parade : même geste 2 fois de suite = minuteur relancé sans cran ; 3e fois = rien.
- **Casse :** touché = −2 rangs ; à terre = zéro.
- **Gain :** meilleur multiplicateur de la partie → XP +2 % par niveau (30 % au plus), notoriété +1 au rang S. Ni argent ni force.
- **3 questions :** abus = sauter sur place → un saut compte seulement au-dessus d'un obstacle. Perdant = perd son rang, pas son butin. Identité = l'adrénaline de la fuite.
- **Essai `T113` :** 2 s ; répétition ; chute de rang ; lettre absente hors combo ; écran dans la limite.

### Page 4 · T114 — Le Geste net (timing parfait)

- **Fenêtre Parfait : 100 ms** (80 à 120 selon le geste). Fenêtre Bien : 300 ms. **Trop tôt ou trop tard : le geste ne fait rien de plus, ou rate.**
- **Parfait = effet ×3**, flash, son à lui :

| Geste | Bien | Parfait (×3) | Raté |
|---|---|---|---|
| Goupille (crochetage) | avance de 1 | avance de 3 | retombe |
| Esquive d'un plaquage | évité | agresseur au sol 3 fois plus longtemps | plaqué |
| Coup de mêlée | normal | **IA : dégâts ×3** ; joueur : étourdit 3 fois plus | rien |
| Rechargement | un peu plus court | temps restant ÷ 3 | normal |
| Franchir un obstacle | normal | endurance ÷ 3 | normal |
| Sortie de drift | petit turbo | recharge turbo ×3 pendant 1 s | rien |
| Menottage | normal | temps restant ÷ 3 | normal |
| Démarrage | normal | départ canon | patinage |

- Contre un **joueur**, le ×3 ne touche **jamais les dégâts** (sinon mort en un coup).
- **Piège :** signal caché. Parade : la goupille brille, l'épaule de l'agresseur descend, le chargeur fait « clic ».
- **3 questions :** abus = robot ou clics en rafale → début de fenêtre variable de ±80 ms, rafale = 0,5 s bloqué. Perdant = voit son erreur. Identité = le vrai métier.
- **Réseau :** le serveur vérifie l'heure du clic, retour en arrière de 150 ms au plus.
- **Réutiliser :** serrures T48, esquive (`Arrestation.csv`), mêlée T38.
- **Essai `T114` :** fenêtres exactes ; même résultat à 0 et 100 ms de retard ; heure truquée refusée.

### Page 5 · T115 — Les Atouts du coup (un choix sur trois)

- **Crans de partie :** les « points du coup » (lieu ouvert 100, coffre 150, serrure 25, allié relevé 75, police semée 100 à 400 ; police : scène 50, civil 50, arrestation 400) montent 5 crans à 150, 400, 750, 1 200 et 1 800.
- **Règle :** à chaque cran, **3 cartes au hasard** sur la montre, **3 familles différentes** (famille = 1re marque), on en garde 1. **Pause seulement à l'entraînement** ; en ligne les cartes attendent un moment calme. Les atouts durent **une partie**.
- Chaque carte **change la façon de jouer**, pas juste un chiffre.

| Atout voleur | Effet | Marques |
|---|---|---|
| Semelles trempées | 20 s de pas muets après une flaque | EAU, BRUIT |
| Briquet | allume herbe, essence, poubelle | FEU |
| Bidon | laisse une traînée d'essence | HUILE |
| Fumigène de poche | un nuage qui cache | FUMÉE |
| Gants isolants | coupe un coffret sans bruit | ÉLEC |
| Coupe-câble | éteint les lampadaires d'une rue | ÉLEC, NUIT |
| Ombre | immobile dans le noir : invisible à plus de 10 m | NUIT |
| Gouttière | grimpe les gouttières | HAUTEUR |
| Passeur de sac | lance le sac à un allié (8 m) | BUTIN |
| Veste retournée | change d'allure en 2 s, une fois | VUE |
| Scanner de poche | entend la radio police à 40 m | RADIO |
| Réveil piégé | fait du bruit ailleurs | BRUIT |
| Clous maison | crève les pneus derrière soi | PNEUS |
| Double de clé | la clé trouvée sert à toute l'équipe | CLÉ |
| Traverse-vitrine | casse le verre sans blessure | VERRE, BRUIT |
| Secours en marche | relève un allié en le traînant | SOIN |
| Mains chaudes | démarre une voiture volée d'un coup | VOITURE |
| Pied sûr | franchit sans s'arrêter | VITESSE |

| Atout police | Effet | Marques |
|---|---|---|
| Extincteur | éteint et fait un nuage | EAU, FUMÉE |
| Grosse lampe | éclaire loin, casse « Ombre » | NUIT |
| Lacrymogène | nuage qui fait tousser | FUMÉE |
| Gants isolants | marche dans l'eau électrisée | ÉLEC |
| Tenue anti-feu | traverse les flammes | FEU |
| Herse rapide | pose deux fois plus vite | PNEUS |
| Bélier | ouvre porte et vitrine d'un coup | VERRE, BRUIT |
| Flair canin | suit une trace plus longtemps | PISTE |
| Projecteur sur drone | éclaire un toit | HAUTEUR, NUIT |
| Radio longue | appels plus rapides | RADIO |
| Coupe-circuit | ferme les portes électriques d'un lieu | ÉLEC |
| Cheville d'acier | court après une chute | VITESSE |

- **Piège :** une carte toujours meilleure. Parade : compter les choix et les victoires ; une carte prise plus de 60 % du temps quand elle sort est à régler.
- **3 questions :** abus = garder ses cartes pour plus tard → 3 en attente au plus. Perdant = l'adversaire annonce ses atouts par un signe visible ou audible. Identité = chaque coup est différent.
- **Essai `T115` :** 3 familles différentes ; choix refusé sans cran ; atouts effacés à la partie suivante.

### Page 6 · T116 — Les mélanges (synergie)

- Chaque atout et chaque objet a **1 ou 2 marques**. **Au moins un tiers** réagit aux marques des autres, même celles d'un **allié**. Les effets se **multiplient**.

| Mélange | Résultat |
|---|---|
| HUILE + FEU | mur de feu 8 m, 12 s : **80 dégâts** (huile seule 10, feu seul 15) |
| EAU + ÉLEC | flaque qui assomme tout le monde |
| FUMÉE + NUIT | on marche sans être vu |
| VERRE + BRUIT | le bruit attire loin ailleurs : diversion |
| HAUTEUR + BUTIN | sac lancé d'un toit à l'autre |
| CLÉ + ÉLEC | coffre ouvert sans alarme |
| PNEUS + HUILE | la voiture derrière part en tête-à-queue |
| RADIO + BRUIT | faux appel : la police reçoit une zone fausse |

- **Piège :** tout équilibrer à plat. Parade : garder **6 mélanges très forts**, chacun avec un prix visible (lumière, bruit, temps).
- **3 questions :** abus = même duo à chaque partie → cartes tirées au hasard. Perdant = un mélange fort s'entend ou se voit avant. Identité = le plan à plusieurs.
- **Données :** `Synergies.csv` (marque A, marque B, effet, multiplicateur).
- **Essai `T116` :** au moins 1/3 des atouts dans un mélange ; chaque marque réagit au moins une fois.

### Page 7 · T117 — Léger, Tireur, Colosse (contres)

| Type | Force | Bat | Battu par | Se reconnaît |
|---|---|---|---|---|
| Léger | rapide | Tireur (arrive au contact) | Colosse | fin, veste claire, baskets |
| Tireur | portée | Colosse (vise les jambes, le garde loin) | Léger | arme longue, casquette, bleu |
| Colosse | gilet, bouclier | Léger (bloque le plaquage de face) | Tireur | large, sombre, casque |

- S'applique à la **police IA** et aux **joueurs** (le type vient de l'arme, du gilet et de la tenue ; il change au fourgon ou au commissariat).
- La police arrive en **groupes mélangés** dès le palier 2.
- **Piège :** combat décidé d'avance. Parade : le contre gagne **60 à 75 %** des duels, pas plus. L'adresse et le terrain comptent.
- **3 questions :** abus = toute l'équipe en Colosse → lent, ne fuit pas, sac plus petit. Perdant = a vu la silhouette avant. Identité = police contre bande.
- **Réutiliser :** `PoliceForces.csv`, `Armure.csv`, `HotPointForces`.
- **Essai `T117` :** 200 duels IA par paire ; taux dans la fourchette ; au moins 2 types par groupe.

### Page 8 · T118 — Le Sang-froid (une jauge, deux usages)

- **Jauge de 3 crans**, vide au départ. Elle se remplit **en agissant** : coup qui touche +½, esquive +½, Geste net +½, police semée +1. **Jamais avec le temps.**
- **Deux usages, 2 crans chacun :** **Souffler** (+35 vie en 1,5 s, coupé si touché) ou **Attaque spéciale** (voleur : bourrade qui met au sol 3 s ; police : plaquage à 2,5 m ; suivie de 4 s sans étourdissement). On ne peut presque jamais payer les deux.
- **Voir :** 3 traits collés à la barre de vie, allumés quand ils changent ; respiration forte. Ajoute cette exception au doc 15.
- **Piège :** remplissage gratuit. Interdit par l'essai.
- **3 questions :** abus = frapper un allié ou un civil pour remplir → ne compte pas. Perdant = l'adversaire entend le souffle. Identité = garder son calme.
- **Réutiliser :** `Sante.csv`, `HotPointSoins`, `HotPointEndurance` (les soins actuels restent).
- **Essai `T118` :** rien après 10 min sans action ; 2 crans retirés ; allié et civil ignorés.

### Page 9 · T119 — Tu vois le coup venir (danger annoncé)

- Toute attaque proche ou de l'IA : **préparation 0,6 s** (pose et son à elle) → **frappe 0,1 s** → **repos 0,8 s** où l'agresseur est ouvert.

| Attaque | Pose | Son |
|---|---|---|
| Plaquage | se baisse | semelles qui crissent |
| Matraque | bras levé derrière | sifflement |
| Taser | bras tendu, deux mains | charge aiguë |
| Chien | arrière baissé | grognement |
| Premier tir d'un policier IA | arme qui monte | culasse |
| Grenade | bras en arrière | goupille |
| Coup de bélier en voiture | appel de phares | moteur qui monte |
| Entrée en force | pied à la porte | coups sur la porte |
| Coup du Colosse au bouclier | bouclier reculé | métal qui racle |

- Les **tirs des joueurs** ne sont pas annoncés (le tir resterait sans nervosité).
- **Piège :** deux attaques avec la même préparation. Interdit par l'essai.
- **3 questions :** abus = feinter sans fin → une préparation annulée coûte le repos. Perdant = il pouvait esquiver. Identité = poursuite lisible.
- **Attention :** ceci change le plaquage actuel (« le contact suffit »). Faire noter sur 20 et écrire la règle dans `GAME_DESIGN.md` §8.
- **Essai `T119` :** durées ; paires pose + son toutes différentes ; vulnérable pendant le repos ; réseau 100 ms.

### Page 10 · T120 — La Valise noire (montée en puissance)

- **Rare : une par partie au plus**, et seulement après la pression : palier 3 depuis 90 s. Un faisceau et une sirène montrent sa place aux **deux camps**. Le premier qui la prend l'a.
- **10 s inarrêtable :** ni plaquage, ni menottes, ni étourdissement, sprint +20 %. **La police IA fait demi-tour et fuit.** Son coup renverse tout le monde : le chassé devient chasseur.
- **Pas invincible :** les balles des joueurs font toujours mal.
- **Son :** la ville s'étouffe, le cœur bat. **Les 3 dernières secondes**, la montre bipe et le bord de l'écran clignote.
- **Piège :** trop fréquent. Parade : visée ≈ 6 parties sur 10.
- **3 questions :** abus = attendre à sa place → la place est tirée au hasard. Perdant = voit qui la porte et a 10 s pour s'écarter. Identité = le moment fou du coup.
- **Essai `T120` :** jamais avant la pression ; 10 s ; IA qui recule ; alerte à 7 s ; une seule par partie.

### Page 11 · T121 — Le coup de pouce (remontée)

- **Score :** voleurs = argent sorti ; police = argent saisi + 500 $ par arrestation (règle actuelle).
- Un camp est derrière s'il a **moins de 70 %** du score de l'autre et 500 $ d'écart. 3 niveaux d'aide selon l'écart.
- **Aide voleurs (Fixeur) :** cartes rares plus fréquentes, caisse de matériel, un indice sur un lieu. **Aide police (Central) :** renfort IA plus rapide, matériel, un constat de plus.
- L'aide **baisse** quand l'écart se ferme. Elle ne donne **jamais d'argent** ni la victoire. Le camp devant n'est **jamais ralenti**.
- **Raison visible :** « Vous êtes derrière : le Fixeur vous aide. »
- **Piège :** punir le premier sans raison. Interdit.
- **3 questions :** abus = rester derrière exprès → aide faible, sans argent. Perdant = le camp devant garde son avance. Identité = partie vivante jusqu'au bout.
- **Réutiliser :** le bonus « RENFORT » (camp en sous-nombre) reste à part.
- **Essai `T121` :** aide nulle à égalité ; baisse avec l'écart ; aucun gain d'argent.

### Page 12 · T122 — Le Bouclage (zone qui se referme)

- On étend le bouclage de 44:00. **5 pas**, chacun montré **30 s avant** (carte, barrières, projecteur d'hélicoptère), puis 60 s pour se fermer.

| Pas | Heure | Rayon | Dehors, pour un voleur |
|---|---|---|---|
| 1 | 30:00 | 600 m | 1 vie/s |
| 2 | 33:30 | 480 m | 2 vie/s |
| 3 | 37:00 | 370 m | 3 vie/s |
| 4 | 40:00 | 260 m | 5 vie/s |
| 5 | 42:30 | 120 m | 8 vie/s |

- Les dégâts viennent des tireurs de la police ; la chaleur monte aussi. La police n'est pas touchée : elle est le cordon.
- **Au moins une sortie ouverte** dans chaque nouveau cercle ; dernier appel du fourgon à 44:00 inchangé. La dernière minute doit être un chaos.
- **Piège :** fermeture trop rapide. Parade : depuis tout point du cercle précédent, on rejoint le nouveau **à pied** en moins de 90 s.
- **3 questions :** abus = se cacher au bord → le cercle avance. Perdant = prévenu 30 s avant. Identité = la ville se ferme sur toi.
- **Essai `T122` :** heures, rayons, préavis ; chemin à pied vérifié ; sorties toujours dedans.

### Page 13 · T123 — Le dernier mètre (« si près »)

- Au bilan, **une seule barre en %** : **où tu es tombé**, **ton meilleur essai**, **le but** (sortir avec le plan réussi). Texte : « 94 % — il te manquait 38 m ».
- Police : « Il manquait 1 arrestation ».
- **Bouton REJOUER juste dessous** (même plan, même équipement), choisi par défaut.
- **Piège :** faux « presque ». Parade : seules les mesures du serveur.
- **3 questions :** abus = aucun gain à la clé. Perdant = sait quoi faire mieux. Identité = « encore un coup ».
- **Réutiliser :** `Bilan.csv`, `HotPointResultatsPartie`.
- **Essai `T123` :** barre = valeurs du serveur ; record gardé ; bouton actif.

### Page 14 · T124 — Encore ! (reprise instantanée)

- **Champ d'essai** (reprend T24) avec 12 épreuves : crochetage, coffre, fuite à pied, conduite, esquive, plaquage, tir, grappin, toits, relevé de scène, filature, braquage chrono.
- **Touche R : reprise en moins de 1 s**, sans menu, sans recharger la carte, état remis en mémoire, départ à côté de l'obstacle.
- **En partie :** l'animation de mort se passe avec Espace ; le policier revient d'un appui. La règle « pas de vies » du voleur **reste**.
- **Piège :** mort lente impossible à passer.
- **3 questions :** abus = farmer les épreuves → ni argent ni XP, seulement des temps. Perdant = recommence tout de suite. Identité = apprendre le métier.
- **Essai `T124` :** reprise < 1 000 ms ; état identique au départ (portes, butin, IA, voitures).

### Page 15 · T125 — Le clac du coffre (surprise)

- Coffres, casiers, vitrines : **petit 95 %, énorme 5 %** (×8, en **1, 3 ou 5 objets**). **Énorme garanti au 30e** sans énorme (compte gardé sur le profil). **Jamais vide.** Révélation **2 s** dans la main.
- **Même moyenne qu'aujourd'hui :** avec la garantie, l'énorme sort ≈ 6,4 % du temps → petit = valeur actuelle ÷ 1,45.
- **Aucun argent réel**, jamais.
- **Piège :** vendre la surprise (jeu d'argent).
- **3 questions :** abus = petits coffres à la chaîne pour la garantie → le compte monte seulement sur un coffre qui demande un risque (serrure, alarme). Perdant = a toujours quelque chose. Identité = on ne sait jamais ce qu'il y a dedans.
- **Réutiliser :** T109 (`Tools/economie/rarete.py`, tirage serveur).
- **Essai `T125` :** 100 000 tirages : 6 à 6,8 % d'énormes, jamais plus de 29 petits de suite, aucun vide, moyenne à ±3 %.

### Page 16 · T126 — Ton fantôme

- Enregistrer position et direction **20 fois par seconde** sur le meilleur essai (épreuves, et trajet lieu → sortie).
- Le rejouer en **silhouette transparente, sans collision**, avec l'écart en direct (+0,8 s / −0,4 s) sur la montre ou le tableau de bord.
- Choix : **le mien** (par défaut), celui d'un ami (Ibrahim), celui du record. En partie : éteint par défaut, visible par soi seul.
- **Piège :** seulement le record du monde.
- **3 questions :** abus = faux temps → le serveur valide. Perdant = court contre lui-même. Identité = le trajet parfait du braqueur.
- **Essai `T126` :** 20 ±1 points/s ; aucune collision ; écart juste ; 5 min < 200 Ko.

### Page 17 · T127 — Les passages (raccourcis cachés)

- **Un par secteur (6)**, avec un **petit indice** : marque à la craie, grille descellée, bâche devant une rampe, chat assis.
- Il demande de l'adresse (saut juste, rampe en voiture, crochetage, gouttière) et fait gagner **10 à 15 %** du trajet.
- Valable aussi pour la police. Trouvé une fois : noté sur sa carte.
- **Piège :** si caché que personne ne le trouve. Parade : si moins de 25 % des joueurs en ont trouvé un après 10 parties, renforcer l'indice.
- **3 questions :** abus = s'y cacher → l'hélicoptère et le bouclage y vont. Perdant = le poursuivant apprend le passage. Identité = connaître sa ville.
- **Réutiliser :** `Data/VilleNeuve/Rampes.csv`, secteurs de `DA2`.
- **Essai `T127` :** trajet avec passage ≤ 90 % du trajet sans, au moins 85 % ; indice visible à 10 m.

### Page 18 · T128 — Le souffle (tension et relâche)

- **Dessine d'abord la courbe** d'une partie de 45 min (pics vers 10, 20, 30 et le plus haut à la fin) dans la fiche.
- Le serveur mesure l'intensité (tirs, dégâts, poursuite). Après un **gros combat** (intensité haute tenue 3 s) : **20 à 30 s sans nouvelle police IA** près du groupe ; la ville redevient calme (oiseaux, pluie, trafic), avec des coins à belle vue (toits, parc).
- **Chaque pic est plus dur** que le précédent : +1 agent IA ou un meilleur mélange de types.
- Les policiers **joueurs** ne sont pas bloqués.
- **Piège :** action sans fin.
- **3 questions :** abus = faux combat pour avoir la paix → seul un vrai pic compte. Perdant = respire et répare. Identité = la traque par vagues.
- **Réutiliser :** `Police.csv` (apparition), `Chaleur.csv`.
- **Essai `T128` :** aucune apparition à moins de 150 m pendant la pause ; le 2e pic a au moins 1 agent de plus.

### Page 19 · T129 — Le grappin (un outil qui ouvre le monde)

- **3 endroits vus dès le début** depuis la rue, avec du butin qui brille : le **toit du musée**, le **toit de la banque internationale**, le **toit de l'entrepôt**.
- **Avant le grappin :** seulement par un chemin cher (escalier intérieur, alarme certaine). **Avec :** rapide et silencieux, les 3 d'un coup. (Pas de mur.)
- **Utile partout :** fuir par les toits, traverser une rue, tirer un sac, arracher une grille.
- Débloqué au niveau 6 ; la police l'a avec une unité spéciale. Sur un toit, on est deux fois plus visible de l'hélicoptère.
- **Revenir devant :** les astuces et un plan du coup « Les hauteurs » font repasser devant les 3 endroits.
- **Piège :** un outil pour une seule porte.
- **3 questions :** abus = camper sur un toit → bouclage et hélicoptère. Perdant = a entendu le crochet claquer. Identité = le casse par le haut.
- **Essai `T129` :** 3 toits atteints en < 20 s ; accrochage seulement sur les points permis, vérifié par le serveur ; police aussi.

### Page 20 · T130 — Les lois de la ville (systèmes qui se percutent)

- **Règles pour tout le monde** : joueurs, police, civils, voitures, objets.

| Quand | Alors |
|---|---|
| Feu + herbe ou bois | ça brûle et s'étend |
| Feu + vent | le feu et la fumée suivent le vent |
| Feu + pluie ou eau | ça s'éteint, vapeur qui cache |
| Essence + feu | traînée en flammes |
| Essence + voiture | glisse ; en feu, la voiture explose après un signal |
| Eau + électricité | zone qui assomme |
| Pluie + pas | bruit étouffé, traces effacées plus vite |
| Verre cassé + pas | crissement entendu |
| Fumée + vue ou caméra | plus d'image |
| Lumière coupée + nuit | on voit moins, les lampes comptent |
| Herbe haute + accroupi | caché, sauf du chien |
| Bruit fort + civils | ils fuient et appellent |
| Vent ou air chaud + toile | on plane d'un toit à l'autre |

- **La toile** (petite aile de poche, niveau 8) : elle complète le grappin (monter, puis planer) et l'air chaud d'un feu la soulève.
- Chaque chose nouvelle doit toucher **au moins 2** autres. Laisser les astuces drôles et justes.
- **Serveur :** grille de cases de 2 m, 200 cases actives au plus, un feu meurt après 30 s, tout revient à la partie suivante. Mesurer les images par seconde.
- **Piège :** bloquer les solutions malignes.
- **3 questions :** abus = tout brûler devant une sortie → le feu est court et la pluie l'éteint. Perdant = les mêmes lois pour l'autre. Identité = une ville vivante.
- **Réutiliser :** météo, herbe (`TG5`), vitres cassables.
- **Essai `T130` :** chaque ligne du tableau ; 100 ms réseau ; limite de cases tenue.

## 4. Ordre : 4 vagues, une partie notée après chacune

| Vague | Tâches | Pourquoi |
|---|---|---|
| 1 — Le cœur | T119, T114, T111, T112, T122, T123 | renforce ce qui existe |
| 2 — Les choix | T130, T115, T116, T118, T117 | les lois d'abord, les atouts ensuite |
| 3 — Le rythme | T113, T128, T120, T121, T125 | émotions et surprises |
| 4 — La maîtrise | T127, T129, T124, T126 | monde et entraînement |

Après chaque vague : une partie de 45 min par `Jouer.bat`, puis la note sur 20 d'Ahrmad. En attendant la note, tu peux avancer la vague suivante.

## 5. Choix faits par défaut (Ahrmad peut les changer)

1. Pages 10 et 18 parlent de musique : **bruits naturels seulement** (règle du 14/11).
2. Page 2 « tout perdre au premier coup » : à terre, on perd **la Mise** ; arrêté ou mort, **tout**.
3. Page 4 « ×3 dégâts » : **contre l'IA seulement**.
4. Page 5 « pause » : **à l'entraînement seulement**.
5. Page 9 : les **tirs des joueurs** ne sont pas annoncés.
6. Page 10 « inarrêtable » : **pas invincible**.
7. Page 14 « moins de 1 s » : **entraînement seulement** ; « pas de vies » reste.
8. Page 18 « aucun ennemi » : la police **IA** s'arrête, pas les joueurs.
9. Page 19 « inaccessible » : **chemin cher au lieu d'un mur**.

## 6. Risques à surveiller

- **Trop de choses à la fois** : une mécanique finie avant la suivante. Si elle n'amuse pas, dis-le à Ahrmad avec un réglage ou un remplacement.
- **Débutant perdu** : montre chaque mécanique par niveau (`Revelation.csv`) : 1 = T111, T112, T119 ; 3 = T114, T118 ; 5 = T115, T116 ; puis le reste.
- **Économie** : T112, T121 et T125 changent les gains ; relancer la simulation.
- **Vitesse du jeu** : T130 et T126, mesurer les images par seconde.
- **Jamais vérifié à ce jour** : une partie à deux sur deux PC.

## 7. Rapport

Après chaque tâche : 10 lignes au plus, en français simple (fait, preuve, reste, risques), et **« Ce que vous devez faire »**.

Commence par T119.

## Annexe — 10 jeux regardés par mécanique

| Page | Jeux |
|---|---|
| 1 | Burnout, Tony Hawk, Dark Souls, GTA Online, Payday 2, Hunt: Showdown, Tarkov, Arc Raiders, The Division 2, Mario Kart |
| 2 | Tony Hawk, Sea of Thieves, Loop Hero, Dead Cells, Darkest Dungeon, Spelunky, Quacks of Quedlinburg, Can't Stop, Diamant, Hunt: Showdown |
| 3 | Devil May Cry, Bayonetta, Tony Hawk, Jet Set Radio, Batman Arkham City, Hotline Miami, Ultrakill, Bulletstorm, Sunset Overdrive, Marvel's Spider-Man |
| 4 | Sekiro, Gears of War, Dead by Daylight, Lies of P, Paper Mario, Super Mario RPG, Cuphead, Crypt of the NecroDancer, Hi-Fi Rush, Mario Kart |
| 5 | Slay the Spire, Hades, Vampire Survivors, Monster Train, Brotato, 20 Minutes Till Dawn, Against the Storm, Teamfight Tactics, Halls of Torment, Deep Rock Galactic: Survivor |
| 6 | Balatro, Slay the Spire, Hades, Binding of Isaac, Risk of Rain 2, Vampire Survivors, Magicka, Monster Train, Brotato, Magic: The Gathering |
| 7 | Pokémon, Fire Emblem, StarCraft II, Age of Empires II, Advance Wars, Clash Royale, Overwatch 2, Team Fortress 2, For Honor, Total War |
| 8 | Hollow Knight, Ori and the Will of the Wisps, Control, Elden Ring, Sekiro, Nioh 2, FTL, Star Wars Squadrons, Monster Train, Slay the Spire |
| 9 | Punch-Out!!, Dark Souls, Monster Hunter, Hades, Cuphead, Hollow Knight, Sekiro, Furi, Into the Breach, Slay the Spire |
| 10 | Pac-Man, Super Mario Bros, Mario Kart, Sonic, Crash Bandicoot, Banjo-Kazooie, Quake III, Doom, Halo, Super Smash Bros |
| 11 | Mario Kart, Super Smash Bros, Street Fighter IV, Tekken 7, League of Legends, Dota 2, Mario Party, Diddy Kong Racing, Blur, Call of Duty: MW2 |
| 12 | Fortnite, PUBG, Apex Legends, Warzone, H1Z1, Naraka, Realm Royale, Ring of Elysium, Spellbreak, Bomberman |
| 13 | Cuphead, Geometry Dash, Rock Band, Guitar Hero, Trials Rising, Doodle Jump, Flappy Bird, Hades, Slay the Spire, Jetpack Joyride |
| 14 | Super Meat Boy, Celeste, Hotline Miami, Trackmania, Super Hexagon, N++, Neon White, Ghostrunner, Katana Zero, Geometry Dash |
| 15 | Vampire Survivors, Diablo III, Borderlands 3, Path of Exile, Destiny 2, Hearthstone, Stardew Valley, Torchlight II, Warframe, Monster Hunter: World |
| 16 | Trackmania, Mario Kart 8, Gran Turismo 7, Forza Horizon 5, Neon White, Trials Rising, Crash Team Racing, Assetto Corsa, DiRT Rally 2.0, F1 23 |
| 17 | Super Mario Bros, Mario Kart 64, Crash Team Racing, Burnout Paradise, Dark Souls, Mirror's Edge, Sonic 2, Diddy Kong Racing, Trackmania, Hot Wheels Unleashed |
| 18 | Left 4 Dead 2, Resident Evil 4, Alien: Isolation, Dead Space, Half-Life 2, Uncharted 2, Vermintide 2, Deep Rock Galactic, Halo, Journey |
| 19 | Super Metroid, Zelda: A Link to the Past, Batman Arkham Asylum, Hollow Knight, Ori, Axiom Verge, Castlevania SOTN, Tomb Raider (2013), Just Cause 3, Sekiro |
| 20 | Zelda Breath of the Wild, Tears of the Kingdom, Divinity Original Sin 2, Far Cry 2, Noita, Dwarf Fortress, Minecraft, Spelunky, Magicka, Hitman 3 |
