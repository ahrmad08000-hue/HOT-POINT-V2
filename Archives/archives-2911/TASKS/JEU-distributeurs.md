# Distributeurs de billets : ce que font les jeux appréciés (06/11)

> **Résumé pour le créateur**
> - **Forcer un distributeur** : on maintient Maj + E **5 s** (comme Mad City, le seul jeu où l'on « maintient E »). L'alarme part tout de suite. On gagne **55 à 160 pièces** par distributeur : environ la moitié d'une supérette, comme sur un serveur de GTA San Andreas ; ainsi, les 20 distributeurs réunis gardent moins d'argent que la banque.
> - **La carte volée** : un portefeuille volé contient une carte **4 fois sur 10** (toujours si le civil vient de retirer). On retire **une fois**, **20 à 80 pièces** (ce que vaut le butin d'un passant), en maintenant E **10 s**. La caméra du distributeur filme le voleur s'il est encore recherché. Une carte en opposition est refusée et signalée.
> - **Le code de la carte** (refait après ton idée) : recommandation, on peut **braquer le civil arme au poing** pour qu'il le dise (il appelle aussitôt), le **voir par-dessus l'épaule**, ou le trouver **noté sur un papier** dans le portefeuille (5 %, chiffre réel). Sinon, 3 essais : 1 chance sur 18 (étude de Cambridge sur les vrais codes de carte). **Ta décision (06/11 au soir)** : tout est possible, comme un vrai criminel (braquer, voler, tuer et fouiller) ; le civil remarque tout vol, sauf un vol en douce sans témoin (07/11 : il ne s'aperçoit de rien, sa carte reste bonne 8 h de jeu), et, parfois, frappe ou tire (section 9).
> - **Les civils retirent** de l'argent : environ un civil toutes les **104 s** à chaque distributeur proche d'un joueur (le rythme réel des distributeurs français, ramené à notre journée de jeu de 2 h).
> - **Combien et où** : **20 distributeurs** en **14 grappes**, devant la banque, la tour d'affaires, des supérettes, la station, les hypermarchés, le bar-tabac du port, la corniche, le village et une place du quartier résidentiel. C'est la densité de la ville de GTA V et du centre de Nice. En version 1, les 2 petites agences bancaires ont 1 distributeur chacune et un hypermarché perd les siens : toujours 20 distributeurs (15 grappes).
> - **Recharge** : **10 min par grappe**, la règle déjà écrite dans `GAME_DESIGN.md` (les jeux vont de 3 à 15 min).
> - **Tes réponses** (06/11) : « A partout » ; question 2 : tout est possible, comme un vrai criminel (section 9).

> **Mise à jour du 07/11** : règles du QG fusionnées (`GAME_DESIGN.md` §4) : l'argent, ce sont des billets (« pièces » = $) ; plus de poches (6 emplacements dans le sac) ; argent sans plafond mais « sale » ; menacer l'employé à 8 m pendant 6 s (appliqué aussi aux civils) ; dispositifs de surveillance neutralisables (caméra du distributeur : on la masque, [C59] à [C61]). Modèles du distributeur fournis par le créateur (fiche, D15).

## 1. Ce que nos règles fixent déjà, et ce qui reste à décider

**Déjà fixé**

- **Forcer** : Maj + E maintenu ; l'alarme part tout de suite ; un signalement pour la police (`GAME_DESIGN.md` §4 point 1, §5 « Alarme d'un lieu » : 0 s, 30 m). Un point vidé refait son stock après **10 min** (§4). Le plan veut la recharge **par grappe**, c'est-à-dire par lieu porteur (`TASKS/JEU-COMPLET.md` l.206, l.236).
- **Le distributeur est un vrai acteur** répliqué, posé par le serveur, jamais une simple instance de maillage (plan l.726, l.1038).
- **Le vol sur un civil** : son portefeuille se vole, en douce (E 3 s, de dos) ou à l'arraché (Maj + E 1 s). **Tout vol sur un civil rend recherché** (§6 « Les civils », décision du créateur du 06/11). Un petit objet va dans une **poche**, 200 pièces au plus (§6, `TASKS/TM3-fonctions-elements.md` l.183).
- **Les civils** marchent dans la ville neuve, 60 au plus, et chacun est témoin (`TASKS/TM2-methode-civils.md`, étape 8). Le portefeuille est une simple donnée, sans modèle 3D (étape 7).
- **Surveillance 2** (une caméra) et **risque faible** pour le distributeur (plan l.206).
- **Le temps** : une journée de jeu dure **2 h** réelles ; 1 h de jeu = **5 min** réelles (décision du créateur du 06/11 au soir, `GAME_DESIGN.md` §6 l.226 ; 48 min avant). Une seule horloge : celle du ciel (`HotPointCiel`).
- **Aucune règle nouvelle ne paie plus qu'un lieu plus surveillé** (§4, plan l.235). Marques, noms bancaires et logos réels ou fictifs autorisés (§13).
- **Équipement** : le pied-de-biche fait forcer **25 % plus vite** pendant 10 min (`TM3-fonctions-elements.md` l.191).

**Ce que le plan laissait ouvert** (repris ici, tranché en section 8 ou posé en section 9)

- La durée pour forcer (plan : « hyp. 5 s dans Mad City ») et le montant (« sans source »).
- La carte volée : son contenu, son code, son plafond, sa durée de vie, et la réaction de la banque.
- Le nombre de distributeurs et leurs places.
- Les civils qui retirent : rythme, durée, ce qu'ils portent ensuite.
- Ce que voient et entendent les joueurs.

## 2. Forcer un distributeur : ce que font les jeux appréciés

| Jeu | Méthode | Durée | Gain | Gain d'un autre coup du même jeu | Recharge | Alerte police | Avis des joueurs | Sources |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| **Mad City** (Roblox) | Maintenir E | **5 s** | **600** | Caisse de magasin : **600** ; banque : jusqu'à 7 500 | **5 min** par distributeur | Aucune (pas d'alarme) | Non trouvé | [F27] [F28] [F29] |
| **GTA V**, événement « vol au distributeur » | Le joueur ne force pas : un voleur arrache le portefeuille d'un client, on le poursuit | — | Garder : **500 à 2 000 $** | Événement « vol de boutique » : **2 000 $** | L'événement revient sans fin | — | Non trouvé | [F1] [F2] [F3] |
| **GTA Online**, défi « Cashing Out » (2016) | Piratage, un mini-jeu par distributeur | Défi de 10 min | Non publié | — | — | Plus le piratage dure, plus la police risque d'arriver | Non trouvé | [F4] |
| **Mod GTA V** « ATM Robberies & Bank Heists » | E près du distributeur | Non trouvé | 550 à 11 000 $ | Petite banque : 20 000 à 2 000 000 $ | Non chiffré | 2 ou 3 étoiles au hasard | 406 824 téléchargements, 4,24/5 ; « still iconic mod » | [F5] |
| **CIT** (gendarmes-voleurs sur GTA San Andreas) | Bombe, puis rester près | **60 s** | 15 000 $ | Prime de 3 000 $ au policier qui arrête | **10 min** par distributeur | 40 points de recherche | Non trouvé | [F25] |
| **B-Zone** (serveur sur GTA San Andreas) | Bombe et code | 90 s pour ramasser | 12 500 à 37 500 | Vol de maison ou de commerce : 25 000 à 70 000 | **180 s** par distributeur | Recherché niveau 4 | Non trouvé | [F26] |
| **Serveurs de jeu de rôle GTA (FiveM)**, 10 scripts publics | Piratage, perceuse, explosif, ou arrachage à la corde avec une voiture | **5 à 30 s** de barre, souvent avec un mini-jeu | 500 à 15 000 | Caisse de supérette du cadre officiel QBCore : 100 à 450 | **3 à 15 min** par distributeur ; ou **1 à 30 min** pour tout le serveur | Souvent immédiate ; retardée de 20 à 35 s dans un script ; pistage 60 s après | « Good work », « working perfectly for me for two years » (sur l'installation) | [F6] à [F21], [P10] à [P19] |
| **Règlement d'un serveur de jeu de rôle** (Oasis) | — | — | — | Policiers exigés : distributeur **2**, supérette **3**, bijouterie 4, grande banque 5 | **15 min** pour tout le serveur | 2 policiers répondent d'abord | — | [F22] |
| **CMG** (serveur de jeu de rôle) | Pied-de-biche, puis couper les fils | Non trouvé | 25 000 à 45 000 £ | Non trouvé | Non trouvé | Police prévenue **100 %** ; alarme 30 % | **15 % des billets tachés d'encre** | [F24] |
| **Payday 2** | Brouilleur ou scie | Non trouvé | Un distributeur suffit pour l'objectif de 15 000 $ (Four Stores) | — | — | Ouverture au brouilleur sans alarme | « not let you farm more money » (distributeurs retirés en haute difficulté) | [F32] [F33] |
| **Da Hood** (Roblox) | À coups de poing | Non trouvé | 300 à 400 $ | 5 000 à 6 000 $ par heure | **2 min 50 s** | Non trouvé | Non trouvé | [C27] [P6] |
| **Watch Dogs: Legion** | Piratage | Non trouvé | 30 à 100 ETO | — | **1 h de jeu** | Non trouvé | « players only need ETO for cosmetics » | [C8] [C9] [C10] [F35] |
| **Thief Simulator 2** | Outil, code de 5 chiffres (2 donnés) | **120 s** avant l'alarme, 5 essais | Non trouvé | — | — | Alarme à la fin du compte à rebours | Non trouvé | [F36] |
| **Réel, France** | Explosif gazeux, explosif solide, **arrachage avec un engin volé** | Non trouvé | Préjudice moyen 35 000 à 50 000 € | — | — | Police-secours : **9 min** en moyenne (2024) | — | [F37] à [F43] |

**Ce qu'on en retient**
- **Le rapport distributeur / magasin, dans un même jeu où le joueur force lui-même** : Mad City **1,0** (600 contre 600) ; B-Zone **0,53** (25 000 contre 47 500, au milieu des fourchettes). GTA V (0,625 : 1 250 contre 2 000) ne compte pas : le joueur n'y force pas de distributeur. Les serveurs FiveM ne comptent pas non plus : le distributeur et la supérette y viennent de scripts d'auteurs différents, réglés chacun à sa façon (par exemple possible-atm, milieu 1 250, contre la caisse du cadre QBCore, milieu 275 : 4,5). Le règlement Oasis classe le distributeur sous la supérette (2 policiers contre 3).
- **Le plafond vient de nos règles** : le plan veut le distributeur sous la supérette (l.206) et la réserve des distributeurs sous celle de la banque (l.236). Avec le rapport de Mad City (1,0), 20 distributeurs garderaient 20 × 300 = 6 000 au plus, plus que la banque (3 500). On prend donc le rapport de B-Zone, **0,53** (section 8).
- **Maintenir E 5 s** : Mad City est le seul jeu à une seule touche ; les serveurs FiveM vont de 5 à 30 s, mais avec un mini-jeu en plus.
- **Recharge par distributeur** : 3 à 15 min, médiane **5 min** (Mad City, Elena, B-Zone, AP5, CIT, m-Atm, possible).

**Ce que disent les joueurs** (forcer)
- Mad City : le distributeur est un **petit arrêt dans une tournée** d'argent : « Rob Bank (dont forget ATMs) » [A2] ; « hit bank(atms also),Club and casino then turn in the cash » [A3] ; les mini-braquages servent de « fixed route » pour farmer [A1].
- Payday 2 : un distributeur qui paie trop fait du coup une machine à farmer : « you get around 5x the amount you need » [A5] ; « Atms were removed in death wish because they would be an instant completion » [A6] ; et ce farm lasse : « unlike doing Mallcrasher four or five times in a row » [A7].
- Serveurs FiveM : « 99% of scripts are repetitive, press E and wait for an animation » [A8] ; mais quand un serveur les durcit, « The biggest complain we have received is that it's too hard » [A9].
- **Ce qu'on en tire** : un distributeur **petit** et **rapide** (5 s, 55 à 160) plaît comme arrêt dans une tournée ; ce qui le rend vivant n'est pas la difficulté du geste mais ce qui l'entoure : l'alarme, la caméra, la police qui arrive, les civils qui fuient.

## 3. La carte volée et les comptes piratés : ce que font les jeux appréciés

| Jeu | Comment on l'obtient | Code | Montant | Limite | Blocage | Risque, alerte | Avis | Sources |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| **Watch Dogs** (2014) | Pirater le compte d'un passant (environ 2 s), puis retirer à un distributeur | Aucun | Quelques centaines à quelques milliers de dollars par compte | « no draw limit » | Aucun ; l'argent piraté est perdu si on meurt avant de retirer | Non documenté | Un joueur : « a couple billion », l'argent ne compte plus « after about an hour » ; « Accidentally robbed a charity worker » (poids moral de la fiche du passant) | [C1] à [C6] [C30] [C31] |
| **Watch Dogs 2** (2016) | Même piratage, argent viré directement, plus de distributeur | Aucun | 400 à 1 000 $ avec la compétence | Non trouvé | Immédiat | Le passant se fâche mais ne soupçonne jamais le héros | Non trouvé | [C2] [C7] |
| **GTA V** | Dépouiller un passant **juste après** son retrait | — | **30 à 120 $** après un retrait, contre **10 à 20 $** d'habitude | — | — | Les témoins appellent la police | « not the best way to get money » | [C13] |
| **GTA Online** | L'argent en poche se vole, l'argent en banque non | — | Un agresseur prend jusqu'à 10 000 $ en poche | Un agresseur à la fois | — | Un joueur au distributeur est une cible | Non trouvé | [C15] [C16] [C34] |
| **FiveM w2f-stolencard** | Carte trouvée dans une voiture | Aucun | 3 à 8 500 $ | **Un seul usage** | Usage unique | Aucune | Non trouvé | [C18] |
| **FiveM PDEV Card Skimming** | Copier la carte d'un passant (5 s), puis l'utiliser au distributeur (**10 s**) | Aucun | 500 à 15 000 selon 5 paliers | 10 cartes par heure | **Expire après 48 h** | Alerte au vol 100 % ; au distributeur 30 % à 90 % | Non trouvé | [C19] |
| **FiveM nc-pickpocket** | Vol à la tire avec mini-jeu | — | Argent 10 à 4 000 ; **carte bancaire 40 %** | 3 essais par passant | — | Échec : appel à la police 25 % ; découverte même après réussite 45 % | Non trouvé | [C21] |
| **FiveM randol_pickpocket** | Vol à la tire **de dos** (le passant ne doit pas regarder), 5 s | — | 45 à 90 $ | 30 s entre deux vols | — | Alerte police 10 % | L'auteur : fait pour le succès du vol à la tire sur Prodigy RP | [C20] |
| **FiveM qb-banking** (cadre officiel) | Carte à soi | **Oui**, choisi par le joueur | Selon le compte | 5 000 par jour (déclaré) | — | Aucune | — | [C17] |
| **Thief Simulator 2** | Outil de piratage | **Deviner 5 chiffres, 2 donnés**, chiffres justes gardés | Non trouvé | 5 essais, 120 s | — | Passants, patrouilles, caméras | Non trouvé | [C25] |
| **Règles de serveurs FiveM** | — | — | — | Vider le compte d'un autre joueur est interdit (Fat Duck) ; 30 min avant de revoler le même joueur (CCRP) | — | — | — | [C23] [C24] |

**Repères réels**
- Plafond d'une carte simple : **300 € par semaine** (Crédit Agricole) ; **1 000 € sur 7 jours** pour une carte classique (La Banque Postale), **650 €** au plus par retrait. **3 codes faux** : carte bloquée [C35] à [C38].
- Retrait moyen au distributeur : **126 €** en 2024 [C39] [C40].
- **73 %** des retraits frauduleux se font avec une carte perdue ou volée, environ **400 €** chacun (2024) : le voleur a donc presque toujours le code, sans qu'on sache comment [C42].
- Délai moyen avant de signaler une carte volée : **8 h** (enquête au Royaume-Uni, 2011) ; **17 %** des gens ne cachent pas leurs doigts en tapant le code [C43]. Chiffre français : non trouvé.
- Codes les plus courants : 18,6 % en 3 essais d'après [C44], mais ce sont des codes à 4 chiffres tirés de mots de passe divulgués, pas de vrais codes de carte ; pour les vrais codes de carte, **5,5 %** (section suivante, [C58]).

**Ce qu'on en retient**
- Aucun jeu apprécié ne demande le code, sauf Thief Simulator 2 (le deviner à moitié) et la carte qu'on possède soi-même. Le code vu par-dessus l'épaule n'existe dans aucun jeu trouvé : c'est une idée tirée du réel (17 % de codes visibles), qui relie la carte aux civils qui retirent. D'où la question 2.
- Les jeux limitent la carte volée : **un seul usage** (w2f) ou une **date d'expiration** (48 h, PDEV). Le réel donne le délai : **8 h** avant l'opposition.
- Le butin d'un passant **juste après un retrait** est **3 à 6 fois** plus gros dans GTA V (30 à 120 contre 10 à 20). **On ne le reprend pas** : chez nous, voler un civil (surveillance 1) paierait alors plus que forcer un distributeur (surveillance 2), ce que le plan interdit (l.235). Le civil qui vient de retirer garde un autre attrait : sa carte est sûre, et on peut voir son code.
- **Le délai avant blocage** dépend de qui le compte : 8 h dans la vie réelle, parce que la victime met du temps à s'apercevoir du vol ; dans notre jeu, le civil s'en aperçoit tout de suite (décision du créateur du 06/11 au soir ; 20 s avant pour un vol discret), puis il appelle (`TM3-fonctions-elements.md` l.183). Le plan liait le blocage à cet appel (l.206). D'où la question 3.
- **Limite par joueur** : 10 cartes par heure (PDEV [C19]) ; 30 min avant de revoler la même personne (CCRP [C24]).
- Les montants des jeux sont très au-dessus des nôtres, car leurs économies sont gonflées ; seuls les **rapports** (entre deux coups d'un même jeu) servent.

### Braquer le civil ou fouiller son corps pour avoir le code (idée du créateur, 06/11 au soir)

| Jeu, script ou réel | Ce qu'on fait | Chiffres | Qui prévient la police | Sources |
| --- | --- | --- | --- | --- |
| Andrew's RobNPC (FiveM) | Viser un passant : il lève les mains ; on peut aussi fouiller un passant mort | visée jusqu'à 15 m ; fouille du corps 4 s à 2 m ; carte bancaire 30 % des butins | la police locale, prévenue d'office pendant le vol | [C45] |
| sg-robnpc (FiveM) | Braquer un passant | 3 m ; 60 s entre deux vols | le passant fuit après le vol | [C46] |
| JP-StreetRobbery (RedM, 2026) | Le serveur tire : il obéit, se défend, ou n'a rien | se défend 15 %, rien 15 % | le shérif, après 5 vols | [C47] |
| Rob NPC (QB/ESX) | Braquer un passant | part qui s'enfuit réglable | le passant qui s'enfuit sort son téléphone | [C48] |
| srz_npc_witness (FiveM, 2026) | Témoins qui appellent | un corps trouvé : appel immédiat ; la nuit, vue réduite de moitié | les témoins ; les tuer annule l'appel | [C49] |
| Red Dead Redemption 2 | Fouiller un mort devant quelqu'un est un crime | — | les corps trouvés sont signalés | [C52] |
| Payday 2 | Tuer un civil | une somme retirée du butin (« cleaner cost ») | la police devient plus forte | [C50] |
| Deus Ex: Human Revolution | Fouiller un corps pour y trouver un code écrit | — | — | [C53] |
| Forcer le passant à dire son code ou à retirer | **Aucun jeu ni script trouvé** ; plusieurs serveurs RP l'interdisent entre joueurs (« Force victims to withdraw money from an ATM ») | — | — | [C54] |
| Réel (États-Unis, guide de police) | Le voleur force la victime à dire son code, ou à retirer elle-même ; plus rare que le vol juste après un retrait | 1 crime pour 1 à 3,5 millions de retraits | — | [C55] |

**Repères réels sur le code**
- **Code noté dans le portefeuille** : « One in 20 (5%) people surveyed keeps their Pin in their wallet » (Royaume-Uni, décembre 2020, Opinium, plus de 2 000 personnes) [C56] ; 9 % gardaient leur code avec la carte en 2011 (12 % dans le monde) [C57]. Chiffre français : non trouvé.
- **Deviner le code en 3 essais** (étude de Cambridge sur les vrais codes de carte, 2012) : 1,44 % sans rien savoir ; **5,52 %** quand on connaît la date de naissance, et 99 % des gens portent un papier qui la donne, à côté de leur carte [C58]. Les 18,6 % de [C44] venaient de codes à 4 chiffres tirés de mots de passe divulgués, pas de vrais codes de carte : **remplacés** par ce chiffre.

**Ce que disent les joueurs**
- L'alerte trop tardive gâche le braquage : « when police got alerted… the thief is far away » ; le joueur propose que le passant crie qu'il appelle [A22].
- Les mains levées trop longtemps font bête : « it looks dum when the NPC hold hear hands up » ; d'autres veulent un délai entre deux vols, « maybe 300 seconds » [A23].
- Tuer pour fouiller est mal vu sur les serveurs RP : « You kill them specifically because you want to rob their body » y est interdit [A24].

**Ce qu'on en retient**
- Braquer un passant est courant et apprécié ; **lui faire dire son code** n'existe nulle part : c'est nouveau, et cela vient du réel [C55].
- Le passant braqué **appelle tout de suite** (comme le vol à l'arraché, TMF l.183) : la carte n'est bonne que pendant ces 15 s, donc il faut le braquer **au distributeur**.
- Le **papier dans le portefeuille** (5 %) répond à « en fouillant sur lui », sans violence, avec le vol déjà prévu (discret ou à l'arraché).
- Les **3 essais** tombent à **5,5 %** (1 chance sur 18) : le code vu, noté ou donné compte davantage.
- **Tuer** : un mort n'appelle pas, donc la carte resterait bonne 8 h de jeu (40 min). Tuer paierait plus que braquer, ce que refusent les serveurs RP [A24] et Payday 2 [C50]. Il faudrait au moins un appel immédiat quand le corps est trouvé [C49] [C52].
- **Décision du créateur (06/11 au soir)** : tout est permis, comme un vrai criminel. Contre l'écueil « tuer paie plus » : corps trouvé = appel immédiat et carte bloquée (`CORPS_TROUVE`, piste) ; `CIVIL_TUE` 10, violence ; le civil volé ou braqué peut se défendre (15 % dans JP-StreetRobbery [C47]). Et au distributeur, le civil braqué peut être **forcé à retirer** lui-même, comme dans le réel [C55] (fiche, D17).

**Ce que disent les joueurs** (carte et comptes piratés)
- Watch Dogs : l'argent trop facile devient inutile : « I realized that money was worthless within my first hour of playing the game » [A10] ; « what's the point of stealing thousands upon thousands of dollars » [A11] ; et ce n'est pas la difficulté qui manque : « making it harder to hack is not going to solve anything » [A12], mais des dépenses : « This game needs more incentive for the player to steal money » [A13].
- Watch Dogs 2 : d'autres activités rapportent plus vite (« Drone race = 15,000$ in 55 seconds ») [A14]. Aucun avis lisible sur la fin du retrait au distributeur.
- **Ce qu'on en tire** : la carte doit rester **un petit gain** (20 à 80), et l'argent doit servir : c'est le travail de la session argent-sac (boutique, garage, version 1).

## 4. Les civils au distributeur

| Jeu ou réel | Rythme | Ce qu'on voit | Ce qu'on peut leur faire | Sources |
| --- | --- | --- | --- | --- |
| **GTA V** | Non chiffré : « attendre quelques instants » qu'un passant arrive | Les passants qui marchent devant s'arrêtent et retirent ; s'ils voient le joueur trop près, ils s'inquiètent et repartent | Le suivre et le dépouiller loin des témoins (30 à 120 $) | [C13] [C16] [C32] |
| **GTA V**, « vol au distributeur » | Au hasard, sans fin, au moins 7 lieux (station, banque, supérette, parking) | Un voleur arrache le portefeuille d'un client | Poursuivre le voleur ; garder ou rendre | [C11] [C14] [C33] |
| **GTA San Andreas** | Un seul distributeur utilisable | Les passants s'arrêtent et retirent | Les dépouiller juste après | [C16] |
| **Watch Dogs 2**, mission « Bottom Dollar » | 7 distributeurs piégés | Le client vu par la caméra du distributeur | Lui faire un cadeau, lui prendre de l'argent ou le dénoncer | [C29] |
| **FiveM** | Aucun script public où des PNJ vont retirer | — | — | — |
| **Réel, France** | **1 078 millions** de retraits en 2024 pour **42 578** distributeurs : environ **69 retraits par distributeur et par jour** (calcul) | — | — | [C39] [P21] |

**Ce qu'on en retient**
- GTA V est le seul grand jeu où les passants retirent, et la communauté en a fait une occasion de vol (un guide entier sur ce thème, [C13]).
- **Rythme** : 69 retraits par jour réel, ramenés à notre journée de jeu de 2 h, donnent **un retrait toutes les 104 s** à chaque distributeur (120 × 60 ÷ 69 = 104,3 ; 42 s avec l'ancienne journée de 48 min). On garde le rythme réel : un seul distributeur offre encore 34 retraits par heure, plus de 3 fois la limite de 10 cartes par heure et par bandit.

**Ce que disent les joueurs** (civils au distributeur, GTA V)
- Voler un passant après son retrait plaît comme une trouvaille : « I found it kinda cool » ; « it's about opportunity and coincidence » [A15] ; mais les victimes sont rares : « I then struggled to find other subjects » [A15].
- Les sommes sont petites mais plus grosses qu'à l'ordinaire : « I got $233 from him rather than $5-$35 like usual » [A16].
- Les joueurs veulent voler **sans bruit** : « I just wanna rob them silently » [A17] ; « Smacked him with a baseball bat. $187 & no stars » [A16].
- **Ce qu'on en tire** : le rythme de 104 s (34 retraits par heure à chaque distributeur) répond à la rareté ; le vol discret, le code vu et la carte répondent au « sans bruit ». On ne reprend pas le gros portefeuille après un retrait (section 3).

## 5. Combien de distributeurs, où, et la recharge

| Jeu ou réel | Nombre | Densité | Lieux porteurs | Écart entre voisins | Sources |
| --- | --- | --- | --- | --- | --- |
| **GTA Online** (« Cashing Out ») | 107 sur 75,84 km² | 1,41 au km² (carte entière, surtout campagne) | Banques 22 %, supérettes 18 %, stations 10 %, tours de bureaux 10 %, galeries 9 %, autres commerces 9 %, bars 7 %, lieux publics 14 % ; **1,45 distributeur par emplacement** | — | [P1] [P3] |
| **Ville de Los Santos** (liste de 90 positions [P24], gardées si elles sont dans la ville : y < 1 000 et −2 200 < x < 1 500 ; distributeurs à moins de 20 m réunis) | 61 distributeurs, 51 emplacements | **8,9 emplacements au km²** sur l'enveloppe des points (5,7 km²) : borne haute, car l'enveloppe est plus petite que la ville | — | médiane **128 m**, quart bas 61 m | [P24] |
| **Centre de Nice** (OpenStreetMap, carré de 4,89 km²) | 53 emplacements | **10,8 au km²** | presque tous des banques | médiane **90 m** | [P23] |
| **Centre de Paris** (OpenStreetMap, carré de 4,86 km²) | 69 emplacements | 14,2 au km² | banques | médiane 85 m | [P23] |
| **Mad City** | 10 (2 à la banque, 8 à l'aéroport) | — | banque, aéroport | — | [F27] [F28] |
| **Da Hood** | 16 | — | — | — | [P6] |
| **France** (fin 2024) | 42 578 sur 29 442 sites | 7,9 pour 10 000 habitants ; **1,45 par site** | moins de 2,5 % hors des banques | — | [P21] [P22] |

| Recharge | Délai | Portée | Sources |
| --- | --- | --- | --- |
| Da Hood | 2 min 50 s | par distributeur | [P6] |
| B-Zone, AP5 | 3 min | par distributeur | [F26] [F15] |
| Mad City, Elena | 5 min | par distributeur | [F27] [F14] |
| CIT, m-Atm, takenncs | 10 min | par distributeur | [F25] [F12] [P12] |
| possible-atm-robbery | 15 min | par distributeur | [F9] |
| Règlement Oasis | 15 min | tout le serveur | [F22] |
| Watch Dogs: Legion | 1 h de jeu | par distributeur | [F35] |
| GTA Online, « vol de boutique » | 20 min | toute la session | [P4] |
| Réel | un distributeur contient 80 000 à 300 000 € ; un exemple américain est rechargé tous les 9,3 jours | — | [P25] [P26] |

**Ce qu'on en retient**
- La ville de GTA V et le centre de Nice ont presque la même densité : **9 à 11 emplacements au km²**. Notre ville a **1,41 km²** de quartiers bâtis (polygones de `Data/VilleNeuve/Quartiers.csv`, sans plage, parc, champs ni forêts ; calcul du 06/11). Cela donne **13 à 15 emplacements**.
- Un emplacement porte **1,45 distributeur** en moyenne, en France comme dans GTA Online.

**Ce que disent les joueurs** (délai avant de revoler)
- GTA Online : « the coold own period is really short » ; « you can rob it infinite times » [A18].
- FiveM : avec un délai mal réglé, « two players go around and rob every 24/7 in the course of an hour » [A19] ; un auteur passe d'un délai par magasin à un délai par joueur, et alors plusieurs joueurs braquent le même magasin en même temps [A20].
- Mad City : des tricheurs changent de serveur pour vider tous les mini-braquages [A21].
- **Ce qu'on en tire** : un délai **par grappe** (10 min, le même pour tout le serveur, T06a E9) **et** une limite **par joueur** pour les cartes (10 par heure). Changer de serveur : règle déjà acceptée par le plan (§5.12 : recharges propres à chaque serveur, à mesurer en version 1).
- Aucune plainte « délai trop long » trouvée (Reddit fermé à nos outils).

## 6. Ce que les joueurs voient et entendent

| Jeu ou réel | Image | Son | Sources |
| --- | --- | --- | --- |
| **GTA Online**, « vol de boutique » | Point rouge sur la carte | Alarme entendue par les joueurs **à moins de 100 m** (citation vérifiée) | [P4] |
| **Watch Dogs** | Écran d'erreur, puis billets qui sortent ; distributeur mural avec bandeau lumineux | — | [P5] |
| **Mods GTA V, scripts FiveM** | Billets qui tombent au sol ; étincelles de perceuse ; distributeur arraché par une corde | Bip d'alarme toutes les **1,2 s**, entendu jusqu'à **60 m** (XS-Robberies) ; son de perceuse | [P8] [P10] [P15] [P16] [P17] |
| **Scripts FiveM** | Distributeur déjà vidé : **message texte** « recently robbed » et temps restant | — | [P10] [P11] |
| **Réel** (arrêté municipal) | **Lumière couplée à l'alarme** | Sirène **105 dB au plus, 3 min au plus** | [P28] |

- Aucun grand jeu ne montre un distributeur « vide » autrement que par un message, ni un nuage d'encre. Ce sera notre choix (section 8).
- **24 sons libres** (CC0, domaine public) trouvés sur freesound.org : bips, clavier, refus, lecteur de carte, billets comptés, sonnette d'alarme, sirène, perceuse sur métal, étincelles (liste et liens en section 11, [P32] à [P55]). Ils n'ont pas été écoutés : la session sons les juge.

## 7. Repères réels en France (sans point de droit)

- **42 578** distributeurs fin 2024, **40 804** fin 2025 [P21] [P22].
- **Attaques** : en 2013, **140** attaques à l'explosif, dont 112 en zone gendarmerie [F38] ; en Europe (19 pays), 592 arrachages et 602 attaques à l'explosif en 2024 [F41]. L'État a **généralisé les systèmes qui tachent les billets** d'encre ; le butin taché est inutilisable [F37] [F42].
- **Police-secours** arrive en **9 min** en moyenne après un appel (2024) [F43].

## 8. Ce qu'on en tire : nos chiffres

| Chiffre | Notre valeur | Repères | Pourquoi |
| --- | --- | --- | --- |
| Durée pour forcer | **5 s** (Maj + E maintenu) ; **3,75 s** avec un pied-de-biche | Mad City 5 s ; FiveM 5 à 30 s avec mini-jeu | Mad City est le seul jeu où l'on maintient une touche, comme chez nous. La banque se force en 3 s (`Lieux_VilleNeuve.csv`) parce qu'elle a 6 points, des gardes et des caméras ; le distributeur n'a qu'un point, dans la rue. |
| Butin d'un distributeur forcé | **55 à 160 pièces** (milieu 107,5) | Rapport au magasin du même jeu : Mad City 1,0, B-Zone 0,53 ; notre supérette 100 à 300 (milieu 200) | 0,53 × 200 = 106, avec le même écart que la supérette (± 50 %) : 53 à 159, arrondi à 55 à 160. Le rapport de Mad City dépasserait la banque (section 2). |
| Réserve totale des 20 distributeurs | **3 200 au plus**, **2 150 au milieu** | Banque : 2 000 à 3 500 | Le plan veut la réserve des distributeurs sous celle de la banque (l.236) : 3 200 < 3 500 et 2 150 < 2 750. Vider les 14 grappes en 10 min est impossible : chaque grappe donne une alarme et 15 points de chaleur, et la chaleur plafonne à 100. |
| Recharge | **10 min par grappe**, comptée comme tout lieu de la fouille : dès la première alarme ou le premier forçage fini (T06a, E9) | Jeux : 3 à 15 min, médiane 5 ; CIT et m-Atm 10 min | Chiffre déjà fixé par `GAME_DESIGN.md` §4, dans la fourchette des jeux. |
| Alarme | Une par grappe et par visite (une visite dure jusqu'à la fin de la recharge, T04b) ; son entendu à **100 m**, **3 min** au plus, avec une lampe | GTA Online 100 m ; FiveM 60 m ; réel 3 min au plus et lumière | Règle commune de la piste pour tous les lieux (T04b, S1). Lumière rouge : le bleu et l'orange sont réservés aux camps (`STYLE.md` §4). |
| Bruit du forçage, bips, billets | Portée **60 m** | XS-Robberies : alarme de distributeur entendue à 60 m [P15] | Seule portée trouvée pour un bruit de distributeur ; le volume est réglé par la session sons. |
| Carte dans un portefeuille | **40 %** des portefeuilles ; **100 %** si le civil vient de retirer | nc-pickpocket 40 % | Le civil qui vient de retirer a forcément sa carte sur lui. |
| Retrait avec la carte | **Un seul**, **20 à 80 pièces** (l'échelle des passants, `TM3-fonctions-elements.md` l.189), E maintenu **10 s** | w2f : un usage ; PDEV : 10 s ; plafond réel d'une carte simple : 300 € par semaine contre 126 € retirés en moyenne | Voler un civil (surveillance 1) ne doit pas payer plus qu'un distributeur forcé (surveillance 2, plan l.235) : portefeuille d'un passant (20 à 80) + carte (20 à 80) = 100 au milieu, sous les 107,5 d'un distributeur. Le même plafond vaut pour toutes les cartes, même celle d'un homme d'affaires. |
| Cartes par joueur | **10 retraits par heure** au plus | PDEV : 10 cartes par heure | Contre le « farm » des civils (plan §5.3) : un civil neuf passe toutes les 104 s à chaque distributeur, soit 34 par heure. |
| Blocage de la carte | Question 3 : **à l'appel du civil** (environ 15 s après un vol remarqué ; un vol en douce sans témoin n'est pas remarqué, 07/11) ; **8 h de jeu** (délai réel ; 40 min réelles avec la journée de 2 h) si le civil ne peut pas appeler (téléphone volé) | Réel : 8 h ; jeux : un usage (w2f), 48 h (PDEV) ; plan l.206 | Le civil du jeu s'aperçoit du vol tout de suite (décision du créateur du 06/11 au soir) ; il appelle en 15 s (`GAME_DESIGN.md` §5). |
| Code (question 2) | **Vu** en restant à **2 m** derrière le civil, hors de son champ de vision (**cône de 120°**), pendant ses **10 s** de retrait ; **noté** sur un papier dans **5 %** des portefeuilles qui ont une carte ; **donné** par le civil braqué ; **trouvé** sur le corps d'un civil tué (5 %, comme le portefeuille) ; sinon **3 essais** à **1,9 %** chacun (**5,5 %** en tout), puis la carte est avalée | 17 % des gens ne cachent pas leur code ; 5 % gardent leur code dans le portefeuille [C56] ; 3 essais sur de vrais codes de carte, date de naissance connue : 5,52 % [C58] ; vol de dos de randol_pickpocket | 2 m : distance d'interaction (`Joueur.csv`, `distance_interaction_cm` 200) ; 120° : cône des témoins civils (accord pnj-civils et piste, `TM2-circulation-pietons.md` l.35). |
| Civil qui retire | Un retrait toutes les **104 s** au plus à chaque distributeur dans le rayon actif ; **10 s** de retrait ; le civil qui passe à moins de **6 m** (la largeur du trottoir) d'un distributeur libre s'y arrête | Réel : 69 retraits par jour ; GTA V : les passants qui passent devant s'arrêtent | 120 min × 60 ÷ 69 = 104,3 s (journée de 2 h ; 41,7 s avec l'ancienne de 48 min), calculé depuis l'horloge du ciel. 6 m : `bord_m` des avenues (`Data/VilleNeuve/TypesRoutes.csv`). |
| Nombre et places | **20 distributeurs en 14 grappes** ; au moins **60 m** entre deux grappes | 9 à 11 emplacements au km² ; 1,45 par emplacement ; quart bas de Los Santos 61 m | 1,41 km² × 9,9 = 14 grappes ; 14 × 1,45 = 20,3, donc 20. Version 1 avec les 2 agences : 15 grappes, toujours 20 (ci-dessous). |
| Pertinence réseau | **150 m** | Objectifs de la fouille : 150 m (T06a, E10) | Même règle que tous les objectifs ; l'état des grappes est dans la liste des lieux, toujours envoyée (T06a, E1). |
| Chaleur | Forcer : `CAMBRIOLAGE` (15) + `BUTIN_PAR_100_PIECES` (3), **aucun acte nouveau** ; retrait avec la carte : `RETRAIT_CARTE_VOLEE` **2** + `BUTIN_PAR_100_PIECES` ; braquer un civil : `BRAQUAGE_CIVIL` **10**, violence ; tuer : `CIVIL_TUE` **10** | Échelle de TMF : délits discrets 2 à 5 ; GTA V : voler ou tuer un civil = 1 étoile, et chez nous 1 étoile = 10 (`VOL_VOITURE`) | Forcer est un cambriolage bruyant ; le retrait est discret, comme `VOL_CIVIL_DISCRET` (2). Valeurs écrites par la piste le 06/11 (braquage et civil tué : le soir, fiche T04b A7-A8). |

**Les 14 grappes** (répartition de GTA Online appliquée à 20 distributeurs ; la session carte choisit les points exacts) :

| Lieu porteur | Quartier | Grappes | Distributeurs par grappe | Total | Part dans GTA Online |
| --- | --- | --- | --- | --- | --- |
| Banque (`BANQUE_1`), façade | CENTRE | 1 | 3 | 3 | banques 22 % |
| Banque internationale, pied de la tour | AFFAIRES | 1 | 2 | 2 | (banques) |
| Tour de bureaux | AFFAIRES | 1 | 2 | 2 | tours 10 % |
| Supérettes | COMMERCES (2, à 60 m au moins l'une de l'autre), CITE (1), VILLAS (1) | 4 | 1 | 4 | supérettes 18 % |
| Station-service (`STATION`) | COMMERCES | 1 | 1 | 1 | stations 10 % |
| Hypermarchés, entrée (n'importe lesquels des 15) | COMMERCES | 2 | 2 | 4 | galeries 9 % |
| Bar-tabac (lieu de la session commerces) | PORT (1) ; la session commerces n'en met aucun en RESIDENTIEL (T06c L1, 07/11) | 1 | 1 | 1 | bars 7 % |
| Lieux publics | corniche (1), place du VILLAGE (1), petite place ou abri couvert du RESIDENTIEL (1) | 3 | 1 | 3 | lieux publics 14 % (3 sur 20 = 15 %) |
| **Total** | | **14** | 1,43 | **20** | |

- **Sans distributeur** : la zone d'activités et les entrepôts du port : aucun commerce ni lieu public pour les porter. Aucun quartier n'est lié au crime pour autant (`GAME_DESIGN.md` §13) : les quartiers d'habitation (centre, résidentiel, cité, villas, village) en ont tous.
- **Version 1, avec les 2 agences bancaires** (oui du créateur, 06/11, session banque) : chaque agence porte **1 distributeur** en façade, en grappe à part (COMMERCES et CITE) ; la grappe du **2e hypermarché** disparaît. Total : **20 distributeurs en 15 grappes**. Pourquoi : la réserve doit rester sous la banque, donc **21 distributeurs au plus** (3 500 ÷ 160 = 21,9) : 2 agences à 2 distributeurs en plus (24) donneraient 3 840 ; la densité donne **15 emplacements au plus** (section 5), donc une grappe sort ; les hypermarchés sont la part la plus forte par rapport à GTA Online (4 sur 20, 20 %, contre 9 %) et passent à 2 sur 20 (10 %). La part des banques monte à 7 sur 20 (35 %, contre 22 % dans GTA Online), ce qui va vers la vraie ville française (presque tous les distributeurs sont aux banques, section 5).

## 9. Les décisions à demander au créateur

**Réponses du créateur (06/11, 22 h 30)** : « A partout » pour les questions 1, 3, 4, 5 et 6 ; question 2 : sa réponse est écrite ci-dessous.

1. **Les deux façons de voler un distributeur ?**
   - A : **forcer** (bruyant, alarme) **et** la **carte volée** (discret, avec un portefeuille volé).
   - B : forcer seulement.
   - C : la carte seulement.
   - **Recommandation : A.** Le plan le prévoit (l.1007) ; les deux façons rappellent « forcer ou crocheter » (`GAME_DESIGN.md` §4).
2. **Le code de la carte volée** — **réponse du créateur (06/11 au soir)** : « on s'en fou, modifié la régle on peut eléminé des pnj ou des civile faire en sorte que tout soit possible et optimisé tout ca comme un vrais criminele si il a une arme il peut le faire si il veut négosié ou lé volé il peut mais si il le vole il le pnj s'en rends comte toutes suite et meme parfois le pnj peut sortie une arme et tirer sur la persone qui veut le voler ou il peut le tapé ». Donc tout est possible : voir le code, le trouver noté (5 %), braquer le civil pour qu'il le dise ou qu'il retire lui-même, le tuer et fouiller son corps, deviner (3 essais, 5,5 %). Le civil remarque tout vol, sauf en douce sans témoin (07/11) ; parfois il frappe ou tire. Écrit dans `GAME_DESIGN.md` §5 et §6.
3. **Quand la carte volée est-elle bloquée ?**
   - A : **quand le civil appelle** (environ 15 s après un vol remarqué ou un braquage) ; 8 h de jeu (40 min réelles) s'il n'appelle pas (vol en douce sans témoin, téléphone volé).
   - B : **8 h de jeu** (40 min réelles) après le vol, toujours (le délai réel de 8 h, au temps du jeu).
   - **Recommandation : A.** C'est ce que prévoyait le plan (l.206) : il faut voler et retirer vite, au même distributeur, ou voler aussi le téléphone.
4. **L'encre sur les billets**
   - A : pas d'encre.
   - B : 15 % des forçages tachent les billets (comme le serveur CMG) : le butin de ce distributeur ne vaut rien.
   - C : seulement les distributeurs de la banque.
   - **Recommandation : A.** Un seul jeu le fait, et un coup perdu au hasard frustre sans rien apprendre au joueur.
5. **Arracher un distributeur avec une voiture** (très présent sur les serveurs FiveM inspirés de NoPixel, et dans le réel)
   - A : oui, en version 1, avec les gros objets portés et les grands coups.
   - B : oui, dès le prototype (J3).
   - C : non.
   - **Recommandation : A.** Il faut d'abord porter les objets lourds (brique PORTER, T06e) et attacher un câble à la voiture : deux briques qui n'existent pas encore.
6. **Le modèle 3D du distributeur**
   - A : fait par programme dans Blender par la session carte, comme le reste de la ville, après 3 ou 4 croquis de styles différents.
   - B : modèle gratuit BlendSwap n°13280 (CC0), à retoucher ; tu le télécharges.
   - C : modèle payant Modern ATM Machine sur Fab, **2,66 € HT**, prêt pour Unreal ; tu l'achètes toi-même.
   - **Recommandation : A.** Même style que la ville, marques et logos réels ou fictifs autorisés, deux formes (mural et sur pied, comme dans GTA V et Watch Dogs).

**Décisions générales du plan qui bloquent ce système** (posées par la session d'origine, pas reposées ici) : décision 1 (la ville neuve devient la carte : places des 14 grappes) ; décision 5 (distributeurs forcés dès J2, en gris) ; questions 5.3 (sac), 5.4 (poches) et 5.8 (perte à l'arrestation) de `TASKS/JEU-argent-sac-rangement.md`.

## 10. La méthode technique dans Unreal 5.8 (vérifiée dans les en-têtes du PC)

Chemins relatifs à `C:\Program Files\Epic Games\UE_5.8\Engine\`. « l. » = ligne relue le 06/11 pour cette étude.

**Le découpage, d'abord.** `ARCHITECTURE.md` l.27 : chaque module ne dépend que de Core et Data et parle aux autres par Core ; seule exception, l'interface de la touche E (`Player/HotPointInteractif.h`), que tous les modules mettent en œuvre (l.70). Nos dossiers sont dans le module **Ville** (`Ville/Distributeurs/`), comme les civils (`Ville/Pietons/`) ; l'objectif commun et le sac sont dans **Crime** (T06a, T06s). D'où le partage, proposé par la session fouille et retenu le 06/11 :
- **le distributeur est l'objectif `DISTRIBUTEUR` de la fouille** (Crime, un seul acteur) : Maj + E (forcer, barre, alarme, butin, recharge de la grappe) **et** E (retirer avec la carte volée), codés par la fouille dans son objectif d'après **nos règles et nos chiffres** (`Data/Distributeurs.csv`, qu'elle lit seulement) ; écran, sons et effets joués à ses changements d'état, avec **nos fichiers** (`Content/Distributeurs/`) ;
- **notre code** (Ville) : les civils qui retirent (places, rythme, code vu), le blocage des cartes à l'appel du civil, les mesures de partie ; il apprend ce que fait le distributeur par les événements de Core (`OnFouille`, `OnCrime`, `OnRapport`) ;
- **nos essais** vérifient le tout.

| Besoin | Méthode retenue | Pourquoi (éprouvé) | En-têtes et fichiers du projet |
| --- | --- | --- | --- |
| Un distributeur dans le monde | Un **vrai acteur répliqué** (l'objectif de la fouille), posé par le serveur au démarrage d'après le CSV des positions ; jamais une instance de maillage | Règle du plan pour tous les objectifs (l.1038) | `Source/Runtime/Engine/Classes/GameFramework/Actor.h` l.759 `SetReplicates`, l.306 `GetLifetimeReplicatedProps` |
| Peu de trafic réseau | **Dormance** : `SetNetDormancy(DORM_DormantAll)` après la pose, `FlushNetDormancy()` à chaque changement. Pas `DORM_Initial` (réservé aux acteurs placés dans la carte) | Méthode d'Epic ; la même que les objectifs de la fouille (T06a, E10) | `Actor.h` l.3174, l.3178 ; `Source/Runtime/Engine/Classes/Engine/EngineTypes.h` l.3597-3608 ; https://dev.epicgames.com/documentation/en-us/unreal-engine/actor-network-dormancy-in-unreal-engine |
| Pertinence réseau | **150 m** (`SetNetCullDistanceSquared`), comme les objectifs de la fouille ; l'état des grappes (en recharge ou non) est dans la liste des lieux, toujours envoyée (T06a, E1), pour la carte de la ville | Un joueur loin ne reçoit rien ; la carte voit tout | `Actor.h` l.900, l.4648 ; projet : `Source/HotPoint/VilleNeuve/CasseMonde.h` (liste toujours envoyée) |
| État vu de tous, rattrapé par qui arrive en cours de partie | Propriétés répliquées avec rappel (`ReplicatedUsing`) : utilisateur (joueur ou civil), heure de début, carte refusée ; l'objectif de la fouille réplique son propre état (vide, en recharge). Un acteur qui devient pertinent envoie tout son état au premier envoi | Une propriété répliquée est renvoyée à tout nouveau venu | `Source/Runtime/CoreUObject/Public/UObject/ObjectMacros.h` l.1131 `ReplicatedUsing` ; `Source/Runtime/Engine/Public/Net/UnrealNetwork.h` l.259 `DOREPLIFETIME` ; `Source/Runtime/Engine/Classes/GameFramework/GameStateBase.h` l.72 `GetServerWorldTimeSeconds` |
| E et Maj + E | L'objectif `DISTRIBUTEUR` met en œuvre `IHotPointInteractif` : **Maj + E** forcer (la demande du personnage porte « forcer », changement de T06a) ; **E** retirer avec une carte active (`UHotPointSac`, même module Crime). Le message réunit les deux lignes | Une seule touche pour tout le jeu (T02c) ; un seul acteur, aucune dépendance entre modules | `Source/HotPoint/Player/HotPointInteractif.h` l.15-25, l.33-42 ; `Source/HotPoint/Player/HotPointPersonnage.h` l.105 ; plan l.1037 |
| Savoir quel distributeur a agi | L'objectif porte en étiquettes (Tags) le nom de sa grappe et de sa ligne (T06a, E14) ; les événements reçus (`OnFouille`, `OnCrime` avec `Victime` = l'objectif) les donnent, sans inclure `Crime/` | Aucune dépendance entre modules | `Actor.h` l.1344 `Tags`, l.2073 `ActorHasTag` |
| Recharge, alarme, butin | Ceux de l'objectif et du lieu `DISTRIBUTEURS` de la fouille (T06a, E8 à E10) : une seule source de vérité | Pas de double compte | `TASKS/T06a-lieux-fouille-butin.md` E9, E14 |
| Notre sous-système | Un **sous-système du monde** (Ville), sur le serveur : tient les places des civils et leur rythme, note « code vu » (bandit, civil), bloque les cartes d'un civil quand il appelle (`OnRapport` de son témoignage), suit l'état de chaque distributeur d'après les événements, et écrit les mesures | Pas d'acteur en plus | `Source/Runtime/Engine/Public/Subsystems/WorldSubsystem.h` l.16, l.34 `ShouldCreateSubsystem`, l.43 `OnWorldBeginPlay` |
| Réglages lisibles | `Data/Distributeurs.csv` (règles : durées, montants, limites, chances, chemins des sons et effets) ; positions et caméras : `Data/Distributeurs_Quartier.csv` (quartier gris, à nous) et `Data/VilleNeuve/Distributeurs_VilleNeuve.csv` (session carte), lues par la fouille pour poser ses objectifs | Règle du projet ; Data est partagé par tous | `Source/HotPoint/Data/HotPointTablesJeu.cpp` l.34-82 (`FHotPointTableCsv`) |
| La carte volée | Un équipement de poche (session argent-sac) ; ses données (civil, heure du vol, code vu, essais restants, bloquée, déjà utilisée) restent sur le serveur. L'objectif les lit directement (même module Crime) ; notre code les change par l'interface de Core `IHotPointPorteur` (`ModifierObjet` : bloquée) ; « code vu » est donné à la carte par la session civils au vol du portefeuille, d'après notre sous-système (même module Ville) | Le client ne peut pas fabriquer une carte | `TASKS/T06s-argent-sac-rangement.md` l.420 ; `Actor.h` l.3818 `FindComponentByInterface` |
| Le client ne décide rien | Chaque demande (forcer, retirer, taper un code) est revérifiée par le serveur dans l'objectif : camp, distance, regard, utilisateur en cours, carte présente et valide, 10 retraits par heure ; chaque refus est écrit au journal | Plan « Anti-triche » (l.1051) | `ObjectMacros.h` l.1060 `WithValidation` ; `HotPointPersonnage.h` l.105 |
| Crime, chaleur, piste | Envoyés par l'objectif : forçage `OnCrime{Acte=CAMBRIOLAGE}` ; retrait `OnCrime{Acte=RETRAIT_CARTE_VOLEE}` ; carte bloquée `OnRapport{Source=CAMERA_LIEU}` (événement de Core demandé à Ibrahim par la piste). « Voir » de la caméra du distributeur : T07c (Ibrahim) | Accord avec la piste (06/11) | `Source/HotPoint/Core/HotPointTypes.h` (`FHotPointCrime`) ; `Source/HotPoint/Heat/HotPointChaleur.cpp` ; `TASKS/T04b-piste.md` S7 |
| L'écran (en service, hors service, carte refusée, code faux) | Des **pictogrammes** dans une seule texture (pas de mots : le jeu sera traduit, plan l.1019), matière à nous ; l'objectif passe l'état par les données propres du composant (case notée dans notre CSV), sans matière dynamique par distributeur | Pas de coût par objet ; même méthode que les teintes des civils | `Source/Runtime/Engine/Classes/Components/PrimitiveComponent.h` l.1185 `SetCustomPrimitiveDataFloat` |
| Sons | Joués par l'objectif chez chaque client, à partir de son changement d'état répliqué ; fichiers et portées lus dans notre CSV (60 m pour le forçage) | Un nouveau venu n'entend pas une vieille alarme | `Source/Runtime/Engine/Classes/Kismet/GameplayStatics.h` l.754 `SpawnSoundAtLocation` ; `Source/Runtime/Engine/Classes/Engine/Attenuation.h` l.95 `FalloffDistance` |
| Effets (étincelles, billets qui jaillissent) | Niagara, joués par l'objectif chez chaque client, jamais répliqués ; nos fichiers (`Content/Distributeurs/`, cuits avec le jeu : demandé à la session d'origine) | Décor local, comme les éclats de la casse | `Plugins/FX/Niagara/Source/Niagara/Public/NiagaraFunctionLibrary.h` l.93 `SpawnSystemAtLocation` |
| La place du civil qui retire | Une **table du serveur** dans notre sous-système : `ReserverPlace`, `CivilARetire`, `LibererPlace`, appelées directement par l'IA des civils (même module Ville) ; un distributeur occupé, vide ou en recharge est connu par les événements de Core. **Pas de Smart Objects** : le greffon est éteint dans le projet, et il tire un greffon expérimental et un greffon bêta (même conclusion que la session commerces, `JEU-commerces.md` l.179) | Un distributeur n'a qu'une place | `Plugins/Runtime/SmartObjects/SmartObjects.uplugin` l.13 (`EnabledByDefault : false`), l.42 et l.46 (dépendances) ; `Plugins/Runtime/WorldConditions/WorldConditions.uplugin` l.15 (`IsExperimentalVersion`) ; `Plugins/Experimental/GameplayTargetingSystem/TargetingSystem.uplugin` l.15 (`IsBetaVersion`) ; `ARCHITECTURE.md` l.51 (module Ville) |
| Collision et navigation | Distributeur sur pied : collision bloquante, obstacle pour la navigation de la police (méthode de T06a, E13) ; il ne casse pas : il n'est pas dans `Cassables.csv` (TM3e) | Un objet de jeu ne doit pas disparaître sous une voiture | `TASKS/T06a-lieux-fouille-butin.md` E13 ; `Data/VilleNeuve/Cassables.csv` |
| Mesures de partie | `Saved/Mesures/distributeurs.csv` sur le serveur, au format commun de la session arrestation | Accord du 06/11 | `Source/Runtime/Core/Public/Misc/App.h` l.292 `GetSessionId` |
| Essais réseau | 2 joueurs simulés (50 ms par sens, 1 % de pertes), serveur dédié simulé, client tricheur, nouveau venu, 15 clients | Modèle `HotPoint.TP1.ServeurDedie` | `Source/Editor/UnrealEd/Classes/Settings/LevelEditorPlayNetworkEmulationSettings.h` l.23 `MinLatency`, l.31 `PacketLossPercentage`, l.49 ; `Source/Editor/UnrealEd/Classes/Settings/LevelEditorPlaySettings.h` l.100 `PIE_Client`, l.380 `bLaunchSeparateServer` ; projet : `Source/HotPoint/Personnages/Tests/HotPointTP1ReseauTest.cpp` l.655-666 |

**Ce qu'on ne prend pas** : dériver de la classe d'objectif de la fouille, ou deux acteurs au même endroit (interdit entre modules, ou fragile) ; les Smart Objects (ci-dessus) ; un mini-jeu de piratage (les serveurs FiveM en ajoutent souvent un, mais notre règle est une seule touche, E ou Maj + E, comme Mad City) ; l'interaction de Lyra et GAS (elles remplaceraient E et T05a) ; Mass (expérimental) ; un acteur par billet (les billets sont un nombre dans le sac, ASR).

## 11. Sources

Toutes lues le 06/11/2026. Les fichiers `config.lua` cités donnent des valeurs **par défaut**, que chaque serveur change. Aucun code n'est repris.

**Forcer** ([F])
- [F1] https://gta.fandom.com/wiki/Random_Events_in_GTA_V : « Keep cash: Between $500-$2000. » ; vol de boutique : « Keep cash: $2,000. »
- [F2] https://www.gamepressure.com/gtav/atm-robbery/zf561c : « 500 dollars if you keep the stolen cash ».
- [F3] https://gta.fandom.com/wiki/Automated_Teller_Machine : « pursuing a robber after he steals the wallet of a pedestrian ».
- [F4] https://gta.wiki/w/Cashing_Out : « The map will have 107 challenge-applicable ATMs. » ; « The longer it takes you to hack, the more likely the cops will be alerted ».
- [F5] https://www.gta5-mods.com/scripts/atm-robberies-bank-heists : « Take between $550 and $11000. » ; 406 824 téléchargements.
- [F6] https://github.com/nexoffline/nex-atm (`config.lua`) : `math.random(700,2500)` ; `HackDeviceInsertTIme = 15000`.
- [F7] https://github.com/pulsepk/pl-atmrob (`shared/config.lua`) : `LootAtmDuration = 20000` ; `MaxRopeLength = 25.0`.
- [F8] https://pulsescripts.gitbook.io/pulsescripts-documentation/free-scripts/atm-robbery/config-file : `Config.CooldownTimer = 600` (tout le serveur).
- [F9] https://github.com/possibleo/possible-atm-robbery : `ProgressDuration = 7500` ; `MinReward = 500` / `MaxReward = 2000` ; `ATMCooldown = 900`.
- [F10] https://github.com/MackyDevelopment/mk-atmRobbery-free : `ProgressBarInteger = 5000` ; `math.random(2000, 6000)`.
- [F11] https://github.com/OffSey/ATM-Robbery : `math.random(10000, 15000)`.
- [F12] https://github.com/marcinhuu/m-AtmRobbery : `HackingTime = 10` ; `CoolDown = 10` (minutes) ; 3 500 à 7 500.
- [F13] https://github.com/ChrisToFLuA/tofatmrobbery : `delaynotify = math.random(20000, 35000)` ; `trackingtime = 60000`.
- [F14] https://elena-scripts.gitbook.io/elenascripts/gameplay/atm-rob/configuration : `Config.RobTime = 15000` ; `ATMCooldown = 300` ; 500 à 2 500.
- [F15] https://forum.cfx.re/t/paid-ap5-atmhacking-atm-hack-custom-minigame-qbcore-esx-qbox/5365610 : `Config.HackTime = 5000` ; `ATMCooldown = 180` ; avis « Good work », « Nice job ».
- [F16] https://forum.cfx.re/t/paid-qbcore-unp-atmrobbery-nopixel-inspired/4849808 : « nopixel inspired » ; `HowManyPulls = 3` ; 2 000 à 8 500.
- [F17] https://rpscripts.net/np-atm-robbery/ : « random amount between 5,000 and 10,000 ».
- [F18] https://forum.cfx.re/t/qbcore-free-x19-atm-robbery-advanced-atm-robbery/5371065 : « drilling, hacking, or using explosives ».
- [F19] https://forum.cfx.re/t/free-esx-qbcore-qbox-realistic-atm-robbery-pull-atm-from-wall/5321844 : distributeur arraché du mur.
- [F20] https://github.com/qbcore-framework/qb-storerobbery : `minEarn = 100` / `maxEarn = 450` ; `MinimumStoreRobberyPolice = 2`.
- [F21] https://github.com/qbcore-framework/qb-bankrobbery : `math.random(2300, 3200)` par sac.
- [F22] https://sites.google.com/view/oasis-pd-sops/rules-of-engagement-robberies-heists-etc : « required to be online for ATM Robberies is: 2 Officers » ; « GLOBAL cooldown of 15 minutes ».
- [F24] https://wiki.cmgstudios.net/guides/heists-robberies/atm-robbery : « 15% chance of the money being covered in ink ».
- [F25] https://citwiki.com/index.php/ATM_Robbery : « Stay near the ATM for 60 seconds » ; « out of money for 10 minutes ».
- [F26] https://rules.b-zone.ro/en/wiki-info/other-systems/rob : « 90 seconds to pick up the money bag » ; « default 180 s ».
- [F27] https://mad-city.fandom.com/wiki/Heist_Objects : « holding "E" for five seconds » ; « award 600 » ; « five minutes to be able to be robbed again ».
- [F28] https://mad-city.fandom.com/wiki/Bank : « eight ATMs … for 600 » ; « reward up to 7,500 ».
- [F29] https://mad-city.fandom.com/wiki/Mini_Heists : aéroport, 13 200.
- [F32] https://payday.fandom.com/wiki/Four_Stores : « Looting a single ATM will provide enough cash to complete the level ».
- [F33] https://steamcommunity.com/app/218620/discussions/14/2995417278835413986 : « not let you farm more money from specific heists ».
- [F35] https://watchdogs.fandom.com/wiki/ATM : « ATMs reset after one in-game hour after being hacked. » ; « There is no draw limit ».
- [F36] https://gamerjournalist.com/how-to-hack-atm-in-thief-simulator-2/ : « You have 120s to guess the correct sequence with your 5 attempts. »
- [F37] https://www.assemblee-nationale.fr/dyn/14/questions/QANR5L14QE41995 : « généralisation des dispositifs de neutralisation des billets ».
- [F38] https://www.macommune.info/deux-equipes-de-casseurs-de-dab-interpelles-au-gaz-demantelees-en-48-heures-91158 : « 140 attaques de DAB … dont 112 en zone gendarmerie ».
- [F39] https://info.fr/demantelement-reseau-criminel-dab-explosif-pau/ : préjudice moyen « de 35 000 à 50 000 euros ».
- [F40] https://www.gendarmerie.interieur.gouv.fr/gendinfo/criminalite-organisee-et-enquetes/2026/la-gendarmerie-interpelle-trois-arracheurs-de-distributeurs-automatiques-de-billets : « vols préalables d'engins agricoles ou de chantier ».
- [F41] https://nocash.ro/?p=76371 (rapport EAST 2024) : explosifs « from 714 to 602 » ; arrachage « from 506 to 592 ».
- [F42] https://www.moneyvox.fr/banque/actualites/39322/hautes-pyrenees-un-distributeur-de-billets-attaque-a-explosif-a-tarbes : « maculés d'encre indélébile ».
- [F43] https://www.plus.transformation.gouv.fr/police-nationale : « 9 minute(s) en moyenne … après un appel sur le 17 ».

**Carte volée et civils** ([C])
- [C1] https://watchdogs.fandom.com/wiki/ATM : « There is no draw limit, unlike real ATMs ».
- [C2] https://watchdogs.fandom.com/wiki/Bank_account_theft : « if Aiden dies, the player will lose the money hacked ».
- [C3] https://www.gameskinny.com/tips/watch-dogs-guide-how-to-make-money/ : « sometimes you get well into the thousands ».
- [C4] https://gamingbolt.com/watch_dogs-new-details-hacking-multiple-bank-accounts-and-enemy-headsets-new-screens-revealed/amp : « The money will continue accumulating until you decide to withdraw it ».
- [C5] https://watchdogs.fandom.com/wiki/Civilians : « ordinary civilians will most likely call the police ».
- [C6] https://www.gameindustry.com/gamer-blogs/video-game-tuesday-watch_dogs-went-wrong/ : « I have at least a couple billion in my wallet ».
- [C7] https://primagames.com/tips/watch-dogs-2-how-make-money-fast : « you will always get at least $400 from hacking pedestrians ».
- [C8] https://www.dexerto.com/gaming/5-ways-to-make-money-fast-in-watch-dogs-legion-1441668/ : « an average of 30 ETO for each ATM ».
- [C9] https://gamertweak.com/how-get-eto-watch-dogs-legion : « about a 100 ETO per ATM machine ».
- [C10] https://gamerant.com/watch-dogs-legion-mistakes-players-make/ : « players only need ETO for cosmetics ».
- [C11] https://gta.fandom.com/wiki/Random_Events_in_GTA_V : « Keep cash: Between $500-$2000. »
- [C12] https://www.gtabase.com/grand-theft-auto-v/side-missions/random-events : « 10% of the wallet's cash ($50-$200) ».
- [C13] https://www.wikihow.com/Rob-People-at-ATMs-in-GTA-V : « anywhere from $30-$120 dollars, as opposed to the usual $10-$20 ».
- [C14] https://www.gtaboom.com/gta-5-random-events-guide/2/ : « robberies to occur at the same location again several days later ».
- [C15] https://gta.fandom.com/wiki/Mugger : « up to $10,000 stolen if they have not deposited ».
- [C16] https://gta.fandom.com/wiki/Automated_Teller_Machine : « Pedestrians who walk by will stop and can be seen withdrawing money. »
- [C17] https://github.com/qbcore-fivem/qb-banking : « dailyLimit = 5000, ».
- [C18] https://github.com/Wayy2Flyyy/w2f-stolencard : « use it once at an ATM for $3–$8,500 ».
- [C19] https://github.com/poseidondevelopments/PDEV-Credit-Card-Skimming : « credit_card = 172800, -- 48 hours ».
- [C20] https://github.com/Randolio/randol_pickpocket : alerte police 10 % (« low alert chance by default »).
- [C21] https://github.com/NaorNC/nc-pickpocket : carte bancaire 40 % ; « Config.DiscoveryChance = 45 ».
- [C23] https://fatduckgaming.com/server-docs/rules/fivem-rules : « player bank accounts is prohibited, even while at gunpoint ».
- [C24] https://sites.google.com/view/crp-website/civilian-operations : « You must wait a minimum of 30 minutes before engaging this player again. »
- [C25] https://gamerjournalist.com/how-to-hack-atm-in-thief-simulator-2/ : « 120s … 5 attempts ».
- [C27] https://hablamosdegamers.com/en/guides/how-to-get-money-in-da-hood : « about 300 to 400 dollars ».
- [C29] https://watchdogs.fandom.com/wiki/Bottom_Dollar : « seven locations where you can compromise a Blume ATM ».
- [C30] https://gamesradar.com/watch-dogs-31-cool-destructive-and-silly-things-i-did-first-4-hours/2 : « Accidentally robbed a charity worker ».
- [C31] https://watchdogs.fandom.com/wiki/Profiler : « roughly two seconds for the hack to take effect ».
- [C32] https://pastebin.com/8pQAXyir : nom de scénario de PNJ « PROP_HUMAN_ATM ».
- [C33] https://www.ign.com/wikis/gta-5/ATM_Robberies : « ATM robberies occur throughout Los Santos at random times. »
- [C34] https://www.grandtheftwiki.com/Automated_Teller_Machine : « withdraw and deposit fixed amounts ».
- [C35] https://www.lesclesdelabanque.com/particulier/retrait-especes-compte-bancaire/ : « un montant maximum par jour ».
- [C36] https://www.moneyvox.fr/banque/actualites/109213/je-suis-a-la-banque-postale-combien-argent-puis-je-retirer-par-semaine : « 1 000 euros sur 7 jours glissants avec une Visa Classic ».
- [C37] https://www.credit-agricole.fr/particulier/conseils/magazine/tout-un-mag/ce-qu-il-faut-savoir-sur-le-plafond-de-sa-carte-bancaire.html : « un plafond de 300 € par semaine ».
- [C38] https://www.moneyvox.fr/carte-bancaire/actualites/103866/code-de-carte-bancaire-oublie-voici-ce-quil-faut-faire : « vous n'avez droit qu'à trois essais ».
- [C39] https://www.banque-france.fr/system/files/2025-07/BDF259-5_Parlons-cash_web2.pdf : « 1078 millions » de retraits aux distributeurs (2024).
- [C40] https://www.moneyvox.fr/carte-bancaire/actualites/104519/le-montant-moyen-un-retrait-au-dab-atteint-126-euros : « 126 euros en 2024 ».
- [C42] https://www.banque-france.fr/system/files/2025-09/OSMP-2024_Annexe-5_Dossier-statistique.pdf : tableau T7, « Retraits 79 034 73,2 ».
- [C43] https://www.capitalfm.com/southcoast/radio/news/local/southampton-among-worst-credit-card-fraud/ : « average of eight hours to report a lost or stolen card ».
- [C44] http://www.datagenetics.com/blog/september32012/index.html : « nearly 11% of the 3.4 million passwords are 1234 ». Mots de passe à 4 chiffres, pas de vrais codes de carte : remplacé par [C58] le 06/11 au soir.

**Places, recharge, voir et entendre** ([P])
- [P1] https://gta.wiki/w/Cashing_Out : 107 distributeurs (classement des lieux porteurs fait par nous).
- [P2] https://gta.fandom.com/wiki/Automated_Teller_Machine : « outside Fleeca, Maze Bank or Lombank branches » ; galerie « ATM stand » et « ATM wall mount » (deux formes).
- [P3] https://insider-gaming.com/a-list-of-every-gta-map-and-its-size/ : « Size: 75.84 square kilometers ».
- [P4] https://gta.wiki/w/Shop_Robbery : « within 100 meters of the chosen store may hear the shop alarm ringing » ; « 20-minute cooldown ».
- [P5] https://watchdogs.fandom.com/wiki/ATM : « the ATM shows a blue error screen ».
- [P6] https://hablamosdegamers.com/en/guides/how-to-get-money-in-da-hood : « 16 ATMs » ; « 2 minutes and 50 seconds ».
- [P8] https://www.gta5-mods.com/scripts/atm-robberies-romanops : billets au sol, « within 25 meters ».
- [P10] https://github.com/pulsepk/pl-atmrob : piles de billets au sol ; une seule horloge pour tout le serveur.
- [P11] https://github.com/DaHolsteinator/atm_robbery : `Config.Cooldown = 90` ; `chance = 65`.
- [P12] https://github.com/Takennncs/qbcore-atmrob : `Config.ATMCooldown = 10 * 60 * 1000`.
- [P13] https://github.com/zenoxscripts-tech/ZX_AtmRobbery : `cooldownTime = 300000 -- 5 min` (par joueur).
- [P14] https://github.com/KamCioGIT/hx_atmRobbery : `Config.CooldownTime = 60` ; 100 à 10 000.
- [P15] https://github.com/XyraL/XS-Robberies : alarme `interval = 1200`, `range = 60.0`.
- [P16] https://forum.cfx.re/t/atm-robbery-esx-qbcore-brutal-scripts/4939773 : « Drilling Particle Effect and sound » ; avis « working perfectly for me for two years ».
- [P17] https://forum.cfx.re/t/5crime-atm-robbery-4-approaches-qb-esx-custom/5240331 : « A pile of cash will fall out of the atm ».
- [P18] https://forum.cfx.re/t/mad-day-atm-robbery-14-approach/5360101 : crochetage « without triggering alarms » ; bombe « very noisy and risky ».
- [P19] https://forum.cfx.re/t/paid-qbcore-unp-atmrobbery-nopixel-inspired/4849808 : `Config.AttachRopeToCar = 10000` ; `Config.AttachRopeToATM = 12500`.
- [P21] https://www.banque-france.fr/system/files/2025-07/2025_Rapport_Accessibilite_2024.pdf : « 42 578 DAB » ; sites « 29 442 en 2024 » ; « moins de 2,5% du parc ».
- [P22] https://www.banque-france.fr/system/files/2026-07/2025_Rapport_Accessibilit%C3%A9.pdf : « 40 804 DAB » ; « 7,4 pour 10 000 habitants ».
- [P23] OpenStreetMap (© contributeurs OSM, ODbL), requête Overpass du 06/11/2026 (https://overpass-api.de/api/interpreter), carrés d'environ 2,2 km sur Paris, Nice, Toulon et Sète ; comptes et distances calculés par nous.
- [P24] https://github.com/NewWayRP/new_banking (`client/client.lua`) : 90 positions de distributeurs ; calculs par nous.
- [P25] https://www.fiducial.fr/BanquePro/Glossaire/Distributeur-de-billets : « entre 80 000 et 300 000 euros ».
- [P26] https://www.dieboldnixdorf.com/en-us/banking/insights/blog/get-your-cassettes-in-a-row-part-two : « refilled every 9.3 days ».
- [P28] https://www.fismes.fr/wp-content/uploads/sites/64/koba-documents/ARRETE-DIV-18-15-REGLEMENTNT-INSTALLATION-ET-UTILISATION-SYSTEMES-ALARME-SONORE-AUDIBLES-VOIE-PUBLIQUE.pdf : « ne doit pas dépasser 105 dB(A) pour 3 minutes » (texte local).
- [P29] https://www.powerpyx.com/?p=35109 : « one day also lasted 48 minutes » (GTA V).

**Sons libres** (freesound.org, CC0, licence et durée lues page par page, non écoutés)
- [P32] https://freesound.org/people/kyles/sounds/637157/ (bip, 0,2 s) ; [P33] https://freesound.org/people/Ultra-Edward/sounds/840450/ (clavier, 2,4 s) ; [P34] https://freesound.org/people/phatkatz4/sounds/202074/ (clavier, 8,2 s) ; [P35] https://freesound.org/people/Jacco18/sounds/419023/ (refus, 0,3 s) ; [P36] https://freesound.org/people/namikiri/sounds/442985/ (lecteur de carte, 14,5 s) ; [P37] https://freesound.org/people/BeeProductive/sounds/376935/ (distributeur complet, 29,7 s) ; [P38] https://freesound.org/people/ondrosik/sounds/207765/ (distributeur en panne, 29,7 s) ; [P39] https://freesound.org/people/red_snow32/sounds/685708/ (billets, 76,1 s) ; [P40] https://freesound.org/people/csigusz_foxoup/sounds/711428/ (distributeur, 42,3 s) ; [P41] https://freesound.org/people/wolfdoctor/sounds/516436/ (distributeur, 65,6 s) ; [P42] https://freesound.org/people/Ampaquini/sounds/536858/ (ambiance, 35,9 s) ; [P43] https://freesound.org/people/madvedj/sounds/178097/ (billets comptés, 3,2 s) ; [P44] https://freesound.org/people/21100354/sounds/595041/ (billets comptés, 3,5 s) ; [P45] https://freesound.org/people/aidansamuel/sounds/540135/ (billets comptés, 4,9 s) ; [P46] https://freesound.org/people/sounds-mp3/sounds/538771/ (billets à la main, 17,6 s) ; [P47] https://freesound.org/people/TheSupremeMuffinPooter/sounds/525270/ (sonnette, 0,9 s) ; [P48] https://freesound.org/people/TRP/sounds/575236/ (sonnettes, 51,1 s) ; [P49] https://freesound.org/people/TRP/sounds/572529/ (sonnette en ville, 49,9 s) ; [P50] https://freesound.org/people/vyclops/sounds/717414/ (sirène, 43,5 s) ; [P51] https://freesound.org/people/melokacool/sounds/613652/ (sirène, 22,4 s) ; [P52] https://freesound.org/people/shelbyshark/sounds/501176/ (perceuse sur métal, 41,7 s) ; [P53] https://freesound.org/people/The-Sacha-Rush/sounds/455339/ (perceuse sur métal, 36,8 s) ; [P54] https://freesound.org/people/kev_durr/sounds/396470/ (étincelles, 11,8 s) ; [P55] https://freesound.org/people/julianmateo_/sounds/522690/ (étincelles, 61,3 s).

- [C45] https://elixerdevelopment.gitbook.io/elixerdevelopment-docs/docs/scripts/andrews-robnpc : visée 15 m ; `Config.SearchTime = 4000` ; `{ item = "Credit Card", chance = 30 }` ; « Local police are automatically alerted during the robbery. »
- [C46] https://sg-scripts-docs.vercel.app/docs/sg-robnpc : 3 m ; `Config.CooldownTime = 60` ; « NPCs flee after being robbed. »
- [C47] https://forum.cfx.re/t/paid-jp-streetrobbery-hold-up-system-for-redm-vorp/5398921 (21/04/2026) : « comply, fight back, or nothing worth taking » ; `Config.RobsBeforeAlert` 5.
- [C48] https://forum.cfx.re/t/qb-esx-rob-npc-script-paid-6-99/4802507 : « we'll trigger the phone animation after he runs away ».
- [C49] https://forum.cfx.re/t/paid-srz-npc-witness-advanced-npc-witness-ai-dispatch-system/5400861 (05/2026) : « Critical crimes (murder, explosion, dead body) » : appel immédiat ; « Kill them to cancel it permanently ».
- [C50] https://gameinformer.com/b/features/archive/2013/08/13/payday-2-strategy-guide.aspx : « intensified police response and the attendant cleaner cost ».
- [C52] https://www.rdr2.org/wiki/wanted-system/ et https://gtabase.com/red-dead-redemption-2/guides/red-dead-redemption-2-guide-to-crime-wanted-level-robberies-and-more : « Looting someone even a dead body can get you a bounty » ; « Any bodies found will be reported ».
- [C53] https://www.uhs-hints.com/uhsweb/hints/deus-ex3/8918 : « Loot his body to find a pocket secretary ».
- [C54] https://redlight-rp.gitbook.io/redlightrp/city-rules/robbery-rp : « Force victims to withdraw money from an ATM » (interdit) ; https://cornerstonedev.gitbook.io/phrp/getting-started/quickstart/crime-rules/robbing-players : « Demanding access to their bank accounts » (interdit).
- [C55] https://popcenter.asu.edu/content/robbery-automated-teller-machines-0 : « forces the victim to reveal the PIN » ; « between one per 1 million and one per 3.5 million transactions ».
- [C56] https://www.lbc.co.uk/business/7a4ede9fa190480e845af58f59722e39/ (23/12/2020, Opinium pour Enryo, plus de 2 000 personnes) : « One in 20 (5%) people surveyed keeps their Pin in their wallet ».
- [C57] https://cityam.com/?p=740225 (06/03/2011, ACI Worldwide) : « nearly one in ten (nine per cent) » ; « 12 per cent globally ».
- [C58] https://www.jbonneau.com/doc/BPA12-FC-banking_pin_security.pdf (Bonneau, Preibusch, Anderson, Financial Cryptography 2012), tableau 3, colonne 3 essais : « baseline … 1.44% » ; « known birth date … 5.52% » ; « virtually all payment card users (99%) carry documentation of their birth date » ; « once every 11-18 stolen wallets » (avec 6 essais). Lu dans le PDF le 06/11.
- [C59] https://gulfnews.com/world/asia/india/india-robbers-uproot-atm-machine-loot-rs2m-in-patna-1.83133411 : à Patna, des voleurs masqués passent de la peinture noire sur la caméra, puis arrachent le distributeur avec leur voiture.
- [C60] https://www.cbsnews.com/pittsburgh/news/robbers-fail-to-break-into-westmoreland-co-atm/ : caméra du distributeur couverte d'un enduit noir, puis tentative de forçage avec des leviers.
- [C61] https://www.thestar.com.my/news/nation/2013/06/23/atm-robbery-foiled-when-rope-snaps : caméra peinte, puis tentative d'arrachage au 4x4 ; la corde casse.

**Avis des joueurs** ([A], recherche du 06/11 ; Steam et GTAForums vérifiés mot à mot ; GTAForums lu par les copies d'archive web.archive.org)
- [A1] https://mad-city.fandom.com/f/p/4400000000000074462 (Nylex5331, 28/05/2022) : « I grind minihiests, specifically a fixed route. »
- [A2] https://mad-city.fandom.com/f/p/4400000000000024460 (AgentPeregrin, 15/12/2020) : « Rob Bank (dont forget ATMs) ».
- [A3] https://mad-city.fandom.com/f/p/4400000000000052563 (LizardKing1200, 24/01/2021) : « hit bank(atms also),Club and casino then turn in the cash ».
- [A5] https://steamcommunity.com/app/218620/discussions/8/619568793978692483/ (Renegade, 19/10/2014) : « if you ECM an ATM you get around 5x the amount you need ».
- [A6] https://steamcommunity.com/app/218620/discussions/10/622954023420882949 (Adze, 08/01/2015) : « Atms were removed in death wish because they would be an instant completion. »
- [A7] https://steamcommunity.com/app/218620/discussions/8/616188677626271527 (YipYapYoup (QC), 20/09/2014) : « unlike doing Mallcrasher four or five times in a row with a specific build. »
- [A8] https://forum.cfx.re/t/fivem-is-getting-boring-because-of-rubbish-scripts/5293956 (Ahmed200, 29/12/2024) : « 99% of scripts are repetitive, press E and wait for an animation. »
- [A9] même fil (Ianarosh, gérant de serveur, 29/12/2024) : « The biggest complain we have received is that it's too hard ».
- [A10] https://steamcommunity.com/app/243470/discussions/0/540744935264862327 (duEprocEss, 21/06/2014) : « I realized that money was worthless within my first hour of playing the game. »
- [A11] https://steamcommunity.com/app/243470/discussions/0/540743128740284718/ (DFogz, 29/05/2014) : « what's the point of stealing thousands upon thousands of dollars... »
- [A12] même fil (breezingthrough, 29/05/2014) : « making it harder to hack is not going to solve anything ».
- [A13] même fil (mr.hanky, 29/05/2014) : « This game needs more incentive for the player to steal money. »
- [A14] https://steamcommunity.com/app/447040/discussions/0/133257324793042469 (Stabbity, 17/02/2017) : « Drone race = 15,000$ in 55 seconds. »
- [A15] https://gtaforums.com/topic/899699-atm-robbing-sprees/ (Dr.Rosenthal, 08 au 14/11/2017) : « I'm four years late but I found it kinda cool. » ; « it's about opportunity and coincidence. » ; « I then struggled to find other subjects. »
- [A16] https://gtaforums.com/topic/692052-you-now-get-high-from-npcs-using-atms/ (ChillerVapes et Nomad0202, 10/03/2014) : « I got $233 from him rather than $5-$35 like usual. » ; « Smacked him with a baseball bat. $187 & no stars. »
- [A17] https://gtaforums.com/topic/596904-robbing-an-atm/ (vivalavendredi, 19/09/2013) : « I just wanna rob them silently ».
- [A18] https://steamcommunity.com/app/271590/discussions/0/1473095965288904763/ (friendzone, 31/08/2017) : « the coold own period is really short. » ; « you can rob it infinite times ».
- [A19] https://forum.cfx.re/t/paid-esx-qb-shop-robbery/4804619 (RhapidFyre, gérant de serveur, 11/04/2022) : « two players go around and rob every 24/7 in the course of an hour. »
- [A20] https://forum.cfx.re/t/24-7-robbery-free-esx-qbcore/5124111?page=3 (IamLation, auteur du script, 10/09/2024) : « changed it from global cooldowns on the stores themselves to individual player cooldowns. »
- [A21] https://mad-city.fandom.com/f/p/4400000000000074462 (MistaMurica, 19/06/2022) : « add a cooldown for joining multiple servers in a span of 5 mins. »
- [A22] https://forum.cfx.re/t/qb-esx-rob-npc-script-paid-6-99/4802507 (Algoma, 15/01/2022) : « when police got alerted… the thief is far away ».
- [A23] https://forum.cfx.re/t/release-esx-rob-npcs/166498 (TerbSEC, 08/10/2018 ; BrutalSoldier-HUN, 30/10/2018) : « it looks dum when the NPC hold hear hands up » ; « rob again after maybe 300 seconds ».
- [A24] https://cornerstonedev.gitbook.io/phrp/getting-started/quickstart/crime-rules/robbing-players (règlement de serveur) : « You kill them specifically because you want to rob their body » (interdit).

## Vérification

- **Recherche** : 4 agents de recherche le 06/11 (forcer ; carte volée et civils ; places, recharge, voir et entendre ; avis des joueurs), 118 pages et une cinquantaine d'avis de joueurs lus ce jour-là, plus 24 pages de sons. Leurs fichiers de travail détaillés sont hors du dépôt (dossier de travail de la session distributeurs).
- **Non trouvé** : Reddit et GameFAQs (fermés à nos outils) ; avis sur « Cashing Out », sur l'événement « ATM Robbery », plainte « délai trop long » ; gain par distributeur dans GTA Online ; délai d'opposition en France ; part des codes vus par-dessus l'épaule en France ; signe visuel d'un distributeur vide dans un grand jeu ; nombre de distributeurs dans Watch Dogs, Saints Row et Mad City (ville entière) ; fréquence des convoyeurs en France.
- **Calculs faits par nous** (écrits comme tels) : rapports de gain (section 2), 69 retraits par jour et 104 s (section 4), densités et 1,41 km² (section 5), répartition des 20 distributeurs (section 8).
- **En-têtes Unreal** : chaque ligne citée en section 10 relue le 06/11 sur le PC.
