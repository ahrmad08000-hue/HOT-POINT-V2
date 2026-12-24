# T37 — Police IA logique (GDD 02 §7)

Construite le 24/12, avec une revue complète du travail du jour demandée par le créateur.
Skills utilisés :
- `ue-ai-navigation` : une IA ne se déplace que sur un maillage enregistré ou construit, avec un volume autour (→ les chemins de la ville, (b)).
- `ue-networking` : le serveur décide de tout, l'écran ne fait qu'afficher (→ sommation, secours, renfort).
- `ue-testing-debugging` : un essai par règle, serveur dédié compris (→ `HotPointForcesTest.cpp`).

## (a) Règles et décisions
| Règle | Chiffre | Où |
|---|---|---|
| Un bruit fort (tir, alarme, vitre, porte forcée) attire les **2** policiers IA libres les plus proches vers un lieu **approximatif** (±20°), pendant 20 s | `ia_ecoute_*`, colonne `ia` de `SonsIndices.csv` | `UHotPointOuie::AlerterIA` |
| Voleur novice (niveau 4 ou moins) : entendu 30 % moins loin | `ia_novice_*` | idem |
| **Sommation** avant d'interpeller et 1,5 s avant de tirer sur un « armé » ; une seule pour tous les agents, toutes les 30 s ; aucune attente s'il vient de tirer | `ia_sommation_s`, `ia_attaque_recente_s` | `UHotPointPolice::SommerPuisAgir` |
| **Renfort** : un agent touché par 2 voleurs en 10 s fait venir 3 agents libres à moins de 150 m, au plus toutes les 30 s | `ia_renfort_*` | `SurAgentTouche` |
| **Secours** : un agent sans menace relève un civil blessé (3 s, à 25 m au plus) ; touché par balle, un civil reste à terre 20 s | `ia_secours_*`, `civil_blesse_balle_s` | `AHotPointPolicierIA::Secourir` |
| **Recoupement** : 2 ou 3 sources **différentes** en 60 s et 150 m resserrent la piste (×0,65 ; ×0,5) | `recoupement_*` | `HotPointPiste` |

Trois questions :
- **Abus** : un leurre sonore ne vide pas la ville (2 agents, jamais les gardes en poste) ; blesser un passant n'arrête pas une poursuite (pas de secours sous la menace) ; répéter le même témoignage ne prouve rien.
- **Vécu du perdant** : il lit « POLICE ! NE BOUGEZ PLUS ! » avant le premier tir et peut se rendre ou fuir ; le renfort déplace des agents, il n'en crée jamais.
- **Identité** : une police qui enquête et prévient, pas une police qui devine.

## (b) Défaut grave trouvé : la police IA ne marchait pas dans la vraie ville
- **Cause** : `L_VilleNeuve` n'avait aucun maillage de navigation. 1 053 apparitions sur 1 053 dans les journaux gardés : « 0 point sur le maillage ». Les essais passaient, car leurs cartes d'essai en ont un.
- **Réparé** : `Tools/ville_neuve/navigation.py` pose un volume et calcule les chemins d'avance (82 s, 14 Mo, enregistrés avec la carte). En partie, le serveur ne recalcule plus rien.
- Limite de recherche portée de 2 048 à 16 384 (`DefaultEngine.ini`) : 399 points de rue sur 442 joignables d'une traite depuis le départ ; les 43 autres sont à plus d'un kilomètre, aucune rue n'est coupée (chaque tronçon et les 8 ponts essayés un par un). Recherche la plus longue : 4,2 ms.
- **À refaire après chaque changement de sol, d'immeuble ou de mobilier solide de la ville.**

## (c) Revue du 24/12 : ce qui était mal fait
- Achat d'équipement : le grade était vérifié au départ seulement, il l'est aussi au choix (`HotPointSalon`). Aucune triche n'était possible : aucun objet réservé à un grade n'est encore jouable.
- Une rafale écrivait une erreur au journal à chaque balle après la première (`HotPointSens`).
- Essais périmés remis d'aplomb : T08a (vitesses de marche), décalques, packs, sol de l'essai des vitres.

## (d) Preuves
- `HotPoint.T37.Logique`, `.Sommation`, `.ServeurDedie` (100 ms, 1 % de pertes), `TR1.Piste.Recoupement` verts ; après la réparation de la ville, 64 essais sur 64 verts (`Saved/Claude/t37c/`).
- Images par seconde (3440 x 1440) : 56 en moyenne ; calcul du jeu 7,5 ms, comme avant les chemins (`mesurer_fps.py`).
- Vu en ville (`Saved/Claude/TJ1/t37b/`, script `controle_police_ia`) : l'agent s'arrête près du civil à terre, le relève, crie, plaque et menotte le voleur ; sommation avant tir vue dans `Saved/Claude/TJ1/t37/`.

## (e) Reste, non vérifié
- Ni le renfort ni la venue sur un bruit n'ont été regardés à l'écran (essais seulement). Rien n'a été joué à la main.
- Les chemins ignorent les voitures garées et la circulation : un agent peut buter contre une voiture (non observé).
- Pas fait : chien (T33), points d'intuition (T34), un joueur policier qui relève un civil, le son du cri (au choix du créateur), message de renfort aux policiers humains.
- `HotPoint.T08a.DeplacementsReseau` (ancien personnage) rate rarement : 22 corrections pendant l'escalade, 2 passages sur 23 ; vert 3 fois sur 3 relancé seul. Cause pas cherchée.
- `foret.py` : le remplacement du modèle `VN_Arbre_Pin_loin` serait perdu si la carte était entièrement reconstruite.

## (f) Tenue de l'arme vue de l'extérieur : RÉPARÉE (24/12)
- **Vu** : à la 3e personne et chez les autres joueurs, l'arme traversait la tête et l'avant-bras passait derrière la nuque (depuis le 17/12).
- **Cause** : la place de l'arme se mesure **depuis la tête**, et elle restait à (0, 0, 0). Le pack la remplit par des messages d'un client que nous refusons (`ROS_PoseLocRot`), sans remplaçant. Première piste fausse : écrire `ItemPoseLoc` ne changeait rien ; le schéma `ABP_FP_ArmsProcedural`, exporté en texte, a donné les vraies cases.
- **Fait** : `PlacerArmeFPS` (`Source/HotPoint/Player/HotPointJoueurFPS.cpp`) écrit sur chaque machine `HandLocation` / `HandRotation` (son propre corps), `BaseLocRep` et `AimLocRep` (les autres joueurs), d'après l'arme répliquée. Rien ne circule en plus. Vue par les yeux et visée : place inchangée.
- **Réglage** : `Data/Armes_Mains.csv`, colonnes `tenue_*` (X vers le haut, Y devant, Z à droite, en cm depuis la tête). Essais : `HotPoint.FPS.TenueArme "x y z tangage lacet roulis"`.
- **Preuves regardées** : les 7 armes de côté, de trois quarts et par les yeux (`Saved/Claude/TJ1/tenue6/planche.png`) ; 5 armes vues par un deuxième joueur, à la hanche, en joue et en recharge, serveur dédié, 100 ms et 1 % (`Saved/Claude/TJ1/tenue_reseau2/planche.png`). Essais : 62 verts, 1 rouge (ligne ci-dessus).
- **Non vérifié** : en course, accroupi, à plat ventre et en sautant ; rien joué à la main.
