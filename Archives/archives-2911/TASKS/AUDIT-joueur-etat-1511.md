# Audit de faits : le joueur à pied au 15/11 au soir (session Joueur, TJ1)

> Demandé par le chef après l'essai du créateur (15,9/20 : « tout n'a pas été pris en compte, par exemple la dispersion de balle… Les sauts ne sont pas naturels aussi »). Colonnes « Chez nous » et « Bloqué par le pack ? » des 65 lignes de `TASKS/GRILLE-arme-visee-deplacement.md`. Rien n'a été codé pour cet audit, et aucun Unreal n'a été lancé : les faits viennent du code, des tables et des mesures déjà enregistrées (fiche `TJ1-joueur-rpg-engine.md`, dossiers `Saved/Claude/TJ1/…`).
>
> « Chez nous » veut dire : ce que vit aujourd'hui le joueur de `Tools\Jouer.bat` (le personnage du pack `RPG_Engine` avec notre code par-dessus). **fait** = en service et mesuré ; **en partie** = une moitié seulement, dite ; **absent** = rien ; **du pack** = ce que le pack fait seul, que nous n'avons ni réglé ni décidé ; **non relevé** = je n'ai pas la mesure, je ne devine pas.
>
> Trois constats à lire avant le tableau :
> 1. **La dispersion est un faux-semblant** (lignes 8 à 11, 24, 48). Notre réticule s'ouvre selon notre table (`Data/Armes_Tir.csv`), mais la balle part selon la précision du pack (son calcul « CalculateAccuracy »), jamais relevée ni accordée à la table ; et le serveur ne tire aucune dispersion : il accepte la direction que le joueur annonce. Ce que le réticule montre n'est donc pas ce que fait la balle. C'est moi qui ai construit ce réticule, et je l'avais écrit « corrigé ».
> 2. **Tout le déplacement est celui du pack** (lignes 50 à 62, 64). Nos chiffres de `Data/Joueur.csv` (marche 350, course 600, saut 420 cm/s) ne s'appliquent pas à ce joueur. Seule l'endurance est à nous.
> 3. **Notre table du tir a 27 colonnes, ce joueur en utilise une partie** : le recul de la caméra et la dispersion du réticule. Durée de mise en joue, zoom par arme, mode de tir, plombs, poids de l'arme : lus seulement par nos anciennes armes (`Weapons/HotPointArmes`), que ce joueur ne porte pas.

## A. Le tir

