# T06d — Distributeurs de billets : forcer, carte volée, civils qui retirent

> Fiche écrite le 06/11/2026 par la session **distributeurs** (brief : `TASKS/SESSIONS-SYSTEME.md` §7 ; plan : `TASKS/JEU-COMPLET.md` l.722-734 et l.840-842 ; règle : `TASKS/_CYCLE_COMPLET.md`). Étude de l'étape 1 : `TASKS/JEU-distributeurs.md` (sources [F], [C], [P]). Relue par un agent neuf le 06/11 (2 critiques, 10 importants, 13 mineurs, tous corrigés). Ce que veut le créateur, mot pour mot (06/11) : « Il manque énormément de trucs comme banque, comme le poste de police, comme des distributeurs. »
>
> **Mise à jour du 07/11** (règles du QG et packs reçus) : « pièces » veut dire argent ($, des billets) ; plus de poches (la carte prend un des 6 emplacements du sac) ; l'argent n'a plus de plafond ; menacer un civil suit la règle « menacer l'employé » (8 m, 6 s), et menacer arme au poing est une violence ; tout civil peut être tué (« Vrai criminel gagne », 07/11) ; caméra et alarme sont des dispositifs (D18) ; modèles du distributeur fournis (D15).
>
> **Résumé pour le créateur**
> 1. Forcer un distributeur : Maj + E pendant 5 s, alarme tout de suite, 55 à 160 pièces dans le sac.
> 2. La carte volée : dans 4 portefeuilles sur 10 ; un seul retrait, 20 à 80 $ en billets, E pendant 10 s ; elle est bloquée quand le civil volé appelle.
> 3. Des civils retirent de l'argent ; tout est possible, comme un vrai criminel (ta décision du 06/11 au soir) : voir leur code, le trouver noté (5 %), braquer le civil pour qu'il le dise ou qu'il retire pour toi, le tuer et le fouiller ; il remarque tout vol, sauf un vol en douce sans témoin (07/11), et parfois il frappe ou tire.
> 4. 20 distributeurs en 14 groupes dans la ville neuve (15 groupes en version 1, avec les 2 agences bancaires) ; chaque groupe se recharge en 10 min.
> 5. Tes réponses (06/11) : « A partout » ; question 2 : tout est possible, comme un vrai criminel.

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

## Suivi du cycle complet

Cases : ✅ fait (preuve) ; ⏳ en cours ; ❓ question posée au créateur (date) ; ⬜ pas commencé. Étapes : 1 se renseigner, 2 fiche, 3 données, 4 serveur, 5 contenu, 6 interface, 7 deux camps et PNJ, 8 liens, 9 essais automatiques, 10 essai du créateur, 11 revue « rien ne manque », 12 clôture. La preuve des cases 1 et 2 : `TASKS/JEU-distributeurs.md` (section citée) et cette fiche, relue par un agent neuf le 06/11.

| Élément | Attend | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| D1 Le distributeur (objet de jeu) | T06a | ✅ étude §8, §10 | ✅ fiche relue | ⬜ | ⬜ | ⏳ modèles vérifiés le 07/11 (taille, avant, collision, textures : D15) ; retouche des textures à faire | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| D2 Grappes et places sur la carte | décision 1 du plan ; TM3h ; agences de la banque (TB1, B20, B22) | ✅ étude §5, §8 | ✅ fiche relue ; agences fixées le 06/11 | ✅ places livrées par carte-tm3 le 07/11 (commit b1c994c) : 20 distributeurs, 14 grappes, contrôle VERT, écart le plus court 126 m | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| D3 Forcer (Maj + E) | décision 5 du plan ; T06a | ✅ étude §2, §8 | ✅ fiche relue | ✅ `Data/Distributeurs.csv` (5 s, 3,75 s, 60 m), 08/11 | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| D4 Butin du forçage | T06a, T06s | ✅ étude §2, §8 | ✅ fiche relue | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| D5 Recharge par grappe | T06a | ✅ étude §5, §8 | ✅ fiche relue | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| D6 Alarme et signalements du forçage | T04b, T07c | ✅ étude §6, §8 | ✅ fiche relue | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| D7 La carte volée | TM2, T06s | ✅ étude §3, §8 | ✅ réponses du créateur (Q1 = A, Q3 = A, 06/11) | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| D8 Le code de la carte | Q1 ; TM2 et T04b (braquage, corps) | ✅ étude §3, §8 (braquage et code noté ajoutés le 06/11 au soir) | ✅ réponse du créateur (06/11 au soir : tout est possible) | ✅ `Data/Distributeurs.csv` (5 %, 3 essais à 1,9 %, 2 m, 120°, 8 h de jeu), 08/11 | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| D9 Retirer avec la carte | T06s, T04b | ✅ étude §3, §8 | ✅ réponse du créateur (Q1 = A, 06/11) | ✅ `Data/Distributeurs.csv` (20-80, 10 s, 10 par heure), 08/11 | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| D10 Civils qui retirent | TM2 étape 8 | ✅ étude §4, §8 | ✅ fiche relue | ✅ `Data/Distributeurs.csv` (69 par jour de jeu, 10 s, 6 m), 08/11 | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| D11 Réponse de la police | T04b, T08a | ✅ étude §2, §6 | ✅ fiche relue | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| D12 Ce que voient et entendent les joueurs | T06a, T06s, TS3 | ✅ étude §6, §10 | ✅ fiche relue | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| D13 Billets tachés d'encre | — | ✅ étude §2, §7 | ✅ fermé : pas d'encre (Q4 = A, 06/11) | — fermé | — | — | — | — | — | — | — | — | — |
| D14 Arracher un distributeur avec une voiture | T06e (PORTER), version 1 | ✅ étude §2, §7 | ✅ réponse du créateur (Q5 = A : version 1, 06/11) | ⬜ V1 | ⬜ V1 | ⬜ V1 | ⬜ V1 | ⬜ V1 | ⬜ V1 | ⬜ V1 | ⬜ V1 | ⬜ V1 | ⬜ V1 |
| D15 Modèle 3D, gestes, effets | TA1 ; packs fournis le 07/11 | ✅ étude §6, §10 | ✅ modèles choisis (07/11) ; sons choisis (08/11) sauf alarme et bombe | ✅ `Data/Distributeurs.csv` (sons) et `Data/Distributeurs_Modeles.csv` (modèle par lieu porteur, boîte de collision), 08/11 | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| D16 État du monde, réseau, mesures | T06a | ✅ étude §10 | ✅ fiche relue | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| D17 Forcer le civil à retirer | décision du 06/11 au soir ; TM2, T04b, T06a | ✅ étude §3 | ✅ fiche (décision du créateur) | ✅ `Data/Distributeurs.csv` (20-80, 10 s), 08/11 | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| D18 Dispositifs du distributeur (caméra, alarme) | règle du QG du 07/11 ; T06a (`Dispositifs.csv`), T04b | ✅ GD §4, étude (sources C59-C61) | ✅ fiche (07/11) | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |

