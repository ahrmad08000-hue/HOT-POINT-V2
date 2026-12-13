# T06c — Commerces et commerçants

| Champ | Valeur |
| --- | --- |
| Statut | **validée par le créateur** (06/11 au soir : « Oui, tout A » aux questions 1 à 8), puis **refaite pour sa décision du 06/11 à 21 h 40** (« comme un vrai criminel » : `GAME_DESIGN.md` §5, §6, §13 ; plan §4, décision 4 tranchée) : 3 questions de plus (9 à 11, `TASKS/JEU-commerces.md` §8 bis), **confiées à la session par le créateur** (« à toi de trouver un combo parfait… », 06/11 au soir) : mélange « le quartier se souvient, la police enquête » écrit dans l'étude §8 ter et dans cette fiche ; **mise d'accord du 07/11** avec les packs du créateur (`StorePropsCollection`, `Vendors_And_Customers`) et les règles du QG du 07/11 (`GAME_DESIGN.md` §4 et §6 : menacer l'employé, pharmacie lieu de soins, sac à 6 emplacements, soins, dispositifs) ; 1 question de plus au créateur (Q12, nourriture et soins), **répondue B le 07/11** (« B : plus faible ») ; contradiction « employé jamais blessé » tranchée par le créateur le 07/11 à 14 h 40 (« Vrai criminel gagne ») ; restent en attente les décisions générales 1, 2, 5, 6, 7, 8 du plan |
| Session | **commerces** (session dédiée, ordinateur d'Ahrmad) ; journal `TASKS/_JOURNAL_TM3.md` |
| Modèle | Opus 5.5 |
| Réseau | **Le serveur décide de tout** : horaires, état du commerce, réaction du gérant, contenu des caisses, prix, paiement, soin, vol à l'étalage, clients. Le client ne fait que demander (E, Maj + E). Essais : 2 joueurs simulés (50 ms par sens, 1 % de pertes), serveur dédié simulé, client tricheur refusé, joueur qui se connecte en cours de partie, joueur qui revient dans le rayon, charge à 14 joueurs |
| Étude | `TASKS/JEU-commerces.md` (jeux appréciés, réel en France, méthode UE 5.8, chiffres retenus, questions) |
| Dépend de | T06a (lieux, objectifs, sac, Maj + E, alarme : session fouille) ; T04b (signalements, `OnRapport` : session piste) ; T06s (`IHotPointBourse::Payer`, emplacements du sac : session argent-sac) ; Ibrahim, par le créateur : `OnSoin`, état « arme en main », `OnFouille`, T06b-1, messages E (T09a), T07c ; pour T06c-2 : TM2 étape 8 (civils qui marchent), TM3i-2 (intérieurs), TM3h et TM3f (positions, noms) |
| Découpage | **T06c + T06c-2** : système complet de commerces, employés, clients, horaires, achats, vols, braquages, réactions PNJ, surveillance et intégration à la ville |
| Taille | T06c : M (2 à 3 séances) ; T06c-2 : M ; T06c-3 : M (tailles de `PRODUCTION.md` §3) |
| Cohérence de conception | Le gérant, les employés et les clients sont des PNJ complets ; les réactions, le vol, le braquage, la violence, les alarmes et les liens réseau sont intégrés dans le système final, sans version grise ni prototype livrable. |

> **Résumé pour le créateur** (validé le 06/11 : « Oui, tout A »)
> 1. On entre dans les commerces pour **acheter à manger** : manger soigne (+10, +25 ou +50 : ta réponse B à la question 12, le 07/11), pour 1 à 4 $.
> 2. On peut **voler** (à l'étalage, à la caisse, au coffre la nuit) ou **braquer le gérant arme au poing** : il lève les mains et remplit le sac en 20 s.
> 3. **Gérants et gérantes** peuvent être frappés ou tués (ta décision du 06/11 au soir) ; parfois ils frappent, ou sortent un pistolet et tirent. **On voit avant d'entrer** s'il est armé (un étui derrière le comptoir) ou filmé (un autocollant) ; un commerce braqué s'arme pendant 1 h.
> 4. **Gérant tué** : dès qu'on trouve le corps, scène de crime, puis un proche reprend, armé. Frappé, le gérant appuie sur son bouton : tuer n'est jamais silencieux. La police peut lire l'**enregistreur** de la caméra (la voiture du bandit) ; le bandit peut le casser avant. En version 1, le commerçant reconnaît une tenue signalée ; si le signalement dit « commerçant tué », il refuse aussi de servir : la **marque du boucher**. Les otages transportés et les boucliers humains sont autorisés ; règles à concevoir.
> 5. Les commerces ont leurs **horaires** ; la nuit, une supérette, la station et le drive restent ouverts.
> 6. Les commerces, employés, clients et interactions sont construits directement pour la ville et le contenu finaux ; les tâches distinctes sont des lots techniques d'intégration, pas des versions grisées ou simplifiées.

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

## Tableau de suivi (règle `TASKS/_CYCLE_COMPLET.md`)

Légende : ✅ fait (preuve) ; ⏳ en cours ; ❓ question posée au créateur le 06/11, ou proposition qui attend l'accord d'une autre session (« ❓ piste ») ; · pas commencé. **Q1 à Q8** = questions de `JEU-commerces.md` §8 (8.1 à 8.8), **toutes répondues A par le créateur le 06/11** ; **Q9 à Q11** = questions de `JEU-commerces.md` §8 bis (riposte, gérant tué, otages), posées le 06/11 au soir, **confiées à la session par le créateur** et tranchées par le mélange de l'étude §8 ter (« mélange du 06/11 ») ; **D** = décision générale du plan (`JEU-COMPLET.md` §7) ; **T04b-Q2** = question de la piste (s'approcher du témoin coupe-t-il l'appel ?) ; **T06s-4** = décision n° 4 de l'argent-sac (les poches) : **sans objet depuis le QG du 07/11** (plus de poches, un sac à 6 emplacements) ; **Q12** = nourriture et soins (posée le 07/11, **répondue B** : la nourriture soigne moins que les soins) ; la contradiction « l'employé ne peut pas être blessé » (QG) contre « comme un vrai criminel » est **tranchée par le créateur le 07/11 à 14 h 40 : « Vrai criminel gagne »** (`GAME_DESIGN.md` §4, commit 329b13f) ; **Employés en version complète** : le QG les mettait en version 1 (ancienne note de découpage abandonnée) ; **réponse du créateur du 07/11 : « B »** (transmise par la coordinatrice ; `GAME_DESIGN.md` §4, commit 74ed8de : « tu pourras braquer un bar-tabac dès ton prochain essai ») : le gérant et les employés sont présents dans tous les commerces concernés de la V1 complète. Étapes : 1 se renseigner, 2 fiche, 3 données, 4 serveur, 5 contenu, 6 interface, 7 deux camps et PNJ, 8 liens, 9 essais automatiques, 10 essai du créateur, 11 revue « rien ne manque », 12 clôture. Preuve de l'étape 1 : `TASKS/JEU-commerces.md` ; étape 2 : cette fiche, relue par un agent neuf le 06/11 (25 manques, tous corrigés). Étape 3 en cours (06/11) : `Data/Commerces.csv` et `Data/Nourriture.csv` écrits (colonnes de la riposte et du mélange ajoutées le 06/11 au soir) ; les lignes de `Lieux.csv`, `TypesLieux.csv` et `Butin.csv` sont écrites par la fouille à son étape 3.

| Élément | Périmètre V1 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| L1 Bar-tabac | V1 complète | ✅ | ❓ D5 | ⏳ | · | · | · | · | · | · | · | · | · |
| L2 Café | V1 complète | ✅ | ❓ D5 | ⏳ | · | · | · | · | · | · | · | · | · |
| L3 Supérette ouverte | V1 complète | ✅ | ❓ D6 | ⏳ | · | · | · | · | · | · | · | · | · |
| L4 Boulangerie | V1 complète | ✅ | ❓ D8 | ⏳ | · | · | · | · | · | · | · | · | · |
| L5 Snack | V1 complète | ✅ | ❓ D8 | ⏳ | · | · | · | · | · | · | · | · | · |
| L6 Pharmacie (lieu de soins du QG) | V1 complète | ✅ | ✅ (QG 07/11 ; mélange du 06/11) | ⏳ | · | · | · | · | · | · | · | · | · |
| L7 Station-service (boutique) | V1 complète | ✅ | ✅ (réponses du 06/11) | ⏳ | · | · | · | · | · | · | · | · | · |
| L8 Restaurant rapide (drive) | V1 complète | ✅ | ✅ (réponses du 06/11) | ⏳ | · | · | · | · | · | · | · | · | · |
| L9 Grandes surfaces braquables | V1 complète | ✅ | ❓ D7 | ⏳ | · | · | · | · | · | · | · | · | · |
| L10 Vitrines des îlots | V1 complète | ✅ | ✅ (carte vivante validée) | ⏳ | · | · | · | · | · | · | · | · | · |
| L11 Armurerie ouverte | V1 complète | ✅ | ❓ D6 | ⏳ | · | · | · | · | · | · | · | · | · |
| A1 Acheter à manger | V1 complète | ✅ | ✅ (Q12 = B, 07/11) | ⏳ | · | · | · | · | · | · | · | · | · |
| A2 Manger et porter | V1 complète | ✅ | ✅ (Q12 = B, 07/11) | ⏳ | · | · | · | · | · | · | · | · | · |
| A3 Vol à l'étalage | V1 complète | ✅ | ❓ T04b-Q2 | ⏳ | · | · | · | · | · | · | · | · | · |
| A4 Voler, commerce ouvert, sans braquer | V1 complète | ✅ | ❓ T04b-Q2 | ⏳ | · | · | · | · | · | · | · | · | · |
| A5 Cambrioler, commerce fermé | V1 complète | ✅ | ❓ D6 | ⏳ | · | · | · | · | · | · | · | · | · |
| A6 Braquer le gérant arme au poing | V1 complète | ✅ | ✅ (mélange du 06/11) | ⏳ | · | · | · | · | · | · | · | · | · |
| A7 Frapper ou tuer le gérant | V1 complète | ✅ | ✅ (créateur, 07/11 : « Vrai criminel gagne ») | ⏳ | · | · | · | · | · | · | · | · | · |
| A8 « À terre ! » | V1 complète | ✅ | ✅ (mélange du 06/11) | ⏳ | · | · | · | · | · | · | · | · | · |
| A9 Menacer l'employé (QG 07/11) | V1 complète | ✅ | ✅ (QG ; fouille E22 ; créateur 07/11 : un braquage) | ⏳ | · | · | · | · | · | · | · | · | · |
| P1 Gérant ou gérante | V1 complète | ✅ | ❓ T04b-Q2 ; jeu complet confirmé (créateur, 07/11 : « B ») | ⏳ | · | · | · | · | · | · | · | · | · |
| P2 Serveur ou serveuse de terrasse | V1 complète | ✅ | ✅ (réponses du 06/11) | ⏳ | · | · | · | · | · | · | · | · | · |
| P3 Clients | V1 complète | ✅ | ✅ (réponses du 06/11) | ⏳ | · | · | · | · | · | · | · | · | · |
| P4 Policier IA posté (grandes surfaces) | V1 complète | ✅ | ❓ D7 | ⏳ | · | · | · | · | · | · | · | · | · |
| P5 La brique « gérant » pour les autres lieux | V1 complète | ✅ | ✅ | ⏳ | · | · | · | · | · | · | · | · | · |
| P6 Tenue signalée reconnue, et marque du boucher | V1 complète | ✅ | ✅ (Q7 ; piste A8 ; créateur 07/11) | ⏳ | · | · | · | · | · | · | · | · | · |
| O1 Caisse | V1 complète | ✅ | ❓ D6 | ⏳ | · | · | · | · | · | · | · | · | · |
| O2 Coffre du bureau | V1 complète | ✅ | ❓ D6 | ⏳ | · | · | · | · | · | · | · | · | · |
| O3 Stock de cartouches | V1 complète | ✅ | ✅ (réponses du 06/11) | ⏳ | · | · | · | · | · | · | · | · | · |
| O4 Bouton d'alarme | V1 complète | ✅ | ✅ (réponses du 06/11) | ⏳ | · | · | · | · | · | · | · | · | · |
| O5 Rideau de fer et panneau | V1 complète | ✅ | ❓ D6 | ⏳ | · | · | · | · | · | · | · | · | · |
| O6 Portes (entrée, service) | V1 complète | ✅ | ❓ D8 | ⏳ | · | · | · | · | · | · | · | · | · |
| O7 Présentoirs et aliments | V1 complète | ✅ | ✅ (réponses du 06/11) | ⏳ | · | · | · | · | · | · | · | · | · |
| O8 Caméra du commerce | V1 complète | ✅ | ✅ | ⏳ | · | · | · | · | · | · | · | · | · |
| O9 Enseigne et nom affiché | V1 complète | ✅ | ✅ | ⏳ | · | · | · | · | · | · | · | · | · |
| O10 Portique antivol | V1 complète | ✅ | ✅ (réponses du 06/11) | ⏳ | · | · | · | · | · | · | · | · | · |
| O11 Arme du gérant, étui visible et couvertures | V1 complète | ✅ | ✅ (mélange du 06/11) | ⏳ | · | · | · | · | · | · | · | · | · |
| O12 Enregistreur de la caméra | V1 complète | ✅ | ✅ (piste S21 ; intérieurs) | ⏳ | · | · | · | · | · | · | · | · | · |
| S1 Horaires | V1 complète | ✅ | ❓ D1 D6 | ⏳ | · | · | · | · | · | · | · | · | · |
| S2 État, fermeture, rattrapage | V1 complète | ✅ | ✅ (mélange du 06/11) | ⏳ | · | · | · | · | · | · | · | · | · |
| S3 Présence et coût des PNJ | V1 complète | ✅ | ✅ | ⏳ | · | · | · | · | · | · | · | · | · |
| S4 Signalements et chaleur | V1 complète | ✅ | ❓ T04b-Q2 | ⏳ | · | · | · | · | · | · | · | · | · |
| S5 Sons | V1 complète | ✅ | ✅ | ⏳ | · | · | · | · | · | · | · | · | · |
| S6 Interface | V1 complète | ✅ | ❓ D2 | ⏳ | · | · | · | · | · | · | · | · | · |
| S7 Répliques | V1 complète | ✅ | ✅ | ⏳ | · | · | · | · | · | · | · | · | · |
| S8 Croquis avant les visuels | V1 complète | ✅ | ✅ | ⏳ | · | · | · | · | · | · | · | · | · |
| S9 Gérant tué : scène de crime, un proche reprend | V1 complète | ✅ | ✅ (créateur, 07/11 : « Vrai criminel gagne ») | ⏳ | · | · | · | · | · | · | · | · | · |

## Objectif

Le créateur, le 06/11, mot pour mot : « Il faut des PNJ qui gèrent des bars ou des bars-tabacs, afin qu'ils soient cambriolés » ; « on pourrait rentrer et voler ou acheter à manger des vrais ».

À la fin du système : un joueur entre dans un vrai commerce, achète à manger pour se soigner, ou vole (à l'étalage, à la caisse quand c'est ouvert, au coffre quand c'est fermé), ou braque le gérant arme au poing. Un gérant ou une gérante vit au comptoir, avec ses horaires et ses clients ; il peut être volé, braqué, frappé ou tué, et parfois il riposte (décision du créateur du 06/11 au soir). La police apprend chaque vol par un signalement.

## Ce qui existe déjà

- **Règle des modules** (`ARCHITECTURE.md` §2, point 4) : un module ne dépend que de Core et Data, parle aux autres par les événements de Core, et se sert de ce que les autres **exposent** (interface de la touche E de Player ; heure du jeu de VilleNeuve). Les commerces n'appellent donc ni les objectifs (Crime), ni la santé (Weapons), ni l'argent directement.
- **Touche E vérifiée par le serveur** : `Source/HotPoint/Player/HotPointInteractif.h` l.15-42 ; `HotPointPersonnage.cpp` (lignes revues le 07/11 : la portée et le regard se mesurent depuis la caméra, `Camera->GetComponentLocation()` et `GetViewRotation()`, l.410-411 ; l'action longue s'arrête l.271-292). En voiture, toute interaction est refusée. **Maj + E n'arrive pas encore au serveur** (T06a s'en charge).
- **Crime et chaleur** : `OnCrime` (`Core/HotPointEvenements.h` l.53), `FHotPointCrime` avec `Lieu` et `Acte` (`Core/HotPointTypes.h` l.38-65) ; `ChaleurActes.csv`.
- **Arme sortie** : `OnObjetIllegalSorti`, seulement au changement d'arme et seulement dehors (`Weapons/HotPointArmes.cpp` l.294-307) ; aucun état « arme en main » dans l'état du joueur (`Core/HotPointEtatJoueur.h` l.17-47). Dans le code, le couteau en main vaut une arme rangée (l.294).
- **Santé** : aucune fonction de soin (`Weapons/HotPointSante.h` l.40-53). Les coups et les balles ne passent que par le composant de santé (`HotPointArmes.cpp` l.472-476, l.603-607) : depuis la décision du 06/11 au soir, la classe de civil de TM2 (gérants compris) aura une santé, et la mort remplace « à terre » pour un PNJ (règle commune des civils, session pnj-civils).
- **Horloge** : `AHotPointCiel::HeureActuelle()` (ville neuve seulement ; repart à 19 h 30 à chaque démarrage, `HotPointCiel.cpp` l.227-228 ; `ForcerHeure` l.302-310).
- **Ce que préparent les autres sessions** : la fouille (T06a) pose les lieux et leurs objectifs, avec leur butin **par objectif**, l'alarme du lieu (sonnerie calculée entendue à 100 m, 180 s, lampe rouge), la recharge et la plaque « VIDÉ — réassort dans N min » ; la piste (T04b) reçoit les témoins par `OnRapport` ; l'argent-sac (T06s) fournit `IHotPointBourse::Payer`, les emplacements du sac et `Data/Sac.csv` (`NOURRITURE`, `CARTOUCHES`). Rien de tout cela n'est encore codé.
- **Données de la carte** : 6 supérettes et 3 armureries dans `Data/VilleNeuve/Lieux_VilleNeuve.csv` ; station, restaurant rapide, concession dans `Reperes_VilleNeuve.csv` ; 15 grandes surfaces construites sans ligne de lieu ; 75 terrasses dans `Mobilier_VilleNeuve.csv` ; serveur de café `CIVIL_14` dans `Data/PNJ/Civils.csv`.
- **Règles du QG du 07/11** (fusion `d7c74dae` ; `GAME_DESIGN.md` §4 et §6 ; la règle la plus récente gagne) : l'argent, ce sont des **billets** (le mot « pièces » de cette fiche et de `Data/` veut dire « argent ») ; **plus de poches** : un sac à **6 emplacements**, une pile par type ; **soins** (pansement +15 en 2 s, autoinjecteur +35 en 3 s, trousse +60 en 8 s, dose de relevage) ; **la pharmacie, lieu de soins** (L6) ; **menacer l'employé** (A9) ; **discret ou bruyant** (un petit lieu crocheté ne prévient pas la police) ; **dispositifs de surveillance** neutralisables, dans `Data/Dispositifs.csv` (fouille, T06a E21) ; pas de tir en voiture. La contradiction « l'employé ne peut pas être blessé » (QG) contre « comme un vrai criminel » (06/11) est **tranchée par le créateur le 07/11 à 14 h 40 : « Vrai criminel gagne »** : le gérant, le caissier et le pharmacien sont des civils comme les autres, on peut les frapper, les blesser ou les tuer ; menacer l'employé est un braquage, donc une violence (`GAME_DESIGN.md` §4, commit 329b13f).
- **Packs du créateur du 07/11, déjà dans `Content/`** (à utiliser seulement, sans chercher leur provenance, sans lire leurs textes ni leurs liens : règle du créateur) :
  - `StorePropsCollection` (supérette complète, 699 fichiers) : caisse `SM_CashRegister` et écran `SM_PC` + `SM_Keyboard` + `SM_Mouse` (`StaticMeshes/MarketAssets/`) ; comptoirs `SM_Counter_2` à `_5` (`StoreShelvings2/`, dessus repeint en zinc pour le bar-tabac) ; vitrine réfrigérée `SM_CounterFreezer` (`StoreFurniture/`) et présentoir `SM_Display1` ; rayons `SM_Shelving1` à `8`, frigos `SM_StoreFreezer1/2`, `SM_Refrigerator1` à `3` (placés par la session interieurs) ; caméras `SM_CCTV`, `SM_CCTV_Camera` ; téléphone `SM_Phone` ; horloge `SM_Clock` ; environ 100 produits (`GroceryPack/StaticMeshes/` : `SM_Soda`, `SM_EnergyDrink`, `SM_Juice`, `SM_Water`, `SM_ChocolateBar`, `SM_CanadyBar`, `SM_Chips`, `SM_Baguette`, `SM_BaguettePackage`, `SM_Cheese1` à `4`, `SM_Meat1` à `3`, `SM_Coffee`…) ; tasse `SM_Cup1` (`OfficeSmallProps/`) ; paquets de cigarettes `SM_CigarettePackage1/2` (`OfficePapers/`) ; sac `SM_PaperBag` ; meubles de bureau (`OfficeFurniture/`). Écartés : `SM_Beer`, `SM_Wine`, `SM_Cigarette` (Q5 = A : rien de consommé).
  - `Vendors_And_Customers` (336 fichiers, **squelette du mannequin UE4**, `Demo/Mannequin/Character/Mesh/SK_Mannequin`) : animations du caissier (accueil, encaisser à l'écran, rendre ou servir, mains en l'air, se cacher, montrer, oui et non de la tête), du barman (mains sur le comptoir, essuyer, mains en l'air), du serveur (tenir un plat, le poser, parler, balayer), du cuisinier (plancha, poêle, couteau, vaisselle), des clients (regarder les rayons, assis : manger, boire une tasse, avoir peur ; accoudé au comptoir ; mains en l'air) ; objets : comptoir de caisse `StaticMesh_CashierCounter`, comptoir de bar `StaticMesh_Bar_Table`, tabourets, chaises et tables, part de pizza et burger (avec leur version tenue en main), assiette, couverts. Écartés (Q5 = A) : toutes les animations à la bière, au shaker et d'ivresse. Reciblage sur Manny : méthode en P1.
  - **Ces packs sont hors Git** (`.gitignore` : copiés à la main chez Ibrahim, comme les autres packs) : le code ne s'y fie pas aveuglément : un modèle introuvable est remplacé par une forme simple du moteur, avec une ligne au journal du serveur (essai `.Tables`). On ne cuit que les sous-dossiers utilisés (O7), jamais la carte de démonstration ni les animations du mannequin UE4.
  - **Packs du 08/11** (catalogues : `Saved/Claude/Ressources/Packs_0811/`) : `Crime_Scenes` (ruban de police `SM_Police_Line_1`, `_2m`, `_3m`, `_lying` et poteau `SM_Column` dans `Meshes/Misc/Police_Line/` ; cône de preuve `SM_Evidence_Cone` ; silhouettes à la craie `M_Chalk_Bodie_1` à `_15`, décalques) pour la scène de crime (S9) ; `Interact_Sound_Effects` (sons déjà en Sound Cue, `/Game/Interact_Sound_Effects/<Famille>/CUE/` : portes `Door_N_Open/Close`, petit tiroir `Stove_Small_Drawer_1_Cue`, bip `Computer_Button_Cue`, prendre un objet `CATI_Interact_*`, bouchée `Chewing_*`, gorgée `Drinking_*`, vaisselle `Dishes_*`) pour S5 et A2. Écartés : les cadavres habillés (nos corps sont ceux des civils, règle des corps).
  - `ModernGunsBundle` (déjà là) : l'étui d'arme `SM_Pistol_GunCase` et son couvercle `SM_Pistol_GunCase_Lid` (`InfimaGames/ModernGunsBundle/ModernPistol/Meshes/`), pour O11.
  - Le fichier des demandes du bureau a été trié le 07/11 par la coordinatrice : caisse, comptoirs, nourriture, gestes (mains en l'air, remplir le sac, se cacher, encaisser, servir), étui et enregistreur sont couverts ; **restent à fournir** (tri de la session ressources du 07/11 au soir : croissant, four de boulangerie et friteuse du snack sont demandés une seule fois, dans les demandes « Viennoiseries » et « Cuisine professionnelle » de la session interieurs) : croissant, sandwich jambon-beurre (à assembler depuis `SM_Baguette` et `SM_Meat1` à `3`, sinon à fournir), four de boulangerie, broche et friteuse du snack, enseigne de pharmacie, geste « appuyer sous le comptoir » (le geste `Cashier_FlatSceen_Inputs_Single` peut servir en attendant), ruban de scène de crime, bougies d'hommage (les fleurs : `SM_Planter1` à `10` et `SM_Pot1` à `15` de `StorePropsCollection/StaticMeshes/Plants`).
- **Objets disponibles avant le 07/11** (session ressources, liste fine reçue le 06/11 : `commerces-objets.md` du dossier de notes partagées des sessions, 885 lignes, chaque ligne revérifiée ; vue d'ensemble : `Saved/Claude/Ressources/interieurs.md` §1.1 à §1.7) :
  - **déjà dans le projet** (`Content/CityStreets`) : canettes `SM_DrinkCan_1` à `_10`, gobelets `SM_CoffeeCup01` à `04` et `SM_SodaCup01` à `04`, bouteilles `SM_Bottle_01` à `_04` sans étiquette, `SM_Snack_1` à `_7` (textures à repeindre ; effacer la marque réelle des chips), rideaux `SM_Commercial_Shutters_3m/4m/6m`, caméras `SM_DomeCam`, `SM_Intercom` ; zinc : nouvelle instance de matière sur la texture peinte `T_Zinc` (l'instance `MI_VN_T_Zinc` de la carte porte une ardoise) ;
  - **gratuits** : croissant Poly Haven (CC0), Sandwich 2 (CC BY), jambon-beurre à composer (Baguette Megascans + Slice of Ham CC0), comptoir Ferme Bleue Bar, caisses Cash register (Wnsz) et Gas & Dash FREE (sans le pick-up), coffre Megascans, rideau `rollershutter_door` (Poly Haven, CC0), Cigarette Packs PropHaus ; gestes : Motifect (`pull_open_drawer`, `put_down_object_table`, `drink_from_cup`, `eat_with_fork`, `wash_hands`), Run like hell et Game Animation Sample (fuir, s'accroupir), à recibler sur le mannequin UE5 ;
  - **payants conseillés le 06/11** : **devenus inutiles avec les packs du 07/11**, sauf Cafe and Bakery Simulator Kit 6,22 € (vitrine et four de boulangerie) et Digital Safe 1,77 € (coffre : à la fouille) ; GRO Glass Counter, Cash Register (Jacob Hartin), Shopkeeper Animation, Supermarket Animations et Eat Animation Pack ne sont plus proposés ;
  - **packs du créateur** (à utiliser seulement, sans chercher leur provenance : règle du créateur) : le **bouton d'alarme** `SM_ButtonEmergency` et `SM_ButtonEmergencyA`, `SM_CoffeeToGo`, `SM_PaperCup(s)`, `SM_CoffeeMaker`, `SM_BottleWaterA` à `E`, `SM_PaperBag` et la porte blindée `BP_DoorSteel` (arrière-boutique) du pack QAPoliceStation (`Content/QAPoliceStation`, importé par la session commissariat) ; `SM_PizzaBox01` de City Streets (sessions ressources et coordinatrice, 06/11) ;
  - **introuvables, à faire nous-mêmes** (Blender ou poses Control Rig, méthode des civils) : comptoir en zinc, comptoir et présentoir mural de tabac à la française, billets inventés, rideau animé ; gestes « appuyer sur le bouton sous le comptoir », « rendre la monnaie », « tirer une bière » ; présentoir de jeux à gratter : non retenu (étude §5) ;
  - **rien n'est acheté ni téléchargé sans le « oui » du créateur** (nom, site, taille) : la session ressources lui présente les achats avant T06c-2 (étape 5) ; en jeu complet, tout est dans l'environnement final et n'a besoin de rien.

## Règles communes à tous les éléments

1. **Le serveur décide.** Le client envoie seulement « E (ou Maj + E) sur cette cible ». Le serveur refait toutes les vérifications. Un refus ne change rien et s'écrit au journal du serveur.
2. **Comme un vrai criminel** (décision du créateur du 06/11 au soir) : le gérant, le serveur de terrasse et les clients peuvent être volés, braqués arme au poing, frappés ou tués. Braquer, frapper ou tuer est une **violence** (`GAME_DESIGN.md` §5). Santé, mort et corps : règle commune des civils (session pnj-civils ; corps retiré après 180 s, hors de la vue). **Parfois le gérant riposte** : il frappe, ou sort un pistolet et tire (A6, A7, chances de la partie 8 bis de l'étude). Les clients suivent les règles de riposte des civils (session pnj-civils). **Confirmé par le créateur le 07/11 à 14 h 40** (« Vrai criminel gagne », contre la phrase du QG « l'employé ne peut pas être blessé ») : le gérant, le caissier et le pharmacien se frappent, se blessent ou se tuent comme tout civil.
3. **Chaque réaction est un signalement** de la piste : alarme du lieu (`ALARME_LIEU`), témoin (`TEMOIN` par `OnRapport`), caméra (`CAMERA_LIEU`). Un témoin ou une caméra ne signale que le bandit qu'il voit (règle de la piste).
4. **Un seul joueur à la fois** sur un objectif (T06a ; plaintes des serveurs FiveM [B44]).
5. **Tout vol remarqué rend recherché** (décision du créateur du 06/11 ; `GAME_DESIGN.md` §6, 07/11 : « un vol en douce, de dos et sans aucun témoin, n'est pas remarqué »).
6. **Ce qu'on montre** : marques réelles ou fictives autorisées ; café, soda, sandwich ; le tabac seulement en cartouches sans marque derrière le comptoir ; alcool et cigarettes : **rien de consommé ni de marque** (Q5 = A : des cafés). Les drogues et médicaments, réels ou fictifs, peuvent être représentés dans les commerces et le gameplay. Noms par l'atelier « noms ».
7. **Diversité** : chaque modèle de commerçant est une personne fixe (peau, âge, corpulence), faite d'un seul bloc comme les civils (`TASKS/TM2-methode-civils.md`) ; la diversité vient de l'**ensemble** des modèles (hommes et femmes, peaux et âges choisis pour couvrir la palette commune, Q8) ; chaque commerce tire un modèle au hasard parmi ceux de sa tenue ; rien n'est lié à un quartier.
8. **Sauvegarde** : chaque élément précise les données persistantes, leur autorité serveur, la transaction de fin de partie et la restauration après reconnexion ou redémarrage.
9. **Une visite** = de la première attaque d'un lieu jusqu'à la fin de sa recharge (T06a E9, T04b). Pendant une visite, le gérant ne sonne l'alarme **qu'une fois** et n'appelle **qu'une fois** ; la riposte est tirée **une fois par braquage ou par attaque** qu'il voit.
10. **Un vol vu est remarqué tout de suite** par le volé (décision du 06/11 au soir) ; **un vol en douce, sans aucun témoin, ne l'est pas** (`GAME_DESIGN.md` §6, 07/11). Le gérant voit avec la vue des civils (cône et ligne de vue, règle de la session pnj-civils) : de son comptoir, il voit presque tout un petit commerce, mais pas derrière un rayon ni dans son dos ; la caméra (O8) et les clients sont d'autres témoins. Un vol que personne n'a vu ne rend pas recherché.
11. **Seuls les bandits** braquent, crient « À terre ! » ou font réagir le gérant : un policier arme en main ne le fait ni fuir ni lever les mains, et ne peut ni braquer ni crier « À terre ! » (le serveur vérifie le camp, `AHotPointEtatJoueur::GetEquipe`, `Core/HotPointEtatJoueur.h` l.25). Le gérant ne riposte jamais contre un policier (règle des civils, accord TM2 et T08a).
12. **Tout se voit des deux côtés** (mélange de l'étude §8 ter) : étui plein ou vide, autocollant de la caméra, enregistreur intact ou cassé, tenue signalée (version 1 : icône de la piste), icône de téléphone d'un témoin. **Un PNJ ne sait que ce qu'il a vu ou ce qu'un signalement a diffusé** (`GAME_DESIGN.md` §5 : « jamais rien par magie ») ; un commerçant ne sait pas qu'un client est recherché (Q3 = A). Aucune mémoire cachée des PNJ : c'est le reproche des joueurs à Kingdom Come II [I13].

**Liens communs** (valables pour chaque élément ci-dessous, sauf mention) : chaleur et recherché par `OnCrime` (piste) ; butin dans le sac (argent-sac), saisi à l'arrestation (arrestation) ; recharge de 10 min du lieu (fouille, T06a E9) ; heure du jeu (S1) ; sauvegarde TR1 : la fin de recharge et l'état « fermé après fuite », en temps universel.

## Les éléments

Pour chaque lieu (L) et chaque action (A) : **Bandit**, **Police**, **PNJ**, **On voit, on entend**, **Si ça rate**, **Chiffres** (sources : étude §7), **Carte**, **Liens** (en plus des liens communs), **Essais**. Pour les PNJ (P), les objets (O) et les systèmes (S) : les rubriques qui ont un sens pour eux ; le reste est dit dans le lieu ou l'action qui s'en sert.

### L1 — Bar-tabac (`TABAC`)

- **Bandit** : achète à manger ; vole à l'étalage ; ouvert : caisse sous les yeux du buraliste (A4) ; fermé : porte, coffre du bureau, stock de cartouches (A5).
- **Police** : appel radio (« [Alarme] Bar-tabac du Port, il y a 20 s ») ; peut s'attabler et se faire servir (Q4).
- **PNJ** : buraliste (P1) ; serveur ou serveuse de terrasse (P2, jeu complet) ; 0 à 2 clients (P3, jeu complet).
- **On voit, on entend** : enseigne inventée, terrasse, comptoir, présentoir de tabac sans marque, caméra et autocollant « vidéoprotection » (O8), étui derrière le comptoir (O11) ; carillon de la porte ; panneau d'horaires.
- **Si ça rate** : forçage lâché : rien pris, l'alarme est partie (T06a). Arrêté avec des cartouches : saisies.
- **Chiffres** : 4 (Q6) ; caisse 40-120, coffre 40-120, stock 10 à 30 cartouches de 9 pièces (170 à 510 en tout, moyenne 340, sous l'armurerie) ; caméra (surveillance 2) ; gérant **armé au départ** (O11 ; cible n° 1 des braquages en France [Rr8]) ; 7 h-20 h.
- **Carte** : posés par la session carte le 07/11 (commit b1c994c : `LieuxPlan.csv`, `Lieux_VilleNeuve.csv`, colonne `nom_affiche`) : `TABAC_1` au Centre, `TABAC_2` à la Cité, `TABAC_3` au Port, `TABAC_4` au Village (12 × 9 m) ; enseigne « TABAC » ; terrasses hors du centre : lot 2 de la carte.
- **Liens** : cartouches = objet `CARTOUCHES` du sac, comptées en pièces à la mise à l'abri (argent-sac).
- **Essais** : `.Pose`, `.Achat`, `.Etalage`, `.VolOuvert`, `.Ferme`, `.Horaires`, `.Reseau`, `.ServeurDedie`, `.Tricheur`, `.Connexion`, `.Rattrapage`.

### L2 — Café (`BAR`)

- **Bandit** : comme L1, sans stock ni caméra.
- **Police** : comme L1.
- **PNJ** : barman ou barmaid (P1) ; serveur ou serveuse de terrasse (P2) ; 0 à 2 clients au comptoir (P3) ; ceux des terrasses sont des civils de TM2.
- **On voit, on entend** : café (Q5 = A : rien de consommé ni de marque), percolateur, tabourets, terrasse ; bruit de tasses (S5).
- **Si ça rate** : comme L1 ; le serveur de terrasse qui voit le vol appelle aussi.
- **Chiffres** : 3 (Q6) ; caisse 25-75, coffre 25-75 ; surveillance 1 ; 7 h-1 h.
- **Carte** : posés par la session carte le 07/11 (commit b1c994c : `LieuxPlan.csv`, `Lieux_VilleNeuve.csv`, colonne `nom_affiche`) : `BAR_1` au Centre sur la corniche, `BAR_2` à la Cité, `BAR_3` au Port (12 × 9 m) ; enseigne « CAFÉ » ; terrasses (`Mobilier_VilleNeuve.csv`, `TERRASSE`), celles hors du centre au lot 2 de la carte.
- **Liens** : les objets posés sur les tables de terrasse (10 à 40 pièces, carte vivante) sont ceux des clients civils : vol sur un civil, session pnj-civils.
- **Essais** : comme L1.

### L3 — Supérette ouverte (`SUPERETTE`)

- **Bandit** : la supérette de la fouille gagne un mode ouvert : acheter, voler à l'étalage, attaquer la caisse sous les yeux du caissier. Fermée : la fouille de T06a (caisse vide, coffre et réserve).
- **Police** : comme L1.
- **PNJ** : caissier ou caissière (P1) ; 0 à 2 clients (P3).
- **On voit, on entend** : rayons, frigos, caisse ; bip de caisse.
- **Si ça rate** : comme L1.
- **Chiffres** : 6 (`GAME_DESIGN.md` §4) ; butin de la fouille (caisse 40-120, coffre 40-120 avec une chance de mitraillette, réserve 20-60 avec munitions et couteau, T06a E2) ; 6 h-0 h, une supérette 24 h sur 24 ; gérant armé seulement dans celle ouverte la nuit (O11).
- **Carte** : les 6 lignes `SUPERETTE_*` de `Lieux_VilleNeuve.csv` ; la supérette de nuit est `SUPERETTE_1` (« Supérette de nuit des Commerces ouest »), la plus proche du centre, qui n'a pas de supérette (posés par la session carte le 07/11 (commit b1c994c : `LieuxPlan.csv`, `Lieux_VilleNeuve.csv`, colonne `nom_affiche`)) ; c'est elle que `gerant_arme` = `NUIT` arme (O11).
- **Liens** : la mitraillette suit la règle des 2 armes (`GAME_DESIGN.md` §6).
- **Essais** : comme L1.

### L4 — Boulangerie (`BOULANGERIE`)

- **Bandit** : le meilleur endroit pour acheter à manger (croissant, sandwich, part de pizza) ; vols comme L2.
- **Police** : comme L1.
- **PNJ** : boulanger ou boulangère (P1) ; 0 à 2 clients (P3).
- **On voit, on entend** : vitrine de pains et viennoiseries sans marque, four au fond.
- **Si ça rate** : comme L2.
- **Chiffres** : 8 (Q6) ; caisse 25-75, coffre 25-75 ; surveillance 1 ; 7 h-20 h.
- **Carte** : posés par la session carte le 07/11 (commit b1c994c : `LieuxPlan.csv`, `Lieux_VilleNeuve.csv`, colonne `nom_affiche`) : `BOULANGERIE_1` à `8` (2 au Centre, 2 aux Résidences, la Cité, le Village, les Collines, le Port ; 10 × 9 m) ; enseigne « BOULANGERIE » ; intérieur dans les vagues de la session interieurs (vague 2).
- **Liens** : —.
- **Essais** : comme L1, sur la ville neuve (T06c-2).

### L5 — Snack (`SNACK`)

- **Bandit** : repas sur place (+50), sandwich à emporter ; vols comme L2.
- **Police** : comme L1.
- **PNJ** : vendeur ou vendeuse (P1) ; 0 à 2 clients (P3).
- **On voit, on entend** : comptoir, broche et friteuse sans marque, quelques tables.
- **Si ça rate** : comme L2.
- **Chiffres** : 3 (Q6) ; caisse 25-75, coffre 25-75 ; 7 h-1 h.
- **Carte** : posés par la session carte le 07/11 (commit b1c994c : `LieuxPlan.csv`, `Lieux_VilleNeuve.csv`, colonne `nom_affiche`) : `SNACK_1` à la Cité, `SNACK_2` au Centre, `SNACK_3` sur la plage, une baraque sur le sable (le « snack » du cadre, `GAME_DESIGN.md` §2) ; enseigne « SNACK ».
- **Liens** : —.
- **Essais** : comme L4.

### L6 — Pharmacie, lieu de soins (`PHARMACIE`, version 1)

- **D'où ça vient** : `GAME_DESIGN.md` §4 (QG, 07/11 : « il faudra créer un nouveau bâtiment, une pharmacie, où le soin pourra être trouvé ») ; `Docs/Propositions/Objets-du-jeu.md` §10. Le QG partage le travail : le bâtiment à la ville neuve, l'intérieur à TM3i-4, le type de lieu, ses points de fouille et ses soins à la fouille (T06a E23 : `CAISSE;RAYON;RESERVE`), **le pharmacien et ses horaires aux commerces** (ici).
- **Bandit** : ouverte : vole la caisse et le rayon sous les yeux du pharmacien (A4), ou le **menace** pour avoir la clé de la réserve (A9) ; fermée : cambriole (A5), réserve pleine. **On n'y achète rien** : les soins se trouvent en fouillant (règle du QG ; la nourriture n'y est pas vendue).
- **Police** : appels du pharmacien (témoin), de la caméra tournante ; la police ne s'y sert pas (elle prend ses soins à l'armoire du commissariat, `GAME_DESIGN.md` §6).
- **PNJ** : pharmacien ou pharmacienne en blouse (P1) ; il ne riposte jamais (0 %, [G45]) ; c'est le dispositif « témoin » de la pharmacie, à parade `MENACE` ; 0 à 2 clients.
- **On voit, on entend** : enseigne à croix verte dessinée par nous (aucune enseigne réelle), rayons, comptoir, caméra tournante ; boîtes de soins sans marque, les drogues et médicaments, réels ou fictifs, peuvent être représentés (`GAME_DESIGN.md` §13).
- **Si ça rate** : comme L2.
- **Chiffres** (hypothèses du QG, à l'essai) : **3** pharmacies (centre, cité, résidentiel ; Q6 donnait aussi 3) ; **9 h-20 h** (remplace 8 h-20 h et la pharmacie de garde de nuit) ; caisse 100-200, rayon et réserve : soins, stock refait après **15 min** (fouille E23) ; dispositifs : caméra tournante, pharmacien-témoin, détecteur de mouvement et porte à code de la réserve (QG, à la fouille) ; niveau 2 en version 1.
- **Le rayon ouvert** : pour un joueur, c'est un présentoir ; **accord de la fouille du 07/11** : commerce ouvert, prendre au rayon se fait comme un vol à l'étalage (E 1 s, `VOL_ETALAGE` 2, remarqué si le pharmacien ou la caméra le voit, A3), et non pas en crochetant ou en forçant ; fermé, il suit la fouille.
- **Carte** : posés par la session carte le 07/11 (commit b1c994c : `LieuxPlan.csv`, `Lieux_VilleNeuve.csv`, colonne `nom_affiche`) : `PHARMACIE_1` au Centre, `PHARMACIE_2` à la Cité, `PHARMACIE_3` aux Résidences (13 × 10 m ; plus au village) ; enseigne « PHARMACIE » à croix verte.
- **Liens** : soins dans le sac (6 emplacements, une pile par type : argent-sac) ; dispositifs (fouille) ; recharge de 15 min (fouille).
- **Essais** : comme L1 (T06c-3) ; `.Horaires` (9 h-20 h) ; `.Menace` (clé de la réserve).

### L7 — Station-service, boutique (`STATION`, version 1)

- **Bandit** : boutique ouverte jour et nuit : acheter, voler, attaquer la caisse.
- **Police** : comme L1.
- **PNJ** : caissier ou caissière (P1) ; automobilistes (civils de TM2).
- **On voit, on entend** : auvent, pompes (qui n'explosent pas : carte vivante §6), boutique, caméra.
- **Si ça rate** : comme L1.
- **Chiffres** : 2 (Q6) ; caisse 40-120, coffre 40-120, réserve 20-60 (total 100-300, carte vivante) ; 24 h sur 24 ; gérant armé au départ (O11) ; niveau 2 en version 1.
- **Carte** : `STATION` de `Reperes_VilleNeuve.csv`, et la 2e, repère `STATION_2` (266,7 ; 728,6) sur une grande route de la Cité (posés par la session carte le 07/11 (commit b1c994c : `LieuxPlan.csv`, `Lieux_VilleNeuve.csv`, colonne `nom_affiche`)).
- **Liens** : distributeur en façade (session distributeurs, recharge séparée).
- **Essais** : comme L1 (T06c-3).

### L8 — Restaurant rapide, guichet du drive (`RESTAURANT_RAPIDE`, version 1)

- **Bandit** : **commander sans descendre** (le menu se mange dans la voiture arrêtée, 1,6 s) ; forcer la caisse du guichet sans descendre (carte vivante).
- **Police** : idem, servie gratuitement (Q4 = A).
- **PNJ** : équipier ou équipière au guichet (P1) ; voitures de clients (circulation de TM2).
- **On voit, on entend** : auvent du guichet, panneau du menu sans marque.
- **Si ça rate** : forçage lâché : rien pris, l'alarme est partie ; l'équipier appelle quand la voiture part (plan §4).
- **Méthode** (étude §6) : une **zone du guichet** posée par le serveur devant la fenêtre ; le serveur accepte la demande d'un conducteur dont le **siège** est dans la zone et la voiture à moins de 5 km/h (seuil de la saisie, `GAME_DESIGN.md` §8). Aujourd'hui, le code refuse toute interaction en voiture, mesure depuis la caméra, et E fait descendre, Maj lance la nitro : **demande à la session conduite** (propriétaire de `Player/` et `Vehicles/`) d'un message et de touches sans conflit dans la zone.
- **Chiffres** : 1 (`Reperes_VilleNeuve.csv`) ; caisse 50-150 (carte vivante) ; 24 h sur 24.
- **Carte** : `RESTAURANT` existe.
- **Liens** : —.
- **Essais** : `.Drive` (commander et forcer depuis la voiture ; refus à plus de 5 km/h ou hors de la zone ; réseau ; serveur dédié ; tricheur ; connexion en cours de partie).

### L9 — Grandes surfaces braquables (`HYPERMARCHE`, version 1)

- **Bandit** : acheter ; voler à l'étalage (le portique sonne, O10) ; attaquer les caisses et le coffre de l'accueil.
- **Police** : un policier IA posté (P4), ou un vigile si le créateur choisit des vigiles pour les grands lieux (question de la banque, TB1 B8) ; appels radio.
- **PNJ** : caissiers et caissières (P1), clients (P3), policier posté (P4).
- **On voit, on entend** : grande surface déjà construite (entrée vitrée, marquise, enseigne inventée).
- **Si ça rate** : comme L1 ; le policier posté plaque.
- **Chiffres** : 3 braquables sur les 15 (Q6) ; 400-900 (carte vivante : coffre de l'accueil 200-450, caisses 200-450 en tout : 4 caisses (`CAISSE_1..4`, session interieurs) de 50 à 112 pièces chacune, valeur envoyée à la fouille le 06/11) ; surveillance 3 ; 8 h 30-20 h 30 ; niveau 3 en version 1.
- **Carte** : posés par la session carte le 07/11 (commit b1c994c : `LieuxPlan.csv`, `Lieux_VilleNeuve.csv`, colonne `nom_affiche`) : `HYPERMARCHE_1` à `3`, 64 × 44 m, dans la zone commerciale, à 250 m au moins l'une de l'autre ; enseigne « HYPERMARCHÉ ».
- **Liens** : `VU_VIGILE` (piste) ; la recette part ensuite dans le fourgon blindé (session grands-coups).
- **Essais** : comme L1, plus `.GrandeSurface` (portique, policier posté qui plaque : avec T07c).

### L10 — Vitrines des îlots (`VITRINE`, version 1)

- **Bandit** : casse-vitrine éclair (Maj + E 2 s) dans une boutique à store du centre (carte vivante, validée).
- **Police** : appel radio.
- **PNJ** : le commerçant derrière la vitrine (P1, immobile), passants témoins.
- **On voit, on entend** : vitrine qui casse (session casse), alarme du lieu.
- **Si ça rate** : comme un forçage.
- **Chiffres** : 20-80 ; une vitrine sur dix « ouverte » à la fois (carte vivante) ; surveillance 1.
- **Carte** : boutiques à store des façades (`batiment_anneau`), liste par la session carte.
- **Liens** : verre cassé : session casse.
- **Essais** : `.Vitrine` (alarme, butin, recharge ; réseau ; serveur dédié ; tricheur ; connexion).

### L11 — Armurerie ouverte (`ARMURERIE`, jeu complet)

- **Bandit** : l'armurerie de la fouille gagne un mode ouvert : l'armurier derrière sa vitre ; attaquer la caisse sous ses yeux = bouton. Fermée : la fouille de T06a. Rien à acheter (pas d'armes à vendre : `GAME_DESIGN.md` §4).
- **Police** : comme L1.
- **PNJ** : armurier ou armurière (P1) ; aucun client.
- **On voit, on entend** : vitrines, râtelier, caméra.
- **Si ça rate** : comme L1.
- **Chiffres** : 3 (`Lieux_VilleNeuve.csv`) ; butin de la fouille ; armurier armé au départ, riposte 70 % (O11, [G45]) ; 8 h-20 h.
- **Carte** : `ARMURERIE_*` de `Lieux_VilleNeuve.csv`.
- **Liens** : armes du butin : règle des 2 armes.
- **Essais** : `.VolOuvert`, `.Horaires` (T06c-2).

### A1 — Acheter à manger (dès jeu complet : Q2 = A)

- **Bandit et police** : regarder un présentoir (O7) dans un commerce ouvert, gérant présent : « E — Acheter : sandwich (+25, 2 $) ». Petit et moyen vont dans un **emplacement du sac** (une pile par aliment ; plus de poches depuis le QG du 07/11) ; un repas se mange sur place.
- **Paiement** : `IHotPointBourse::Payer(Montant, "NOURRITURE")` depuis la réserve de planque (session argent-sac) ; refusé s'il manque de l'argent, rien n'est débité. En version 1, l'argent sale (pas encore blanchi) paie aussi la nourriture, et rien d'autre (réponse du créateur à la question 11 de l'argent-sac, C, 07/11) : le commerce accepte les deux, et c'est `Payer` qui choisit d'où vient l'argent. La police est servie gratuitement (Q4 = A).
- **Un recherché** : il peut acheter (Q3 = A : le commerçant ne sait pas qu'il est recherché) ; en version 1, s'il correspond à une tenue signalée, le commerçant sonne, et refuse de le servir si le signalement dit « commerçant tué » (P6).
- **PNJ** : le gérant fait le geste d'encaisser (jeu complet).
- **On voit, on entend** : tiroir-caisse ; l'aliment apparaît dans son emplacement du sac (interface de l'argent-sac).
- **Si ça rate** : version 1, tenue signalée pour « commerçant tué » : « On ne vous sert pas » (P6) ; refus sans débit : « Pas assez à l'abri », « Sac plein », « Fermé, ouvre à 7 h », « Le gérant n'est pas là ».
- **Chiffres** : petit 1 pièce, moyen 2, repas 4.
- **Carte** : dans chaque commerce ouvert.
- **Liens** : réserve (argent-sac) ; sac saisi à l'arrestation ; aucune chaleur.
- **Essais** : `.Achat` (accepté ; refus : fermé, gérant absent, trop loin, pas assez, sac plein, à terre, en voiture hors drive) ; `.Tricheur` ; `.ServeurDedie` (achat accepté et vu par le client).

### A2 — Manger et porter (dès jeu complet : Q2 = A)

- **Bandit et police** : touche de l'emplacement du sac (interface de l'argent-sac), ou E sur le repas : 1,6 s sans courir ni tirer ; la santé monte d'un coup (+10, +25, +50, plafonnée à 100). La course ou un coup reçu coupent le repas ; l'aliment reste dans le sac. **Q12, réponse du créateur du 07/11, mot pour mot : « B : plus faible »**, puis, transmis par la coordinatrice : « la nourriture ne soigne pas plus que les bandages et les médicaments, elle soigne moins, et je valide ça » (`GAME_DESIGN.md` §6, commit 74ed8de) : la nourriture soigne moins que les soins du QG (pansement +15, autoinjecteur +35, trousse +60) ; on peut manger à tout moment, sans délai en combat.
- **PNJ** : —.
- **On voit, on entend** : l'aliment en main ; le geste vu par les autres (lot TA1, session personnages-joueurs) ; bouchée et gorgée (`Chewing_*_Cue`, `Drinking_*_Cue` du pack `Interact_Sound_Effects`).
- **Si ça rate** : coupé : rien n'est perdu, rien n'est soigné ; à terre : impossible.
- **Méthode** : le soin passe par Core, `OnSoin(Joueur, Points)`, que la santé écoute sur le serveur (**demande à Ibrahim**).
- **Chiffres** : 1,6 s ; **+10, +25, +50** (Q12 = B, le 07/11 : la moitié des chiffres du 06/11, +20, +50, +100, tirés de Sea of Thieves [N46] ; « la moitié » : hypothèse réglée à l'essai). **La limite du soin** : les emplacements du sac (6 au départ, partagés avec le butin et les soins ; taille des piles : celle de l'argent-sac, une pile de 3 par emplacement, hypothèse, `TASKS/T06s-argent-sac-rangement.md` l.177), le repas (+100) se mange seulement sur place, et 1,6 s sans courir ni tirer ; la police, servie gratuitement, a le même sac. Q12 tranchée (B) : rien d'autre.
- **Carte** : partout, à pied (pas en voiture, sauf le menu du drive, L8).
- **Liens** : un aliment n'est pas du butin : il ne rend pas recherché et ne se change pas en pièces (catégorie `NOURRITURE` de `Data/Sac.csv`, accord de l'argent-sac du 06/11) ; mis à terre, on garde son sac selon la règle de l'argent-sac ; arrêté, il est saisi ; TR1 : rien.
- **Essais** : `.Manger` (1,6 s ; coupé par la course ; coupé par un coup ; refusé à terre ; santé plafonnée ; l'autre joueur voit le geste) ; `.Tricheur` (manger sans aliment, manger en courant : refusés) ; `.ServeurDedie` (le soin arrive chez le client).

### A3 — Vol à l'étalage

- **Bandit** : « E — Prendre (vol) » maintenu 1 s sur un présentoir, commerce ouvert. L'aliment va dans un emplacement du sac.
- **Police** : appel radio 15 s plus tard (« [Témoin] Gérant, Boulangerie de la Gare, à pied vers le nord »).
- **PNJ** : si le gérant voit la prise (règle commune 10 : sa vue de civil ; sinon personne ne la remarque, sauf la caméra ou un client), **49 % des fois, il intervient** : il sort de derrière le comptoir et frappe le voleur (10 points, la prise est coupée) ; sinon il appelle sans quitter le comptoir (`TEMOIN` par `OnRapport`, Qui = `GERANT`). Son téléphone ne se vole pas tant qu'il est vivant (T04b l.326) ; s'approcher de lui coupe-t-il l'appel ? **selon T04b-Q2**. Les clients qui ont vu appellent aussi. Grande surface : portique (O10).
- **On voit, on entend** : le gérant décroche ; icône de téléphone au-dessus de lui pendant l'appel (T04b-Q2 A).
- **Si ça rate** : relâcher avant 1 s : rien. Pas de recharge du commerce.
- **Chiffres** : 1 s ; `VOL_ETALAGE` 2 (fixé par la piste) ; recherché.
- **Carte** : présentoirs de l'intérieur (`PRESENTOIR_1` à `_4`, session interieurs).
- **Liens** : aliment volé = mêmes règles qu'un acheté (emplacement du sac, ni butin ni converti) ; demande faite à l'argent-sac de corriger « achetés, pas volés » (T06s l.120).
- **Essais** : `.Etalage` ; `.Tricheur` (prise sans maintien d'1 s : refusée).

### A4 — Voler, commerce ouvert, sans braquer

- **Déroulé exact** (serveur) :
  1. Un joueur a une **arme à feu en main** dans le commerce (état « arme en main » demandé à Ibrahim, avec le type d'arme ; **le couteau au repos ne compte pas** : c'est l'arme de repos, pas un objet illégal, `GAME_DESIGN.md` §8, 07/11 ; un coup de couteau est une attaque, A7 ; braquer au couteau reste possible à portée de E, A6) **sans la pointer sur le gérant** → le gérant **lève les mains 6 s** ([G45]) ; s'il pointe son arme sur lui à moins de 8 m, c'est la **menace** du QG (A9) ; si le joueur ne le menace ni ne le braque (A9, A6) pendant ces 6 s, il s'enfuit par la porte de service et appelle une fois dehors (`TEMOIN`, délai de la piste). Chaque client qui l'a vu fuit et appelle. Sans vol, la piste n'en fait qu'un appel radio (« individu armé »), sans cercle ni chaleur. Sans vol, le gérant revient **2 min** après que plus aucun bandit armé n'est dans le commerce (`fermeture_fuite_s` 120 ; une arme sortie dans un commerce n'est pas un délit, T06b-1 : la gêne doit rester courte, sinon un bandit non recherché fermerait toute la ville ; hypothèse réglée à l'essai). Un **policier** arme en main ne déclenche rien (règle 11).
  2. Un joueur **attaque un objectif sous les yeux du gérant** (crocheter ou forcer, caisse, coffre ou stock), sans arme sortie → **30 % des fois, le gérant le frappe** (10 points, la barre E est coupée ; [Rr2]) ; sinon, il appuie sur le **bouton** : le commerce diffuse `OnCrime{Type=Alarme, Acte=CAMBRIOLAGE, Lieu, Auteur}` ; le lieu démarre son alarme (T06a E5), **muette** pour le bouton (`alarme_bouton_muette` = 1, O4) ; la piste en fait un seul `ALARME_LIEU` (0 s, 30 m) tant qu'elle dure. Puis il se cache derrière le comptoir. S'il s'agit d'un forçage, l'alarme part de toute façon (règle de la fouille) : c'est la même alarme, et **le bouton n'envoie alors aucun crime de plus** (le lieu sonne déjà : sinon `CAMBRIOLAGE` compterait deux fois).
  3. Le gérant déjà enfui ne sonne plus : crocheter la caisse ne fait alors aucune alarme (seulement les appels de l'étape 1) ; forcer la fait partir comme partout.
  4. Caméra du lieu, si `Data/Dispositifs.csv` en donne une (O8) : son signalement `CAMERA_LIEU` (2 s, 10 m) part du dispositif de la fouille (E21), pas des commerces.
  5. Après une riposte (A7), il appuie sur le bouton s'il ne l'a pas encore fait pendant cette visite (une seule alarme par visite, règle 9).
- **Bandit** : choisit entre forcer vite (alarme tout de suite), faire fuir le gérant avec une arme puis crocheter (alerte 15 s plus tard, des témoins, une caméra), ou braquer le gérant (A6).
- **Police** : appels radio de l'alarme, des témoins, de la caméra.
- **PNJ** : gérant (P1), clients (P3), serveur (P2).
- **On voit, on entend** : forçage : sonnerie du lieu (100 m) et lampe rouge (T06a) ; bouton : rien ne sonne, mais le geste du gérant et l'icône d'alarme au-dessus de lui (O4) ; gérant accroupi ou qui court ; clients qui sortent en courant ; icône de téléphone des témoins.
- **Si ça rate** : forçage lâché : rien pris, l'alarme est partie. Un autre joueur est déjà sur l'objectif : « Occupé ».
- **Chiffres** : 2 s ou 6 s (`GAME_DESIGN.md` §4) ; butin par objectif ; `CAMBRIOLAGE` 15 ou `CAMBRIOLAGE_DISCRET` 2 (QG du 07/11, piste T04b A3), + `BUTIN_PAR_100_PIECES` 3 (règles de la fouille et de la piste).
- **Carte** : tout commerce ouvert avec un gérant à pied.
- **Liens** : T06b-1 (dedans, l'arme ne rend pas recherché) ; état « arme en main » (demandé à Ibrahim ; sans lui, l'étape 1 n'existe pas et le gérant ne réagit qu'aux attaques d'objectifs et aux braquages).
- **Essais** : `.VolOuvert` (les 5 étapes ; entrer l'arme déjà en main ; policier arme en main : aucune réaction ; sans vol, retour 2 min après le départ du bandit armé ; forçage vu : un seul `CAMBRIOLAGE` ; porte de service bloquée : il se cache et appelle ; chemin de fuite trouvé du comptoir à la porte de service puis dehors ; repli sans `OnFouille`).

### A5 — Cambrioler un commerce fermé

- **Bandit** : porte d'entrée : « E — Crocheter (6 s) » ou « Maj + E — Forcer (2 s, alarme) » ; puis coffre du bureau, stock (bar-tabac) ou réserve. La caisse dit « Vide : la recette est au coffre ».
- **Police** : forçage : `ALARME_LIEU` ; crochetage : rien, sauf vu par un policier (T06a) ou filmé par la caméra.
- **PNJ** : personne dedans ; les passants dehors sont témoins (TM2).
- **On voit, on entend** : rideau baissé, panneau « FERMÉ — ouvre à 7 h » ; la porte reste ouverte après effraction jusqu'à la fin de la recharge.
- **Si ça rate** : crochetage lâché : la barre repart de zéro. L'heure d'ouverture arrive pendant la recharge : le commerce reste fermé et la caisse vide jusqu'à la fin de la recharge (« OUVERT » = dans les heures, et pas pendant une visite commencée fermé : règle de la fouille, T06a, commit 42690b5).
- **Chiffres** : 6 s et 2 s ; butin par objectif ; `CAMBRIOLAGE_DISCRET` 2 (petit lieu crocheté : aucun signalement, QG du 07/11) ou `CAMBRIOLAGE` 15.
- **Carte** : tout commerce fermé (porte `PORTE_ENTREE`, bureau, stock, réserve de l'intérieur).
- **Liens** : —.
- **Essais** : `.Ferme` (porte, caisse vide, coffre, stock, caméra, crochetage vu par un policier, ouverture pendant la recharge).

### A6 — Braquer le gérant arme au poing (« négocier », décision du 06/11 au soir)

- **Bandit** (seulement un bandit, règle 11) : une arme en main (couteau ou arme à feu), le gérant à la portée de la touche E : « E — Braquer (20 s) ». E maintenu 20 s : le gérant lève les mains et remplit le sac (`GAME_DESIGN.md` §6 : « menacer arme au poing pour obtenir ce qu'il veut »). Relâcher E, ranger l'arme ou sortir de la portée arrête tout : rien n'est remis ([G2][G55] ; portée : règle de la fouille). Deux bandits sur le même gérant : seul le premier est servi.
- **Ce qu'il remet** : le contenu des objectifs listés dans `braquage_ouvre` (fouille, T06a E19) : la caisse partout ; au bar-tabac, la caisse et le stock de cartouches (réel [R41]) ; jamais le coffre par le braquage : il s'ouvre par la **clé donnée sous la menace** (A9, règle du QG du 07/11, qui remplace la raison du 06/11, le coffre à ouverture différée du réel [R51]) ; dans la grande surface, seulement la caisse la plus proche du caissier. Sac plein : le reste reste dans l'objectif (T06a E19).
- **Riposte** (tirée une fois par le serveur au début du braquage ; chances de `Data/Commerces.csv`) : arme à feu **10 %**, couteau **20 %** ([Rr2] ; dps-shops 10 % [G45]) ; armurier **70 %**, pharmacien **0 %** ([G45]) ; **+25 points** pendant la **méfiance** du commerce (1 h réelle après un braquage ou un meurtre chez lui, [G45] ; il est aussi armé pendant ce temps : O11) ; **sûre** sur une faute : arme vide, ou bandit qui tourne le dos (plus de **90°** entre son regard et le gérant pendant **1 s** : colonnes `dos_tourne_deg` et `dos_tourne_s`, hypothèse réglée à l'essai) ([G1]) ; une chance de 0 reste 0, même sur une faute. Forme de la riposte : A7 (il tire s'il est armé, O11 ; sinon il frappe).
- **Intimider** (mélange, étude §8 ter) : un tir du braqueur **qui ne touche personne** pendant le braquage divise par deux le temps restant, une fois par braquage, quelle que soit l'arme à feu (`tir_intimidation` 0,5 ; GTA Online : crier ou tirer vide la caisse plus vite [I7] ; loffe : 25 s en visant, 5 s en tirant [G50] ; « par deux » : hypothèse réglée à l'essai). Le commerce l'apprend par `OnCrime` : un crime de type `Tir` dont l'auteur est le braqueur et la victime vide (`Core/HotPointTypes.h` l.28 et l.52 ; diffusé à chaque tir par `Weapons/HotPointArmes.cpp` l.672-677), sans appel à Weapons. Le prix : c'est un tir (2 points ou plus, et un signalement de coup de feu, piste), et, règle du QG du 07/11, un tir **relâche** le gérant : il appuie sur le bouton 3 s plus tard (règle du bouton d'A9 ; une seule alarme par visite). Un tir qui touche le gérant arrête le braquage : c'est une attaque (A7) ; un tir qui touche un client ne compte pas pour l'intimidation, c'est une violence sur un civil (règles des civils).
- **Police** : **au début** du braquage (premier instant de « E — Braquer » sur le gérant, ou premier « À terre ! » crié arme en main, A8), un seul crime `OnCrime{Acte=BRAQUAGE_GERANT, Auteur, Victime=gérant, Lieu}` (20 points, violence), **qu'il réussisse ou non** (accord de la piste du 06/11 au soir, T04b A7 : braquer est une violence dès la menace, `GAME_DESIGN.md` §5 ; cri, mains levées puis remise = un seul acte) ; à la fin d'un braquage **réussi**, les commerces envoient un second crime `OnCrime{Type=ButinPorte, Acte=BRAQUAGE_GERANT_REUSSI, Auteur=bandit, Victime=gérant, Lieu=position du gérant, ValeurButin=0}`, sur lequel le lieu remet la caisse (forme proposée par la fouille le 06/11 au soir, T06a E19, acceptée par les commerces ; l'acte de fin vaut 0 point et ne signale rien : confirmé par la piste, T04b A7) ; rien si E est relâché, si le gérant est tué ou s'il s'enfuit ; le butin remis est le même qu'un forçage (réponse du créateur à la question 7 de la fouille : A, `braquage_bonus_pct` 0) ; le butin compte en plus (`BUTIN_PAR_100_PIECES`) ; pas de `CAMBRIOLAGE_DISCRET` pour ce bandit pendant la visite. Braquage arrêté ou réussi : l'acte est déjà compté ; le gérant **relâché** appuie sur le bouton 3 s plus tard, selon la **règle du bouton** d'A9 (crime `Alarme` sans acte : `ALARME_LIEU`, aucune chaleur de plus ; l'alarme rend recherché, `GAME_DESIGN.md` §8). Caméra : `CAMERA_LIEU`. Clients : `TEMOIN`.
- **PNJ** : le gérant lève les mains, remplit le sac (geste de 20 s), puis baisse la tête ; les clients suivent les règles des civils (fuite ou défense, P3) ou se couchent (A8).
- **On voit, on entend** : « E — Braquer (20 s) » et la barre chez le braqueur ; le gérant mains levées chez tous ; le bruit du tiroir ; l'alarme après le départ.
- **Si ça rate** : riposte (A7) ; braquage arrêté : rien remis, aucun acte, bouton ; gérant tué avant la fin : rien remis, les objectifs restent à crocheter ou forcer (fouille E19).
- **Chiffres** : 20 s ([G43] ; sac « façon GTA Online » ≈ 21 s [G50]) ; tir d'intimidation × 0,5, une fois ; chances ci-dessus ; `BRAQUAGE_GERANT` 20.
- **Carte** : tout commerce ouvert avec un gérant à pied (L1 à L7, L9, L11) ; **pas le drive** (L8 : la touche E ne sert pas en voiture).
- **Liens** : violence → posture « armé » (la police tire) ; butin dans le sac ; recharge du lieu (le braquage la démarre, fouille E19) ; méfiance d'1 h du commerce (+25 points, et armé : O11).
- **Essais** : `.Braquage` ; `.Riposte` ; `.Intimidation` ; `.Mefiance` ; `.Reseau` ; `.ServeurDedie` ; `.Tricheur` (braquer sans arme, à 10 m, sans maintien, en policier) ; `.Connexion` (joueur qui arrive pendant un braquage).

### A7 — Riposte du gérant ; frapper ou tuer le gérant

- **Riposte** (règle commune des civils, accord TM2 et T08a : au plus **10 s** après l'acte ; elle cesse dès que la cible est à terre, plaquée ou menottée ; jamais contre un policier ; le gérant reste derrière sa couverture, sans poursuivre : session interieurs, S13) :
  - contre un bandit **arme en main**, si le gérant **a une arme** (O11 : armé au départ selon son type, ou pendant la méfiance) : il prend le pistolet dans l'étui derrière le comptoir et tire : **1,8 s** avant le premier tir, précision **25 %** ([G45]), dégâts du pistolet (`Data/Armes.csv`), par `UHotPointSante::RecevoirDegats` avec son pion pour auteur (règle des civils) ;
  - contre un voleur **sans arme en main**, ou s'il n'a pas d'arme : il **frappe** le bandit à portée de main : **10 points**, et l'action du bandit (barre E) est coupée (plus petite perte de santé de nos règles, `GAME_DESIGN.md` §3 ; aucun chiffre de jeu trouvé pour un coup de commerçant). Méthode (accord de la fouille du 06/11 au soir, commit 9558bff6) : **c'est le personnage qui coupe la barre**, pas l'objectif : fonction serveur publique `AHotPointPersonnage::CouperMaintien()` (même chemin qu'un E relâché ; **déjà écrite et compilée par la session arrestation**, son lot 2), appelée explicitement par le rôle « commerce » sur le bandit qu'il frappe (un coup reçu ne coupe pas tout seul) ; l'objectif reçoit `FinMaintien(Bandit, false)` ; la même fonction coupe un braquage ; en attendant, l'action longue s'annule déjà quand sa cible n'est plus disponible (`Player/HotPointPersonnage.cpp` l.271-292) ;
  - **il ne tire pas si un autre que sa cible est sur la ligne de tir** (le serveur trace la ligne avant chaque balle, `World.h` l.2161) : un bandit ne peut pas le pousser à blesser un policier ou un client ;
  - ensuite, il appuie sur le bouton s'il ne l'a pas déjà fait (règle 9).
- **Attaque d'un objectif ou vol à l'étalage sous ses yeux, sans braquage** : **30 %** (sans arme sortie) ou **49 %** (étalage) il frappe ([Rr2]) ; sinon il sonne ou appelle (A3, A4).
- **Frapper ou tuer le gérant** (bandit) : le jeu n'a pas de coup à mains nues (clic gauche = couteau, 25 de dégâts, `GAME_DESIGN.md` §6) ; le gérant a la **santé des civils** (règle commune de la session pnj-civils) ; touché sans mourir, il riposte selon les chances ci-dessus ; sinon il **appuie sur le bouton** (s'il ne l'a pas déjà fait pendant la visite : l'alarme part à 0 s, comme le bouton d'alerte des buralistes [Rr29]) puis fuit et appelle ; **à 0, il meurt** (pas d'état « à terre » pour un PNJ, règle des civils). Frapper le gérant ouvre une visite (règle 9).
- **Gérant tué** : il n'appelle plus. Un appel déjà commencé **ne part pas** : un témoin tué pendant son appel ne le finit pas, et `CIVIL_TUE` compte (règle tranchée par la piste le 06/11, commit d175789, T04b S6 ; Mafia III [G21]) ; un témoin frappé sans être tué continue d'appeler en fuyant. Son arme tombe s'il l'avait en main (`OnButinLache`, argent-sac), sinon elle reste dans l'étui (O11). Son corps se fouille (E 4 s : portefeuille, téléphone ; règle des civils) et reste 180 s (règle des corps). Les objectifs restent à crocheter ou forcer (fouille E19). Le commerce : S9.
- **Tuer ne doit pas être le meilleur choix** (mélange, étude §8 ter ; conseil des guides de KCD2 : « ne laisse pas de témoin » [I10]) : le gérant frappé appuie sur le bouton (ci-dessus) ; un tir s'entend (`COUP_DE_FEU`) ; le corps est trouvé (`CORPS_TROUVE`, S9) ; l'enregistreur parle s'il n'est pas cassé (O12) ; la violence rend « armé » (la police tire) ; **accord de la piste du 06/11 au soir** (T04b A8) : `GERANT_TUE` **20** (violence) pour le PNJ qui tient la caisse (gérant, proche, caissier), au lieu de `CIVIL_TUE` 10 : tuer (20, plus les coups ou les tirs) coûte toujours plus que braquer (20) ; en version 1, la marque du boucher (P6).
- **Le dilemme** : frappé, le gérant survit et reste un témoin (il voit tout dans son commerce, règle 10 ; un policier peut ensuite l'interroger, IA10 de la session ia-du-jeu) ; tué, il ne témoigne plus, mais tout ce qui précède reste.
- **Police** : les tirs du gérant envoient `OnRapport{Source=COUP_DE_FEU, Qui=GERANT, Bandit=le visé, Lieu}`, sans chaleur ni posture (T04b S5) ; quand il frappe, rien. Actes du bandit : `COUP_COUTEAU` 1 par coup, `TIR_PISTOLET` 2 par tir (avec `COUP_DE_FEU`), `GERANT_TUE` 20 (violence ; `CIVIL_TUE` 10 pour un client ou le serveur de terrasse) ; les rapports d'un meurtre (`TEMOIN` du gérant ou d'un client, `CORPS_TROUVE`) portent `RoleVictime` = `GERANT` quand la victime tient la caisse, pour l'appel « commerçant tué » (accord de la piste, champ `RoleVictime` de `FHotPointRapport`) : les commerces le remplissent dans leurs rapports et le donnent, par le rôle « commerce », aux rapports des civils de TM2 ; un civil qui voit le corps appelle (`CORPS_TROUVE`, 15 s) (T04b A8).
- **Balles perdues** : les balles du gérant sont vérifiées par le serveur comme celles d'un joueur ; il ne tire pas quand un autre est sur la ligne (ci-dessus) ; une balle qui touche quand même un tiers (il bouge pendant le tir) fait ses dégâts, sans chaleur pour personne.
- **On voit, on entend** : le gérant qui dégaine (1,8 s pour réagir), ses tirs et ses cris (session sons), sa chute ; son corps, retiré après 180 s hors de la vue.
- **Si ça rate** : le gérant tire et rate (75 % des tirs) ; le bandit sort de sa vue : il cesse au bout de 10 s au plus.
- **Chiffres** : ci-dessus ; santé du gérant : `Data/PNJ/` (pnj-civils).
- **Carte** : tout commerce avec un gérant.
- **Liens** : santé et mort des PNJ (pnj-civils, Ibrahim) ; arme lâchée (argent-sac) ; posture « armé » ; scellés de l'arme saisie (arrestation) ; TR1 : rien.
- **Essais** : `.Riposte` (chances tirées sur 10 000 essais, graine fixe, ± 1 point ; faute = riposte sûre ; 0 reste 0 ; 1,8 s ; il tire seulement contre un bandit arme en main ; ne tire pas quand un autre est sur la ligne ; arrêt au bout de 10 s ou quand la cible tombe ; jamais contre un policier) ; `.Frapper` (gérant touché : riposte, ou bouton puis fuite ; gérant qui frappe : 10 points, barre coupée) ; `.GerantTue` (arme lâchée, corps fouillable, objectifs intacts, S9) ; `.ServeurDedie` (tirs du gérant vérifiés par le serveur).

### A8 — « À terre ! » (touche F)

- **Bandit** (seulement un bandit, règle 11) : une arme en main (le couteau compte), dans le commerce, il appuie sur F : gérant et clients se couchent. Événement `OnOrdreATerre(Bandit, Position)` de Core, diffusé par la session personnages-joueurs (touche F, lot TA1, commit f1d7fb4), demandé à Ibrahim par la session banque.
- **PNJ** : le gérant **qui n'est pas tenu en joue** appuie sur le bouton en se couchant (s'il ne l'a pas déjà fait pendant la visite) : comme à la banque, « tenir la foule retarde les témoins, pas l'alarme » (TB1, choix QB7 B) ; tenu en joue, il se couche sans appuyer (règle du bouton d'A9). Couchés, les clients n'appellent pas **aussi longtemps qu'un bandit armé reste dans le commerce** ; un bandit plaqué, à terre, tué ou déconnecté compte comme parti (TB1 B24) ; ils se relèvent **10 s** après le départ du dernier bandit armé (hypothèse de la banque, réglée à l'essai ; Payday : les civils couchés se relèvent s'ils ne sont pas tenus [G33]), puis appellent.
- **Avec un vol** : l'alarme a déjà sonné au cri ; crocheter ou forcer la caisse n'en fait pas une seconde (une alarme par visite) ; la caméra filme toujours. « À terre ! » ne remplace donc pas le braquage : il coûte l'alarme tout de suite.
- **Police** : l'alarme du lieu au cri ; les appels des clients quand ils se relèvent ; la caméra (`CAMERA_LIEU`) entre-temps. **Accord de la piste du 06/11 au soir** (T04b A7) : crier « À terre ! » arme en main est une menace, donc **le début d'un braquage** : `BRAQUAGE_GERANT` (20, violence) dans un commerce où se tient un gérant ; cri, mains levées puis remise = un seul acte (A6).
- **On voit, on entend** : le cri du bandit (session sons), tout le monde au sol ; « F — À terre ! » dans les messages (S6).
- **Si ça rate** : F sans arme, hors du commerce ou en policier : refusé par le serveur ; un client hors du commerce n'est pas concerné (il fuit et appelle).
- **Chiffres** : 10 s.
- **Carte** : le volume du commerce (« dedans », fouille et intérieurs).
- **Liens** : otages transportés et boucliers humains autorisés (mélange, étude §8 ter : ils servent peu et font durer, Payday 3 [I18], serveurs de jeu de rôle [I34] ; rares dans le réel [Rr8][Rr11]) ; `GAME_DESIGN.md` §3 : « À terre ! » est la seule exception à la touche E (touche F proposée, à confirmer à l'essai ; session documents, commit 8c09affe).
- **Essais** : `.ATerre` (bouton au cri, une seule alarme par visite ; un seul `BRAQUAGE_GERANT` du cri à la remise ; clients couchés sans appel tant qu'un bandit armé est dedans ; bandit plaqué ou déconnecté = parti ; relevés 10 s après, appels ensuite ; réseau ; serveur dédié) ; `.Tricheur` (F sans arme, hors du commerce, en policier).

### A9 — Menacer l'employé (règle du QG du 07/11), et la règle du bouton

- **D'où ça vient** : `GAME_DESIGN.md` §4 (07/11, idée vue dans *ROB RUN*, remaniée ; parade `MENACE` validée par le créateur, `Docs/Propositions/Dispositifs-de-surveillance.md` §2 bis) ; **décision du créateur du 07/11, 14 h 40** : « Vrai criminel gagne », la menace est un braquage, donc une violence ; côté lieu : fiche de la fouille, E22.
- **Bandit** (seulement un bandit, règle 11) : **à pied, dans le volume du commerce**, il **pointe une arme à feu** sur le gérant, le caissier ou le pharmacien, à moins de **8 m** (le couteau ne tient personne en joue de loin : avec un couteau, seul le braquage à portée de E compte, A6 ; pas de tir en voiture, QG). Le serveur mesure la visée **avec le même œil que la touche E** (la caméra et `GetViewRotation`, `Player/HotPointPersonnage.cpp` l.410-411) : moins de **15°** entre ce regard et l'employé (hypothèse réglée à l'essai), ligne de vue (`World.h` l.2161), relevé toutes les `verif_arme_s` (0,5 s) ; la menace ne cesse qu'après **0,5 s** hors du cône (tolérance, hypothèse). Au bout de **6 s**, l'employé donne la **clé ou le code** du coffre (bar-tabac, café, supérette, boulangerie, snack, station, armurerie ; dans la grande surface, le coffre de l'accueil) ou de la réserve (pharmacie) ; points exacts : colonne `menace_ouvre` de la fouille (E22, commit d32c1780 : `COFFRE` pour la supérette et l'armurerie, `COFFRE_BUREAU` pour les autres commerces et l'hypermarché, `RESERVE` pour la pharmacie) ; le lieu ouvre ce point pour ce bandit seulement : « E — Ouvrir avec la clé (1 s) ». Le commerçant des vitrines (L10) n'a rien à donner : tenu, il n'appuie pas, c'est tout. Le bandit peut ensuite braquer la caisse (A6) : menace, clé et caisse sont **un seul braquage**.
- **La règle du bouton** (une seule pour tout le système) : **tenu** (en joue à moins de 8 m, ou braquage en cours à portée de E) : il **n'appuie pas**, même si un complice attaque un objectif sous ses yeux (il obéit, comme les otages tenus de Payday 2) ; **relâché** (arme baissée, bandit à plus de 8 m ou hors du commerce, tir, départ du bandit, fin du braquage) : il appuie **3 s plus tard** (QG) ; **frappé ou blessé** : la menace est rompue, il appuie **tout de suite** (0 s) s'il ne riposte pas (A7) : tuer n'est jamais silencieux ; dans tous les cas, **une seule alarme par visite** (règle 9). Une fois la clé donnée, il reste mains levées tant qu'il est tenu : un bandit seul qui va au bureau le relâche (bouton 3 s après) ; à deux, l'un tient, l'autre ouvre.
- **Riposte** (A7, tirée une fois au début de la menace, règle 9) : la chance « arme à feu » (10 % ; armurier 70 % ; pharmacien 0 %), plus la méfiance (+25 points) ; une faute (arme vide) la rend sûre. Armé (O11), il tire ; sans arme et hors de portée de main, il **ne peut pas frapper** : il appuie tout de suite sur le bouton à la place (sinon menacer de loin serait sans risque).
- **Si ça rate** : relâché, il appuie 3 s plus tard ; la clé déjà donnée reste au bandit jusqu'à la fin de la visite (fouille E22) ; **blessé ou tué avant la fin des 6 s, il ne donne rien** (hypothèse du créateur, `GAME_DESIGN.md` §4).
- **Police** : rien tant que l'employé est tenu ; ensuite son bouton, ou un témoin (client, passant, caméra) qui a vu la menace. **Chaleur** (décision du créateur du 07/11, 14 h 40) : un braquage, donc `BRAQUAGE_GERANT` (20, violence) envoyé au début de la menace (la première mise en joue, piste T04b A7, commit 49a77288), signalé seulement par un témoin ou par le bouton ; menace, clé puis caisse = un seul acte. À 6 s, le crime marqueur `OnCrime{Acte=MENACE_EMPLOYE_CLE, Auteur, Victime=employé, Lieu=position de l'employé}` (0 point, fouille E22).
- **PNJ** : l'employé lève les mains (geste `AnimationSequence_Cashier_Scared_HandsUp`, début, boucle, fin), puis montre ou tend la clé (`AnimationSequence_Cashier_Show_LeftSide` ou `_RightSide`, `AnimationSequence_Cashier_Handout`) ; les clients suivent les règles des civils.
- **On voit, on entend** : l'employé mains levées chez tous ; chez le bandit seulement, « Tenu en joue : 6 s » puis « Clé du coffre obtenue » (ou « Code de la réserve obtenu ») ; le point ouvert change d'aspect pour tous (fouille E16). **Réseau** : l'état du commerce garde `MenacePar` (le bandit) et `DebutMenace` (temps absolu du serveur, `GetServerWorldTimeSeconds`, `GameStateBase.h` l.72), répliqués avec le reste ; le compte de 6 s est calculé par chaque client d'après `DebutMenace` et affiché au seul bandit ; un joueur qui arrive voit l'employé mains levées, aucun compte, aucune vieille alarme.
- **Chiffres** : 8 m, 6 s, 3 s (QG, à mesurer dans les essais intégrés de la partie complète) ; 15° et 0,5 s : hypothèses ; colonnes `menace_portee_m`, `menace_s`, `menace_alarme_s`, `menace_cone_deg` de `Data/Commerces.csv` (vides pour `GUICHETIER` : chiffres de la banque) ; la chaleur : piste.
- **Carte** : tout commerce avec un employé à pied (pas le drive).
- **Liens** : fouille (E22, clé ; E21, le bouton est un dispositif à parade `MENACE`, coupé seulement tant que l'employé est tenu, pas 15 min) ; piste (chaleur) ; A6, A7, A8 ; jalon : **jeu complet**, avec le gérant final, son modèle, ses animations et ses réactions réseau, dans la V1 complète.
- **Essais** : `.Menace` (arme à feu à 7 m et 14° : pas d'alarme, clé à 6 s, `MENACE_EMPLOYE_CLE` une seule fois ; à 9 m ou à 16° : rien ; couteau à 5 m : rien ; depuis le trottoir ou une voiture : rien ; hors du cône 0,4 s : la menace tient, 0,6 s : bouton 3 s plus tard ; arme baissée, éloignement, tir : bouton 3 s plus tard ; frappé : bouton tout de suite ; complice qui force la caisse pendant la menace : pas de bouton ; une seule alarme par visite ; un seul `BRAQUAGE_GERANT` pour menace, clé et caisse ; blessé ou tué avant 6 s : rien donné ; clé gardée jusqu'à la fin de la visite ; un policier ne menace pas ; réseau : même état chez les deux invités, compte seulement chez le bandit ; serveur dédié ; tricheur : « Ouvrir avec la clé » sans clé, refusé ; visée forcée hors du cône, sans effet ; connexion pendant une menace : employé mains levées, aucun compte, aucune alarme).

### P1 — Gérant ou gérante

- **Vie normale** : arrive par la porte à son heure d'ouverture (celle de son lieu, décalée de 2 à 16 min de jeu), lève le rideau, se tient au comptoir, encaisse, essuie, range (gestes en jeu complet) ; ferme et repart à son heure. **Jamais absent pendant ses heures**, sauf après une fuite ou un vol (avis des joueurs [R28]).
- **Pendant un vol** : A3, A4, A6, A7, A8. Il peut être frappé ou tué, et parfois il riposte (A7). **Un moyen d'appeler toujours** tant qu'il vit : bouton, ou téléphone qu'on ne vole pas (T04b l.326 ; plan §4).
- **Retour** : à la fin de la recharge, ou 2 min après le départ du dernier bandit armé quand il a fui sans vol (A4, S2), si c'est encore l'heure d'ouverture. Tué : un proche reprend (S9).
- **Police** : le gérant donne la direction de fuite qu'il a vue ; dans la V1 complète, il reconnaît une tenue signalée (P6).
- **On voit, on entend** : jeu complet : le modèle final du gérant se tient au comptoir, lève les mains, dégaine, se met à couvert, se couche, tombe à sa mort et se déplace vers la porte de service (fuite), avec « Gérant » au-dessus ; il utilise le modèle final de la chaîne des civils et ses gestes.
- **Gestes (jeu complet), pris dans `Vendors_And_Customers`** : accueil `Cashier_Greeting_WaveHello` et `_Bow` ; encaisser `Cashier_FlatSceen_Inputs_Single` et `_Double` ; rendre la monnaie, servir et **remplir le sac** `Cashier_Handout` (début, boucle, fin) ; **mains levées** `Cashier_Scared_HandsUp` (début, boucle, fin) ; **se cacher derrière le comptoir** `Cashier_Scared_Hide` (début, boucle, fin) ; montrer `Cashier_Show_LeftSide/RightSide` ; oui et non `Cashier_Talk_HeadNod_Yes/No` (pour l'IA de la session ia-du-jeu) ; au café et au bar-tabac : `Bartender_Idle_Standing_HandsOnTable` (début, boucle, fin), `_ElbowLean` et ses gestes de parole, **essuyer le comptoir** `_WipeCounter` (avec le chiffon `SkeletonMesh_ClothRag`), mains levées `Bartender_Idle_Standing_Scared_HandsUp`. **Pas dans le pack**, mais déjà dans le projet (animations de Manny, `/Game/Characters/Mannequins/Anims/`) : dégainer `Pistol/MM_Pistol_Equip`, viser `Pistol/MF_Pistol_Idle_ADS`, tirer `Pistol/MM_Pistol_Fire`, frapper `Unarmed/Attack/MM_Attack_01` à `03`, touché `Rifle/HitReact/MM_HitReact_*` ; se coucher à plat, tomber, fuir : pnj-civils ou Game Animation Sample ; **demandés au créateur le 07/11** (fichier des demandes du bureau, partie « commerces, pour aller plus loin ») : sortir l'arme d'un étui ou de sous un comptoir, reculer derrière un abri arme en main ; appuyer sous le comptoir (en attendant : `Cashier_FlatSceen_Inputs_Single`). Écartés : bière et shaker (Q5 = A).
- **Reciblage des gestes sur Manny** (méthode vérifiée dans les en-têtes 5.8, sans Unreal) : un IK Rig par squelette, créé et réglé tout seul (`UIKRigController::GetController` et `SetSkeletalMesh`, `ApplyAutoGeneratedRetargetDefinition`, `ApplyAutoFBIK` : `Engine/Plugins/Animation/IKRig/Source/IKRigEditor/Public/RigEditor/IKRigController.h` l.56-62, l.367, l.372) ; un IK Retargeter de `/Game/Vendors_And_Customers/Demo/Mannequin/Character/Mesh/SK_Mannequin` (UE4 ; à ne pas confondre avec le mannequin UE5 du projet) vers `/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple`, créés par `UIKRigDefinitionFactory` et `UIKRetargetFactory` (`RigEditor/IKRigDefinitionFactory.h`, `RetargetEditor/IKRetargetFactory.h`), chaînes et os alignés tout seuls (`UIKRetargeterController::SetIKRig`, `AutoMapChains`, `AutoAlignAllBones` : `RetargetEditor/IKRetargeterController.h` l.41, l.77, l.286, l.439) ; puis tout le lot d'un coup par `UIKRetargetBatchOperation::RunBatchRetarget` (`RetargetEditor/IKRetargetBatchOperation.h` l.116-177, l.193-194 ; l'ancien `DuplicateAndRetarget` est déprécié en 5.8, l.205). C'est la méthode « une seule fois, en lot » de la session pnj-civils (`TASKS/TM2-methode-civils.md` l.59) : le civil a les os de Manny (l.48), donc les gestes reciblés jouent sur les gérants. **Fait par pnj-civils** (décision de la coordinatrice, 07/11) : un seul reciblage de tout le pack (dont les 78 gestes d'employés : caisse, barman, serveur, cuisinier), pendant son tour d'Unreal, dans le dossier commun `Content/Animations/Reciblees/Vendors_And_Customers` (224 animations, noms gardés `AnimationSequence_…`, sans les 22 gestes de bière, de shaker et d'ivresse : accord de pnj-civils du 07/11) ; **les commerces ne reciblent rien** et prennent les gestes là : **enregistrés le 07/11** (commit ab21b27 de pnj-civils ; 224 animations vérifiées par leurs noms, dont toute la liste des commerces ; recibleur `/Game/PNJ/Animations/Reciblage/RTG_UE4_vers_Manny`). **À surveiller** (contrôle de pnj-civils) : l'avant-bras garde un décalage de 8 à 11° (coude un peu plus ou moins plié) ; à l'étape 5 de T06c-2, chaque geste où la main touche le comptoir (`Bartender_…_HandsOnTable`, `_WipeCounter`, `Cashier_FlatSceen_Inputs`, `Cashier_Handout`) est contrôlé sur le vrai comptoir : la main ne traverse pas et ne flotte pas (critère 5 de TM2) ; sinon, la hauteur de la main se corrige par la hauteur du comptoir posé, ou par un réglage du recibleur demandé à pnj-civils. **Accessoires tenus** (chiffon, plat, burger, part de pizza, balai : les `BP_*_Mann` du pack sont réglés sur la main du mannequin UE4) : les commerces les recalent sur la main de Manny à l'étape 5 de T06c-2 (os `hand_r` ou `hand_l`, décalage mesuré au tour d'Unreal, écrit dans une colonne `accroche` de `Data/Nourriture.csv` pour les aliments et de `Data/Commerces.csv` pour le chiffon et le plat) ; la liste ci-dessus (les gestes du gérant d'abord) a été envoyée à pnj-civils comme ordre de priorité. Contrôle : chaque geste joue sur le gérant sans pied qui glisse ni bras qui traverse le corps (critère 5 de TM2).
- **Si ça rate** : la porte de service est bloquée par un joueur : il se cache derrière le comptoir et appelle quand même (15 s).
- **Méthode** : **la classe de civil de TM2** (personnage avec la santé, la mort et le corps des civils, contrôleur IA sur le serveur seulement), avec un rôle « commerce » : immobile au comptoir, déplacement et tick coupés tant qu'il ne réagit pas, réagit aux événements des commerces, ne vole jamais (accord de la session pnj-civils du 06/11). Les places (comptoir, clients, file) sont réservées par un simple tableau du serveur tenu par les commerces, pas par des Smart Objects (étude §6). Points de passage de l'intérieur (comptoir, porte de service, dehors). **Dans l'environnement final** : accord de la session pnj-civils du 06/11 : `AHotPointCivil` (`Source/HotPoint/Ville/Pietons/`), santé par `UHotPointSante` (« mis à terre » = mort pour un civil), corps 180 s, fouille (E 4 s), riposte par `RecevoirDegats` avec le pion du civil pour auteur, état répliqué `EEtatCivil` (Marche, Au poste, Alerté, Mains levées, Défense, Couché, En fuite, Appel, Mort) piloté par le rôle « commerce » au moyen d'une petite interface (plan de `TASKS/TM2-circulation-pietons.md`). Les **chances de riposte restent dans `Data/Commerces.csv`** (une ligne par type) : le rôle « commerce » tire la riposte et demande au civil de passer à « Défense » (accord de pnj-civils le 06/11 : une seule source par chiffre ; sa ligne « commerce » de `Data/PNJ/Roles.csv` ne garde que le commun, sans chance).
- **Chiffres** : délai d'appel lu dans la table de la piste (ligne `TEMOIN`, 15 s) ; fermeture après une fuite : S2.
- **Carte** : ses places viennent de l'intérieur (`Data/Interieurs/Reperes_Interieurs.csv`) ; dans l'environnement final, **les commerces posent un employé final dans chaque type de lieu qui en prévoit un**, `SUPERETTE_QUARTIER` (caissier, type `SUPERETTE`) et `ARMURERIE_QUARTIER` (armurier, type `ARMURERIE`) ; la maison n'en a pas (accord de la fouille du 07/11, réponse B du créateur) ; leurs places, `COMPTOIR` (employé, face à l'entrée), `PORTE_SERVICE` (fuite) et `ARME_GERANT` (étui), sont des repères **aux colonnes de `Reperes_Interieurs.csv`** (`lieu, type_lieu, nom, x_m, y_m, z_m, lacet_deg, notes`), définis dans `Data/Interieurs/Reperes_Interieurs.csv` (repères du contenu final, avec les points de fouille et dispositifs ; caisse à 0,8 m devant le comptoir, côté salle) ; l'essai `.Pose` vérifie que l'étui se voit depuis l'entrée (vue à 1,65 m, comme le vérificateur des intérieurs).
- **Liens** : coût (S3) ; TR1 : rien de plus que les liens communs.
- **Essais** : `.VolOuvert`, `.Horaires`, `.Reseau` (les deux invités voient le même gérant faire la même chose), `.Connexion`.

### P2 — Serveur ou serveuse de terrasse (café, bar-tabac ; jeu complet)

- **Bandit** : il se vole, se braque, se frappe ou se tue comme un civil (sa caisse de serveur est un objet de civil de TM2 ; règles de la session pnj-civils).
- **Police** : reçoit son appel.
- **PNJ** : va et vient entre le comptoir et la terrasse ; pendant un vol vu, fuit et appelle (`TEMOIN`, Qui = `CLIENT`), une fois, ou se défend selon la règle des civils (15 % des volés, `TASKS/TM2-circulation-pietons.md`).
- **On voit, on entend** : plateau, tablier (Q8) ; le serveur `CIVIL_14` existe, une serveuse est à faire. Gestes (jeu complet, `Vendors_And_Customers`, reciblés comme P1) : tenir un plat `Server_Idle_HoldingFood`, le poser `Server_PlaceFoodOnTable_LeftSide/RightSide`, parler `Server_TalkGesture_*`, balayer la terrasse `Server_Broom_Sweep` (balai `StaticMesh_Broom_hand_l_attach`).
- **Si ça rate** : bloqué : il appelle sur place.
- **Chiffres** : 1 par café et bar-tabac ; délai d'appel de la piste.
- **Carte** : terrasse du commerce.
- **Liens** : coût (S3) ; règles des civils (vol, défense, mort).
- **Essais** : `.VolOuvert` (T06c-2).

### P3 — Clients (jeu complet)

- **Bandit** : ce qu'ils portent se vole comme sur tout civil (session pnj-civils).
- **Police** : reçoit leurs appels.
- **PNJ** : civils de TM2 qui entrent, attendent (file), paient, consomment (comptoir ou terrasse), sortent ; pendant un vol vu : ils fuient et appellent une fois, ou se défendent selon la règle des civils (15 % des volés, `TASKS/TM2-circulation-pietons.md`) ; braqués, ils obéissent comme tout civil (`BRAQUAGE_CIVIL`, la caisse ne se vide pas) ; « À terre ! » les couche (A8).
- **On voit, on entend** : toute la palette des civils, rien de lié au commerce. Gestes (jeu complet, `Vendors_And_Customers`, reciblés comme P1) : regarder les rayons `Customer_Standing_BrowsingItems01/02` ; assis : manger (`Customer_Sit_Chair_Eat_Burger`, `_Pizza`, `_withKnifeFork`), boire une tasse (`Customer_Sit_Chair_Drink_Cup_Sip`), avoir peur (`Customer_Sit_Chair_Scared`) ; accoudé au comptoir (`Customer_Lean_OnBar_*`) ; tabourets (`Customer_Sit_Stool_*`, sans verre de bière) ; mains en l'air (`Customer_Lean_OnBar_*_Scared_HandsUp`, `Customer_Sit_Stool_Scared_HandsUp`). Écartés : bière, ivresse, danse (Q5 = A).
- **Si ça rate** : un client bloqué dans la file sort par la porte d'entrée.
- **Chiffres** : 0 à 2 à la fois par petit commerce (Payday 2 [R8]).
- **Carte** : places `CLIENT_1`, `CLIENT_2`, `FILE_1` de l'intérieur.
- **Liens** : budget de 60 civils (S3).
- **Essais** : `.VolOuvert`, `.Charge15` (T06c-2).

### P4 — Policier IA posté (grandes surfaces, version 1)

- **Bandit** : il l'évite ou le distrait ; le toucher est une violence.
- **Police** : règles de T07c (Ibrahim) et de la décision 7 (un seul grand coup gardé à la fois).
- **PNJ** : —.
- **On voit, on entend** : un policier en uniforme à l'entrée.
- **Si ça rate** : aucune place de police libre : personne n'est posté (décision 2 de la carte vivante).
- **Chiffres** : 1 (plan §3).
- **Carte** : place `POSTE_POLICIER` de l'intérieur.
- **Liens** : `VU_VIGILE` (piste).
- **Essais** : `.GrandeSurface` (avec T07c).

### P5 — La brique « gérant » pour les autres lieux (jeu complet, version 1)

- Le gérant de P1 (classe, réactions, horaires) sert aussi aux commerçants des autres lieux du plan (§4), chacun dans la fiche de sa session : **bijoutier** et **vendeur de la concession** (grands-coups, T06g) ; **guichetier** (banque, TB1) ; **vendeur de la boutique** et **garagiste** (argent-sac, TE1) ; **agent d'accueil** (commissariat, T08c). L'**armurier** est ici (L11). **Version 1, proposés par l'argent-sac le 07/11 et acceptés** (idée du créateur) : le **marchand clandestin**, qui vend des objets illégaux contre de l'argent sale (T06s MC1 ; le lieu par carte-tm3), et un **receleur** par filière de blanchiment (bijoutier, casse auto, galerie-bar ; T06s BL1) : les commerces font leur PNJ au comptoir avec cette brique ; ce qu'ils vendent ou achètent, et à quel prix, reste à l'argent-sac ; leurs lignes de profil dans `Data/Commerces.csv` sont écrites à T06c-3, avec l'argent-sac. Leurs horaires (bijouterie, banque) sont fixés par leurs sessions dans `Lieux.csv`.
- **Profils** : chaque ligne de `Data/Commerces.csv` règle la réaction. Accord avec la banque (06/11, `TASKS/TB1-banque.md` B3, B5, B24, B25) : ligne `GUICHETIER`, bouton muet à 0 s dès qu'il se méfie (`zone_alarme` = `ZONE_PRIVEE`, alarme muette : colonne `alarme_bouton_muette` du lieu chez la fouille) ; braqué, il lève les mains et remplit le sac avec sa caisse (même durée que A6 ; crime `BRAQUAGE_GERANT`, comme tout gérant, T06a et TB1 B5) ; **il ne riposte jamais** (0 %) ; frappé, il se couche (état « Couché » des civils) ; tué, il suit la règle des corps des civils et un remplaçant vient à la fin de la recharge ; **tenu en joue** à moins de 8 m pendant 6 s, il donne le code du coffre au bandit, qui l'entre lui-même au boîtier (règle du QG du 07/11, reprise par la banque, TB1 ; ses chiffres sont ceux de la banque, colonnes `menace_en_joue_m` et suivantes de TB1 : les colonnes de menace de la ligne `GUICHETIER` de `Data/Commerces.csv` sont laissées vides) ; la suite (temporisation, alarme) est à la banque (TB1 B25) ; « À terre ! » le couche (QB7 B). 2 guichetiers. La fouille reconnaît tout crime `Alarme` qui ne vient pas d'elle (T06a E5) ; le crime du bouton porte seulement `Auteur` = le bandit.
- **Tenue signalée reconnue et marque du boucher** (P6, version 1) : proposées aux sessions de la brique (banque, grands-coups, argent-sac, commissariat) pour leurs commerçants ; chacune dit oui ou non. **Banque (06/11 au soir)** : oui pour la tenue reconnue (le guichetier appuie sur son bouton muet) ; la marque est sans objet (la banque ne sert rien aux joueurs) ; tir d'intimidation : oui (0,5, sur le remplissage du sac seulement) ; pas d'enregistreur ; guichetier frappé → « Couché ».
- Essais : ceux de chaque session ; la brique garde les siens (`.VolOuvert`).

### P6 — Tenue signalée reconnue, et marque du boucher (version 1)

- **Règle** (réponse du créateur à la question 7 : A ; étude §8.7) : en version 1, les signalements notent la tenue (piste, `GAME_DESIGN.md` §5). Un commerçant qui voit entrer un **recherché qui correspond à sa tenue signalée** (la piste sait s'il « correspond » ou « ne correspond plus ») **appuie sur le bouton** (`ALARME_LIEU`), comme dans GTA V, RDR2 et Mafia II [R6][R2][R12]. Changer de tenue l'évite. Une fois par entrée du bandit : il n'y a pas de visite sans vol, c'est l'exception à la règle 9.
- **La marque du boucher** (mélange, étude §8 ter ; marchands de KCD2 qui refusent le voleur reconnu [I10] ; Hostilité de Red Dead Online [I25]) : si la description garde le motif « commerçant tué » (accord de la piste, T04b A8 : la description retient le motif le plus grave signalé avec elle, `GERANT_TUE` en tête ; le serveur des commerces le lit), le commerçant **refuse aussi de le servir** (« On ne vous sert pas »). Rien de magique : il reconnaît la tenue diffusée, pas la personne ; un bandit qui a changé de tenue n'est plus reconnu.
- **Bandit** : il voit sa tenue signalée (icône de la piste, `GAME_DESIGN.md` §5 « ce qui le trahit ») : il sait que les commerçants le reconnaîtront.
- **Police** : l'alarme du lieu, avec la description de la piste.
- **On voit, on entend** : le commerçant qui recule et appuie sous le comptoir ; sa réplique de refus (S7).
- **Si ça rate** : tenue changée : rien ; bandit non recherché : rien (un commerçant ne sait pas qui est recherché, Q3 = A).
- **Chiffres** : une alarme par entrée ; aucun autre.
- **Carte** : tous les commerces avec un commerçant.
- **Liens** : piste (tenue signalée, « correspond », type du signalement) ; TR1 : rien (la chaleur est à la piste).
- **Essais** : `.Reconnaissance` (T06c-3 : tenue signalée → alarme à l'entrée, une fois par entrée ; tenue changée → rien ; « commerçant tué » → refus d'achat ; non recherché → rien ; réseau ; tricheur : demande d'achat envoyée directement par un bandit refusé, refusée).

### O1 — Caisse

- Objectif `CAISSE` de la fouille. **Ouvert** : disponible, sous les yeux du gérant (A4). **Fermé, ou pendant une visite commencée fermé** : « Vide : la recette est au coffre » (`disponible_si` = `CAISSE:OUVERT`).
- Chiffres : grande 40-120, petite 25-75, drive 50-150, **pharmacie 100-200** (QG, fouille E23) ; caisse et coffre au même montant (règle de la fouille, d'après qb-storerobbery [B38]) ; lignes envoyées à la fouille le 06/11.
- Modèle : caisse `SM_CashRegister` sur le comptoir de caisse `StaticMesh_CashierCounter` ou un comptoir `SM_Counter_2` à `_5` (packs du 07/11).
- Essais : `.VolOuvert`, `.Ferme`.

### O2 — Coffre du bureau

- Objectif `COFFRE_BUREAU`, dans l'arrière-boutique ; disponible ouvert ou fermé ; ouvert, il est derrière le gérant (l'attaquer sous ses yeux = bouton) ; **la clé donnée sous la menace l'ouvre en 1 s** (A9, fouille E22). Le coffre lui-même : modèle de la fouille.
- Chiffres : grand 40-120, petit 25-75.
- Essais : `.Ferme`, `.VolOuvert`.

### O3 — Stock de cartouches (bar-tabac)

- Objectif `STOCK`, derrière le comptoir ; 10 à 30 cartouches de 9 pièces, rangées dans le sac (`CARTOUCHES` : du butin, en piles de 10, soit 1 à 3 emplacements : hypothèse de l'argent-sac pour jeu complet, T06s, commit 7ef9d92), comptées en argent à la mise à l'abri. Modèle : `SM_CigarettePackage1/2` (`StorePropsCollection`), empilés en cartouches ; marques effacées si le pack en a (contrôle à l'œil au premier tour d'Unreal).
- Essais : `.Ferme`.

### O4 — Bouton d'alarme

- Sous le comptoir ; seul le gérant s'en sert (A4, étape 2). C'est l'alarme du lieu (T06a E5), **muette** depuis le 07/11 : le QG appelle le bouton de l'employé une « alarme silencieuse » (`GAME_DESIGN.md` §4 ; en vrai, les boutons d'alerte des buralistes préviennent la police sans bruit [Rr29]) ; colonne `alarme_bouton_muette` = 1 du lieu chez la fouille (demandée le 07/11), comme le guichetier de la banque. Le forçage d'une porte ou d'un objectif garde la sonnerie (100 m, 180 s, lampe rouge). **Rien de caché** (règle 12) : le bandit voit le geste du gérant et une icône d'alarme au-dessus de lui pendant 3 s. C'est un dispositif à parade `MENACE` (A9 ; fouille E21). On ne peut pas l'empêcher.
- Essais : `.VolOuvert`.

### O5 — Rideau de fer et panneau

- Rideau levé : ouvert. Baissé : fermé (horaires, « FERMÉ — ouvre à 7 h »), fermé après une fuite (« FERMÉ — réouverture dans N min »), ou vidé (plaque de la fouille « VIDÉ — réassort dans N min »). Les textes « FERMÉ » sont écrits **sur le rideau** (repère `RIDEAU` de l'intérieur), la plaque « VIDÉ » de la fouille reste à sa place : rien ne se superpose (accord de la fouille du 06/11). Il ne baisse que quand plus aucun joueur n'est dedans : **il n'enferme jamais personne**. Panneau d'horaires sur la porte (Bully [R31]).
- jeu complet : texte 3D (`UTextRenderComponent`) ; jeu complet : panneau dans le style des enseignes ; rideaux `SM_Commercial_Shutters_*`.
- Essais : `.Pose`, `.Connexion`, `.Rattrapage` (rideau baissé sans animation pour celui qui arrive).

### O6 — Portes (entrée, service)

- Entrée : ouverte pendant les heures ; fermée à clé sinon (crocheter, forcer : A5) ; après effraction, ouverte jusqu'à la fin de la recharge. Service : pour le gérant seulement (fuite).
- Essais : `.Ferme`, `.VolOuvert`.

### O7 — Présentoirs et aliments

- Un présentoir par aliment ; aliments par commerce dans `Data/Nourriture.csv` :

| Aliment | Taille | Soin | Prix | Où |
| --- | --- | --- | --- | --- |
| Café | petit | +10 | 1 | café, bar-tabac, boulangerie, station, grande surface |
| Canette | petit | +10 | 1 | bar-tabac, supérette, station, snack, grande surface |
| Croissant | petit | +10 | 1 | boulangerie, café, supérette, grande surface |
| Barre | petit | +10 | 1 | supérette, station, bar-tabac, grande surface |
| Sandwich | moyen | +25 | 2 | boulangerie, café, bar-tabac, supérette, station, snack, grande surface |
| Part de pizza | moyen | +25 | 2 | boulangerie, snack, grande surface |
| Assiette | repas | +50 | 4 | snack, café (sur place) |
| Menu | repas | +50 | 4 | restaurant rapide (dans la voiture) |

- **Les pansements ne sont plus une nourriture** : depuis le QG du 07/11, ce sont des **soins** (+15 en 2 s), trouvés en fouillant la pharmacie (L6, fouille E23), pas vendus (ligne `PANSEMENTS` retirée de `Data/Nourriture.csv` le 07/11).
- **Modèles** (colonne `modele` de `Data/Nourriture.csv`, pris dans les packs du 07/11 sans copie, retouchés par instance de matière dans `Content/Commerces/Aliments/` si une marque se voit) : café `SM_Cup1` ; canette `SM_Soda` ; barre `SM_ChocolateBar` ; part de pizza `StaticMesh_PizzaSlice` (tenue en main : `_hand_l_Attach`) ; menu `StaticMesh_Burger` (tenu : `_hand_r_Attach`) ; **à faire** : croissant (Poly Haven, CC0, sur le « oui » du créateur), sandwich jambon-beurre (assemblé depuis `SM_Baguette` et `SM_Meat1`), assiette (assemblée sur `StaticMesh_Plate`) : chemins `Content/Commerces/Aliments/SM_Croissant`, `SM_Sandwich`, `SM_Assiette`. Cuisson (le CSV nomme les modèles par leur chemin) : **faite par la coordinatrice le 07/11** (commit 2e503f7) pour les seuls sous-dossiers utilisés, `/Game/StorePropsCollection/StaticMeshes/GroceryPack`, `.../OfficeSmallProps`, `/Game/Vendors_And_Customers/Props/Food`, et `/Game/Animations/Reciblees` (gestes reciblés) ; ni les packs entiers, ni la carte de démonstration, ni le mannequin UE4.
- Essais : `.Achat`, `.Etalage`.

### O8 — Caméra du commerce

- **C'est un dispositif de surveillance** (QG, 07/11 ; `GAME_DESIGN.md` §4) : sa présence est écrite **par lieu dans `Data/Dispositifs.csv`**, et **c'est le dispositif de la fouille qui signale** (`CAMERA_LIEU`, 2 s, 10 m, tenue notée en version 1 : T06a E21) : **une seule source**, les commerces n'envoient aucun signalement de caméra et lisent seulement son état, sans appel entre modules (accord de la fouille du 07/11) : **présente** = une ligne caméra de `Data/Dispositifs.csv` dans leur lieu ; **coupée** = à la réception du crime `OnCrime{Acte=SABOTAGE, Lieu dans le commerce}`, pendant le `revient_apres_s` de cette ligne ; le coffret coupe toutes les caméras du lieu, `CAMERA_ENTREE` comprise. La colonne `camera` de `Data/Commerces.csv` est retirée le 07/11. Proposé à la fouille (07/11) : bar-tabac, station et armurerie en caméra fixe ; pharmacie et grandes surfaces en caméra tournante (QG) ; la supérette en caméra fixe si la fouille suit le QG. **Neutralisée** (coupée au coffret ou aveuglée, QG) : elle ne signale plus, la caméra de l'entrée non plus, et l'enregistreur n'enregistre plus (O12), jusqu'à son retour (15 min, hypothèse du QG, `revient_apres_s` de la fouille). Modèles : `SM_CCTV` et `SM_CCTV_Camera` (`StorePropsCollection`), ou `SM_DomeCam`.

- **Autocollant « vidéoprotection »** sur la porte de chaque commerce à caméra (mélange, étude §8 ter : le risque se lit avant d'entrer, comme les indices de Hitman Freelancer [I21]) ; jeu complet : texte 3D ; jeu complet : autocollant dessiné, sans logo réel, posé par le code au repère `PORTE_ENTREE`. **Caméra de l'entrée** (repère `CAMERA_ENTREE`, cône et portée de 30 m, `camera_entree_portee_m`) : elle ne signale rien en direct, elle remplit l'enregistreur (O12).
- Essais : `.Ferme` (crochetage filmé), `.VolOuvert`, `.Pose` (autocollant présent seulement s'il y a une caméra).

### O9 — Enseigne et nom affiché

- jeu complet : le nom vient de la colonne `nom_affiche` de `Lieux.csv` (fouille) ; il sert aux appels radio. jeu complet : enseigne dessinée sans marque ; les lettres F, J, K, Q, W, X, Y, Ç, le tiret et les chiffres ont été ajoutés à `_CAPITALES` par la session carte le 06/11 (vérifié par elle : « CAFÉ BAR-TABAC », « KEBAB »).
- Essais : `.Pose` (nom présent) ; contrôle visuel de la session carte.

### O10 — Portique antivol (grandes surfaces, version 1)

- Sortir avec un aliment pris à l'étalage : `ALARME_LIEU` (le portique sonne).
- Essais : `.GrandeSurface`.

### O11 — Arme du gérant, étui visible et couvertures

- **Qui est armé** (mélange, étude §8 ter ; colonne `gerant_arme` de `Data/Commerces.csv`) : `OUI` pour l'armurerie (armurier au fusil à pompe dans Mafia II [G19], riposte 70 % [G45]), le bar-tabac (avec la supérette, le petit commerce le plus braqué à l'arme à feu en France [Rr8] ; carabine dans certains bars de Mafia II [G19]) et la station (ouverte 24 h sur 24, comme la supérette de nuit : choix de jeu, option C de la question 9) ; `NUIT` pour la supérette : armée toute la journée si son lieu est ouvert la nuit (ses heures dans `Lieux.csv` couvrent 3 h du matin) ; `NON` pour les autres ; jamais le pharmacien ni le guichetier (chance 0). En vrai, la gendarmerie déconseille de s'armer [Rr25][Rr26] : c'est un choix de jeu. **Pendant la méfiance** (1 h réelle, `mefiance_s`, après un braquage ou un meurtre dans le commerce), tout commerce s'arme, sauf ceux dont la chance vaut 0 (KCD2 [I10] ; réel [Rr23] ; hypothèse réglée à l'essai).
- **Bandit** : il peut prendre le pistolet dans l'étui (E 1 s, comme ramasser), commerce ouvert seulement : **c'est un vol** (règle 5 : il devient recherché), acte `VOL_ETALAGE` (2 : l'arme laissée dans l'étui ; accord de la piste du 06/11 au soir, T04b : pas d'acte à part ; prise pendant un braquage : comprise dans `BRAQUAGE_GERANT` ; elle n'est jamais prise sur un gérant vivant (elle est dans l'étui ou tombée : sinon ce serait `VOL_CIVIL_ARRACHE` 5) ; dehors, elle rend recherché comme toute arme sortie) ; sous les yeux du gérant, c'est une attaque vue (A7 : il frappe ou sonne) ; gérant mort : rien de plus. Le bandit reçoit le pistolet et **12 munitions** (un chargeur, `Data/Armes.csv`) par `IHotPointPorteur::Ajouter` (ligne `ARME`) puis `OnArmeTrouvee` (argent-sac, T06s S5), avec la règle des 2 armes (`GAME_DESIGN.md` §6 : la 3e remplace l'arme en main).
- **Commerce fermé** : l'étui est vide, le gérant emporte son arme : on ne récolte pas des pistolets la nuit.
- **Police** : un policier ne touche pas à l'arme d'un gérant vivant ; il saisit (E) celle qui est tombée d'un gérant mort, comme une arme au sol (scellés).
- **PNJ** : le gérant ne la prend que pour riposter (A7) ; **sans son arme** (prise ou absente), il frappe au lieu de tirer.
- **On voit, on entend** : l'**étui noir fixé derrière le comptoir**, visible depuis l'entrée : plein quand le gérant est armé, vide sinon (commerce non armé, fermé, ou arme prise) ; le gérant qui le saisit pour riposter. jeu complet : une forme simple, pleine ou vide ; jeu complet : l'étui `SM_Pistol_GunCase` ouvert (couvercle `SM_Pistol_GunCase_Lid`), avec ou sans le pistolet de `ModernGunsBundle` dedans (déjà dans le projet).
- **Si ça rate** : bandit qui a déjà 2 armes : la 3e remplace celle en main (règle du créateur ; la session interieurs l'a corrigé chez elle, 06/11 au soir). Prise à plus de 2 m : refusée.
- **Chiffres** : qui en a une : ci-dessus (`gerant_arme`) ; méfiance 1 h (`mefiance_s` 3 600) ; 12 munitions ; l'arme prise **revient 10 min plus tard** (`arme_retour_s` 600 : la même durée que la recharge des lieux, T06a E9), pour qu'on ne récolte pas des armes sans fin.
- **Couvertures** : au moins 2 par commerce, une de chaque côté du comptoir, et une par allée dans la grande surface (hypothèse de mise en scène, réglée à l'essai ; repères `COUVERTURE_1..n` de la session interieurs, qui arrêtent les balles).
- **Carte** : repère `ARME_GERANT` (derrière le comptoir, côté gérant, **visible depuis l'entrée** : changement demandé à la session interieurs le 06/11 au soir) dans tous les commerces à comptoir.
- **Liens** : règle des 2 armes ; chaleur (`VOL_ETALAGE`) ; saisie à l'arrestation ; TR1 : `FinMefiance` et le retour de l'arme, en temps universel.
- **Essais** : `.Riposte` (le gérant prend l'arme ; sans elle, il frappe) ; `.ArmeGerant` (`OUI`, `NON`, `NUIT` à heure forcée ; étui plein ou vide, pareil chez les deux invités ; vide quand c'est fermé ; prise par un bandit : vol, recherché, 12 munitions, 3e arme qui remplace ; revient 10 min plus tard ; prise à 10 m refusée ; un policier ne prend pas l'arme d'un gérant vivant) ; `.Mefiance`.

### O12 — Enregistreur de la caméra (jeu complet)

- **Pourquoi** (mélange, étude §8 ter) : donner aux policiers humains une raison d'aller sur la scène du crime, avec un indice qu'on n'a que là, et que le bandit peut effacer (comme la vidéo de GTA VI [I1][I2]).
- **Ce qu'il garde** : la caméra de l'entrée (O8 : repère `CAMERA_ENTREE`, cône, 30 m, ligne de vue vérifiée par le serveur, `World.h` l.2161) note chaque voiture dont un joueur descend ou dans laquelle il monte (événements `OnDescendu` et `OnMonte` de Core, `Core/HotPointEvenements.h` l.65-67), avec l'heure du serveur ; mémoire des **5 dernières minutes** (`enregistreur_memoire_s` 300, hypothèse réglée à l'essai), sans lien avec une visite. La caméra de l'intérieur note les bandits filmés pendant un délit (O8). En version 1, la tenue aussi.
- **Police** : un policier (le serveur vérifie le camp) : « E — Consulter l'enregistreur (3 s) » (`enregistreur_consulter_s`), une fois après chaque délit filmé. Pour chaque bandit filmé encore recherché, la voiture où on l'a vu monter ou descendre est envoyée à la piste, **seulement si elle est plus récente que sa description actuelle** (sinon l'enregistreur aiderait le bandit). S'il roule toujours avec, il « correspond » de nouveau (étiquette rouge à 50 m, `GAME_DESIGN.md` §5 et §8) ; s'il en a changé, il « ne correspond plus ». **Accord de la piste du 06/11 au soir** (T04b S21) : `OnRapport{Source=ENREGISTREUR, Qui=POLICIER, Bandit, Voiture, HeureObservation}`, sans position, ni cercle, ni chaleur ; appel radio « [Enregistreur] <lieu> : <voiture> » ; ligne `ENREGISTREUR` de `Signalements.csv` (piste) ; c'est la piste qui compare l'heure à celle de la description.
- **Bandit** : « Maj + E — Casser l'enregistreur (2 s) » (`enregistreur_casser_s`, comme forcer, `GAME_DESIGN.md` §4) ; c'est une attaque d'un objet du commerce : elle ouvre une visite (cassé jusqu'à la fin de la recharge, même s'il est cassé avant tout vol), et sous les yeux du gérant, il frappe ou sonne (A4, étape 2) ; acte `DEGRADATION` 2, un délit (accord de la piste, T04b A5). Ses choix : perdre 2 s dans le bureau, venir à pied, se garer hors du champ de la caméra de l'entrée, ou changer de voiture ensuite.
- **PNJ** : le gérant (A4).
- **On voit, on entend** : le boîtier et son petit écran allumé dans le bureau (`SM_PC`, `SM_Keyboard`, `SM_Mouse` de `StorePropsCollection`) ; cassé : écran noir et étincelles (les deux camps le voient) ; « E — Consulter l'enregistreur (3 s) » chez le policier. Il n'existe que si le lieu a une caméra dans `Data/Dispositifs.csv` (O8), et n'enregistre rien tant qu'elle est neutralisée.
- **Si ça rate** : consultation lâchée avant 3 s : rien ; bandit venu à pied : « à pied » ; aucun bandit filmé : « rien d'enregistré ».
- **Chiffres** : 3 s ; 2 s ; 30 m ; 5 min ; une consultation par délit filmé (colonnes de `Data/Commerces.csv`, avec `enregistreur` = 1 pour les commerces à caméra).
- **Carte** : repère `ENREGISTREUR` dans le bureau et repère `CAMERA_ENTREE` des commerces à caméra (demandés à la session interieurs le 06/11 au soir).
- **Liens** : piste (source `ENREGISTREUR`, description) ; camp du joueur ; recharge du lieu ; TR1 : rien.
- **Essais** : `.Enregistreur` (voiture gardée dans le cône à 30 m, pas à 40 m ni derrière un mur ; mémoire de 5 min ; consulter : policier seulement, 3 s, une fois, description mise à jour seulement si plus récente ; casser : 2 s, ouvre une visite, gérant qui réagit, plus rien à consulter ; réseau ; tricheur : bandit qui consulte, policier qui casse, consulter à 10 m ; connexion : un joueur qui arrive voit l'écran noir).

### S1 — Horaires (décision 6)

- **Une seule source** : les heures de chaque lieu dans `Lieux.csv` (`ouvert_de_h`, `ouvert_a_h`, écrites par la fouille à ma demande, décalées de 2 à 16 min de jeu par lieu ; accord de la fouille du 06/11). Une fonction pure du module Data, `EstOuvert(ligne, heure)` (écrite par la session commerces), gère le passage de minuit.
- **Une seule heure** : l'heure du **ciel** (`AHotPointCiel`, session carte, décidée par le serveur, la même pour tous ; plan §5.8). L'horloge commune du module Data, `UHotPointHorloge` (écrite par la session commerces), **ne tient aucune heure à elle** : le ciel lui donne sa référence au démarrage, à chaque `ForcerHeure` et chez chaque client à la réception (accord de la carte, 06/11), et elle la traduit en « ouvert / fermé, jour / nuit » pour les commerces et les objectifs de la fouille. **Une journée de jeu dure 2 h réelles : 1 h de jeu = 5 min réelles** (décision du créateur à son essai du 06/11, `GAME_DESIGN.md` §6, commit 430cdea7). Heures vides = pas d'horaires = toujours ouvert lorsqu'un lieu est défini comme ouvert en permanence ; deux heures égales (0 h-0 h) = toujours fermé ; sans ciel, une plage d'heures compte comme ouverte (règle écrite avec la fouille, T06a E14). La carte fait l'horloge à l'écran.
- Le **gérant et le rideau** : le commerce est ouvert = dans ses heures, **et** pas en recharge après un vol, **et** pas fermé après une fuite. Les **objectifs** de la fouille suivent sa règle à elle (« OUVERT » = dans les heures, et pas pendant une visite commencée fermé : règle de la fouille, T06a, commit 42690b5) : pendant un vol de jour, les autres objectifs restent disponibles jusqu'à la fin de la visite, même si le rideau ne baisse qu'après le départ des joueurs ; colonne `quand` de `Butin.csv` laissée vide pour les commerces.
- Horaires (heure de jeu ; temps réel ouvert sur une journée de 2 h) : bar-tabac 7 h-20 h (65 min) ; café 7 h-1 h (90 min) ; supérette 6 h-0 h (90 min), une 24 h sur 24 ; boulangerie 7 h-20 h (65 min) ; snack 7 h-1 h (90 min) ; pharmacie 9 h-20 h (55 min ; QG du 07/11, hypothèse), plus de pharmacie de garde ; station et drive 24 h sur 24 ; grandes surfaces 8 h 30-20 h 30 (60 min) ; armurerie 8 h-20 h (60 min). Le décalage de 2 à 16 min de jeu dure 10 à 80 s réelles. Sources : étude §7.
- **Commerces dans la carte finale** : un seul commerce par emplacement. Son état ouvert/fermé dépend de l'horloge commune et des horaires de `Lieux.csv` ; la recharge et les fermetures après fuite ou braquage sont gérées par le serveur. Aucun doublon artificiel ouvert/fermé n'est créé.
- **Essai du créateur** sur la ville neuve : heure de départ forcée à 10 h par le lanceur (`ForcerHeure`), sinon le serveur part à 19 h 30.
- **Décisions actives** : les commerces suivent l'horloge commune du jeu et leurs horaires définis dans les données. La carte de production est la ville complète. Les anciennes variantes sans horloge et les doublons de démonstration sont abandonnés.
- Essais : `.Horaires` (heure forcée : ouverture, fermeture, passage de minuit, décalage, jamais ouvert pendant une recharge).

### S2 — État, fermeture, rattrapage

- État par commerce : `Ouvert`, `Ferme`, `FermeApresFuite`, `FermeApresMort` (S9), `Vide` (recharge) ; `FinFermeture` et `DebutAlarme` en temps absolu du serveur ; `bGerantPresent`. Acteur en sommeil réseau, réveillé à chaque changement (étude §6). La recharge est celle du lieu : le commerce la recalcule avec la même règle (début à la première alarme ou à la première fouille finie, durée `restock_s` de `DT_Lieux`), d'après `OnCrime` et `OnFouille`.
- Fermeture après une fuite **avec** vol : jusqu'à la fin de la recharge du lieu ; **sans** vol : 2 min après le départ du dernier bandit armé (A4 ; les 10 min des scripts [B43] et du réel [R51] valent pour un vol : sans vol, une arme sortie n'est pas un délit, et la gêne doit rester courte).
- Un joueur qui se connecte en cours de partie, ou qui revient dans le rayon, voit le bon état, le bon compte à rebours, aucune vieille animation ni alarme.
- **Décision 4** : tranchée par le créateur le 06/11 au soir (« comme un vrai criminel ») : A4, A6, A7, A8.
- **Mélange du 06/11** (étude §8 ter) : l'état garde aussi `bArme` (étui plein), `bEnregistreurCasse`, `FinMefiance`, `FinRetourArme`, et pour A9 `MenacePar` et `DebutMenace` (temps absolus du serveur) ; un joueur qui arrive voit le bon étui et le bon enregistreur. La fermeture après une fuite sans vol dure 2 min après le départ du bandit armé (A4).
- TR1 : `FinFermeture` en temps universel.
- Essais : `.Connexion`, `.Rattrapage`, `.Reseau`.

### S3 — Présence et coût des PNJ

- Gérant, serveur et clients n'existent que si un joueur est dans le rayon actif (60 à 250 m, carte vivante) ; au comptoir, le gérant ne bouge pas (déplacement et tick coupés, animation seulement à l'écran) ; il se rallume pour réagir. Ils comptent dans le plafond de 60 civils (TM2).
- Mesure jeu complet : temps du serveur relevé (`CsvProfile`) avec les commerces finaux, leurs gérants, leurs clients et leurs interactions, 2 joueurs simulés ; mesure jeu complet : 14 joueurs simulés (TM2 vérification 8, T11).
- Essais : `.Cout` (jeu complet), `.Charge15` (T06c-2).

### S4 — Signalements et chaleur

- `ALARME_LIEU` (alarme du lieu : forçage, bouton, portique) ; `TEMOIN` (gérant, serveur, clients, par `OnRapport`, avec Qui, Lieu, position du témoin, direction, voiture si vue) ; `CAMERA_LIEU` (caméra).
- Actes : `CAMBRIOLAGE` 15, `CAMBRIOLAGE_DISCRET` 2 (QG du 07/11), `BUTIN_PAR_100_PIECES` 3, `VOL_ETALAGE` 2, **`BRAQUAGE_GERANT` 20 (violence, envoyé au début, menace comprise : décision du créateur du 07/11)**, marqueurs à 0 point `BRAQUAGE_GERANT_REUSSI` et `MENACE_EMPLOYE_CLE` (fouille E19, E22), **`GERANT_TUE` 20 (violence)**, `DEGRADATION` 2, `BRAQUAGE_CIVIL` 10 (un client braqué ; la caisse ne se vide pas) ; coups, tirs et meurtre d'un PNJ : actes de la piste (violence). Le bouton après un braquage = crime `Alarme` sans acte ; le bouton d'une attaque vue sans braquage garde `Acte=CAMBRIOLAGE` (accord de la piste et de la fouille, 06/11).
- **Accord de la piste du 06/11 au soir** (commit f15e696f ; propositions du mélange, étude §8 ter) : (1) source `ENREGISTREUR` (T04b S21, O12) ; (2) `GERANT_TUE` 20, violence, et le motif le plus grave gardé avec la description (T04b A8 ; A7, P6) ; (3) `BRAQUAGE_GERANT` envoyé au début du braquage, même arrêté, et la caisse remise à la fin par le crime `ButinPorte` de la fouille (`BRAQUAGE_GERANT_REUSSI`, 0 point, confirmé) (T04b A7 ; A6) ; (4) « À terre ! » arme en main = début d'un braquage (A8) ; (5) `DEGRADATION` 2 pour l'enregistreur cassé (T04b A5 ; O12) ; (6) pas d'acte à part pour l'arme du gérant (`VOL_ETALAGE` 2 dans l'étui ; O11). Le tir d'intimidation (A6) n'a besoin de rien de neuf.
- Accord avec la piste (06/11) : le commerce attend lui-même le délai de l'appel, mais **le lit** dans la table de la piste (`DT_Signalements`, ligne `TEMOIN`, 15 s, `delai_tenu_par_source` = 1) ; `VOL_ETALAGE` fixé à 2 ; un témoin ou une caméra ne signale que le bandit qu'il voit ; les complices d'une alarme de lieu : question de la piste au créateur.
- Essais : `.VolOuvert`, `.Etalage`, `.Ferme`.

### S5 — Sons

- **Alarme** : celle du lieu, faite par la fouille (sonnerie calculée, 100 m, 180 s, lampe rouge, T06a E5) : rien à faire ici, dès jeu complet.
- **Autres sons** (jeu complet) : carillon de porte, tiroir-caisse, bip de caisse, rideau métallique, bouchée et gorgée, tasses du café, bruit de rue en terrasse, **tirs du gérant** (sons d'armes, T05d), **cris** (« À terre ! », peur, braquage). **Pris dans `Interact_Sound_Effects`** (08/11) : portes (`Door_N_Open_1_Cue`, `_Close_1_Cue`, un seul N par type de porte), tiroir-caisse (`Stove_Small_Drawer_1_Cue` en attendant mieux), bip de caisse (`Computer_Button_Cue`), prise à l'étalage et arme de l'étui (`CATI_Interact_*`), bouchée et gorgée (`Chewing_*`, `Drinking_*`), tasses et assiettes (`Dishes_*`) ; **encore demandés au créateur** : carillon, rideau métallique, brouhaha de café. **Demandés au créateur le 07/11** (fichier des demandes du bureau, partie « commerces, pour aller plus loin » : carillon, tiroir-caisse et bip, rideau métallique, bouchée et gorgée, ambiance de café ; 3 propositions chacun, toutes en CC0 ou CC BY sur Freesound) ; s'il en manque, la session commerces les **calcule** elle-même, comme le moteur des voitures (`Source/HotPoint/Vehicles/Voiture/HotPointSonVoiture.*`).
- Essais : `.ServeurDedie` (aucun son joué sur le serveur) ; essai du créateur à l'oreille (T06c-2).

### S6 — Interface

- Messages E sur deux lignes (T09a d'Ibrahim, décision 2) : « E — Acheter : sandwich (+25, 2 $) », « E — Prendre (vol) », « Maj + E — Forcer la caisse (alarme) », « E — Crocheter (6 s) », « Vide : la recette est au coffre », « E — Braquer (20 s) », « F — À terre ! », « E — Fouiller le corps (4 s) », « E — Prendre l'arme », « E — Consulter l'enregistreur (3 s) » (policier), « Maj + E — Casser l'enregistreur (2 s) », « Tenu en joue : 6 s » (compte du bandit, A9), « Clé du coffre obtenue » ou « Code de la réserve obtenu » (pharmacie), « E — Ouvrir avec la clé (1 s) » (fouille).
- Refus : « Pas assez à l'abri », « Sac plein », « Fermé, ouvre à 7 h », « Le gérant n'est pas là », « Occupé », « Il faut une arme en main », « Déjà braqué », « On ne vous sert pas » (version 1, P6), « Déjà consulté ».
- Dans le monde : panneau d'horaires, rideau et sa plaque, icône de téléphone au-dessus d'un témoin qui appelle (T04b-Q2), étui plein ou vide, autocollant « vidéoprotection », ruban et fleurs après une mort (S9).
- **Tenue signalée** (version 1) : l'icône de la piste à l'écran du bandit (`GAME_DESIGN.md` §5) lui dit que les commerçants le reconnaîtront (P6).
- Police : appels radio en texte (piste).
- Essais : `.Pose`, `.Reseau` (mêmes messages chez les deux invités).

### S7 — Répliques (jeu complet)

- Phrases courtes au-dessus du gérant pendant 3 s (texte), pour l'humour de situation (`GAME_DESIGN.md` §2 ; plan §4) : accueil, achat, vol vu, **braquage** (mains levées), **riposte**, retour après un vol, **le proche qui reprend** (« Je remplace mon cousin… »), **refus au bandit reconnu** (version 1, P6 : « Toi, je te sers pas. »). Écrites par la session commerces à l'étape 5 de T06c-2, en français avec un peu d'argot, montrées au créateur. **Les gérants parlent aussi par l'IA** (session ia-du-jeu, `TASKS/TIA-ia-du-jeu.md` : TIA-1 en texte, TIA-2 en voix, jeu complet) : « l'IA choisit les mots, les règles choisissent les actes » ; ces répliques écrites d'avance servent de secours quand l'IA ne répond pas (IA4, IA5). Chaque acte du gérant (riposte, refus au marqué, appel) reste une règle de cette fiche.
- Essais : `.Reseau` (la même réplique chez les deux invités).

### S8 — Croquis avant les visuels

- Avant T06c-2, 3 ou 4 croquis de styles différents (règle du créateur) pour les **tenues de travail** et les **enseignes** des commerces ; les comptoirs sont dans les croquis de la session interieurs. Le créateur choisit ; rien n'est fabriqué avant.
- Essais : aucun automatique ; le choix du créateur.

### S9 — Gérant tué : scène de crime, un proche reprend

- **Quand** : la scène de crime commence quand le corps est **trouvé** : `CORPS_TROUVE` d'un civil (piste), un policier qui entre, ou au plus tard quand le corps est retiré (180 s, règle des corps). Avant, le commerce a l'air ouvert, sans personne au comptoir (« Le gérant n'est pas là ») : rien ne se voit avant d'être découvert.
- **Règle** (mélange du 06/11, étude §8 ter) : le commerce passe alors à `FermeApresMort` : rideau baissé dès qu'aucun joueur n'est dedans, « FERMÉ » sur le rideau ; fermé jusqu'à la fin de la recharge du lieu, et **10 min au moins** ([G45][G51]) ; **sans visite ouverte** (gérant tué sans autre vol), fermé 10 min après la mort ; puis **un proche reprend** (un autre modèle de la même tenue), **armé et plus méfiant pendant 1 h réelle** (+25 points de riposte, [G45] ; armé : O11). Le frère qui reprend le magasin dans Red Dead Redemption 2, d'après des joueurs [I26] ; en vrai, la famille rouvre avec plus de sécurité [Rr23].
- **Bandit** : il peut encore crocheter ou forcer les objectifs avant que le rideau baisse ; ensuite, la porte se crochète ou se force comme quand c'est fermé (A5), et les objectifs suivent la règle de la fouille (la caisse reste disponible jusqu'à la fin de la visite).
- **Police** : les témoins, la caméra, `CORPS_TROUVE` ; le corps reste 180 s (règle des civils).
- **PNJ** : les clients fuient et appellent, ou se défendent (règle des civils, P3).
- **On voit, on entend** : rideau baissé, « FERMÉ — réouverture dans N min », **ruban de police et fleurs** devant la porte pendant la fermeture (en vrai, rideau baissé et hommage [Rr21]) ; ruban `SM_Police_Line_1` (`_2m`, `_3m`) tendu entre deux poteaux `SM_Column` (pack `Crime_Scenes`, 08/11 ; son texte est contrôlé à l'œil au premier tour d'Unreal et repeint en français inventé s'il nomme une vraie police, `GAME_DESIGN.md` §13) ; silhouette à la craie (`M_Chalk_Bodie_*`, décalque) et cône de preuve (`SM_Evidence_Cone`) là où était le corps, une fois retiré ; le proche à l'ouverture, avec l'étui plein.
- **Si ça rate** : un joueur reste dans le commerce : le rideau attend qu'il sorte.
- **Chiffres** : 10 min au moins (`fermeture_mort_min_s` 600) ; 1 h de méfiance ; +25 points ; armé.
- **Carte** : tout commerce avec un gérant.
- **Liens** : recharge du lieu (fouille) ; découverte du corps (piste) ; TR1 (version 1) : `FinFermeture` et `FinMefiance` en temps universel.
- **Essais** : `.GerantTue` (fermeture, ruban et fleurs, proche à l'heure, armé, méfiance 1 h ; sans visite ouverte : 10 min ; scène seulement après la découverte du corps ; proche ou serveur tué : pareil) ; `.Connexion` (joueur qui se connecte pendant la fermeture).

## Décisions générales actuellement appliquées

- **D2** (organisation) : sans le PC d'Ibrahim, ses demandes (soin, état « arme en main », `OnFouille`, messages E, T07c, impacts sur les PNJ) restent à faire par lui ou par une session de ce PC, avec son accord.
- **D6** : voir S1. La décision 4 est tranchée (« comme un vrai criminel », 06/11 au soir).
- **D5 — Contenu des commerces** : les types de commerces définis dans `GAME_DESIGN.md` et le plan du jeu complet font partie de la V1 ; aucun lieu n'est écarté au motif qu'il s'agirait d'un prototype.
- **D8 — Intérieurs** : les commerces disposent des espaces et interactions intérieurs prévus par la carte complète ; aucune variante en boîtes grises ou sans intérieur n'est retenue.
- **D1 — Carte** : intégrer les commerces à la carte complète définie dans `GAME_DESIGN.md` et `ARCHITECTURE.md`.

## Données (étape 3)

- **`Lieux.csv`, `TypesLieux.csv`, `Butin.csv`** (fouille) : types, objectifs, butin par objectif, `disponible_si` = `CAISSE:OUVERT`, heures par lieu : lignes envoyées le 06/11.
- **`Data/Commerces.csv`** (une ligne par type ; **écrit le 06/11**, 12 lignes : les 11 types de commerces et le profil `GUICHETIER` de la banque) : `Name, portique, clients_min, clients_max, verif_arme_s, fermeture_fuite_s, reaction_arme, zone_alarme, tenue, serveur_terrasse, aliments`. Valeurs : `reaction_arme` `FUITE` (commerces) ou `BOUTON` (`GUICHETIER`, banque) ; `zone_alarme` : nom du repère de l'intérieur où un bandit déclenche le bouton, vide pour les commerces, `ZONE_PRIVEE` pour `GUICHETIER` (repère demandé par la banque) ; caméras : **colonne retirée le 07/11** (une seule source : `Data/Dispositifs.csv` de la fouille, O8) ; portique 1 pour `HYPERMARCHE` ; clients 0 à 2 ; `verif_arme_s` 0,5 (le rythme des caméras de la carte vivante, `TASKS/TM3-fonctions-elements.md` §1, « Le coût ») ; `fermeture_fuite_s` 120 (sans vol, A4) ; tenue `TABLIER`, `POLO` ou `BLOUSE` (Q8) ; serveur de terrasse 1 pour `TABAC` et `BAR` ; aliments : tableau O7. Cas particuliers : grande surface 0 à 8 clients (0 à 2 par caisse, 4 caisses) ; drive : aucun client à pied (ses clients sont les voitures de TM2) ; armurerie : aucun client ; tenue `POLO` pour l'équipier du drive et l'armurier, `TABLIER` pour le commerçant des vitrines (les 3 tenues de Q8) ; `GUICHETIER` : tenue et clients fournis par la session banque, `fermeture_fuite_s` 0 (il ne fuit pas). **Colonnes de la riposte et du mélange, écrites le 06/11 au soir** : `riposte_arme_feu_pct` (10 ; armurerie 70), `riposte_couteau_pct` (20 ; armurerie 70), `riposte_sans_arme_pct` (30 ; armurerie 70), `riposte_etalage_pct` (49 ; armurerie 70) — **0 dans toutes ces colonnes pour `PHARMACIE`, `GUICHETIER` et le drive** (une faute ne force rien quand c'est 0 ; personne n'entre au drive) — `riposte_repete_pts` (25 ; 0 quand la chance vaut 0), `gerant_arme` (`OUI`, `NON` ou `NUIT`, O11), `degainer_s` (1,8), `precision_pct` (25), `riposte_max_s` (10, règle des civils), `mains_levees_s` (6), `braquage_s` (20), `tir_intimidation` (0,5 ; aussi pour `GUICHETIER`, accord de la banque du 06/11 au soir : sur le remplissage du sac seulement, la temporisation du coffre ne se raccourcit pas), `coup_degats` (10), `a_terre_releve_s` (10), `fermeture_mort_min_s` (600 ; 0 pour `GUICHETIER` : règle de la banque), `mefiance_s` (3 600 ; 0 quand la chance vaut 0), `arme_retour_s` (600), `dos_tourne_s` (1), `dos_tourne_deg` (90), `enregistreur` (1 pour tous les commerces qui ont un bureau ; il ne sert que si le lieu a une caméra dans `Data/Dispositifs.csv`, O8 ; 0 pour `VITRINE` et le drive (`RESTAURANT_RAPIDE`), sans bureau, et pour `GUICHETIER` : la banque n'en a pas, ses caméras signalent en direct et le coffret électrique les aveugle, accord du 06/11 au soir), `enregistreur_consulter_s` (3), `enregistreur_casser_s` (2), `enregistreur_memoire_s` (300), `camera_entree_portee_m` (30) ; **menace (QG du 07/11, A9)** : `menace_portee_m` (8), `menace_s` (6), `menace_alarme_s` (3), `menace_cone_deg` (15, hypothèse ; 0 pour le drive, sans employé à pied ; vides pour `GUICHETIER` : chiffres de la banque, TB1). Pas d'état « K.O. » (règle des civils). Aucun chiffre de ce système n'est écrit dans le code.
- **`Data/Nourriture.csv`** (**écrit le 06/11**, 8 aliments depuis le 07/11 : `PANSEMENTS` retiré, devenu un soin du QG) : `Name, taille, soin, prix, sur_place, duree_manger_s, modele` (tableau O7 ; 1,6 s). La colonne `modele` donne le chemin du modèle : un modèle des packs du 07/11 quand il existe (O7), sinon `Content/Commerces/Aliments/`, créé à l'étape 5 de T06c-2 ; tous les aliments de la version livrée disposent d'un modèle final validé ; un modèle temporaire peut servir aux tests d'intégration uniquement et ne doit pas être livré. `Content/Commerces` est chargé par son chemin : ajouté à la cuisson par la coordinatrice le 06/11 (`Config/DefaultGame.ini` : `+DirectoriesToAlwaysCook=(Path="/Game/Commerces")`).
- Les horaires ne sont **pas** dans `Commerces.csv` (une seule source : `Lieux.csv`) ; le délai d'appel non plus (table de la piste) ; l'alarme non plus (`Fouille.csv`).

## Ce que les commerces demandent aux autres sessions

| Session | Demande | État |
| --- | --- | --- |
| fouille (T06a) | **07/11, accepté** (T06a) : bouton de l'employé `BOUTON_EMPLOYE` à `revient_apres_s` 0 ; rayon de la pharmacie ouverte = étalage (E 1 s, `VOL_ETALAGE` 2) ; état des caméras lu dans `Dispositifs.csv` et par le crime `SABOTAGE`. Avant : caméras des commerces dans `Data/Dispositifs.csv` (O8 : bar-tabac, pharmacie, station, grandes surfaces, armurerie ; supérette selon le QG) ; menace : crime marqueur `MENACE_EMPLOYE_CLE` à 6 s, `menace_ouvre` (E22) ; pharmacie `CAISSE;RAYON;RESERVE` (E23), le pharmacien et ses horaires aux commerces. Mélange du 06/11 au soir : couper la barre d'un bandit frappé par le gérant (A7) → réponse de la fouille (commit 9558bff6) : c'est le personnage qui la coupe (`CouperMaintien()`, demandé à l'arrestation) ; fin d'un braquage réussi par `OnCrime{Type=ButinPorte, Acte=BRAQUAGE_GERANT_REUSSI}`, envoyé par les commerces (forme de la fouille, T06a E19, commit 6e6e344d ; acceptée par les commerces le 06/11 au soir, 0 point confirmé par la piste) ; Q7 de la fouille = A : même butin qu'un forçage ; durée du braquage : `braquage_s` 20 de `Data/Commerces.csv`. Avant : types et objectifs ; butin par objectif ; `disponible_si` = `CAISSE:OUVERT` (« OUVERT » = dans les heures, et pas pendant une visite commencée fermé : règle de la fouille, T06a, commit 42690b5) ; heures par lieu ; le lieu démarre son alarme (et sa recharge) sur le crime `Alarme` diffusé par le gérant ; plaque « VIDÉ » gardée ; valeur par caisse de la grande surface (avant T06c-3) | **accepté le 06/11** (T06a : Partage, « Les données », E5, E14) ; lignes posées à son étape 3 selon la décision 5 |
| piste (T04b) | `VOL_ETALAGE` 2 ; `BRAQUAGE_GERANT` 20 (violence) ; `BRAQUAGE_CIVIL` 10 ; actes des coups, tirs et meurtres de PNJ ; `OnRapport` (Qui `GERANT`, `CLIENT`) ; portique = `ALARME_LIEU` ; caméras ; délai lu dans `DT_Signalements` ; tirs du gérant = `OnRapport{COUP_DE_FEU}` sans chaleur ; `CIVIL_TUE` 10, `CORPS_TROUVE` (T04b A8) ; un témoin tué pendant son appel ne le finit pas (T04b S6, commit d175789) | accord du 06/11 (T04b A7, commits e071b1e et d175789) |
| argent-sac (T06s) | QG du 07/11 : un aliment = une pile dans un emplacement du sac (plus de poches) ; taille des piles : celle de l'argent-sac (3 par emplacement, hypothèse, T06s l.177), cartouches comprises ; avant : `IHotPointBourse::Payer(Montant, "NOURRITURE")` ; ni butin ni converti ; `CARTOUCHES` 9 pièces ; « nourriture » retirée de sa Q8 ; aliments achetés ou volés, mêmes règles ; gérant tué : son arme tombe par `OnButinLache`, son corps se fouille (E 4 s) ; l'argent de la caisse reste dans le lieu | accord du 06/11 ; fiche T06s corrigée (commit a07cd33) ; **piles du 07/11 : proposé** |
| Ibrahim (par le créateur) | Core : `OnSoin(Joueur, Points)` et la santé qui l'écoute ; état répliqué « arme en main » sur l'état du joueur, **avec le type d'arme** (couteau ou arme à feu : braquer au couteau est permis) ; `OnFouille` (demandé aussi par la fouille) ; `OnRapport` (demandé par la piste) ; `OnOrdreATerre` (demandé par la banque). Weapons : la santé et la mort d'un PNJ (classe de civil de TM2) ; l'état « arme vide » (munitions du chargeur), pour la faute de A6 ; le tir d'un PNJ armé (dégâts par `RecevoirDegats`, visée et précision réglables) ; T06b-1. UI : messages E (T09a). Police : T07c | à transmettre par le créateur |
| conduite | Drive : message et touches sans conflit pour un conducteur arrêté dans la zone du guichet (L8, version 1) | à envoyer avant T06c-3 |
| pnj-civils (TM2) | **07/11** : reciblage de tout `Vendors_And_Customers` sur Manny par pnj-civils, dans `Content/Animations/Reciblees` (décision de la coordinatrice) ; priorité envoyée : les gestes du gérant (P1), puis serveur (P2) et clients (P3) ; avant : modèles (Q8 = A : 6 commerçants et une serveuse, une ligne `CIVIL_NN` chacun) ; classe commune de civil pour le gérant (rôle « commerce ») et les clients, **avec santé, mort et corps** (règle commune, 180 s) dans la version complète ; riposte des clients (règle des civils) ; IA des clients (étape 8 de TM2) ; objets posés en terrasse ; gestes du gérant (mains levées, remplir le sac, dégainer, tirer, frapper, se coucher, tomber) | **accord du 06/11** : même classe ; modèles faits par la chaîne des civils dès que le croquis des tenues est choisi (S8) ; pas de Smart Objects pour le comptoir (précisé le 06/11) ; `RoleVictime` des rapports d'un meurtre lu sur le rôle de la victime (« commerce » → `GERANT`, sinon `CIVIL`) : accepté le 06/11 au soir, noté dans le plan TM2 |
| piste (T04b), mélange du 06/11 au soir | Les 6 propositions de S4 : `ENREGISTREUR` ; tuer un commerçant ≥ le braquer, et « commerçant tué » dans l'appel ; violence dès le début d'un braquage ; « À terre ! » = violence ; `DEGRADATION` ; une valeur pour l'arme du gérant prise | **acceptées le 06/11 au soir** (T04b S21, A5, A7, A8 ; commit f15e696f ; la 6e : pas d'acte à part) |
| interieurs (TM3i), mélange du 06/11 au soir | `ARME_GERANT` derrière le comptoir **visible depuis l'entrée** (étui) ; repères `ENREGISTREUR` (bureau) et `CAMERA_ENTREE` (vers la rue, cône) des commerces à caméra ; place du ruban et des fleurs devant la porte (ou `PORTE_ENTREE` suffit) | **fait le 06/11 au soir** (commit b049dad1 : repères dans `Reperes_Interieurs.csv` ; étui vu depuis l'entrée à 1,65 m, contrôlé par le vérificateur ; ruban, fleurs et autocollant posés par les commerces depuis `PORTE_ENTREE` ; `CAMERA_ENTREE` et `ENREGISTREUR` mis aussi dans la pharmacie, la station, les grandes surfaces et l'armurerie quand leurs plans seront faits) |
| interieurs (TM3i) | Repères nommés par type dans `Data/Interieurs/Reperes_Interieurs.csv` (`COMPTOIR`, `CAISSE`, `BOUTON_ALARME`, `PRESENTOIR_1` à `_4`, `CLIENT_1`, `CLIENT_2`, `FILE_1`, `PORTE_ENTREE`, `PORTE_SERVICE`, `BUREAU`, `COFFRE_BUREAU`, `RIDEAU`, `PANNEAU` ; plus `STOCK`, `CAMERA`, `RESERVE`, `TABLE_ASSIETTE`, `TERRASSE_SORTIE`, `GUICHET`, `ACCUEIL`, `CAISSE_1..n`, `PORTIQUE`, `POSTE_POLICIER` selon le type) ; boulangerie et snack à ajouter aux vagues | **repris le 06/11** (`TASKS/TM3i-interieurs.md` §3, L1 à L8) : boulangerie et snack en vague 2 (8 × 8 m), grande surface `CAISSE_1..4` et `CAMERA_1..4` ; pas de zone de navigation spéciale pour l'arrière-boutique (précisé le 06/11) ; `ARME_GERANT` dans tous les commerces à comptoir, au moins 2 `COUVERTURE` (accord du 06/11 au soir) ; son essai sur l'arme du gérant suit la règle des 2 armes (la 3e remplace, `GAME_DESIGN.md` §6 ; corrigé chez elle le 06/11 au soir) |
| carte-tm3 (TM3h, TM3f) | Positions (Q6), nom affiché, enseignes ; le ciel donne sa référence à l'horloge commune (`UHotPointHorloge::DefinirReference`, 3 appels dans `HotPointCiel.cpp` : démarrage, `ForcerHeure`, réception chez le client) | lettres faites le 06/11 ; horloge : signature acceptée le 06/11 (la carte ajoute `ReplicatedUsing` sur la référence du ciel, plus les appels au démarrage et dans `ForcerHeure`, après que `HotPointHorloge.h` est poussé) ; positions selon Q6 = A (proportions réelles) |
| ressources | Objets et gestes ; mélange du 06/11 au soir : étui mural, enregistreur, ruban, fleurs (3 propositions par objet dans le fichier des demandes d'assets du créateur) ; achats présentés au créateur avant T06c-2 ; **demandes de graphismes écrites le 06/11 au soir dans le fichier commun du créateur** (`C:\Users\Ahramd\Desktop\DEMANDES-GRAPHISMES.txt`, partie « commerces » : comptoir de bar-tabac, caisse, 9 aliments, vitrine et four de boulangerie, coin snack, enseigne de pharmacie, gestes du gérant, pistolet de comptoir) | liste reçue le 06/11 (`commerces-objets.md`, notes partagées) |
| personnages-joueurs (TA1) | Geste « manger » vu par les autres (1,6 s, coupé par la course ou un coup, joué chez tous d'après l'état répliqué « en train de manger » et son début en temps du serveur, fourni par les commerces) | **pris dans TA1** le 06/11 (fiche TP1, commit 3e2cc79) ; Motifect gratuit, Eat Animation Pack seulement sur le « oui » écrit du créateur ; touche F « À terre ! » et `OnOrdreATerre` (TA1, commit f1d7fb4) |
| ia-du-jeu (TIA) | Les gérants parlent par l'IA (TIA-1, jeu complet) ; elle lit l'état du gérant (au comptoir, mains levées, riposte, couché, en fuite), et, depuis le mélange du 06/11 au soir, la **méfiance** (armé), le **refus au bandit reconnu** (P6, version 1) et la fermeture après une mort (S9), pour des mots qui collent à l'acte ; les répliques écrites d'avance de S7 lui servent de secours | **à envoyer le 06/11 au soir** |
| banque (TB1) | Profil `GUICHETIER` de l'IA du gérant (P5) ; mélange du 06/11 au soir : mélange : tenue reconnue oui (bouton muet), marque sans objet, `tir_intimidation` 0,5 sur le sac seulement, pas d'enregistreur, frappé → « Couché » (réponses du 06/11 au soir, TB1 B3) ; volume `ZONE_PRIVEE` demandé à la session interieurs par la banque ; l'acte du guichetier braqué est `BRAQUAGE_GERANT` | accord du 06/11 ; B3 et B7 corrigés par la banque (commit ac071bd) ; mélange accepté le 06/11 au soir (B3) |
| documents | `GAME_DESIGN.md` à jour ; la contradiction « couteau sorti » (`GAME_DESIGN.md` l.306) contre le code (couteau = arme rangée) | **06/11** : les 8 réponses du créateur sont rangées dans la liste L0 (GD5, GD9, GD17, GD18, PR4, PR5, PR8 ; « bar » devient « café ») et entreront dans `GAME_DESIGN.md` avec L0 ; horaires : seulement `Lieux.csv` (GD6) ; couteau : point F10, question de la coordinatrice au créateur ; `_ENCHAINEMENT.md` §4 donne `Nourriture.csv`, `Content/Commerces/` et `HotPointHorloge.*` à la session commerces (commit 42792972) ; **06/11 au soir** : règle « comme un vrai criminel » des commerces notée dans la liste L0 (point GD6) ; questions 9 à 11 tranchées par le mélange (étude §8 ter), envoyé à la session documents le 06/11 au soir avec la nourriture (`GAME_DESIGN.md` §4 point 5 dit encore que les pièces n'achètent que des tenues) ; touche F réglée dans `GAME_DESIGN.md` §3 (« À terre ! », seule exception à E, commit 8c09affe) |
| coordinatrice | **07/11** : confirmation de la présence des employés, de leurs modèles finaux et de leurs interactions dans la V1 complète ; aucun gérant temporaire gris ; la cuisson des sous-dossiers utilisés est faite le 07/11 (commit 2e503f7) ; chaleur de la menace : tranchée par le créateur le 07/11 (un braquage, `BRAQUAGE_GERANT`). Avant : tour d'Unreal ; chemins ; cuisson de `Content/Commerces` ; qui fait les sons ; écart avec le plan | **06/11** : `CHEMINS` ajoutés (`Data/Nourriture.csv`, `Content/Commerces`, `Source/HotPoint/Data/HotPointHorloge.*`, horloge commune à la session commerces) ; plan §4 corrigé (règle du gérant) ; tour d'Unreal en jeu complet, après intégration (fouille, argent-sac, piste, arrestation) et après les décisions 4, 5, 6 ; cuisson de `/Game/Commerces` ajoutée à `Config/DefaultGame.ini` ; sons : à préciser ; **06/11 au soir** : 3 écarts avec le plan signalés (voir l'en-tête) |

## Fichiers

- **Autorisés** : `Source/HotPoint/Ville/Commerces/` (sous-système `UHotPointCommerces`, acteur `AHotPointCommerce`, présentoir `AHotPointPresentoir`, rôle « commerce » `UHotPointRoleCommerce`, qui pilote le civil de TM2 (`AHotPointCivil`) par sa petite interface, essais `Tests/`) ; `Data/Commerces.csv` ; `Data/Nourriture.csv`, `Content/Commerces/`, `Source/HotPoint/Data/HotPointHorloge.h` et `.cpp` (accord de la coordinatrice du 06/11) ; cette fiche ; `TASKS/JEU-commerces.md` ; une ligne par étape dans `TASKS/_JOURNAL_TM3.md`.
- **Interdits** : les dossiers des autres sessions (on demande) ; `Core/`, `Weapons/`, `Police/`, `UI/`, `Net/` (Ibrahim) ; `Crime/` (fouille, argent-sac) ; `Player/`, `Vehicles/` (conduite) ; toute carte `.umap` (tout est posé par le code) ; `Config/DefaultGame.ini` et `Tools/ville_neuve/enregistrer.py` (coordinatrice).

## Essais automatiques (étape 9)

| Essai | Ce qu'il vérifie |
| --- | --- |
| `HotPoint.T06c.Tables` | CSV lus ; colonnes ; valeurs bornées (soin ≤ 100, prix ≥ 0) ; chaque aliment cité existe |
| `HotPoint.T06c.Pose` | Un commerce final par emplacement ; état ouvert/fermé selon les horaires, gérant final à sa place, enseigne et nom ; autocollant « vidéoprotection » seulement s'il y a une caméra ; étui plein ou vide selon `gerant_arme` ; repères et intérieur définitifs |
| `HotPoint.T06c.Achat` | Achat accepté (argent retiré par `Payer`, aliment dans un emplacement du sac, repas mangé) ; policier servi gratuitement (Q4 = A) ; rien à acheter à la pharmacie ; refus : fermé, gérant absent, trop loin, pas assez, sac plein, à terre, en voiture hors drive |
| `HotPoint.T06c.Manger` | 1,6 s ; coupé par la course ; coupé par un coup ; refusé à terre ; santé plafonnée ; geste vu par l'autre joueur |
| `HotPoint.T06c.Etalage` | `VOL_ETALAGE`, appel 15 s, recherché, pas de recharge |
| `HotPoint.T06c.VolOuvert` | Les 5 étapes de A4 ; entrer l'arme déjà en main ; couteau au repos : aucune réaction ; policier arme en main : rien ; une seule réaction par visite ; forçage vu : un seul `CAMBRIOLAGE` ; chemin de fuite trouvé ; porte de service bloquée ; rideau baissé seulement sans joueur dedans ; retour 2 min après le départ du bandit armé, sans vol ; gérant revenu ; repli sans `OnFouille` |
| `HotPoint.T06c.Ferme` | Porte crochetée ou forcée ; caisse vide ; coffre ; stock ; caméra ; crochetage vu par un policier ; ouverture pendant la recharge |
| `HotPoint.T06c.Horaires` | Heure forcée : ouverture, fermeture, passage de minuit, décalage, jamais ouvert pendant une recharge |
| `HotPoint.T06c.Reseau` | Hôte et 2 invités, 50 ms par sens, 1 % de pertes : même état, même réaction, mêmes messages et répliques, achat par un invité ; braquage, riposte, clients couchés et gérant mort vus pareil chez les deux invités |
| `HotPoint.T06c.ServeurDedie` | Serveur dédié simulé : achat, repas, vol, braquage, tirs du gérant, « À terre ! » ; aucune animation ni aucun son sur le serveur ; le client voit l'état et le soin |
| `HotPoint.T06c.Tricheur` | Demandes envoyées directement au serveur : cible à 10 m, commerce fermé, solde insuffisant, aliment inconnu, 20 demandes en 1 s, à terre, prise à l'étalage sans maintien d'1 s, manger sans aliment ou en courant, Maj + E envoyé sans maintien, braquer sans arme, à 10 m ou en policier, F sans arme, hors du commerce ou en policier, arme de l'étui prise à 10 m : tout refusé, santé et pièces inchangées chez le serveur et chez l'invité ; consulter l'enregistreur en bandit, le casser en policier |
| `HotPoint.T06c.Connexion` | Un joueur se connecte en cours de partie (commerce vidé, fermé après fuite, alarme en cours) : bon état, bon compte à rebours, pas de vieille alarme ; et pendant un braquage, avec des clients couchés, un gérant couché ou mort, un commerce fermé après une mort ; étui plein ou vide, enregistreur cassé, méfiance en cours |
| `HotPoint.T06c.Rattrapage` | Un invité loin, l'état change, puis il revient dans le rayon : même résultat |
| `HotPoint.T06c.Braquage` | 20 s de E, l'arme en main ; `BRAQUAGE_GERANT` envoyé une fois au début, même si le braquage est arrêté ; caisse remise seulement sur `BRAQUAGE_GERANT_REUSSI` (crime `ButinPorte` de la fin), rien si E relâché, gérant tué ou enfui ; butin remis une seule fois (`braquage_ouvre`) ; arrêt si E relâché, arme rangée ou trop loin ; deux bandits : seul le premier servi ; bouton sans acte après le départ |
| `HotPoint.T06c.Riposte` | Chances tirées sur 10 000 essais (graine fixe, ± 1 point) : 10 %, 20 %, 30 %, 49 %, armurier 70 %, pharmacien 0 %, +25 points pendant la méfiance ; faute = riposte sûre ; tire seulement contre un bandit arme en main ; ne tire pas quand un autre est sur la ligne ; 0 reste 0 ; 1,8 s avant le tir ; arrêt au bout de 10 s ou quand la cible tombe ; jamais contre un policier ; arme prise dans l'étui, sans elle il frappe |
| `HotPoint.T06c.Frapper` | Gérant frappé sans mourir : il riposte, ou appuie sur le bouton puis fuit et appelle (aucun état « K.O. ») ; frapper ouvre une visite ; gérant qui frappe : 10 points, barre E coupée |
| `HotPoint.T06c.GerantTue` | Arme lâchée ; corps fouillable ; objectifs intacts ; fermeture, ruban et fleurs, proche armé, méfiance 1 h (S9) ; scène seulement après la découverte du corps ; proche ou serveur tué ; joueur qui se connecte pendant la fermeture |
| `HotPoint.T06c.Mefiance` | Après un braquage ou un meurtre : armé et +25 points pendant 1 h, puis profil de départ ; pharmacien jamais armé ; étui qui se remplit chez les deux invités ; fin de méfiance juste pour un joueur qui se connecte |
| `HotPoint.T06c.Intimidation` | Tir qui ne touche personne pendant le braquage : temps restant × 0,5, une seule fois ; tir d'un autre joueur : sans effet ; tir qui touche le gérant : braquage arrêté (A7) |
| `HotPoint.T06c.Reconnaissance` | (T06c-3) P6 : tenue signalée → alarme à l'entrée, une fois par entrée ; tenue changée → rien ; « commerçant tué » → refus d'achat ; non recherché → rien ; réseau ; tricheur |
| `HotPoint.T06c.Enregistreur` | (T06c-2) O12 : voiture gardée dans le cône à 30 m avec ligne de vue ; mémoire de 5 min ; consulter (policier, 3 s, une fois, seulement si plus récent) ; casser (2 s, ouvre une visite) ; réseau ; tricheur ; connexion |
| `HotPoint.T06c.ATerre` | Bouton au cri (une alarme par visite) ; clients couchés sans appel tant qu'un bandit armé est dedans ; bandit déconnecté = parti ; relevés 10 s après son départ ; appels ensuite ; réseau |
| `HotPoint.T06c.ArmeGerant` | Arme prise par un bandit : vol, recherché, 12 munitions, 3e arme qui remplace celle en main ; revient 10 min plus tard ; étui vide quand c'est fermé ; un policier ne prend que l'arme d'un gérant mort |
| `HotPoint.T06c.Menace` | A9 et la règle du bouton : arme à feu à 7 m et 14° (clé à 6 s) ; 9 m, 16°, couteau, trottoir, voiture : rien ; tolérance de 0,5 s ; relâché : bouton 3 s ; frappé : bouton tout de suite ; complice : pas de bouton ; une alarme par visite ; un seul `BRAQUAGE_GERANT` ; blessé ou tué avant 6 s : rien ; réseau ; serveur dédié ; tricheur ; connexion |
| `HotPoint.T06c.Guichetier` | Profil `GUICHETIER` : bouton muet à 0 s, braqué il remplit le sac (`BRAQUAGE_GERANT`), ne riposte jamais, « À terre ! » le couche, tenu en joue 6 s à 8 m il donne le code (chiffres de la banque) ; tir d'intimidation : sac deux fois plus court, temporisation du coffre inchangée ; frappé → « Couché » |
| `HotPoint.T06c.Cout` | Temps du serveur avec les commerces finaux, leurs gérants, clients et interactions |
| `HotPoint.T06c.Charge14` | (T06c-2) 14 joueurs simulés, gérants et clients : temps du serveur relevé |
| `HotPoint.T06c.Drive` | (T06c-3) L8 : commander et forcer depuis la voiture ; réseau, serveur dédié, tricheur, connexion |
| `HotPoint.T06c.Vitrine` | (T06c-3) L10 : alarme, butin, recharge ; réseau, serveur dédié, tricheur, connexion |
| `HotPoint.T06c.GrandeSurface` | (T06c-3) L9 : portique, policier posté qui plaque (avec T07c) ; réseau, serveur dédié, tricheur, connexion |

Toujours verts avant et après : les suites de T06a, T04b, T06s, `HotPoint.TP1.*`, `HotPoint.TM3.*` (rouges connus de `main` : `TASKS/_ENCHAINEMENT.md` §7).

## Découpage

1. **T06c (jeu complet, dans l'environnement final)** : L1, L2, L3 ; A1 à A9 (A1 à A3 dès jeu complet : Q2 = A ; A4 à A9, P1, O11 et S9 en jeu complet : réponse « B » du créateur du 07/11, il veut braquer un bar-tabac dès son prochain essai) ; P1 dans le contenu final ; O1 à O8, O11 ; O9 (nom) ; S1 (deux exemplaires), S2, S3 (mesure jeu complet), S4, S5 (alarme), S6, S9. Essai du créateur, 10 min : « voler et braquer un bar-tabac, est-ce amusant ? la riposte du gérant est-elle juste ? » et « acheter à manger, est-ce utile ? », note sur 20.
2. **T06c-2 (jeu complet, ville neuve)** : S8 (croquis) d'abord ; P1 vivant (modèles, gestes), P2, P3, P5 ; L4, L5, L11 ; O9 (enseignes) ; O12 (enregistreur, avec la piste) ; S1 sur l'horloge ; S5 complet ; S7 ; S3 à 14 joueurs. Essai du créateur à 10 h : « le vol du bar-tabac est-il vivant et drôle ? ».
3. **T06c-3 (intégration finale)** : L6 à L10, O10, P4, P6 (tenue signalée reconnue et marque du boucher : Q7 = A, avec la tenue de la piste).

**Avant de coder** : réponses du créateur ; T06a et T04b codées (ou codées ensemble, dans l'ordre de la coordinatrice) ; tour d'Unreal donné par la coordinatrice.

## Questions au créateur (posées en une fois le 06/11 ; détail et sources : `TASKS/JEU-commerces.md` §8)

**Questions 1 à 8 : réponse du créateur, 06/11 au soir, mot pour mot : « Oui, tout A ».** **Question 12** : posée le 07/11, après les soins du QG ; **réponse du créateur, mot pour mot : « B : plus faible »**. **Questions 9 à 11** : posées le 06/11 au soir, après sa décision « comme un vrai criminel » ; le créateur, mot pour mot : « je pense que plusiuer possibilié peuvent etre opté elle sont toutes intéréssante a toi de trovué" un combo parfait, en comparant des jeux existant et en re iamginant un systeme révolutionaire des dérniers jeux sorti, ce que les joeur attends faut propsoé quelquechose de inovant ». Réponse : le mélange de l'étude §8 ter, résumé sous chaque question.

1. **À quoi sert la nourriture ?** A elle soigne, on la garde sur soi (en poche le 06/11 ; dans un emplacement du sac depuis le QG du 07/11) (recommandé) ; B seulement sur place ; C faim obligatoire.
2. **Quand ?** A dès les premiers commerces dans le contenu final (recommandé) ; B en version 1.
3. **Un joueur recherché peut-il acheter ?** A oui (recommandé) ; B non.
4. **La police et la nourriture** : A servie gratuitement (recommandé) ; B au commissariat seulement ; C petite solde.
5. **Bars et tabac** : A cafés, rien de consommé ni de marque (recommandé) ; B alcool et cigarettes visibles.
6. **Combien de commerces ?** A proportions réelles (recommandé) ; B la moitié ; C chiffres provisoires du plan.
7. **Le commerçant reconnaît une tenue signalée** (version 1) : A oui (recommandé) ; B non.
8. **Modèles des commerçants** : A 3 tenues × homme et femme (recommandé) ; B une tenue par métier ; C civils existants avec tablier.
9. **Qui a un pistolet sous le comptoir ?** (06/11 au soir ; les chances de riposte, elles, viennent des sources) : A tous les gérants sauf le pharmacien (recommandé avant le mélange) ; B un commerce sur deux, tiré au hasard ; C seulement l'armurier et les commerces ouverts la nuit (supérette de nuit, station). Sans pistolet, le gérant frappe. → **Mélange** : C, plus le bar-tabac ; on le voit avant d'entrer (étui) ; tout commerce s'arme 1 h après un braquage (O11).
10. **Gérant tué** : A fermé jusqu'à la fin de la recharge (10 min au moins), puis un remplaçant méfiant (recommandé avant le mélange) ; B fermé une journée de jeu (2 h réelles) ; C fermé jusqu'au redémarrage du serveur. → **Mélange** : A, avec la scène de crime dès que le corps est trouvé, un proche armé qui reprend, l'enregistreur que la police lit, le bouton du gérant frappé, et en version 1 la marque du boucher par la tenue signalée (S9, O12, A7, P6).
11. **Otages** : Les otages transportés et les boucliers humains sont autorisés ; leurs règles de gameplay, d'animation et de comportement policier sont à concevoir.

12. **Nourriture et soins** (07/11 ; avec les soins du QG du 07/11 : pansement +15 en 2 s, autoinjecteur +35 en 3 s, trousse +60 en 8 s, la nourriture, +20, +50 ou +100 en 1,6 s pour 1 à 4 pièces, soigne plus vite et plus fort qu'eux) : **A** on garde ses chiffres, mais **on ne mange pas en combat** : manger est refusé pendant 10 s après un dégât reçu (Red Dead Online interdit de manger peu après un dégât reçu d'un joueur [N27] ; Rust coupe le soin au premier coup [N53]) ou donné (hypothèse) ; 10 s : hypothèse réglée à l'essai : la nourriture soigne au calme, les soins en combat (recommandé) ; **B** on la rend plus faible que les soins : +10, +25, +50 (moitié, hypothèse) ; **C** on ne change rien. → **Réponse du créateur (07/11) : B** : +10, +25, +50.

**Depuis le 07/11 après-midi, la session tranche elle-même ses questions de jeu** (règle du créateur, `TASKS/SESSIONS-SYSTEME.md`, « Décider soi-même », commit 909b034) : d'après de vrais jeux appréciés et les décisions déjà écrites ; chaque décision s'écrit ici avec sa raison et son jeu de référence, et le créateur en est informé en une ligne. On ne lui demande que ses garde-fous, l'identité du jeu, une de ses décisions à défaire et ses essais de sensation ; en cas de doute, la coordinatrice. Aucune question des commerces n'est en attente (Q1 à Q12 répondues).

Décisions générales qui bloquent ce système (posées par la session d'origine) : 1, 2, 5, 6, 7, 8 (la 4 est tranchée : « comme un vrai criminel »).

## Critères de fin (tous obligatoires)

- [ ] Les 47 lignes du tableau de suivi ont leurs 12 cases ✅.
- [ ] Compilation `Build.bat` : code 0.
- [ ] Les essais de la partie « Essais automatiques » sont verts, et les suites voisines restent vertes.
- [ ] Essais du créateur de T06c et T06c-2, notés sur 20, CSV réglés d'après sa note.
- [ ] Revue « rien ne manque » par un agent neuf, chaque manque corrigé.
- [ ] `GAME_DESIGN.md` à jour (session documents), ligne au journal, enregistrement poussé.

## Rapport (10 lignes au plus)

- Fait : étude `TASKS/JEU-commerces.md` (6 recherches, plus de 300 sources) ; cette fiche (39 éléments) ; relecture par un agent neuf (25 manques, tous corrigés) ; 8 questions au créateur ; demandes envoyées à 7 sessions. Puis, le 06/11 au soir, refaite pour la décision « comme un vrai criminel » : 2 recherches de plus (jeux et réel : riposte, braquage, coups, gérant tué, otages), 5 éléments nouveaux (A6, A7, A8, O11, S9), 3 questions de plus. Questions 9 à 11 confiées par le créateur : une recherche de plus (13 jeux récents, 41 sources [I]), mélange « le quartier se souvient, la police enquête » (étude §8 ter), 2 éléments nouveaux (O12, P6) ; relecture neuve du mélange (30 points, tous corrigés).
- Preuve : sources numérotées ; lignes du moteur et du projet vérifiées (`Actor.h` l.3172-3178, `EngineTypes.h` l.3604-3608, `CharacterMovementComponent.h` l.1365, `NetDriver.cpp` l.5499-5503, `HotPointSante.h` l.40-53, `facades.py` l.367).
- 07/11 : fiche mise d'accord avec les packs du créateur (supérette, gestes de commerçants) et les règles du QG (menacer l'employé A9, pharmacie lieu de soins, sac à 6 emplacements, dispositifs) ; question 12 au créateur.
- Reste : décisions générales du plan ; puis étapes 3 à 12.
- Risques : T06a, T04b et T06s ne sont pas codées ; 5 demandes à Ibrahim ; coût des clients à mesurer avec les civils de TM2.