| # | Sujet | Chez nous | Preuve | Bloqué par le pack ? |
|---|---|---|---|---|
| 1 | Cadence par arme | **en partie** : fusil d'assaut 9 tirs/s, celle de la table, refusée au-dessus par le serveur (table + 5 %, 3 tirs groupés tolérés). Pistolet : le pack tire à 3,33/s, la table dit 3 (écart connu, en attente). Seules deux armes sont branchées (pistolet, fusil d'assaut) | essai serveur dédié + 2 clients ; `Tools/joueur/lire_cadences.py` ; `regler_pack_20_cadence_fusil.py` | non : c'est une donnée du pack qu'un script règle |
| 2 | Mode de tir | **du pack** : automatique (fusil), coup par coup (pistolet). Pas de rafale. La colonne `mode` de notre table n'est pas lue pour ce joueur | lecture du code : `mode` n'apparaît que dans `Weapons/HotPointArmes.cpp` | en partie : le mode vit dans le graphe de tir du pack |
| 3 | Dégâts par zone | **absent** : le serveur touche la capsule du personnage, mêmes dégâts à la tête et aux jambes | `UHotPointTirPack::ServeurTirer` (tracé sur capsule, `DegatsSelonDistance`) | non, mais à construire : il faut des formes par zone chez le serveur |
| 4 | Baisse avec la distance | **fait** : table (`degats_baisse_apres_m`, `degats_baisse_pct`), appliquée par le serveur | essai `HotPoint.TJ1.TirServeurDuPack` | non |
| 5 | Portée utile | **fait** : le tracé du serveur s'arrête à `portee_m` (pistolet 40 m, fusil 60 m) | `HotPointJoueurPack.cpp` (portée du tracé) ; jamais mesuré à la limite en jeu | non |
| 6 | Balle instantanée ou projectile | **fait** pour les balles (tracé instantané chez le serveur comme dans le pack). Les projectiles du pack (grenades, balles explosives ou électriques) ne font aucun dégât chez nous | constat écrit dans la fiche | non |
| 7 | Traversée des matières | **absent** : la première chose touchée arrête la balle | code du serveur | non, à construire |
| 8 | Dispersion de base, hanche et visée | **faux-semblant** : le réticule suit notre table (pistolet 1,2° / 0,25°, fusil 1,8° / 0,2°) ; la balle suit la précision du pack, non relevée ; le serveur n'en tire aucune | `UI/HotPointInterfaceJeu.cpp` (seul lecteur de ces colonnes pour ce joueur) ; aucune ligne « dispersion » dans `Player/HotPointJoueurPack.cpp` | **oui** : la direction de la balle est calculée dans le graphe du pack, chez le joueur |
| 9 | Dispersion selon l'état | **faux-semblant** : le réticule s'ouvre en marche et en saut ; rien pour accroupi ; la balle ne suit pas | idem | **oui**, même cause |
| 10 | Dispersion qui grossit à chaque tir | **faux-semblant** : réticule seulement. Le pack a son propre compte (« balles tirées sans s'arrêter »), non relevé | idem ; graphe « CalculateAccuracy » lu dans `Saved/Claude/TJ1/lire_sortie_tir.txt` | **oui**, même cause |
| 11 | Premier tir précis | **absent** : jamais défini ni mesuré | — | oui, même cause |
| 12 | Recul vertical par tir | **fait**, chez le tireur seulement : fusil 0,39° par tir à la hanche, pistolet 1,05° | mesures de la fiche (essai 3) ; `Weapons/HotPointReculCamera` branché sur les tirs du pack | non (le pack n'a pas de recul de visée : c'est le nôtre) |
| 13 | Recul de côté, motif ou hasard | **fait** : motif par arme et 50 % de hasard (table) | table `recul_motif_h`, `recul_aleatoire_pct` ; dérive mesurée au pistolet | non |
| 14 | Retour du recul | **fait** : la visée revient à 0,00° après la rafale | mesure de la fiche | non |
| 15 | Recul en visée contre hanche | **fait** : 0,24 à 0,28° par tir en visée contre 0,39° (fusil) | mesure de la fiche | non |
| 16 | Secousse de l'écran au tir | **non relevé** : rien chez nous ; le pack a une secousse de tir (« Get Shoot Camera Shake »), dont je n'ai ni l'état ni la force | graphe du pack lu, jamais mesuré | non |
| 17 | Visée dérangée quand on est touché | **absent** | — | non |

Note sévère sur 12 à 15 : les chiffres sont justes, mais la sensation n'est pas validée (fusil noté 14/20, « arme pas stable »). Le recul de la caméra (table) et le coup de recul de l'arme à l'image (réglages `HotPoint.JoueurPack.Coup…`) sont deux mécanismes à moi, réglés séparément.

## B. La visée

| # | Sujet | Chez nous | Preuve | Bloqué par le pack ? |
|---|---|---|---|---|
| 18 | Temps de mise en joue | **du pack** : 0,27 s pour toutes les armes. Notre table (pistolet 0,18 s, fusil 0,28 s) n'est pas appliquée | mesure de la fiche (« mise en joue du pack 0,27 s ») | oui en partie : c'est une courbe de temps du pack |
| 19 | Zoom selon le viseur | **en partie** : le pack passe de 90° à 70° pour toutes les armes ; notre curseur de champ de vision s'y ajoute. Le zoom par arme de la table (62°, 72°) n'est pas appliqué | mesuré : réglage 110 → 85,6° en visée | oui en partie |
| 20 | Sensibilité en visée | **en partie** : un réglage général, qui marche (rapport mesuré 2,000). Aucun réglage propre à la visée, aucune mise à l'échelle selon le zoom | fiche, point a | non |
| 21 | Balancement de l'arme | **en partie** : le balancement des mains du pack est ramené à 8 % en marche (mire à 2,1 px). Pas de respiration, rien de réglé à l'arrêt | `verdict_visee.py` | oui en partie : animation du pack |
| 22 | Ralentissement en visée | **non relevé** (du pack) | — | non relevé |
| 23 | Alignement de l'arme sur l'œil | **fait, mais fragile** : placé par notre code de caméra, arme par arme, à la main ; 56 critères sur 57 verts. Notes : pistolet 19,5, fusil 14 | `verdict_visee.py mire` ; réglages `HotPoint.JoueurPack.Viseur…` | **oui** : le pack n'a pas de vraie vue dans le viseur (sauf lunettes) ; tout est compensé par nous |
| 24 | Réticule qui montre la vraie dispersion | **non** : il montre notre table, pas la balle (constat 1) | voir ligne 8 | oui, même cause |
| 25 | Viseurs | **en partie** : point rouge du fusil (rendu lisible), hausse et guidon du pistolet. Lunette : seulement le mode à part du pack, pas intégré | `styler_pack_17_point_rouge.py` ; fiche, point b | oui pour la lunette |
| 26 | Épaule gauche ou droite | **du pack**, jamais vérifié par moi (touche « autre épaule » présente dans le menu) | — | non relevé |
| 27 | Arme qui se relève contre un mur | **non relevé** : le pack a un état « CheckWall », jamais regardé | relevé des états (`Saved/Claude/TJ1/saut`) | non relevé |
| 28 | Aide à la visée à la manette | **absent** ; la manette n'a jamais été essayée sur ce joueur | — | non |

## C. Le maniement

| # | Sujet | Chez nous | Preuve | Bloqué par le pack ? |
|---|---|---|---|---|
| 29 | Sortir et ranger l'arme | **fait** : pistolet 0,35 à 0,5 s, fusil 0,5 à 0,7 s. Ces durées sont des réglages à moi, pas la colonne `sortie_s` de la table | fiche, essai 3 | non |
| 30 | Changement d'arme | **fait** : touches 1 et 2 (clavier AZERTY), molette, une demande n'est jamais perdue | fiche, correction 1 | non |
| 31 | Recharge | **en partie** : fusil 2,30 s comme la table, comptée par le serveur ; pistolet 2,0 s (pack) contre 1,5 s (table), en attente. Pas de différence chargeur vide / entamé. Annulation : par changement d'arme, non mesurée | essai serveur dédié (« RECHARGE vue pendant… ») | non |
| 32 | Chargeur et réserve | **en partie** : le chargeur est compté par le serveur ; la réserve ne l'est pas (elle vit dans l'inventaire du pack, chez le joueur) | fiche, « munitions » ; dette du point e4 | **oui** pour la réserve : inventaire tenu par le client |
| 33 | Délai entre la course et le tir | **en partie** : tirer ou viser coupe la course ; aucun délai chiffré | `controle_mouvements.py` | non |
| 34 | Tir en saut, élan, glissade | **fait** pour saut, double saut (0,30 s d'interdiction) et élan. Glissade : le pack n'en a pas montré | `regler_pack_13_table_du_tir.py` ; essai `HotPoint.TJ1.DoubleSautTir` | non |
| 35 | Poids de l'arme et vitesse | **absent** pour ce joueur (colonne `vitesse_porteur_pct` lue seulement par nos anciennes armes) | lecture du code | non |
| 36 | Coup au corps à corps | **du pack** (coup de poing) : ses dégâts ne sont pas décidés par notre serveur, non contrôlés. Le couteau de notre table n'est pas branché | constat de la fiche (« ~225 appels du pack non contrôlés ») | non relevé |

## D. Les retours

| # | Sujet | Chez nous | Preuve | Bloqué par le pack ? |
|---|---|---|---|---|
| 37 | Flamme, trait, impacts selon la matière | **du pack**. Le trait s'arrête sur le décor et les personnages comme le serveur (fait). Impacts selon la matière : jamais regardés | `bilan_trait.ps1` | non |
| 38 | Douilles | **non relevé** | — | non relevé |
| 39 | Sons du tir | **du pack**, jamais jugés par moi : ni de près / de loin, ni en intérieur, ni chargeur vide | — | non |
| 40 | Marque de touche et d'élimination | **en partie** : marque de touche dessinée par notre interface d'après un tracé du joueur, **pas d'après la décision du serveur** ; aucune marque d'élimination | `UI/HotPointInterfaceJeu.cpp` | non |
| 41 | Flèche d'où vient le tir reçu | **absent** | lecture du code | non |
| 42 | Vibration de la manette | **absent** | — | non |
| 43 | Recul de l'arme à l'image | **fait** à la 1re personne (ressort réglable) ; à la 3e personne : animation du pack | fiche, point b | non |
| 44 | Réticule, point rouge | **fait** (formes par arme, point rouge lisible) ; son ouverture est fausse (ligne 24) | captures de la fiche | non |

## E. Le réseau

| # | Sujet | Chez nous | Preuve | Bloqué par le pack ? |
|---|---|---|---|---|
| 45 | Le serveur décide | **fait** pour la cadence, le chargeur, la ligne de tir et les dégâts ; **pas** pour la réserve ni pour la dispersion | essais serveur dédié + 2 clients (vie identique sur 3 machines) | oui pour la réserve (ligne 32) |
| 46 | Compensation du retard | **fait** : cibles remontées au moment vu par le tireur, plafond 0,5 s ; 10 coups au but sur 11 sous 280 ms, 4 sur 22 sans. Seule la place est remontée, pas la posture | `essai_serveur_dedie.ps1 -Retard` | non |
| 47 | Tir affiché tout de suite | **fait** : effets du pack joués chez le tireur ; compteur de balles juste jusqu'à 279 ms | `bilan_balles.ps1` | non |
| 48 | Même dispersion chez le joueur et le serveur | **absent** : aucun tirage commun | constat 1 | **oui** : la balle est tirée dans le graphe du pack ; il faudrait que notre code donne la direction |
| 49 | Bornes contre la triche | **en partie** : cadence, chargeur, portée ; œil à moins de 5 m de la tête et tir à moins de 30° du regard (bornes larges : un joueur modifié peut tirer sans dispersion). Environ 225 appels « vers le serveur » du pack ne sont pas contrôlés | fiche, « ce que le serveur ne vérifie pas » | **oui** : chaque appel du pack fait confiance au joueur |

## F. Le déplacement

| # | Sujet | Chez nous | Preuve | Bloqué par le pack ? |
|---|---|---|---|---|
| 50 | Vitesses | **du pack** : course normale 500 cm/s, course rapide 700, marche 200 quand il est essoufflé. Notre table dit 350 et 600 | `controle_mouvements.py` | non (réglable), mais ce ne sont pas nos chiffres |
| 51 | Accélération et freinage | **du pack**, non relevés | — | non relevé |
| 52 | Saut : hauteur et durée | **du pack** : départ à 534 cm/s, 1,12 s en l'air, soit environ 1,45 m de haut (calculé, pas mesuré à la règle). Notre table dit 420 cm/s (environ 0,9 m) | `Saved/Claude/TJ1/saut` (lignes « DECOLLE », « ATTERRIT ») | non (une valeur du déplacement du pack) |
| 53 | Gravité à la montée et à la descente | **du pack** : la même dans les deux sens (échelle 1,0) : la montée et la descente durent autant, d'où un saut « ballon » | graphe du pack (« Set GravityScale 1.0 ») | non |
| 54 | Contrôle en l'air | **du pack**, non relevé | — | non relevé |
| 55 | Saut mis en mémoire, tolérance au bord | **non relevé** ; rien chez nous | — | non relevé |
| 56 | Hauteur selon la durée de l'appui | **non relevé** ; rien chez nous | — | non relevé |
| 57 | Réception | **du pack** (animation), jamais regardée ; aucun ralentissement à nous. Depuis le point e1 ce joueur porte notre santé : notre système de chute (TS16) peut maintenant s'y poser, **non vérifié** | `Systemes/HotPointChute.cpp` (il demande notre santé) | non relevé |
| 58 | Double saut, élan, glissade | **du pack** : double saut (état tenu jusqu'à l'atterrissage, 1,32 s), élan (0,45 s à 2 000 cm/s), écart. Pas de glissade vue. Les règles de tir sont faites ; **la sensation n'a jamais été réglée** | tableau des mouvements de la fiche | non relevé (impulsions dans les graphes du pack) |
| 59 | Franchissement | **du pack**, automatique : ESPACE près d'un obstacle devient un franchissement de 1,6 à 5 s, pendant lequel on ne peut rien faire. Un de mes contrôles de saut y est tombé sans le vouloir | fiche (« le saut du contrôle est devenu un franchissement ») | **oui** : le pack décide seul entre sauter et franchir |
| 60 | Pentes et escaliers | **non relevé** | — | non relevé |
| 61 | Caméra à la marche et à la réception | **en partie** : à la 1re personne la caméra est tenue par le corps, sans balancement (voulu) ; rien à la réception | fiche, point b | oui en partie (caméra du pack compensée par nous) |
| 62 | Pas et sons de pas | **du pack** : il joue et envoie ses sons de pas. Notre système (`Data/Pas.csv`, TS16) : non vérifié sur ce joueur ; risque de doublon non regardé | appels « PlayStepSoundAtLocation » vus dans les essais réseau | non relevé |
| 63 | Endurance | **fait**, à nous, décidée par le serveur : essoufflé, il ne peut que marcher, ni sauter ni faire d'écart | fiche, correction 4 | non |
| 64 | Transitions d'animation | **du pack**, jamais jugées par moi | — | **oui** : graphe d'animation du pack |
| 65 | Déplacement en réseau | **en partie** : déplacement standard d'Unreal (prédiction) ; places identiques au centimètre sur 3 machines. Fluidité vue par les autres : jamais regardée à l'image ; élan et double saut en réseau : jamais essayés | essais serveur dédié | non relevé pour l'élan et le double saut |

**Compte** (65 lignes) : fait 17 ; en partie 12 ; faux-semblant 4 (lignes 8, 9, 10, 24) ; absent 9 (dont la ligne 48, qui en découle) ; « du pack », sans réglage ni décision de notre part, 16 ; non relevé 7.

## (a) Ce que le pack nous donne encore aujourd'hui, et qu'on n'a pas remplacé

Le corps et tout ce qui le fait bouger : marche, course, accroupi, saut, double saut, élan, écart, franchissement, avec leurs animations et leur réplication ; la caméra à la 3e personne ; les armes à l'image (maillages, accessoires, prise en main, gestes de recharge et de changement), la flamme, le trait et les sons du tir ; l'inventaire (armes, chargeurs, réserve de munitions, grenades) et ses écrans ; la mort (écran, bouton de réapparition) ; la table d'états qui dit ce qu'on peut faire pendant quel mouvement (c'est là que vivent nos règles « tir en saut »). Sans le pack il n'y a aujourd'hui ni personnage visible, ni animation, ni arme en main.

## (b) Ses cinq plus grosses limites pour un jeu de tir de premier rang

Les heures sont **mes estimations** d'après le journal (14 et 15/11), pas un relevé.

1. **Il fait confiance au joueur.** Dégâts, munitions, inventaire, états : tout part du client par environ 225 appels. Nous avons refait le tir côté serveur par-dessus (tir, chargeur, retard, écho du compteur) : environ 6 à 8 heures, et la réserve, le corps à corps et les projectiles restent à lui.
2. **Pas de vraie vue à la première personne** (sauf ses lunettes). L'œil, l'arme, la hausse, le recul à l'image : tout est compensé par notre code de caméra, arme par arme, à la main. Environ 8 à 10 heures sur trois essais du créateur, pour 19,5 au pistolet et 14 au fusil.
3. **Le tir est enfermé dans ses graphes** : direction de la balle, précision, mode de tir, mise en joue. On ne peut pas lui donner notre dispersion sans modifier ses graphes par script ; résultat, le réticule et la balle ne disent pas la même chose (constat 1). Coût direct faible jusqu'ici (1 à 2 heures), parce que le problème a été contourné au lieu d'être réglé.
4. **Des graphes qu'on ne lit et ne corrige que par scripts**, fichiers hors Git : 21 scripts numérotés, des pièges qui arrêtent tout (rang des canaux de tracé, appel d'une fonction par son nom, serveur dédié). Environ 5 à 6 heures de pure outillage et de recherche de causes.
5. **Un déplacement « jeu d'action » que nous n'avons pas choisi** : saut d'environ 1,45 m avec la même gravité à la montée et à la descente, double saut, élan à 2 000 cm/s, franchissement qui se déclenche tout seul. Presque aucune heure passée dessus : c'est justement pourquoi le créateur le découvre à l'essai.

## (c) Les sauts « pas naturels »

Ce qui les règle dans le pack, d'après ce que j'ai mesuré ou lu : une vitesse de départ de 534 cm/s et une gravité à l'échelle 1,0, identique à la montée et à la descente, donnent 1,12 s en l'air et environ 1,45 m de haut ; le double saut ajoute une impulsion en l'air et garde son état jusqu'à l'atterrissage (1,32 s) ; ESPACE près d'un obstacle lance un franchissement. La réception n'a ni temps mort ni ralentissement à nous, et je n'ai jamais regardé son animation. Ce que je n'ai pas relevé : contrôle en l'air, accélération, saut mis en mémoire, tolérance au bord.

Ce qui peut changer sans casser le pack (à vérifier par un essai, je ne l'ai pas fait) : la vitesse de départ du saut, l'échelle de gravité et le contrôle en l'air sont des valeurs du composant de déplacement d'Unreal que le pack utilise, réglables depuis notre code comme l'endurance l'est déjà ; une gravité plus forte à la descente se fait de la même façon ; interdire ou garder le double saut et l'élan se règle dans la table d'états, par donnée. Ce qui est plus risqué : les animations de saut et de réception sont calées sur les durées d'aujourd'hui (un saut plus court peut couper l'animation), et le choix « sauter ou franchir » est dans un graphe du pack.

## (d) Ce qui tiendrait tel quel sur un autre personnage, et ce qui est collé au pack

- **Tient tel quel** (ne demande qu'un personnage d'Unreal) : notre santé et le gilet ; l'endurance ; la chaleur, les délits et la police ; les règles pures et leurs essais (cadence en jetons, chargeur, historique des positions et retour en arrière, dégâts selon la distance, vie commune, maintien d'une touche) ; les tables de `Data/` ; l'interface de jeu (dessin, carte, boussole, chaleur) ; la montée en voiture (`UHotPointConduitePack` ne demande qu'un personnage et un contrôleur ; seule la remise de la caméra est propre au pack).
- **Tient avec un pont à refaire** (quelques heures) : le tir serveur. Ses règles tiennent, mais il lit « quelle arme est en main » et « est-il en train de recharger » dans les états et les prises de main du pack, et c'est un graphe du pack qui lui annonce chaque tir. L'interface lit de la même façon les armes, le chargeur et la réserve dans les variables du pack.
- **Collé au pack, à refaire ou à jeter** : toute la caméra à la première personne et l'alignement de l'arme (réglages par arme, coup de recul à l'image) ; les gestes de changement d'arme ; la règle du double saut (étiquette posée dans les états du pack) ; la vie « miroir » et la mort ; les 21 scripts de correction et tous les outils de lecture des graphes. À noter : nos anciennes armes (`Weapons/HotPointArmes`) savent déjà tirer la dispersion côté serveur, lire le mode de tir, les plombs et le poids ; elles ont été écartées avec l'ancien joueur, pas remplacées.