| Champ | Valeur |
| --- | --- |
| Statut | **validée par le créateur le 06/11** (« A partout » ; question 2 : « comme un vrai criminel ») : étapes 1 et 2 faites ; code après T06a et T04b, avec un tour d'Unreal donné par la coordinatrice |
| Agent | session distributeurs (Claude Code, PC d'Ahrmad) |
| Modèle | Opus 5.5 |
| Réseau | Le serveur pose les distributeurs, chronomètre, tient les cartes, les places des civils et les limites ; la fouille (T06a) tient le forçage, le butin et la recharge ; le client ne fait que demander. Essais : 2 joueurs simulés (50 ms par sens, 1 % de pertes), serveur dédié simulé, client tricheur, joueur qui arrive en cours de partie, charge à 15 joueurs |
| Branche | Branche TM3 pour tout (fiche, étude et code ; règle de la session d'origine du 06/11 : la branche contient la conduite, `main` et la ville neuve depuis la fusion d194f68f, et compile seule), par `Tools/ville_neuve/enregistrer.py --seulement=<chemins> --pousser` ; `Source/HotPoint/Ville/Distributeurs` et `Data/Distributeurs.csv` sont déjà dans `CHEMINS` ; compilation et Unreal à tour de rôle, créneau demandé à la session d'origine |
| Dépend de | T06a (objectif `DISTRIBUTEUR`, Maj + E, lieu `DISTRIBUTEURS`), T04b (signalements, `OnRapport`), T06s (sac et emplacements, `IHotPointPorteur`), TM2 (portefeuilles, IA des civils), T07c (caméras, Ibrahim), TM3h (places, carte-tm3), TS3 (sons), TA1 (gestes) ; décisions 1 et 5 du plan |
| Budget prévu | Aucun achat (question 6 = A : modèle fait dans Blender). Temps : T06d-1 (forcer, J2) : taille M estimée, 2 à 3 séances ; T06d-2 (carte et civils, J3) : taille M estimée, 2 à 3 séances |

## Objectif

- **J2 (T06d-1)** : dans le quartier gris, un bandit force un distributeur ; l'alarme part ; il emporte 55 à 160 pièces ; la grappe revient après 10 min ; la police reçoit l'appel.
- **J3 (T06d-2)** : dans la ville neuve, 20 distributeurs en 14 grappes ; des civils y retirent ; on vole une carte, on voit un code, on retire discrètement ; une carte bloquée est refusée et signalée.

## Le découpage (règle des modules)

`ARCHITECTURE.md` l.27 : un module ne dépend que de Core et Data, et parle aux autres par Core ; seule exception, l'interface de la touche E (l.70). Nos dossiers sont dans le module **Ville**, l'objectif commun et le sac dans **Crime**. Partage proposé par la session fouille et retenu le 06/11 :
- **le distributeur est l'objectif `DISTRIBUTEUR` de la fouille** (un seul acteur) : Maj + E (forcer, barre, alarme, butin, recharge) **et** E (retirer avec la carte volée), codés par la fouille dans son objectif d'après **nos règles et nos chiffres** (`Data/Distributeurs.csv`, qu'elle lit seulement) ; écran, sons et effets joués par l'objectif à ses changements d'état, avec **nos fichiers** (`Content/Distributeurs/`) ;
- **notre code** (`Ville/Distributeurs/`) : les civils qui retirent (places, rythme, code vu), le blocage des cartes à l'appel du civil, le suivi de l'état des distributeurs et les mesures de partie, d'après les événements de Core (`OnFouille`, `OnCrime`, `OnRapport`) ;
- **nos essais** (`HotPoint.T06d.*`) vérifient le tout, objectif compris.

## Fichiers autorisés

- `Source/HotPoint/Ville/Distributeurs/` : `HotPointDistributeurs.*` (sous-système), `Tests/HotPointT06dTest.cpp`.
- `Data/Distributeurs.csv` (règles et sons, une ligne `DEFAUT`, lue aussi par la fouille) ; `Data/Distributeurs_Modeles.csv` (modèle, pivot et boîte de collision par type de lieu porteur, lu par l'objectif de la fouille ; chemin demandé à la coordinatrice le 08/11) ; `Data/Distributeurs_Quartier.csv` (positions et caméras du quartier gris, J2).
- `Content/Distributeurs/` : matière de l'écran (pictogrammes), effets Niagara, sons choisis avec la session sons ; chargés par leur chemin écrit dans `Distributeurs.csv` : la session d'origine ajoute le dossier à la cuisson (`Config/DefaultGame.ini`).
- Chemins ajoutés aux `CHEMINS` d'`enregistrer.py` par la session d'origine le 06/11.
- Écrit à l'exécution, jamais dans Git : `Saved/Mesures/distributeurs.csv`.
- Cette fiche et `TASKS/JEU-distributeurs.md`.

## Fichiers interdits (demandés à leurs propriétaires)

| Quoi | Propriétaire | Demande |
| --- | --- | --- |
| Lieu `DISTRIBUTEURS` (une grappe = un lieu sans boîte, `porteur`, `restock_s` 600, `fouille_rapide_s` 5, pas de crochetage, `nom_affiche`) ; objectif `DISTRIBUTEUR` posé aux positions de nos CSV, étiqueté du nom de sa ligne ; **E — Retirer avec la carte volée** codé dans l'objectif d'après D8 et D9 et `Distributeurs.csv` ; écran, sons et effets joués d'après nos chemins ; `Butin.csv` : `DISTRIBUTEURS_PIECES` **55 à 160** (100 %) | fouille (T06a, E14) | accord du 06/11 (type, positions lues dans nos CSV, une alarme par grappe et par visite) ; son choix A (la carte dans l'objectif) retenu le 06/11 ; montant 55 à 160 au lieu de 60 à 190 : dossier partagé, `distributeurs-demandes.md` ; **accord du 07/11** (commit ccd19947) : l'objectif lit son modèle et ses matières dans notre `Distributeurs.csv`, porte sa propre boîte de collision à la taille du modèle (blocage et touche E, pack intact), place du joueur devant à +Y ; même règle pour tous les objectifs habillés |
| Carte bancaire, petit objet (`CARTE_BANCAIRE`, 0 $, saisie, **prend un des 6 emplacements du sac** : plus de poches depuis le 07/11, GD §4) avec ses données de serveur ; retrait : 20 à 80 $ ajoutés à l'argent porté (qui ne prend pas d'emplacement) ; `duree_effet_s` 2 400 (8 h de jeu, soit 40 min réelles depuis la journée de 2 h du 06/11 au soir ; 960 avant) marque le blocage sans libérer l'emplacement ; affichage de l'emplacement | argent-sac (T06s, P2, A3) | accord du 06/11 (par `IHotPointPorteur`) ; la carte qui reste dans son emplacement une fois bloquée : réponse écrite dans le dossier partagé le 06/11 |
| `RETRAIT_CARTE_VOLEE` = 2 (signalement vide) dans `ChaleurActes.csv` ; `OnRapport{Source=CAMERA_LIEU}` pour une carte bloquée ; règle commune d'alarme (S1) | piste (T04b, A6, S1, S7) | accord du 06/11 sur tout |
| Portefeuille (carte 40 %, 100 % après un retrait) dans `Data/PNJ/ObjetsPortes.csv` ; état « retirer » de l'IA des civils (suite Marche, Alerté, Fuite, Appel, Calme de `TM2-methode-civils.md`), qui appelle notre table de places (même module Ville) ; au vol du portefeuille, au braquage ou à la fouille du corps, la carte reçoit son code d'après `CodeConnu(Civil, Voleur, bBraque)` ; cône de vue de 120° des témoins | pnj-civils (TM2) | message du 06/11 (sans Smart Objects : à jour dans le dossier partagé) |
| Braquer un civil (même règle que « menacer l'employé » du QG, 07/11 : arme braquée sur lui à 8 m au plus pendant 6 s, il donne son portefeuille et dit son code ; au distributeur, il retire pour le bandit : D17 ; puis il fuit et appelle) ; vol remarqué tout de suite, sauf en douce sans témoin (07/11) ; parfois le civil frappe ou tire ; civil tué, corps fouillé (E 4 s), `OnRapport{CORPS_TROUVE}` | pnj-civils (TM2) | décision du créateur du 06/11 au soir (`GAME_DESIGN.md` §6) ; **accord du 06/11 au soir** : repris tel quel dans `TM2-circulation-pietons.md` et `TM2-methode-civils.md` §6 (classe du civil, étapes 7-8) ; défense : 15 % des volés au départ, entre frapper et tirer selon le type, chiffres dans `Data/PNJ/` |
| Acte `BRAQUAGE_CIVIL` **10**, sorte **violence**, un seul acte par braquage réussi (pas de `VOL_CIVIL_ARRACHE` en plus ; le code donné ne compte pas ; braquage raté : aucun acte) ; `CIVIL_TUE` **10**, violence, et source `CORPS_TROUVE` (appel du civil qui voit le corps, rapport au bout de 15 s, sans cercle, une fois par corps, envoyée par pnj-civils) | piste (T04b, A7-A8, S5) | accord du 06/11 au soir (commit af2b32d), passé en « décidé » (commit c71b005) pour tout civil ou PNJ, gérant et guichetier compris ; un civil qui tire envoie `OnRapport{COUP_DE_FEU, Qui=CIVIL}` (0 s, 60 m, point chaud au voleur visé, sans chaleur) ; un civil qui frappe : aucun signalement ; décision du créateur du même soir : tout s'applique ; `GAME_DESIGN.md` §5, §6 et l.416 écrits par nous ; `JEU-COMPLET.md` l.248 et la décision 4 : demandés à la coordinatrice ; TMF l.180 et l.356 : demandés à carte-tm3 |
| `Data/VilleNeuve/Distributeurs_VilleNeuve.csv` (positions, écrit par le code de la carte) ; grappes dans `Lieux_VilleNeuve.csv` ; modèle 3D après les croquis (Q6 = A) | carte-tm3 (TM3h) | **accord du 06/11 au soir** : 3 ou 4 croquis pour le créateur, puis modèle par programme dans Blender (2 formes, écran à pictogrammes, clavier, fente, caméra, aucune marque) ; le CSV en TM3h, après la note de l'essai du créateur |
| Événement `OnRapport` (Core, demandé par la piste) ; « voir » des caméras des distributeurs (T07c) | Ibrahim, par le créateur | par la session piste et par le créateur |
| Sons (bips, refus, billets, métal forcé, alarme), parmi les sons libres de l'étude §6 | sons (TS3) | à la création de la session sons |
| Gestes « forcer un distributeur » et « retirer au distributeur » vus par les autres | personnages-joueurs (TA1) | message du 06/11 |
| Distributeurs sur leurs façades | commerces, banque | commerces : accord du 06/11 (tous ces commerces existent dans T06c ; 15 grandes surfaces, dont 3 braquables, toutes possibles ; recharges séparées) ; banque : message du 06/11 |
| Rien à l'intérieur des bâtiments | interieurs | message du 06/11 |
| Résumé des mesures (gains par minute par type) ; saisie du sac et de l'argent porté | arrestation (T10a, A17) | accord du 06/11 : nous écrivons `Saved/Mesures/distributeurs.csv` au format commun (D16) |
| `GAME_DESIGN.md` à l'étape 12 | documents | à l'étape 12 |

## Interfaces utilisées ou fournies

- **Utilisées** : l'objectif `DISTRIBUTEUR` de la fouille (Crime ; nous ne l'incluons pas) ; `IHotPointPorteur` (Core, lot demandé à Ibrahim, liste unique dans T08a) : `ModifierObjet` (carte bloquée) ; `UHotPointEvenements::OnFouille`, `OnCrime` et `OnRapport` (Core) ; horloge du serveur (`AGameStateBase::GetServerWorldTimeSeconds`) ; étiquettes des objectifs (`AActor::Tags`).
- **Fournies** :
  - `Data/Distributeurs.csv` et sa structure de ligne (module Data), lus par la fouille.
  - `UHotPointDistributeurs` (sous-système du monde, Ville, serveur) : `ReserverPlace(Civil, Distributeur)`, `CivilARetire(Civil, Distributeur)`, `LibererPlace(Civil)`, `CodeConnu(Civil, Voleur, bBraque)` (« vu », « noté » tiré à 5 %, « donné » au braquage, ou rien ; pour le vol des civils, même module) ; `EstEnService(Distributeur)` ; `RechargerTables()`.

## Les éléments

Chaque élément dit : ce que font le bandit, la police et les PNJ ; ce que voit et entend chaque joueur ; ce qui se passe si ça rate ; ses chiffres (sources : `TASKS/JEU-distributeurs.md` §8) ; sa place sur la carte ; ses liens ; ses essais. Les essais réseau tournent à 2 joueurs simulés, 50 ms par sens et 1 % de pertes.

### D1 — Le distributeur (objet de jeu)

- **Bandit** : le repère à son écran allumé ; lit « Maj + E — Forcer (5 s, alarme) » et, s'il a une carte, « E — Retirer avec la carte volée (10 s) ».
- **Police** : le voit ; E et Maj + E n'affichent rien pour un policier (le serveur refuse aussi).
- **PNJ** : les civils y retirent (D10).
- **Voit et entend** : écran par pictogrammes (en service ; hors service ; carte refusée ; code faux) : pas de mots, le jeu sera traduit (plan l.1019) ; une petite caméra au-dessus de l'écran ; bips des touches. Couleurs : ni bleu ni orange (`STYLE.md` §4) ; aucun nom de banque (`GAME_DESIGN.md` §13).
- **Si ça rate** : une ligne de position sans grappe connue → aucun objectif posé, le serveur l'écrit au journal (l'essai `.Pose` le refuse).
- **Chiffres** : 2 formes, murale et sur pied (GTA V [P2], Watch Dogs [P5]) ; pertinence réseau 150 m (comme les objectifs de la fouille, T06a E10).
- **Sur la carte** : D2. Le distributeur sur pied a une collision bloquante et fait obstacle à la navigation de la police (méthode de T06a, E13) ; il ne casse pas sous une voiture (il n'est pas dans `Cassables.csv`, TM3e).
- **Liens** : état répliqué (D16) ; caméra déclarée à la piste (D6).
- **Essais** : `HotPoint.T06d.Pose` (chaque ligne des CSV donne un objectif `DISTRIBUTEUR` répliqué et en sommeil, avec sa caméra ; rien posé par un client) ; `.Ecran` (l'écran suit l'état chez les deux joueurs) ; `.Collision` (un piéton et une voiture sont arrêtés par le distributeur sur pied ; le chemin de la police le contourne).

### D2 — Grappes et places sur la carte

- **Bandit** : trouve des distributeurs dans tous les quartiers d'habitation et de commerce, plusieurs devant la banque.
- **Police** : connaît les mêmes places.
- **PNJ** : aucun.
- **Voit et entend** : les distributeurs ; leur nom dans les appels radio (« Distributeurs de la station-service »).
- **Si ça rate** : une place sans trottoir, face à un mur ou à moins de 60 m d'une autre grappe est refusée par l'essai.
- **Chiffres** : 20 distributeurs en 14 grappes, au moins 60 m entre deux grappes (étude §8 : 9 à 11 emplacements au km² ; 1,45 par emplacement ; quart bas de Los Santos 61 m). Version 1 : 20 distributeurs en 15 grappes (agences, ci-dessous).
- **Sur la carte** :
  - **Ville neuve (J3)**, quartiers de `Data/VilleNeuve/Quartiers.csv` : banque (CENTRE, 3, façade) ; pied de la tour de la banque internationale (AFFAIRES, 2) ; tour de bureaux (AFFAIRES, 2) ; supérettes : 2 en COMMERCES (à 60 m au moins l'une de l'autre), 1 en CITE, 1 en VILLAS (1 chacune) ; station-service (COMMERCES, 1) ; 2 hypermarchés (COMMERCES, 2 chacun) ; 1 bar-tabac (celui du PORT, session commerces) ; corniche (1) ; place du VILLAGE (1) ; une petite place ou un abri couvert du quartier RESIDENTIEL (1, sur pied : les commerces n'y ont aucun bar-tabac, T06c L1, et chaque quartier d'habitation garde son distributeur ; accord avec carte-tm3 du 07/11). Tous dehors, face au trottoir, écran lisible depuis la rue. Pas de distributeur dans la zone d'activités ni aux entrepôts du port : aucun commerce ni lieu public pour les porter. **Version 1, avec les 2 agences bancaires** (oui du créateur, 06/11, session banque) : chaque agence porte **1 distributeur** en façade, en grappe à part (COMMERCES et CITE) ; la grappe du **2e hypermarché** disparaît. Total : **20 distributeurs en 15 grappes**. Pourquoi : la réserve doit rester sous la banque, donc **21 distributeurs au plus** (3 500 ÷ 160 = 21,9) : 2 agences à 2 distributeurs en plus (24) donneraient 3 840 ; la densité donne **15 emplacements au plus** (section 5), donc une grappe sort ; les hypermarchés sont la part la plus forte par rapport à GTA Online (4 sur 20, 20 %, contre 9 %) et passent à 2 sur 20 (10 %). La part des banques monte à 7 sur 20 (35 %, contre 22 % dans GTA Online), ce qui va vers la vraie ville française (presque tous les distributeurs sont aux banques, section 5). Positions : `Data/VilleNeuve/Distributeurs_VilleNeuve.csv` (colonnes `Name, grappe, porteur, forme, x_m, y_m, z_m, lacet_deg, nom_affiche`), écrit par le code de la carte (TM3h). **Livré le 07/11** (commit b1c994c, contrôles de `Tools/ville_neuve/distributeurs.py` VERTS : 60 m entre grappes, 2 m libres devant chaque écran, rien sur la chaussée, chaque quartier servi ; relu par nous : 20 lignes, 14 grappes, noms uniques, écart le plus court 126 m). Pour un MURAL, `x_m, y_m` = milieu du dos sur le mur et pivot à `z_m` + 0,79 m ; pour une BORNE, le pied ; `lacet_deg` = direction de l'écran (0 = +x d'Unreal), à tourner de −90° pour nos modèles dont l'écran regarde +Y. Porteurs : BANQUE_1, BANQUE_INTERNATIONALE_1, TOUR_BUREAUX, SUPERETTE_1, _2, _3, _5, STATION, HYPERMARCHE_1, _2, TABAC_3, ARRET_RESIDENCES, CORNICHE, PLACE_VILLAGE ; leur type (`porteur_type` de D15) se lit dans le préfixe du nom ; ARRET_RESIDENCES, CORNICHE et PLACE_VILLAGE sont des lieux publics. Pas de grappe à l'HYPERMARCHE_3 : en V1, les agences prennent la place de la grappe d'un hypermarché (ci-dessus).
  - **Quartier gris (J2)** : 2 grappes : 1 distributeur sur la façade de la supérette grise, et 2 sur pied au bord du trottoir (pour essayer la règle de la grappe).
- **Liens** : décision 1 du plan ; grappe = lieu `DISTRIBUTEURS` de la fouille, dont le `nom_affiche` sert à la piste ; aucun quartier lié au crime (`GAME_DESIGN.md` §13).
- **Essais** : `HotPoint.T06d.Places` (20 distributeurs, 14 grappes en J3 et 15 en version 1 ; écart ≥ 60 m ; chaque quartier de la liste en a au moins un ; chacun atteignable à pied depuis le trottoir ; un rayon depuis le trottoir touche l'écran) ; `plan.py` compte les nouveaux types (carte-tm3).

### D3 — Forcer (Maj + E)

- **Bandit** : face au distributeur à 2 m au plus, il maintient Maj + E **5 s** (**3,75 s** avec un pied-de-biche). Un seul joueur à la fois ; la barre est vue de tous (objectif de T06a, E7).
- **Police** : ne peut pas forcer (refus du serveur). Un policier qui voit le bandit forcer le signale et peut le plaquer (T08a).
- **PNJ** : le civil qui retire à côté s'enfuit et appelle (témoin) ; les civils qui voient le forçage aussi (TM2).
- **Voit et entend** : étincelles et métal forcé pendant le maintien, à 60 m ; à la fin, des billets jaillissent (effet local) et l'écran passe « hors service ».
- **Si ça rate** : relâché, éloigné de plus de 2 m, plaqué, mis à terre → rien n'est pris, la barre repart de zéro (Mad City), le distributeur reste en service ; l'alarme déjà partie n'est pas reprise. Sac plein → « Sac plein », rien ne démarre (T06a, `PeutRecevoir`).
- **Chiffres** : 5 s (Mad City [F27]) ; −25 % avec le pied-de-biche (TMF l.191) ; 60 m (XS-Robberies [P15]).
- **Sur la carte** : chaque distributeur.
- **Liens** : chaleur `CAMBRIOLAGE` (15) à l'alarme ; le sac rend recherché (`GAME_DESIGN.md` §8) ; ouvert 24 h sur 24 (distributeurs dehors) ; pied-de-biche (T06s, P2).
- **Essais** : `HotPoint.T06d.Forcer` (solo : 5 s, butin au sac, hors service) ; `.Forcer.PiedDeBiche` (3,75 s) ; `.Forcer.Interrompu` (relâché, éloigné, plaqué : rien de pris, en service) ; `.Forcer.UnSeul` (le 2e joueur est refusé) ; `.Forcer.Reseau` (l'autre joueur voit la barre, les effets et l'écran) ; `.Forcer.ServeurDedie` ; `.Forcer.Tricheur` (sans Maj, à 5 m, policier, hors service, deux demandes en 0,1 s : refus écrits au journal).

### D4 — Butin du forçage

- **Bandit** : reçoit **55 à 160 pièces** dans son sac, en liasses vertes (ASR 5.1).
- **Police** : saisit le sac à l'arrestation (T08a, ASR 5.8).
- **PNJ** : aucun.
- **Voit et entend** : billets comptés à la fin ; le sac grossit (T06s).
- **Si ça rate** : relâché ou dérangé avant 5 s → rien n'est pris (l'alarme sonne déjà). L'argent n'a **plus de plafond** (GD §4, 07/11) : tout le butin est pris d'un coup, il n'y a plus de distributeur « entamé ».
- **Chiffres** : 55 à 160, milieu 107,5 = 0,53 × la supérette (B-Zone [F26], étude §2) ; réserve des 20 distributeurs : 3 200 au plus, 2 150 au milieu, sous la banque (3 500 et 2 750), comme le veut le plan l.236.
- **Sur la carte** : chaque distributeur.
- **Liens** : `BUTIN_PAR_100_PIECES` (3) ; à la mise à l'abri, les pièces sont gardées (T08a) ; mesures (D16).
- **Essais** : `.Butin` (10 000 tirages : toujours entre 55 et 160, moyenne 107,5 à 2 près ; tirés sur le serveur seulement) ; `.Butin.Reseau` (les pièces n'arrivent que chez le voleur ; l'autre joueur voit le sac grossir, pas le montant) ; `.Butin.Tricheur` (un client qui demande le butin sans forçage fini est refusé) ; `.Butin.SansPlafond` (bandit qui porte déjà beaucoup d'argent : tout le butin est pris).

### D5 — Recharge par grappe

- **Bandit** : ne peut pas reforcer un distributeur vidé ; les autres distributeurs de la grappe restent forçables une fois chacun jusqu'à la recharge.
- **Police** : voit les distributeurs hors service : le lieu du coup se confirme.
- **PNJ** : un civil ne va pas à un distributeur hors service.
- **Voit et entend** : pictogramme « hors service » ; le retour en service est silencieux.
- **Si ça rate** : forçage interrompu → l'alarme est partie, la recharge de la grappe court quand même (T06a, E9 : une alarme sans fouille la lance aussi) ; le distributeur reste plein et forçable, sans nouvelle alarme jusqu'à la fin de la recharge (une visite dure jusque-là, T04b).
- **Chiffres** : **10 min** par grappe, comptées dès la première alarme ou le premier forçage fini (`GAME_DESIGN.md` §4 ; T06a, E9 ; jeux : 3 à 15 min, étude §5).
- **Sur la carte** : chaque grappe.
- **Liens** : recharge du lieu `DISTRIBUTEURS` de la fouille (une seule source de vérité) ; horloge du serveur ; pendant les tests J1/J2, l'état de recharge reste en mémoire de session ; en V1, l'heure de fin de recharge est persistée en temps universel (TR1).
- **Essais** : `.Recharge` (horloge accélérée : la grappe revient après 600 s ; les autres grappes ne changent pas) ; `.Recharge.NouveauVenu` (un joueur qui arrive à 300 s voit hors service, et la grappe revient à la même heure chez lui) ; `.Recharge.ServeurDedie` ; `.Alarme.Avorte` (forçage interrompu : une alarme, la recharge court, un 2e forçage pendant la recharge n'envoie pas d'alarme et rapporte le butin).

### D6 — Alarme et signalements du forçage

- **Bandit** : déclenche l'alarme dès le **début** du maintien, une fois par grappe et par visite ; la caméra du distributeur le filme.
- **Police** : reçoit `ALARME_LIEU` (0 s, 30 m) puis l'appel « [Alarme] Distributeurs de la station-service, il y a 20 s » ; `CAMERA_LIEU` (2 s, 10 m, toutes les 15 s tant que la caméra le voit) ; `TEMOIN` des civils (15 s, 50 m). Les policiers IA partent sur le point chaud (T04b, T07b).
- **PNJ** : les civils qui voient fuient et appellent (TM2).
- **Voit et entend** : sonnerie entendue à **100 m**, **3 min** au plus, avec une lampe rouge qui clignote (règle commune T04b S1) ; le voyant rouge de la caméra quand elle filme (T04b S7).
- **Si ça rate** : forçage interrompu → l'alarme est partie (D5).
- **Chiffres** : 100 m (GTA Online [P4]) ; 3 min et lampe (réel [P28]) ; signalements : `GAME_DESIGN.md` §5, T04b S7.
- **Sur la carte** : chaque distributeur déclare sa caméra (position, direction, champ : la place de l'utilisateur, 2 m devant l'écran) dans les CSV de positions.
- **Liens** : `OnCrime{Type=Alarme, Acte=CAMBRIOLAGE, Victime=l'objectif}` envoyé par l'objectif de T06a ; « voir » de la caméra : T07c (Ibrahim), qui envoie `OnRapport(CAMERA_LIEU)`.
- **Essais** : `.Alarme` (un seul crime `Alarme` au début du maintien ; un 2e forçage de la même grappe pendant la recharge n'en envoie pas) ; `.Alarme.Reseau` (les deux joueurs entendent l'alarme et voient la lampe) ; `.Alarme.NouveauVenu` (un joueur qui arrive pendant l'alarme l'entend pour le temps restant ; après la fin, plus rien) ; `.Camera` (chaque distributeur déclare une caméra lisible par T07c).

### D7 — La carte volée

- **Bandit** : vole un portefeuille à un civil (TM2 : en douce, E 3 s de dos ; à l'arraché, Maj + E 1 s). Le serveur tire : une carte dans **40 %** des portefeuilles, **100 %** si le civil vient de retirer (D10). Elle prend un des **6 emplacements** du sac (petit objet, GD §4 07/11 ; T06s). L'emplacement affiche « Carte bancaire — volée il y a 2 min », et « code vu » s'il l'a vu (D8).
- **Police** : la saisit à l'arrestation avec le sac (T06s).
- **PNJ** : le civil volé réagit comme à tout vol (TM2) : il le **remarque tout de suite** (décision du créateur, 06/11 au soir) et, parfois, frappe ou tire sur le voleur (D8) ; mais un vol en douce, de dos et sans témoin, n'est **pas remarqué** (décision du créateur du 07/11, `GAME_DESIGN.md` §5 et l.454) : le civil n'appelle pas. Sa carte est **bloquée** quand il appelle (question 3 = A, réponse du créateur du 06/11) (environ 15 s après le vol) ; s'il n'appelle pas (vol en douce sans témoin, téléphone volé), au bout de **8 h de jeu** (délai réel ; **40 min** réelles avec la journée de 2 h, comptées sur l'horloge du ciel `HotPointCiel`). Une carte bloquée **reste dans son emplacement** (le voleur ne le sait pas) ; elle en sort quand un distributeur l'avale ou à la mise à l'abri.
- **Voit et entend** : l'icône de la carte dans son emplacement, chez le voleur seulement.
- **Si ça rate** : 6 emplacements pris → la carte reste dans le portefeuille du civil (T06s).
- **Chiffres** : 40 % (nc-pickpocket [C21]) ; vol remarqué tout de suite (décision du 06/11 au soir, à la place des 20 s de TMF l.183), sauf en douce sans témoin (07/11) ; 15 s (`GAME_DESIGN.md` §5) ; 8 h de jeu = 40 min réelles ([C43] ; journée de 2 h, `GAME_DESIGN.md` §6 l.226) ; si Q3 = B : 8 h de jeu dans tous les cas.
- **Sur la carte** : sur les civils (TM2).
- **Liens** : tout vol sur un civil rend recherché (`GAME_DESIGN.md` §6) ; saisie (T08a) ; déconnexion : le sac suit la règle d'argent-sac ; rien à sauvegarder (une carte ne vit que quelques minutes).
- **Essais** : `.Carte.Tirage` (10 000 portefeuilles : 40 % à 1 point près ; 100 % après un retrait) ; `.Carte.Blocage` (vol remarqué : bloquée à l'appel ; vol en douce sans témoin : bloquée à 8 h de jeu ; braquage : bloquée à l'appel ; civil tué : bloquée quand le corps est trouvé ; téléphone volé : bloquée à 8 h de jeu ; avec une autre durée du jour, le délai suit l'horloge du ciel) ; `.Carte.Poche` (la carte et ses données ne partent que chez son voleur) ; `.Carte.Saisie` (arrêté : la carte disparaît).

### D8 — Le code de la carte (question 2 : **réponse du créateur, 06/11 au soir**, « tout soit possible […] comme un vrai criminel » ; `GAME_DESIGN.md` §6, « Comme un vrai criminel »)

- **Bandit** : cinq façons d'avoir le code.
  - **Le voir** : rester à **2 m** au plus derrière le civil qui retire, hors de son champ de vision (cône de **120°**), pendant ses **10 s** de retrait : « Code vu ».
  - **Le trouver noté** : dans le portefeuille volé ou sur le corps fouillé, **5 %** des cartes ont leur code noté sur un papier : « Code noté », tiré une fois par le serveur.
  - **Se le faire dire** (menacer, « négocier » ; même règle que « menacer l'employé » du QG, 07/11, GD §4) : arme braquée sur un civil à **8 m** au plus, sans touche E (chiffres lus à une seule source : parade `MENACE` de `Data/Dispositifs.csv`, fouille T06a ; même règle pour les passants et les employés, accord de pnj-civils du 07/11, `OnCivilCede`) : il lève les mains et ne bouge plus ; au bout de **6 s**, il donne son portefeuille (la carte y est 4 fois sur 10, toujours s'il vient de retirer : D7) et dit son code (« Code donné », toujours juste) ; puis il fuit et appelle. Si le bandit baisse l'arme, s'éloigne à plus de 8 m ou tire avant, le civil fuit et appelle 3 s plus tard (règle du QG). Au distributeur, on peut aussi le **forcer à retirer** (D17).
  - **Le tuer et fouiller son corps** (tranché par le créateur le 07/11, 14 h 40 : « Vrai criminel gagne » ; tout civil peut être frappé, blessé ou tué, employés compris ; `GAME_DESIGN.md` §4 et §6) : **E maintenu 4 s** à 2 m ([C45]) : le même contenu que son portefeuille (carte, code noté à 5 %). À la fin de la fouille, sur le serveur, le corps appelle `IHotPointPorteur::Ajouter` sur le bandit ; `CodeConnu(Civil, Voleur, bBraque = faux)` tire alors le code noté ; ce qui ne rentre pas reste sur le corps et disparaît avec lui ; la carte est toujours dans le portefeuille, jamais dans un sac à main (accord d'argent-sac, 06/11 au soir). Mort, il n'appelle pas ; la carte est bloquée quand un témoin trouve le corps (`CORPS_TROUVE`), sinon au bout de 8 h de jeu (40 min).
  - **Le deviner** : au distributeur, « E — Taper un code au hasard (essai 1 sur 3) » ; chaque essai est un retrait complet de 10 s.
- **Police** : par la piste (T04b, A7-A8) : `BRAQUAGE_CIVIL` **10**, violence ; `CIVIL_TUE` **10**, violence (coups et tirs en plus) ; la posture « armé » arrive avec le rapport du civil braqué (`TEMOIN`, 15 s) ; corps trouvé : `CORPS_TROUVE` (appel immédiat, rapport au bout de 15 s, sans cercle) ; civil qui tire sur le voleur : `COUP_DE_FEU` (0 s, 60 m, point chaud au visé, sans chaleur ; piste S5).
- **PNJ** : le civil qui voit un bandit à 2 m dans son champ s'inquiète, abandonne et repart (GTA V [C13]) : pas de code vu. Un vol est **remarqué tout de suite**, sauf en douce sans témoin (07/11) ; **parfois** le civil volé ou braqué **frappe** le voleur ou **sort une arme et tire** (décision du créateur ; fréquences et armes : pnj-civils ; repère : 15 % se défendent dans JP-StreetRobbery [C47]). Les civils à moins de 20 m deviennent témoins (TMF l.183).
- **Voit et entend** : « Code vu », « Code noté » ou « Code donné » sur l'emplacement de la carte ; un essai faux : bip de refus et pictogramme « code faux » ; 3 essais faux : la carte est avalée.
- **Si ça rate** : code inconnu → 3 essais à **1,9 %** chacun (**5,5 %** en tout) ; sinon la carte est avalée. Choix de jeu : un code faux n'envoie ni signalement ni chaleur (rien n'est volé). Le civil braqué appelle tout de suite : avec la question 3 = A, sa carte est bloquée environ 15 s plus tard. Le civil qui se défend peut blesser ou mettre à terre le bandit (santé, `GAME_DESIGN.md` §6).
- **Chiffres** : 2 m (`Joueur.csv`, `distance_interaction_cm`) ; 120° (cône des témoins civils, `TM2-circulation-pietons.md` l.35) ; 10 s (D10) ; 5 % ([C56]) ; 1,9 % par essai, 5,5 % en tout ([C58], date de naissance lue sur la pièce d'identité du portefeuille) ; 3 essais (réel [C38]) ; braquage : 8 m, 6 s, appel 3 s après une menace interrompue (règle « menacer l'employé » du QG, 07/11 ; elle remplace nos 15 m et E 3 s du 06/11, pris de [C45]) ; corps : E 4 s ([C45]).
- **Sur la carte** : à chaque distributeur, pendant un retrait de civil ; braquage et corps, partout où il y a des civils.
- **Liens** : D7 ; D9 ; D10 ; D17 ; session pnj-civils (mains levées, défense, corps, `OnRapport{CORPS_TROUVE}`) ; session piste (A7-A8) ; `GAME_DESIGN.md` §5 et §6 (écrits le 06/11 au soir).
- **Essais** : `.Code.Vu` (derrière à 2 m pendant 10 s : vu ; devant : pas vu, et le civil s'en va) ; `.Code.Note` (100 000 vols : 5 % à 0,3 point près) ; `.Code.Hasard` (100 000 cartes : 5,5 % à 0,3 point près ; après 3 refus, la carte quitte le sac) ; `.Code.Braque` (arme braquée à 8 m pendant 6 s : code donné, juste ; le civil appelle ; à 9 m : rien ; arme baissée à 4 s : il appelle 3 s plus tard) ; `.Code.Corps` (civil tué : corps fouillé en 4 s, même contenu que le portefeuille ; corps vu par un témoin : carte bloquée) ; `.Code.Reseau` (le code n'apparaît que chez le bandit) ; `.Code.ServeurDedie` ; `.Code.Tricheur` (un client qui dit « code vu » ou « code donné » sans avoir été là est refusé).

### D9 — Retirer avec la carte

- **Bandit** : à un distributeur en service, maintient E **10 s** : **20 à 80 $** en billets s'ajoutent à l'argent porté (la carte est consommée et libère son emplacement). Avec plusieurs cartes, sert celle dont le code est vu, sinon la plus ancienne. Au plus **10 retraits par heure** par bandit. Personne ne voit sa barre ; les autres voient le geste.
- **Police** : carte valide → la banque ne sait rien ; mais si le bandit est encore **recherché** (tout vol sur un civil le rend recherché), la caméra du distributeur le filme : `CAMERA_LIEU` toutes les 15 s (T04b S7, « voir » de T07c). Carte bloquée : le distributeur la refuse, l'avale et envoie lui-même `OnRapport(CAMERA_LIEU)` (2 s, 10 m) : « [Caméra] Carte volée refusée, distributeurs du village, il y a 2 s ».
- **PNJ** : aucun (un retrait n'a rien de visible).
- **Voit et entend** : bips, billets comptés, l'argent porté qui monte ; carte bloquée : bip de refus, pictogramme « carte refusée ».
- **Si ça rate** : relâché ou dérangé → rien, la carte reste ; distributeur hors service ou occupé → message, rien ne démarre ; 10 retraits atteints dans l'heure → « Trop de retraits ». Un retrait refusé n'envoie aucun acte de chaleur (rien n'est volé), seulement le rapport. Un retrait ne vide pas le distributeur et ne lance pas la recharge.
- **Chiffres** : 10 s (PDEV [C19]) ; 20 à 80 (échelle des passants, TMF l.189 ; règle de surveillance, étude §8) ; un seul retrait (w2f [C18]) ; 10 par heure (PDEV [C19]).
- **Sur la carte** : n'importe quel distributeur en service.
- **Liens** : chaleur `RETRAIT_CARTE_VOLEE` (2) + `BUTIN_PAR_100_PIECES`, signalement vide (T04b A6) ; saisie à l'arrestation (T08a) ; à la mise à l'abri, l'argent est gardé (T06s) ; plus on porte d'argent, plus la chaleur monte (plancher, GD §4 07/11) ; 24 h sur 24.
- **Essais** : `.Carte.Retrait` (20 à 80 $ ajoutés à l'argent porté, carte consommée, emplacement libéré, distributeur toujours en service) ; `.Carte.Refus` (carte bloquée : refusée, avalée, un rapport `CAMERA_LIEU`, aucun acte) ; `.Carte.Camera` (bandit recherché qui retire : la caméra est déclarée et visible pour T07c) ; `.Carte.Limite` (11e retrait dans l'heure refusé) ; `.Carte.Reseau` (l'autre joueur voit le geste, pas la barre ni le montant) ; `.Carte.Tricheur` (sans carte, carte d'un autre joueur, carte déjà utilisée, distributeur hors service, à 5 m : refus et journal) ; `.Carte.ServeurDedie`.

### D10 — Civils qui retirent

- **PNJ** : un civil qui passe à moins de **6 m** d'un distributeur libre et en service s'y arrête si le dernier retrait à ce distributeur date d'au moins **104 s** (la durée d'un jour de jeu ÷ 69, lue sur l'horloge du ciel) ; il réserve la place (table du serveur), retire **10 s**, puis reprend sa marche. « Libre et en service » : notre sous-système le sait par les événements de Core (forçage commencé, fini ou annulé ; retrait d'un joueur ; recharge de 600 s de la grappe). Sa carte est alors sûre (100 %). Il fuit et appelle si une arme sort ou si l'on force à côté ; il abandonne s'il voit un bandit à 2 m dans son champ (D8).
- **Bandit** : guette, voit le code (D8), vole le portefeuille (TM2), ou ne fait rien.
- **Police** : rien de spécial ; un civil continue de retirer près d'un policier.
- **Voit et entend** : le geste de retrait, les bips, les billets ; les civils viennent et repartent.
- **Si ça rate** : distributeur occupé par un joueur → le civil passe son chemin.
- **Chiffres** : 104 s (69 retraits par jour réel [C39] [P21], ramenés à la journée de jeu de 2 h : 7 200 ÷ 69 = 104,3 ; calculé depuis l'horloge du ciel, il suit tout changement de la durée du jour ; à 104 s, un seul distributeur offre 34 retraits par heure, plus de 3 fois la limite de 10 cartes par heure et par bandit) ; 10 s (même durée que le retrait du bandit) ; 6 m (`bord_m` des avenues, `Data/VilleNeuve/TypesRoutes.csv`). Le portefeuille ne grossit pas après un retrait (GTA V le triple, mais voler un civil paierait alors plus qu'un distributeur forcé : étude §3).
- **Sur la carte** : chaque distributeur dans le rayon actif des civils (60 à 250 m d'un joueur, TMF l.63).
- **Liens** : aucun civil en plus (le plafond de 60 de TM2 tient) ; jour et nuit selon la densité des civils (TM2) ; la session pnj-civils code l'état « retirer » de son IA et appelle notre table de places (même module Ville).
- **Essais** : `.Civils.Retrait` (un civil qui passe à 5 m retire 10 s puis repart ; carte 100 %) ; `.Civils.Rythme` (jamais deux retraits à moins de 104 s au même distributeur ; avec un jour de 48 min, 42 s) ; `.Civils.Inquiet` (bandit à 1 m devant : abandon) ; `.Civils.Forcage` (forçage voisin : fuite et témoin) ; `.Civils.Reseau` (le geste vu par les deux joueurs) ; `.Civils.ServeurDedie` ; `.Charge15` (D16).

### D11 — Réponse de la police

- **Police** : reçoit les appels radio (alarme, caméra, témoins, carte refusée) ; va au point chaud ; voit les distributeurs hors service ; plaque et menotte (T08a) ; saisit le sac et l'argent porté (billets, carte) ; en version 1, la prime compte le butin repris (`GAME_DESIGN.md` §5).
- **Bandit** : fuit avant les 20 s de traitement du palier 1 (`GAME_DESIGN.md` §5), ou retire discrètement une fois sa chaleur retombée.
- **PNJ** : les policiers IA suivent le central (T04b, T07b) ; aucun garde n'est posté aux distributeurs (surveillance 2 = la caméra).
- **Voit et entend** : appels radio en texte ; points chauds.
- **Si ça rate** : aucun policier humain → les policiers IA tiennent les places libres (`GAME_DESIGN.md` §3).
- **Chiffres** : ceux de la piste et de l'arrestation (T04b, T08a).
- **Sur la carte** : sans objet (la police va où le central l'envoie).
- **Liens** : piste, arrestation.
- **Essais** : `.Police.Refus` (un policier ne peut ni forcer ni retirer) ; les appels radio sont essayés par la piste (T04b) avec nos crimes et rapports.

### D12 — Ce que voient et entendent les joueurs

- **Bandit** : message E sur deux lignes (« Maj + E — Forcer (5 s, alarme) » ; « E — Retirer avec la carte volée (10 s) » ou « E — Taper un code au hasard (essai 1 sur 3) ») : l'objectif écrit les deux lignes dans le même texte, que l'affichage de T02c montre tel quel (T06a, ligne « Message E sur deux lignes ») ; barre de forçage (T06a, E7) ; emplacement du sac : carte, temps depuis le vol, « code vu » (affichage d'argent-sac).
- **Police** : appels radio ; aucun message E.
- **Tous** : barre de forçage vue de tous ; écrans à pictogrammes ; alarme à 100 m ; lampe rouge.
- **Sons** (choisis le 08/11 dans le pack fourni `Content/Interact_Sound_Effects`, d'après son catalogue ; chemins dans `Data/Distributeurs.csv`, la session sons les écoute et peut les changer) : touches du clavier = `Phone_Button_1` à `6` au hasard ; bip de carte lue = `Phone_Beep_1` ; bip de refus = `Dishwasher_Beep_2` ; billets comptés = `Paper_Flipping_1` à `3` ; forçage (60 m) = `Door_9_Force_1` à `3` et `IT_Hammer_1`, `2`. **Manquent encore** : l'alarme du distributeur (100 m) et le bruit de la bombe de peinture (D18), toujours demandés au créateur.
- **Carte de la ville** (version 1, TI1) : icône des distributeurs, grisée pendant la recharge (les jeux n'ont qu'un message texte : notre choix, lisible d'un coup d'œil) ; l'état vient de la liste des lieux, toujours envoyée (T06a, E1).
- **Si ça rate** : sans objet.
- **Liens** : T06a (barre, message), T06s (sac et emplacements), TS3 (sons), TI1.
- **Essais** : `.Interface` (policier : aucun message ; bandit sans carte : une ligne ; avec carte : deux lignes ; carte sans code : « essai 1 sur 3 ») ; photo du message à l'étape 6.

### D13 — Billets tachés d'encre (question 4)

- **Réponse A du créateur (06/11)** : pas d'encre ; **l'élément est fermé**. Les choix B et C ci-dessous restent pour mémoire.
- **Si B** : 15 % des forçages tachent les billets (CMG [F24]) : un nuage d'encre rouge sort (ni bleu ni orange, `STYLE.md` §4), le butin de ce distributeur vaut 0 (réel [F42]) ; essai `.Encre` (15 % sur 10 000 forçages, à 1 point près).
- **Si C** : la même chose, seulement sur la grappe de la banque.

### D14 — Arracher un distributeur avec une voiture (question 5)

- **Réponse A du créateur (06/11)** : en version 1, avec la brique PORTER (T06e) et les grands coups. Repères sourcés pour ce lot : accrocher le câble à la voiture 10 s et au distributeur 12,5 s ([P19]), 3 tractions au plus ([F16]) ; gain 3,5 fois un forçage dans les scripts (unp-atmrobbery 2 000 à 8 500 contre 500 à 2 500 chez Elena, [F16] [F14]), soit 190 à 560 pièces, sous l'armurerie (300 à 600, plan l.235) ; alarme et caméra comme D6. Ce lot refera son étape 1 pour la durée d'ouverture.
- **Si C** : l'élément se ferme. **Si B** : il passe en J3, après T06e.

### D15 — Modèle 3D, gestes, effets

- **Modèle** (fourni par le créateur le 07/11 : il remplace la voie Blender de la question 6 ; pas de croquis à faire) : packs `Content/ATM_Cashmachines` et `Content/ModularBank` (hors Git, comme tous les packs : Ibrahim les copie à la main). **Vérifiés au tour d'Unreal du 07/11** (carte modèle du moteur ouverte sans être enregistrée, aucun fichier des packs modifié ; mesures, textures et 31 photos dans `Saved/Claude/Distributeurs/`). Choix par lieu porteur, écrit dans `Data/Distributeurs.csv` (colonnes `porteur_type`, `forme`, `modele`) :

| Lieu porteur | Forme | Modèle | Taille (l × p × h) |
| --- | --- | --- | --- |
| Banque (CENTRE, 3) ; agences bancaires (V1) | contre la façade | `ModularBank/Models/Props/SM_Atm` (même pack que la banque) | 58 × 78 × 177 cm |
| Supérettes (4), bar-tabac du port (1), pied de la tour de la banque internationale (2) | murale, posée contre le mur sans le percer | `ATM_Cashmachines/Meshes/SM_ATM_window_03_gray`, `_03_green`, `_04_gray`, `_04_green` (variété d'une grappe à l'autre) | 100 (ou 85) × 43 × 159 cm |
| Tour de bureaux (2) ; hypermarchés (2 × 2) | sur pied | `SM_ATM_machine_02_gray`, `SM_ATM_machine_02_black` | 70 × 106 × 210 cm |
| Station-service, corniche, place du village, place du quartier résidentiel (1 chacun) | sur pied | `SM_ATM_machine_01`, `SM_ATM_machine_01_green` | 80 × 112 × 180 cm |
| Quartier gris (J2) | 1 murale, 2 sur pied | `SM_ATM_window_03_gray` ; `SM_ATM_machine_02_gray` | |

  - **Ce que montrent les mesures et les photos** : tous ont l'avant (écran) vers **+Y** ; les modèles sur pied et `SM_Atm` ont leur pivot au sol ; les muraux 03 et 04 ont le dos à y = 0 (contre le mur) et leur pivot à mi-hauteur (centre à 79 cm du sol) ; un mannequin de 1,80 m est à la bonne échelle à côté de `SM_Atm`. Les muraux `SM_ATM_window_01/02` sont **encastrés** (corps derrière la façade) : gardés pour un mur déjà percé, pas pour la ville neuve faite par programme.
  - **Collision** : une collision simple pour les modèles sur pied ; **aucune** pour `SM_ATM_window_03/04` et `SM_Atm` : l'objectif `DISTRIBUTEUR` porte sa propre boîte de collision, à la taille du modèle (aucun « resave » du pack).
  - **Textures** (exportées et regardées le 07/11) : aucun nom de banque ; mais **trois petits autocollants qui ressemblent à des logos de cartes bancaires** sur `T_ATM_machine_01_D` et `T_ATM_machine_02_D`, à **effacer** (`GAME_DESIGN.md` §13) ; des mots anglais (« CASH » en grand sur le côté de `SM_ATM_machine_01`, « CARD », « CHECK », un rond « ATM », « CANCEL / CLEAR / ENTER » sur le clavier de `SM_Atm`) : les grands mots remplacés par nos pictogrammes, les petits du clavier gardés. Méthode : nos copies retouchées de ces textures et nos instances de matière dans `Content/Distributeurs/`, branchées sur les maillages par l'objectif ; le pack reste intact. Noms des paramètres de texture à lire au prochain tour d'Unreal.
  - **Couleurs écartées** : bleu (couleur de la police, pas de grande surface bleue sur le décor, `STYLE.md` l.46) et rouge (gardé pour la lampe d'alarme, D6). **Non utilisés** : les lettres `SM_ATM_text_01_*` (le mot « ATM » en relief), les bornes `SM_Terminal_01/02` (proposées aux commerces pour l'intérieur), la poubelle et les cartes de démonstration.
- **Gestes** : bandit qui force et qui retire (TA1, personnages-joueurs) ; civil qui retire (pnj-civils, à partir des gestes de distributeur automatique du MC Sample de la bibliothèque du créateur, `am_Vend_*`, liste des ressources du 06/11).
- **Effets** (Niagara, locaux) : étincelles pendant le forçage ; billets qui jaillissent à la fin ; lampe rouge de l'alarme.
- **Demandes au créateur** (sa règle du 06/11 au soir : un seul fichier sur son bureau, « POINT CHAUD - Demandes d'assets/DEMANDES-ASSETS.txt », partie « distributeurs ») : le distributeur (voie Blender de la carte, plus 3 modèles du commerce : Modern ATM Machine 2,66 € HT, ATM Bank Terminal Prop 5,33 € HT, ATM Freestanding 7,11 € HT, Licence standard Fab) ; 5 sons, 3 propositions CC0 de freesound chacun (étude §11, [P32] à [P55]) : retrait complet, refus, billets comptés, forçage, alarme. Gestes, billets, boîtier d'alarme : déjà demandés par personnages-joueurs, pnj-civils, argent-sac et banque. **Ajout du 07/11 au soir** (« pour aller plus loin ») : pied-de-biche tenu en main (D3) et bombe de peinture noire (D18), 3 propositions chacun ; sons déjà là en partie dans le pack Narrative (clics, choc de métal) ; geste « masquer la caméra » repris de `Vendors_And_Customers` (« montrer à droite ») ; étincelles : effet « Impacts FX » demandé par casse-objets.
- **Si ça rate** : le modèle choisi a un logo → retiré avant la pose.
- **Essais** : photos des deux formes dans la ville neuve, de jour et de nuit (étape 5) ; relevé de la carte VERT (carte-tm3).

### D17 — Forcer le civil à retirer (braquage au distributeur ; décision du créateur, 06/11 au soir)

- **Bandit** : un civil braqué (D8 : arme sur lui à 8 m au plus) devant un distributeur en service : « E — Le forcer à retirer (10 s) », l'arme toujours braquée. Il retire lui-même **20 à 80 $** et les donne : ils s'ajoutent à l'argent porté. Ni carte volée ni code. Puis il fuit et appelle.
- **Police** : `BRAQUAGE_CIVIL` (10, violence) + `BUTIN_PAR_100_PIECES` ; la caméra du distributeur filme le bandit (`CAMERA_LIEU`, D11).
- **PNJ** : le civil braqué ; parfois il se défend (D8, pnj-civils) ; les civils à moins de 20 m deviennent témoins.
- **Voit et entend** : l'écran du distributeur, le bruit des billets (D15) ; les mains levées du civil.
- **Si ça rate** : le bandit s'éloigne à plus de 8 m, baisse son arme ou tire pendant les 10 s → le civil s'enfuit sans rien donner et appelle 3 s plus tard ; distributeur hors service ou vide → la ligne E n'apparaît pas.
- **Chiffres** : 20 à 80 (le plafond d'une carte, D9 : voler un civil ne doit pas payer plus qu'un distributeur forcé, plan l.235) ; 10 s (le retrait d'un civil, D10) ; un seul retrait par civil braqué. Repère réel : le voleur force la victime à retirer elle-même, plus rarement que le vol juste après un retrait ([C55]). Aucun jeu ni script trouvé ne le fait ; des serveurs RP l'interdisent entre **joueurs** ([C54]) : chez nous, la victime est toujours un PNJ.
- **Sur la carte** : chaque distributeur.
- **Liens** : D8, D9, D10, D11 ; ligne E de l'objectif `DISTRIBUTEUR`, codée par la fouille comme le retrait par carte (découpage, option A) ; geste du civil : pnj-civils.
- **Essais** : `.Force.Retrait` (civil braqué au distributeur, E 10 s : 20 à 80 $ à l'argent porté du bandit, tirés sur le serveur ; le civil appelle) ; `.Force.Rate` (bandit à 9 m ou arme baissée : rien, le civil appelle 3 s plus tard) ; `.Force.Reseau` (l'autre joueur voit le geste, pas le montant).

### D18 — Dispositifs du distributeur (règle du QG du 07/11, `GAME_DESIGN.md` §4 « Dispositifs de surveillance »)

- **Bandit** : la **caméra** du distributeur est un dispositif qu'on **neutralise** : « E — Masquer la caméra (2 s) », face au distributeur. Tant qu'elle est masquée, ni forçage ni retrait n'envoie `CAMERA_LIEU`. L'**alarme** de la grappe est un dispositif sans parade : forcer la déclenche toujours (D6).
- **Police** : un distributeur à la caméra masquée ne donne plus d'image ; elle l'apprend par l'alarme et les témoins.
- **PNJ** : un civil qui voit masquer une caméra le signale comme tout délit vu (témoin, GD §5).
- **Voit et entend** : un voile noir sur l'objectif ; pictogramme « caméra masquée » chez le bandit.
- **Si ça rate** : relâché avant 2 s → rien ; la caméra revient au bout du délai des dispositifs (hypothèse du QG : 15 min, GD §4).
- **Chiffres** : 2 s (comme « cacher son sac », TMF l.154) ; retour 15 min (GD §4, hypothèse) ; réel : des voleurs passent de la peinture noire sur la caméra avant de forcer ou d'arracher un distributeur ([C59] [C60] [C61]).
- **Sur la carte** : chaque distributeur (une caméra chacun) ; une alarme par grappe.
- **Liens** : `Data/Dispositifs.csv` (fouille, T06a) : lignes `CAMERA_DISTRIBUTEUR` (parade `MASQUER`) et `ALARME_DISTRIBUTEUR` (sans parade) ; chaleur : `DEGRADATION` **2** (délit), compté qu'on le voie ou non, signalé seulement si un témoin, une autre caméra ou un policier le voit (piste, T04b A5, commit 49a7728) ; durée du masquage : 15 min (la nôtre, d'après l'hypothèse du QG).
- **Essais** : `.Camera.Masquee` (masquée : un forçage n'envoie pas `CAMERA_LIEU` ; au bout de 15 min, elle filme de nouveau) ; `.Camera.Tricheur` (un client à 5 m ou un policier ne peut pas la masquer).

### D16 — État du monde, réseau et mesures

- **Serveur** : l'objectif de la fouille est posé, répliqué (en sommeil, réveillé à chaque changement) et rattrapé par le joueur qui arrive (T06a, E10) ; notre sous-système suit son état par les événements ; aucun son, effet ni modèle chargé sur un serveur dédié.
- **Déconnexion** : un bandit qui se déconnecte pendant un forçage ou un retrait l'arrête (rien de pris) ; son sac et son argent suivent la règle d'argent-sac.
- **Mesures** (T10a, format commun fixé par la session arrestation le 06/11) : le serveur écrit `Saved/Mesures/distributeurs.csv` (UTF-8, virgule, point décimal, une ligne d'en-tête, une ligne par événement ; jamais dans Git) : `partie` (`FApp::GetSessionId()`, `Core/Public/Misc/App.h` l.292), `temps_s` (`GetServerWorldTimeSeconds`), `joueur` (PlayerId), `evenement` (`FORCAGE`, `RETRAIT_CARTE`, `CARTE_REFUSEE`), `valeur` (pièces), `type`, `lieu` (grappe), `x_m`, `y_m`. Aucune moyenne : la session arrestation calcule les gains par minute par type.
- **Sauvegarde** : aucune persistance entre les sessions de test J1/J2 ; en V1, l'heure de fin de recharge de chaque grappe est sauvegardée (TR1, par la fouille).
- **Essais** : `.Mesures` (un forçage, un retrait et un refus écrivent chacun une ligne au bon format, sur le serveur seulement) ; `.NouveauVenu` (un joueur qui arrive voit les bons états) ; `.ServeurDedie` (aucun contenu chargé sur le serveur) ; `.Deconnexion` ; `.Charge15` (15 clients simulés, 20 distributeurs dont 5 forcés et 60 civils dont 5 qui retirent : mêmes états chez tous ; trafic réseau et temps du serveur mesurés et écrits au rapport, à comparer au budget de 85 personnages du plan, l.311).

## Critères de fin (tous obligatoires)

- [ ] Compilation `Build.bat` : code de sortie 0.
- [ ] Essais `HotPoint.T06d.*` (liste ci-dessus) tous verts : solo, réseau, serveur dédié, tricheur, nouveau venu, charge.
- [ ] Données dans `Data/Distributeurs.csv` (et `Data/Distributeurs_Quartier.csv` selon la réponse de la session d'origine) ; positions de la ville neuve dans `Distributeurs_VilleNeuve.csv` (carte-tm3).
- [ ] Preuves : photos du message E, de l'écran, des deux formes ; journal des essais.
- [ ] Essai du créateur T06d-1 (J2, quartier gris) puis T06d-2 (J3, ville neuve) : note sur 20 et une phrase.
- [ ] Revue « rien ne manque » par un agent neuf ; `GAME_DESIGN.md` à jour (session documents) ; ligne au journal ; enregistrement poussé.

## Questions au créateur (posées le 06/11, en une seule fois)

**Réponses du créateur (06/11, 22 h 30)** : « A partout » pour les questions 1, 3, 4, 5 et 6 ; question 2 : sa réponse est écrite ci-dessous.

1. **Les deux façons de voler un distributeur ?** A : forcer (bruyant) et carte volée (discret) ; B : forcer seulement ; C : carte seulement. **Recommandation : A.**
2. **Le code de la carte ?** **Réponse du créateur (06/11 au soir)** : « on s'en fou, modifié la régle on peut eléminé des pnj ou des civile faire en sorte que tout soit possible et optimisé tout ca comme un vrais criminele si il a une arme il peut le faire si il veut négosié ou lé volé il peut mais si il le vole il le pnj s'en rends comte toutes suite et meme parfois le pnj peut sortie une arme et tirer sur la persone qui veut le voler ou il peut le tapé » → tout est possible : braquer (« négocier »), voler, tuer et fouiller ; vol remarqué tout de suite, sauf en douce sans témoin (07/11) ; parfois le civil frappe ou tire (D8, D17 ; `GAME_DESIGN.md` §6).
3. **Quand la carte est-elle bloquée ?** A : quand le civil appelle (8 h de jeu s'il ne peut pas : 16 min quand la question a été posée, 40 min réelles depuis la journée de 2 h) ; B : toujours 8 h de jeu après le vol. **Recommandation : A.**
4. **L'encre sur les billets ?** A : non ; B : 15 % des forçages ; C : la banque seulement. **Recommandation : A.**
5. **Arracher un distributeur avec une voiture ?** A : oui, en version 1 ; B : oui, en J3 ; C : non. **Recommandation : A.**
6. **Le modèle 3D ?** A : fait par programme dans Blender, après 3 ou 4 croquis ; B : modèle gratuit BlendSwap à retoucher ; C : modèle Fab à 2,66 € HT, que tu achètes. **Recommandation : A.**

**Décisions générales qui bloquent ce système** (posées par la session d'origine) : décision 1 (ville neuve : D2) ; décision 5 (distributeurs en J2 : D3 à D6) ; ASR 5.3, 5.4, 5.8 (sac, poches, perte à l'arrestation : D4, D7, D9).

## Décisions prises par la session (règle du créateur du 07/11, « Décider soi-même »)

Plus aucune question en attente : les 6 questions ont leur réponse (06/11). Les choix ci-dessous, faits par la session sans demander au créateur, suivent sa méthode : un jeu apprécié ou le réel comme repère, et la cohérence avec les décisions déjà écrites. Chacun est expliqué dans l'élément cité.

| Décision | Raison | Repère |
| --- | --- | --- |
| Forcer en 5 s (Maj + E maintenu) | le seul jeu où l'on maintient une touche pour forcer un distributeur | *Mad City* (D3) |
| Butin de 55 à 160 $ | la moitié d'une supérette, et les 20 distributeurs gardent moins que la banque | serveur *B-Zone* de GTA San Andreas, rapport 0,53 (D4) |
| Recharge de 10 min par grappe, comptée pour tout le serveur | règle de `GAME_DESIGN.md` §4 ; contre le « tour de toutes les boutiques » | scripts CIT et m-Atm (10 min) ; plaintes FiveM (D5) |
| Alarme entendue à 100 m, 3 min au plus, avec une lampe rouge | portée vérifiée dans le jeu ; durée du réel | *GTA Online* ; arrêté municipal (D6) |
| Carte dans 40 % des portefeuilles, un seul retrait de 20 à 80 $, 10 retraits par heure | voler un civil ne doit pas payer plus qu'un distributeur forcé | scripts FiveM nc-pickpocket, w2f, PDEV (D7, D9) |
| Code vu par-dessus l'épaule, noté sur un papier (5 %), donné sous la menace, ou 3 essais (5,5 %) | rendre utiles les civils qui retirent ; chiffres réels | sondage britannique de 2020 ; étude de Cambridge de 2012 ; vol de dos de randol_pickpocket (D8) |
| Forcer un civil braqué à retirer pour soi | ce que font de vrais voleurs ; aucun jeu ne le fait encore | guide de police américain (D17) |
| Un civil retire toutes les 104 s à chaque distributeur | le rythme réel (69 retraits par jour), ramené à la journée de jeu de 2 h | Banque de France (D10) |
| 20 distributeurs en 14 grappes (15 en V1, avec 1 distributeur par agence) | la densité d'une vraie ville ; la réserve reste sous la banque | Los Santos de *GTA V*, centre de Nice (D2) |
| 2e bar-tabac remplacé par une place du quartier résidentiel | chaque quartier d'habitation garde un distributeur ; les commerces n'y ont aucun bar-tabac | répartition de *GTA Online* : lieux publics 14 % (D2) |
| Opposition sans appel : 8 h de jeu (40 min) | délai réel avant de faire opposition | enquête britannique de 2011 (D7) |
| Masquer la caméra du distributeur (E 2 s, 15 min) | un dispositif qu'on neutralise (règle du QG du 07/11) | de vrais voleurs peignent la caméra avant de forcer (D18) |
| Modèles : muraux 03/04 et sur pied 01/02, sans bleu ni rouge ; logos de cartes effacés | posés sans percer les murs de la ville faite par programme ; couleurs des camps et de l'alarme gardées ; aucune marque réelle | `STYLE.md` l.46 ; `GAME_DESIGN.md` §13 (D15) |

## Plan de travail (étapes 3 à 12)

1. **T06d-1 (J2)**, après T06a et T04b : données (`Distributeurs.csv`, `Distributeurs_Quartier.csv`) ; contenu de l'écran et des effets ; sous-système (suivi d'état, mesures) ; D1, D3 à D6, D11, D12 (forcer), D16 ; essais ; essai du créateur. Le forçage est codé par la fouille dans son objectif.
2. **T06d-2 (J3)**, après TM2 étape 8, T06s et TM3h : D2 (ville neuve), D7 à D10 (le retrait par carte codé par la fouille dans l'objectif, nos civils, codes et blocages), D12 (carte), D15 ; D13 fermé (pas d'encre) ; D14 en version 1 (après T06e) ; essais ; essai du créateur.
3. Revue « rien ne manque » par un agent neuf ; corrections ; clôture.

## Rapport de l'agent (10 lignes maximum)

- Fait : étude `TASKS/JEU-distributeurs.md` (4 agents de recherche, 118 pages et 24 sons sourcés) ; cette fiche ; relecture par un agent neuf (25 manques, tous corrigés) ; 6 questions au créateur ; demandes aux sessions voisines (dossier partagé, `distributeurs-demandes.md`).
- Preuve : sources de l'étude §11 ; en-têtes 5.8 relus (étude §10, vérifiés aussi par le relecteur).
- 06/11 au soir : agences de la banque fixées (D2) ; question 2 refaite après l'idée du créateur (braquer, code noté, tuer) ; 3 essais corrigés à 5,5 % (vrais codes de carte) ; lettres des questions 3 et 5 alignées sur le message au créateur (recommandation = A).
- 06/11, 22 h 30 : réponses du créateur, « A partout » ; fiche validée.
- Reste : étapes 3 à 12 (code après T06a et T04b, avec un tour d'Unreal de la coordinatrice ; croquis du modèle par carte-tm3). Partage avec la fouille réglé (son choix A) ; chemins ajoutés par la session d'origine ; cuisson de `Content/Distributeurs/` demandée.
- Risques : les montants des jeux sont gonflés (seuls les rapports servent) ; le coût des civils qui retirent est mesuré par `.Charge15`.
- Budget consommé : étapes 1 et 2, une séance.
