# TL1 — Le salon : boutique, inventaire, garage (S14 salon)

| Champ | Valeur |
| --- | --- |
| Statut | chemin principal fait, essais verts (12/11, 23 h) ; écran simple sans habillage ; habillage EasyGameUI après le choix du style |
| Agent | S14 salon (ex-interface ; consigne de la session chef du 12/11) |
| Règle | `GAME_DESIGN.md` §7 point 6 « Le salon : boutique, inventaire, garage » (créateur, 12/11 au soir) |
| Réseau | Le serveur décide de tout : achat (niveau, prix, monnaie), réserve, choix d'équipement (plafond de valeur), remise en partie, voiture. Le client ne fait que demander. |
| Fichiers | `Source/HotPoint/Salon/`, `Source/HotPoint/Equipement/` (gilet, déjà écrit par S14), `Data/Boutique.csv`, `Data/Salon.csv`, cette fiche |
| Brouillon | `Saved/Claude/S14/brouillon/` (l'interface TU1 y reste en pause jusqu'au choix du style) |

## Six questions (`TASKS/_METHODE.md` §2)

1. **Étape** : prépare l'étape 5 de `PROCEDURE.md` (première partie complète : on entre en partie avec son équipement) et l'étape 8 (autour de la partie) ; demandé par la session chef le 12/11.
2. **Règle** : GD §7 point 6 (tout s'achète, niveau + prix, réserve du salon, garage, une voiture par partie, kit de base et une voiture de départ gratuits) ; GD §7 points 3 et 4 (équipement emporté, plafond de valeur, argent sale et propre). **Contradictions trouvées** (règle la plus récente gagne, dites à la session chef) : GD §7 « Équipes et apparition » dit encore « les voleurs n'ont pas de voiture au départ » (remplacé le 12/11 par la voiture du garage) ; GD §7 point 3 dit « police : équipement délivré par l'armoire, sans achat » (remplacé le 12/11 par « absolument tous les équipements s'achètent »).
3. **Existant** : armes et kit de base (S8, `UHotPointArmes::ServeurKitDepart`, `ServeurDonnerArme`, `ServeurAjouterMunitions`) ; gilet (S14, `Equipement/HotPointArmure`) ; soins et objets du sac (S5 `Data/Soins.csv`, S6 `UHotPointSac::RecevoirObjet`) ; voitures jouables (S2 `Data/VoituresJouables.csv`, `AHotPointVoiture::ChoisirVoiture`, posées comme `UHotPointCommissariat::PoserVoiture`) ; **Narrative Pro installé (S16)** : sauvegarde (`NarrativeSaveSystem` : `UNarrativeSaveSubsystem::CreateActorRecord` / `LoadActorFromRecord`, `UNarrativeSave`, interface `INarrativeSavableComponent`) et inventaire avec vendeur et monnaie (`UNarrativeInventoryComponent`, `SetIsVendor`, `RequestLootItem`) ; EasyGameUI (menus).
4. **Fini quand** : à 2 joueurs (serveur + invité), l'invité achète une arme, un gilet, un soin et une voiture à la boutique (le serveur vérifie niveau, prix, monnaie), les choisit, lance, et apparaît en partie avec l'arme dans son emplacement, le gilet porté, le soin dans son sac et sa voiture à côté de lui, vu pareil par le serveur ; un tricheur (achat sans argent, objet non possédé, au-dessus du plafond) est refusé ; la réserve est retrouvée après un redémarrage (sauvegarde). Preuve : essais `HotPoint.TL1.*` verts.
5. **Risques** : réseau (tout passe par le serveur, contenu de la réserve envoyé au seul propriétaire) ; images/s (rien en partie : tout se fait à l'apparition) ; autres sessions (fichiers de S8, S5, S6, S2 seulement lus, jamais modifiés ; une demande à S8 pour une fonction propre d'équipement de départ) ; tricherie (le profil vit chez le serveur ; tant que Nakama n'est pas branché, la sauvegarde est celle de la machine serveur).
6. **Besoin du créateur** : rien de bloquant. Un essai quand le salon aura son habillage (après le choix du style).

## 1. Étude : 10 jeux

| Jeu | Boutique et déblocage | Réserve | Monnaies | Kit gratuit | Véhicule détruit | Ce qu'on prend |
|---|---|---|---|---|---|---|
| *Arc Raiders* | marchands, plans débloqués | coffre de la base (places limitées) | crédits | **kit gratuit** quand on n'a plus rien | — | réserve au salon, kit gratuit illimité, on risque ce qu'on emporte |
| *Escape from Tarkov* | marchands à niveaux de loyauté (niveau du joueur requis) | coffre (grille) | roubles, dollars, euros | kit « éclaireur » gratuit (Scav) | — | **niveau requis par article**, plusieurs monnaies selon le marchand |
| *The Finals* | armes débloquées par l'argent du jeu | casiers de tenues | VR (monnaie du jeu) | 3 classes de base | — | débloquer une fois, garder pour toujours |
| *GTA Online* | Ammu-Nation, rang requis par arme | garages (10 places) | dollars | pistolet de départ | **assurance** : réclamer la voiture contre des frais | garage, **assurance au lieu de la perte** |
| *Hunt: Showdown* | rang requis par arme | liste des chasseurs | Hunt dollars | chasseur « gratuit » à chaque partie | — | kit gratuit, prix qui montent avec le rang |
| *DMZ* (MW2/MW3) | armes assurées, temps de recharge | contrebande | argent de partie | arme assurée qui revient | — | ce qui est assuré revient après un délai |
| *Payday 3* | armes par niveau d'infamie, achetées en argent | inventaire de « loadouts » | cash | 2 armes de départ | — | niveau d'abord, puis achat |
| *Payday 2* | armes par niveau, achat en argent du casse | inventaire | argent « offshore » et « dépensable » | 2 armes de départ | — | **deux argents** (comme notre sale et propre) |
| *Gray Zone Warfare* | marchands à niveaux de confiance | coffre | dollars | kit de base des marchands | — | marchands par camp |
| *Dark and Darker* | marchands à affinité | coffre | or | équipement gratuit « écuyer » | — | personne n'est bloqué |

Ce que les joueurs en disent (avis Steam, forums) : on aime **le kit gratuit** (*Arc Raiders*, *Dark and Darker* : on n'est jamais bloqué après une mauvaise série), le **choix avant la partie** (on prépare sa sortie), **l'assurance des voitures** de *GTA Online* (perdre une voiture achetée cher est vécu comme une injustice) ; on n'aime pas les marchands trop lents à débloquer (*Tarkov*) ni un coffre trop petit (*Tarkov*, *Arc Raiders* au lancement).

## 2. Décisions (règle « Décider soi-même »)

- **L1 — Deux camps, une boutique** : chaque article dit son camp (VOLEUR, POLICE ou TOUS). Les voleurs paient en argent **sale** les objets illégaux (armes à feu, munitions, crochets, disqueuse : le marché noir, GD §7 point 4) et en argent **propre** le reste (gilets, soins, outils légaux, voitures). **La police paie tout en argent propre** (elle n'a pas d'argent sale). Repère : *Payday 2* (deux argents).
- **L2 — Niveaux et prix** : calés sur l'économie de `Data/Butin.csv` (une supérette rapporte 100 à 300 $, une armurerie 300 à 600 $, la banque 850 à 1 500 $) : une arme moyenne coûte **1 à 2 bonnes sorties**, la meilleure **5 à 6** (*Arc Raiders*, *Tarkov*). Les niveaux s'étalent de 1 à 28 pour que chaque niveau ouvre quelque chose (*Payday 3*). Chiffres : `Data/Boutique.csv`.
- **L3 — Kit de base gratuit et illimité** : couteau et pistolet (S8), et pour la police le gilet de service ; **une voiture de départ gratuite** par camp (la rang 1 de `VoituresJouables.csv`). Ils ne sortent jamais de la réserve (*Arc Raiders*).
- **L4 — Deux emplacements d'arme** (S8) : le couteau reste l'arme de repos (emplacement 1) ; le salon choisit **l'arme à feu de l'emplacement 2** (le pistolet par défaut). Les munitions achetées partent en réserve de calibre.
- **L5 — Plafond de valeur** (GD §7 point 3) : la valeur de ce qu'on emporte (prix d'achat, sans le kit ni la voiture) est plafonnée selon le niveau : **1 500 $ au niveau 1, +500 $ par niveau, 15 000 $ au plus** (`Data/Salon.csv`). Repère : *DMZ* (valeur d'assurance), *Arc Raiders* (on ne part pas avec tout).
- **L6 — Ce qu'on emporte est risqué** : armes à feu achetées, gilet, soins, outils et munitions **quittent la réserve** au départ en partie ; ils reviennent par l'extraction (T10b : `UHotPointSalon::ServeurRendre`, prête) ; perdus sinon (GD §7 point 3). Le kit et la voiture ne quittent jamais la réserve.
- **L7 — Voiture détruite ou saisie : jamais perdue** (assurance de *GTA Online*) : elle revient au garage avec **une remise en état de 10 % de son prix** (argent propre), à payer avant de la reprendre ; la voiture de départ est gratuite et sans remise en état. Une voiture volée pendant la partie n'est jamais gardée (GD §1).
- **L8 — Pas d'achat en partie** : la boutique ne marche qu'au salon (GD §7 point 6). Les armureries de la carte se braquent (S13).
- **L9 — Sauvegarde : celle de Narrative Pro** : le salon est un composant de l'état du joueur qui suit l'interface `INarrativeSavableComponent` ; le serveur l'écrit et le relit avec `UNarrativeSaveSubsystem::CreateActorRecord` / `LoadActorFromRecord` dans un `UNarrativeSave` (une case par joueur, `HotPointSalon_<identifiant>`). On n'utilise pas la sauvegarde « joueur seul » du pack telle quelle : elle replace aussi le personnage à sa position enregistrée. Plus tard, le même enregistrement part chez Nakama (`ARCHITECTURE.md` §7).
- **L10 — Inventaire** : la réserve suit le modèle de l'inventaire de Narrative (vendeur + réserve + monnaie) ; ses objets demandent une classe d'objet par article : ils viendront avec les objets d'arme d'Arsenal de S8 (en cours). Pour le chemin principal, la réserve est une liste d'articles de `Boutique.csv` tenue par le serveur et envoyée au seul propriétaire (le sac de Narrative est envoyé à tous : S16, `TS16` l.50).
- **L12 — Les voitures se méritent par niveau, la vitesse reste bornée** (question de S2, 12/11 : 180 à 930 ch) : le créateur veut que « chaque voiture se mérite en achetant, en fonction des niveaux » : niveaux et prix suivent le rang de la voiture dans son camp (*GTA Online*, *Forza Horizon*). Pour que l'argent n'écrase pas la poursuite, l'écart de vitesse se règle par la conduite arcade (S17 : vitesses de pointe proches dans une même catégorie) ; une voiture plus chère gagne surtout en accélération et en tenue, jamais assez pour semer à coup sûr une voiture de départ conduite par un bon joueur. À mesurer par S17 avec la voiture de départ et la plus chère.
- **L13 — Le personnage de Narrative** (S16) : s'il apparaît avec le pion du pack (`bCorpsDuPack`), son arme et ses munitions sont des objets d'Arsenal : le salon les fait donner par `HotPointNarrativeKit::ServeurEquiper` (S16) ; gilet, plaques et voiture passent par notre chemin.
- **L11 — Menus** : ceux d'EasyGameUI, posés à l'habillage (après le choix du style, étape 2). Jusque-là, un écran de salon simple, fonctionnel au clavier, à la souris et à la manette.

## 3. Éléments

| Élément | Ce que fait le joueur | Ce que décide le serveur | Essai |
|---|---|---|---|
| E1 Boutique | voit les articles de son camp, verrouillés sous son niveau ; achète | niveau ≥ requis, monnaie suffisante, camp ; débite, ajoute en réserve | `TL1.Achat`, `TL1.Tricheur` |
| E2 Réserve et garage | voit ce qu'il possède (quantités, voitures) | contenu envoyé au seul propriétaire | `TL1.Achat` |
| E3 Choix d'équipement | arme d'emplacement 2, gilet et plaques, soins, outils, munitions, voiture | possédé, plafond de valeur, voiture en état | `TL1.Choix`, `TL1.Tricheur` |
| E4 Départ en partie | apparaît avec son choix | arme, gilet, sac, munitions, voiture posée à côté ; retire de la réserve ce qui est risqué | `TL1.Reseau` (2 joueurs, 50 ms, 1 % de pertes) |
| E5 Sauvegarde | retrouve sa réserve | écrit et relit le profil (Narrative) | `TL1.Sauvegarde` |
| E6 Remise en état | paie la voiture abîmée | 10 % du prix, argent propre | `TL1.Choix` |

## 4. Demandes aux autres sessions

| À | Demande |
|---|---|
| S8 armes-tir | `UHotPointArmes::ServeurEquiperDepart(FName ArmeEmplacement2)` : met l'arme dans l'emplacement 2 avec un chargeur plein, sans rien faire tomber ; en attendant, le salon échange le pistolet et retire le pistolet tombé (`Salon/HotPointSalons.cpp`). Colonnes de prix et de niveau : dans `Data/Boutique.csv`, pas dans `Armes.csv`. |
| S6 sacs | rien à changer : les soins et outils choisis entrent par `UHotPointSac::RecevoirObjet` ; l'extraction (T10b) appelle `UHotPointSalon::ServeurRendre` |
| S2 voitures | la voiture de départ est posée comme celle du commissariat (`ChoisirVoiture`) ; les voitures rares de la carte ne se gardent pas |
| Session chef (documents) | GD §7 « Équipes et apparition » et §7 point 3 « Police » à mettre d'accord avec le §7 point 6 (voir question 2) |

## Rapport de l'agent (12/11, 23 h 10)

- **Fait** : `Data/Boutique.csv` (51 articles), `Data/Salon.csv`, `Data/Armure.csv` ; `Source/HotPoint/Salon/` (boutique, salon du joueur sur son état, serveur `UHotPointSalons`, écran `HotPoint.Salon.Ecran`, commandes `HotPoint.Salon.Donner|Acheter|Lancer`) ; `Source/HotPoint/Equipement/HotPointArmure.*` (gilet : bouclier, gilet de service de la police, plaques, rendu au QG) ; sauvegarde Narrative Pro (`NarrativeSaveSystem` ajouté à `HotPoint.Build.cs`). Le choix va au personnage **suivant** celui du « Lancer » (celui qui entre en partie).
- **Preuves** : compilation verte (R21, 22 h 46 ; correctifs dans les compilations de S2 22 h 55 et S17 23 h 02) ; `HotPoint.TL1.Donnees`, `TL1.Reseau` (2 joueurs, 50 ms, 1 % de pertes) et `TL1.ServeurDedie` **3/3 verts** (`Saved/Claude/S14/salon/essais3/tests.log`) : achats de l'invité vérifiés par le serveur, 6 refus du tricheur, plafond, mitraillette à la place du pistolet sans arme laissée au sol, gilet 50, réserve légère 60, 2 pansements de plus dans le sac, sa voiture car_047 posée à côté et vue par l'invité, réserve vidée de ce qui est emporté, profil relu de la sauvegarde, remise en état payée.
- **Non-régression** (`Saved/Claude/S14/salon/nonregression*`) : T06s, T05a, T08a : 38/40 au 1er passage ; relancés : `T06s.Rattrapage` vert 2 fois sur 2, `T08a.LiberationReseau` vert 1 fois sur 2 (« chez l'invité, l'hôte n'est pas menotté » : délai de réseau ; même genre d'aléa que T08a.DeplacementsReseau noté par S10 le 11/11). Non vérifié : qu'il était déjà aléatoire sans mon code (il faudrait recompiler sans lui).
- **Pas fait** : habillage (menus d'EasyGameUI, après le choix du style) ; trajet réel salon → file → carte (étape 8 : matchmaking, serveurs) : le chemin est essayé dans une même partie (réapparition) ; inventaire en objets de Narrative (L10, quand les armes d'Arsenal de S8 seront prêtes) ; absorption du bouclier (3 lignes demandées à S5) ; `ServeurEquiperDepart` demandée à S8 ; retour par l'extraction (T10b) : `ServeurRendre` prête.
