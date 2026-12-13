# 02 — Combat et arrestation

> Session Production, agent du lot 02, 15/11/2026 vers 18 h 30. Lu : `IDEES-CREATEUR-1511-pour-le-QG.md` (en entier), `_SOCLE-COMMUN.md` (en entier), `00_VISION.md`, `GAME_DESIGN.md` (GD) §1, §3, §6, §8, §9, §12, §18, fiches TJ1 (haut et journal du 15/11), T05a, T05b, T05c, T08a (partie S5), JEU-arrestation, BILAN-1411 §2, CONSIGNE, PROCEDURE §3 et §6, ARCHITECTURE §5, les 10 CSV du lot, le code trouvé par `graphify query`.
> **Corrigée le 15/11 au soir** : constats des deux relecteurs appliqués, fiche alignée sur la section L du socle (« L3 » = ligne L3 de `_SOCLE-COMMUN.md`). **Puis alignée sur la section M** (règle du créateur du 15/11, 19 h 49, `IDEES-1511` §8 et §9), qui **prime sur L et sur tout le reste** : L16, L18 et L19 sont remplacées par M1 et M3.
> **Remise à l'état réel le 15/11 (nuit)** : (d), (e), (j) et (k) d'après le journal de TJ1 du 15/11 (blocs de 18 h 30 à 23 h) et le code lu (`Player/HotPointJoueurPack.h/.cpp`, `Data/Armes.csv`, `Data/Tir.csv`). « Fait » = essai vert ou mesure citée par TJ1.
> **Alignée le 15/11 après 23 h 20 sur la section P** du socle (aucune voix, annonces en flash info, musique faite par le chef) : sons de (h) seulement.
> **Alignée le 16/11 sur la section Q** du socle (réponses du créateur) : M2 tranché (Q1 : à la mort, ce que portait le voleur tombe au sol avec son sac 4 min ; variante « disparaît » retirée) ; bouclage pour les voleurs seulement confirmé (Q2).

**Mots** : **PV** = points de vie ; **rembobinage** = le serveur remet les cibles où elles étaient à l'instant du tir (0,5 s au plus) ; **dispersion** = l'écart tiré au hasard autour du viseur ; **porte « - Server »** = un appel du pack par lequel un joueur demande au serveur de changer une valeur ; **trait** = la ligne de la balle ; **tenu** = un joueur à terre sur qui quelqu'un fait un geste (relève ou menottes).

Tout ce qui suit est une **proposition** pour le QG, sauf ce qui est marqué « créateur ».

## (a) Ce que le créateur a demandé

| Sujet | Ses mots | Source |
| --- | --- | --- |
| Pistolet | « la note du pistolet 19.5/20 » | IDEES-1511 §1 |
| Fusil (14/20) | « le viseur doit seulement avoir un point rouge dans le viseur, pas dans l'écran ; elle n'est pas stable » | IDEES-1511 §1 et §2 |
| Tir et saut | « le joueur doit pouvoir tirer et recharger lors d'un saut normal, mais lors du double saut il ne peut pas tirer au moment même où le double saut se fait, mais il peut tirer dès que le double saut est fini, même s'il est en l'air » | IDEES-1511 §2.3 |
| Visée (15/20, 4e essai) | « lorsque je vise, l'arme n'est pas droit. Compare des vraies photos, des vrais FPS […] Comment est-ce que le recul doit être ? » | TJ1, reprise du 15/11 point b |
| À terre | « chaque personne possède 100 points de vie ; une fois à terre, le point de vie met 2 minutes 30 à tomber à 0. Une fois à 0, le joueur meurt. Mais pendant ces 2 minutes 30, le policier peut le menotter. Une fois menotté, il est considéré comme arrêté. Le menottage prend 8 secondes. » | IDEES-1511 §3.8 |
| Malus | « si la police tue un voleur, il y aura un malus de 5 %. Il faut qu'il l'arrête » | IDEES-1511 §3.7 |
| Vies | « les voleurs possèdent 4 vies, pareil pour les policiers » | IDEES-1511 §3.1 |
| Arrestation = vie | « une arrestation compte une vie, oui, sauf si le joueur a été délivré par un autre avant le temps qui lui a été donné » | IDEES-1511 §7 (16 h 41) |
| Réapparition | « si un policier est mort il utilise sa vie et apparaît au poste de police, et si un voleur est mort […] il apparaît dans un point aléatoire de la carte » | IDEES-1511 §3.2 |
| Éliminé | « soit il retourne au menu, soit il regarde son équipe […] un policier ne peut pas voir l'équipe des voleurs » | IDEES-1511 §3.5 |
| Méthode | « Pour chaque décision, se mettre en réflexion pour les prochaines méthodes » | IDEES-1511 §6.5 |
| Perte (19 h 49) | « l'arme équipée sur lui disparaît s'il meurt ou s'il est arrêté par la police, sauf s'il est libéré […] ne perd pas seulement son arme, mais aussi tout ce qu'il possède sur lui […] ainsi que son argent » ; il se rééquipe « via un raccourci rapide, mais ne peut pas acheter d'armes » | IDEES-1511 §9, socle M |
| 14/11 | « Recharger : la touche de rechargement marche toujours » ; vie et bouclier au dessin officiel | GD §18 |

## (b) Les règles proposées

### B1. Le corps : santé, armure, dégâts

