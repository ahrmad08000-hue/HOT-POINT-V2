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

### 02.2 bis — méthode (30/11, session Joueur), écrite avant le code

**Inventaire** (lecture des noms dans les `.uasset` de `Content/RPG_Engine`, sans Unreal) : **264 appels « … - Server »** distincts, dont ceux qui touchent la vie (`HealthChanged`, `SetHealthPoints`, `Receive Damage …`, `Apply Damage …`, `Heal Around`, `Start Health Regeneration`, `RespawnPlayer`), l'argent et la progression (`ReplicateMoney`, `ReplicateSkillPoints`, `ReplicateLevelSystemValues`), les munitions (`OnAmmoQuantityUpdated`), l'inventaire (`Replicate_Inventory List`, `RemoveItem`, `SpawnItemsAfterDrop`…) et le mouvement (`SetNewPawnSpeed`, `SetMovementMode`, `Replicate TeleportController`).

**Choix : fermer à l'entrée du serveur, par défaut, et ne rouvrir que le nécessaire** (liste blanche), au lieu de débrancher 264 nœuds de Blueprint un par un. Raisons : une porte oubliée suffit à un tricheur (L38) ; une liste blanche ferme aussi les portes qu'on ne connaît pas ; c'est du C++ et une table (aucun `.uasset` : rien de bloqué par le budget LFS) ; les mises à jour du pack ne rouvrent rien.
- Moteur 5.8 : à la réception d'un appel, le serveur demande `UNetDriver::ShouldCallRemoteFunction(Object, Function, RepFlags)` (`Engine/Source/Runtime/Engine/Private/DataReplication.cpp` l. 1391, déclaré `Engine/Classes/Engine/NetDriver.h` l. 2103) ; faux = l'appel n'est pas exécuté. Notre pilote `UHotPointPiloteReseau` hérite de `UIpNetDriver` (`Plugins/Online/OnlineSubsystemUtils/Source/OnlineSubsystemUtils/Classes/IpNetDriver.h`, fonctions exportées une à une) et devient le `GameNetDriver` (`Config/DefaultEngine.ini`).
- Règle : sur le serveur, un appel « Server » d'une classe Blueprint du pack (`/Game/RPG_Engine/…`) n'est exécuté que s'il est dans `Data/PortesServeurPack.csv` (colonne `autorisee` à 1, avec sa raison). Nos appels C++ et les autres packs ne sont pas touchés.
- Interrupteur `HotPoint.Reseau.PortesPack` : 0 ouvert (avant), 1 journal (tout passe, chaque appel reçu est écrit une fois : c'est l'inventaire de ce que notre jeu utilise vraiment), 2 fermé (défaut une fois la liste prouvée).
- La liste blanche se fait **sur mesure, pas à l'œil** : mode 1 pendant les essais réseau existants (chargeur, rafales, dispersion : arme en main, tir, visée, recharge, saut, course, accroupi), puis chaque appel vu est classé : gardé s'il ne fait que montrer (son, effet, animation, état de la visée), refusé s'il donne au joueur la main sur la vie, les dégâts, les munitions, l'inventaire, l'argent, la vitesse ou la place.

**Essais** :
- `HotPoint.L02.Tricheur` (automatique) : la décision du pilote sur les vraies fonctions du pack (vie, argent, munitions, inventaire, vitesse : refusées ; celles de la liste blanche : acceptées ; nos appels C++ : jamais touchés).
- Preuve réseau : serveur dédié + 2 clients, 100 ms et 1 % de pertes, déroulé « tricheur » : le client 1 appelle lui-même les portes interdites (commande `HotPoint.Tricheur.Appel`, valeurs énormes) ; le serveur écrit « REFUSÉE » pour chacune et la vie du pack, notre santé et l'argent des deux joueurs ne bougent pas. Puis chargeur, rafales et dispersion rejoués **porte fermée** : 0 tir honnête perdu.
- Abus : un tricheur ne peut plus rien appeler hors de la liste ; une nouvelle fonction du pack est fermée tant qu'on ne l'a pas lue. Le perdant : rien ne change pour un joueur honnête (essais réseau inchangés). Identité : un jeu de poursuites en ligne n'a pas de sens si un client se rend sa vie.

**Résultat (30/11, 11 h) — 02.2 bis FAITE.** Code : `Source/HotPoint/Reseau/HotPointPiloteReseau.*`, `Config/DefaultEngine.ini` (GameNetDriver), `Data/PortesServeurPack.csv` (33 lignes : 26 ouvertes, 7 fermées citées ; les 230 autres portes, jamais vues, fermées par défaut), essai `HotPoint.L02.Tricheur`, déroulé `tricheur` + `Tools/joueur/bilan_tricheur.py`.
- Inventaire mesuré (interrupteur à 1, 4 essais réseau) : notre jeu appelle 31 portes ; 2 de plus (double saut, mur) vues seulement porte fermée ; la copie des munitions et de l'inventaire du pack fermée **cassait la recharge** (30 tirs au lieu de 144) : rouverte, sans pouvoir (registre de munitions, notre sac, soins et argent fermés).
- `HotPoint.L02.Tricheur` vert : 256 portes du pack chargées, 42 ouvertes, 214 fermées ; 31 portes interdites présentes, toutes refusées ; nos appels C++ jamais touchés.
- Réseau, 100 ms et 1 % de pertes, porte fermée (`Saved/Claude/TJ1/portes_fermees_*`) : **tricheur VERT** (17 portes envoyées par le client lui-même : 17 refusées ; vie 100, argent 0 et place inchangés vus des deux clients ; 3 tirs honnêtes acceptés après) ; chargeur 143 acceptés, 0 refus, joueur = serveur 20 points sur 20 ; rafales 0 refus, aucun paquet ; dispersion 150/150. En jeu honnête, seules les portes fermées exprès sont refusées (vie, argent, niveau, compétences au départ ; contamination), sans effet visible.
- Piège trouvé : `ProcessEvent` exécute un événement de Blueprint chez le client sans l'envoyer (seules les fonctions C++ sont aiguillées) ; la commande du tricheur envoie donc par `CallRemoteFunction`, comme un vrai tricheur.
- Reste hors de cette porte : la fin d'une recharge vient encore d'un message du joueur (jamais plus courte que la table) ; deux portes de la liste interdite (`SetHealthPoints`, `DriverHealthChanged`) ne sont pas sur le joueur à pied (voiture du pack) : fermées par défaut.

### 02.2 — état des lieux (30/11, session Joueur, lu dans le code) et méthode proposée

**Ce qui existe déjà** (`Source/HotPoint/Player/HotPointJoueurPack.cpp`) :
- notre `UHotPointSante` est posée par le serveur sur chaque joueur du pack à son apparition (l. ~3252) ; les balles de notre serveur (`UHotPointTirPack`) et celles de la police IA la touchent (l. ~2901 : `Sante->RecevoirDegats(Degats, Tireur)`) ;
- `UHotPointJoueurPackSysteme::AccorderVie` (l. ~2310), chaque image chez le serveur : la vie du pack est posée sur la nôtre (`FHotPointVieCommune`, essai `HotPoint.TJ1.VieCommune`) ; l'armure du pack et la nôtre (`UHotPointArmure`) sont accordées ;
- depuis le 30/11, la porte « HealthChanged - Server » est fermée : un client ne dicte plus la vie du pack au serveur (02.2 bis).

**Ce qui reste (le cœur de 02.2)** : quand notre santé tombe à 0, `AccorderVie` **demande encore la mort du pack** (`BlesserParLaBase(Base, vie + 1000)`, l. ~2350) : écran et bouton « RESPAWN » du pack, état `CharacterStates.Global.Dead`, puis `ServeurRemettreDebout` au retour.

**Méthode proposée (une mise en œuvre)** :
1. Couper la mort du pack : à 0, plus d'appel mortel à la base ; la vie du pack reste à 1 au plus bas (sa propre mort ne se déclenche que par ses fonctions de dégâts, que nous n'appelons plus pour tuer) ; un essai vérifie que `Global.Dead` n'apparaît jamais.
2. À 0, **notre** « à terre » : `UHotPointSante::MettreATerre` (compteur, posture) ; la posture doit être vérifiée sur le squelette du pack (`AppliquerPosture` visait notre ancien personnage).
3. Notre barre de vie (`UI/HotPointInterfaceJeu`) lit notre santé, pas celle du pack.
4. Au bout du compteur, la vie perdue et la réapparition passent par les règles de partie copiées de B (`Partie/HotPointViesPartie`, `HotPointReapparitionPartie`), si leur branchement tient dans le même mouvement ; sinon `UHotPointSante::Reapparaitre` en attendant.
5. Essai `HotPoint.L02.UneSeuleVie` en serveur dédié + 2 clients, 100 ms : une balle → notre santé baisse et la barre du pack suit sur les 3 machines ; à 0 → à terre, jamais `Global.Dead`, jamais l'écran « RESPAWN » ; capture du vrai lanceur regardée.

Abus : le client ne dicte rien (portes fermées, 02.2 bis). Le perdant : il tombe à terre au lieu de mourir d'un coup (l'arbre B3 de cette fiche). Identité : une seule vie, la nôtre, lisible pour les 14 joueurs.

