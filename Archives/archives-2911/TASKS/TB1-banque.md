# TB1 — La banque jouable

| Champ | Valeur |
| --- | --- |
| Statut | **proposée** (06/11/2026, soir ; **mise d'accord le 07/11** avec les règles du QG et du créateur du 07/11 : niveau 20, discret ou bruyant, dispositifs de surveillance (B26), menacer l'employé (B25), argent sans plafond (B15) ; **la banque fournie par le créateur est arrivée** : `Content/ModularBank` et `Content/BankHeistBundlePack`, branchés élément par élément en B19) : étapes 1 et 2 du cycle complet faites, relues par un agent neuf (27 points corrigés) ; **5 questions au créateur** (QB1 à QB5, §9) : **toutes répondues** (06/11, 19 h - 19 h 45 : perceuse 160 s, nuit plus riche et plus risquée, planque 5 déplacée, agences en V1, badge dans un coffre) ; **règle du créateur du 06/11, 21 h 40 (« comme un vrai criminel ») : fiche mise d'accord le soir même** (guichetiers et clients braqués, frappés ou tués ; B3, B4, B5, B24, B25) ; **2 nouvelles questions, répondues le 06/11 vers 22 h 40** (QB6 = A : le guichetier ouvre le coffre sous la menace, avec temporisation et alarme silencieuse ; QB7 = B : tenir la foule ; otage emmené et bouclier humain également autorisés) ; **QB8 posée le 06/11 vers 23 h 15, répondue vers 23 h 45** : **2 policiers postés de bas niveau et des vigiles** (4 au moins dans le hall, choix du créateur du 07/11) ; **la banque elle-même sera fournie par le créateur le 07/11**, à intégrer à la carte (B19) ; restent aussi les décisions générales et les questions des autres sessions avant les étapes 3 à 12 |
| Agent | Claude Code, ordinateur d'Ahrmad, session « banque » (lancée par la session d'origine « Nouvelle map de jeu ») |
| Modèle | Opus 5.5 |
| Réseau | **Le serveur décide de tout** : état de la banque (ouverte, fermée, braquée, en recharge), porte de la salle des coffres, perceuse, temporisation, code, réactions des guichetiers, garde. Le client ne fait que demander (touche E) ; il reçoit l'état par la **réplication** (le serveur envoie l'état à chaque joueur). Essais : 2 joueurs simulés (50 ms par sens, 1 % de pertes), serveur dédié simulé, client tricheur refusé, joueur qui arrive en cours de braquage, charge à 14 joueurs autour de la banque (§8) |
| Branche | `agent/claude/TM3-ville-neuve` (règle de la session d'origine, 06/11 : la branche TM3 contient tout depuis la fusion d194f68f et compile seule), par `python -I -B Tools/ville_neuve/enregistrer.py "…" --seulement=<chemins> --pousser`. Chemins de la banque déjà dans `CHEMINS` : `TASKS/JEU-banque.md`, `TASKS/TB1-banque.md`, `Source/HotPoint/Ville/Banque`, `Data/Banque.csv` (plus `TASKS/_JOURNAL_TM3.md`). Compilation et Unreal : à tour de rôle, créneau demandé à la session d'origine. Fusion dans `main` par la session d'origine, après compilation et essais |
| Dépend de | **Décisions générales** (`TASKS/JEU-COMPLET.md` §7, posées par la session d'origine) : **1** (la ville neuve devient la carte), **4** (le gérant pendant un vol), **5** (quand la banque entre), **6** (horaires), **7** (gardes), **8** (intérieurs) ; ce que chaque autre choix change : §2. **Questions d'autres sessions** : Q1 d'argent-sac (plafond du sac : **tranchée le 06/11 au soir, A**, 1 000 pièces, pas de grand sac de banque), Q3 de la piste (enlever la balise), décision n° 8 d'argent-sac (ce que lâche un joueur qui quitte le jeu), Q4 des intérieurs (gratuit ou achat). **Travail des autres** : T06a (lieu, objectifs, recharge ; fouille), T06s (sac ; argent-sac), T04b (signalements ; piste), T07b et T07c (police IA qui poursuit, gardes postés, caméras ; Ibrahim), T06c (IA du gérant ; commerces), T08a (saisie ; arrestation), TM2 (civils clients ; pnj-civils), TM3i-3 (intérieur, portes ; interieurs), TM3f et TM3h (navigation, nom affiché, enseigne, lignes de lieux ; carte-tm3), brique SABOTER (carte-vivante), TS3 (sons) |
| Étude | `TASKS/JEU-banque.md` (14 jeux et la vraie banque française, 87 sources, méthode Unreal 5.8 vérifiée dans les en-têtes). Les numéros entre crochets [n] renvoient à ses sources ; « R3 », « R8 »… aux règles de l'étude de la fouille (`TASKS/JEU-fouille.md` §6) |
| Budget prévu | Travail complet du système banque, ses dépendances, contenus finaux, données, serveur dédié, essais réseau et intégration à la partie complète |

## Mise en œuvre de la sous-session S13 « commerces-banque » (11/11)

Demande du créateur (11/11, deuxième vague) : utiliser ce qui reste de `StorePropsCollection`, `ATM_Cashmachines`, `ModularBank` et `BankHeistBundlePack` pour que commerces, distributeurs et banque soient **complets** (intérieurs remplis, objets volables, caisse, coffre, alarme, caméras). Fiches reprises : `T06c-commerces.md`, `T06d-distributeurs.md`, `TB1-banque.md`.

### Ce qui est fait (étapes 3, 4, 5, 7, 8, 9 du cycle complet)

**Code** (`Source/HotPoint/Ville/`, serveur qui décide, réseau endormi tant que rien ne change, pertinence 150 m) :
- `Commerces/HotPointCommerce` : un commerce posé sur chaque lieu de commerce de la fouille. Horaires (horloge commune), caissier ou gérant au comptoir, achat (E), vol à l'étalage (Maj + E 1 s, remarqué s'il est vu par l'employé ou la caméra), menace arme pointée (A9 : 8 m, 15°, 6 s, la recette du coffre dans le sac, MENACE_EMPLOYE_CLE), braquage (A6 : E 20 s, tir d'intimidation × 0,5, faute du dos tourné, riposte tirée une fois), riposte (A7 : tir à 25 % après 1,8 s, ligne de tir vérifiée, ou coup de 10 points qui coupe la barre), bouton (règle d'A9 : tenu = pas d'alarme, relâché = 3 s, frappé = tout de suite, une alarme par visite), fuite devant une arme (A4 : mains levées 6 s, porte de service, retour 2 min après le dernier bandit armé), méfiance (+25 points, armé), gérant tué (GERANT_TUE, scène de crime de S4, deuil, un proche reprend), rideau de fer, panneau d'horaires, étui plein ou vide (O11), bouton d'alarme, enregistreur (O12 : la police le lit, un bandit le casse), caméra (O8, masquable).
- `Commerces/HotPointEmploye` : l'employé (ACharacter : les balles le trouvent ; santé de S5 ; mort = intouchable, corps 180 s), sa place et son geste se calculent sur chaque machine d'après son état (rien n'est envoyé au repos).
- `Commerces/HotPointCommerceObjets` : présentoir (stock vu baisser), caméra (champ, portée, ligne de vue ; masquée 15 min), enregistreur.
- `Commerces/HotPointSonnerie` : la sonnerie d'alarme calculée (cloche de magasin à timbre, 21 coups/s, 100 m) et sa lampe rouge, en attendant le son demandé au créateur.
- `Commerces/HotPointDecor` : le mobilier posé par chaque machine d'après les plans, calé par sa boîte, à l'échelle d'origine des packs ; les articles des rayons posés par un rayon tracé vers le bas sur la vraie tablette (jamais d'objet qui flotte) ; caisses et coffres de la fouille habillés.
- `Distributeurs/` : 20 distributeurs posés depuis le fichier de la carte, modèle selon le porteur, forçage (Maj + E 5 s ; 3,75 s avec un pied-de-biche), alarme de la grappe dès le début (une par visite), 55-160 $ chauds, recharge de 10 min par grappe, retrait à la carte volée (code connu, 5 % noté, 3 essais à 1,9 %, carte avalée, 10 retraits par heure), caméra masquable.
- `Banque/` : la banque (guichets = commerces GUICHETIER, vigiles armés, 2 caméras, coffret électrique, tiroir du directeur, porte de la salle des coffres : perceuse 160 s arrêtable par un policier et relançable, code et temporisation 90 s, alarme silencieuse 60 s après une ouverture de nuit, zones avec jauge, alarme sonore ou silencieuse, remise à zéro à la fin de la recharge).
- `Data/HotPointHorloge` : l'horloge commune des lieux (le ciel de la ville neuve), branchée aussi dans la fouille (3 lignes, `EstOuvertFouille`).
- Liens (2e tour) : les **clients PNJ au comptoir** de S11 (`UHotPointFoule::OnClientAuComptoir` : l'employé le plus proche encaisse 1,5 s après l'arrivée du client, 2 à 5 s, bip de caisse ; jamais pendant une menace ou un braquage ; places `CLIENT_1`, `CLIENT_2` écrites pour les 30 lieux : 1,9 m devant l'employé, le suivant dans la file ou à côté au zinc) ; les **2 policiers IA postés** de la banque (S10 : `UHotPointPolice::DefinirPoste(BANQUE_1, GARDE_1/GARDE_2)`, ouverts de 9 h à 17 h, fermés hors des heures et pendant une visite fermée). Les deux liens compilent avec ou sans le code des autres (`__has_include`, `requires`).

**Données** : `Data/Commerces.csv` (14 colonnes de plus, lignes VIGILE), `Data/Commerces_Mobilier.csv` (305 lignes : 8 types de commerce), `Data/Banque_Mobilier.csv` (73 lignes), `Data/Commerces_Gestes.csv` (32), `Data/Banque.csv`, `Data/Distributeurs.csv`, `Data/Nourriture.csv` (modèles des packs) ; données de la fouille : le **« lot 2b » de la fiche T06a** (jamais fait par la fouille ; confié à S13 par la coordinatrice le 11/11 à 19 h) : 34 lieux de la ville neuve dans `Data/Lieux.csv` (BANQUE_1 porte ses 2 caisses et 6 coffres ; le type BANQUE reste vide, comme le veut l'essai T06a), 6 types dans `Data/TypesLieux.csv` aux chiffres de la fiche (murs 4,6 m ; l'hypermarché a 4 caisses), 35 lignes de `Data/Butin.csv` (chiffres de la fiche ; pharmacie en objets du sac, de l'argent seulement à sa caisse ouverte (E23) ; la nuit, des autoinjecteurs de plus à la réserve) dont les **objets de valeur demandés par S6** (coffres de la banque : lingot 8 %, bijoux 20 %, montre en or 25 %, un au plus ; maison : bijoux 10 %, montre en or 20 %, ordinateur 15 %, pansement 30 % ; hypermarché : sac de billets 15 %) et les **armes demandées par S8** (armurerie : fusil d'assaut 12 % et de précision 6 % au coffre, fusil à pompe 25 % au râtelier, qui reste vide 42 % des fois (R21) : couteau 30 % et mitraillette 20 % au lieu de 40 et 30 ; maison : pistolet lourd 5 %), 452 repères dans `Data/Interieurs/Reperes_Interieurs.csv` ; comptes de `HotPointT03Test.cpp` (Lieux 40, TypesLieux 17, Butin 52 ; la catégorie SOIN du 1er tour, inconnue de T03, devient OBJET) ; essai T06a : la pharmacie n'a d'argent qu'à sa caisse ouverte (E23 : rayon et réserve sont des soins), et une ligne de la ville neuve prend sa taille dans `Lieux_VilleNeuve.csv` ; générateurs `Tools/commerces/plans.py` et `fouille.py`.

### Décisions prises par S13 (règle « Décider soi-même »)

| Décision | Raison | Repère |
| --- | --- | --- |
| La « clé du coffre » (A9) : l'employé tenu en joue 6 s ouvre le coffre et vide la recette dans le sac du bandit | une action, deux effets, sans objet « clé » à inventer ; même butin | *GTA Online* (le caissier remplit le sac), *Payday 2* (otage tenu qui obéit) |
| L'employé est un PNJ à part (`AHotPointEmploye`), en attendant la classe commune des civils | aucune classe de civil dans le code ; la petite interface du rôle permettra de passer à celle de S11 | accord de pnj-civils du 06/11 (rôle « commerce » qui pilote le civil) |
| Sonnerie d'alarme calculée | aucun son d'alarme dans les packs ; une cloche de magasin se calcule bien (timbre + marteau) | sonnerie de magasin réelle ; klaxon calculé de S1 |
| Échelle d'origine des packs, articles posés par rayon tracé | les packs sont à l'échelle réelle (Tailles_Objets.csv) ; on ne mesure pas les packs du créateur (règle du 11/11) : le jeu mesure lui-même la tablette | — |
| Banque : un plan à nous dans le lieu BANQUE_1 (hall, guichets, bureaux, salle des coffres au même niveau), pas la carte BankBuild entière | la salle des coffres de BankBuild est à −4,5 m, sous le sol de la ville (il faudrait percer le terrain de la ville neuve) ; le relevé de BankBuild reste disponible pour plus tard | — |
| Les murs de la salle des coffres sont les murs de coffres `SM_Vault_Box` du pack | une salle fermée sans cloison inventée, lisible comme une vraie salle des coffres | *Payday 2* (Big Bank) |
| La perceuse : une caisse à outils au pied de la porte en attendant le modèle demandé | aucune perceuse dans les packs (demandée le 07/11) | — |
| Coffres de la banque : un objet de valeur au plus (lingot 8 %, bijoux 20 %, montre en or 25 %, le plus rare tiré d'abord) | une salle des coffres doit valoir le risque sans remplir le sac de 3 objets lourds ; le groupe de la fouille donne « un au plus » | *Payday 2* (coffres individuels : bijoux, or), *GTA Online* |
| Le code du distributeur est connu par joueur, pas par carte | le sac ne distingue pas deux cartes ; le prochain retrait avec code réussit | — |
| Le cafetier du bar regarde la salle (il regardait le long du zinc) ; 4 tabourets au lieu de 5 : la place devant lui reste libre pour commander | un client doit pouvoir s'accouder face au cafetier ; et le cafetier voit la salle (vol, menace) | bars de *GTA V*, *Mafia* |
| Les vigiles tirent sur un bandit arme à feu en main ou violent dans la banque, ne menottent pas | règle du créateur (06/11 au soir) : PNJ armés qui défendent le lieu | *Payday 2* (gardes), *GTA Online* |

### Ce qui reste (liens, demandes, étape 10)

- **Essai du créateur** (étape 10) : entrer dans une supérette, un bar-tabac et la banque de la ville neuve ; acheter, voler, menacer, braquer ; forcer un distributeur ; percer le coffre.
- S9 : rez-de-chaussée creux et ouvert sur la façade aux 34 lieux (note partagée) ; S11 : civils aux distributeurs (`ServeurApprendreCode`) ; S5 : `ServeurSoigner` ; S6 : `ServeurPayer` ; S8 : son du coup de feu des PNJ.
- Assets toujours demandés : perceuse, son de l'alarme, coffre-fort compact, four de boulangerie, croissant, sandwich (en attendant : pain, baguette emballée et assiette des packs).

### Essais (étape 9 ; tours d'Unreal du 11/11 : 18 h 37 - 18 h 54, puis 22 h 06 - 22 h 25 ; journaux dans `Saved/Claude/S13/essais_*`)

- Compilation entière **verte** aux deux tours (`Build.bat -DisableAdaptiveUnity`, code 0 ; au 2e tour, les fichiers copiés sont remis à l'heure, sans quoi Build.bat croit tout à jour) ; 9 tables livrées `/Game/Commerces/Donnees/DT_*` (Atelier.CreerTablesS13 : mobilier 305 lignes, banque 73) ; `DT_Lieux` (40), `DT_TypesLieux` (17), `DT_Butin` (52) refaites par Atelier.CreerTablesJeu (verrou LFS ; les autres tables de T03, en lecture seule, ne sont pas touchées : empreintes vérifiées).
- **Verts** : `HotPoint.S13.Tables`, `Regles`, `Tricheur`, `Rattrapage`, **`ServeurDedie`** (achat, braquage, distributeur, perceuse, porte du coffre vue chez l'invité 2 s après le code : la porte reste éveillée et se pousse tout de suite) ; `HotPoint.T03.*` 4/4 (Tables, Livrees, Coherence, Evenements : rouges depuis le 1er tour, corrigés) ; `HotPoint.T06a.*` 23/24 dont Tables, Contenu (râtelier vide 42 % avec le fusil à pompe), Reseau, ServeurDedie.
- **`HotPoint.S13.Reseau`** (hôte + invité, 50 ms, 1 %) : **toutes ses vérifications vertes**, dont le client PNJ de S11 au comptoir (le caissier encaisse 1,5 s après son arrivée, vu chez l'invité, puis revient à son poste ; un lieu inconnu est ignoré), la menace (le décor de la carte d'essai `L_Quartier_Proto` qui coupe la vue du caissier, au comptoir de la supérette grise, est écarté de la vue par l'essai, sur cette carte seulement) et le vigile qui riposte (vu dès qu'il vise : avec les armes de S8, le bandit tombe avant 2,5 s). Le résultat reste « Fail », comme `S13.Charge14` et `T06a.Alarme`, **seulement** à cause des erreurs de lecture écrites par `Data/PNJ/Foule.csv`, `Civils.csv` et `Gestes.csv` (colonnes de S11 plus récentes que son code compilé ; son 3e tour, n° 38, les fera disparaître) : à relancer après ce tour.
- Liens : postes de police GARDE_1 et GARDE_2 de la banque déclarés à S10 (`UHotPointPolice::DefinirPoste`, 9 h-17 h) ; clients de S11 (`OnClientAuComptoir`) ; les deux branchés à la compilation seulement si le code de l'autre session est là.

## Objectif

Faire de la banque un vrai lieu de jeu, et non plus un décor (demande du créateur, 06/11 : « il n'y a pas de vraie banque, des vrais bâtiments exploitables, ce sont juste des décors »). De jour, la banque est ouverte : guichetiers, clients, 2 policiers postés de bas niveau et des vigiles armés (QB8) ; on la braque en force, avec une perceuse que la police vient arrêter. La nuit, elle est fermée : on y entre sans bruit et on ouvre le coffre temporisé avec le code du directeur ; le butin y est un peu plus gros et le risque un peu plus grand (réponse du créateur à QB2, 06/11). Dans les deux cas, le butin est gros, à emporter à plusieurs, et il porte une balise. Depuis la règle du créateur du 06/11 (21 h 40, « comme un vrai criminel », GD §5 et §6), les guichetiers et les clients se braquent, se frappent et se tuent comme tout PNJ.

## Tableau de suivi (règle `TASKS/_CYCLE_COMPLET.md`)

Colonnes = les 12 étapes : 1 se renseigner, 2 fiche, 3 données, 4 serveur, 5 contenu, 6 interface, 7 deux camps et PNJ, 8 liens, 9 essais, 10 essai du créateur, 11 revue « rien ne manque », 12 clôture.
✅ fait (preuve) ; ⏳ en cours ; ❓ question posée au créateur (date) ; ⬜ pas commencé. Preuve des ✅ des colonnes 1 et 2 : `TASKS/JEU-banque.md` et cette fiche (06/11). La colonne 2 porte ❓ quand l'élément attend une réponse (dernière colonne).

| Élément | Quand | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | Attend |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| B1 La banque (bâtiment, état, nom, enseigne, niveau) | TB1 | ✅ | ❓ 06/11 | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | décisions 1 et 5 |
| B2 Les horaires (ouverte, fermée) | TB1 | ✅ | ❓ 06/11 | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | décision 6 |
| B3 Les guichetiers | TB1 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | — (décision 4 tranchée ; QB6 = A, QB7 = B, 06/11) |
| B4 Les clients du hall | TB1 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | — (QB7 = B) |
| B5 Les caisses des guichets | TB1 | ✅ | ❓ 06/11 | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | décision 6 (décision 4 tranchée le 06/11) |
| B6 Les zones (hall, privé, salle des coffres) | TB1 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | — |
| B7 L'alarme (silencieuse, sonore) | TB1 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | — |
| B8 Les gardes : vigile et policier posté | TB1 | ✅ | ❓ 06/11 | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | nombre de vigiles (4 au moins dans le hall, choix du créateur du 07/11) ; décision 7 |
| B9 Les caméras et le coffret électrique | TB1 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | — |
| B10 La porte de service | TB1 | ✅ | ❓ 06/11 | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | décision 6 (QB2 répondue : A) |
| B11 Le bureau du directeur et le code | TB1 | ✅ | ❓ 06/11 | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | décision 6 (QB2 = A, QB6 = A) |
| B12 La porte des coffres : la perceuse | TB1 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | — (QB1 répondue : 160 s) ; modèle 3D : aucun dans les packs, demandé |
| B13 La porte des coffres : la temporisation | TB1 | ✅ | ❓ 06/11 | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | décision 6 (QB2 répondue : A, plus de risque la nuit) |
| B14 Les coffres individuels | TB1 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | — |
| B15 Le butin et sa balise | TB1 | ✅ | ❓ 06/11 | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | Q3 piste (Q1 d'argent-sac = A) |
| B16 La recharge et la plaque « FERMÉ » | TB1 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | — |
| B17 L'appel radio et le nom affiché | TB1 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | — |
| B18 Les sons de la banque | TB1 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | — |
| B19 L'intérieur, les modèles 3D et la place sur la carte | TB1 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | décision 8 (QB3 répondue : planque 5 déplacée ; banque fournie par le créateur le 07/11 : `ModularBank`, `BankHeistBundlePack`) ; photos au tour d'Unreal |
| B20 Les distributeurs en façade | TB1 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | — |
| B21 Arriver, partir, se déconnecter pendant un braquage | TB1 | ✅ | ❓ 06/11 | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | décision n° 8 d'argent-sac |
| B22 Les agences bancaires | V1 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | — (QB4 répondue : oui) |
| B23 La banque internationale | V1 | ✅ | ❓ 06/11 | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | décision 6 (QB1, QB2, QB5, QB6, QB7 répondues) |
| B24 La foule et les otages | TB1 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | — (QB7 = B : tenir la foule) |
| B25 Le coffre ouvert sous la menace | TB1 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | — (QB6 = A adapté à « menacer l'employé » ; « Vrai criminel gagne », créateur, 07/11 à 14 h 40) |
| B26 Les dispositifs de surveillance | V1 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | — (tranché par la session banque le 07/11, règle « Décider soi-même ») ; à faire : `Dispositifs.csv` (fouille, Ibrahim), boîtier de ligne (brique SABOTER, session carte) |

## 1. Le braquage en bref

**De jour (ouverte, 9 h - 17 h de l'heure du jeu)** : 2 guichetiers, jusqu'à 3 clients, 2 policiers IA postés de bas niveau et au moins 4 vigiles armés dans le hall (QB8, B8), 2 caméras.
1. Un bandit sort une arme dans le hall, force une caisse de guichet ou passe derrière les guichets : le guichetier appuie sur l'**alarme silencieuse** (`ALARME_LIEU`), les clients fuient et appellent (`TEMOIN`). Il peut aussi **braquer** un guichetier (qui remplit son sac avec la caisse), braquer un client (qui donne ce qu'il porte), les **frapper** ou les **tuer** : c'est une violence, la police IA tire (règle du créateur du 06/11, 21 h 40 ; B3, B4). Il peut aussi tenir la foule (« À terre ! ») ; otages transportés et boucliers humains autorisés.
2. Il pose la **perceuse** sur la porte de la salle des coffres (Maj + E 3 s) : alarme sonore, **160 s** de perçage (QB1, choix du créateur). Ou il fait entrer le code (QB6 = A) par un guichetier braqué : 90 s de temporisation, alarme silencieuse aussitôt (B25).
3. La police arrive pendant le perçage (en 40 à 65 s) : il faut tenir environ 100 s face à elle ; un policier peut arrêter la perceuse (E 2 s), un bandit la relance.
4. La porte s'ouvre : on force les 6 coffres individuels (Maj + E 3 s chacun).
5. On fuit avec 2 000 à 3 500 pièces, en plusieurs sacs, avec une **balise** qui donne un point chaud toutes les 30 s.

**La nuit (fermée)** : personne dedans, 2 caméras, alarme (QB2 = A ; le créateur, 06/11 : « La nuit oui mais avec un risque de butin un peu plus élevé », lu comme un peu plus de butin et un peu plus de risque).
1. On crochète la porte de service (E 12 s) ; on évite les caméras ou on les coupe au coffret électrique. La banque est un **gros lieu** : son **alarme silencieuse** prévient la police **20 s** après le crochetage (zone 2 fois plus large), sauf si on a coupé avant le **boîtier de ligne** dehors (parade retenue par la session banque le 07/11, B26) (règle du 07/11, B26).
2. On crochète le tiroir du bureau du directeur (E 12 s) : on apprend le **code du coffre**.
3. On entre le code (E 3 s) : la porte s'ouvre seule après 90 s de **temporisation**, sans alarme tant que personne ne voit.
4. On crochète les coffres (E 12 s chacun). **60 s après l'ouverture de la porte, l'alarme silencieuse part quoi qu'il arrive** (B13) : il faut vider vite, à plusieurs. Le butin de nuit est **un peu plus gros : 2 400 à 4 200 pièces** (+20 %, B14) et porte la même balise.

La perceuse marche aussi la nuit (alarme sonore). Partout, si un policier ou une caméra voit un bandit pendant un crochetage, l'alarme part (R17 de la fouille). Le serveur décide de tout.

## 2. Ce que changent les autres choix du créateur

| Décision | Choix recommandé par le plan | Si c'est un autre choix |
| --- | --- | --- |
| 1 La carte | Intégration de la banque dans la carte finale définie par `GAME_DESIGN.md` et les documents de ville ; l'intérieur complet, les accès et l'horloge du jeu sont requis |
| 4 Le gérant pendant un vol | **Tranchée par le créateur le 06/11 à 21 h 40**, au-delà du choix C : « comme un vrai criminel » (plan §4, GD §5 et §6) | Plus d'autre choix : le guichetier braqué remplit le sac avec sa caisse (la session commerces passe par `IHotPointPorteur`, T06s) ; guichetiers et clients peuvent être frappés ou tués (B3, B4, B5). Restent ouvertes, pour la banque : QB6 (le coffre sous la menace) et QB7 (les otages) |
| 5 Périmètre de la banque | La banque et ses parcours complets font partie de la V1 ; les dépendances techniques déterminent l'ordre de construction, pas une version grise |
| 6 Horaires | B (selon l'heure du jeu) | A (tout ouvert tout le temps) : pas de nuit à la banque ; B10, B11, B13 disparaissent et QB2 tombe |
| 7 Gardes | B (la poursuite d'abord) | A (les postes d'abord) : le garde de la banque est toujours là de jour, même si la poursuite manque de policiers. C (gardes en plus des 10 places) : le garde est toujours là, et peut l'être aussi la nuit (la règle de T07c « garde aux heures d'ouverture » ne s'applique plus à la banque) |
| 8 Intérieurs | A (un intérieur par type) | B : la banque a le sien (rien ne change). C : la banque ne possède pas d'intérieur dédié. Option non retenue : la version complète prévoit l'intérieur final de la banque |

## 3. Ce qui existe déjà

- **Le bâtiment** : `BANQUE_1` sur la ville neuve, (−481,2 ; −276,5), lacet −33°, 20 × 15 m, 16 m de haut, quartier du centre (`Data/VilleNeuve/Lieux_VilleNeuve.csv` ; `Tools/ville_neuve/blender/batiments.py` l.75, l.87). Coque fermée, sans porte ni intérieur.
- **Sa ligne de lieu** : 6 points, forcer 3 s, crocheter 12 s, recharge 900 s (`Lieux_VilleNeuve.csv`).
- **La touche E** (`Player/HotPointInteractif.h`), la **porte** répliquée (`Player/HotPointPorte.h`), le **canal d'événements** (`Core/HotPointEvenements.h` : `OnCrime`, `OnButinPorte`, `OnPlanque`, `OnVuParPolice`, `OnArrestation`), la **chaleur** (`Heat/HotPointChaleur.*`), les **policiers IA qui repèrent** (`Police/HotPointPolicierIA.h`, T07a), l'**horloge** (`VilleNeuve/HotPointCiel.cpp` l.192), l'**état répliqué rattrapé** (`VilleNeuve/CasseMonde.h`).
- **Prévu par les autres** : l'objectif typé de la fouille (`AHotPointObjectif`, T06a l.391), ses colonnes `objectifs`, `cameras`, `gardes`, `ouvert_de_h`, `ouvert_a_h` et `disponible_si` (T06a l.77, E14), sa recharge (R8), l'événement `OnFouille` (T06a E14, demandé à Ibrahim) ; les objets balisés du sac (`PIECES_TRACEES`, T06s) et `OnBalise` (piste et argent-sac, demandé à Ibrahim) ; `OnRapport` (piste).
- **Les objets 3D** : **la banque entière, fournie par le créateur le 07/11** (`Content/ModularBank` : façade, hall, guichets, porte de chambre forte, coffres individuels, liasses, lingots ; `Content/BankHeistBundlePack` : porte de chambre forte, alarme, caméra, grille) ; tableau en B19. Aussi : caméras `SM_DomeCam` et `SM_DomeCamWall`, portes de service `SM_Commercial_BackDoor_2m_01/_02` (`Content/CityStreets`) ; bouton d'alarme, porte blindée, cloisons vitrées (`Content/QAPoliceStation`). Manque seulement la perceuse.
- **Rien n'est codé** de la banque elle-même.

## 4. Les éléments, un par un

### B1. La banque : bâtiment, état, nom, enseigne, niveau
- **Bandit** : voit si la banque est ouverte (porte d'entrée ouverte, lumière), fermée (grille baissée) ou braquée (plaque « FERMÉ » avec le temps restant, B16).
- **Police** : voit le même état ; peut garder la banque (aucune annonce ne lui dit quand elle est braquée).
- **PNJ** : guichetiers et clients le jour seulement (B3, B4).
- **Voit et entend** : une enseigne au **nom inventé** (atelier « noms », GD §13 ; jamais une vraie banque). Le mot « BANQUE » s'écrit sur la façade : la lettre Q, qui manquait au jeu de lettres (`facades.py` l.348), a été ajoutée par la session carte le 06/11 vers 18 h 30.
- **Si ça rate** : deux joueurs qui voient deux états différents → un seul état, celui du serveur, répliqué à tous.
- **Chiffres** : 4 états : `OUVERTE`, `FERMEE`, `BRAQUEE` (de la première alarme ou du premier acte du braquage jusqu'à la fin de la recharge), `RECHARGE` affiché sur la plaque. **Version 1** : **niveau 20** requis pour poser la perceuse, entrer le code et fouiller les coffres (décision du créateur du 07/11 : « la banque est un très gros coup, ouvert à partir du niveau 20 », GD §4 ; elle se voit verrouillée, avec son niveau, sur la carte de la touche M, GD §6) ; un débutant lit « Niveau 20 requis » (GD §4 ; GD l.290 : pas de gros braquage avant d'avoir le niveau ; l'ancien niveau 8 de TMF l.75 est remplacé) ; le niveau 20 s'applique dès la version complète, conformément à `GAME_DESIGN.md`.
- **Place** : `BANQUE_1`, centre-ville. **Nouvelle place (07/11, QB9 = A)** : l'îlot n° 32 de la maquette, vers (−596 ; −103), au sud du centre près de la racine de la jetée (îlot de 149 × 91 m ; l'îlot actuel n° 40, 48 × 39 m irrégulier, ne reçoit pas les 45 × 42 m) ; aucune rue ni planque ne change ; planque 5 à 476 m ; **à 125 m de l'aire de chargement du yacht** (deux gros coups proches : gardé par la session carte le 07/11, commit aadcb57, « un quartier riche et tendu », comme le centre-ville de Verdansk dans *Warzone* ; à surveiller à l'essai du créateur : le temps d'arrivée de la police aux deux lieux) ; choix de la session banque sur la proposition de la session carte (l'autre îlot possible, n° 65 vers (−208 ; −563), mettait la planque 5 à 300 m tout juste). **Déplacée par la session carte le 07/11 (commit 0346dc3)** : (−592,6 ; −99,0), lacet 90 ; la façade regarde +y, vers le quai ouest (`QUAI_OUEST`, trottoir de 6 m) ; emprise 45 × 42 m (x de −615,1 à −570,1, y de −120,0 à −78,0) ; `plan.py --lieux` sans erreur. **Distances** : planque 5 à 475 m, planque 1 à 504 m, autres planques à plus de 1,1 km ; commissariat à 630 m ; banque internationale à 510 m ; bijouteries à 406 et 445 m ; racine de la jetée et aire de chargement du yacht à 127-145 m ; aucun autre lieu à moins de 80 m. La carte d'Unreal garde l'ancienne banque jusqu'à la prochaine construction de la session carte. Anciennes distances (place d'avant, calcul sur `Lieux_VilleNeuve.csv`) : `BIJOUTERIE_1` 236 m, `PLANQUE_1` 296 m, `PLANQUE_5` 332 m (159 m avant son déplacement du 06/11, QB3), `BANQUE_INTERNATIONALE_1` 462 m, `EXTRACTION_PLAGE` 543 m, `COMMISSARIAT_1` 709 m.
- **Liens** : heure (B2) ; recharge (B16) ; sauvegarde persistante de l'état et du délai de recharge dans le monde, par le système de persistance.
- **Essais** : `HotPoint.TB1.Pose` (la banque est posée par le serveur à sa place, avec sa porte des coffres, son bureau, ses zones ; aucune carte écrite) ; `HotPoint.TB1.Etats` (passages entre les états, vus par l'invité).

### B2. Les horaires
- **Bandit** : de jour, braquage en force au milieu des clients ; la nuit, chemin sans bruit (ou perceuse).
- **Police** : le garde n'est posté que le jour (B8).
- **PNJ** : les guichetiers arrivent par la porte de service à l'ouverture et repartent à la fermeture ; les clients ne viennent que le jour.
- **Voit et entend** : grille baissée la nuit ; hall en veilleuse ; horaires écrits sur la porte.
- **Si ça rate** : un joueur se trouve sous la grille à 17 h → la grille attend que le seuil soit libre (jamais sur un joueur) ; les joueurs restés dedans sortent par la porte de service, qui s'ouvre toujours de l'intérieur.
- **Chiffres** : 9 h - 17 h de l'heure du jeu, soit 40 min ouvertes et 80 min fermées par journée de 2 h réelles (1 h de jeu = 5 min réelles, décision du créateur à son essai du 06/11, GD §6 l.226, commit 430cdea7 ; une seule horloge, `HotPointCiel`) (amplitude moyenne des agences françaises : 9 h - 17 h [82] ; GD l.225 ; plan §5.8). Valeurs dans les colonnes `ouvert_de_h`, `ouvert_a_h` de la ligne de lieu (T06a l.77), demandées à la fouille et à la session carte.
- **Place** : —
- **Liens** : une seule horloge, celle de `HotPointCiel` (plan §5.9) ; objectifs `disponible_si` (T06a E14).
- **Essais** : `HotPoint.TB1.Horaires` (à 9 h la banque ouvre, à 17 h elle ferme ; la grille attend un seuil libre ; sortie par la porte de service de l'intérieur).

### B3. Les guichetiers
- **Bandit** : depuis la règle du créateur du 06/11 (21 h 40, « comme un vrai criminel », GD §6 ; elle remplace « ni blessé, ni menacé, ni otage » du plan §4), il peut **braquer** un guichetier arme au poing (il obéit : il remplit le sac du bandit avec sa caisse, B5), le **frapper** ou le **tuer**. Braquer, frapper ou tuer un PNJ est une **violence** (GD §5) : le bandit devient « armé » et la police IA tire. Un guichetier braqué ouvre aussi la porte des coffres (B25). Tenir la foule (« À terre ! ») : B24 ; otage emmené autorisé (QB7 = B).
- **Police** : reçoit l'alarme silencieuse (B7) ; un guichetier tué : acte `CIVIL_TUE` et source `CORPS_TROUVE` de la piste (T04b A8).
- **PNJ** : 2 guichetiers (homme ou femme ; peau, âge, cheveux tirés dans la palette commune, `Data/Personnages/Peaux.csv` ; rien n'est lié au métier, GD §13). Vie normale : servent les clients au guichet. **Réaction**, déclenchée par un de ces trois faits : arme sortie dans la banque, caisse forcée, bandit qui passe derrière les guichets (zone privée, B6). Ils appuient sur le **bouton d'alarme silencieuse** tout de suite, **sauf celui qu'un bandit tient en joue à moins de 8 m** (règle du créateur du 07/11, « Menacer l'employé » : tenu, il ne peut pas appuyer ; lâché, il appuie 3 s plus tard ; tenu 6 s, il donne le code du coffre, B25), puis s'abritent sous le comptoir ; ils ne fuient pas (le guichet est fermé derrière une vitre). **Braqué** (arme pointée sur lui par un bandit proche) : il se relève, lève les mains et remplit le sac ; il a déjà appuyé sur le bouton (en vrai, la consigne est d'obéir et de donner l'alarme dès qu'on peut [50][51]). **Il ne riposte jamais** : un guichetier n'a pas d'arme et la consigne réelle est d'obéir [51] ; la riposte armée de la banque, ce sont les gardes (vigile ou policier IA, B8). Frappé : il se couche (état « Couché » des civils, violence autorisée, GAME_DESIGN.md §6) ; tué : son corps suit la règle commune des corps de la session pnj-civils (il reste 180 s, puis il est retiré dès qu'aucun joueur ne le voit ; colonne `duree_corps_s`, `Data/PNJ/`). À la fin de la recharge, les guichetiers reviennent à leur poste (un guichetier tué est remplacé).
- **Voit et entend** : le guichetier se baisse ; braqué, il lève les mains et remplit le sac (barre de remplissage chez le bandit) ; aucun son d'alarme (silencieuse) ; une réplique courte (V1, avec les voix).
- **Si ça rate** : le guichetier ne voit pas l'arme (dans son dos) → il réagit à l'événement, pas à une ligne de vue (plan §8, gérant IA) ; deux bandits braquent le même guichetier → il remplit un seul sac, celui du premier ; le bandit baisse son arme ou s'éloigne → le guichetier s'arrête et retourne s'abriter.
- **Chiffres** : 2 guichets (repères de l'intérieur) ; alarme à **0 s** (Payday 2 : il appuie dès qu'il se méfie [61] ; réel : un bouton par poste [50]) ; riposte **0 %** (réel [51]) ; **tir d'intimidation** : un tir qui ne touche personne divise par deux le temps de remplissage restant, une fois par braquage, comme pour le gérant (`tir_intimidation` 0,5, T06c ; GTA Online : tirer près du guichetier le tient [1]) ; **version 1** : il reconnaît une tenue signalée et appuie sur son bouton muet (T06c P6) ; la « marque du boucher » (refus de servir) est sans objet, car la banque ne sert rien aux joueurs ; **pas d'enregistreur** (`enregistreur` 0) : les caméras de la banque signalent en direct (`CAMERA_LIEU` en 2 s, B9), et le coffret électrique sert à les aveugler ; durée du remplissage et distance de la menace : celles du gérant braqué, fixées par la session commerces (plan §4 : la jauge de GTA Online).
- **Place** : derrière les 2 guichets (repères `PLACE_GUICHETIER_1/2`, B19).
- **Liens** : même IA que le gérant (T06c, session commerces), avec un profil « guichetier » ; ses réglages dans `Data/Commerces.csv`, ligne `GUICHETIER` (bouton puis s'abriter, ne pas fuir ; `zone_alarme` = `ZONE_PRIVEE`), acceptée par la session commerces le 06/11 (T06c P5) ; modèles : lignes `guichetier` homme et femme de `Data/PNJ/Civils.csv`, demandées à la session pnj-civils (06/11) ; décision 4 tranchée (§2) : réactions au braquage du profil `GUICHETIER` (remplit le sac, ne riposte jamais ; entre le code sous la menace, QB6 = A) demandées à la session commerces le 06/11 au soir ; actes `BRAQUAGE_GERANT` 20 (guichetier braqué, envoyé une fois à la fin du braquage réussi par l'IA du gérant ; `BRAQUAGE_CIVIL` 10 est pour un client) et `CIVIL_TUE` 10 de la piste (T04b A7, A8).
- **Essais** : `HotPoint.TB1.Guichetier` (arme sortie dans le hall → `ALARME_LIEU` sans son, une seule fois ; caisse forcée → idem ; bandit derrière les guichets → idem ; banque fermée → aucun guichetier ; braqué → remplit le sac, alarme quand même, `BRAQUAGE_GERANT` ; deux bandits → un seul sac ; frappé → couché ; tir qui ne touche personne → remplissage deux fois plus court, une seule fois ; tué → `CIVIL_TUE`, corps, remplacé à la fin de la recharge ; ne riposte jamais).

### B4. Les clients du hall
- **Bandit** : les clients sont des civils de TM2, comme partout (règle du créateur du 06/11, 21 h 40, GD §6) : il peut **voler** ce qu'ils portent (délit), les **braquer** arme au poing (ils donnent ce qu'ils portent), les **frapper** ou les **tuer** (violences, GD §5). Un client volé s'en rend compte tout de suite ; **parfois** il frappe le voleur, ou sort une arme et tire : qui, et à quelle fréquence, c'est la session pnj-civils (TM2) qui le fixe, avec des chiffres sourcés. La foule peut être tenue (« À terre ! ») ; otages transportés et boucliers humains autorisés.
- **Police** : reçoit leurs appels (`TEMOIN`, 15 s, 50 m + direction, GD §5).
- **PNJ** : civils de TM2 ; **3 au plus**. Ils entrent, attendent à une place, ressortent. Arme sortie : ils fuient dehors et chacun appelle une fois (GD §6), sauf si la foule est tenue (QB7 = B, B24).
- **Voit et entend** : file d'attente, cris de fuite (session sons).
- **Si ça rate** : un client coincé pendant la fuite → les clients sortent par la porte d'entrée, jamais par la salle des coffres.
- **Chiffres** : 3 = le nombre de places d'attente de l'intérieur (1 devant chaque guichet, 1 qui attend) : aucune valeur dans un CSV, c'est le nombre de repères `PLACE_CLIENT`.
- **Place** : repères `PLACE_CLIENT_1..3` (Smart Objects posés par le serveur, utilisés par les civils de TM2).
- **Liens** : comptent dans le plafond de 60 civils (plan §4) ; n'existent que si un joueur est à moins du rayon actif (TMF l.63).
- **Essais** : `HotPoint.TB1.Clients` (3 au plus ; arme sortie → fuite et un `TEMOIN` par client ; la nuit, aucun client ; braqué → il donne ce qu'il porte ; tué → `CIVIL_TUE` ; les ripostes sont essayées chez la session pnj-civils).

### B5. Les caisses des guichets
- **Bandit** : de jour, deux façons : **forcer** la caisse (Maj + E 3 s) : petit butin rapide ; ou **braquer le guichetier**, qui remplit le sac avec sa caisse (B3). Même butin dans les deux cas : la caisse est alors vide. La nuit, les caisses sont vides (l'argent est au coffre, comme dans la réalité [41]).
- **Police** : l'alarme silencieuse part dès le forçage (B3).
- **PNJ** : le guichetier réagit (B3).
- **Voit et entend** : « Maj + E — Forcer la caisse (3 s, alarme) » ; la nuit : « Caisse vide ».
- **Si ça rate** : relâcher avant la fin = rien (R3).
- **Chiffres** : 2 caisses ; **160 à 280 pièces** chacune ; forcer 3 s (`Lieux_VilleNeuve.csv`) ; pas de crochetage (pas sous les yeux du guichetier). Calcul : la banque entière garde les 2 000 à 3 500 de TMF l.75 (R5 : « la somme d'un lieu garde les fourchettes »), et un coffre vaut environ 1,75 fois une caisse (R5 : 1,7) : 2 × 160 + 6 × 280 = 2 000 ; 2 × 280 + 6 × 490 = 3 500.
- **Place** : repères `CAISSE_GUICHET_1/2`.
- **Liens** : objectif de T06a de type `CAISSE`, `disponible_si=OUVERT` (T06a E14) ; ligne `BANQUE_CAISSE_PIECES` de `Butin.csv` (PIECES, 160-280, 100 %), demandée à la session fouille ; ces liasses n'ont **pas** de balise. Guichetier braqué : il vide le même objectif `CAISSE` (un seul butin par caisse), par la voie du gérant braqué convenue entre la fouille et les commerces (T06a E19, commit 3c223c1). À la fin du braquage, le guichetier diffuse `OnCrime{Acte=BRAQUAGE_GERANT, Auteur=bandit, Victime=guichetier}` ; le lieu remet au bandit l'objectif le plus proche de chaque type de sa colonne `braquage_ouvre`. Pour `BANQUE` et `AGENCE`, cette colonne vaut **`CAISSE`** (accord du 06/11 au soir) : jamais le coffre par cette voie. Le coffre sous la menace passe par la banque (B25, QB6).
- **Essais** : `HotPoint.TB1.Caisse` (forcer de jour : butin dans le sac, alarme ; la nuit : vide).

### B6. Les zones
- **Bandit** : le **hall** est public de jour ; **derrière les guichets** et le **bureau** sont privés ; la **salle des coffres** est sécurisée. La nuit, toute la banque est privée.
- **Police** : un policier entre partout, librement.
- **PNJ** : —
- **Voit et entend** : une porte « Réservé au personnel », non fermée à clé, marque la zone privée.
- **Si ça rate** : un joueur ne sait pas où il peut aller → la zone privée se voit (porte, comptoir), comme les zones de Payday 3 [68].
- **Chiffres** : 3 zones. Un bandit **non recherché** vu dans une zone privée ou sécurisée par le garde ou une caméra : leur jauge monte comme pour un recherché ; **pleine, l'alarme silencieuse part** (`VU_VIGILE` ou `CAMERA_LIEU`, puis `ALARME_LIEU`, B7) et il devient recherché (crime `Alarme`, `CAMBRIOLAGE`) : même règle que la zone privée du yacht (TMF l.205). Payday 3 raccompagne ou arrête [68] ; chez nous, la police ne peut agir que sur un recherché (GD §8), d'où l'alarme.
- **Place** : volumes `ZONE_HALL`, `ZONE_PRIVEE`, `ZONE_COFFRES` (B19).
- **Liens** : « dedans ou dehors » (T06b-1 : une arme sortie dedans ne rend pas recherché par elle-même, GD §8) ; jauge de repérage (T07a, T07c).
- **Essais** : `HotPoint.TB1.Zones` (bandit non recherché dans le hall de jour : rien ; derrière les guichets : jauge, puis alarme et recherché ; la nuit dans le hall : jauge).

### B7. L'alarme
- **Bandit** : deux alarmes. **Silencieuse** : tout ce qui prévient sans forcer : l'alarme du lieu, qui part **20 s après un crochetage** (zone 2 fois plus large) et **tout de suite après un forçage** (gros lieu, GD §4, 07/11 ; B26), le bouton du guichetier (B3), une jauge pleine du garde ou d'une caméra en zone privée (B6) ; le bandit ne l'entend pas, mais il voit son point chaud (GD §5). **Sonore** : un forçage (caisse, porte de service, tiroir du bureau, coffre), la perceuse, ou un policier qui voit le bandit ; elle fait sonner aussi une visite commencée en silence.
- **Police** : les deux donnent le même signalement `ALARME_LIEU` (0 s, 30 m, GD §5), une seule fois par visite (R6), puis l'appel radio (B17).
- **PNJ** : les clients fuient à l'alarme sonore.
- **Voit et entend** : sonnerie et lampe rouge qui clignote au-dessus de l'entrée, son différent de la sirène de police (R7).
- **Si ça rate** : deux alarmes dans le même braquage → une seule par visite (R6) ; une silencieuse suivie d'un forçage : le son part, sans nouveau signalement.
- **Chiffres** : 0 s, 30 m (GD §5) ; entendue à 100 m, sonne **3 min** (R7 de la fouille : GTA Online et réel).
- **Place** : boîtier d'alarme sur la façade (objet « Burglar alarm », note ressources).
- **Liens** : chaleur `CAMBRIOLAGE` 15 (GD §5) ; braquer un guichetier : `BRAQUAGE_GERANT` 20 ; braquer un client : `BRAQUAGE_CIVIL` 10 ; deux violences (piste A7) ; recherché (GD §8) ; `OnCrime` (type `Alarme`, lieu `BANQUE_1`) ; le son et la lampe sont ceux du lieu (fouille, T06a E5) : alarme muette par la colonne de lieu `alarme_bouton_muette` = 1, **acceptée par la fouille le 06/11** (T06a E5) : tout crime `Alarme` venu d'un autre module (bouton des commerces, garde, caméra) ouvre la visite, lance la recharge et part à la piste, sans son ni lampe ; un forçage ou une vue de la police fait ensuite sonner 3 min, sans nouveau signalement ; un autre bandit qui force reçoit son propre `CAMBRIOLAGE`. Le crime du bouton porte `Auteur` = le bandit (ligne `GUICHETIER` des commerces, acceptée le 06/11).
- **Essais** : `HotPoint.TB1.Alarme` (une seule alarme par visite ; silencieuse : aucun son chez l'invité, mais le signalement part ; sonore : son chez les deux pendant 3 min).

### B8. Les gardes : vigile et policier posté (QB8)
- **Bandit** : deux sortes de gardes existent depuis la décision du créateur du 06/11 au soir (`CIVIL_15` « vigile » devient un garde de sécurité ; plan §4) :
  - le **vigile** : un garde de sécurité civil et armé (`CIVIL_15`, session pnj-civils). Posté dans le hall, il **défend la banque** : il tire sur un bandit qui sort une arme, braque, frappe ou tire, plus souvent qu'un civil (fréquence et précision : règles de la session pnj-civils, TM2). Il **donne l'alerte** par radio et **ne menotte jamais** (ce n'est pas un policier). Comme tout PNJ, il peut être braqué, frappé ou tué (violence ; tué : `CIVIL_TUE`) ;
  - le **policier IA posté** : il voit comme un policier IA (cône de 90°, 40 m, jauge de 1 à 3 s, `Data/Police.csv`) ; il plaque un recherché à portée et ne tire que sur un bandit « armé » (GD §5). Braquer, frapper ou tuer un guichetier ou un client sous ses yeux rend le bandit « armé », et il tire.
  **Réponse du créateur à QB8** (06/11, vers 23 h 45) : « la banque faut que ça soit comme le sauter banque 2 policier de bas niveau et des agents de sécurité, je vais envoyé la banque demain elle pourra être intégré à la maps ». La banque a donc **2 policiers IA postés de bas niveau** (armés d'un pistolet seulement, quel que soit le palier : règle demandée à T07c) **et au moins 4 vigiles dans le hall** (le créateur, 07/11 : « faut minimum 4 dans le hall car c'est ou il ya le plus de butin »). Les gardes ne sont postés que le jour. Le bandit peut les éviter, faire diversion, ou attendre la nuit.
- **Police** : le policier posté occupe l'une des 7 places du camp police ; le vigile **ne prend pas de place de police** (plan §4). **Aucun garde ne quitte son poste** (décision 7, choix B : « un garde posté ne quitte pas son poste », plan l.984 ; même règle pour le vigile, qui défend le lieu). Ils signalent (`VU_VIGILE`) ; le policier plaque ce qui passe à sa portée ; la poursuite est faite par les autres policiers.
- **PNJ** : le vigile (TM2).
- **Voit et entend** : près de l'entrée et des guichets, 2 policiers en uniforme et 4 vigiles en costume noir avec oreillette (`CIVIL_15`).
- **Si ça rate** :
  - pas assez de places de police libres (7 policiers humains, ou la poursuite passe d'abord, décision 7 B) → un seul policier posté, ou aucun ; les vigiles, eux, sont toujours là, car ils ne dépendent pas des places ; caméras, alarme et appel radio restent (TMF, décision 2) ;
  - le bandit frappe ou tire sur un garde → c'est une **violence** : le bandit devient « armé », la police IA tire (GD §5) ;
  - policier posté mis à terre : règle des policiers à terre (relevé par un collègue en 5 s, sinon réapparition au commissariat après 30 s, GD l.180) ; le poste reste vide jusqu'à ce que T07c y renvoie un policier, si une place est libre ;
  - vigile tué : son corps suit la règle commune des corps (session pnj-civils) ; il est remplacé à la fin de la recharge (B16).
- **Chiffres** : **2 policiers postés** (colonne `gardes` de la ligne de lieu = 2, au lieu de 1 dans TMF l.75 : choix du créateur) ; **4 vigiles au moins, dans le hall** (choix du créateur du 07/11 ; colonne de vigiles de la ligne de lieu) ; « bas niveau » = pistolet seulement (GD §5 : pistolet au palier 1), sans changer d'arme avec le palier ; postés seulement aux heures d'ouverture, 9 h - 17 h (la banque fermée libère la place de police pour la poursuite, décision 7 B).
- **Place** : repères `GARDE_1` et `GARDE_2` (policiers) et `GARDE_3` à `GARDE_6` (vigiles, dans le hall), face à l'entrée et aux guichets ; 1 couverture à 3 m au plus de chaque garde, soit 6 (B19).
- **Liens** :
  - policier posté : T07c (Ibrahim) **le poste lui-même, d'après les données** (colonne `gardes` et heures d'ouverture de la ligne de lieu, repère `GARDE_n` des intérieurs) ; la banque n'appelle pas `Police/` (règle du projet : seulement par Core) ; règle demandée pour T07c : « un garde n'est posté qu'aux heures d'ouverture de son lieu, s'il en a » ; la banque n'est pas un « grand coup » (TMF §4 : le yacht et 8 autres) : son garde ne compte pas dans « un seul grand coup gardé à la fois » (décision 7) ; ordre proposé pour les places libres, envoyé à Ibrahim pour T07c : la poursuite, puis le grand coup gardé (yacht à quai), puis la banque ;
  - vigiles : la session pnj-civils les poste d'après les données (colonne `vigiles` de `Lieux.csv`, juste après `gardes`, écrite par la fouille le 06/11 au soir, commit ead67134 : `BANQUE_1` = 4 depuis le choix du créateur du 07/11 (2 avant), vide = 0, agences vides ; repères `GARDE_3` à `GARDE_6` ; accord de pnj-civils le même soir : rôle « garde » de la classe du civil, 9 h - 17 h de `HotPointCiel`, alerte par la voie des alarmes E5) ;
  - policiers « de bas niveau » : règle demandée à T07c (Ibrahim, par le créateur) : un policier posté à la banque garde le pistolet, quel que soit le palier ; son alerte est un crime `Alarme` venu d'un autre module (B7 : il ouvre la visite, sans son) et un rapport `VU_VIGILE` ;
  - `VU_VIGILE` (0 s, 5 m, toutes les 2 s, TMF l.43) pour les deux.
- **Essais** : `HotPoint.TB1.Garde` (policier, avec T07c : posté à 9 h, retiré à 17 h ; aucune place libre → personne ; voit un bandit derrière les guichets → `VU_VIGILE` ; ne quitte pas son poste ; mis à terre → poste vide puis repourvu) ; `HotPoint.TB1.Vigile` (avec TM2 : 4 vigiles postés à 9 h, retirés à 17 h, même sans place de police libre ; bandit qui sort une arme → alerte et riposte ; ne menotte jamais ; ne quitte pas son poste ; tué → `CIVIL_TUE`, remplacé à la fin de la recharge).

### B9. Les caméras et le coffret électrique
- **Bandit** : 2 caméras ; il les évite, ou les coupe au **coffret électrique** de l'arrière (E 6 s) : sans caméras jusqu'à ce qu'elles reviennent (**15 min**, hypothèse de GD §4 du 07/11 pour tout dispositif neutralisé, au lieu des 120 s de TMF l.213) ou qu'un policier les remette. Couper le coffret est un délit (`SABOTAGE`, 10 points, TMF).
- **Police** : une caméra qui voit un bandit recherché ou en zone privée envoie `CAMERA_LIEU` (2 s, 10 m ; elle signale le véhicule ou le déplacement à pied selon les données complètes du système de piste). Le central voit « caméras coupées » 30 s après une coupure ; un policier peut aller les remettre au coffret (E 10 s).
- **PNJ** : —
- **Voit et entend** : diode rouge allumée ou éteinte ; « E — Couper le courant (6 s) » ; « E — Remettre le courant (10 s) » pour la police.
- **Si ça rate** : couper le coffret en étant vu → `VU_VIGILE` ou `TEMOIN`, comme tout délit vu.
- **Chiffres** : 2 caméras (TMF l.75 ; GTA en a 4 [1], Payday 2 en a 5 [62] pour des banques plus grandes) ; calcul toutes les 0,5 s, 40 m (TMF l.65) ; coffret : E 6 s (coffret du yacht, TMF l.213) ; coupé 15 min (hypothèse GD §4 du 07/11, qui remplace les 120 s de TMF) ; 30 s et E 10 s (relais radio, TMF l.293).
- **Place** : `CAMERA_HALL` (voit l'entrée et les guichets), `CAMERA_COFFRES` (voit la porte de la salle des coffres et l'intérieur) ; `COFFRET_ELECTRIQUE` sur la façade arrière, près de la porte de service. Nombre de caméras dans la colonne `cameras` de la ligne de lieu (T06a l.77), demandée à la fouille.
- **Liens** : T07c (Ibrahim) pose les caméras et leur « voir » d'après les données (colonne `cameras` de la ligne de lieu, repères `CAMERA_*` des intérieurs) ; le coffret est un élément de la carte vivante (brique SABOTER, TMF §1, session carte-vivante ; sa ligne dans `Data/VilleNeuve/Fonctions.csv`, demandée à la session carte) : c'est elle qui coupe les caméras du lieu et qui envoie, 30 s après, le rapport `COUPURE_CAMERAS` (Qui = central, Lieu = `BANQUE_1`, sans bandit ni cercle ; ligne S7 de la piste) → « [Central] Caméras coupées, *nom de la banque* » ; la banque n'y touche pas ; chaleur `SABOTAGE` : piste ; modèles `SM_DomeCam` (déjà là).
- **Essais** : `HotPoint.TB1.Cameras` (bandit en zone privée → `CAMERA_LIEU` ; coffret coupé → 15 min sans signalement de caméra (hypothèse GD §4), puis retour ; « caméras coupées » chez la police 30 s après ; remis par un policier).

### B10. La porte de service (si QB2 = A)
- **Bandit** : la nuit, crocheter (E 12 s) ou forcer (Maj + E 3 s, alarme sonore). Crocheter ne fait pas de bruit, mais l'**alarme silencieuse** de la banque prévient la police **20 s** après (zone 2 fois plus large), sauf si le boîtier de ligne a été coupé (B26 ; GD §4, 07/11). De jour, fermée de l'extérieur (on entre par la porte d'entrée).
- **Police** : la voit ouverte si elle a été forcée.
- **PNJ** : les guichetiers l'empruntent pour arriver et partir (B2).
- **Voit et entend** : « E — Crocheter (12 s) » / « Maj + E — Forcer (3 s, alarme) ».
- **Si ça rate** : vu pendant le crochetage → alarme (R17) ; relâcher → rien (R3).
- **Chiffres** : 12 s et 3 s (`Lieux_VilleNeuve.csv`, durées de la banque).
- **Place** : façade arrière (repère `PORTE_SERVICE`).
- **Liens** : porte de l'intérieur (état tenu par la session intérieurs, TM3i §2 point 4), fermée à clé la nuit, avec la même règle que les portes des commerces fermés (plan §4) ; chaleur `CAMBRIOLAGE_DISCRET` 5 ou `CAMBRIOLAGE` 15.
- **Essais** : `HotPoint.TB1.PorteService` (crocheter la nuit sans alarme ; forcer → alarme ; de jour, « fermée » de l'extérieur ; toujours ouvrable de l'intérieur).

### B11. Le bureau du directeur et le code du coffre (si QB2 = A)
- **Bandit** : la nuit, crocheter le tiroir du bureau (E 12 s) ou le forcer (Maj + E 3 s, alarme) : il **apprend le code** du coffre. Ce n'est pas un objet : le serveur retient quels bandits connaissent le code cette nuit. De jour, le tiroir est vide : les guichetiers connaissent le code et l'entrent sous la menace (QB6 = A, B25).
- **Police** : rien à saisir ; un bandit arrêté oublie le code (`OnArrestation`, Core).
- **PNJ** : —
- **Voit et entend** : « Code du coffre connu » (message de T09a) ; le tiroir reste ouvert.
- **Si ça rate** : le bandit qui connaît le code est arrêté ou quitte le jeu → il l'oublie ; un autre bandit doit retourner au tiroir (crocheter de nouveau, 12 s). Le code ne vaut que pour cette banque et cette nuit : il est oublié de tous à 9 h, ou dès que la porte est ouverte.
- **Chiffres** : 12 s / 3 s (durées de la banque) ; 1 code par nuit (Entry Point : code et carte du directeur [36] ; Payday 2 : cartes du directeur [64] ; Crime Boss : indice du directeur de nuit [81]).
- **Place** : repère `BUREAU_DIRECTEUR` (zone privée).
- **Liens** : objet de la banque (pas un objectif de T06a : rien ne passe par le sac) ; chaleur `CAMBRIOLAGE_DISCRET` ou `CAMBRIOLAGE`.
- **Essais** : `HotPoint.TB1.Code` (le tiroir donne le code la nuit, rien le jour ; arrêté → oublié ; code inutile le lendemain ; deux bandits peuvent le connaître).

### B12. La porte de la salle des coffres : la perceuse (QB1 : 160 s)
- **Bandit** : de jour comme de nuit, pose la perceuse sur la porte (Maj + E 3 s) ; elle tourne seule ; il est libre de faire autre chose (défendre, forcer les caisses). Si un policier l'a arrêtée, un bandit la relance (Maj + E 3 s) : l'avancée est gardée.
- **Police** : l'alarme sonore part à la pose ; un policier arrête la perceuse (E 2 s) ; il ne peut ni la prendre ni refermer la porte.
- **PNJ** : les clients fuient (alarme sonore).
- **Voit et entend** : bruit de perceuse et étincelles ; une barre de perçage au-dessus de la porte, vue de tous à moins de 20 m (R10) ; « E — Arrêter la perceuse (2 s) » pour la police.
- **Si ça rate** : tous les bandits arrêtés ou partis → la perceuse reste arrêtée là où elle est ; à la fin de la recharge (B16), la porte est refermée et l'avancée perdue.
- **Chiffres** : **160 s** (choix du créateur, 06/11 : « Perceuse ok mais on va fixer 160 secondes » ; proposé : 90 s ; entre Entry Point, 90-93 s [36], et la minuterie de Payday 2, 180 s [63] ; GTA : 30 s [3]). La police arrive en 40 à 65 s : les bandits tiennent environ 100 s face à elle, un vrai siège ; la valeur se règle ensuite dans `Banque.csv` d'après la note du créateur ; pose et relance 3 s (forçage de la banque) ; arrêt 2 s (forçage de GD §4).
- **Place** : `PORTE_COFFRES`, au bout d'un couloir coudé (la salle ne se voit pas de la rue, fiche TM3i L9).
- **Liens** : chaleur `CAMBRIOLAGE` 15 à la pose ; recherché ; la perceuse n'est pas un objet à porter (aucun équipement requis, pas de mini-jeu) ; `OnCrime` (Core).
- **Essais** : `HotPoint.TB1.Perceuse` (alarme à la pose ; porte ouverte après 160 s ; arrêtée à 40 s, relancée à 60 s : ouverte à 180 s ; un policier ne peut pas la poser ; un bandit à plus de 2 m ne peut pas la relancer).

### B13. La porte de la salle des coffres : la temporisation (si QB2 = A)
- **Bandit** : la nuit, s'il connaît le code (B11), il l'entre (E 3 s) : la porte s'ouvre seule après 90 s. Pas d'alarme pendant la temporisation. Il doit tenir 90 s sans être vu (caméras coupées ou évitées, aucun policier). **Le risque de nuit** (réponse du créateur à QB2) : la porte du coffre a son propre contact d'alarme, sur pile ; **60 s après son ouverture de nuit, l'alarme silencieuse part, quoi qu'il arrive** (couper le courant au coffret n'y change rien). Le silence donne donc une avance, pas une fuite tranquille.
- **Police** : rien ne la prévient tant que personne ne voit, jusqu'à 60 s après l'ouverture. Un policier ou une caméra qui voit un bandit dans la banque fermée → signalement, et l'alarme part (B6).
- **PNJ** : —
- **Voit et entend** : un compte à rebours sur le boîtier (réel : on affiche le retard à l'ouverture [51]) et un bip régulier (son de la session sons).
- **Si ça rate** : alarme pendant la temporisation → elle continue (la porte s'ouvrira), mais la police arrive. Alarme déjà partie avant les 60 s (caméra, perceuse) → pas de seconde alarme (une par visite, R6).
- **Chiffres** : 90 s (réel : 30 min [42], en général moins d'une heure [43], raccourci pour une journée de jeu de 2 h réelles ; Payday 2, Big Bank : 180 s [63] ; plus court que la perceuse, 160 s : le silence ne doit pas être plus long à la porte que la force) ; entrer le code : E 3 s, la durée de forçage de la banque (`Lieux_VilleNeuve.csv`). **Alarme 60 s après l'ouverture de nuit** : Entry Point laisse 25 à 45 s avant que l'alarme ne parte [36] ; chez nous la police vient de plus loin (40 à 65 s, QB1), d'où 60 s ; en vrai, la serrure du coffre peut envoyer une alarme silencieuse à la centrale [43]. À 12 s le coffre, 3 bandits vident les 6 coffres en 24 s, avant l'alarme ; un bandit seul en met 72 : l'alarme part pendant qu'il vide.
- **Place** : boîtier à code près de `PORTE_COFFRES` (objet « Keypad », note ressources).
- **Liens** : chaleur `CAMBRIOLAGE_DISCRET` 5 ; le code est oublié de tous à l'ouverture ; l'alarme des 60 s est un crime `Alarme` (lieu `BANQUE_1`, `Auteur` = le bandit qui a entré le code) diffusé par la banque sur `OnCrime` (Core) : la fouille l'accepte comme les autres alarmes venues d'un autre module (B7), sans rien de nouveau.
- **Essais** : `HotPoint.TB1.Temporisation` (code → 90 s → ouverte, aucune alarme pendant ; alarme silencieuse 60 s après l'ouverture, une seule ; coffret coupé : alarme quand même ; alarme déjà partie : pas de seconde ; sans code : « Il faut le code » ; vu pendant → alarme, la porte s'ouvre quand même ; de jour : refus).

### B14. Les coffres individuels
- **Bandit** : la porte ouverte, crocheter un coffre (E 12 s, sans alarme) ou le forcer (Maj + E 3 s, alarme si elle n'est pas déjà partie). Un seul joueur à la fois par coffre ; plusieurs bandits vident plusieurs coffres en même temps (R9).
- **Police** : peut entrer dans la salle des coffres et y plaquer les bandits (cul-de-sac voulu, fiche TM3i L10).
- **PNJ** : —
- **Voit et entend** : mur de coffres ; un coffre vidé reste ouvert ; barre de fouille vue de tous à moins de 20 m (R10).
- **Si ça rate** : relâcher avant la fin → rien (R3).
- **Chiffres** : 6 coffres (`Lieux_VilleNeuve.csv` ; FiveM : 8 casiers [17]) ; 12 s et 3 s ; **de jour, 280 à 490 pièces** chacun (calcul en B5) ; **la nuit, 400 à 700** chacun : l'argent des caisses dort au coffre (réel [41]) et le créateur veut un butin de nuit un peu plus gros (QB2, 06/11) : 6 × 400 = 2 400 et 6 × 700 = 4 200, soit **+20 %** sur le jour (2 000 à 3 500) ; c'est une exception voulue à la somme de TMF l.75 (R5), seulement la nuit ; version 1 : 6 % de chance d'un **badge** de la banque internationale par coffre (**QB5 = B, validée par le créateur le 06/11** ; chaîne de qb [17]).
- **Place** : repères `COFFRE_INDIVIDUEL_1..6`, dans la salle.
- **Liens** : objectifs de T06a de type `COFFRE`, `disponible_si=TOUJOURS`, derrière la porte (la porte fermée les rend inaccessibles : aucun appel entre modules) ; colonne `objectifs` de `BANQUE_1` : `CAISSE;CAISSE;COFFRE;COFFRE;COFFRE;COFFRE;COFFRE;COFFRE` (demandée à la fouille et à la session carte) ; lignes de `Butin.csv` `BANQUE_COFFRE_PIECES` (PIECES, objet `PIECES_TRACEES`, 280-490, 100 %, banque ouverte), `BANQUE_COFFRE_PIECES_NUIT` (même chose, 400-700, banque fermée) et, en V1, `BANQUE_COFFRE_BADGE` (OBJET, `BADGE`, 1, 6 %), écrites par la fouille le 06/11 au soir (commit 42690b5) : nouvelle colonne `quand` de `Butin.csv` (vide = toujours, `OUVERT`, `FERME`), lue au **début de la visite** (première alarme ou première fouille finie) : une visite commencée à 8 h 55 garde le butin de nuit, même si les coffres sont vidés après 9 h ; le badge a `quand` vide (jour comme nuit). `OUVERT` (`disponible_si`) veut dire désormais « dans les heures d'ouverture, et pas pendant une visite commencée banque fermée » : la 2e caisse reste prenable après la première alarme d'un braquage de jour.
- **Essais** : `HotPoint.TB1.Coffres` (6 coffres ; vides après ; un seul joueur par coffre ; 2 bandits sur 2 coffres à la fois ; total de la banque entre 2 000 et 3 500 de jour, entre 2 400 et 4 200 la nuit ; visite commencée à 8 h 55 : butin de nuit jusqu'au bout).

### B15. Le butin et sa balise (Q3 piste)
- **Bandit** : les liasses du coffre arrivent dans son sac (liasses vertes, T06s) : ce sont des **objets balisés** (`PIECES_TRACEES`, colonne `traceur` de `Data/Sac.csv`). La balise envoie un point chaud de 30 m toutes les 30 s hors planque. **Règle du créateur du 07/11** (GD §4, « Ce qu'on porte » ; elle remplace la Q1 d'argent-sac du 06/11 au soir, qui plafonnait le sac à 1 000) : l'argent, ce sont des **billets** (« pièces » dans nos fichiers veut dire « argent ») ; il **n'a pas de plafond** et ne prend pas d'emplacement du sac (6 emplacements, pour les objets) ; mais **plus un bandit porte de billets, plus sa chaleur monte** (plancher de chaleur, hypothèse) : avec 2 000 à 4 200 de la banque, un bandit seul devient une cible ; partager entre plusieurs bandits ou déposer vite reste la bonne idée. **Dépôt direct au QG** (GD §16, 07/11) : impossible tant que la balise fait de lui un bandit traqué. Le butin reste **chaud** jusqu'au blanchiment (GD §16).
- **Police** : reçoit `TRACEUR_SAC` ; saisit le sac à l'arrestation (la balise s'éteint).
- **PNJ** : —
- **Voit et entend** : le porteur voit l'icône « balise » (T09a) ; tout le monde voit la taille du sac.
- **Si ça rate** : sac lâché → la balise continue depuis le sol (« balise immobile », piste) ; sac rangé dans un coffre de voiture → la balise suit la voiture.
- **Chiffres** : 2 000 à 3 500 de jour (TMF l.75), 2 400 à 4 200 la nuit (B14) ; 30 m / 30 s (GD §5) ; comment on l'enlève : Q3 de la piste (non reposée ici). Le butin de nuit donne aussi plus de chaleur (3 points par 100 pièces fouillées) : c'est une part du risque de nuit.
- **Place** : —
- **Liens** : `OnButinPorte` (recherché, oubli × 0,5) ; chaleur `BUTIN_PAR_100_PIECES` 3 (2 750 pièces **fouillées** par un seul bandit : 15 + 82 = 97, palier 4 ; partagées entre trois bandits : environ 42 chacun, palier 2) ; balise : `OnBalise(IdObjet, Porteur, PositionFixe, Etat, bActive)`, diffusé par argent-sac (demandé à Ibrahim par la piste), émission par la piste ; mise à l'abri : la balise se tait, les liasses deviennent des pièces (T08a, T06s) ; arrestation : saisie (T08a) ; sauvegarde : rien de ce qui est porté (T06s). La banque ne fait que donner ces objets : elle ne marque rien.
- **Essais** : `HotPoint.TB1.Balise` (butin du coffre balisé, celui des caisses non ; `OnBalise` au porteur ; sac lâché : balise au sol ; saisie : éteinte).

### B16. La recharge et la plaque « FERMÉ »
- **Bandit** : après un braquage, la banque affiche « FERMÉ — réouverture dans N min » ; tout est vide.
- **Police** : voit la plaque.
- **PNJ** : guichetiers et clients absents pendant la recharge ; ils reviennent ensuite (si c'est l'heure) ; un guichetier tué est remplacé à la fin de la recharge ; son corps suit la règle commune des corps (180 s, puis retiré hors de la vue des joueurs ; `duree_corps_s`, session pnj-civils).
- **Voit et entend** : plaque avec le temps restant (R8) ; la porte du coffre se referme à la fin.
- **Si ça rate** :
  - la recharge **ne s'arrête jamais** (R8 : un chrono qui s'arrête fait camper) ;
  - un joueur est encore dans la salle des coffres à la fin → la porte attend que la salle soit vide pour se refermer (jamais sur un joueur, fiche TM3i L10) ; les coffres, eux, se remplissent à l'heure : rester 15 min dans un cul-de-sac pendant que la police arrive est le risque maximal, accepté ; un nouveau forçage y est une nouvelle visite (nouvelle alarme, R6).
- **Chiffres** : 15 min (`Lieux_VilleNeuve.csv` 900 s, exception écrite au plan §5.9 ; Jailbreak environ 5 min [29], FiveM 30 min [17]). Elle part du **premier** de ces moments : première alarme ou première fouille finie d'un objectif de la banque (R8 ; crimes `Alarme`, au début d'un forçage, et `ButinPorte`, à la fin, de `OnCrime`, Core ; accord de la fouille du 06/11), perceuse posée, code entré. Ainsi la porte et les coffres repartent ensemble.
- **Place** : —
- **Liens** : objectifs (recharge de T06a, même départ) ; sauvegarde (V1, TR1 : fin de recharge en temps universel) ; heure : une recharge finie la nuit rend la banque « fermée », pas « ouverte ».
- **Essais** : `HotPoint.TB1.Recharge` (départ à la première fouille ou à la perceuse ; 15 min, coffres pleins, porte refermée, jamais sur un joueur ; jamais arrêtée par un joueur qui attend ; finie la nuit → `FERMEE`).

### B17. L'appel radio et le nom affiché
- **Bandit** : voit son propre point chaud (GD §5).
- **Police** : reçoit en texte « [Alarme] *nom de la banque*, il y a N s », puis les signalements (caméra, garde, témoins, balise). **Aucune annonce publique** : seuls les policiers apprennent le braquage, et seulement par un signalement (GD §5 ; avis contre la banque annoncée à tous [37][75]).
- **PNJ** : —
- **Voit et entend** : appel radio textuel et vocal dans le jeu complet.
- **Si ça rate** : nom manquant → la piste écrit le type et le quartier (« Banque, centre-ville »).
- **Chiffres** : délais et précisions de la piste (GD §5).
- **Place** : colonne `nom_affiche` de la ligne de lieu (T06a l.77 ; `Lieux_VilleNeuve.csv`, demandée à la session carte). **Nom choisi par le créateur le 07/11 : « BANK »** (mot pour mot : « mais juste BANK comme nom » ; il remplace « Banque Méridienne », proposé le même jour). Enseigne : le logo rond du pack (`SM_Bank_Logo`) garde seulement « BANK » (« CENTRAL », « OF WESTYORK » et l'œil sont retirés de sa texture) ; lettres de façade : la lettre **K** manque au jeu de `facades.py` (demandée à la session carte, comme le Q) ; `nom_affiche` = « Bank » (appel radio : « [Alarme] Bank, il y a N s ») ; agences : « Bank, agence des Commerces » et « Bank, agence de la Cité ».
- **Liens** : piste (T04b), interface (T09a, Ibrahim).
- **Essais** : `HotPoint.TB1.AppelRadio` (avec T04b : alarme de la banque → appel radio au nom de la banque, chez la police seulement).

### B18. Les sons de la banque
- **Bandit et police** : sonnerie d'alarme (100 m, 3 min), perceuse, porte de chambre forte qui s'ouvre, bip de la temporisation, tiroir-caisse, coffre individuel qui s'ouvre, grille.
- **PNJ** : cris de fuite des clients.
- **Voit et entend** : sons joués chez chaque client quand l'état change, rien de répliqué en plus.
- **Si ça rate** : son manquant → l'état reste visible (barre, porte, lampe).
- **Chiffres** : alarme 100 m, 3 min (R7).
- **Place** : —
- **Sons du pack `Interact_Sound_Effects`** (fourni par le créateur, copié dans `Content/` le 08/11 ; catalogue `Saved/Claude/Ressources/Packs_0811/Interact_Sound_Effects.md`, d'après les noms ; on prend les **Cue**, pas les WAV ; à écouter avant de choisir) :
  - porte d'entrée, porte privée, porte de service : une seule porte du pack pour toute la banque, `Door_N_Open/Close` ; forcer la porte de service : `Door_N_Force` (une lourde : `Door_7` à `Door_9`) ;
  - porte de la salle des coffres qui s'ouvre au bout de la perceuse ou de la temporisation : `Door_9_Force_*` (la plus lourde, à confirmer à l'écoute), avec un coup métallique `IT_Anvil_Hit_*` ;
  - boîtier à code et bips du compte à rebours de 90 s : `Phone_Button_1..24_Cue` (touches), `Phone_Beep_1_Cue` ou `Computer_Button_Cue` (bip toutes les secondes) ;
  - tiroir du bureau crocheté, coffres individuels : `Key_Interact_*` (crochetage), `Cabinet_Door_Open/Close_*` (petite porte) ;
  - liasses prises : `Paper_Moving_*`, `CATI_Interact_*` ; caisse forcée : `Cabinet_Door_Open_*` ;
  - perceuse : rien de sûr dans le pack (`IT_Pneumatic_Wrench_*` ou `IT_Saw_*` à essayer) : la demande au créateur est gardée (DEMANDES-ASSETS) ;
  - sonnerie d'alarme : le son demandé par la session distributeurs ; grille de nuit : `Door_N_Squeak` ou un son de rideau métallique, à choisir avec la session sons.
- **Liens** : session sons (TS3) : sons libres, calculés ou du pack du créateur.
- **Essais** : `HotPoint.TB1.Sons` (chaque changement d'état joue son son chez l'invité, une seule fois).

### B19. L'intérieur, les modèles 3D et la place sur la carte (décision 8)
- **Bandit** : entre par la porte d'entrée (jour) ou de service (nuit) ; hall → guichets → couloir coudé → salle des coffres. Depuis QB9 = A (07/11), c'est la **banque entière du pack** : un grand hall à galerie sous une verrière, les deux guichets à barreaux, des bureaux à l'étage, et la salle des coffres **au sous-sol, à −4,5 m** (relevé de la session intérieurs : 2 004 objets, `Saved/Claude/TM3i/unreal/bankbuild_objets.csv`) : de la zone privée, on descend par l'escalier et le couloir des coffres (lasers en V1) jusqu'à la porte ronde ; les distributeurs sont sur la façade d'entrée ; les repères de la banque sont posés dans ce plan par la session intérieurs.
- **Police** : voit le hall depuis la rue (vitrine), pas la salle des coffres.
- **PNJ** : guichetiers, clients et policiers IA marchent dans le hall et les couloirs.
- **Voit et entend** : style choisi par toi sur les croquis de la session intérieurs (vague 3 ; recommandation de sa Q1 : version chic du style A).
- **Si ça rate** : un policier IA part vers la salle des coffres fermée → aucune cible ne peut s'y trouver tant que la porte est fermée (personne n'y entre), donc aucune IA n'y va ; la porte fermée bloque le passage par sa collision. Les portes de jeu ne coupent pas la navigation (TM3i §2 point 6) : rien d'autre n'est demandé à la navigation.
- **Chiffres** : emprise **environ 45 × 42 m, 24 m de haut** (la banque entière du pack, mesurée le 07/11 : 44,3 × 40,6 × 24 m ; QB9 = A) au lieu des 20 × 15 m de `Lieux_VilleNeuve.csv` ; nouvelle place : l'îlot n° 32, (−592,6 ; −99,0), lacet 90, emprise 45 × 42 m (B1 ; session carte, commit 0346dc3) ; aucune rue ne change ; planque 5 à 475 m. **Condition des images par seconde tenue** (mesure de la session intérieurs, 07/11, en jeu à `BANQUE_1`, écran 3440 × 1440, commit c9ec0fa, `Saved/Claude/TM3i/unreal/fps_banque*.txt`) : ville seule 127 en moyenne et 105 au pire 1 % ; la banque telle que livrée 12 et 9 dedans, à cause de ses 63 lumières à ombres (dont un 2e soleil) ; **sans les lumières du pack : 123 et 107 dedans, 116 et 106 dehors**. La banque est donc éclairée par nos lumières, sans ombre (règle C11 des intérieurs) : aucune lumière du pack n'est reprise. Le vérificateur des intérieurs accepte l'intérieur sur le lieu agrandi.
- **Place** : `BANQUE_1`. **La planque 5 est à 159 m** : QB3 = A (créateur, 06/11 : « la planque toujours déplacée ») : **déplacée par la session carte le 06/11** (commit f473c23) en (−149,3 ; −269,0), quartier CENTRE : 332 m de la banque, 685 m du yacht à quai, 251 m du gros coup le plus proche ; `plan.py --lieux` sans erreur ; la carte d'Unreal suivra à sa prochaine construction ; la fiche du yacht (TMF l.200) est déjà à jour.
- **Ce que la banque demande à la session intérieurs** (repères de `Data/Interieurs/Reperes_Interieurs.csv`, envoyés le 06/11) : `PORTE_AVANT` (double porte vitrée, **sans sas qui bloque** : en première personne, il enfermerait joueurs et policiers ; un sas seulement décoratif), `GRILLE_AVANT`, `PORTE_SERVICE`, `COFFRET_ELECTRIQUE` (dehors, à l'arrière), `GUICHET_1/2`, `CAISSE_GUICHET_1/2`, `PLACE_GUICHETIER_1/2`, `BOUTON_ALARME_1/2`, `PLACE_CLIENT_1..3`, `GARDE_1`, `CAMERA_HALL`, `CAMERA_COFFRES`, `PORTE_PRIVEE`, `BUREAU_DIRECTEUR`, `PORTE_COFFRES` et son boîtier à code, `COFFRE_INDIVIDUEL_1..6`, volumes `ZONE_HALL`, `ZONE_PRIVEE`, `ZONE_COFFRES`, `VOLUME_DEDANS`. **Repris tels quels par la session intérieurs le 06/11** (`TASKS/TM3i-interieurs.md` §3, L9 à L12 : banque, agences en V1, banque internationale) ; les trois zones vont dans `Data/Interieurs/Volumes_Interieurs.csv` (colonne `boite` = le nom de la zone, `dedans` = 1).
- **Où poser les repères dans le plan de `BankBuild`** (banque entière, QB9 = A ; règle de pose donnée à la session intérieurs le 07/11, qui calcule les positions au tour d'Unreal où elle assemble L9 ; les repères suivent les pièces du pack, pas des chiffres recopiés) :

| Repère | Règle de pose dans le plan de `BankBuild` |
| --- | --- |
| `PORTE_AVANT`, `GRILLE_AVANT` | la grande porte de la façade (`SM_Wall_Doors_Big` ou `SM_Wall_Lobby_Doors`, au pied des escaliers `SM_Ext_Stairs`) ; la grille (`SM_FenceDoor`) juste devant, côté rue |
| `GUICHET_1`, `GUICHET_2` | côté hall, devant les guichets à barreaux numérotés « 1 » et « 2 » du mur des guichets (`SM_Lobby_Wall1`, `SM_LobbyWall2`, `SM_Lobby_Railing`), à 0,6 m du comptoir |
| `PLACE_GUICHETIER_1/2`, `CAISSE_GUICHET_1/2`, `BOUTON_ALARME_1/2` | derrière chaque guichet, à 0,6 m du comptoir, face au hall ; la caisse sur le comptoir côté employé ; le bouton (`SM_ButtonEmergency`) sous le comptoir, côté employé |
| `PLACE_CLIENT_1..3` | dans la file des cordons (`SM_Rope_Border`, `SM_Rope_Border_Post`) face aux guichets : 1 devant chaque guichet, 1 qui attend |
| `GARDE_1`, `GARDE_2` (policiers) | dans le hall, de part et d'autre de la porte d'entrée, à 3 à 5 m d'elle, face au hall |
| `GARDE_3` à `GARDE_6` (vigiles) | dans le hall : 2 près des guichets (aux deux bouts du mur des guichets, face à la file), 2 au fond du hall, face à l'entrée (au pied des escaliers de la galerie, s'il y en a) ; tous voient l'entrée ou les guichets |
| `PORTE_PRIVEE` | la porte par laquelle on passe derrière les guichets (`BP_Doors_Small` ou `SM_Doors`, dans le mur des guichets ou à côté) |
| `BUREAU_DIRECTEUR` | le bureau au panneau `T_Director_D` (ou `T_Manager_D`), avec son classeur `SM_File_Cabinet` (le tiroir à crocheter) |
| `PORTE_COFFRES` | la porte de la salle des coffres du plan, au bout du couloir qui part de la zone privée (l'emplacement de `SM_Safe_Frame`), remplacée par `SM_VaultDoor` dans `SM_WallDoorVault` ; le boîtier à code à 1 m à droite, à 1,4 m du sol |
| `COFFRE_INDIVIDUEL_1..6` | 6 cases du mur de coffres `SM_Vault_Box` le plus proche de la porte, à hauteur de main (1,0 à 1,6 m), à au moins 1 m l'une de l'autre (2 bandits côte à côte) |
| `PORTE_SERVICE`, `COFFRET_ELECTRIQUE` | la porte de la façade arrière la plus proche de la zone privée ; le coffret dehors, à 3 m de cette porte (et le boîtier de ligne (B26) dehors aussi, à l'autre bout de la façade arrière : on ne coupe pas les deux d'un seul endroit) |
| `CAMERA_HALL`, `CAMERA_COFFRES` | la première en hauteur dans le hall, qui voit l'entrée et les guichets ; la seconde dans la salle des coffres, qui voit la porte et le mur de coffres |
| `ZONE_HALL`, `ZONE_PRIVEE`, `ZONE_COFFRES`, `VOLUME_DEDANS` | le hall public jusqu'au comptoir des guichets ; tout ce qui est derrière les guichets, les bureaux, l'étage et le couloir ; la salle des coffres ; tout le bâtiment |
| `COUVERTURE_1..11` | 6 de garde (à 3 m au plus de chaque garde), 4 dans le hall (piliers, comptoirs), 1 à l'angle du couloir des coffres |
- **Modèles 3D** (étape 5) : intégrer directement les **deux packs de banque fournis par le créateur le 07/11** dans le contenu final de la carte et les intérieurs : **`Content/ModularBank`** (1,8 Go, 410 fichiers, une carte de démonstration `Level/BankBuild`) et **`Content/BankHeistBundlePack`** (48 Mo). Les ressources fournies peuvent être examinées, inventoriées et documentées selon `AGENTS.md` §7. Les maillages, matériaux, Blueprints et autres éléments utiles peuvent être intégrés après examen ; les systèmes de jeu et l'autorité serveur sont définis par le projet.

| Élément | Objets du pack | Ce qui reste à faire |
| --- | --- | --- |
| B1 bâtiment, enseigne | `ModularBank` : `SM_Ext_Wall1/2`, `SM_Ext_Window`, `SM_Ext_Column/2`, `SM_Ext_FrontPiece1-3`, `SM_Ext_Roof/2`, `SM_Ext_Roof_Side1/2`, `SM_Ext_Stairs`, `SM_Ext_StairSide`, `SM_Ext_Stairs_Pillar`, `SM_RoofWindow` ; `SM_Bank_Logo`, `SM_Sign` | enseigne : **« BANK »** (choix du créateur, 07/11 ; B17) : le logo du pack, photographié le 07/11, dit « CENTRAL BANK OF WESTYORK » avec un œil dans un triangle : on n'en garde que « BANK » ; **taille mesurée : 44,3 × 40,6 m, 24 m de haut** (carte `BankBuild`, 1 838 objets), contre l'emprise prévue de 20 × 15 m : **QB9 = A (« Entière », 07/11)** : la banque entière ; la session carte agrandit le terrain de `BANQUE_1` (environ 45 × 42 m) |
| B2 grille de nuit | `BankHeistBundlePack` : `SM_FenceDoor`, `SM_FenceDoorFramme`, `SM_FenceWall` | grille baissée devant la porte d'entrée, la nuit |
| B3, B5 guichets et caisses | **mur des guichets à barreaux, numérotés « 1 » et « 2 »** (photo du 07/11 : `SM_Lobby_Wall1`, `SM_LobbyWall2`, `SM_Lobby_Railing`), avec écran, clavier et fauteuil derrière (`SM_Monitor`, `SM_KeyBoard`, `SM_Calculator`, `SM_Office_Chair`, `SM_Screen1-4`) ; liasses `SM_Money_Pack1/2`. `SM_Large_Table1/2` sont des tables de réunion (bureau), pas des guichets | bouton : `SM_ButtonEmergency` (QAPoliceStation), sous chaque guichet ; les barreaux du pack remplacent la vitre |
| B4 clients, file | `SM_Rope_Border`, `SM_Rope_Border2`, `SM_Rope_Border_Post`, `SM_Seats`, `SM_Sofa`, `SM_Coffee_Table`, `SM_Plant1/2` | — |
| B6 zones, portes | `SM_Wall_Lobby_Doors`, `SM_Wall_Doors1/2`, `SM_Wall_Doors_Big`, `SM_Doors`, `BP_Doors`, `BP_Doors_Small`, `SM_Door_Frame_Big/Small` ; panneaux `T_Director_D`, `T_Manager_D`, `T_Vault_D`, `T_Queue_D`, `T_wc1/2_D` | panneaux en anglais : refaits en français (« Direction », « Coffres », « Accueil », « Toilettes ») |
| B7 alarme | `BankHeistBundlePack` : maillage de `BP_Alarm` ; lampes `SM_Lamp_Wall` | lampe rouge qui clignote : notre matière |
| B9 caméras | maillage de `BP_SecurityCamera` (BankHeistBundlePack) ; `SM_CCTV` (QAPoliceStation) | coffret électrique : brique SABOTER de la carte vivante |
| B10 porte de service | `BP_Doors_Small`, `SM_Doors` ; `BP_DoorSteel` (QAPoliceStation) | — |
| B11 bureau du directeur | `SM_Table`, `SM_Office_Chair`, `SM_File_Cabinet` et `SM_File_Cabinet_Drawer` (le tiroir à crocheter), `BP_File_Cabinet`, `SM_phone`, `SM_notebook`, `SM_paper_stack`, `SM_pen`, `SM_keys` | — |
| B12 perceuse | **aucune** dans les packs | toujours demandée au créateur (DEMANDES-ASSETS, partie banque) ; sinon « Drill Press » (BlendSwap n° 29132, CC0) ou TRELLIS.2 |
| B13 porte de la salle des coffres | `ModularBank` : `SM_Safe_Doors` + `SM_Safe_Frame` ; ou `BankHeistBundlePack` : `SM_VaultDoor` + `SM_WallDoorVault` | photographiées le 07/11 : `SM_VaultDoor` (ronde, à roue, 3,1 × 2,5 m, 6 000 triangles, très lisible) ; `SM_Safe_Doors` (3,4 × 3,1 m, 18 400 triangles, plus son cadre de 6 m, 6 800), dans le style sombre de la banque ; **choisie avec la session intérieurs le 07/11 : `SM_VaultDoor` dans `SM_WallDoorVault`** (lisible de loin, 6 000 triangles contre environ 25 000, tient sous le plafond de 3,90 m de L10 ; recolorée en métal sombre et laiton) ; boîtier à code : « Keypad Door Lock » (bibliothèque Fab) ou `SM_Switch` |
| B14 coffres individuels | `SM_Vault_Box` : **un mur de 3 × 3 m d'environ 30 petits coffres numérotés**, d'une seule pièce (photo du 07/11) ; `SM_VaultTable` | les 6 coffres de jeu : 6 cases du mur, chacune avec une petite porte séparée qui s'ouvre (à poser devant la case, ou par TRELLIS.2 / Blender) |
| B15 butin | liasses `SM_Money`, `SM_Money_Pack1/2` (ModularBank), `SM_Money` (BankHeistBundlePack) | photo du 07/11 : les liasses de `ModularBank` sont des paquets beiges sur un chariot, sans vrai billet reconnaissable de loin ; celles de `BankHeistBundlePack` sont des blocs verts unis (simples) : on prend celles de `ModularBank` ; vue de près à faire au prochain tour |
| B19 intérieur | murs, sols, plafonds, colonnes, escaliers (`SM_Wall*`, `SM_Floor1/2`, `SM_Ceiling`, `SM_WoodCeiling1/2`, `SM_Column*`, `SM_Arc`, `SM_Stairs1-3`), lampes, rideaux, stores, toilettes (`SM_Toilet*`, `SM_WC_Booth*`), petits objets de bureau | la carte de démonstration `BankBuild` sert de modèle d'assemblage pour la session intérieurs (L9), sans être copiée |
| B20 distributeurs | `SM_Atm` (et le pack `ATM_Cashmachines`) | session distributeurs |

  - **Demandes d'assets au créateur** (07/11 au soir, règle « 2 bis » de `TASKS/SESSIONS-SYSTEME.md` ; fichier `Bureau\POINT CHAUD - Demandes d'assets\DEMANDES-ASSETS.txt`, partie banque, 3 propositions par objet) : la **perceuse** (B12) ; le **boîtier de ligne et le coffret électrique** (B26 ; « Electrical box » d'Aartee sur Fab, gratuit, ou fait par nous dans Blender) ; les **sons** (B18) : depuis le pack `Interact_Sound_Effects` du 08/11, seule la **perceuse** reste demandée (portes, porte du coffre, bips et clavier sont dans le pack) ; l'alarme reprend le son demandé par la session distributeurs. Tout le reste est déjà dans les packs ; les rayons laser et les 6 petites portes de coffre sont faits par nous ; le modèle des vigiles est fait par la session pnj-civils.
  - **Pas dans la banque** (règle de la carte vivante : tout objet posé est volable ou utile) : les lingots (`SM_Gold_Bar`, `SM_Gold_Box1/2`, `SM_Gold_Box_Top`, `BP_Gold_Box`, `SM_Gold_Cart`), réservés au yacht et à la banque internationale (V1), et proposés à la session argent-sac pour ses lingots ; les tableaux `SM_Painting1-5`, proposés pour la villa du collectionneur ; le gaz (`BP_Gas`, `NS_Gas`), inutile : le « brouillard de sécurité » est écarté (B26).
  - **Vérifié au tour d'Unreal du 07/11** (lecture seule, 444 s, rien enregistré ; 37 photos et mesures dans `Saved/Claude/Banque/photos/`, outil `Saved/Claude/Banque/outils/`) : aucun objet du pack n'a Nanite (packs anciens) : la session intérieurs regroupe les pièces pour tenir les images par seconde (au moins 90, et 75 au pire 1 %) ; le texte « Preview » sur les photos vient de la lumière non précalculée de la carte de démonstration, pas du pack ; les panneaux sont en anglais ; le logo est à remplacer ; la mise à jour des fichiers par Unreal 5.8 se fera à l'enregistrement, par la session qui les assemble.
  - **Cuisson** : quand le code de la banque utilisera ces objets, `/Game/ModularBank` et `/Game/BankHeistBundlePack` devront entrer dans la version jouable (`Config/DefaultGame.ini`, à demander à la session d'origine).
- **La banque fournie par le créateur** : arrivée le 07/11 (`Content/ModularBank` et `Content/BankHeistBundlePack`) ; ressources examinées et intégrées dans la carte et les intérieurs selon les règles actuelles d'`AGENTS.md` §7. Elle remplace ou complète la coque de `BANQUE_1` (session carte) et l'intérieur L9 (session intérieurs) ; les repères de la banque y sont posés tels quels ; ses objets peuvent combler les manquants ci-dessous.
- **Couvertures et chemins de fuite** (session intérieurs, D13, après la règle « comme un vrai criminel ») : repères `COUVERTURE_1..n` d'au moins 1,05 m qui arrêtent les balles. Demandé par la banque le 06/11 : 1 couverture par garde à 3 m au plus de son poste (banque 6 après QB8 (2 policiers et 4 vigiles), banque internationale 2, agence 0) ; au moins 4 dans le hall de la banque (les 2 guichets et 2 piliers ou meubles) et 1 à l'angle du couloir coudé ; rien de plus dans la salle des coffres (cul-de-sac voulu) ; au moins 2 dans le hall d'une agence (hypothèses réglées à l'essai). Pas d'`ARME_GUICHETIER` : le guichetier ne riposte jamais (B3). Chemins : guichetiers vers `PORTE_SERVICE` (arriver, partir), clients vers `PORTE_AVANT`.
- **Liens** : TM3i-3 (interieurs) ; navigation de la ville (TM3f, carte-tm3) ; croquis montrés avec la vague 3.
- **Essais** : `HotPoint.TB1.Navigation` (un policier IA entre, va aux guichets, ressort ; poursuit un bandit dans la salle des coffres ouverte et en ressort).

### B20. Les distributeurs en façade
- **Bandit, police, PNJ** : règles des distributeurs (session distributeurs : forcer, carte volée ; fiche `TASKS/T06d-distributeurs.md`, D2).
- **Voit et entend** : 3 distributeurs sur la façade de la banque, 2 au pied de la tour de la banque internationale.
- **Si ça rate** : forcer un distributeur ne met pas la banque en « braquée », et braquer la banque ne met pas les distributeurs hors service : ce sont des lieux séparés.
- **Chiffres** (session distributeurs) : une grappe à part, avec sa recharge de 10 min, son alarme et sa caméra ; 60 à 190 pièces par distributeur ; la réserve des 20 distributeurs de la ville reste sous celle de la banque.
- **Place** : façade avant de `BANQUE_1` (positions dans `Data/VilleNeuve/Distributeurs_VilleNeuve.csv`, session carte).
- **Liens** : session distributeurs (T06d) ; agences (B22) : elles en portent aussi (QB4 = oui ; nombre fixé par la session distributeurs).
- **Essais** : chez la session distributeurs ; ici `HotPoint.TB1.Pose` vérifie seulement que leurs places ne gênent pas la porte d'entrée.

### B21. Arriver, partir, se déconnecter pendant un braquage
- **Joueur qui arrive** en cours de braquage : voit l'état exact (porte, perceuse et sa barre, coffres vides, alarme, plaque).
- **Bandit qui quitte le jeu** : il lâche tout ce qu'il porte, là où il est (décision n° 8 d'argent-sac, recommandée A, T06s L3) ; il oublie le code (B11) ; la perceuse posée continue.
- **Police** : même rattrapage ; peut saisir le sac lâché.
- **Si ça rate** : un joueur qui arrive voit une porte fermée alors qu'elle est ouverte → tout l'état est répliqué, rien n'est un événement passager.
- **Chiffres** : connexion coupée : 60 s avant d'appliquer la règle (T06s L3).
- **Liens** : réseau (Ibrahim), arrestation, argent-sac.
- **Essais** : `HotPoint.TB1.Rattrapage` (un invité qui arrive pendant le perçage voit la barre au bon endroit, à 1 s près) ; `HotPoint.TB1.Deconnexion` (le porteur quitte : sac au sol, balise immobile, code oublié).

### B22. Les agences bancaires (QB4 = oui, en version 1)
- **En version 1** (créateur, 06/11 : « le petit agence oui » ; quand : la recommandation A, après la banque) : 2 agences, même classe que la banque (type `AGENCE`) : 1 guichet avec sa caisse et son guichetier, 2 places de clients (1 au guichet, 1 qui attend), 3 coffres individuels, 1 caméra dans le hall (voit l'entrée, le guichet et le couloir de la salle des coffres), pas de garde, bureau du directeur, porte de service, coffret électrique ; perceuse (160 s) et temporisation (90 s) comme la banque ; la nuit, même règle que la banque : coffres à 400-700 (1 200 à 2 100 au total, +20 %) et alarme 60 s après l'ouverture du coffre.
- **Chiffres** :
  - **2 agences** : dans GTA, 6 agences accessibles [5] pour 25 lieux de braquage de commerces [84], soit 0,24 agence par commerce ; chez nous 6 supérettes aujourd'hui, plus les bars et tabacs à venir : 2.
  - **1 000 à 1 750 pièces** : 1 caisse (160-280) et 3 coffres (280-490), les mêmes objectifs que la banque ; c'est la moitié de la banque (qb : environ 0,55 [17][18]), au-dessus de la bijouterie (800-1 500, TMF).
  - **Recharge 10 min** : plus courte que la banque, comme chez qb (agences 3 fois plus rapides [17]), sans descendre sous les 10 min des petits lieux (GD §4).
  - **Niveau 15** en V1 (proposé) : entre la bijouterie (10) et la banque (20), sur la nouvelle échelle de `Docs/Propositions/Progression-niveaux-competences.md` §3 (l'ancien niveau 6, entre 4 et 8, est remis à l'échelle).
- **Place** : `COMMERCES` et `CITE`, les quartiers sans banque qui ont le plus de supérettes (3 et 2, `Data/VilleNeuve/LieuxPlan.csv`), posées par la session carte (TM3h) ; intérieur L11 de la session intérieurs (vague 4).
- **Liens** : comme la banque ; distributeurs en façade, en grappe à part (B20 ; nombre fixé par la session distributeurs). **Écrit par la fouille le 06/11** (commit 71af630) : type `AGENCE` dans `TypesLieux.csv` (`CAISSE;COFFRE;COFFRE;COFFRE`, 3 s / 12 s, 600 s, niveau 6) ; lignes de lieu `AGENCE_1` (COMMERCES) et `AGENCE_2` (CITE) : 1 caméra, pas de garde, 9 h - 17 h, `alarme_bouton_muette` = 1 (confirmé : bouton muet, comme la banque) ; butin à part, `AGENCE_CAISSE_PIECES` 160-280, `AGENCE_COFFRE_PIECES` 280-490 (`OUVERT`), `AGENCE_COFFRE_PIECES_NUIT` 400-700 (`FERME`), sans badge. Positions : attendues de la session carte (`Lieux_VilleNeuve.csv`).
- **Essais** : `HotPoint.TB1.Agence` (posée d'après le CSV ; même déroulé en plus petit).

### B23. La banque internationale (V1)
- **Bandit** : tour de 112 m sur l'île ; hall gardé ; la **porte de service** s'ouvre sans alarme avec un **badge** volé à un homme ou une femme d'affaires (TMF l.187) ou trouvé dans un coffre de la banque (B14 ; QB5 = B, validée le 06/11) ; 8 coffres individuels.
- **Police** : 2 policiers IA postés (TMF) ; des vigiles en plus, sur le modèle de la banque (nombre à fixer en V1) ; 4 caméras.
- **PNJ** : employés et gens d'affaires (TM2).
- **Voit et entend** : comme la banque, en plus grand.
- **Si ça rate** : badge saisi à l'arrestation ; sortie par 6 ponts de l'île (goulots, TMF).
- **Chiffres** : 8 points, forcer 4 s, crocheter 15 s, recharge 20 min (`Lieux_VilleNeuve.csv`) ; 6 000 à 9 000 pièces (TMF l.270-272) ; niveau 30 (proposé par le QG, `Progression-niveaux-competences.md` §3 ; l'ancien niveau 10 est remis à l'échelle) ; perceuse 160 s et temporisation 90 s (QB1, QB2) ; la nuit, même règle que la banque : butin +20 % (7 200 à 10 800) et alarme silencieuse 60 s après l'ouverture du coffre.
- **Place** : `BANQUE_INTERNATIONALE_1` (−86,9 ; −35,4), île, quartier des affaires ; intérieur L12 (interieurs, vague 4). **Repères demandés aux intérieurs** : `PORTE_AVANT`, `GRILLE_AVANT`, `ACCUEIL` (1 employé, pas de caisse : banque d'affaires), `PLACE_CLIENT_1..3`, `GARDE_1/2` (hall), `CAMERA_HALL_1/2`, `CAMERA_COULOIR`, `CAMERA_COFFRES` (4 caméras), `PORTE_SERVICE` avec `LECTEUR_BADGE` (s'ouvre sans alarme avec un badge), `COFFRET_ELECTRIQUE`, `BUREAU_DIRECTEUR`, `PORTE_COFFRES` et son boîtier, `COFFRE_INDIVIDUEL_1..8` (tous dans la salle du coffre), volumes `ZONE_HALL`, `ZONE_PRIVEE`, `ZONE_COFFRES`, `VOLUME_DEDANS`.
- **Liens** : même classe (type `BANQUE_INTERNATIONALE`) ; badge : objet de T06s ; chaleur au plafond (TMF). **Qui la fait** : la banque, en V1 (réponse de la session d'origine du 06/11 : retirée de T06g, grands coups, dans `JEU-COMPLET.md`).
- **Essais** : `HotPoint.TB1.Internationale` (badge → porte de service sans alarme ; sans badge : refus, client tricheur compris).

### B24. La foule, les otages transportés et les boucliers humains

- **Maintenir la foule** : un bandit qui tient une arme en main peut crier « À terre ! » (touche F). Les PNJ proches se couchent et restent sous contrôle tant qu'un bandit armé se trouve dans la zone ; après son départ, ils peuvent se relever, fuir et appeler la police selon les délais de leurs règles de réaction.
- **Transporter un otage** : un bandit peut saisir un PNJ et le déplacer avec lui. Le système doit gérer la prise, le maintien, le déplacement, la libération ou la perte de l'otage, les interruptions et les réactions des autres PNJ.
- **Bouclier humain** : un joueur peut placer un PNJ entre lui et les policiers. Le système doit gérer la protection partielle, la ligne de tir, les tirs des policiers humains et IA, les risques pour l'otage et les conditions de libération.
- **Règle de sécurité du gameplay** : un otage et un bouclier humain sont des mécaniques autorisées ; les règles de tir, de ciblage, de comportement policier, d'animation et de réseau doivent être cohérentes entre banque, commerces et rue. Le serveur valide l'état de l'otage.
- **Police** : les réactions de la police IA et humaine dépendent de la visibilité et de la position de l'otage ; elles ne doivent pas supposer qu'un otage rend le bandit invulnérable.
- **PNJ** : les clients et guichetiers utilisent les mêmes états et interfaces d'otage que les autres civils concernés.
- **Liens** : TM2 (civils), T06c (employés), personnages-joueurs (prise et déplacement), Weapons/Police (état de l'arme, ligne de tir), Net (autorité et réplication), piste (témoins et signalements).
- **Essais** : ordre « À terre ! », saisie, déplacement, libération, bouclier humain, tir bloqué ou permis selon les angles, tir policier, interruption, déconnexion/reconnexion et synchronisation entre clients.

### B25. Le coffre ouvert sous la menace (QB6 = A, adapté à la règle du 07/11 « menacer l'employé »)
- **Bandit** : de jour, il **tient un guichetier en joue** (arme pointée sur lui, à moins de **8 m**) : tant qu'il le tient, le guichetier **ne peut pas appuyer sur son bouton** ; au bout de **6 s**, il **donne le code du coffre** (règle du créateur du 07/11, GD §4 « Menacer l'employé » ; parade `MENACE` validée le 07/11, `Docs/Propositions/Dispositifs-de-surveillance.md` §2 bis). Le bandit connaît alors le code, comme avec le tiroir du bureau (B11), et l'entre lui-même au boîtier (E 3 s) : **temporisation de 90 s** (B13), puis la porte s'ouvre. **Tenir l'employé en joue est un braquage, donc une violence** (réponse du créateur du 07/11, 14 h 40 : « Vrai criminel gagne », GD §4, commit 329b13f) : même chaleur que le braquage d'un gérant (`BRAQUAGE_GERANT`), signalée si un témoin la voit ; le guichetier tenu en joue, lui, n'appuie pas.
- **Police** : rien ne la prévient tant que le guichetier est tenu ; s'il est lâché, il appuie **3 s** plus tard (`ALARME_LIEU`). Les autres dispositifs de la banque (caméras, gardes, vigiles, l'autre guichetier, les clients) peuvent toujours donner l'alerte (B26).
- **PNJ** : un guichetier ; l'autre guichetier, s'il n'est pas tenu lui aussi, appuie sur son bouton dès qu'il voit l'arme (B3).
- **Voit et entend** : le guichetier mains levées ; une barre de 6 s chez le bandit ; « Code du coffre connu » ; le compte à rebours de la temporisation (B13).
- **Si ça rate** : le bandit baisse son arme, s'éloigne à plus de 8 m ou tire → le guichetier appuie 3 s plus tard ; code déjà donné → le bandit le garde ; code déjà entré → la temporisation continue.
- **Chiffres** : 8 m, 6 s, 3 s (GD §4, hypothèses à mesurer dans des essais intégrés de braquage ; *ROB RUN*, *Payday 2*) ; chaleur `BRAQUAGE_GERANT` 20 (piste A7) ; 3 s et 90 s (`code_entrer_s`, `temporisation_s`). Les deux façons d'ouvrir de jour : la perceuse, 160 s, alarme sonore, arrêtable par un policier, sans PNJ ; la menace, 6 s + 3 s + 90 s, sans alarme tant que le guichetier est tenu et que personne d'autre ne voit, mais il faut un guichetier vivant.
- **Ce qui a changé le 07/11** : la réponse du créateur à QB6 (06/11, 22 h 40) prévoyait que le guichetier marche jusqu'au boîtier et tape un **code de contrainte** qui prévient la police. La règle du créateur du 07/11 dit qu'un employé tenu en joue **ne peut pas** donner l'alarme et qu'il **donne le code** : la règle la plus récente gagne (CLAUDE.md, « Priorité »). Le code de contrainte est retiré ; le reste de QB6 (le guichetier ouvre le coffre de jour, avec la temporisation) est gardé.
- **Tranché par le créateur le 07/11 à 14 h 40** (« Vrai criminel gagne ») : le guichetier est un civil comme les autres, il peut être frappé, blessé ou tué ; **blessé ou tué avant la fin des 6 s, il ne donne pas le code** (hypothèse de GD §4, à l'essai).
- **Place** : `PLACE_GUICHETIER_1/2` ; boîtier à code près de `PORTE_COFFRES`.
- **Liens** : B3 (guichetier) ; B11 (code connu, oublié à l'arrestation ou à 9 h) ; B13 (temporisation) ; T06c (commerces : la menace dans l'IA du gérant, parade `MENACE`) ; `Data/Dispositifs.csv` (T06a, colonne `parade` = `MENACE`) ; chaleur `BRAQUAGE_GERANT` (piste).
- **Essais** : `HotPoint.TB1.CoffreMenace` (tenu 6 s à 7 m → code connu, aucune alarme du guichetier, `BRAQUAGE_GERANT` ; blessé à 4 s → pas de code ; arme baissée à 4 s → bouton 3 s plus tard ; à 9 m → bouton ; tir → bouton 3 s plus tard ; l'autre guichetier non tenu → bouton à 0 s ; la nuit, aucun guichetier).

### B26. Les dispositifs de surveillance de la banque (règle du créateur du 07/11)
- **Règle** (GD §4, 07/11, « Dispositifs de surveillance », système noté 17/20 par le créateur) : chaque dispositif est une **source de signalement** avec son délai et sa précision, et le bandit peut le **neutraliser** ; un dispositif neutralisé revient après un temps réglé (hypothèse : **15 min**). « Un expert braque une banque sans alerte après avoir neutralisé ses dispositifs. » La banque est un **gros lieu** : elle a une **alarme silencieuse** qui prévient la police même quand on crochète (**20 s** après, zone 2 fois plus large ; **tout de suite** si on force) (GD §4, « Discret ou bruyant »).
- **Les dispositifs de la banque** (catalogue proposé par le QG le 07/11, `Docs/Propositions/Dispositifs-de-surveillance.md` §3 : banque = 7 dispositifs ; seule la parade `MENACE` y est validée) :

| Dispositif | Élément | Se déclenche quand | Parade | État |
| --- | --- | --- | --- | --- |
| 2 caméras | B9 | elles voient un bandit en zone privée, ou recherché | coffret électrique (dehors) ; les éviter | décidé (B9) : **caméras tournantes dans la version complète** (décision de la session banque, 07/11 : un angle mort à guetter, comme les caméras de *Payday 2* et de *Hitman*) |
| Alarme silencieuse du lieu | B7 | crochetage (20 s), forçage (0 s) | **boîtier de ligne** coupé dehors | décidé (GD §4) ; parade : **retenue par la session banque le 07/11** (sans elle, la règle validée « un expert braque une banque sans alerte » serait impossible ; *Entry Point* laisse couper l'alarme [36], *Payday 2* a son brouilleur) ; à l'autre bout de la façade arrière que le coffret, pour qu'on ne coupe pas tout d'un seul endroit |
| Boutons des guichetiers | B3 | l'employé voit l'arme ou un forçage | tenir l'employé en joue (`MENACE`, 8 m) | décidé (07/11) |
| Gardes : 2 policiers postés, 4 vigiles | B8 | ils voient le bandit | les éviter, les neutraliser (comme un vrai criminel) | décidé (06/11) |
| Serrure à retardement | B13 | le code est entré | aucune : tenir 90 s | décidé (B13, 90 s) |
| Contact de la porte du coffre, la nuit | B13 | 60 s après l'ouverture de nuit | aucune (sur pile) | décidé (QB2, 06/11) |
| Traceur dans le butin | B15 | butin hors du lieu | Q3 de la piste ; brouilleur de traceur (proposé) | décidé (balise) ; parade : en attente |
| Lasers du couloir des coffres | B19 | un bandit touche un rayon | coffret électrique ; passer accroupi ou sauter (mouvements du 07/11) | **retenus en V1** (décision de la session banque, 07/11 : *Payday 2* et *Entry Point* en mettent devant les coffres) ; rayons **visibles** en rouge (principe « rien d'injuste » du catalogue du QG) ; alerte tout de suite, comme un forçage |
| Sas, brouillard de sécurité | — | — | — | **écartés** (décision de la session banque, 07/11) : en première personne, un sas qui se verrouille enferme bandits et policiers (déjà écarté en B19) ; un brouillard qui réduit la vue à 2 m pour tous gâche l'affrontement face aux policiers humains |

- **Bandit** : un débutant entre et déclenche ; un expert prépare : il coupe le coffret (caméras et lasers) **et** le boîtier de ligne (alarme), évite ou neutralise les gardes, tient les guichetiers en joue, puis ouvre. Couper l'un sans l'autre ne suffit pas (proposition du QG).
- **Police** : chaque dispositif déclenché est un signalement (piste) ; « caméras coupées » est rapporté 30 s après (B9).
- **Si ça rate** : un dispositif neutralisé revient au bout de 15 min (hypothèse) ou quand un policier le remet (coffret : E 10 s, B9).
- **Chiffres** : 20 s / 0 s, zone × 2 si crocheté (GD §4) ; 15 min de neutralisation (hypothèse GD §4) ; 8 dispositifs retenus pour la banque (caméras, alarme du lieu, boutons, gardes, serrure à retardement, contact de nuit, traceur, lasers en V1), sous le plafond de 8 du catalogue du QG.
- **Décider soi-même** (règle du créateur du 07/11 après-midi, `TASKS/SESSIONS-SYSTEME.md`) : les choix ci-dessus sont tranchés par la session banque, avec un jeu de référence chacun ; le créateur en est informé ; la session d'origine tranche entre sessions.
- **Données** : `Data/Dispositifs.csv` (à créer par la fouille avec Ibrahim : `Name, lieu, type, delai_s, precision_m, duree_s, signal, parade, visible, revient_apres_s`) ; la banque et tous les autres lieux concernés disposent de leurs dispositifs dans la version complète. Colonne « alarme silencieuse » de `Lieux.csv` : 1 pour la banque.
- **Liens** : piste (sources de signalement) ; fouille (`Dispositifs.csv`, `Lieux.csv`) ; carte-vivante (coffret, boîtier de ligne : briques SABOTER) ; commerces (`MENACE`) ; pnj-civils (vigiles).
- **Essais** : `HotPoint.TB1.Dispositifs` (crocheter la porte de service sans couper la ligne → alarme silencieuse 20 s après, zone × 2 ; forcer → 0 s ; coffret coupé : caméras muettes 15 min, puis retour ; ligne coupée : crochetage sans alarme ; lasers touchés (V1) → alerte tout de suite, sauf coffret coupé).

## 5. Les données (étape 3)## 5. Les données (étape 3)

`Data/Banque.csv` (à cette session) : une ligne par banque ou agence, seulement ce qui n'existe nulle part ailleurs. **Écrit le 08/11 (étape 3)** : 4 lignes (`BANQUE_1` ; `AGENCE_1`, `AGENCE_2` et `BANQUE_INTERNATIONALE_1` pour la V1 ; pose et relance de la perceuse, tiroir du bureau : 4 s et 15 s à la banque internationale, comme ses durées de lieu).

| Colonne | `BANQUE_1` | Source |
| --- | --- | --- |
| `type` | `BANQUE` (`AGENCE`, `BANQUE_INTERNATIONALE` en V1) | — |
| `perceuse_pose_s`, `perceuse_s`, `perceuse_arret_s`, `perceuse_relance_s` | 3, 160, 2, 3 | QB1 (160 s, créateur, 06/11) ; [36][63] ; GD §4 |
| `code_entrer_s`, `temporisation_s` | 3, 90 | QB2 ; [42][43][63] |
| `alarme_ouverture_nuit_s` | 60 | QB2 (risque de nuit, 06/11) ; [36][43] |
| `bureau_crocheter_s`, `bureau_forcer_s` | 12, 3 | `Lieux_VilleNeuve.csv` |

**Ailleurs, demandé à leurs sessions le 06/11** (une seule source par valeur) :
- ligne de lieu de `BANQUE_1` : une ligne de même `Name` dans `Data/Lieux.csv` de la fouille (`carte = L_VilleNeuve`), qui complète la ligne de position de la session carte (`Lieux_VilleNeuve.csv`) ; **écrite par la fouille le 06/11** (T06a, Partage et E14) : `objectifs` (B14), `cameras` 2, `gardes` 1, `ouvert_de_h` 9, `ouvert_a_h` 17, `nom_affiche` ; `disponible_si` : `CAISSE` → `OUVERT`, `COFFRE` → `TOUJOURS` ;
- `Butin.csv` (fouille) : `BANQUE_CAISSE_PIECES` 160-280, `BANQUE_COFFRE_PIECES` (`PIECES_TRACEES`) 280-490 de jour, `BANQUE_COFFRE_PIECES_NUIT` 400-700 la nuit (colonne `quand`, écrite par la fouille le 06/11 au soir, commit 42690b5), `BANQUE_COFFRE_BADGE` (V1, 6 %, QB5 = B) ;
- `Commerces.csv` (commerces) : ligne `GUICHETIER` (alarme 0 s, s'abriter, ne pas fuir ; menace : `menace_portee_m` 8, `menace_s` 6, `menace_alarme_s` 3 ; « À terre ! » : `a_terre_releve_s` 10 ; `tir_intimidation`, `enregistreur` 0) : ces valeurs ne sont pas recopiées dans `Banque.csv` (une seule source par valeur) ;
- `Civils.csv` (pnj-civils) : `guichetier` homme et femme ;
- `Fonctions.csv` (session carte) : coffret électrique de la banque (SABOTER, E 6 s ; caméras coupées 15 min, hypothèse GD §4 du 07/11 ; rapport `COUPURE_CAMERAS` 30 s après) ; un **boîtier de ligne** (SABOTER, retenu par la session banque le 07/11) qui coupe l'alarme silencieuse du lieu (B26) ;
- `Dispositifs.csv` (fouille avec Ibrahim, version 1) : les lignes de la banque (B26) ; `Lieux.csv` : alarme silencieuse = 1 ;
- `Police/` (Ibrahim, T07c) : la règle « garde aux heures d'ouverture » (pas de colonne : une règle de T07c) ;
- `Sac.csv` (argent-sac) : `PIECES_TRACEES` (déjà prévu) ; `Signalements.csv`, `ChaleurActes.csv` (piste) : déjà prévus.

Table livrée `DT_Banque` (outil `Atelier.CreerTablesJeu`), avec un **verrou LFS** (on réserve le fichier pour que personne d'autre ne le modifie en même temps) ; son chemin est dans les `CHEMINS` d'`enregistrer.py` (ajouté par la session d'origine le 06/11).

## 6. Interfaces utilisées ou fournies

Règle du projet : un module ne parle aux autres que par Core (`ARCHITECTURE.md` §1 point 4) ; seule la touche E passe par l'interface de `Player/`.
- **Utilisées** :
  - Core : `OnCrime` (diffusé à la pose de la perceuse, au forçage du tiroir, et 60 s après l'ouverture du coffre de nuit ; écouté pour la recharge : crimes `Alarme` et `ButinPorte` des objectifs de la banque), `OnFouille`, `OnVuParPolice` (crochetage vu), `OnArrestation` (code oublié) ; `IHotPointInteractif` (touche E).
  - T06a (fouille) : les objectifs `CAISSE` et `COFFRE` de la banque, posés par la fouille à partir de la ligne de lieu ; la banque ne les appelle pas.
  - T04b (piste) : `OnRapport` (caméra, garde, témoin), `OnBalise`.
  - T07c (Ibrahim) : **aucun appel** : T07c poste le garde et pose les caméras d'après les données (colonnes `gardes`, `cameras`, `ouvert_de_h`, `ouvert_a_h` de la ligne de lieu ; repères `GARDE_1`, `CAMERA_*` des intérieurs). Règles demandées à Ibrahim par le créateur (note `banque-demandes.md` du dossier partagé) : un garde n'est posté qu'aux heures d'ouverture de son lieu ; il ne quitte pas son poste (décision 7 B) ; ordre proposé pour les places libres : la poursuite, puis le grand coup gardé, puis la banque.
  - T06c (commerces) : l'IA du gérant, profil `GUICHETIER` (braqué : remplit le sac, ne riposte jamais ; entre le code sous la menace ; état « couché » quand la foule est tenue).
  - TM2 (pnj-civils) : le vigile (`CIVIL_15`, garde de sécurité armé ; posté d'après les données, B8) ; les clients braqués, frappés, tués, et leurs ripostes ; la règle commune des corps (`duree_corps_s`) ; état « couché » quand la foule est tenue.
  - Personnages joueurs (TA1) : la touche du geste « À terre ! » (F), qui diffuse `OnOrdreATerre` (Core).
  - TM3i (interieurs) : les repères (B19) ; la porte de service (B10).
  - `HotPointCiel` : l'heure du jeu.
- **Fournies** : `AHotPointBanque` (état, type, `EstOuverte()`, `EstBraquee()`, bureau et code, minuteries) ; `AHotPointPorteCoffre` (5 états : fermée, en perçage, en temporisation, ouverte, bloquée). **Données nouvelles du 07/11** : lignes de la banque dans `Data/Dispositifs.csv` (version 1, fouille avec Ibrahim) ; colonne « alarme silencieuse » de `Lieux.csv` = 1 ; parade `MENACE` (commerces). **Un seul événement nouveau dans Core**, pour plusieurs sessions : `OnOrdreATerre(Bandit, Position)` (B24), demandé à Ibrahim par le créateur le 06/11 au soir ; diffusé par les personnages joueurs, écouté par pnj-civils et commerces ; la banque elle-même n'en écoute ni n'en diffuse de nouveau.

## 7. Fichiers

- **Autorisés** : `Source/HotPoint/Ville/Banque/` (code et essais `Ville/Banque/Tests/`), `Data/Banque.csv`, `Content/Donnees/DT_Banque.uasset` (verrou LFS), cette fiche, `TASKS/JEU-banque.md`, une ligne par étape dans `TASKS/_JOURNAL_TM3.md`, `Saved/Claude/TB1/` (hors Git).
- **Interdits** : les dossiers et CSV des autres sessions (on leur demande) : `Crime/`, `Heat/`, `Police/`, `Player/`, `Core/`, `Ville/Commerces/`, `Ville/Distributeurs/`, `Ville/Interieurs/`, `Data/VilleNeuve/`, `Data/Interieurs/`, `Lieux.csv`, `Butin.csv`, `Sac.csv`, `Signalements.csv`, `ChaleurActes.csv`, `Police.csv`, `Commerces.csv`, `Civils.csv` ; toute carte (`.umap`) : tout est posé par le serveur ; les documents de règles (sauf une décision du créateur à écrire, `_ENCHAINEMENT.md` §4).

## 8. Les essais (étape 9) et l'essai du créateur (étape 10)

- **Par élément** : les essais nommés dans chaque élément (`HotPoint.TB1.*`).
- **Communs** :
  - `HotPoint.TB1.Donnees` : `Banque.csv` lu, chaque valeur dans ses bornes.
  - `HotPoint.TB1.Reseau` : 2 joueurs simulés (50 ms par sens, 1 % de pertes) : l'invité braque de jour (alarme, perceuse, coffres) ; l'hôte voit la même barre, la même porte, les mêmes coffres vides ; 10 demandes de l'invité = une seule action.
  - `HotPoint.TB1.ServeurDedie` : serveur dédié simulé (« Play As Client ») : même déroulé, aucun objet de décor créé pour rien sur le serveur.
  - `HotPoint.TB1.Tricheur` : un client qui demande d'ouvrir la porte sans perceuse ni code, d'entrer un code qu'il ne connaît pas, de poser la perceuse à 10 m, de relancer une perceuse en marche, ou un policier qui demande à poser la perceuse : tout est refusé et écrit au journal des refus.
  - `HotPoint.TB1.Rattrapage` et `HotPoint.TB1.Deconnexion` (B21).
  - `HotPoint.TB1.Charge` : 7 voleurs et 7 policiers simulés autour de la banque pendant un braquage : bande passante de la banque et images par seconde mesurées (méthode des essais de la casse et de TM2 ; le même scénario sert à T11).
- **Essai du créateur** (étape 10, dans la ville neuve, 10 min) : braquer de jour en force, puis de nuit sans bruit ; note sur 20 et une phrase ; question : « le braquage de la banque est-il le moment le plus tendu de la partie ? ». Les durées (perceuse, temporisation, coffres) se règlent ensuite dans les CSV, d'après ta note.

## 9. Questions au créateur (posées le 06/11, en une seule fois)

Détail et sources : `TASKS/JEU-banque.md` §7.

| N° | Question | A | B | C | Recommandation |
| --- | --- | --- | --- | --- | --- |
| QB1 | Combien de temps pour percer la porte de la salle des coffres ? | 90 s ; la police arrive pendant et peut arrêter la perceuse | 30 s, comme GTA : on part avant la police | 180 s, comme Payday : un siège | **A** : la police arrive en 40 à 65 s ; un affrontement, sans l'attente reprochée à Payday |
| QB2 | La nuit, banque fermée ? | Chemin sans bruit : porte de service, code au bureau du directeur, coffre temporisé 90 s | Imprenable : seulement de jour | Perceuse seulement, sans guichetiers ni clients | **A** : deux façons de jouer (silence ou force), comme Payday et Entry Point |
| QB3 | La planque 5 est à 159 m de la banque | La session carte la déplace à 300 m au moins de la banque (autant que la planque 1) | On la garde | — | **A** : à 159 m, on y est avant la première balise ; à 300 m, il en sonne au moins une |
| QB4 | Des petites agences bancaires ? | Oui, en version 1 (2 agences) | Oui, dès la banque | Non | **A** : un coup moyen plus fréquent, sans retarder la banque |
| QB5 | Le badge de la banque internationale (V1) | Seulement sur un homme ou une femme d'affaires (règle actuelle) | Aussi dans un coffre de la banque (6 %) | — | **B** : braquer la banque prépare le plus gros coup, comme sur les serveurs FiveM |

**Réponses du créateur (06/11, vers 19 h)** :
- **QB2 = A**, avec une nuance : « La nuit oui mais avec un risque de butin un peu plus élevé ». Lu comme : la nuit, un peu plus de butin et un peu plus de risque. Fait : coffres de nuit 400 à 700 (2 400 à 4 200, +20 %, B14) ; alarme silencieuse 60 s après l'ouverture du coffre de nuit (B13). Cette lecture lui est redite ; il peut la corriger.
- **QB5 = B** (« 5 je valide ») : le badge est aussi dans un coffre de la banque, 6 % par coffre.
- **QB1** (vers 19 h 45) : « Perceuse ok mais on va fixer 160 secondes » → perceuse **160 s** (B12).
- **QB3** : d'abord pas comprise, réexpliquée ; réponse : « la planque toujours déplacée » → **A** (B19 ; demande envoyée à la session carte).
- **QB4** : d'abord pas comprise, réexpliquée ; réponse : « le petit agence oui » → **oui**, en version 1 comme recommandé (B22) ; s'il les veut dès la banque, il le dira.

**Posées le 06/11 au soir, après la règle du créateur « comme un vrai criminel » (21 h 40)** :

| N° | Question | A | B | C | Recommandation |
| --- | --- | --- | --- | --- | --- |
| QB6 | Un guichetier braqué peut-il ouvrir le coffre ? | Oui, avec la temporisation de 90 s ; il tape le code de contrainte : alarme silencieuse aussitôt (B25) | Non : de jour, seule la perceuse ouvre | Oui, tout de suite, sans attente | **A** : c'est le vrai système [43] ; une 2e façon d'ouvrir de jour, sans rendre la perceuse inutile (silence et sans arrêt possible, mais il faut un guichetier vivant) |
| QB7 | Les otages ? | Tenir la foule ; otages transportés et boucliers humains autorisés |

**Réponses du créateur (06/11, vers 22 h 40)** : « 6A 7B » : QB6 = A (B25) ; QB7 = B (B24).

**Posée le 06/11 vers 23 h 15, après la décision du créateur sur `CIVIL_15` (le vigile devient un garde de sécurité armé ; plan §4)** ; la session carte pose la même question pour la bijouterie et le yacht :

| N° | Question | A | B | C | Recommandation |
| --- | --- | --- | --- | --- | --- |
| QB8 | Les gardes de la banque : vigile ou policier posté ? | 1 vigile **à la place** du policier posté (banque internationale : 2 vigiles à la place des 2 policiers ; agences : aucun garde) | 1 vigile **en plus** du policier posté (banque : 2 gardes ; banque internationale : 2 vigiles et 2 policiers) | 2 vigiles à la place du policier posté (banque internationale : 3) | **A** : la banque est toujours gardée, même quand les 10 places de police sont prises (le policier posté venait en dernier, après la poursuite et le yacht, décision 7 B) ; la police garde toutes ses places pour la poursuite ; un vigile en costume, c'est ce qu'on voit dans une vraie banque, pas un policier en faction |

**Posée le 07/11 après les photos du pack** :

| N° | Question | A | B | Recommandation |
| --- | --- | --- | --- | --- |
| QB9 | La banque du pack mesure 44 × 41 m et 24 m de haut (hall à galerie et verrière), plus du double de la place prévue (20 × 15 m). | Poser **la banque entière du pack** : la session carte agrandit sa place dans le centre | Construire **une banque plus petite** avec les pièces du pack, à la place prévue | **A, à deux conditions** : c'est la banque que tu as choisie, et elle a déjà tout (guichets à barreaux numérotés, salle des coffres, bureaux) ; mais il faut que la session carte agrandisse le terrain (BANQUE_1 fait 20 × 15 m sur 16 m de haut, et le vérificateur des intérieurs refuse un intérieur plus grand que son lieu) et qu'une mesure tienne 90 images par seconde (75 au pire 1 %) avec 1 838 objets sans Nanite. **Sinon B**, que conseille la session intérieurs |

**Réponse du créateur à QB9 (07/11, vers 15 h 20)** : « Entière » : **A**, la banque entière du pack (B19).

**Réponse du créateur à QB8 (06/11, vers 23 h 45)** : « la banque faut que ça soit comme le sauter banque 2 policier de bas niveau et des agents de sécurité, je vais envoyé la banque demain elle pourra être intégré à la maps ». Donc ni A, ni B, ni C : **2 policiers postés de bas niveau (pistolet) et des vigiles en plus (4 au moins dans le hall, choix du créateur du 07/11)** (B8). « Le sauter banque » : un modèle, pas un nom (relu par la session d'origine le 07/11) ; le nom reste « BANK » (B17) ; question retirée.

**Déjà posées ailleurs, qui bloquent aussi la banque** : décisions 1, 4, 5, 6, 7, 8 du plan (session d'origine) ; Q1 d'argent-sac (plafond du sac ; tranchée le 06/11 au soir : A, 1 000 pièces) ; Q3 de la piste (enlever la balise) ; décision n° 8 d'argent-sac (quitter le jeu) ; Q4 des intérieurs (gratuit ou achat).

## Rapport (10 lignes maximum)

- Fait (06/11) : étape 1 (`TASKS/JEU-banque.md` : 14 jeux, la vraie banque française, 87 sources, méthode Unreal 5.8 vérifiée dans les en-têtes) ; étape 2 (cette fiche : 23 éléments, données, essais, 5 questions) ; relecture par un agent neuf : 27 points, tous corrigés.
- Preuve : les deux fichiers, enregistrés sur la branche TM3 (`_JOURNAL_TM3.md`, ligne du 06/11).
- Réponses du créateur (06/11, 19 h - 19 h 45) : QB1 perceuse 160 s ; QB2 = A avec plus de butin et plus de risque la nuit (B13, B14) ; QB3 = A (planque 5 déplacée) ; QB4 = oui en V1 ; QB5 = B.
- Reste : les décisions qui bloquent (générales et des autres sessions), puis les étapes 3 à 12, après le tour d'Unreal donné par la session d'origine.
- Risques : la banque dépend de 10 autres travaux (T06a, T06s, T04b, T07b, T07c, T06c, T08a, TM3i-3, TM3f, brique SABOTER) ; la planque 5 était trop proche (déplacée à 332 m par la session carte le 06/11).
- Règle du créateur du 06/11, 21 h 40 (« comme un vrai criminel ») : fiche mise d'accord le soir même (B3, B4, B5, B7, B8, B11, B16 ; nouveaux B24 et B25) ; QB6 et QB7 posées, puis répondues (6A, 7B).
- Décision du créateur sur `CIVIL_15` (le vigile devient un garde de sécurité armé) : B8 réécrit (vigile et policier posté) ; QB8 posée, puis répondue : 2 policiers postés de bas niveau et des vigiles (4 au moins dans le hall, choix du créateur du 07/11) ; la banque sera fournie par le créateur le 07/11.
- Temps et modèle : environ 2 h 30, Opus 5.5, avec 3 agents de recherche et 1 agent de relecture.