| Règle | Chiffre | Raison | Référence |
| --- | --- | --- | --- |
| Santé | **100 PV** pour tous (socle B) | une seule échelle, lisible | *Apex*, *Warzone* |
| Armure | barre à part, absorbe **avant** la santé, ne revient pas seule, **perdue à la mise à terre** (GD §6) ; police +100, gilets civils +30/+50/+70, gilet de police récupéré +50 | l'armure achète du temps, pas l'immortalité | *Warzone* (plaques), *The Division 2* |
| Dégâts | ceux de `Armes.csv`, avec la baisse selon la distance ; **le serveur seul** les applique | 10 points par balle de fusil, pas les 53 du pack | GD §12 |
| Tête | **×1,25** (fusil de précision ×1,5 ; fusil à pompe ×1) | récompense la visée précise (pistolet 19,5/20) sans tuer la poursuite | *Valorant* (fort), *Apex* (faible) : on prend le faible |
| Amis | aucun dégât entre membres d'un même groupe ; aucun entre policiers ; un voleur blesse les voleurs des autres groupes (et devient recherché, GD §8) | pas de grief entre amis ; trahir reste possible | *Warzone*, *Hunt: Showdown* |
| Police contre non-recherché | ses balles ne le blessent pas (GD §8) | la police n'agit que sur un signalement | GD §8 |
| Chute | dégâts au-delà de 6 m (`Joueur.csv`) ; **mortelle au-delà de 15 m** | toit d'immeuble bas = risque, pas suicide gratuit | *GTA V* |
| Morts du décor (eau profonde, explosion de voiture, chute mortelle) | tuent **un joueur debout** directement ; **ni prime ni malus** (L8) ; **sauf** un voleur **recherché** alors qu'une force capable de menotter est à moins de 15 m ou l'a vu dans les 20 dernières secondes : **compté comme arrestation confirmée** (vie, tout ce qu'il porte saisi, prime, +500 $) (L8, M1) | la ville est dangereuse, mais sauter d'un toit ne lave pas la chaleur | *GTA Online* ; « le point chaud, c'est toi » |
| À terre et menotté | **intouchables à tout** (balles, coups, explosions) ; un joueur à terre ne peut pas ramper dans l'eau profonde ni dans le vide | aucun « achèvement » détourné par une explosion | *Apex* |

Temps pour mettre à terre (calcul d'après `Armes.csv`, toutes balles au but, sans tête) :

| Arme | 100 PV (voleur sans gilet) | 200 (policier + gilet) |
| --- | --- | --- |
| Pistolet (12, 3,33/s, M10) | 9 balles, 2,4 s | 17 balles, 4,8 s |
| Pistolet lourd (30, 1,25/s) | 4 balles, 2,4 s | 7 balles, 4,8 s |
| Mitraillette (7, 10/s, à moins de 15 m) | 15 balles, 1,4 s | 29 balles, 2,8 s |
| Fusil d'assaut (10, 9/s) | 10 balles, 1,0 s | 20 balles, 2,1 s |
| Fusil à pompe (8 plombs de 7, bout portant) | 2 tirs, 0,9 s | 4 tirs, 2,7 s |
| Fusil de précision (55, 0,7/s) | 2 balles, 1,4 s | 4 balles, 4,3 s |

Ici le 1er tir part à 0 s (balles − 1 intervalles). M10 écrit « environ 2,7 s » pour le pistolet : c'est 9 balles ÷ 3,33, l'autre façon de compter ; les deux disent la même cadence.

### B2. Le tir (état réel du 15/11 et ce qu'on garde)

| Règle | Proposition | Raison et référence |
| --- | --- | --- |
| Base | le tir du pack `RPG_Engine` (ARCHITECTURE §5), **annoncé** par le joueur, **décidé** par notre serveur (`UHotPointTirPack`) | « une base par système » ; *CS2*, *Valorant* |
| Pistolet | **on n'y touche plus** (19,5/20) | ordre du créateur rapporté par TJ1 |
| Fusil | un seul point rouge sur la vitre du viseur, rien sur l'écran ; au repos le point ne bouge pas (≤ 1 px), en marche ≤ 3 px (socle I) | vrais points rouges ; *Warzone* |
| Visée | clic droit : l'œil va **dans** le viseur, en 3e comme en 1re personne ; l'arme vient à l'œil, recul en deux couches (vue et arme), 60 % en visée | demande du 15/11 ; *Warzone*, *ARC Raiders* |
| Vue | 3e personne par défaut, 1re au choix, touche **C** (réglable) ; le serveur décide du tir quelle que soit la vue | GD §3 ; *GTA V* |
| Saut | saut simple : tir et recharge permis ; double saut : tir et visée bloqués **0,30 s** (l'impulsion), permis ensuite en l'air ; une arme automatique tenue repart seule (socle I) | créateur ; *Apex*, *Warzone* |
| Recharger | R marche toujours ; recharge automatique à chargeur vide ; changer d'arme l'annule (GD §6, §18) | GD |
| Voiture | pas de tir ni de changement d'arme au volant ni passager (GD §6) | créateur, 07/11 |
| Cadence | **la table `Armes.csv` fait foi** (fusil 9/s, **pistolet 3,33/s** = 200 coups/min) ; pour le pistolet noté 19,5/20, la table suit l'arme, pas l'inverse (M10) ; le serveur tolère table + 5 % | une seule source chiffrée, lue par le serveur ; IDEES §8 |
| Bornes du réseau | **seule source : `Data/Tir.csv`** (L9 ; le lot 08 y renvoie) : rembobinage borné à 0,5 s ; position de tir remplacée au-delà de `oeil_tolerance_cm` = **300** jusqu'à la mesure, puis distance caméra-tête mesurée + 100 cm ; cadence vérifiée sur l'instant du tir ; **dispersion tirée par le serveur** ; munitions comptées par le serveur | « aucun tir honnête refusé » (0 refus à 50 ms et 1 % de pertes) ; *Valorant*, Lyra |

### B3. L'arbre des états d'un joueur touché (sans trou)

```
DEBOUT ──(PV à 0)──► À TERRE (compteur 2:30 qui ne s'arrête jamais, rampe lentement)
  │                    ├─ allié E 5 s (dose : 2 s) ─────────► DEBOUT à 50 PV, armure 0
  │                    ├─ policier E 8 s (voleur recherché) ─► MENOTTÉ (délai 90 s)
  │                    ├─ X maintenue 3 s (Abandonner) ──────► MORT
  │                    ├─ compteur à 0 (sauf geste commencé) ► MORT
  │                    └─ militaires (44:00, voleur) ────────► HORS PARTIE
  ├──(plaqué, recherché à pied)──► PLAQUÉ (10 s au sol)
  │                    ├─ policier E 8 s ─────────────────────► MENOTTÉ
  │                    └─ 10 s passées ───────────────────────► DEBOUT (non plaquable 5 s)
  ├──(en voiture, coincé 5 s)──► voiture saisie ─► DEBOUT à pied, plaquable 2 s après (lot 08)
  └──(eau, chute > 15 m, explosion)──► MORT, ou ARRESTATION CONFIRMÉE si recherché et force proche (L8)
MENOTTÉ ├─ voleur E 5 s à 2 m ──► DÉLIVRÉ = DEBOUT à 50 PV, recherché, non plaquable 10 s
        ├─ 90 s passées, ou « Se rendre » (X 3 s, après 30 s) ─► ARRESTATION CONFIRMÉE
        └─ militaires (44:00) ──► HORS PARTIE
MORT ou ARRESTATION CONFIRMÉE ─► voleur : tout ce qu'il porte perdu sauf la poche sûre (M1)
  ─► une vie en moins (lot 01) ─► s'il en reste : RETOUR (écran de la réserve, 20 s au plus, M4) ─► DEBOUT
                                                         └─► sinon : ÉLIMINÉ (lot 01)
Déconnexion PLAQUÉ, À TERRE ou MENOTTÉ ─► ARRESTATION CONFIRMÉE (voleur) / MORT (policier) (L10)
```

| De | Événement | Vers | Détail tranché | Référence |
| --- | --- | --- | --- | --- |
| Debout | PV à 0 (balle, coup, PNJ, police IA) | À terre | chute sur le dos si touché de face, sur le ventre de dos (T08a) ; armure perdue ; sac **reste sur lui** | *PUBG*, *The Division 2* |
| À terre | le temps passe | — | rampe 0,30 / 0,45 / 0,25 m/s (ventre, dos, côté) ; ni tir, ni soin, ni objet ; voix de proximité (chat vocal : lot 08, L37) et position envoyée à son groupe | *Apex* |
| À terre | quelqu'un le tient (relève ou menottes) | Tenu | il ne rampe plus ; **le compteur ne s'arrête jamais** ; un menottage ou une relève commencé avant 0 va jusqu'au bout (L3) ; une seule action à la fois sur un corps : la première commencée ; l'autre camp l'arrête en touchant celui qui agit | *PUBG* |
| À terre | allié E 5 s, ou dose de relevage E 2 s | Debout | 50 PV, armure 0 ; geste de 2 s pour se relever ; interrompu si le sauveteur est touché | GD §6, *Apex* |
| À terre | policier E 8 s, voleur **recherché** | Menotté | 8 s à toutes les difficultés (L5) ; annulé si le policier est touché ou bouge de plus de 1 m ; un non-recherché à terre ne se menotte pas | créateur, GD §8 |
| À terre | **X** maintenue 3 s (L4) | Mort | voleur : permis après 20 s à terre, bloqué si une force capable de menotter est à moins de 15 m ; policier : dès 10 s | socle B ; *Warzone* |
| À terre | compteur à 0 (2 min 30) | Mort | sauf geste déjà commencé (L3) | créateur |
| Debout (recherché, à pied) | policier E à 1,5 m | Plaqué | 10 s au sol, aucun dégât, pas en voiture | socle B ; *Jailbreak* |
| Plaqué | 10 s sans menottes | Debout | non plaquable 5 s | GD §8 |
| En voiture (recherché) | < 5 km/h pendant 5 s, voiture de police à moins de 6 m | Debout à pied | voiture saisie, il sort du côté libre, plaquable 2 s après ; on ne menotte jamais dans une voiture (L7, lot 08 n° 14) | *GTA V* |
| Menotté | voleur (allié ou non) E 5 s à 2 m | Délivré | jamais un policier ; jamais après les militaires ; le délivreur touché = annulé ; le délivreur peut **choisir** de prendre le sac à la place (acte `SAC_CHAUD_REPRIS`, +5 de chaleur, L33, lot 03) | GD §9 ; *Payday 2* |
| Menotté | 90 s passées | Arrestation confirmée | tout ce qu'il porte saisi (M1, M2) | socle B |
| Menotté | « Se rendre » (**X** 3 s, L4), permis après 30 s menotté | Arrestation confirmée tout de suite | la police saisit tout ce qu'il porte (L3, M1) ; l'arrêté gagne du temps | *Hunt: Showdown* |
| Mort ou confirmée | vies restantes ≥ 1 | Retour | écran « Retour en jeu : choisis dans ta réserve », **20 s au plus** (réapparition dès qu'il valide, 10 s au moins) : écran lot 07, règle et réserve lot 05, réapparition lot 01 (M4, L24, L25) ; ce lot envoie seulement « vie perdue » | *Warzone* |
| Mort ou confirmée | vies à 0 | Éliminé | spectateur de son camp ou salon tout de suite ; ce qu'il portait est déjà perdu (M1 ; L18 sans objet) ; fait par le lot 01 | *Valorant* |
| Tout état (voleur) | 44:00, militaire à 3 m pendant 2 s | Hors partie | menotté sans délai ni délivrance ; butin compté pour la police sans les 500 $ (M3) ; tout ce qu'il porte perdu sauf la poche sûre (M1). Les militaires du bouclage n'arrêtent **jamais un policier** (L15) | socle A |
| Tout état | 45:00 | Fin | voleur non extrait : « pas sorti » (socle A) | GD §1 |

Policier : mêmes états **sauf** plaqué, menotté, délivré et arrestation ; **la règle de perte ne vaut pas pour lui** : il retrouve son armoire à chaque retour (M7). Un voleur près d'un policier à terre peut lui prendre son gilet (E 4 s, GD §6). **Police IA à terre** : ne rampe pas ; relevée par un collègue en 5 s, sinon évacuée à 30 s ; place reprise 60 s après l'évacuation (L13, lot 03).

**Attente la plus longue** (M8, remplace le chiffre de L3) : 2 min 30 à terre + 8 s de menottes + 90 s menotté + 20 s d'écran de retour = **4 min 28 s**, sous le critère de la vision (**4 min 30 s**). Avec « Se rendre » : 3 min 31 s.

### B4. Ce qu'on perd et ce qu'on garde, à chaque issue (M1, créateur)

« Ce qu'il porte » = armes équipées (emportées du salon ou trouvées), gilet et plaques, objets, soins, outils, sac et argent ramassé pendant la partie. **Seule la poche sûre revient toujours.** L'argent et la réserve **du salon** ne sont jamais touchés (M1). Plus de « 10 % crédités » ni d'« armes équipées gardées ».

| Issue | Vie | Butin porté | Ce qu'il porte (hors butin) | Chaleur | Police |
| --- | --- | --- | --- | --- | --- |
| Relevé par un allié | gardée | gardé | tout gardé (armure à 0) | inchangée | rien |
| Délivré à temps | gardée | ce qui reste sur lui | **tout gardé** (créateur : « sauf s'il est libéré ») ; armure à 0 | inchangée, reste recherché | rien |
| Arrestation confirmée | **−1** | **100 % saisi**, compte pour la police (M3) | **tout saisi**, armes aux scellés (M2) ; seule la poche sûre revient | **0** | +500 $ au compteur, prime (règle : lot 06, versement : lot 03, L2), points aux policiers qui l'ont plaqué, menotté ou gardé à moins de 20 m |
| Mort (compteur à 0) | **−1** | sac au sol **4 min** (M2, décidé par le créateur le 16/11) ; ramassé par un policier : **50 %** au compteur (M3) ; s'il expire : à personne | **perdu** : tombe avec le sac 4 min ; poche sûre gardée | 0 | **malus** au policier qui l'a mis à terre (L20), aucune prime |
| Abandon | −1 | comme la mort | comme la mort | 0 | ni prime ni malus |
| Mort par le décor | −1 | comme la mort | comme la mort | 0 | ni prime ni malus (L8) |
| Mort par le décor d'un recherché, force à < 15 m ou vu depuis < 20 s | −1 | **comme l'arrestation confirmée** (L8) | comme l'arrestation | 0 | comme l'arrestation (+500 $, prime) |
| Militaires (44:00) | hors partie | compté pour la police, sans les 500 $ (M3) | tout perdu sauf la poche sûre | — | dollars seulement |
| Déconnexion tenu | −1 et partie quittée | comme l'arrestation | comme l'arrestation | — | comme l'arrestation |
| Policier mort | −1 | — | **rien perdu** : il retrouve son armoire (gilet neuf +100, kit) (M7) ; le gilet de police pris sur lui par un voleur reste un objet volé du voleur | — | — |

Retour en jeu (M4, créateur : « raccourci rapide ») : après une vie perdue, l'écran « Retour en jeu : choisis dans ta réserve » (20 s au plus, sous le plafond de valeur de son niveau) ; ce qu'il prend sort de la réserve et est à nouveau en jeu. Le raccourci ne marche **que sur cet écran**. Le **kit de base** (couteau, pistolet, 36 munitions légères) est gratuit et toujours proposé (M6) ; **aucun achat en partie** (M5) ; limite de **deux armes portées, couteau compris** (GD §6). Écran : lot 07 ; règle, réserve et plafond : lot 05 ; lieu et délai : `Partie.csv`, lot 01 n° 4 (points : lot 08 n° 2).

### B5. Malus et prime (détail du socle C et de L20)

- **Déclenchement** (lot 02) : seulement si le voleur **meurt au bout du compteur** après une mise à terre par un **policier joueur** ; il touche **le policier qui l'a mis à terre** (socle C). **Annulé** si ce policier a lui-même été mis à terre ou éliminé pendant l'agonie du voleur (L20). Rien pour un abandon ni une mort par le décor (L8).
- **Barème** (lot 06, `Progression.csv`) : −5 % par mort, **plafond −50 %** ; à partir de la 3e mort dans une partie, le policier perd aussi son droit à l'insigne SWAT pour 24 h et de l'Intégrité (L20). Tirer sur un « à interpeller » : Intégrité seulement.
- **Sac** d'un voleur mort ramassé par un policier : **50 %** au compteur de la police (M2, 16/11) ; sac d'un arrêté : **100 %** saisi ; sac qui expire au sol : personne (M3, remplace L16).
- 0 XP pour tirer ou mettre à terre (socle G).

## (c) Les trois questions

| # | Règle | (1) Abus | (2) Vécu du perdant | (3) Identité |
| --- | --- | --- | --- | --- |
| C1 | À terre 2 min 30, pas d'achèvement | ramper pour fuir : 0,3 m/s, ni eau ni vide, il ne peut que se cacher derrière un mur ; la police « garde » un corps pour attirer les sauveteurs : voulu (appât) | il entend son groupe, voit sa position envoyée, rampe vers un abri ; il peut abandonner (sans policier à 15 m) | oui : chaque mise à terre ouvre la scène « relever ou menotter » |
| C2 | Relever 5 s à 50 PV | relever en boucle sous le feu : le sauveteur est immobile et interrompu s'il est touché, l'armure reste à 0 | le relevé repart affaibli mais joue | sert « s'échapper » : le groupe sauve le sien |
| C3 | Menottes 8 s, compteur jamais arrêté | commencer les menottes juste avant 0 : voulu, le geste va au bout (L3), mais 8 s immobile à découvert, une balle l'annule ; plus aucune pause qui allonge l'attente | le voleur voit la barre du policier se remplir et sait qu'un allié peut encore tirer | cœur de « arrêter » : 8 s, un vrai risque pour le policier (*Payday 2*, *Ready or Not*) |
| C4 | Délivrance 90 s, E 5 s | un voleur « inconnu » délivre pour prendre le sac : le risque est écrit (GD §9) et le sac repris est chaud (L33) ; la police campe le menotté : voulu (appât) | 90 s à genoux, vue à la 3e personne, appel de détresse | oui : « la délivrance est la grande scène du jeu » (vision) |
| C5 | « Se rendre » (X 3 s) après 30 s | se rendre pour priver la police : impossible, se rendre **confirme** l'arrestation (prime et 500 $ versés) | l'attente passe de 4 min 28 s à 3 min 31 s s'il le veut | garde le critère n° 10 de la vision |
| C6 | Abandonner (X 3 s) | fuir l'arrestation : bloqué si une force capable de menotter est à moins de 15 m, et seulement après 20 s ; coûte une vie et lâche le sac | le joueur seul n'attend pas 2 min 30 pour rien | protège l'arrestation |
| C7 | Malus 5 %, plafond −50 % | tuer « sans risque » après le 5e mort : le plafond passe à −50 % et la 3e mort coûte l'insigne 24 h (L20) ; commencer un menottage 1 s pour annuler le malus : cette exception est retirée (L20) ; un voleur s'arrange pour mourir : l'abandon ne donne pas de malus | la police n'est pas punie quand elle n'a pas pu agir (mise à terre pendant l'agonie) | oui : « la police gagne à arrêter, pas à tuer » |
| C8 | Sac du mort à 50 % pour la police (M2, décidé le 16/11) | tuer pour saisir le sac sans 8 s de menottes : vaut deux fois moins qu'une arrestation (100 % + 500 $ + prime) | son groupe peut reprendre le sac pendant 4 min | pousse vers l'arrestation |
| C9 | Mort par le décor d'un recherché = arrestation (L8) | sauter d'un toit pour laver sa chaleur : compté comme arrestation si une force est proche ou l'a vu depuis moins de 20 s | loin de toute force, une vraie chute reste une simple mort | « le point chaud, c'est toi » ne se lave pas |
| C10 | Mort ou arrêté : **tout ce qu'il porte est perdu**, sauf la poche sûre ; délivré : tout gardé (M1, créateur) | mourir exprès pour changer d'arme ou de place : coûte une vie et tout ce qu'on porte, il se punit seul ; « Se rendre » pour sauver son matériel : impossible, la police saisit tout ; un ami tue l'arrêté pour que son sac tombe au sol : impossible, menotté = intouchable (B1) | dur mais lisible : le bandeau dit ce qu'il a perdu, la poche sûre revient, le kit de base est gratuit (M6) ; chaque mort use la réserve et donne envie de regagner de l'argent | jeu d'extraction : « le butin n'est gardé qu'à l'extraction » ; la délivrance vaut encore plus (*Escape from Tarkov*, *ARC Raiders*, *Hunt*) |
| C10 bis | Ce que le mort portait tombe 4 min (M2, décidé par le créateur le 16/11) | camper le tas pour tuer qui vient le reprendre : voulu (appât), comme le sac ; un voleur ramasse les armes d'un rival : voulu, ramasser un mort redevient un choix | son groupe peut tout reprendre pendant 4 min : la perte n'est pas sèche | « tout peut être volé » (GD §2) ; *Tarkov*, *DayZ* |
| C10 ter | Écran de retour de 20 s, choix dans la réserve (M4) | le raccourci comme armurerie de poche : seulement sur cet écran ; rester 20 s pour gagner du temps : le compteur du serveur réapparaît à 20 s | il choisit au lieu d'attendre : l'attente redevient un geste | équipement choisi à l'avance (*Warzone*) ; l'attente maxi passe à 4 min 28 s (M8) |
| C11 | Pas de dégâts dans un groupe | bloquer une porte avec un ami : on traverse les amis (*Warzone*) | pas de mort par un ami maladroit | neutre |
| C12 | Double saut : tir bloqué 0,30 s | sauter pour esquiver puis tirer : voulu par le créateur ; le double saut coûte 3 d'endurance | — | sensation d'abord |
| C13 | Tête ×1,25 | viser la tête au coin : récompense de la visée ; au pistolet à 3,33 tirs/s (M10), tout à la tête = 7 balles, 1,8 s, contre 2,4 s au corps | la mort ne tombe pas « en un instant » | garde la poursuite vivante |

## (d) Ce qui existe déjà

Lu par moi : noms et lignes cités. « Vert d'après la fiche » : essais notés verts par la fiche, **non relancés ici** (non vérifié).

| Élément | Où (noms exacts) | État |
| --- | --- | --- |
| Joueur à pied actuel | pack `RPG_Engine`, lancé par `Tools\Jouer.bat` ; notre code `Source/HotPoint/Player/HotPointJoueurPack.h/.cpp` | en service ; noté 19/20 le 15/11 (note d'ensemble, lecture du chef) |
| Tir et dégâts décidés par notre serveur | `UHotPointTirPack` (HotPointJoueurPack.h l.274), `UHotPointPackJoueur::AnnoncerTirDuPack` (l.434) ; branchement `Tools/joueur/brancher_pack_19_tir_serveur.py` | **fait** (TJ1, 18 h 30) : le joueur annonce d'où et vers où ; le serveur vérifie (arme en main, cadence de `Armes.csv`, 30° du regard, œil à 5 m) et applique les dégâts de `Armes.csv` ; serveur dédié + 2 clients : 30 annonces acceptées, 0 « Apply Damage Shot - Server », 10 points par balle (18 h 05 à 18 h 17) ; l'autre sens au pistolet : 12 points, mêmes vies sur les 3 machines (21 h) |
| Munitions et recharge (serveur) | `FHotPointChargeurTirPack` (l.208), `AccorderRecharge`, réglage `HotPoint.JoueurPack.TirToleranceRecharge` 0,15 ; correction n° 21 du pack (écho de la liste d'armes, `FHotPointEchosArmes` l.367) | **fait pour le chargeur** (TJ1, 20 h et 21 h 45) : refus chargeur vide, recharge vue ≥ table − 15 % ; fusil 60 sur 60 acceptés, recharges 2,30 s ; à 185 et 279 ms : 0 remontée du compteur, 0 refus. **Pas fait** : la réserve de munitions (tenue chez le joueur) |
| Retard réseau compensé | `FHotPointHistoriquePositions` (l.150), `Data/Tir.csv` (`historique_s` 1, `rembobinage_max_s` 0,5), retard lu par le moteur (`GetPingInMilliseconds`), réglage `TirRembobinage` | **fait** (TJ1, 20 h 30) : 100 + 100 ms simulés, 10 au but sur 11 (91 %) ; sans rembobinage 4 sur 22 (18 %). Non vérifié : plafond de 0,5 s jamais atteint, pertes de paquets, hauteur de la capsule (seule la place est remontée) |
| Trait arrêté chez le tireur | décor : 5 profils de `Config/DefaultEngine.ini` (TJ1, 19 h) ; personnages : `UHotPointJoueurPackSysteme::Tick` (22 h 30) | **fait** : 36 tirs sur 36 « touché » comme le serveur ; civil 5 relevés sur 6, joueur qui court 4 sur 4. Non vérifié : l'effet d'impact sur un corps à l'image |
| Ce que ce tir ne vérifie pas encore | dispersion (direction du joueur, à 30° près) ; durée de recharge annoncée par le joueur (pas plus courte que la table) ; avertissement d'un tir refusé ; tracé en deux exemplaires (nos armes et `Player/`) | écrit par TJ1 (18 h 30, 20 h, décisions du soir) |
| Essais du tir du pack | `HotPoint.TJ1.TirServeurDuPack` (cadence, distance, chargeur, recharge, historique, échos) | vert d'après TJ1 (4 sur 4 à 18 h 30 ; lot de 23 h : 68 verts sur 70, les 2 rouges `T08a.*Reseau` verts rejoués seuls) ; **non relancé ici** |
| Double saut | `FHotPointBlocageDoubleSaut` (HotPointJoueurPack.h l.327), réglage `HotPoint.JoueurPack.DoubleSautBlocageS` 0,30 | lu ; essai `HotPoint.TJ1.DoubleSautTir` vert d'après la fiche |
| Fusil | point rouge `Tools/joueur/styler_pack_17_point_rouge.py` ; mesures : 0,0 px au repos, 2,1 px en marche | fait le 15/11 au soir, **pas encore noté par le créateur** |
| Endurance | `UHotPointEnduranceJoueur` (HotPointJoueurPack.h l.78), colonnes `endurance_*` de `Arrestation.csv` | lu ; tenue par le serveur d'après TJ1 |
| Vie et mort du joueur actuel | **celles du pack** : le serveur appelle la fonction de dégâts du pack avec NOTRE montant (TJ1, 18 h 30) ; « Death », bouton « RESPAWN » en anglais, la vie du pack remonte seule (TJ1, 21 h) ; notre `UHotPointSante` reçoit les balles seulement si la cible en a une (HotPointJoueurPack.cpp l.1863) | lu : **notre chaîne à terre et menottes n'est pas sur le joueur actuel** ; un policier IA ne blesse pas le joueur du pack (6 s à 5 m, vie 100, TJ1 21 h). « Une seule vie, la nôtre, en cours » (mot du chef) : **non vérifié**, rien dans TJ1 ni dans le code lu |
| Santé, à terre, relève | `Weapons/HotPointSante.h` : `UHotPointSante`, `RecevoirDegats`, `MettreATerre`, `Relever`, `ServeurRelever`, `ServeurDefinirIntouchable`, `GetFinATerre`, `Reapparaitre` | lu ; essais `HotPoint.T05a.*` verts d'après la fiche |
| Blessés (chute, ramper, gestes) | `Prison/HotPointBlessure.h` `UHotPointBlessure` ; 39 gestes reciblés `Content/Animations/Reciblees/IRAP` | lu (classe) ; `T08a.Blesses`, `BlessesReseau`, `BlessesServeurDedie` verts d'après la fiche |
| Plaquage, menottes, sur place, délivrance | `Prison/HotPointArrestation.h` : `ServeurPlaquer` l.113, `ServeurMenotter` l.116, `ServeurLibererPar` l.119, `ServeurSuccomber` l.122, `ServeurMenotterParMilitaires` l.134 | lu ; 31 essais T08a verts d'après l'index (12/11) ; **réglés sur l'ancienne règle** (4 s, 2 min 30 menotté) |
| Confirmation et saisie | `Prison/HotPointPrison.h` `UHotPointPrison`, `OnArrestationConfirmee` l.88 ; `saisie_arrestation_pct` 90 | lu |
| Soins | `Prison/HotPointSoins.h` `UHotPointSoins` ; `Data/Soins.csv` (PANSEMENT 15/2 s, AUTOINJECTEUR 35/3 s, TROUSSE_SOINS 60/8 s, RELEVER 5 s, DOSE_RELEVAGE 2 s) | lu ; `T08a.Soins`, `SoinsReseau` verts d'après la fiche ; sur l'ancien personnage |
| Police IA qui menotte | `Police/HotPointPolicierIA.h` `AHotPointPolicierIA`, action `Menotter` l.46 | lu (nom) ; sur l'ancien personnage |
| Tables | `Armes.csv`, `Armes_Tir.csv`, `Armes_Reglages.csv`, `Tir.csv` (`historique_s` 1, `rembobinage_max_s` 0,5, `oeil_tolerance_cm` **500**, revu le 15/11 au soir), `Sante.csv` (`releve_seul_s` 30, `reapparition_police_s` 30, `sante_releve_allie` 50), `Arrestation.csv` (`menottes_s` 4, `plaquage_au_sol_s` 5, `arrete_sur_place_s` 150, `liberation_s` 5…), `Armure.csv`, `Munitions.csv`, `Joueur.csv` (`sante_max` 100) | lus (en-tête et lignes) ; `Armes.csv` PISTOLET encore à **3** tirs/s et 1,5 s de recharge (lu le 15/11 nuit) : 3,33 et 2,0 s décidés par le chef « au créneau de la recopie », pas faits |
| Vies, abandon, malus, « se rendre » | aucun nom trouvé (`grep` sur `Source/HotPoint`) | **n'existe pas** |
| Kit de test du lanceur | touches 1 = fusil, 2 = pistolet (TJ1) | différent de GD §6 (couteau + pistolet) |

## (e) Ce qui manque

1. **Une seule vie** : notre `UHotPointSante` doit devenir la vie du joueur du pack (le serveur la tient, la barre du pack la lit, la mort, le « RESPAWN », la régénération et le spectateur du pack sont coupés ; la police IA le blesse alors). Annoncée « en cours » par le chef : non vérifié.
2. **Fermer d'abord les portes « - Server » du pack** qui touchent la vie (« HealthChanged - Server »), la réserve de munitions ou l'inventaire, avec un essai tricheur vert (L38). Déjà fermées : les deux portes de dégâts (TJ1, 18 h 30). Reste du tir : dispersion tirée par le serveur, réserve de munitions, hauteur de la cible remontée, avertissement d'un tir refusé, un seul tracé commun, table du pistolet à 3,33 et mesure caméra-tête (`oeil_tolerance_cm` encore 500).
3. Les nouveaux chiffres : agonie 2 min 30, menottes 8 s, plaquage 10 s, délivrance 90 s, plus de relève seule à 30 s.
4. Abandonner et Se rendre (touche X), compteur qui ne s'arrête jamais (un geste commencé avant 0 va au bout), annulation des menottes au-delà de 1 m.
5. La mort au bout du compteur, la **perte de tout ce que porte le voleur** sauf la poche sûre (M1 : au sol 4 min à la mort, M2 décidé le 16/11 ; aux scellés à l'arrestation), rien de perdu à la délivrance ni pour le policier (M7), la mort par le décor comptée comme arrestation (L8). Les 4 vies, l'écran de retour de 20 s, la réserve, la réapparition et l'éliminé sont faits par les lots 01, 05 et 07 (M4) : ici, seulement le branchement sur nos états.
6. Le déclenchement du malus et la saisie à 50 % du sac d'un mort (barème : lot 06 ; compteur : lot 01).
7. Les tirs à la tête (zone de tête rembobinée par le serveur ; aujourd'hui le serveur juge sur la capsule et ne remonte que la place).
8. Armure et soins sur le joueur du pack ; poser le gilet de police récupéré.
9. Le contenu des invites et des sons (les écrans eux-mêmes : lot 07).
10. Les essais de ce lot sur le **joueur du pack**, dont l'essai tricheur combat.

## (f) Données

Un chiffre, une table (L24) : vies, réapparition, remplacement, déconnexion → `Partie.csv` (lot 01) ; barème du malus → `Progression.csv` (lot 06) ; bornes du tir → `Tir.csv` (ici).

**`Data/Arrestation.csv`** (table existante) : colonnes changées et ajoutées. FACILE / MOYEN / DUR = facile pour le **voleur**.

| Colonne | FACILE | MOYEN | DUR | Changement |
| --- | --- | --- | --- | --- |
| `menottes_s` | 8 | 8 | 8 | était 4 / 4 / 3,5 ; seules les compétences la réduisent, jamais sous 6 s (L5, lot 06) |
| `plaquage_au_sol_s` | 10 | 10 | 11 | était 5 / 5 / 6 |
| `arrete_sur_place_s` (devient le délai de délivrance) | 90 | 90 | 90 | était 180 / 150 / 120 ; socle B et M8 : 90 s, sans écart par difficulté (attente ≤ 4 min 30 s) |
| `liberation_s` | 5 | 5 | 5 | était 4 / 5 / 6 ; socle B : délivrance en E maintenu 5 s |
| `protection_plaquage_s` | 5 | 5 | 5 | était 10 / 5 / 5 ; socle B : non plaquable 5 s après un plaquage |
| `saisie_arrestation_pct` | 100 | 100 | 100 | était 90 ; la police saisit tout (M1, M3) |
| `agonie_s` | 150 | 150 | 150 | nouvelle |
| `menottes_annule_deplacement_cm` | 100 | 100 | 100 | nouvelle |
| `abandon_maintien_s` / `se_rendre_maintien_s` | 3 / 3 | 3 / 3 | 3 / 3 | nouvelles (touche X, L4) |
| `abandon_apres_voleur_s` / `abandon_apres_police_s` | 20 / 10 | 20 / 10 | 20 / 10 | nouvelles |
| `abandon_force_proche_m` | 15 | 15 | 15 | nouvelle |
| `se_rendre_apres_s` | 30 | 30 | 30 | nouvelle |
| `decor_force_proche_m` / `decor_vu_depuis_s` | 15 / 20 | 15 / 20 | 15 / 20 | nouvelles (L8) |
| `reapparition_sans_police_m` | — | — | — | retirée : le chiffre vit dans `Partie.csv` (lot 01) |

**`Data/Sante.csv`** (existante) : `releve_seul_s` 30 → **0** (supprimé), `sante_releve_seul` → 0, `reapparition_police_s` **retirée** (lue dans `Partie.csv`, lot 01) ; ajouter `chute_mortelle_m` = 15.

**`Data/Armes.csv`** (existante) : `cadence_par_s` de PISTOLET **3 → 3,33** (M10 : la table suit l'arme notée 19,5/20 ; changement fait par la session Joueur à son créneau d'Unreal, 4 essais régénérés, IDEES §8). Ajouter `tete_mult` : COUTEAU 1 ; PISTOLET 1,25 ; MITRAILLETTE 1,25 ; MITRAILLEUSE 1,25 ; PISTOLET_LOURD 1,25 ; FUSIL_POMPE 1 ; FUSIL_ASSAUT 1,25 ; FUSIL_PRECISION 1,5.

**`Data/IssuesCombat.csv`** (nouvelle table) : ce qu'on perd à chaque issue (B4, M1), lu par le serveur. `porte_perdu` = 1 : tout ce qu'il porte (armes, gilet, objets, soins, outils, sac, argent ramassé) quitte le joueur, sauf la poche sûre. `MORT` : la destination est lue dans `Combat.csv` (`mort_porte_va` = SOL, M2 décidé par le créateur le 16/11). `malus_declenche` = 1 : le taux vient de `Progression.csv` (lot 06). Colonnes retirées : `butin_credite_fin_pct`, `armes_salon_gardees`, `arme_trouvee` (L19 et « 10 % » remplacés).

| Name | vie_perdue | porte_perdu | porte_va | poche_sure_revient | chaleur_apres | malus_declenche | arrestation_compte |
| --- | --- | --- | --- | --- | --- | --- | --- |
| RELEVE | 0 | 0 | GARDE | 1 | INCHANGEE | 0 | 0 |
| DELIVRE | 0 | 0 | GARDE | 1 | INCHANGEE | 0 | 0 |
| ARRESTATION | 1 | 1 | POLICE_SCELLES | 1 | 0 | 0 | 1 |
| MORT_AGONIE | 1 | 1 | MORT | 1 | 0 | 1 | 0 |
| ABANDON | 1 | 1 | MORT | 1 | 0 | 0 | 0 |
| MORT_DECOR | 1 | 1 | MORT | 1 | 0 | 0 | 0 |
| MORT_DECOR_RECHERCHE | 1 | 1 | POLICE_SCELLES | 1 | 0 | 0 | 1 |
| MILITAIRES | 0 | 1 | POLICE_SANS_PRIME | 1 | 0 | 0 | 0 |
| DECONNEXION_TENU | 1 | 1 | POLICE_SCELLES | 1 | 0 | 0 | 1 |
| POLICIER_MORT | 1 | 0 | ARMOIRE | 0 | INCHANGEE | 0 | 0 |

Part saisie (L24) : pas de colonne `butin_police_pct` ; quand `porte_va` commence par `POLICE`, le serveur lit `saisie_arrestation_pct` (100) dans `Arrestation.csv` ; aux lignes `MORT`, le sac ne compte pour la police que s'il est ramassé (`sac_mort_saisi_police_pct` de `Combat.csv`).

**`Data/Combat.csv`** (nouvelle, une ligne `COMBAT`) : `mort_porte_va` = **SOL** (M2, décidé par le créateur le 16/11 ; la valeur DISPARAIT n'est plus prévue) ; durée au sol : pas de colonne ici, lue dans `Sac.csv` (`tue_au_sol_s` 240, lot 05, L24) ; `sac_mort_saisi_police_pct` 50 (M3) ; `amis_degats` 0 ; `police_sur_police_degats` 0. (Plus de `vies_par_partie` ni de `malus_*` : L24 ; écran de retour 20 s : `Partie.csv`, lot 01.)

**`Data/Tir.csv`** (existante, **seule source** des bornes du tir, L9) : `oeil_tolerance_cm` 500 → **300** tout de suite, puis réglé à la plus grande distance caméra-tête mesurée (chose 3) + 100 cm.

## (g) Le serveur décide

- **Le client envoie seulement** : « je tire d'ici vers là à cet instant » ; « je maintiens E sur ce corps » ; « je maintiens X » ; « je recharge » ; « je saute » ; « je rampe dans cette direction ».
- **Le serveur décide** : touché ou non (il refait le tracé, rembobine les cibles de 0,5 s au plus, tire la dispersion), la tête ou le corps, les dégâts, l'armure, les PV, la mise à terre, le compteur d'agonie (qui ne s'arrête jamais), chaque maintien (durée, distance, interruption), le plaquage, les menottes, la délivrance, l'abandon et la reddition et leur permission, la mort, la mort par le décor comptée comme arrestation, la vie perdue, le déclenchement du malus, la saisie (100 %), **ce que perd le voleur** (tout ce qu'il porte, sauf la poche sûre, M1) et où ça va (sol 4 min à la mort, scellés à l'arrestation, M2), la chaleur ; la réapparition à 20 s au plus tard si l'écran de retour n'est pas validé (M4, M8).
- **Le client n'a JAMAIS le droit** : d'annoncer un montant de dégâts ; de changer sa vie ou celle d'un autre (porte « HealthChanged - Server » du pack à fermer) ; de compter ses munitions ; de dire qu'un maintien est fini ; de choisir son point de réapparition ; de garder un objet porté après une mort ou une arrestation confirmée ; de s'équiper depuis sa réserve hors de l'écran de retour, ou d'acheter quoi que ce soit en partie (M4, M5) ; de passer « debout » tout seul ; de voir la position d'un ennemi à terre ou menotté hors de vue, **sauf** : le menotté, dont toute la police connaît la place (appât, GD §9), et le voleur à terre, dont la place est envoyée 30 s à l'équipe du policier qui l'a mis à terre (lot 07 B3).
- Envoyé à tous : l'état (debout, à terre, plaqué, menotté, mort), les compteurs en heure du serveur, le geste en cours. Au seul joueur : son armure exacte, son endurance, ses vies.

## (h) Écrans et sons touchés

Contenu seulement ; les écrans sont faits par le lot 07 (n° 5, 8, 9, 10, 20), avec le retour du geste tout de suite et du résultat en moins de 100 ms (L39).

| Moment | Écran (texte en français) | Son |
| --- | --- | --- |
| Toucher | marqueur de touche (blanc, rouge à la tête), chiffre jamais affiché | « tic » de touche, plus sec à la tête |
| Être touché | flèche de direction, bord rouge bref, barres vie et bouclier (dessin officiel, GD §18) | impact sourd, souffle |
| À terre | « À terre — 2:13 — un allié peut te relever » ; à côté : « X : abandonner (3 s) » quand c'est permis | battement de cœur qui ralentit, sons étouffés |
| Vu par les autres | icône au-dessus du corps : alliés (blanc, avec distance), police (rouge si recherché) | râle bref (portée 15 m) |
| Relever | « E : relever (5 s) », barre circulaire | bandage, souffle |
| Menotter | « E : menotter (8 s) », barre ; chez le voleur : « Menottage en cours » | cliquet des menottes (bibliothèque des 700 sons) |
| Menotté | « Menotté — 1:12 — un voleur peut te délivrer » ; après 30 s : « X : se rendre (3 s) » | grésillement court ; fil écrit de la police « Suspect interpellé » (aucune voix, socle P1) |
| Délivrer | « E : délivrer (5 s) · Prendre le sac » ; chez le délivré : « Délivré : tu gardes tout » | menottes qui s'ouvrent |
| Mort / confirmée | « Arrêté » ou « Hors de combat », vies restantes (4 crans) ; « Perdu : 2 armes, gilet, 3 soins, 1 240 $ — la poche sûre est gardée » ; puis écran « Retour en jeu : choisis dans ta réserve » (20 s, lot 07, M4) | coup sourd, silence court |
| Éliminé | « Plus de vies » : « Regarder mon équipe » / « Retour au salon » (lot 01, écran : lot 07 n° 20) | — |
| Policier | bandeau « Malus −5 % : voleur mort sans arrestation » ; « Arrestation confirmée +500 $ · tout son butin saisi » | signal court de récompense (musique : à refaire par le chef, socle P4) |

Compteur des camps et vies près du chrono : lots 01 et 07 (L17). Annonces : `Annonces.csv`, lot 07 (L23), en flash info avec un court signal (P2). **Aucune voix** (P1) ; le chat vocal entre joueurs (lot 08) n'est pas concerné.

## (i) Essais automatiques à écrire

Tous sur le **joueur du pack**, serveur dédié + 2 clients (`Tools/joueur/essai_serveur_dedie.ps1`), retard 50 ms et 1 % de pertes, plus une capture du vrai lanceur `Tools\Jouer.bat` sans fenêtre. **Tant que `HotPoint.L02.Tricheur` n'est pas vert, tout essai réseau est marqué « client décideur »** et rien n'est présenté au créateur (L38).

| Essai proposé | Ce qu'il vérifie | Preuve à l'écran |
| --- | --- | --- |
| `HotPoint.L02.UneSeuleVie` | balle → notre santé baisse, la vie du pack suit, aucune mort du pack | barre de vie à 46 sur les 3 machines |
| `HotPoint.L02.Tricheur` | un client qui appelle les portes « - Server », annonce des dégâts, se rend sa vie, tire à 20/s ou à plus de 3 m de sa tête : aucun effet | journal « REFUSÉ » ; vie de la cible intacte |
| `HotPoint.L02.TirBornes` | munitions comptées par le serveur ; dispersion du serveur ; rembobinage 0,5 s ; borne de `Tir.csv` ; pistolet à 3,33 tirs/s accepté, au-delà de 3,5 (table + 5 %) refusé (M10) ; 0 refus honnête à 100 ms | compteur de munitions identique chez le serveur et le client |
| `HotPoint.L02.Tete` | ×1,25 tête, ×1 corps, ×1,5 précision | marqueur rouge à la tête |
| `HotPoint.L02.ATerre` | PV 0 → à terre, armure 0, compteur 150 s qui ne s'arrête pas quand on est tenu, geste commencé à 1 s de la fin qui va au bout, ramper borné, pas d'eau | « À terre — 2:30 » |
| `HotPoint.L02.Relever` | 5 s, dose 2 s, 50 PV, interrompu si touché | joueur debout, barre à 50 |
| `HotPoint.L02.Abandon` | X 3 s ; refusé avant 20 s et avec policier à 14 m ; accepté à 16 m | invite X visible puis cachée |
| `HotPoint.L02.Plaquage` | 1,5 m, 10 s, protection 5 s | voleur au sol, compteur 10 s |
| `HotPoint.L02.Menottes` | 8 s aux trois difficultés ; annulé si touché ; annulé à 1,01 m | barre de menottage, puis « Menotté » |
| `HotPoint.L02.Delivrance` | 90 s, E 5 s à 2 m, délivré à 50 PV, non plaquable 10 s ; se rendre (X 3 s) après 30 s | voleur debout près du délivreur |
| `HotPoint.L02.Attente` | pire cas mesuré ≤ 4 min 30 s (à terre + menottes + menotté + écran de retour non validé à 20 s) : attendu 4 min 28 s (M8) | relevé des états |
| `HotPoint.L02.Issues` | chaque ligne de `IssuesCombat.csv` (vie, ce qu'il porte, poche sûre, butin, chaleur) | écran « Arrêté », vies 3/4 |
| `HotPoint.L02.Perte` | voleur avec 2 armes du salon, gilet, 3 soins, un outil, 800 $ ramassés, objet en poche sûre : mort → rien sur lui à la réapparition sauf la poche sûre, le tas au sol 240 s (`mort_porte_va` = SOL, M2) ; arrêté → tout aux scellés, 100 % au compteur ; délivré → tout gardé ; policier mort → armoire complète ; argent et réserve du salon inchangés | inventaire identique sur le serveur et les 2 clients |
| `HotPoint.L02.MortDecor` | recherché qui saute de 16 m avec un policier à 14 m : arrestation ; à 16 m et pas vu depuis 21 s : mort simple | journal du serveur |
| `HotPoint.L02.Malus` | déclenché au bout du compteur ; rien sur abandon ni décor ; annulé si le policier est tombé (barème : `HotPoint.Prog.Releve`, lot 06) | bandeau du malus |
| `HotPoint.L02.Deconnexion` | tenu et déconnecté = arrestation confirmée | journal du serveur |
| `HotPoint.L02.Charge14` | 14 joueurs + 7 IA, 20 corps à terre : coût du serveur < 1 ms par image | relevé chiffré |
| `HotPoint.TJ1.DoubleSautTir` (existant, à garder) | tir bloqué 0,30 s puis permis en l'air | — |

Vies, réapparition, éliminé : essais du lot 01.

## (j) Découpage en choses finies

Heures réalistes : Blueprints binaires du pack (verrou LFS, outils Python), réseau à 2 clients, IA. Aucune chose n'est présentée au créateur avant que la n° 2 bis soit verte (L38).

| n° | Chose finie | État (15/11 nuit) | Heures (avant → reste) | Dépend de | Question au créateur à son essai (note sur 20) |
| --- | --- | --- | --- | --- | --- |
| 0 | CSV du lot préparés (colonnes de (f), dont `IssuesCombat.csv` refaite pour M1, `mort_porte_va`, saisie 100 %, cadence du pistolet 3,33), textes des invites, sans Unreal | à faire | 2 → 2 | — | aucune (pas d'essai) |
| 1 | Fusil : point rouge unique et stabilité (réglage déjà fait le 15/11), mis sous ses yeux | en cours : réglage fait (TJ1, planche `Saved/Claude/TJ1/fonds/planche_point_rouge.png`), pas montré (L38) | 1 → 1 | 2 bis (L38) | « Le fusil en visée, au repos et en marche ? » |
| 2 | Une seule vie : notre santé sur le joueur du pack, mort du pack coupée | à faire ; « en cours » selon le chef : non vérifié (rien dans TJ1 ni le code). −1 h : le serveur applique déjà nos dégâts et passe par `UHotPointSante` quand la cible en a une (18 h 30) | 10 → 9 | TJ1 point e | « Tu prends des balles : la barre et la chute te semblent justes ? » |
| 2 bis | Fermer les portes « - Server » du pack (vie, munitions, sac) : inventaire des 225 appels, verrou LFS, fermeture, essai tricheur (L38 ; était n° 4) | en cours : −2 h, les 2 portes de dégâts ne mènent plus à rien (18 h 30) et le serveur tient le chargeur (20 h) ; restent « HealthChanged - Server », la réserve, l'inventaire, l'essai tricheur (pas écrit) | 14 → 12 | 2 (faite avec elle) | aucune (essai automatique seul) |
| 3 | Tir serveur complet : munitions, dispersion, rembobinage, cadence de la table (pistolet 3,33, tolérance + 5 %, M10), décor chez le tireur, mesure caméra-tête | en cours : faits chargeur et recharge (20 h, 21 h 45), rembobinage plafonné à 0,5 s (20 h 30), cadence du fusil à 9/s (19 h 30), trait arrêté par le décor (19 h) et les personnages (22 h 30), essai `TJ1.TirServeurDuPack` vert ; restent dispersion, pistolet 3,33 (table encore à 3) et ses 4 essais, mesure caméra-tête, avertissement de refus, un seul tracé | 12,5 → 5 | 2, 2 bis ; table du pistolet changée par la session Joueur (IDEES §8) | « Tu touches ce que tu vises, même en courant ? » |
| 5 | Armure et gilets sur le joueur du pack, barre du bouclier | à faire | 5 → 5 | 2 bis | « Le gilet se sent-il ? » |
| 6 | À terre 2 min 30 : chute, ramper, compteur qui ne s'arrête jamais, invites | à faire | 7 → 7 | 2 bis | « À terre, tu sais quoi faire et tu as envie d'attendre ? » |
| 7 | Relever et dose de relevage | à faire | 3 → 3 | 6 | « Relever un ami : assez rapide ? risqué ? » |
| 8 | Abandonner (X 3 s) | à faire | 3 → 3 | 6 | « La touche pour abandonner est-elle claire ? » |
| 9 | Mort au bout du compteur : corps 60 s ; sac **et tout ce qu'il portait** au sol 4 min, ramassable pièce par pièce (M2, décidé par le créateur le 16/11) | à faire | 5 → 5 | 6, 22 ; lot 05 n° 5 (sac) | « Mourir te semble-t-il juste ? » |
| 9 bis | Mort par le décor d'un recherché comptée comme arrestation (L8) | à faire | 3 → 3 | 9, 14 ; lot 03 n° 3 (vu par une force) | aucune (essai automatique seul) |
| 9 ter | Écran « Retour en jeu : choisis dans ta réserve » (20 s) et réapparition : faite par lot 07 (écran), lot 05 (règle, réserve, plafond) et lot 01 n° 4 (réapparition), 0 h ici (M4 ; points : lot 08 n° 2) | confié à un autre lot (pas fait ici) | 0 → 0 | lots 01, 05, 07 | — |
| 10 | 4 vies, éliminé : faite par lot 01 n° 3 et n° 10, 0 h (écrans : lot 07 n° 5 et n° 20) | confié à un autre lot (pas fait ici) | 0 → 0 | lot 01 | — |
| 11 | Plaquage 10 s | à faire | 3 → 3 | 2 bis | « Plaquer un voleur : satisfaisant ? » |
| 12 | Menottage 8 s, annulations | à faire | 4 → 4 | 6, 11 | « 8 s de menottes : tension ou ennui ? » |
| 13 | Menotté, délivrance 90 s, se rendre (X 3 s), mesure de l'attente | à faire | 5 → 5 | 12 | « La délivrance d'un ami : grande scène ? » |
| 14 | Arrestation confirmée : vie, saisie de tout ce qu'il porte (100 %, armes aux scellés), poche sûre gardée, prime, +500 $, chaleur 0 | à faire | 5 → 5 | 13, 22 ; lot 01 n° 3, lot 03 n° 12, lot 05 n° 6 | « L'arrestation se lit-elle comme une victoire de la police ? » |
| 15 | Déclenchement du malus et sac du mort à 50 % (M2, 16/11) | à faire | 3 → 3 | 9, 14 ; lot 06 n° 7 (barème) | « Le policier a-t-il envie d'arrêter plutôt que de tuer ? » |
| 16 | Soins sur le joueur du pack | à faire | 4 → 4 | 2 bis | « Se soigner en fuyant : bien dosé ? » |
| 17 | Tirs à la tête ×1,25 | à faire (le serveur juge sur la capsule, hauteur non remontée : rien de gagné) | 5 → 5 | 3 | « Viser la tête vaut-il le coup ? » |
| 18 | Déconnexion tenue, militaires de 44:00 (voleurs seulement) | à faire | 4 → 4 | 13 ; lot 01 n° 9 et n° 14 | aucune (essai automatique seul) |
| 19 | Police IA qui plaque et menotte le joueur du pack | à faire | 8 → 8 | 11, 12 ; lot 03 n° 6 | « La police IA arrête-t-elle de façon juste ? » |
| 20 | Charge à 14 joueurs + 7 IA | à faire (`T05c.Charge14` vert, 0,48 ms, TJ1 vers 17 h, mais sur nos armes, sans joueur du pack ni corps à terre) | 5 → 5 | 14 ; lot 08 n° 19 | aucune (relevé chiffré) |
| 21 | Voiture saisie, sortie à pied plaquable 2 s après : faite par lot 08 n° 14, 0 h | confié à un autre lot (pas fait ici) | 0 → 0 | lot 08 | — |
| 22 | Perte à chaque issue (M1, M7) : un seul code serveur lit `IssuesCombat.csv`, vide tout ce que porte le voleur sauf la poche sûre, l'envoie au sol, aux scellés ou à rien, ne touche ni au salon ni à l'armoire du policier, rien à la délivrance ; envoie « vie perdue » à l'écran de retour (lot 07) ; essai `L02.Perte` | à faire | 5 → 5 | 2 bis, 6 ; lot 05 (poche sûre, réserve), lot 01 n° 3 (vies) | « Mort ou arrêté, tu perds tout sauf la poche sûre : dur mais juste ? » |

Reste : **106 heures** (15/11 nuit, d'après TJ1 : n° 3 −7,5 h, n° 2 bis −2 h, n° 2 −1 h ; les autres inchangées, rien de fait sur elles). Total d'origine : **116,5 heures** (était 109,5 : +5 h pour la perte de tout ce qu'on porte (n° 22), +1 h pour le tas au sol (n° 9), +0,5 h CSV, +0,5 h cadence du pistolet ; avant : 80,5, la n° 2 bis passe de 5 à 14 h ; vies, retour et éliminé au lot 01, écran de la réserve aux lots 05 et 07). Ordre conseillé : 0, 2, 2 bis, 3, 1, 6, 7, 8, 22, 9, 11, 12, 13, 14, 15, 9 bis, 5, 16, 17, 18, 19, 20.

## (k) Risques

1. **Deux vies en même temps** (celle du pack et la nôtre) : tant que la chose 2 n'est pas faite, chaque nouveauté du lot se pose sur le mauvais personnage. Toujours vrai le 15/11 au soir : la vie du pack remonte seule, sa mort mène à son « RESPAWN », et la police IA ne blesse pas le joueur du pack (TJ1, 21 h). C'est le risque n° 1.
2. **Le client décide encore de sa vie et de sa réserve de munitions** (225 appels « - Server » du pack, dont « HealthChanged - Server », TJ1 18 h 30). Ce qui ne vaut plus : le joueur n'annonce plus ses dégâts, et le serveur ne le croit plus sur son chargeur (refus chargeur vide, TJ1 20 h). Reste aussi : la fin d'une recharge vient d'un message du joueur (jamais plus courte que la table). En oublier une porte qui touche la vie suffit à un tricheur. Jusqu'à la n° 2 bis (essai tricheur **pas écrit**), tout essai réseau est marqué « client décideur » et rien n'est présenté au créateur (L38).
3. Rembobinage fait (TJ1, 20 h 30, plafond 0,5 s), mais seule la place de la cible est remontée, pas sa hauteur (saut, accroupi) ; ni pertes de paquets ni retard variable essayés ; le tracé existe en deux exemplaires (nos armes et `Player/`) qui peuvent diverger.
4. Toucher la visée du pistolet (19,5/20) en réglant le fusil ou la tête : interdit, le pistolet est figé.
5. L'attente : 2 min 30 + 8 s + 90 s + 20 s = 4 min 28 s au pire, sous le critère de 4 min 30 s (tranché : M8) ; il ne reste que **2 s de marge** : la réapparition à 20 s est décidée par le serveur, jamais retardée par un chargement de l'écran. « Se rendre » la ramène à 3 min 31 s. Si les vraies parties montrent des attentes subies, baisser d'abord le délai de délivrance (90 → 75 s), jamais l'agonie (chiffre du créateur). À mesurer.
6. Les 31 essais T08a sont sur l'ancien personnage : il faut les porter, pas les réécrire.
7. Les gestes de menottage ne sont pas de vrais gestes (`Revive_Normal` du pack IRAP) : demandés au créateur depuis le 11/11.
8. La mort par le décor comptée comme arrestation (L8) a besoin de savoir qu'une force « l'a vu dans les 20 dernières secondes » (lot 03). Avant, seule la distance de 15 m s'applique (non vérifié).
9. La voix de proximité du joueur à terre dépend du chat vocal (lot 08, L37) ; avant, seule la position envoyée au groupe.
10. **M2 tranché** (créateur, 16/11 : au sol 4 min) : la case `mort_porte_va` reste à SOL ; aucune heure ne change.
11. **Tout perdre peut rendre les voleurs trop prudents** ou les décourager après deux morts : le kit de base gratuit (M6) et le simulateur du lot 05 (M11, jamais à court plus de 2 parties) en répondent ; à suivre aux essais (n° 22).
12. Le pistolet plus rapide (3,33 tirs/s, M10) met à terre en 2,4 s au lieu de 2,7 s (même calcul que les autres armes) : la poursuite raccourcit un peu ; on ne touche pas à l'arme (19,5/20).

**Objections au socle** : aucune ouverte. Sac du mort à 50 % pour la police : tranché par M3 et M2 (créateur, 16/11). L19 (armes du salon rendues, arme trouvée qui tombe) : remplacée par M1. M2 : tranché par le créateur le 16/11 (Q1).

## (l) Contradictions avec GAME_DESIGN.md

1. **§6 « Mise à terre », bandit** — actuel : « Sans aide, il se relève seul après **30 s** avec peu de vie (**25**). » — remplacer par :
   > **Bandit à terre** : un compteur d'agonie de **2 min 30** démarre (créateur, 15/11) et **ne s'arrête jamais** ; un geste commencé avant la fin (relève ou menottes) va jusqu'au bout. Un allié le **relève en 5 s** (dose de relevage : 2 s) et il repart avec **50** de santé ; un policier peut le **menotter en 8 s** s'il est recherché ; sinon il **meurt** à la fin du compteur. Il ne se relève jamais seul. Après 20 s, s'il n'y a aucune force de l'ordre à moins de 15 m, il peut **abandonner** (touche X maintenue 3 s) : il meurt tout de suite. Un joueur à terre ne peut plus être frappé ni blessé par rien. Un recherché qui meurt par le décor (chute, eau, explosion) alors qu'une force capable de menotter est à moins de 15 m ou l'a vu dans les 20 dernières secondes est compté comme arrêté.
2. **§6 « Mise à terre », policier** — actuel : « sinon il réapparaît au commissariat après **30 s** […] **Sans limite de réapparitions** : la police ne perd jamais un joueur » — remplacer par :
   > **Policier à terre** : même compteur de 2 min 30 ; un collègue le relève en 5 s ; il peut abandonner dès 10 s. Mort, il perd une de ses **4 vies** (créateur, 15/11) et réapparaît au commissariat avec son armoire complète : il ne perd aucun matériel (délai : `Partie.csv`). Un policier éliminé est remplacé par un policier IA « novice » (§3).
3. **§6, premier point** — actuel : « Chaque joueur réapparaît avec un couteau et un pistolet. » — remplacer par :
   > Un voleur mort ou arrêté perd tout ce qu'il porte, sauf la poche sûre (créateur, 15/11). À chaque retour en jeu, il choisit sur l'écran « Retour en jeu : choisis dans ta réserve » (20 s au plus, sous le plafond de valeur de son niveau) ce qu'il prend dans sa réserve du salon ; c'est le seul endroit où ce raccourci marche, et on n'achète rien pendant la partie (créateur). Le kit de base (couteau, pistolet, 36 munitions légères) est gratuit et toujours proposé. Deux armes portées au plus, couteau compris. Le policier retrouve son armoire.
4. **§6 « Touches d'arme »** — à ajouter à la fin :
   > **Tir et saut** (créateur, 15/11) : au saut simple, on tire et on recharge ; au double saut, le tir et la visée sont bloqués seulement pendant l'impulsion (0,30 s), puis permis, même en l'air. **Fusil** : un seul point rouge, sur la vitre du viseur, rien dessiné sur l'écran ; au repos, le point ne bouge pas. **Tête** : dégâts ×1,25 (fusil de précision ×1,5 ; fusil à pompe ×1).
5. **§3, vue** — actuel : « touche **V** pour passer de l'une à l'autre » — remplacer par : « touche **C** (réglable dans les réglages) pour passer de l'une à l'autre ».
6. **§1, tableau « Le risque du butin »** — ligne « Voleur à terre », actuel : « Le sac tombe **entier** » — remplacer par :
   > **Voleur à terre** : le sac reste sur lui ; un autre voleur peut le lui prendre (E) ; la police le saisit seulement à l'arrestation confirmée (en entier, avec tout ce qu'il porte) ; mort, son sac **et tout ce qu'il portait** tombent et restent 4 min au sol (ramassé par un policier, le sac compte pour moitié au compteur de la police) (créateur, 16/11).
7. **§1, même tableau, ligne « Arrêté (menotté sur place) »** — actuel : « 2 min 30 s pour qu'un voleur le libère » — remplacer par : « 90 s pour qu'un voleur le délivre (E 5 s) ; après 30 s, il peut se rendre ».
8. **§8 « Déroulé », point 2** — actuel : « Un policier le **menotte en 4 s** » — remplacer par : « Un policier le **menotte en 8 s** (E maintenu, créateur, 15/11), à toutes les difficultés ; seules les compétences réduisent cette durée, jamais sous 6 s. Un coup ou une balle sur ce policier, ou un pas de plus de 1 m, annule les menottes. »
9. **§8 « Déroulé », point 3** — actuel : « avec un **compte à rebours de 2 min 30 s** au-dessus de lui […] sinon il **succombe** (section 9) » — remplacer par : « avec un **délai de délivrance de 90 s** au-dessus de lui (à régler à l'essai) ; sinon l'arrestation est confirmée. Après 30 s, il peut **se rendre** (X maintenue 3 s) : l'arrestation est confirmée tout de suite. » Retirer la phrase « Fait par T08a (S5, 11/11) : 2 min 30 sur place, libération, succomber, choix entre regarder ses alliés et retourner au QG. »
10. **§8 « Déroulé », point 4** — actuel : « pendant les 2 min 30 » et « à la **confirmation** de l'arrestation (fin des 2 min 30) » — remplacer par : « pendant les 90 s » et « à la **confirmation** de l'arrestation (fin des 90 s, ou reddition), la police saisit **tout** : 100 % du butin et tout ce qu'il porte, armes aux scellés (créateur, 15/11) ; elle compte aussi **500 $** par arrestation confirmée (§1). »
11. **§8, après le déroulé** — actuel : « Il n'y a pas de vies : l'arrêté qui n'est pas libéré succombe, puis revient au QG ou regarde (section 9). » — remplacer par :
    > Chaque joueur a **4 vies** par partie (créateur, 15/11). Une arrestation confirmée coûte une vie, sauf si le joueur a été délivré à temps. Un policier dont le voleur mis à terre meurt sans menottes perd 5 % de son XP et de sa solde de fin de service par voleur (plafond −50 %) ; dès la 3e mort dans une partie, il perd aussi son droit à l'insigne SWAT pour 24 h.
12. **§8 « Plaquage »** — actuel : « Le bandit plaqué reste au sol **5 s**. Le policier peut le **menotter** pendant ce temps (**4 s**, E maintenu). » — remplacer par : « Le bandit plaqué reste au sol **10 s**. Le policier peut le **menotter** pendant ce temps (**8 s**, E maintenu). »
13. **§9, premier point, et « Pas libéré à temps »** — actuel : « sous un **compte à rebours de 2 min 30 s** » ; « il **succombe à ses blessures** et l'arrestation est **confirmée** » ; « retourner au QG : il réapparaît à une planque tirée au hasard, sans policier à moins de 50 m » — remplacer par :
    > sous un **délai de délivrance de 90 s**. […] Pas délivré à temps : l'arrestation est confirmée, il perd une vie et tout ce qu'il porte, sauf la poche sûre (créateur, 15/11) ; après l'écran de retour (20 s au plus), il réapparaît à un point tiré au hasard, à plus de 150 m de toute force de l'ordre et à plus de 200 m du lieu de son arrestation, avec ce qu'il a choisi dans sa réserve, ou le kit de base, chaleur remise à 0. Délivré à temps : il garde tout. Sans vie restante : spectateur de son camp ou retour au salon.
14. **§12 « Tir en réseau »** — actuel : « la position de tir envoyée par le client est remplacée par celle du serveur au-delà de **3 m** d'écart » ; `Tir.csv` dit 500 cm — remplacer par : « au-delà de la borne de `Tir.csv` (`oeil_tolerance_cm` : 300 cm jusqu'à la mesure, puis la plus grande distance mesurée entre la caméra à la 3e personne et la tête, plus 1 m) ; `Tir.csv` est la seule source des bornes du tir ; le serveur compte aussi les munitions. »
15. **§3, police IA en voiture** — actuel : « Une voiture de police qui **coince** le recherché à l'arrêt quelques secondes l'arrête (menotté sur place, section 9). » ; §10 dit « Le bandit **n'est pas arrêté** » — remplacer la phrase du §3 par : « Une voiture de police qui coince le recherché à l'arrêt (moins de 5 km/h pendant 5 s, à moins de 6 m) **saisit sa voiture** (§10) : il sort à pied du côté libre et peut être plaqué 2 s après. On ne menotte jamais dans une voiture. »
16. **§16, ligne « Libération des détenus »** — actuel : « l'arrêté reste menotté sur place 2 min 30 s ; un voleur peut le libérer (E 5 s), sinon il succombe (spectateur ou retour au QG) » — remplacer par : « Décidé (créateur, 15/11) : délivrance en 90 s (E 5 s) ; sinon arrestation confirmée = une vie et tout ce qu'il porte, sauf la poche sûre ; se rendre possible après 30 s. »
17. **§6, cadence du pistolet** — actuel : « pistolet 3 tirs/s, environ 3 s pour mettre à terre » — remplacer par : « pistolet **3,33 tirs/s** (200 coups/min), environ 2,7 s pour mettre à terre (2,4 s si l'on compte le 1er tir à 0 s) » ; `Armes.csv` suit (IDEES §8, M10).
18. **§8 et §9, décision du 11/11** — actuel : « l'arrêté garde 10 % de son butin et les armes qu'il avait équipées » — remplacer par :
    > **Ce qu'on perd** (créateur, 15/11, 19 h 49) : un voleur **mort**, ou **arrêté sans être délivré à temps**, perd **tout ce qu'il porte** : armes équipées (emportées du salon ou trouvées), gilet, objets, soins, outils, sac et argent ramassé pendant la partie. Seule la **poche sûre** revient. Délivré à temps, il garde tout. L'argent et la réserve du salon ne sont jamais touchés. À la mort, ce qu'il portait tombe et reste 4 min au sol (créateur, 16/11) ; à l'arrestation confirmée, la police saisit tout. Les policiers ne perdent rien : ils retrouvent leur armoire.