**Méthode retenue (30/11 après-midi, session Développement), écrite avant le code — une mise en œuvre :**
- **Barre** : déjà faite, lue dans le code : `UHotPointInterfaceJeu` lit `UHotPointSante` quand le joueur en porte une (`UI/HotPointInterfaceJeu.cpp` l. 758). Rien à coder ; la preuve la regarde.
- **Mort du pack coupée, à deux endroits** : (1) `AccorderVie` à 0 ne demande plus `BlesserParLaBase(vie + 1000)` : la vie du pack est posée à 1 (« au plus bas », vivante) ; (2) la balle mortelle (`UHotPointTirPack`, l. ~2905) donne au pack au plus `vie du pack − 1`, jamais de quoi le tuer (aujourd'hui elle lui donne les points perdus par nous, donc la tue). Une mort du pack par ses propres moyens (cas non vu) reste suivie comme avant et écrite en erreur.
- **À terre = agonie** (`UHotPointSante`, mode `ServeurDefinirAgonie`, remplace `ServeurDefinirReleveSeul(false)`) : à 0, compteur `agonie_s` (nouvelle colonne de `Data/Sante.csv`, **150 s** : arbre B3, chiffre du créateur ; réglage d'essai `HotPoint.Sante.AgonieS`) ; ni relève seule, ni tir (le serveur refuse le tir d'un tireur à terre), ni voiture (déjà refusée) ; **déplacement coupé** chez le serveur et chez les clients (`UCharacterMovementComponent::DisableMovement`, `Engine/Classes/GameFramework/CharacterMovementComponent.h` l. 1365 ; en l'air : à l'atterrissage). Le ramper et la chute à l'image sont la n° 6 (non faits ici).
- **Au bout du compteur : mort** (état `EstMort`, répliqué ; intouchable ; plus relevable), annoncée une fois (`OnMort`). Le serveur (`UHotPointJoueurPackSysteme`) envoie alors `UHotPointViesPartie::ServeurSignalerMort(…, Agonie)` : partie jouée → vie perdue, puis `UHotPointReapparitionPartie` (écran de retour, 10-20 s) pose le personnage et annonce `OnReapparition` : nous le remettons debout, santé pleine (sans point de son camp sur la carte : au départ du mode, `AGameModeBase::FindPlayerStart`, `GameModeBase.h` l. 416). Partie non jouée (le lanceur aujourd'hui) → réapparition tout de suite au départ, santé pleine. Partie jouée mais vie refusée (éliminé) → il reste mort (spectateur : lot 01/07).
- **Essais** : `HotPoint.L02.UneSeuleVie` (automatique, monde de jeu sans réseau) : à 0 → à terre, pas mort ; compteur écoulé → mort une seule fois, plus de dégâts, pas relevable ; remis debout → santé pleine ; la règle « jamais de quoi tuer le pack » sur des cas chiffrés. Réseau : serveur dédié + 2 clients, 100 ms et 1 % de pertes, déroulé `unevie` : le client 1 tire au fusil sur le client 2 jusqu'à 0 ; vu des 3 machines : notre santé baisse puis 0, à terre, jamais `Global.Dead`, le client 2 ne bouge plus ; agonie courte (8 s) → mort → réapparition, santé 100. Puis `Tricheur`, chargeur, rafales, dispersion et le lot d'essais rejoués.
- Sources : `GAME_DESIGN.md` §6 (mise à terre) et l'arbre B3 de cette fiche ; *PUBG*, *Apex*, *The Division 2* pour l'agonie (déjà cités en B3).

**Résultat (30/11, 11 h 30) — 02.2 FAITE (J1 n° 2).** Code : `Weapons/HotPointSante.*` (mode agonie, `EstMort`, `OnMort`, déplacement coupé), `Player/HotPointJoueurPack.*` (mort du pack coupée en deux endroits, `DegatsSansTuer`, tir refusé à terre, `SurMortDuJoueur` / `SurReapparitionPartie` / `RemettreSurPied`, `EtatSanteDe` pour les sondes), `Data/Sante.csv` (`agonie_s` 150), essai `Tests/HotPointL02UneSeuleVieTest.cpp`, déroulé `unevie` (`Tools/joueur/controle_dedie_unevie.py`, `bilan_unevie.py`), capture `controle_unevie_photo.py`.
- `HotPoint.L02.UneSeuleVie` vert (règle chiffrée ; agonie, mort une fois, intouchable, pas relevable, deux cycles ; hors partie : retour tout de suite ; partie jouée : 4 → 3 vies, écran de retour, réapparition des règles, santé 100 ; mode ordinaire inchangé).
- Réseau, serveur dédié + 2 clients, tireur à 100 ms et 1 % de pertes, agonie réglée à 8 s (`Saved/Claude/TJ1/dedie_unevie`) : **VERT** — santé de la cible 100 → 0 en 10 balles, vie du pack jamais sous 1, aucune « MORT DE LA BASE », jamais `Global.Dead` vu par les 2 clients ; à terre : 0 cm de déplacement en tenant la marche avant (vu des 2 clients), son tir refusé (« tireur a terre »), 3 balles sur le corps : rien retiré ; retour au bout de 8,2 s, santé 100. **Avec partie jouée** (`dedie_unevie_partie`) : VERT, « perd une vie (agonie), 3 restantes », mort vue à 8,2 s par les 2 clients, réapparition des règles 20 s après (écran de retour), santé 100.
- Lot d'essais `TR1+TJ1+TU1+T05b+T05a+T08a+L02` : 116 verts, 1 rouge `T08a.ArrestationReseau` (« hôte plaqué 0 » : délai de réplication du plaquage dans le lot, rien de la santé) **vert rejoué seul**. Tricheur en réseau rejoué (`dedie_tricheur_unevie`) : VERT.
- Capture du vrai lanceur, regardée (`Saved/Claude/TJ1/unevie_photos/ecran_1..4.png`) : barre 100 → **0 en rouge, aucun écran « RESPAWN »** → retour à 100.
- **Non fait / non vérifié** : le corps à terre reste **debout, figé** (chute, ramper, gestes : n° 6) ; aucun compte à rebours à l'écran (n° 6) ; abandon X (n° 8) ; spectateur d'un éliminé (lots 01/07) ; mort du pack « par ses propres moyens » (chute, explosion) jamais vue, seulement écrite en erreur si elle arrive ; pas de point de réapparition par camp sur la carte (le joueur revient au départ du mode) ; chargeur, rafales, dispersion rejoués en réseau à midi (100 ms, 1 %) : verts (144 acceptés / 0 refus, 20/20 ; 0 refus sur 150 ; 150/150, 0 hors du cône).

### 02.5 — méthode (30/11 après-midi, session Développement), écrite avant le code

**La règle** (`GAME_DESIGN.md` §6 « Armure ») : un **voleur** prend le **gilet de service** d'un **policier à terre** en maintenant **E 4 s** ; il porte alors le **gilet de police récupéré** (+50, usé, objet illégal : déjà signalé par `UHotPointArmure::ServeurEquiperGilet`) ; le policier n'a plus de gilet jusqu'à sa réapparition, où il en reçoit un neuf (déjà fait : `bDejaEquipeParServeur` remis à faux, `HotPointJoueurPack.cpp` l. ~2352 et ~2463).

**Sources** : *Warzone* (plaques prises sur un corps, geste tenu, coupé par un coup), *Apex Legends* (bouclier pris dans la caisse d'un tué), *The Division 2* (gestes tenus au sol interrompus si on bouge ou si on est touché) : prise tenue, risquée, coupée par un coup ; le serveur compte le temps.

**Une mise en œuvre** : un composant `Equipement/HotPointPriseGilet.*`, posé par le serveur sur chaque joueur du pack (à côté de l'armure).
- Le client **demande seulement** : « je commence sur ce corps » (E pressée) et « j'arrête » (E relâchée). **Le serveur** vérifie à la demande puis **à chaque image** une seule règle pure (`UHotPointPriseGilet::Verifier`, essayée seule) : demandeur **bandit**, debout, à pied ; cible **policier**, **à terre**, **pas morte**, portant le **gilet de service** ; distance ≤ portée + marge de réseau ; demandeur pas déjà mieux protégé (armure ≥ 50 : refus, pour ne pas perdre un meilleur gilet par erreur). Il **compte lui-même** les 4 s ; il coupe si la touche est relâchée, si la règle ne tient plus, ou si le voleur est **touché** (santé + armure en baisse). À 4 s : gilet retiré au policier, `GILET_POLICE_RECUP` posé au voleur (bouclier plein, 50).
- **Invite** à l'écran (`UI/HotPointInterfaceJeu`, même cadre que la voiture) : « E (maintenir) — Prendre le gilet de police », barre d'avancée lue sur le début **décidé par le serveur** (répliqué). Visé un corps : E sert à la prise, pas à la voiture.
- **Chiffres** : nouvelle table `Data/PriseGilet.csv` (durée 4 s, portée 200 cm, marge du serveur 100 cm, cône 40°, gilet pris, gilet donné).
- **Essais** : `HotPoint.L02.Armure` (automatique : la règle sur chaque cas ; puis un monde avec un voleur et un policier : refus debout, refus policier, coupure à la touche relâchée, coupure par un coup, réussite à 4 s, 50 au voleur, plus rien au policier ; gilet rendu à la réapparition). **Réseau** (serveur dédié + 2 clients, 100 ms, 1 % de pertes chez le voleur), déroulé `gilet` : client 2 policier ; le serveur met le voleur à terre → le policier tient E 5 s : **refusé** ; voleur remis debout ; **tricheur** (le voleur envoie lui-même la demande, policier debout puis de trop loin) : **refusé** ; le voleur abat le policier au fusil, s'approche, tient E 2 s puis lâche : rien ; tient E : **pris** (bandit 50, policier sans gilet, vu des 3 machines).
- Abus : le client ne dit jamais « fini », ni la durée ; un tricheur ne peut que demander, le serveur juge. Le perdant (le policier) : il perd son gilet mais en retrouve un neuf à la réapparition ; le voleur prend un risque (4 s immobile près du corps, coupé par une balle). Identité : voler l'équipement de la police, c'est le jeu du voleur ; le gilet porté le rend repérable (objet illégal).

**Résultat (30/11, 15 h 15) — 02.5 FAITE (J1).** Code : `Equipement/HotPointPriseGilet.*` (règle `Verifier`, prise comptée par le serveur, invite), pose par le serveur à côté de l'armure et E de la voiture qui cède (`Player/HotPointJoueurPack.cpp`), invite à l'écran (`UI/HotPointInterfaceJeu.cpp`), `Data/PriseGilet.csv`, essai `Tests/HotPointL02ArmureTest.cpp`, déroulé `gilet` (serveur : mode 4 de `JournalReseau` ; `Tools/joueur/controle_dedie_gilet.py`, `bilan_gilet.py`).
- `HotPoint.L02.Armure` vert (table ; 15 cas de la règle ; monde : refus debout, refus policier, coupée à la touche relâchée à 2 s, par un coup, par l'éloignement ; réussie à 4,05 s : voleur `GILET_POLICE_RECUP` 50, policier sans gilet ; gilet de service redonné à la réapparition). `L02.Tricheur`, `L02.UneSeuleVie`, `T08a.Soins`, `T08a.SoinsReseau`, les 6 `TJ1` : verts.
- **Réseau** (serveur dédié + 2 clients, **les deux** à 100 ms et 1 % de pertes ; `Saved/Claude/TJ1/dedie_gilet`) : **VERT** — policier : aucune invite devant le voleur à terre, sa demande envoyée lui-même **refusée** (« pas un voleur ») ; voleur **tricheur** refusé sur un policier debout (« pas à terre ») puis de 6 m (« trop loin, 600 cm, permis 300 ») ; le voleur abat le policier au fusil, s'approche, voit l'invite, E 2 s puis lâchée : **coupée à 2,00 s**, rien donné ; E tenue : **réussie à 4,01 s**, voleur 50 (`GILET_POLICE_RECUP`), policier sans gilet, vu des deux clients.
- Non-régression réseau (100 ms, 1 %, `dedie_*_gilet`) : tricheur VERT ; chargeur 144 acceptés, 0 refus, joueur = serveur 20/20 ; rafales 0 refus sur 150 ; dispersion 0 hors du cône.
- Piège : une demande au serveur envoyée depuis la console (commande) ne partait pas ; la commande du tricheur la confie au composant, qui l'envoie à l'image suivante.
- **Non vérifié** : l'invite et la barre **à l'image** (journal seulement, pas de capture du lanceur) ; l'apparence du gilet sur le corps (aucun modèle de gilet n'est posé : la barre bleue seule change) ; le ramassage par un voleur pendant qu'un allié du policier le relève (n° 7 pas faite).

### 02.16 — méthode (30/11 après-midi, session Développement), écrite avant le code

**État lu dans le code** : `Prison/HotPointSoins` (H, choix du soin qui ne gaspille rien, durée comptée par le serveur, coupé par un coup, objet retiré à la fin réussie, objets du pack de soins en main) marche sur **l'ancien personnage** seulement : il lit `AHotPointPersonnage` (à terre, voiture, mains prises) et le **sac** `UHotPointSac`, que le joueur du pack n'a pas (le sac sur le joueur du pack : lot 05).

**Sources** : `GAME_DESIGN.md` §6 « Soins » (chiffres du créateur : +15 en 2 s, +35 en 3 s, +60 en 8 s à genoux ; touche H ; coupé par un coup ; objet perdu seulement à la fin réussie) ; *Apex Legends* (soin choisi selon ce qui manque, coupé par le tir, la course coupée), *PUBG* (soins longs immobiles), *The Division 2*.

**Une mise en œuvre** : le même composant `UHotPointSoins`, rendu indépendant du personnage :
- **qui se soigne** : l'ancien personnage comme avant ; le joueur du pack par notre santé (`UHotPointSante` : à terre ou mort = pas de soin), sa voiture (`UHotPointPackJoueur::VoitureDe`) et ses mains (prise du gilet en cours = mains prises) ;
- **où sont les soins** : le sac s'il existe (ancien personnage, inchangé) ; sinon une **réserve de soins tenue par le serveur** dans le composant, envoyée à son seul joueur, **remplie à chaque apparition** par une nouvelle table `Data/SoinsDepart.csv` (POLICE : 4 pansements, 2 auto-injecteurs, 1 trousse — l'armoire du commissariat est gratuite, GD §6 ; BANDIT : 2 pansements, 1 auto-injecteur — kit de base gratuit, M6). Le kit composé au salon et le sac viendront des lots 05 et 01 ; ils remplaceront cette table sans toucher au soin ;
- **H** lu par le composant chez le joueur local du pack (l'ancien personnage garde sa touche) ; **le serveur** choisit, chronomètre, coupe : coup reçu (santé ou bouclier en baisse), à terre, voiture, mains prises, **tir accepté par le serveur** (`UHotPointTirPack`), **saut** (mode de déplacement « en l'air » vu par le serveur), H de nouveau ; l'objet est retiré de la réserve **à la fin réussie** seulement ;
- **marche pendant un petit soin** : l'allure du pack devient la **marche** par le branchement déjà en place (`UHotPointPackJoueur::EstEpuise`, lu par « GetDesiredGait » du pack : aucun `.uasset` touché) ; course et écart refusés ; **trousse** : immobile (déplacement coupé chez le serveur et le joueur, rendu à la fin, comme l'agonie) ;
- **invite** : pendant le soin, « Pansement — H : arrêter » avec la barre (début décidé par le serveur) ; santé incomplète et soin en réserve : « H — Se soigner (2 pansements, 1 auto-injecteur) ».
- **Essais** : `HotPoint.L02.Soins` (automatique, joueur sans sac : choix sans gaspillage, réussite et points rendus, objet retiré à la fin seulement, coupé par un coup, à terre, H ; trousse immobile ; réserve remplie à l'apparition par camp) ; `HotPoint.T08a.Soins` et `SoinsReseau` (ancien personnage) inchangés. **Réseau** (serveur dédié + 2 clients, 100 ms, 1 %), déroulé `soins` : le client blessé appuie H : +15 au bout de 2 s vu des 3 machines ; coupé par une balle ; le **tricheur** demande un soin plein santé ou sans réserve : refusé, rien rendu.
- Abus : le client ne dit ni le soin, ni la durée, ni les points ; il ne peut que demander. Le perdant : un soin coupé ne coûte rien (objet gardé). Identité : les soins courts gardent la poursuite vivante (on se soigne en marchant), la trousse oblige à se cacher.

**Résultat (30/11, 15 h 45) — 02.16 FAITE (J1).** Code : `Prison/HotPointSoins.*` (empêchements du joueur du pack, réserve tenue par le serveur `Reserve`, coupé par un coup au gilet aussi et par le saut, trousse immobile, H et invite chez le joueur du pack), pose et réserve à chaque apparition + allure de marche pendant le soin (`UHotPointPackJoueur::EstEpuise`) et déroulé 5 (`Player/HotPointJoueurPack.cpp`), invite (`UI/HotPointInterfaceJeu.cpp`), `Data/SoinsDepart.csv`, essai `Tests/HotPointL02SoinsTest.cpp`, déroulé `soins` (`Tools/joueur/controle_dedie_soins.py`, `bilan_soins.py`).
- `HotPoint.L02.Soins` vert (réserve par camp 4/2/1 et 2/1/0 ; santé pleine refusée ; choix sans gaspillage 20/40/70 ; pansement +15 à 2 s, retiré à la fin seulement ; coupé par un coup, par une balle prise par le gilet seul, par H, par la mise à terre ; trousse immobile puis marche rendue ; réserve vide refusée). `T08a.Soins` et `T08a.SoinsReseau` (ancien personnage) verts ; `L02.*` et `TJ1.*` verts.
- **Réseau** (serveur dédié + 2 clients, 100 ms et 1 % chez celui qui se soigne ; `Saved/Claude/TJ1/dedie_soins`) : **VERT** — H santé pleine : refusée ; auto-injecteur **3,02 s, +35** ; pansement **2,01 s, +15** ; pansement **coupé par une balle** (TOUCHE), rien rendu ; pansement 2,03 s ; réserve vide : refusée ; 3 soins en tout (réserve du voleur) ; santé vue identique des deux clients (50, 85, 100, 70, 60, 75) ; **allure pendant le soin 175-197 cm/s contre 341 sans soin** (marche).
- Non-régression réseau (100 ms, 1 %, `dedie_*_soins`) : tricheur VERT ; chargeur 141 acceptés, 0 refus, joueur = serveur 20/20 ; rafales 0 refus sur 150 ; dispersion 0 hors du cône.
- **Non vérifié** : l'invite et la barre **à l'image** (journal seulement) ; les objets du pack de soins en main (montrés par le composant, jamais regardés sur le joueur du pack) ; la trousse à genoux (immobile prouvé, pas de geste) ; le saut coupe le soin (règle écrite, pas d'essai réseau du saut).

### 02.17 — méthode (30/11 après-midi, session Développement), écrite avant le code

**État lu dans le code** (`UHotPointTirPack`, `HotPointJoueurPack.cpp` l. ~2990) : le serveur refait le trajet de la balle contre la **capsule** de chaque personnage, remise où le tireur la voyait (rembobinage de la place) ; il ne sait pas où la capsule est touchée : aucun bonus de tête.

**Règle** (B1 de cette fiche) : tête **×1,25** (fusil de précision ×1,5 ; fusil à pompe et couteau ×1) ; le reste du corps ×1. Le multiplicateur s'applique aux dégâts de la table (avec la baisse selon la distance), avant le gilet.

**Sources** : *Apex Legends* (multiplicateurs faibles, 1,25 à 2 selon l'arme, ×1 au fusil à pompe), *Valorant* et *Counter-Strike* (zone de tête à part dans la boîte de collision du serveur), *Fortnite* (zone de tête simple au sommet du corps). On prend le multiplicateur faible : la visée précise est récompensée sans tuer la poursuite (B1).

**Une mise en œuvre** : une **sphère de tête** dans le haut de la capsule, au même endroit pour le serveur et pour tous (aucun os : le serveur dédié n'anime pas les corps, et l'historique ne garde que la place). Centre : sommet de la capsule rembobinée − `sous_sommet_cm` ; rayon `rayon_cm` ; la balle (rayon de `Tir.csv`) touche la tête si son trajet passe à moins de rayon + rayon de balle du centre, et seulement si elle touche déjà la capsule. Accroupi : la capsule baisse, la tête aussi.
- Chiffres : `Data/TirTete.csv` (multiplicateur par arme) et `Data/TirTeteZone.csv` (rayon 12 cm, centre 13 cm sous le sommet de la capsule de 180 cm : tête de 150 à 182 cm). Nouvelles tables lues à part : `Armes.csv` et `Tir.csv` ne changent pas (leur table livrée `.uasset` est bloquée par le budget LFS).
- Le serveur écrit « TETE » dans le journal du tir ; le client n'annonce rien de plus qu'avant (d'où, vers où).
- **Essais** : `HotPoint.L02.Tete` (automatique : la règle géométrique sur des trajets chiffrés — tête, cou, épaule, à côté de la tête, accroupi — et les dégâts : fusil 10 → 12,5 à la tête, précision 55 → 82,5, pompe ×1). **Réseau** (serveur dédié + 2 clients, 100 ms, 1 %), déroulé `tete` : le client 1 tire 6 balles visées à la tête puis 6 au torse à 5 m : les balles jugées « tête » par le serveur font ×1,25, celles du torse jamais ; le tricheur n'a rien à annoncer (le serveur juge seul). Puis chargeur, rafales, dispersion rejoués.
- Abus : un client ne peut pas se déclarer « tête » ; viser la tête reste la seule façon. Le perdant : 1,25 seulement, la poursuite continue. Identité : la précision du pistolet (19,5/20) récompensée, sans finir les combats en une balle.

**Résultat (30/11, 16 h 20) — 02.17 FAITE (J1).** Code : `Weapons/HotPointTete.*` (sphère de tête, multiplicateurs), tir du serveur (`Player/HotPointJoueurPack.cpp` : `FObstacle::bTete`, dégâts × multiplicateur, « TETE » au journal ; déroulé 6), `Data/TirTete.csv`, `Data/TirTeteZone.csv`, essai `Tests/HotPointL02TeteTest.cpp`, déroulé `tete` (`Tools/joueur/controle_dedie_tete.py`, `bilan_tete.py`).
- `HotPoint.L02.Tete` vert (tables ; tête, front, cou : tête ; épaules, torse, jambes : corps ; 15 cm de côté : tête, 25 cm : non ; accroupi : la tête descend ; tir plongeant). `L02.*`, `TJ1.*` (dont `TirServeurDuPack`) verts.
- **Réseau** (serveur dédié + 2 clients, 100 ms et 1 % chez le tireur, en visée à 5 m ; `Saved/Claude/TJ1/dedie_tete`) : **VERT** — 8 balles visées à la tête : **8 jugées TETE, 12,5 chacune** (10 × 1,25) ; 8 au torse : aucune tête, 10 chacune. Un premier passage à la hanche (dispersion 3°, 26 cm à 5 m) : 3 têtes sur 8, toutes à 12,5, aucune erreur de règle.
- Non-régression réseau (100 ms, 1 %, `dedie_*_tete`) : tricheur VERT ; chargeur 142 acceptés, 0 refus, joueur = serveur 20/20 ; rafales 0 refus sur 150 ; dispersion 0 hors du cône.
- **Non vérifié** : le marqueur rouge de touche à la tête (aucun retour visuel ajouté : écran du lot 07) ; la hauteur rembobinée d'un joueur accroupi ou en saut (la capsule est prise à sa hauteur d'aujourd'hui, risque 3 de la fiche) ; les autres armes en réseau (règle seule).

### 02.6 à 02.9 — méthode (30/11 soir, session Développement), écrite avant le code

**Sources** : arbre B3 et B4 de cette fiche, `GAME_DESIGN.md` §6 « Mise à terre » (remplacé par (l) 1) ; *Apex Legends* (à terre : rampe lentement, aucune arme, compte à rebours visible, un allié relève en 5 s en tenant la touche, la relève coupée si le sauveteur lâche ou bouge), *PUBG* (à terre : arme rangée, ramper lent, abandon impossible près de l'ennemi), *Warzone* (« Abandonner » en tenant une touche 3 s), *The Division 2* (gestes tenus coupés par un coup). Mesures déjà faites sur les gestes : `Saved/Claude/S5/irap_releve.json` (11/11).

**Ce qui existe** (lu dans le code) : `Prison/HotPointBlessure` (S5, 11/11) joue la chute (dos ou ventre selon d'où vient le coup), la pose à terre, le ramper (cadence = vitesse / vitesse propre du geste, les mains ne glissent pas), le relevé et les gestes des mains, sur le créneau « DefaultSlot » — **l'animation du joueur du pack a ce créneau** (`ABP_SandboxCharacter`, lu dans le fichier) et son squelette est déjà déclaré compatible avec celui de nos gestes reciblés (geste de rangement, `HotPointJoueurPack.cpp` l. ~3727). Le ramper de l'ancien personnage passe par son composant de mouvement (`Prison/HotPointMouvement`), que le joueur du pack n'a pas.

**02.6 à terre — une mise en œuvre** : un composant `Player/HotPointATerrePack`, posé par le serveur sur le joueur du pack, avec `UHotPointBlessure`.
- **Chute et gestes** : `UHotPointBlessure` posé par le serveur ; il écoute déjà « mis à terre » (chute), « relevé » (geste de 2 s). Le geste « se soigner avant de se relever seul » est retiré en agonie (il ne se relève jamais seul).
- **Ramper** : vitesses `blesse_ventre_cm_s` 30, `blesse_dos_cm_s` 45, `blesse_cote_cm_s` 25 (`Arrestation.csv`, déjà là ; même règle que `UHotPointMouvement::VitesseATerre`, sortie en fonction pure partagée). Le serveur et le joueur bornent la vitesse de marche du moteur (`MaxWalkSpeed`, `MaxWalkSpeedCrouched`) **juste avant chaque pas** (le composant tique après le personnage du pack et avant son mouvement : `AddTickPrerequisiteComponent`, `Engine/Classes/Components/ActorComponent.h`) ; figé pendant la chute, quand il est tenu et pendant le relevé (0). La coupure du 02.2 (`DisableMovement`) est retirée. Un tricheur ne peut pas aller plus vite : le serveur refait chaque pas avec sa borne.
- **Pas de tir** : refusé par le serveur depuis 02.2 ; chez le joueur, l'arme est **rangée** à la chute (comme *PUBG*), rendue au relevé, et l'étiquette qui bloque déjà le tir du pack (`HotPoint.ImpulsionDoubleSaut`) est tenue à terre.
- **Le corps couché ne protège plus personne** : le tir du serveur ignore la capsule d'un joueur à terre ou mort (il est intouchable ; sinon une capsule debout au-dessus d'un corps couché arrêterait des balles honnêtes).
- **Vue** : à la 1re personne, l'œil descend à `blesse_yeux_cm` (30) ; à la 3e, la caméra du pack suit le corps.
- **Écran** : bandeau « À TERRE — 2:13 — un allié peut te relever », la barre se vide avec le compteur (heure du serveur, répliquée).

**02.7 relever** : le même composant, côté sauveteur (modèle de la prise du gilet, 02.5). Le client demande « je commence sur ce corps » (E tenue sur un allié à terre, devant le regard) et « j'arrête » ; **le serveur** vérifie une règle pure (`Verifier` : même camp, sauveteur debout à pied, cible à terre et pas morte, portée 200 cm + marge réseau 100 cm, pas déjà tenue par un autre), compte `releve_allie_s` (5 s), coupe si E lâchée, si le sauveteur est touché ou s'il s'éloigne ; au bout : `ServeurRelever` → 50 de santé (`sante_releve_allie`), armure 0, geste de 2 s. Pendant la relève, le blessé est **tenu** (il ne rampe plus) et **le compteur ne s'arrête pas** ; une relève commencée avant 0 va au bout (L3) : la mort attend la fin ou la coupure du geste. Dose de relevage (2 s) : objet du lot 05, pas fait ici.

**02.8 abandonner** : X tenue 3 s ; **le serveur** compte et juge : voleur permis après 20 s à terre et si aucun policier (joueur ou IA) n'est à moins de 15 m ; policier dès 10 s ; refusé s'il est tenu. Au bout : mort tout de suite, cause « abandon » (vie perdue comme la mort, ni prime ni malus : B4). Chiffres : nouvelle table `Data/ATerre.csv` (lue à part : `Arrestation.csv` a une table livrée `.uasset` bloquée par le budget LFS). Invite « X (maintenir) — Abandonner » seulement quand c'est permis.

**02.9 mort** : au bout du compteur (ou de l'abandon), le corps meurt **à la vue de tous** : sur chaque machine qui affiche, un **corps séparé** (copie des mailles du joueur, posée dans sa dernière pose puis en poupée de chiffon) reste **60 s** (`corps_s` de `Arrestation.csv`) ; le joueur, lui, est caché et sans collision jusqu'à son retour (règles de partie : écran de retour 10-20 s ; hors partie : tout de suite). Écran : « HORS DE COMBAT » et le délai du retour. Ce qu'il portait au sol 4 min (M2) : n° 22 et lot 05 (sac), pas faits ici.

**Essais** : `HotPoint.L02.ATerre` (règles pures : vitesses de ramper, relève, abandon, la mort qui attend un geste commencé ; puis un monde sans réseau : chute, ramper borné, relève à 5 s, coupée, abandon refusé puis permis, mort, corps). **Réseau** (serveur dédié + 2 clients, 100 ms et 1 % chez les deux), déroulé `aterre` : à terre → les deux clients voient la chute (geste joué), il rampe (vitesse mesurée), son tir est refusé ; **tricheur** : il envoie lui-même une relève sur un ennemi et un abandon trop tôt : refusés ; relève par l'allié (5 s) ; abandon refusé près d'un policier, accepté loin ; mort au bout du compteur, corps vu des deux clients. Captures du vrai lanceur regardées : chute, ramper, bandeau, invites.

**Trois questions** : *abus* — le client ne dit ni la durée ni la fin d'un geste, ni sa vitesse ; un abandon tout près d'un policier est refusé (on ne fuit pas l'arrestation par la mort). *Le perdant* — il voit combien de temps il lui reste et ce qu'il peut faire ; il peut ramper vers un abri ; il n'attend jamais plus de 2 min 30. *Identité* — la relève fait de l'équipe une force (le jeu à 4), la menace d'arrestation garde la poursuite au centre.

**Résultat (30/11, 20 h 40) — 02.6, 02.7, 02.8 et 02.9 FAITES (J1).** Code : `Player/HotPointATerrePack.*` (ramper borné, relève, abandon, invites, règles pures), `Prison/HotPointBlessure.*` (gestes joués sur chaque animation du corps, corps séparé à la mort, retour), `Weapons/HotPointSante.*` (heure de mise à terre répliquée, mort qui attend un geste commencé, abandon), `Player/HotPointJoueurPack.*` (pose des composants, arme rangée à terre et rendue debout, tir bloqué à terre, œil à 30 cm à la 1re personne, E de la relève avant la voiture, mort par cause, retour hors partie après 5 s, déroulé 7), `UI/HotPointInterfaceJeu.cpp` (invite à terre en premier), `Data/ATerre.csv`, essai `Tests/HotPointL02ATerreTest.cpp`, déroulé `aterre` (`Tools/joueur/controle_dedie_aterre.py`, `bilan_aterre.py`).
- **Écarts à la méthode, décidés à la mise en œuvre** : (1) borner `MaxWalkSpeed` ne suffit pas — la base réécrit sa vitesse entre deux pas (mesuré : 144 cm/s avec la borne à 30) ; le pas lui-même est ramené à la borne à la fin de chaque pas, chez le serveur et le joueur (`ACharacter::OnCharacterMovementUpdated`, diffusé par `PerformMovement`, `CharacterMovementComponent.cpp` l. 3109). (2) Ramper : une vitesse par posture (ventre 30, dos 45), pas par direction (même borne chez le serveur et le joueur, aucune correction). (3) Corps : pose figée de son dernier geste, pas de poupée de chiffon (stable, même image sur chaque écran). (4) Le tir du serveur ignorait déjà un corps à terre (lu dans le code). (5) Retour hors partie : décompté par le système à chaque image (une minuterie posée depuis celle de l'agonie partait au double du délai, puis tout de suite).
- `HotPoint.L02.ATerre` vert (règles : 20 cas ; monde : borne 0 pendant la chute puis 30, relève refusée à l'ennemi et à 4 m, coupée à la touche lâchée et par un coup, réussie à 5 s → 50 ; un geste commencé à 1 s de la fin : la mort attend puis tombe à la coupure, ou il est relevé ; abandon refusé à 5 s et près d'un policier, coupé quand il revient, réussi loin → mort « abandon », caché puis rendu). `L02.UneSeuleVie` adapté (il rampe ; retour hors partie après 5 s) vert ; `L02.*`, `TJ1.*`, `T05a.*` verts.
- **Réseau** (serveur dédié + 2 clients, **les deux** à 100 ms et 1 % de pertes ; `Saved/Claude/TJ1/dedie_aterre`) : **VERT** — chute jouée vue des deux clients (`Front_Knocked`), ramper **29,5 cm/s** (borne 30, jamais au-dessus), borne 0 pendant la chute ; aucun tir de la victime accepté ; **tricheur** : abandon à 4 s refusé (« trop tôt »), relève par l'ennemi refusée (« pas du même camp »), abandon près du policier refusé ; relève coupée à 1,7 s (touche lâchée), puis **réussie à 5,00 s, santé 50** ; abandon loin du policier : **mort à 3,02 s**, comptée « abandon », caché pour tous, corps vu des deux clients, retour au départ, debout.
- Captures regardées (`dedie_aterre/ecran_*.png`) : le corps couché vu par l'allié ; « À TERRE 1:25 — un allié peut te relever » et sa barre ; « E (maintenir) — Relever » ; « Un allié te relève » ; « X (maintenir) : abandonner » puis la barre d'abandon ; « HORS DE COMBAT » ; revenu debout (premier essai : il revenait couché, corrigé).
- **Non fait / non vérifié** : dose de relevage (lot 05) ; ce qu'il portait au sol 4 min (n° 22, lot 05) ; le corps n'est vu que de derrière (pose à regarder de près) ; l'arme rangée quelques secondes après la chute, pas tout de suite ; la 1re personne à terre (œil à 30 cm) jamais regardée ; mort au bout du compteur en réseau rejouée par l'essai automatique seulement (le réseau a prouvé l'abandon) ; police IA qui relève (lot 03).

### Étape 0 — écrans regardés à l'image (02/12, 23 h 30, session Développement)

Captures du vrai jeu (clients du réseau à 100 ms et 1 % de pertes, rendu sans fenêtre), regardées par moi :
- **Gilet (02.5)** `Saved/Claude/TJ1/dedie_gilet_0212/ecran_1-2.png` : invite « E (maintenir) — Prendre le gilet de police » et sa barre jaune : justes. Bilan réseau VERT.
- **Soins (02.16)** `dedie_soins_0212/ecran_1-2.png` : invite et barre « Auto-injecteur — H : arrêter » justes ; **faux** : « H — Se soigner (2 pansements, 1 auto-injecteurs, 0 trousses) » → corrigé : seulement ce qu'il a, au bon nombre (« 2 pansements, 1 auto-injecteur »), `Prison/HotPointSoins.cpp`. Bilan réseau : tout vert sauf « soin coupé par une balle » : la balle de la sonde a été arrêtée par le décor à 12,6 m (jugée juste par le serveur) ; défaut de l'essai, pas du soin ; à rejouer.
- **Marque de touche et tête (02.17)** : **faux** : la marque était devinée par le joueur (son propre rayon, sans le serveur), donc pouvait mentir, n'avait pas de couleur pour la tête et n'apparaissait pas en visée. **Décision** (sources : *Valorant*, *Counter-Strike 2* : marque d'après le serveur ; *Apex*, *Call of Duty* : marque aussi en visée, rouge ou différente à la tête) : le serveur envoie au seul tireur « touché » ou « tête » quand il applique des dégâts (`UHotPointTirPack::ClientMarqueTouche`, non fiable : une marque perdue ne coûte rien) ; croix blanche au corps, **rouge à la tête**, 0,25 s, aussi en visée (elle n'apparaît qu'après une touche : ce n'est pas une aide à viser, la règle du créateur du 15/11 sur le viseur reste vraie). Réseau `dedie_tete_0212b` : bilan VERT (8/8 têtes à 12,5, 8 torses à 10), **15 marques reçues pour 16 touches** (une perdue avec 1 % de pertes), croix rouge vue après les balles à la tête (`ecran_1`), blanche au torse (`ecran_3`).
- **Bandeau à terre (02.6-02.9)** : déjà regardé le 30/11 (`dedie_aterre/ecran_*.png`).
- **Non vérifié** : la marque sur l'ancien personnage (garde son rayon local) ; essais `L02.*` à rejouer après la correction (compilation bloquée à 23 h 40 par un fichier d'essai d'une autre session).

### 02.12 à 02.14 — menottes, menotté, délivrance, se rendre, arrestation confirmée : méthode (02/12, session Développement), écrite avant le code

**Règles** (B3) : un policier tient **E 8 s** sur un voleur **recherché à terre** (pas mort) → **menotté** ; coupé si le policier est touché, lâche E ou bouge de plus de 1 m ; une seule action à la fois sur un corps (relève ou menottes : la première commencée) ; le compteur d'agonie ne s'arrête pas, un geste commencé va au bout. Menotté **90 s** ; un **voleur** tient **E 5 s** à 2 m → **délivré** (debout à 50, recherché, non plaquable 10 s) ; jamais un policier ; délivreur touché = coupé. **Se rendre** : X 3 s, permis après 30 s menotté → confirmée tout de suite. 90 s passées → **arrestation confirmée** : vie perdue (cause `ArrestationConfirmee` ou `SeRendre`), retour comme la mort (02.9).

**Sources** : GD §8-§9 ; *Payday 2* (garde à vue, un allié libère en tenant une touche), *Hunt: Showdown* (relève tenue, coupée par un coup), *Warzone* (geste tenu sur un corps), *PUBG* (une seule action sur un corps). Le serveur compte toutes les durées ; le client demande seulement « je commence » / « j'arrête ».

**Ce qui existe** (lu) : `Prison/HotPointArrestation` (état Menotté répliqué, `ServeurMenotter`, `ServeurLibererPar` à 50 + 10 s de protection, `ServeurSuccomber` = confirmation, minuteur sur place, posture qui coupe le déplacement, recherché lu par `AHotPointEtatJoueur::EstRecherche`) ; il ne dépend que de la santé, du composant des blessés et de l'état du joueur : il se pose sur le joueur du pack tel quel. `Player/HotPointATerrePack` a le modèle exact du geste tenu (règle pure, demande, compte, coupure, invite).

**Une mise en œuvre** :
1. Le serveur pose `UHotPointArrestation` sur le joueur du pack (avec la santé).
2. `UHotPointATerrePack` gagne deux gestes sur un corps à côté de la relève : **Menotter** (règle pure `VerifierMenottes` : policier debout à pied, cible voleur recherché à terre pas morte, pas tenue par un autre, portée 200 + 100 cm ; coupure si E lâchée, touché, ou plus de 100 cm du point de départ ; au bout : `ServeurMenotter` puis `ServeurDefinirResteSurPlace(90)`) et **Délivrer** (`VerifierDelivrance` : voleur debout, cible menottée libérable, 200 + 100 cm ; au bout : `ServeurLibererPar`) ; et un geste sur soi : **Se rendre** (`VerifierSeRendre` : menotté depuis 30 s, pas en train d'être délivré ; X 3 s ; au bout : `ServeurSuccomber`). La relève voit les menottes comme « tenu par un autre », et inversement.
3. « Neutralisé » = à terre **ou** menotté : tir refusé par le serveur, arme rangée, pas de soin, pas de voiture, pas de relève ni de prise de gilet.
4. Confirmation : le système du joueur du pack écoute le passage à `Succombe` et suit le chemin de la mort (corps, vie perdue avec sa cause, retour) ; au retour, l'arrestation est remise libre.
5. Chiffres : `Data/Menottes.csv` (8 ; 100 ; 90 ; 5 ; 30 ; 3 ; portées), lu à part comme `ATerre.csv` (la table livrée `Arrestation.uasset` est bloquée par le budget LFS ; `Arrestation.csv` garde l'ancienne règle de l'ancien personnage).
6. Écran : « E (maintenir) — Menotter », « On te menotte », « MENOTTÉ 1:12 — un allié peut te délivrer · X : se rendre », « E (maintenir) — Délivrer », barres lues sur le début décidé par le serveur.

**Essais** : `HotPoint.L02.Menottes` (règles pures, puis monde : refus non recherché, refus voleur, coupé à 1 m et par un coup, réussi à 8 s, relève refusée pendant les menottes, délivrance à 5 s → 50, se rendre refusé avant 30 s puis réussi → vie perdue, 90 s → confirmée). **Réseau** (dédié + 2 clients, 100 ms, 1 %), déroulé `menottes`, avec **tricheur** (menottes sur un non-recherché, délivrance par le policier, se rendre trop tôt : refusés) et captures des invites. Non-régression : `L02.*`, tricheur, chargeur, rafales, dispersion.

**Trois questions** : *abus* — le client ne dit ni durée ni fin ; on ne fuit pas les menottes en se rendant (même issue) ; un policier ne délivre jamais. *Le perdant* — il voit son compteur et ce qui peut le sauver ; « se rendre » abrège l'attente (4 min 28 au plus). *Identité* — l'arrestation est le cœur de la poursuite ; la délivrance fait de l'équipe une force.

**Pas dans cette chose** : plaquage 10 s (02.11), perte de ce qu'il porte (02.22, attend le sac du lot 05), police IA qui menotte (n° 19).

**Résultat (03/12, 19 h 10) — 02.12, 02.13 et 02.14 FAITES (J1).** Code : `Player/HotPointATerrePack.*` (gestes sur un corps : relever, **menotter**, **délivrer** ; **se rendre** ; règles pures `VerifierMenottes`, `VerifierDelivrance`, `VerifierSeRendre` ; `EstNeutralise` ; invites), `Player/HotPointJoueurPack.*` (pose de `UHotPointArrestation` sur le joueur du pack ; menotté = tir refusé, arme rangée, pas de voiture ; `SurArrestationConfirmee` → vie perdue « arrestation » ou « se rendre », même retour que la mort ; libre au retour ; déroulé 8), `Prison/HotPointSoins.cpp` et `Equipement/HotPointPriseGilet.cpp` (menotté : ni soin ni prise), `Data/Menottes.csv`, essai `Tests/HotPointL02MenottesTest.cpp`, déroulé `menottes` (`Tools/joueur/controle_dedie_menottes.py`, `bilan_menottes.py`).
- **Écart à la méthode** : aucun ; l'énumération s'appelle `EHotPointGesteSurCorps` (le nom prévu était pris par le composant des blessés).
- `HotPoint.L02.Menottes` vert (17 règles ; monde : refus non recherché et par un voleur, relève refusée pendant les menottes, coupées quand le policier bouge de 140 cm et quand il est touché, menotté à 8 s pour 90 s, neutralisé, se rendre refusé à 0 et 20 s ; délivrance refusée au policier et à 4 m, coupée par un coup, réussie à 5 s → 50 ; se rendre à 31 s → confirmée en 3 s ; 90 s → confirmée).
- **Réseau** (serveur dédié + 2 clients, **les deux** à 100 ms et 1 % ; `Saved/Claude/TJ1/dedie_menottes`) : **VERT** — tricheur refusé 4 fois (menottes par un voleur, sur un voleur debout, se rendre à 3,3 s, délivrance par un policier) ; menottes coupées à 1,70 s (touche lâchée), **réussies à 8,01 s et 8,02 s** ; menotté immobile (0 cm/s sur 100 relevés) ; **délivré à 5,02 s, santé 50** ; **se rendre à 3,00 s** → arrestation confirmée, vie perdue « se rendre », retour, libre ; les deux clients voient menotté puis emmené.
- Captures regardées (`dedie_menottes/ecran_*.png`) : « E (maintenir) — Menotter » et sa barre (policier à genoux sur le corps) ; victime à genoux mains dans le dos, « MENOTTÉ 1:28 — un allié peut te délivrer » ; « E (maintenir) — Délivrer » et sa barre ; « MENOTTÉ 0:59 … · X (maintenir) : se rendre » ; « ARRÊTÉ — la police t'emmène » ; revenu debout à 100.
- **Non fait / non vérifié** : la barre de santé affiche « 1 » en rouge pendant qu'il est menotté (il est intouchable : chiffre trompeur, à revoir avec l'écran du lot 07) ; une marque de craie au sol apparaît pendant la délivrance (scène de crime, pas regardée) ; le délai de 90 s en réseau prouvé par l'essai automatique seulement ; plaquage (02.11), perte de ce qu'il porte (02.22), police IA qui menotte (n° 19) pas faits.

### 02.11 plaquage et 02.22 perte de tout ce qu'on porte — méthode (04/12, session Développement), écrite avant le code

**02.11 — Règles** (B3, socle B, GD §8) : un **policier** debout à pied appuie **E (court)** sur un **voleur recherché debout à pied** à **1,5 m** → **plaqué 10 s** au sol (aucun dégât, ni déplacement ni action) ; pendant ces 10 s le policier peut le **menotter** (E maintenu 8 s, 02.12) ; sinon il se relève **protégé 5 s** (aucun nouveau plaquage). Jamais en voiture, jamais à terre ni menotté, jamais un policier ni un civil. **Sources** : *Jailbreak* (plaquer puis menotter), *GTA V* (arrestation au contact), *Payday 2* (« cuffed » après un plaquage) ; *Hunt* : une action au contact est jugée par le serveur avec la place passée de la cible.

**Ce qui existe** (lu) : `UHotPointArrestation::ServeurPlaquer` (l. 400-455 : règle `PeutEtrePlaquePar` = policier valide, cible recherchée, libre, pas à terre, pas protégée ; distance jugée sur la place **rembobinée** de la cible, bornée par `Tir.csv` ; état `Plaque` répliqué, minuteur, protection à la fin, posture qui coupe le déplacement) ; il est déjà posé sur le joueur du pack (02.12). Ses durées viennent d'`Arrestation.csv` (5 s / 10 s : l'ancienne règle de l'ancien personnage, tenue par les essais T08a).

**Une mise en œuvre** :
1. `Data/Menottes.csv` gagne `plaquage_portee_cm` 150, `plaquage_marge_cm` 50 (100 ms aller-retour à 5 m/s = 50 cm), `plaquage_au_sol_s` 10, `plaquage_protection_s` 5 — comme les menottes, la table du joueur du pack ; `Arrestation.csv` reste à l'ancien personnage.
2. `ServeurPlaquer` reçoit ces chiffres en paramètres (par défaut : la table d'`Arrestation.csv`, rien ne change pour l'ancien personnage) ; la protection de la fin vient du même appel.
3. `UHotPointATerrePack` : le policier local qui vise un voleur recherché debout à portée voit « E — Plaquer » ; E court envoie `ServeurDemanderPlaquage(Cible, HeureVue)` ; le serveur juge (règle pure `VerifierPlaquage`, puis `ServeurPlaquer`). Plaqué = neutralisé (`EstNeutralise`) : tir refusé, pas de voiture, déplacement borné à 0 ; le corps joue la pose « à terre » du pack.
4. Menottes : `VerifierMenottes` accepte une cible **plaquée** comme une cible à terre.

**Essais** : `HotPoint.L02.Plaquage` (règles pures ; monde : refus non recherché, policier, trop loin à 1,6 m + marge ; réussi à 1,4 m ; immobile 10 s ; menottes permises plaqué ; relevé à 10 s, protégé 5 s : second plaquage refusé à 3 s, permis à 6 s). **Réseau** dédié + 2 clients, 100 ms / 1 %, déroulé `plaquage` : plaqué à 1,4 m vu par les deux, immobile, relevé ; **tricheur** (plaquage à 4 m, plaquage répété pendant la protection, plaquage par le voleur) refusé.

**Trois questions** : *abus* — spammer E : un seul plaquage puis 5 s de protection ; plaquer à distance par le réseau : place rembobinée de 0,5 s au plus + 50 cm. *Le perdant* — 10 s pour qu'un allié tire sur le policier ; la protection empêche l'enchaînement. *Identité* — la poursuite à pied se finit au contact, sans tirer.

**Résultat 02.11 (04/12, soir) — FAIT.** Code : `Player/HotPointATerrePack.*` (règle pure `VerifierPlaquage`, `ServeurDemanderPlaquage` / `ServeurPlaquerCible`, invite « E — Plaquer », bandeau « PLAQUÉ 0:09 », menottes permises sur un plaqué, tricheur `HotPoint.ATerre.Triche plaquage`), `Prison/HotPointArrestation.*` (`ServeurPlaquerAvec` : portée, durée et protection en paramètres ; l'ancien personnage inchangé), `Data/Menottes.csv` (+ 4 colonnes). Écart à la méthode : aucun.
- `HotPoint.L02.Plaquage` vert (règles ; refus non recherché, 300 cm, voleur ; plaqué à 140 cm, immobile, neutralisé ; relevé à 10,25 s au pas de 0,25 s ; protégé : refusé à 3 s, permis à 5,5 s ; menotté depuis le plaquage à 8 s).
- **Réseau** (dédié + 2 clients, 100 ms / 1 %, `Saved/Claude/TJ1/dedie_plaquage`, bilan `Tools/joueur/bilan_plaquage.py`) : **VERT** — plaqué à 88 et 97 cm ; immobile (0 cm/s) ; relevé après 10,1 et 10,3 s ; protégé ensuite ; tricheur refusé 4 fois (600 cm, par un voleur, pendant le plaquage, pendant la protection) ; menotté 8,01 s après le 2e plaquage ; les deux clients voient les deux plaquages.
- Captures regardées : `ecran_1` « E — Plaquer » ; `ecran_2` le voleur tombe, « E (maintenir) — Menotter » ; `ecran_3` côté voleur au sol « PLAQUÉ 0:09 » ; `ecran_4` le plaqué au sol, barre des menottes.
- **Non vérifié** : la sensation du plaquage (pas de note sur 20) ; police IA qui plaque (n° 19).

**02.22 — Règle du créateur (15/11, 19 h 49, B4 / M1)** : mort ou arrestation confirmée = **tout ce qu'il porte est perdu** (armes, gilet, munitions, soins, outils, sac, argent ramassé) ; **seule la poche sûre revient** ; délivré à temps = tout gardé ; policier = rien perdu (armoire). Mort : le sac tombe 4 min avec tout ; arrestation : **100 % saisi** (`Sac.csv` `arrestation_garde_pct` 10 → **0**).

**Ce qui existe** (lu) : le **même** pion revient (`RemettreSurPied`), donc rien ne part tout seul ; le sac tombe déjà à la mort (`ServeurLacher(Tue)`) et se saisit à la confirmation (`ServeurArrestationConfirmee`).

**Une mise en œuvre** : au moment de la vie perdue (mort ou confirmation), chez le serveur, pour un **voleur** : sac vidé (déjà : au sol ou saisi), poche sûre gardée ; armes du pack retirées, réserve de munitions à 0, gilet ôté ; au retour (`RemettreSurPied`) : **kit de base** (couteau, pistolet, 36 munitions légères, M6) + kit du sac + soins de départ. Policier : il retrouve son armoire (déjà). Essai `HotPoint.L02.Perte` (fiche, table d'essais) + réseau (mort puis arrestation, inventaire identique chez le serveur et les 2 clients).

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
| 2 bis | Fermer les portes « - Server » du pack (vie, munitions, sac) : inventaire, fermeture, essai tricheur (L38 ; était n° 4) | **faite le 30/11** : pilote réseau qui ferme les 264 portes sauf la liste blanche mesurée ; `HotPoint.L02.Tricheur` vert ; tricheur en réseau vert (17 refus, rien ne bouge) ; essais honnêtes verts | 14 → 0 | 2 (faite avec elle) | aucune (essai automatique seul) |
| 3 | Tir serveur complet : munitions, dispersion, rembobinage, cadence de la table (pistolet 3,33, tolérance + 5 %, M10), décor chez le tireur, mesure caméra-tête | en cours : faits chargeur et recharge (20 h, 21 h 45), rembobinage plafonné à 0,5 s (20 h 30), cadence du fusil à 9/s (19 h 30), trait arrêté par le décor (19 h) et les personnages (22 h 30), essai `TJ1.TirServeurDuPack` vert ; restent dispersion, pistolet 3,33 (table encore à 3) et ses 4 essais, mesure caméra-tête, avertissement de refus, un seul tracé | 12,5 → 5 | 2, 2 bis ; table du pistolet changée par la session Joueur (IDEES §8) | « Tu touches ce que tu vises, même en courant ? » |
| 5 | Armure et gilets sur le joueur du pack, barre du bouclier | **faite le 30/11** (02.5) : gilet et barre déjà posés par le serveur ; prise du gilet de police (E 4 s, serveur) ; `L02.Armure` et réseau verts ; non vu à l'image | 5 → 0 | 2 bis | « Le gilet se sent-il ? » |
| 6 | À terre 2 min 30 : chute, ramper, compteur qui ne s'arrête jamais, invites | **faite le 30/11** (02.6) : chute et ramper joués, 30 cm/s bornés par le serveur, bandeau ; réseau vert | 7 → 0 | 2 bis | « À terre, tu sais quoi faire et tu as envie d'attendre ? » |
| 7 | Relever et dose de relevage | **relever fait le 30/11** (02.7, 5 s, 50, coupée, tricheur refusé) ; dose : lot 05 | 3 → 1 | 6 | « Relever un ami : assez rapide ? risqué ? » |
| 8 | Abandonner (X 3 s) | **faite le 30/11** (02.8) | 3 → 0 | 6 | « La touche pour abandonner est-elle claire ? » |
| 9 | Mort au bout du compteur : corps 60 s ; sac **et tout ce qu'il portait** au sol 4 min, ramassable pièce par pièce (M2, décidé par le créateur le 16/11) | **mort et corps 60 s faits le 30/11** (02.9 : corps séparé sur chaque écran, caché, retour) ; le sac et ce qu'il portait au sol : n° 22, lot 05 | 5 → 2 | 6, 22 ; lot 05 n° 5 (sac) | « Mourir te semble-t-il juste ? » |
| 9 bis | Mort par le décor d'un recherché comptée comme arrestation (L8) | à faire | 3 → 3 | 9, 14 ; lot 03 n° 3 (vu par une force) | aucune (essai automatique seul) |
| 9 ter | Écran « Retour en jeu : choisis dans ta réserve » (20 s) et réapparition : faite par lot 07 (écran), lot 05 (règle, réserve, plafond) et lot 01 n° 4 (réapparition), 0 h ici (M4 ; points : lot 08 n° 2) | confié à un autre lot (pas fait ici) | 0 → 0 | lots 01, 05, 07 | — |
| 10 | 4 vies, éliminé : faite par lot 01 n° 3 et n° 10, 0 h (écrans : lot 07 n° 5 et n° 20) | confié à un autre lot (pas fait ici) | 0 → 0 | lot 01 | — |
| 11 | Plaquage 10 s | à faire | 3 → 3 | 2 bis | « Plaquer un voleur : satisfaisant ? » |
| 12 | Menottage 8 s, annulations | à faire | 4 → 4 | 6, 11 | « 8 s de menottes : tension ou ennui ? » |
| 13 | Menotté, délivrance 90 s, se rendre (X 3 s), mesure de l'attente | à faire | 5 → 5 | 12 | « La délivrance d'un ami : grande scène ? » |
| 14 | Arrestation confirmée : vie, saisie de tout ce qu'il porte (100 %, armes aux scellés), poche sûre gardée, prime, +500 $, chaleur 0 | à faire | 5 → 5 | 13, 22 ; lot 01 n° 3, lot 03 n° 12, lot 05 n° 6 | « L'arrestation se lit-elle comme une victoire de la police ? » |
| 15 | Déclenchement du malus et sac du mort à 50 % (M2, 16/11) | à faire | 3 → 3 | 9, 14 ; lot 06 n° 7 (barème) | « Le policier a-t-il envie d'arrêter plutôt que de tuer ? » |
| 16 | Soins sur le joueur du pack | **faite le 30/11** (02.16) : H, réserve du serveur, coupé par un coup, marche pendant le soin ; `L02.Soins` et réseau verts ; non vu à l'image | 4 → 0 | 2 bis | « Se soigner en fuyant : bien dosé ? » |
| 17 | Tirs à la tête ×1,25 | **faite le 30/11** (02.17) : sphère de tête jugée par le serveur, ×1,25 (précision ×1,5, pompe ×1) ; `L02.Tete` et réseau verts (8/8 à 12,5) | 5 → 0 | 3 | « Viser la tête vaut-il le coup ? » |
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

### Résultat 02.22 (04/12, 20 h 15, session Développement)

- Mort (abandon) du voleur : argent et butin tombent dans son sac au sol (800 $ retrouvés au sol), gilet perdu, munitions remises au kit de base (222), poche sûre gardée (BADGE), retour avec le kit (1 crochets, 2 pansements).
- Arrestation confirmée du joueur du pack : 100 % saisi (rien ne tombe au sol), gilet perdu, poche sûre gardée, kit de base au retour. L'ancien personnage garde sa règle (Sac.csv, 90 %).
- Policier mort : il revient avec l'armoire (gilet de service, munitions).
- Essais : `HotPoint.L02.Sac` (bloc 02.22) vert ; réseau `perte` (serveur dédié + 2 clients, 100 ms, 1 %) **VERT** 20/20 ; photos `Saved/Claude/TJ1/dedie_perte/ecran_1..5` regardées (gilet avant, plus de gilet après la mort, gilet de service du policier revenu).
- À savoir : la ligne de la prison « 90 % du butin saisi » reste écrite à 90 % dans le journal même quand le sac saisit 100 % (le chiffre en dollars est juste) ; « Compteur : saisie refusée » vient de l'essai, sans partie en cours (normal).

### Résultat (08/12, soir) — les quatre règles de `GAME_DESIGN.md` mises dans `Data/` et le jeu

**Décision** : une seule règle pour tous les corps, ancien personnage compris (il gardait l'ancienne règle : deux vérités).
- **Jamais de relève seul** : `Sante.csv` sans `releve_seul_s` ni `sante_releve_seul` ; à terre = agonie 150 s puis mort. Ancien personnage : un joueur revient avec un nouveau personnage (sac laissé là, poche sûre gardée), un corps sans joueur reste mort. Geste « se soigner avant de se relever » retiré. Un policier hors joueur du pack réapparaît toujours à 30 s.
- **Arrestation** : `Sac.csv` `arrestation_garde_pct` 0, `Arrestation.csv` `saisie_arrestation_pct` 100 ; l'ancien personnage ne retrouve plus ni armes ni gilet (`HotPointArmesMonde` retiré). `Partie.csv` était déjà à 100.
- **Pistolet** : `Armes.csv` 3,33 (le pack tirait déjà à 200 coups/min). Mise à terre à 100 PV : 2,7 s au lieu de 3.
- **Menotté** : `arrete_sur_place_s` 90 / 90 / 90 (était 180 / 150 / 120) ; `Menottes.csv` était déjà à 90.
- `DT_Armes` et `DT_Sac` régénérées et verrouillées : **en local seulement** (quota LFS).

**Preuves** : 147 essais joués ; les 9 rouges corrigés (tables embarquées, mes essais) et rejoués verts ; dernier lot `T05`, `L02`, `T06s`, `T08a.Blesses` 41/41. `T03`, `TR1`, `TJ1` et le reste de `T08a` verts au premier passage, pas rejoués après le retrait du geste de soin. Nouveaux essais pas vus rouges avant le code. Réseau dédié + 2 clients, 100 ms / 1 % : pistolet 22 tirs 0 refus (sonde `rafales`, dossier « pistolet » ; 24 clics envoyés), fusil 150 / 0, tricheur vert, perte et menottes verts, 2 captures regardées.
**Pas vert / pas vérifié** :
- perte, menottes, agonie ne passent plus avec la partie automatique du 06/12 (retour à 20 s, sondes plus courtes) : rejoués avec `cartes_auto` vide (remis ensuite).
- agonie : bilan `bilan_unevie.py` rouge sur 3 attentes d'avant 02.6 à 02.9 (corps immobile, texte du journal, retour sans les 5 s) ; le journal du serveur montre à terre, mort au bout de l'agonie (8 s d'essai), retour.
- **à vérifier en partie** : après « se rendre », le journal dit « mort refusée … il reste à terre » puis compte la vie ; le retour à l'écran n'a pas été vu (la sonde finit avant).
- Pas de jeu empaqueté refait. Écart connu hors tâche : `GAME_DESIGN.md` §6 dit policier de retour à 30 s, le joueur policier du pack agonise 150 s.

### Note de reprise (09/12, 0 h, arrêt demandé par le créateur)

**Retour après arrestation en partie — cause et correction** : à l'arrestation, `PerdreUneVie` annonçait une « mort » aux règles de partie, qui la refusent (d'où « il reste à terre »), puis elles comptaient la vie elles-mêmes sous « arrestation confirmée » (« se rendre » perdu). Corrigé dans `Player/HotPointJoueurPack.cpp` : une arrestation leur est annoncée comme telle. Réseau 100 ms / 1 % : une seule vie comptée, retour au point des règles (journal du serveur). Capture pas regardée ; « se rendre » lui-même pas rejoué jusqu'au bout.
**Essais perte, menottes, agonie avec la partie** : attentes mises à l'heure du retour de 20 s (déroulé perte du serveur compris), **encore rouges** : perte = sonde du policier pas finie (temps FIN 88 s ou client 2) ; menottes = le délai de 90 s tombe avant « se rendre » (sonde à reprendre) ; agonie = « retour debout vu » absent chez un client alors que le serveur fait revenir. Journaux : `Saved/Claude/TJ1/dedie_*_0812p`. La dernière partie de ces essais a tourné avec d'autres Unreal ouverts.
**Équilibrage (fiche 06 (m)), préparé, rien posé** : `python -I -B Tools/equilibrage_reporter.py` reporte de `tables/` dans `Data/` : prix de la boutique (voleur ÷ 5, voitures F1), plafonds 300 / 100 / 3000, butin des cinq lieux hors cible (maison, armurerie, pharmacie, tabac, bijouterie : 7 385 $ aujourd'hui pour une cible de 1 200 à 1 800), bijoux 150 à 300, `xp_par_niveau` 235. Raisons : ces tables sont la proposition chiffrée du plan avec ses cibles par lieu, `GAME_DESIGN.md` ne fixe aucun de ces chiffres, et prix et butin doivent bouger ensemble. Ensuite : mettre à jour `TL1`, `TR1.Progression` (niveau 12 = 19 525, niveau 30 = 112 810), `T06a.Tables`, régénérer les tables embarquées concernées, essais.

### Résultat (10/12, 12 h 20) — perte, menottes, agonie VERTS en réseau avec la partie

Skills utilisés : `ue-networking` (règle « vérifier dans le moteur » : coupure réseau 150 m, `Engine/Source/Runtime/Engine/Private/Actor.cpp:312` ; état du joueur 1 fois/s, `PlayerState.cpp:28`) ; `ue-networking-replication` (pertinence : un pion hors champ n'est plus envoyé, c'est voulu ; `ForceNetUpdate` pour un état rare) ; `balance-check` (aucun nouvel équilibrage : seulement les essais de `060ac9aae`).
- **Cause mesurée 1 (sondes)** : en partie, le retour se fait au point des règles, à 300-600 m ; l'autre joueur sort du champ réseau du moteur et les sondes, qui exigeaient de voir les deux pions, se figeaient jusqu'au délai de 16 min. Corrigé : `controle_dedie_perte.py`, `controle_dedie_menottes.py`, `controle_dedie_unevie.py` continuent sans l'autre ; `bilan_unevie.py` accepte chez le tireur « morte puis sortie du champ réseau » (le retour se juge chez la cible et au serveur).
- **Cause mesurée 2 (jeu)** : le camp (état du joueur, envoyé 1 fois/s) arrivait chez le client jusqu'à 3 s après son changement : le policier se croyait voleur à t+8 (« perte », 100 ms / 1 %). Corrigé : `AHotPointEtatJoueur::ServeurDefinirEquipe` envoie tout de suite (`ForceNetUpdate`), seulement si le camp change.
- **Essais** (dédié + 2 clients, 100 ms / 1 %, port 17778, 2 joueurs sur 2, partie qui démarre seule) : `perte` VERT (`dedie_perte_1012c`), `menottes` VERT (`dedie_menottes_1012b`, après la correction du camp), agonie `unevie` VERT (`dedie_unevie_1012b` : mort à 8 s, retour debout 28,7 s après la mise à terre, santé 100). `TL1` + `TR1` + `T06a` : 97 verts, 0 rouge (dont `TR1.Progression.Releve`).
- **Capture regardée** (`dedie_menottes_1012/ecran_10-11`) : « ARRÊTÉ — la police t'emmène » avec l'écran « RETOUR EN JEU » (réapparition dans 19 s, plafond 300 $), puis revenu debout, santé 100, kit de base, ailleurs dans la ville. **Pas vérifié / à voir** : la barre de santé affiche « 1 » pendant l'arrestation ; pas de capture du vrai lanceur `Tools\Jouer.bat`.
- Suite : la règle 9 bis du 10/12 (réanimation) remplace les 4 vies du voleur et ce retour gratuit (tâche suivante).

### 02.30 — Mort, réanimation et vies (`GAME_DESIGN.md` §9 bis, règle du 10/12) — MÉTHODE (10/12, 12 h 45)

Skills utilisés (lus en entier) : `ue-networking` (le serveur décide ; intention du client par RPC `Server` sur le canal privé, état répliqué ; « vérifier dans le moteur » chaque API citée) ; `ue-gameplay-framework` (état par joueur sur `APlayerState` / canal privé, vue du spectateur par `APlayerController::SetViewTargetWithBlend` côté serveur, mode de jeu jamais lu par un client) ; `balance-check` (prix chiffré depuis les tables du plan, voir plus bas).
**Sources** (jeux) : *Apex Legends* (balise de réapparition : un allié ramène le mort, la balise se voit), *Warzone* (rachat à une station, prix fixe, payé au rachat), *Dead by Daylight* (bonus au rôle qui manque). Une seule mise en œuvre, sur les services existants :
- **Vies** (`UHotPointViesPartie`) : vies par camp (`Partie.csv` : `vies_voleur` 1 = une seule vie, `vies_police` 2), posées au choix du camp et à la mise en place. Voleur qui perd sa vie : nouvel état `AttenteReanimation` (spectateur), pas d'écran de retour ni de réapparition seule. Il devient `Elimine` si plus aucun voleur n'est en jeu ou à 40:00 (« équipe morte sans réanimation possible » : n'importe quel voleur peut réanimer n'importe quel voleur, la règle par joueur suffit). Policier : 1re mort → commissariat 10 s (inchangé) ; 2e → `Elimine`, spectateur, place à l'IA (inchangé, `remplacement_joueur_s`).
- **Médecins** (`UHotPointReanimation`, nouveau service du monde, serveur) : `Data/Partie/MedecinsEmplacements.csv` (8 lieux, Développement 3) ; 3 tirés au hasard à la mise en place ; envoyés aux seuls voleurs par leur canal privé (positions, ouvert / fermé jusqu'à quand). Intention du client `ServerReanimer(Mort, bDebut)` : le serveur vérifie tout (payeur voleur en jeu, debout, libre, à pied, à moins de 3 m d'un médecin ouvert et libre, mort en `AttenteReanimation`, argent porté ≥ prix, avant 40:00), puis tient 15 s ; **coupé** si le payeur perd de la santé, s'éloigne à plus de 3 m, lâche E, est mis à terre ou menotté. Dès le début : signalement `MEDECIN_CLANDESTIN` à la police (`UHotPointPiste::ServeurSignaler`, lieu exact, sans délai). Réussi : argent retiré au payeur **à la fin** (décision : payer au début et perdre l'argent sur une coupure ferait du policier qui tire un voleur de 3 000 $ ; *Warzone* fait payer à l'achat, qui est instantané), prix doublé pour ce mort, lieu fermé 180 s, le mort revient sur place par la réapparition des règles (`ServeurReapparaitreIci`), kit de base, santé 50, chaleur 0.
- **Spectateur** : réutilise `UHotPointFinPartie` (suivre un voleur en jeu de son camp, passer au suivant) ; la caméra suit sa cible par le serveur (`SetViewTargetWithBlend`).
- **Interface** : voleur mort = écran « EN ATTENTE DE RÉANIMATION » (prix, 3 lieux et leur état, qui il regarde) ; voleur vivant près d'un médecin = invite « E (maintenir) — Réanimer X (prix) » et barre ; policier = compteur « VIES 2 ».
- **Renfort** (+30 % XP et argent au camp qui a le moins d'humains au choix du camp) : chiffre `renfort_pct` dans `Reanimation.csv` ; branchement au bilan après les vies (étape suivante, dite dans la fiche quand faite).

**Chiffres** (`Data/Reanimation.csv`, balance-check) : prix de départ **750 $** = butin moyen des 6 lieux de niveau de sécurité 2 du plan (`tables/04/TypesLieux.csv`, milieux de fourchette : armurerie 650, bijouterie 1 500, pharmacie 375, hypermarché 649, tour de bureaux 500, gare 700 → 729 $, arrondi) ; puis 1 500, 3 000, 6 000. Comparé au butin pris par équipe et par partie (`tables/05/EconomieCibles.csv` : 950 $ bande A, 1 850 B, 3 300 C, 5 200 D) : une bande débutante paie une réanimation avec presque tout son butin, une bande confirmée deux ou trois ; la 4e coûte plus qu'une partie entière de la meilleure bande : pas de réanimation sans fin. Durée 15 s, fermeture 180 s, rien après 2 400 s (40:00), distance 3 m, santé 50 : texte de §9 bis.
**Trois questions** : *abus* — se faire réanimer en boucle : prix doublé, lieu fermé 3 min, police prévenue ; tirer sur le payeur pour le ruiner : il ne paie qu'à la fin. *Perdant* — il voit son prix et les lieux, n'importe quel voleur peut le sauver ; s'il n'y a plus d'espoir il est éliminé et peut partir sans pénalité. *Identité* — l'argent porté sert aussi à sauver un complice ; le médecin devient un point chaud entre voleurs et police.
**Essais prévus** : `HotPoint.TR1.Vies.Reanimation` (règles pures : prix, refus, coupure, fermeture, 40:00, élimination), `TR1.Vies.Police` mis à jour (2 vies) ; réseau dédié + 2 clients 100 ms / 1 % (déroulé `reanimation` : voleur A tué, voleur B paie et tient E, coupure par une balle puis réussite, A revient à 50 sur place, argent retiré, lieu fermé), capture de l'écran d'attente.
**Mise en œuvre (10/12, 13 h)** : `Partie/HotPointReanimation.h/.cpp` (service), `HotPointViesPartie` (vies par camp, `AttenteReanimation`, `ServeurReanimer`, `ServeurEliminerAttentes`), `HotPointReapparitionPartie::ServeurReapparaitreIci`, `HotPointFinPartie` (spectateur d'office + vue par le serveur), `HotPointJoueurPack` (santé de retour 50 ; déroulé réseau 54), `UI/HotPointInterfaceJeu` (écran d'attente, invite E + barre, vies de la police seulement), canal `AHotPointPartieJoueur::Reanimation`. Données : `Data/Reanimation.csv`, `Partie.csv` (`vies_voleur`, `vies_police`), `Signalements.csv` (`MEDECIN_CLANDESTIN`), `Data/Partie/MedecinsEmplacements.csv` **provisoire** (8 points de réapparition voleur, un par quartier, en attendant les arrière-boutiques de Développement 3).
Décisions : *choix du mort* : l'invite propose le 1er mort de la liste du serveur (un seul mort dans la plupart des cas ; le choix entre plusieurs morts viendra avec la carte des médecins) ; *essais d'avant* : `HotPoint.Vies.VoleurEssai` (serveur, essais seulement) rend 4 vies au voleur pour les essais qui éprouvent autre chose (retour, déconnexion, perte, menottes) ; les essais des vies prennent la table. Conséquence : l'écran de retour du voleur (05.7 bis) n'est plus atteint en partie (seul le policier réapparaît) : à garder pour la police ou à couper (`cut`), décision à prendre au prochain tri.
Essais : `HotPoint.TR1.Vies.Regles` (récrit : vies 1/2, attente, prix, refus, canal, élimination quand plus personne ne peut payer), `HotPoint.TR1.Vies.ReanimationFin` (40:00), `TR1.Vies.Camp` (récrit) ; réseau : `essai_serveur_dedie.ps1 -Deroule reanimation` + `bilan_reanimation.py`.
**Résultat (10/12, 17 h 10) — FAIT** (essais verts et preuves regardées). Médecins : `Data/VilleNeuve/Medecins_VilleNeuve.csv` de Développement 3 (8 arrière-boutiques et garages), **un tiré par secteur** NORD / OUEST / EST (sa mesure : pire trajet 1 180 m au lieu de 1 478 m au hasard) ; mon fichier provisoire est en quarantaine (`HorsProjet/quarantaine_1012`).
- Essais automatiques `HotPoint.TL1+TR1+T06a` : **98 verts, 0 rouge** (`Saved/Claude/Reanimation_1012b/tests.log`), dont `TR1.Vies.Regles`, `TR1.Vies.ReanimationFin`, `TR1.Vies.Camp`, `TR1.Fin.Elimine` et `TR1.Partie.Reseau` adaptés (policier 2 vies ; les essais du retour du voleur gardent 4 vies par `HotPoint.Vies.VoleurEssai`).
- Réseau (serveur dédié + 2 clients, 100 ms / 1 %, port 17778) `-Deroule reanimation` (`dedie_reanimation_1012b`) **VERT** : mort → attente (vies 0, prix 750 $) ; le mort regarde l'autre voleur ; E tenu → le serveur commence ; 10 de dégâts → coupé, rien payé ; reprise → réanimé 15 s après : 750 $ payés (reste 250 $), prix suivant 1 500 $, lieu fermé 3 min, retour à 120 cm du payeur, **santé 50, chaleur 0** ; la vue du réanimé revient à la caméra de son personnage. Perte, menottes, agonie rejoués avec `-ExtraServeur "HotPoint.Vies.VoleurEssai 4"` : **verts** (`dedie_perte_1012d`, `dedie_menottes_1012c`, `dedie_unevie_1012c`).
- Causes mesurées et corrigées : `UHotPointSante::EstEnModeAgonie` dit seulement que la règle de l'agonie s'applique (1 pour tous) : « à terre » = santé nulle ou `EstMort` (le payeur était refusé « à terre ») ; la vue du spectateur est déjà mise par le serveur (`ClientSetViewTarget`) : l'écran retient seulement qu'il est spectateur, pour rendre la caméra au retour.
- Captures regardées (`Saved/Claude/TJ1/dedie_reanimation_1012b/ecran_1..3.png`) : écran « MORT · EN ATTENTE DE RÉANIMATION » (3 médecins et leur état, « TU REGARDES … ») ; chez le payeur, « RÉANIMATION DE … (750 $) » et sa barre ; après, les deux voleurs debout côte à côte, « VOLEURS 2/7 ».
- **Pas vérifié** : par `Tools\Jouer.bat` ; le choix entre plusieurs morts (l'invite prend le 1er) ; les médecins sur la carte des voleurs ; le bonus de renfort (`renfort_pct`, à faire) ; l'écran de retour du voleur (05.7 bis) n'est plus atteint en partie : à garder pour la police ou à couper au prochain tri.

**Suite (10/12, soir) : bonus RENFORT et médecins sur la carte des voleurs.** Skills utilisés : `ue-networking`, `ue-gameplay-framework`, `balance-check` (lus en entier plus tôt dans la session).
- `ue-networking` : le serveur décide le renfort (`UHotPointPartie::DeciderRenforts`) ; le client ne reçoit que son chiffre par son canal privé (`AHotPointPartieJoueur::RenfortPct`, réplication au seul propriétaire) et le camp en sous-nombre par l'état commun (`AHotPointPartieEtat::CampRenfort`, pour le futur écran du choix du camp).
- `ue-gameplay-framework` : la règle vit dans le sous-système de la partie (monde), pas dans le pion ni le contrôleur ; le bilan (`UHotPointCompteurPartie`) et l'XP (`UHotPointProgressionPartie`) la lisent.
- `balance-check` : le bonus se cumule à la victoire sous le plafond existant (+60 % : 20 + 30 = 50) ; il touche **l'argent du joueur** (`DollarsGagnes`), **jamais le score des camps** (sinon le camp renforcé gagnerait plus facilement : boucle qui s'emballe).
- **Décision (d'après *Hunt* et *The Division* : la récompense pour rejoindre le côté qui manque) :** RENFORT si, quand son camp est connu, ce camp a **strictement moins** d'humains que l'autre (on ne compte que les joueurs déjà décidés, dans l'ordre d'arrivée, comme à l'écran du choix ; les policiers IA ne comptent pas). Décidé **une fois pour la partie**, gardé par qui se déconnecte et revient à temps (par son identité).
  - Abus : rejoindre puis changer de camp → impossible de le gagner après coup (décidé une fois) ; se déconnecter / revenir → garde l'ancien résultat ; gonfler un camp avec des amis pour rendre l'autre « renfort » → ils ne gagnent rien eux-mêmes, et le score des camps n'est pas touché.
  - Le perdant : le camp nombreux ne perd rien ; le renfort perdant gagne quand même 30 % de plus (consolation pour le côté le plus dur).
  - Identité : 7 contre 7 avec trous tenus par l'IA ; pousse les humains vers la police, comme le dit le GD.
- **Médecins sur la carte :** sur la mini-carte ronde des **voleurs seulement**, une croix par médecin tiré : **verte** ouvert, **orange** occupé, **grise** fermé ; hors de la carte, posée sur son bord dans sa direction ; plus grosse quand un complice attend. Rien après 40:00. Les policiers ne reçoivent jamais les médecins (déjà vrai : `Publier`).
- Écran : pastille « RENFORT +30 % XP ET $ » sous la chaleur pour qui l'a.
- Essais écrits : `HotPoint.TR1.Renfort.Camps` (ordre d'arrivée, égalité, changement de camp, canal) et `HotPoint.TR1.Renfort.Bilan` (score des camps intact, `DollarsGagnes`, bonus d'XP 30 / 20) ; `TR1.Progression.Releve` adapté (le policier arrivé 2e, en face d'un voleur seul, est renfort : +50 %, 1 688 XP).
- **Correction pendant l'essai réseau :** tout joueur arrive « voleur » par défaut (`AHotPointEtatJoueur::Equipe`) avant tout choix ; le renfort était donc décidé sur ce camp par défaut (essai « perte » : les deux notés voleurs, le policier sans rien). Désormais on ne décide qu'au **vrai choix** : `ServeurDefinirCamp` de la partie ou `AHotPointEtatJoueur::ServeurDefinirEquipe` (`EquipeChoisie()`, serveur seulement). Essai ajouté dans `Renfort.Camps` (arrivé sans choix : rien ; choisit la police à 2 contre 4 : RENFORT). `TR1.Progression.Malus` adapté (le voleur arrivé 3e, face à 2 policiers, a +20 + 30 = 50).
- **Résultat (10/12, 19 h 20) : VERT.** Compilation ; TL1 + TR1 + T06a **100 verts**. Réseau port 17778, 100 ms / 1 % : `reanimation` VERT (`TJ1/dedie_reanimation_1012d`), journal client « MEDECINS CARTE » : 3 croix, zoom 0,120, celle du médecin utilisé au centre passe verte → orange → verte (coupure) → orange → grise ; les deux autres au bord (gauche, droite) comme sur `ecran_1.png` (regardée). `perte` VERT (`TJ1/dedie_perte_1012s`) : serveur « rejoint la police (0 contre 1) : RENFORT » ; client policier « RENFORT ECRAN : 30 % », client voleur rien ; pastille vue sur `ecran_2.png`, aucune croix chez le policier.
- Limite connue : la croix d'un médecin sous le joueur est cachée par sa flèche (la flèche passe devant, comme dans *GTA* ; l'invite « E » prend le relais). Pas d'écran de choix du camp encore : la pastille RENFORT de cet écran (GD) viendra avec lui, `AHotPointPartieEtat::CampRenfort` est déjà envoyé.

## (m) Tir « digne d'un Call of Duty 2025 » sur le nouveau joueur FPS : étude, mesure, méthode (Claude chef, 17/12, avant le code)

**Demande du créateur (17/12)** : note **13/20** au nouveau joueur ; « j'aurais aimé que ce soit digne d'un Call of Duty […] rendre le tir comme Call of Duty de l'année 2025 en étudiant le système de Call of Duty avant, faire notre propre version ». Call of Duty 2025 = *Black Ops 7* (novembre 2025).

**Ce que fait Black Ops 7 (sources)** :
- Multijoueur classique à **100 points de vie** ; fusils d'assaut **≈ 0,19 à 0,45 s pour tuer** selon la distance ; MXR-17 : 500 coups/min, **visée 245 ms**, **course → tir 200 ms**, chargeur 30, recharge 2,3 s (metaradar.gg, codmunity.gg/ttk/bo7, mitchcactus.co). Notes de patch : course → tir des fusils 180-200 ms, course tactique → tir 290-310 ms (callofduty.com, préseason BO7).
- **Recul** en trois couches (mein-mmo.de, whatifgaming.com) : *gun kick* (le coup sec de chaque balle), *recoil control* (le motif, appris, d'abord vers le haut), *visual recoil* (l'image et l'arme bougent **sans changer où vont les balles**) ; *re-centering* : vitesse de retour après un tir. Treyarch réduit le recul visuel quand il gêne (BO6, 10/12/2024).
- **Marque de touche** : un son volontairement « pas agréable » mais immédiat, qui dit « tu touches » (équipe son de Call of Duty, pcgamer.com) ; tête et coup fatal se distinguent (son et couleur).
- Celui qui est touché le sait : indicateur de direction des dégâts, sursaut de la vue (*flinch*).

**Ce que fait notre tir aujourd'hui (banc `Tools/joueur/controle_tir_banc.py`, vrai lanceur, dossier `Saved/Claude/TJ1/tirbanc_avant`)** :
| Élément | Black Ops 7 | Nous (mesuré) | Écart |
|---|---|---|---|
| Visée : zoom | ×1,3 à ×1,6 selon le viseur | 90° → 80° (**×1,13**, réglage du pack ; notre table dit 62°) | trop faible ; table ignorée |
| Visée : durée | 245 ms | 200 ms (fixe, toutes armes) | table ignorée |
| Sensibilité en visée | suit le zoom | linéaire au champ | à corriger (formule tangente) |
| Recul de la vue | coup sec par balle + motif | +1,85° sur 14 balles, **creux au milieu de la rafale**, retour **à 100 %** | piloté par le chargeur reçu du serveur (à-coups) ; la table dit 65 % de retour |
| Recul visuel | l'image et l'arme, à chaque balle | l'arme seule recule (ressort), **déclenchée par le chargeur reçu du serveur** (en retard, par paquets) ; l'image ne bouge pas | arme : au départ de la balle ; image : à ajouter |
| Marque de touche | son + image, tête et coup fatal distincts | image blanche/rouge, **sans son**, rien pour « mis à terre » | à compléter |
| Touché : direction, sursaut | oui | **rien** | à ajouter |
| Temps pour mettre à terre (fusil) | ≈ 0,3 s | ≈ 1 s (GAME_DESIGN §6 : voulu, pour que la poursuite continue) | **gardé** (voir décision) |

**Décisions** (d'après *Black Ops 7*, *Valorant* pour la formule de sensibilité ; skills `fps-shooter` et `game-feel`) :
1. **On garde nos temps pour mettre à terre** (GAME_DESIGN §6 ; règle de jeu, pas une sensation). *Abus* : aucun nouveau. *Perdant* : il a le temps de réagir et de fuir, c'est l'identité du jeu (poursuites). *Identité* : POINT CHAUD n'est pas une arène ; on copie la **sensation** de Call of Duty, pas sa mortalité.
2. **Visée** : zoom et durée lus dans `Armes_Tir.csv` (`visee_fov_deg`, `visee_duree_s`) ; fusil d'assaut 0,28 → **0,25 s** (BO7 : 245 ms) ; sensibilité en visée = `tan(champ visée/2) / tan(champ hanche/2)`.
3. **Recul** : déclenché au départ de chaque balle chez le tireur (plus par le chargeur reçu du serveur), avec le recul que le modèle d'arme calcule déjà (même tirage que le serveur) ; retour limité à `recul_retour_pct` de `ModeleArme.csv` (fusil 65 %) ; fusil d'assaut `recul_vertical_deg` 0,40 → **0,55** (un motif qu'on sent et qu'on tient). *Abus* : aucun (le serveur juge la direction annoncée, comme avant).
4. **Recul visuel** (nouveau) : à chaque balle, l'image monte et roule un peu puis revient (≈ 0,1 s) ; **ne change pas la visée** ; plus faible en visée. Chiffres : `Data/SensationTir.csv`.
5. **Marque de touche** : son à chaque touche confirmée par le serveur (`son_touche` d'`Armes_Reglages.csv`, plus aigu à la tête), **marque rouge plus grande et plus longue + son de mise à terre** (`son_touche_a_terre`) quand la balle met à terre. Le serveur dit « à terre » (une donnée de plus dans le message existant, non fiable comme avant).
6. **Touché** (nouveau) : le serveur dit à la victime d'où vient la balle ; arc rouge autour du centre de l'écran vers le tireur (1,5 s) et **sursaut visuel** de la vue. *Abus* : la victime apprend seulement la direction d'un tireur qui vient de la toucher (comme Call of Duty) ; rien d'autre. *Perdant* : il comprend d'où il meurt.
7. Hors de ce passage : impacts sur les murs plus visibles, traceurs, sons de queue lointaine (prochain passage, après sa note).
- **Mesure après** : même banc (`tirbanc_apres`), essai réseau serveur dédié 100 ms / 1 % (tir), essais `L02 + JoueurPack + TR1 + TL1`, images regardées ; puis **note sur 20 du créateur**.
- Skills utilisés : `fps-shooter` (règles appliquées : recul en décalage qui revient, sensibilité de visée en tangente, motif appris plutôt qu'aléatoire ; `HotPointJoueurFPS.cpp`) ; `game-feel` (règles appliquées : retours brefs qui reviennent exactement au repos, coup visuel sur la caméra seulement, jamais sur le corps ; `HotPointJoueurFPS.cpp`, interface).

**Résultat (17/12, même soir)** — code : `Player/HotPointJoueurFPS.cpp` (visée lue dans la table, sensibilité en tangente, coup visible de l'image, recul au départ de la balle, sursaut), `Weapons/HotPointReculCamera.cpp` (`Coup`, retour partiel `recul_retour_pct`), `Player/HotPointJoueurPack.cpp` (marque « à terre », `ClientTouchePar` vers la victime, l'arme vient à l'œil au rythme du zoom), `UI/HotPointInterfaceJeu.cpp` (sons de touche et de mise à terre, grande marque rouge, arc rouge), `Data/SensationTir.csv` (nouveau), `Data/Armes_Tir.csv` (fusil : visée 70°, 0,25 s, recul 0,55 ; pistolet : visée 80°) ; table livrée `DT_ArmesTir` refaite (`Atelier.CreerTablesArmes`, verrou LFS pris).
| Mesure (banc `controle_tir_banc` + `bilan_tir_banc.py`, vrai lanceur) | Avant (`tirbanc_avant`) | Après (`tirbanc_apres`) |
|---|---|---|
| Visée | 90 → 80° (×1,19), 201 ms | 90 → 70° (**×1,43**), 267 ms (0,25 s + une image) |
| Rafale visée de 14 balles | montée 1,85°, **retombe de 0,94° au milieu** | montée **3,61°**, aucun creux |
| Retour seul | 100 % | **65 %** (la table) |
| Coup visible de l'image | 0 | 0,29° au plus, roulis 0,19°, revient à 0,000° |
| Marques de touche du serveur (même cible, 10 m) | 8 | 12 |
- Essais : `L02 + JoueurPack + TL1 + TR1 + T06a + L03 + TU1 + TC1 + Carrosseries + T05c` 147/148, le seul rouge (`TR1.ModeleArme.Cone`, mi-mise en joue codée à 0,14 s) corrigé pour lire la table, puis `TR1.ModeleArme + T05c` **26/26** (`Saved/Claude/TirCoD1712/`).
- Réseau, serveur dédié, 100 ms / 1 % : `-Deroule tir` (`TJ1/tircod1712_tir`, `tir2`) **91 tirs acceptés, 0 refusé** ; marques reçues 22 et 7, « TOUCHE PAR » 10 et 7, une mise à terre vue (`A TERRE`) ; `-Deroule fps` (`tircod1712_fps`) **BILAN VERT**.
- Images regardées : `tirbanc_apres` ecran_2 et 3 (zoom, point rouge, marque) ; `tircod1712_tir` ecran_1 (marque au centre) ; `tircod1712_tir2` ecran_1 et 2 (**arc rouge vers le tireur** au moment où la santé baisse ; image prise par `controle_dedie.py`).
- **Non vérifié** : les sons (aucune écoute possible ici : seulement le chemin du son joué) ; l'arc est fin et sombre sur fond clair (à juger par le créateur) ; impacts, traceurs et sons lointains : prochain passage.
- **Note sur 20 du créateur : à prendre.**
