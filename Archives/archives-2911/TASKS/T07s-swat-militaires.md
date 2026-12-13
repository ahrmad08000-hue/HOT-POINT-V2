# T07s — Les forces de l'ordre IA : allure, SWAT, assaut final et militaires

> Fiche de la sous-session **S10 police-swat** (11/11/2026, deuxième vague : `TASKS/SOUS-SESSIONS-ASSETS-1111.md`). Cycle complet (`TASKS/_CYCLE_COMPLET.md`).
> Abréviations : GD = `GAME_DESIGN.md` ; T07a = `TASKS/T07a-policier-ia-repere.md` ; T08c = `TASKS/T08c-commissariat.md` ; TP1 = `TASKS/TP1-personnages-bandits.md`.

| Champ | Valeur |
| --- | --- |
| Statut | étapes 1 à 5, 9 et 11 faites. **2e tour d'Unreal (n° 33, 11/11 soir)** : police jouable (TP1), policiers postés (S13), armes de S8 pour les forces, 21 points de la relecture corrigés ; compilation entière verte ; **T07s 8/8, T08c 6/6, T07a 6/6 verts**, T08a 22/23, TP1 10/11, T05a 3/4 (rouges venus d'ailleurs : rapport) ; `Saved/Claude/S10/essais/final5/tests.log`. 1er tour : commit caaf6b15. Étape 6 (sirène, bandeau) chez S12 et l'interface ; étape 10 : essai du créateur ; étape 12 : enregistrement |
| Agent | Claude Code d'Ahrmad, sous-session S10 police-swat |
| Modèle | Opus 5.5 |
| Réseau | Le serveur décide de tout : il tire l'allure (quelques noms, un octet de peau), fait venir et repartir les agents, arrête ; les clients ne reçoivent que les personnages (habillés chez eux), la phase et l'heure de partie, la liste des arrêtés. Essais : solo, réseau (50 ms, 1 % de pertes), serveur dédié, client tricheur, agent qui devient pertinent (rattrapage), charge 35 agents |
| Branche | `agent/claude/TM3-ville-neuve`, par `Tools/ville_neuve/enregistrer.py --seulement=…` |
| Dépend de | T07a (policier IA : repérage, zone), TP1 (corps, peaux, cheveux, Leader Pose), S5 (santé intouchable, arrestation), S6 (butin perdu à l'arrestation) |

## Objectif

Les forces de l'ordre que joue l'ordinateur ressemblent enfin à des forces de l'ordre, toutes différentes : jusqu'au 11/11, un policier IA était un **mannequin gris** (TP1 n'habille que les joueurs qui arrivent). Et la fin de partie du GD §1 existe : **renforts SWAT** selon la chaleur, **sirène à 35:00**, **assaut des SWAT à 40:00**, **militaires à 44:00** qui arrêtent tout le monde, **fin à 45:00**.

## Tableau de suivi (cycle complet)

Légende : ✅ fait (preuve) ; ⏳ en cours ; ❓ question au créateur ; — sans objet.

| Élément | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| A1 Allure des policiers IA (3 tenues) | ✅ R1, R7 | ✅ | ✅ `PoliceTenues.csv` | ✅ `HotPointAllure` | ✅ Modular_Police | — | — | ✅ T07a | ✅ `.Allure`, `.Reseau`, `.ServeurDedie` | ❓ à l'essai | ⏳ | ⏳ |
| A2 Allure des SWAT (2 tenues) | ✅ R1, R2 | ✅ | ✅ | ✅ | ✅ Modular_Police + Soldier_03 noir | — | — | ✅ | ⏳ | ❓ | ⏳ | ⏳ |
| A3 Allure des militaires (2 tenues) | ✅ R1 | ✅ | ✅ | ✅ | ✅ treillis sans drapeau (`Tools/police/materiaux.py`, interrupteur « Emblem » coupé) | — | — | ✅ | ⏳ | ❓ | ⏳ | ⏳ |
| A4 Variété « anti-clones » | ✅ R7 | ✅ | ✅ | ✅ | — | — | — | ✅ TP1 (palette) | ✅ `.Tables`, `.Allure` | ❓ | ⏳ | ⏳ |
| S1 Renforts SWAT (paliers 3 et 4) | ✅ R1, R2 | ✅ | ✅ `PoliceForces.csv` | ✅ `HotPointForces` | ✅ A2 | — | ✅ | ✅ piste (zones) | ✅ `.Swat` | ❓ | ⏳ | ⏳ |
| S2 Départ des SWAT (90 s) | ✅ GD §3 | ✅ | ✅ | ✅ | — | — | ✅ | ✅ | ✅ `.Swat` | ❓ | ⏳ | ⏳ |
| S3 Alerte à 35:00 | ✅ R2 | ✅ | ✅ | ✅ `OnPhase` | — | ⏳ sirène et bandeau (S12, interface) | — | ✅ | ✅ `.Assaut` | ❓ | ⏳ | ⏳ |
| S4 Assaut à 40:00 | ✅ R2 | ✅ | ✅ | ✅ | ✅ A2 | ⏳ (S3) | ✅ | ✅ extraction +25 % (S6) | ✅ `.Assaut`, `.Reseau` | ❓ | ⏳ | ⏳ |
| M1 Arrivée des militaires à 44:00 | ✅ R4 | ✅ | ✅ | ✅ | ✅ A3 | ⏳ (S3) | ✅ | ✅ | ✅ `.Assaut` | ❓ | ⏳ | ⏳ |
| M2 Poursuite | ✅ R5 | ✅ | ✅ | ✅ `HotPointMilitaireIA` | — | — | ✅ | ✅ navigation T07n | ✅ `.Reseau` (marche 8 m) | ❓ | ⏳ | ⏳ |
| M3 Arrestation au contact | ✅ GD §1 | ✅ | ✅ | ✅ | — | ✅ touches coupées chez le joueur | ✅ voleurs et policiers | ⏳ S5 (posture), S6 (butin) : `OnArreteParMilitaires` | ✅ `.Assaut`, `.Reseau` | ❓ | ⏳ | ⏳ |
| M4 Intouchables | ✅ GD §1 | ✅ | ✅ | ✅ | — | — | ✅ | ✅ S5 (`ServeurDefinirIntouchable`) | ✅ `.Assaut` | ❓ | ⏳ | ⏳ |
| M5 Fin à 45:00 | ✅ GD §1 | ✅ | ✅ | ✅ | — | ⏳ (S3) | ✅ | ✅ | ✅ `.Assaut` | ❓ | ⏳ | ⏳ |
| H1 Horloge de partie et état répliqué | ✅ R4 | ✅ | ✅ | ✅ `AHotPointForcesEtat` | — | — | — | ✅ | ✅ `.Reseau` | ❓ | ⏳ | ⏳ |
| P1 Policiers IA postés (banque, S13) | ✅ GD §6 « Les gardes », décision 7 = B | ✅ | — | ✅ `DefinirPoste` | ✅ A1 | — | ✅ | ✅ S13 (horaires de la banque) | ✅ `.Postes` | ❓ | ✅ | ⏳ |
| J1 Police jouable (TP1) : gilet de service, panneau POLICE, ceinturon ; casquette souple, béret, casquette plate | ✅ GD §6 « Armure » (gilet à chaque réapparition) | ✅ | ✅ `Data/Personnages` | — | ✅ chaîne de corpulence de TP1 (6 copies, 3 avec formes) | ✅ écran de création de TP1 | — | ✅ TP1 | ✅ `HotPoint.TP1.*` (sauf `.Donnees.Armes` : S8) | ❓ | ✅ | ⏳ |
| E1 Armes des forces (S8) : police selon la chaleur, SWAT, militaires | ✅ GD §5 (pistolet, mitraillette, fusil à pompe) | ✅ | ✅ `PoliceForces.csv` (`armes_paliers`, `armes`) | ✅ `ArmePour`, `Equiper` | ✅ armes de S8 | — | ✅ | ✅ S8 (`ServeurDonnerArme`, munitions sans fin d'une IA) | ✅ `.Allure`, `.Tables` | ❓ | ✅ | ⏳ |
| R1 Policier IA à terre (jamais au point de départ) | ✅ T08c E11 | ✅ | — | ✅ mode de jeu | — | — | ✅ | ✅ S5 (santé) | ✅ T08c `.Reapparition` | — | ⏳ | ⏳ |

## Se renseigner (étape 1)

Recherche du 11/11 (agent de recherche ; sources ouvertes, liens dans le relevé `Saved/Claude/S10/recherche.md`) :

- **R1 GTA V** : NOOSE en hélicoptère dès 3 étoiles, au sol à 4 étoiles (3 par véhicule) ; armée seulement autour de Fort Zancudo. Environ 8 modèles de police, SWAT compris (`s_m_y_cop_01`, `s_m_y_swat_01`…), variés par pièces combinées (pièce 3D + texture) (wiki GTA, docs FiveM, LSPDFR).
- **R2 Payday 2** (code du jeu, `groupaitweakdata.lua`) : annonce 30 s (45 s en fin de casse), montée 35 s, pleine attaque 40 à 160 s ; pause entre deux assauts 60, 45 puis 30 s ; 14 à 17 policiers en vie pour 1 joueur, ×2 à ×4 selon le nombre de joueurs ; bannière « Police Assault in Progress ». Unités spéciales reconnaissables à la silhouette (Shield, Bulldozer).
- **R3 Payday 3** : SWAT lourds à la dernière vague ; Shield 160 de vie et 180 d'armure.
- **R4 Fin du temps** : *Escape from Tarkov*, « Missing in Action », équipement perdu ; *Hunt: Showdown*, chasseur perdu s'il n'est pas sorti, alerte chaque minute à partir de 5 min ; *The Division* (Dark Zone) : paliers de 2 min.
- **R5 Poursuivant invincible** : Mr. X (*Resident Evil 2*) va bien moins vite que le joueur qui court ; on le sème en courant puis en se cachant ; Nemesis (*RE3*) plus rapide, on ne fait que l'étourdir.
- **R6 Protection à la réapparition** : *Call of Duty* 4 s, *Fortnite* 5 s, *Roblox* réglable (exemple 20 s) ; retenu pour le commissariat : 15 s du créateur (T08c, choix 5.1 B), perdue au premier coup.
- **R7 Variété des foules** : *Assassin's Creed Unity* (pièces échangées sans qu'on le voie), *Hitman* (personnages génériques, tailles variées), *Watch Dogs Legion* (apparence générée), GTA V (pièces combinées).

Méthode technique (UE 5.8, en-têtes vérifiés) :
- pièces en Leader Pose sur le mannequin (`SkinnedMeshComponent.h`, `SetLeaderPoseComponent`) : celle de TP1 (`Source/HotPoint/Personnages/HotPointAssemblage.h`), corps des packs police et soldat = proportions de Manny (vérification TP1 du 06/11, `Saved/Claude/TP1/squelettes.csv`) ;
- composant répliqué ajouté par le serveur (`ActorComponent.h`, `SetIsReplicated`), comme `UHotPointApparenceEtat` de TP1 ;
- matière par-dessus (`MeshComponent.h` l.56, `SetOverlayMaterial`) pour le reflet de protection ;
- marche : `AIController.h` l.187 (`MoveToLocation`) ; sans maillage, `AddMovementInput` ; touches coupées chez le joueur : `PlayerController.h` l.1068 (`ClientIgnoreMoveInput`) ;
- réapparition : `GameModeBase.h` l.435 et l.443 (`RestartPlayer`, `RestartPlayerAtTransform`).

## Les éléments et les décisions (étape 2)

Règle « décider soi-même » (`CLAUDE.md`) : chaque décision dit sa raison et son jeu de référence.

### A1 à A4 — L'allure

- **Ce que c'est** : `UHotPointAllureForce`, un composant que le serveur pose sur le personnage d'un agent IA, avec une allure tirée au sort : tenue (selon son poids), couvre-chef, visage, lunettes, teinte de peau (les 8 de la palette commune), coupe, barbe, couleur des poils. Chaque machine qui dessine construit les pièces ; un serveur dédié n'en construit aucune.
- **Tenues** (`Data/PoliceTenues.csv`, pièces dans `Data/PolicePieces.csv`) :
  - police : **patrouille** (chemise bleue, gilet de service, « POLICE » dans le dos ; poids 4), **été** (manches courtes ; 3), **intervention** (gilet lourd noir, pantalon à poches ; 2) ; casquette, casquette souple, casquette plate, béret, bonnet ou tête nue ; lunettes de soleil parfois ;
  - SWAT : **lourd** (casque à visière, cagoule ou masque à gaz, gilet lourd, « POLICE » noir dans le dos ; 3), **assaut** (casque du pack soldat noir, casque audio ou lampe, lunettes de protection, gris urbain ; 2) ;
  - militaires : **combat** (treillis vert sans drapeau, porte-plaques, radio, casque, jumelles de nuit relevées ou casque audio ; 3), **patrouille** (pull de treillis, équipement sable, sac ; 2).
- **Décision D1 — tout policier et tout SWAT porte « POLICE » dans le dos** (le panneau du pack Modular_Police). Raison : la tenue de voleur « cagoule » est faite de la veste noire du pack soldat ; un SWAT dans la même veste serait confondu avec un voleur (tirs entre camps, injustice). Repère : *Payday 2*, où chaque unité se lit à sa silhouette ; GD §2 (police en bleu). Les SWAT ne prennent donc du pack soldat que le casque, ses accessoires, les gants, la radio et les lunettes.
- **Décision D2 — anti-clones** : une allure qui ressemble (même tenue, même couvre-chef, même visage, même peau) à une IA de la même force déjà en jeu est retirée, 8 tirages au plus. Repère : GTA V et *Assassin's Creed Unity* (pièces combinées) ; recommandation de la recherche : jamais deux allures identiques à portée de vue.
- **Décision D3 — corpulence moyenne pour les IA** : les pièces des packs n'ont pas les formes de corpulence de TP1 (seules ses copies les ont) ; une corpulence forte ferait traverser la chemise par le gilet. La variété vient de la tenue, du couvre-chef, du visage, de la peau et des poils (7 policiers : 0 clone, essai `.Tables`).
- **Contenu** : aucun insigne réel (GD §13) : le panneau dit seulement « POLICE » ; les drapeaux du treillis vert sont coupés dans des instances à nous (`Tools/police/materiaux.py`, méthode de TP1) ; teintes noire, sable et verte du pack soldat par les matières sœurs du catalogue (`MI_Armor_Green` → `MI_Armor_Black`).
- **Si ça rate** : une pièce introuvable est sautée (journal) ; une force sans tenue reste en mannequin (journal) ; jamais de plantage.

### S1 à S4 — Les SWAT

- **S1 renforts** (GD §3) : 1 SWAT par voleur recherché au palier 3, 2 au palier 4, **6 au plus** ; ils arrivent hors de vue entre 60 et 150 m de la zone donnée par la piste, un toutes les 2 s, et cherchent comme les policiers IA (T07a) avec une vue de 50 m sur 100° (police : 40 m sur 90°). Ils ne prennent pas de place de police.
- **S2 départ** : 90 s après la perte de la piste (GD §3), ceux qui ne voient personne d'abord.
- **S3 alerte à 35:00** : la phase passe à « Alerte » ; `UHotPointForces::OnPhase` est diffusé (serveur) et la phase est dans l'état répliqué (clients) : la sirène d'état d'urgence (S12 ambiances) et le bandeau (interface) s'y branchent.
- **S4 assaut à 40:00** (GD §1 : 12 au plus) : **2 SWAT par voleur libre**, en **ratissage** autour de chaque voleur (sa position à 100 m près, revue toutes les 30 s : ils fouillent le quartier, ils ne voient pas à travers les murs) ; les pertes sont remplacées **par vagues toutes les 60 s**.
  - Décision D4 : le ratissage. Raison : « en force, partout sur la carte » (GD §1) sans tricher : le voleur sait que l'assaut vient, il peut encore se cacher ou passer en voiture. Repère : *Payday 2* (assaut sans fin, pause de 60 s entre deux vagues en Normal) ; *GTA V* (NOOSE à 4 étoiles).
  - Les SWAT ne tirent pas encore : le tir des IA est celui de T07b (session armes et IA), qui lira la ligne SWAT.

### M1 à M5 — Les militaires et la fin

- **M1 arrivée à 44:00** : **2 par joueur libre** (voleur ou policier), **16 au plus**, hors de vue entre 70 et 140 m, un par seconde.
  - Décision D5 : 16 au plus. Raison : il ne reste qu'une minute ; 16 suffisent à boucler 14 joueurs et tiennent le budget (essai `.Charge`). Repère : *Hunt: Showdown* et *Tarkov* (la fin du temps est une menace, pas une armée).
- **M2 poursuite** : il marche sur le joueur libre le plus proche (revu chaque seconde) à **4,5 m/s, 75 % du sprint** (6 m/s, `Joueur.csv`), sans courir ni grimper ; sans maillage de navigation, tout droit.
  - Décision D6 : 75 %. Raison : on doit pouvoir s'échapper en courant tant qu'on a de l'endurance, en voiture, par les toits ; repère : Mr. X (*Resident Evil 2*), plus lent que le joueur qui court ; recommandation de la recherche : 75 %.
- **M3 arrestation** (GD §1) : **à moins de 3 m pendant 2 s** sans interruption ; un joueur au volant d'une voiture qui roule échappe ; à l'arrêt (moins de 5 km/h, la règle de la voiture saisie, GD §10), il est arrêté et le moteur de la voiture casse. Arrêté : **hors de la partie** : immobile, plus de dégât, ses touches de marche coupées ; l'état répliqué le dit à tous. `UHotPointForces::OnArreteParMilitaires` (serveur) : S5 y pose la posture à genoux, S6 le butin et l'équipement perdus (GD §1 : sauf la poche sûre).
- **M4 intouchables** (GD §1, colonne `intouchable`) : aucun dégât ne compte (`UHotPointSante::ServeurDefinirIntouchable`). Ils ne tirent pas.
- **M5 fin à 45:00** : tout joueur encore libre est arrêté (GD §1), plus aucune arrivée.

### H1 — L'horloge de partie

- Aucun système de partie n'existe encore (T10) : l'état-major compte le temps depuis le départ du monde ; `ServeurCaler(heure)` le recale (futur système de la partie, essais). Commande pour l'essai du créateur : `HotPoint.Forces.AllerA 39:30` (ou `2370`).
- `HotPoint.Forces` (réglage console) : 0 jamais, **1 oui sauf pendant les essais automatiques des autres tâches** (ils ne s'attendent pas à des SWAT), 2 toujours.
- L'état répliqué `AHotPointForcesEtat` (toujours pertinent) : phase, heure de partie calée sur l'heure du serveur, joueurs arrêtés. Un joueur qui arrive en cours de partie le reçoit à son arrivée.

### P1 — Les policiers IA postés (demande de S13, 11/11)

- GD §6 « Les gardes » (décision 7 = B) : les policiers IA postés sont pris sur les places de police libres **après la poursuite** (elle passe d'abord), **un seul lieu à la fois**, et ne quittent pas leur poste.
- `UHotPointPolice::DefinirPoste(Lieu, Nom, Repère, bActif)` : le lieu (la banque de S13, `GARDE_1` et `GARDE_2`, de 9 h à 17 h) dit où et quand ; le central pose un policier IA habillé en police sur chaque poste ouvert tant qu'il reste une place, et le retire quand le poste ferme ou que la poursuite a besoin de la place. Sa « zone » est son poste : il y reste et repère comme les autres.

### J1 — La police jouable (TP1)

- Le policier joueur (débloqué au niveau 12 du voleur) s'habille par l'écran de création de TP1 (`Data/Personnages`). Ajouts de S10 : la tenue `UNIFORME` (par défaut) reçoit le **gilet de service** (GD §6 : +100 d'armure à chaque réapparition, donc toujours porté), le **panneau POLICE** dans le dos et le **ceinturon** ; trois tenues de plus : **casquette souple**, **béret**, **casquette plate**. La chemise à **manches courtes** est écartée (11/11) : la règle de TP1 « sous un haut, ni torse ni bras du corps » (essai `HotPoint.TP1.Donnees.Regles`, bras qui dépassaient sur les photos du 06/11) ; une manche courte laisserait le bras du corps sous l'épaule, à vérifier en photo avant de la rouvrir.
- Méthode : celle de TP1 pour les formes de corpulence (le joueur choisit sa corpulence : une pièce sans formes traverserait la chemise) : `Tools/personnages/sortir_maillages.py`, `corpulence.py` (Blender), puis `Tools/police/morphs_joueurs.py` (la 3e étape de TP1, limitée aux 6 pièces de S10 ; seuil de forme vide 0,05 cm au lieu de 0,01 : le béret bouge de 0,01 cm, forme refusée par Unreal : les copies de TP1 ne sont pas rouvertes) ; copies dans `/Game/Personnages/Pieces/<PIECE>/`, comme toutes les pièces des joueurs (essai `HotPoint.TP1.Donnees.Tables`).

### E1 — Les armes des forces (demande de la coordinatrice, S8 fini le 11/11)

- Décision (GD §5, repère *GTA V* : la police monte du pistolet à la mitraillette puis au fusil à pompe et à la carabine, l'armée a les armes lourdes) : **police** IA = l'arme du palier le plus haut des recherchés (pistolet, mitraillette, fusil à pompe aux 3 et 4 ; la mitrailleuse est laissée aux militaires) ; **SWAT** = fusil d'assaut ; **militaires** = fusil d'assaut ou mitrailleuse au sort (ils ne tirent pas : ils arrêtent, GD §1).
- `UHotPointPolice::ArmePour(Force)` lit `Data/PoliceForces.csv` (`armes_paliers` pour la police, `armes` au sort pour les autres) ; `UHotPointPolice::Equiper(Pion, Arme)` passe par S8 (`ServeurDonnerArme(Arme, -1, true)` puis `ServeurChoisirArme`) : une IA ne laisse rien au sol et a ses munitions sans fin ; le pistolet du kit reste à l'étui. Le central rééquipe ses policiers de poursuite quand la chaleur monte (l'arme voulue n'est cherchée que s'il y a un policier à équiper).

### Relecture indépendante (étape 11, 11/11) : 21 points, tous corrigés

- Place de la cour « libre » jugée dans le repère de la place (une voisine à 2,6 m ne bloque plus le retour) ; reflet de protection reposé sur les pièces arrivées après (essai : toutes les pièces de l'invité) ; la fin de la protection ne rend pas touchable un joueur menotté ou arrêté entre-temps ; SWAT inscrits au central (jauge du voleur, scènes de crime de S4, retraits) ; arrêté par les militaires = **spectateur** (il ne marche, ne tire, ne frappe ni n'agit plus ; son personnage reste là) ; 45:00 arrête aussi les joueurs sans personnage ; un personnage en voiture est bien vu comme arrêté ; une apparition ratée ne se retente qu'au prochain intervalle ; un policier dont l'apparition au commissariat échoue apparaît par le moteur ; un militaire à terre n'est jamais refait au point de départ ; la phase arrive aussi aux clients par un événement (`OnPhase` sur chaque machine) ; l'état répliqué est retenu chez le client ; matières sœurs cherchées une seule fois ; nom sans « _ » protégé ; cuisson des dossiers chargés par leur chemin (`Config/DefaultGame.ini`, 42ac764) ; chaque militaire garde sa cible et les militaires se répartissent (2 par joueur) ; essai de charge avec 16 vrais militaires ; agents comptés comme « bots » (`IsABot`) dans les états de joueurs : à filtrer par l'interface et les scores (dit à la coordinatrice).

### R1 — Un agent IA à terre

- Un policier IA ou un SWAT à terre depuis 30 s (santé, S5) n'est plus refait au point de départ de la carte : le mode de jeu le donne au central, qui le retire ; un autre viendra près de la zone s'il en manque (T08c E11, demande ancienne à Ibrahim, faite ici).

## PAUSE 13/11 : fait / reste / prochaine étape

- **Fait** : 2e tour (0e86a9cc) : police jouable, policiers postés, armes de S8 pour les forces, T07s 8/8, T08c 6/6, T07a 6/6 verts ; comparaison pack de police IA / Narrative / notre police (4e23ce0f, section suivante) ; règle « police IA en voiture » dans GAME_DESIGN §3.
- **Ce qu'on reprend** : du **pack** : la poursuite en voiture (traînée de points, 5 traits d'évitement, dépassement, marche arrière, remise sur roues, sirène et gyrophares), les renforts par niveau (intervalle, plafond de voitures), l'arrestation d'une voiture coincée ; de **Narrative** : le cerveau de combat des policiers à pied (jetons d'attaque, choix d'action par score, couvertures), avec le tir de S8 ; de **GameAnimationSample** : plaquages et prises (avec S5).
- **Ce qu'on garde de notre police** : chaleur 0-100 à 4 paliers, piste et point chaud, central et 7 places, repérage, arrestation à pied (menotté 2 min 30), allure des forces, SWAT à 40:00 et militaires à 44:00, commissariat.
- **Reste** : lots A à D (rien codé) ; essai du créateur des forces (`HotPoint.Forces.AllerA 39:30`).
- **Prochaine étape** : lot A (policiers IA à pied qui tirent), brouillon dans `Saved/Claude/S10/brouillon`, compilation par la file ; puis lot B quand S2 a une voiture de police roulante et S9 les routes à 2 km².

## Comparaison du 13/11 : pack de police IA du créateur, IA de Narrative Pro, notre police

> Demande du créateur (13/11) : « le comparer à notre système actuel, mais je pense que l'asset que j'ai donné est meilleur pour tout ce qui est armé, SWAT, IA ». Consigne : `TASKS/SOUS-SESSIONS-ASSETS-1111.md` §11. Lu sur les fichiers seulement (noms des variables et fonctions des Blueprints, en-têtes C++ de Narrative), sans essayer les packs.

### Les six questions (`TASKS/_METHODE.md` §2)

1. **Étape** : 4 et 5 de `PROCEDURE.md` (lieux à braquer, puis première partie complète) : sans police qui tire ni police en voiture, une partie n'a pas de vraie menace.
2. **Règle** : GD §1, §3, §5, §9 : le serveur décide, 7 places de police (joueurs ou IA), chaleur 0-100 à 4 paliers, menotté 2 min 30, SWAT à 40:00, militaires à 44:00. Une police IA **en voiture** est une règle nouvelle (décision plus bas).
3. **Existant** : `Content/PoliceAI` (pack, 5,3 Go hors Git), Narrative Pro installé (`Plugins/NarrativePro`, lié au module par S16 ; `AHotPointPersonnage` hérite déjà de `ANarrativePlayerCharacter`), GameAnimationSample (`D:\Hot Point\Assette\Exemples\GameAnimationSample\…\Interactions\{Takedowns, Tackle, Shoves}`), notre code `Source/HotPoint/Police` (T07a, T07s, T08c) et l'arrestation de S5 (T08a).
4. **Fini quand** : un bandit recherché au palier 2 est poursuivi par une voiture de police IA, puis à pied par des policiers IA qui tirent à couvert, et il est menotté ; vu pareil par 2 joueurs (essai réseau), et à l'écran (capture).
5. **Risques** : réseau (le pack est un Blueprint solo, rien n'est répliqué : tout est à reloger côté serveur) ; images par seconde (14 joueurs + 7 policiers + 12 SWAT : les jetons d'attaque de Narrative limitent les tireurs) ; autres sessions (voitures S2, circulation S3, carte S9, tir S8/S16, arrestation S5).
6. **Du créateur** : rien pour la comparaison ; plus tard, son essai (note sur 20) de la poursuite.

### Ce que contient vraiment le pack `Content/PoliceAI` (noms lus dans les fichiers)

- **Que de la police en voiture.** Aucun policier à pied, aucune arme, aucun SWAT, aucun militaire (confirmé : 4 Blueprints d'IA, tous des véhicules : `BP_AI_Police` et 3 voitures de circulation).
- `BP_AI_Police` : mode patrouille (suit une voie `BP_StreetLane`, `PatrolSpeedLimitMPH`) et mode poursuite (`AI_ChaseMode`) ; **5 traits vers l'avant** (centre, gauche, droite, gauche-centre et droite-centre pour les véhicules) pour éviter murs et voitures, dépasser (`Dodge Traffic or Police Vehicles`) ; volant plus précis près du joueur ; marche arrière quand la distance à l'obstacle ne grandit plus ; voiture retournée remise sur ses roues ; détruite si bloquée trop longtemps ; gyrophares (2 séquences) et sirène pendant la poursuite.
- `BP_ChasedVehicleTrace` : une **traînée de points** (spline) laissée par la voiture poursuivie, que la police suit ; renforts : un **intervalle d'apparition par niveau** (`Level 1…5 Police Spawn Interval`), un **plafond de voitures** (`Max Police AI Spawn Number`), une classe de voiture pour les niveaux 1-4 et une pour le niveau 5.
- `BP_Pawn_SportsCar` (le joueur) : devient recherché s'il **percute la police**, ou s'il est **vu** en excès de vitesse ou au **feu rouge** ; le **niveau (0 à 5) suit le nombre de voitures qui le poursuivent** ; **arrêté** quand une voiture de police est dans une capsule autour de lui et qu'il est arrêté (`Arrested Zone Capsule Trace`, `Has Police Stopped Player?`).
- `BP_PoliceChaseGameMode` : presque vide (classe du joueur). Interface : étoiles et écran « arrêté ».

### Tableau par fonction (le meilleur des trois)

| Fonction | Notre police | Pack PoliceAI | IA de Narrative Pro | Choix (raison ; jeu de référence) |
|---|---|---|---|---|
| Patrouille | aucune : la police IA n'apparaît que pour un recherché | voitures sur voies en spline, limite de vitesse | activité `Patrol` + points de patrouille (à pied) | **pack** pour les voitures (lot B, sur les voies de S3), **Narrative** pour les policiers postés à pied ; *GTA V* : voitures de patrouille dans les rues |
| Poursuite en voiture | rien | traînée de points, 5 traits d'évitement, dépassement, marche arrière, remise sur roues, sirène | `DriveToDestination` (simple trajet) | **pack**, réécrit en C++ côté serveur sur notre voiture DriftVehicleKit (lot B) ; *GTA V*, *Need for Speed Most Wanted* |
| Niveaux de recherche | chaleur 0-100, 4 paliers, piste et point chaud, plusieurs recherchés | 0 à 5, réglé par le nombre de voitures qui poursuivent (circulaire), un seul joueur | aucun | **le nôtre** (nettement meilleur : multijoueur, piste, oubli) ; on prend du pack **l'intervalle de renfort et le plafond de voitures par palier** (colonnes de `Police.csv`) |
| Ce qui rend recherché | actes de chaleur (GD §5) dont « percuter un policier », « voler une voiture de police » | choc avec la police ; excès de vitesse ou feu rouge vus | aucun | **le nôtre** ; excès de vitesse et feu rouge **non** (jeu de braquage, pas de code de la route ; *GTA Online* ne recherche pas pour la vitesse) |
| Renforts | à pied : 2 / 4 / 6 / 7 par palier dans les 7 places ; SWAT aux paliers 3-4 | voitures à intervalle par niveau | `NPCSpawner` | **le nôtre + le pack** : une voiture de police IA occupe **une place de police** ; son conducteur descend et continue à pied quand le recherché est à pied (*GTA V*) |
| Herse (palier 2), barrage (palier 3) | prévus au GD, pas codés | non | non | **le nôtre**, à coder après le lot B |
| Arrestation | à pied : plaquage + menottes 2 min 30, serveur (S5, T08a) | « zone d'arrestation » autour d'une voiture arrêtée | non | **le nôtre** à pied ; **le pack** pour une voiture coincée et arrêtée (*Need for Speed* « Busted »), qui mène aux menottes ; gestes des prises et plaquages de **GameAnimationSample** (avec S5) |
| Tir à pied | **aucun** : nos policiers IA arrivent, cherchent, repèrent, mais ne tirent pas | aucun | **oui** : `BPA_Attack_Ranged`, `ShootAndStrafe`, `ShootFromCover`, `ThrowGrenade`, `Investigate` ; **jetons d'attaque** (N tireurs à la fois), couvertures générées, perception vue et ouïe, équipes | **Narrative** (lot A) ; *The Division*, *Payday 2* (policiers qui se couvrent et avancent par vagues) |
| SWAT (40:00) | état-major, vagues, ratissage, quotas (T07s) | non | profils `AC_RunAndGun`, `AC_Marksman`, grenade | **le nôtre** pour quand et combien ; **Narrative** pour le combat des agents (lot D) |
| Militaires (44:00) | arrestation au contact, intouchables, ne tirent pas | non | `FollowCharacter` | **le nôtre** (règle du jeu : ils arrêtent, ne tirent pas) |
| Gyrophares, sirène | — | séquences de lumières, 2 sirènes | — | **pack** : sons à S1, matériaux de feux à S2, séquence dans notre voiture (lot B) |
| Réseau | serveur partout, essais à 2 et dédié | **solo, rien de répliqué** | IA au serveur, personnages et GAS répliqués | logique du pack **réécrite au serveur** ; Narrative tel quel |

**Bilan** : le créateur a raison pour l'IA armée (Narrative, son asset, remplace notre « repérage sans tir ») et pour la poursuite en voiture (le pack, que nous n'avions pas). Le pack n'a ni arme ni SWAT : pour ça, c'est Narrative qui gagne. Nos niveaux de recherche, notre arrestation à pied et nos règles de 40:00 et 44:00 restent (plus riches et multijoueurs).

### Décision : la police IA en voiture entre dans le jeu (règle nouvelle, 13/11)

- **Quoi** : aux paliers 2 à 4, une partie des policiers IA arrive **en voiture de police** (sirène, gyrophares) et poursuit le recherché qui roule ; quand il est à pied, le conducteur descend et continue à pied. Une voiture = une place de police (7 au total, joueurs compris). Une voiture qui coince le recherché à l'arrêt quelques secondes l'arrête (menotté 2 min 30, GD §9).
- **Raison** : les voleurs fuient en voiture (volée ou du garage) ; sans police en voiture, une fuite est sans risque. **Référence** : *GTA V* (voitures de patrouille puis poursuite, agents qui descendent), *Need for Speed Most Wanted* (coincer pour arrêter).
- **Chiffres de départ** (à régler au CSV) : palier 1 : 0 voiture ; palier 2 : 1 ; palier 3 : 2 ; palier 4 : 3 ; renfort au plus toutes les 20 s ; une voiture bloquée 8 s est retirée hors de vue.

### Plan de reprise (chemin principal d'abord, un lot à la fois)

| Lot | Contenu | Dépend de | Preuve |
|---|---|---|---|
| **A** | Policiers IA à pied qui **tirent** : le cerveau de combat de Narrative (jetons d'attaque avec vol, choix d'action par score : poursuivre, tirer à couvert, contourner ; générateur de couvertures `NarrativeTileCoverGenerator`, appelé tel quel depuis notre contrôleur) ; **le tir passe par S8** (`UHotPointArmes::ServeurTirer`, déjà appelable par une IA côté serveur : mêmes dégâts, même règle serveur, mêmes essais que les joueurs) ; notre allure, notre central et notre repérage gardés | rien de bloquant (S16 informé) | essai réseau à 2 et dédié ; capture |
| **B** | **Police en voiture** : contrôleur serveur en C++ d'après `BP_AI_Police` et `BP_ChasedVehicleTrace` (traînée, 5 traits, dépassement, marche arrière, remise sur roues, sirène), sur une voiture de police DriftVehicleKit | S2 (voiture de police `vehicle13` roulante), S9 (routes de la carte à 2 km²), S1 (sirène) | essai réseau ; capture ; essai du créateur |
| **C** | Arrestation d'une voiture coincée ; gestes de plaquage et de prise | S5 (T08a) | essai réseau |
| **D** | SWAT et militaires sur le même cerveau que le lot A (profils de combat), nos règles de 40:00 et 44:00 inchangées | lot A | essais T07s |

### Lot A (T07b, 13/11) : les policiers IA interpellent et tirent

- **Règle** (GD §5 « Posture ») : un recherché pour des **délits** est « à interpeller » : le policier IA court, le **plaque** et le **menotte** (arrestation de S5 : `ServeurPlaquer`, puis `ServeurMenotter` après le temps des menottes d'`Arrestation.csv`), sans tirer ; une **violence** (colonne `violence` de `ChaleurActes.csv`) le rend « armé » : la police IA **tire** ; la posture retombe quand il perd un palier sans nouvelle violence ; plaqué ou à terre, on le menotte. La posture n'existait pas dans le code : le central la tient (`UHotPointPolice::EstArme`, d'après `OnCrime` et `OnChaleurChangee`).
- **Repris de Narrative Pro** (son IA de combat, lue dans `Plugins/NarrativePro/Source/NarrativeArsenal/…/AI`) : les **jetons d'attaque** (N tireurs au plus par cible, jeton **volé** par un agent nettement plus près, rendu après un temps, repos avant d'en redemander : *Payday 2*) ; la **décision toutes les 0,25 s** entre tirer, avancer, se couvrir ; les **types de couverture** (basse : bas caché de la cible, haut dégagé pour tirer debout ; haute : tout caché), cherchés à la volée sur notre maillage (16 points autour de l'agent, à distance de tir, pas sur un collègue). Pas sa grille de couvertures (elle exige `ANarrativeRecastNavMesh` : changer le maillage de tout le jeu), pas son personnage IA (2e voie de dégâts).
- **Le tir** : `UHotPointArmes::ServeurTirer` de S8 (au serveur), avec l'arme donnée par `Equiper` ; erreur de visée de l'agent (cône) plus grande sur une cible qui court ; rafales ; jamais à travers un collègue ou un civil (trait libre jusqu'à la cible) ; rechargement.
- **Chiffres de départ** (`Data/PoliceForces.csv`, 13 colonnes `combat_*`, `couverture_rayon_m`, `course_cm_s`) : police 2 tireurs par cible, jeton 4 s, repos 1,5 s, vol à 30 % plus près, erreur 3,5° (+0,5° par m/s), rafales de 2 à 4, pause 0,8 s, tir entre 6 et 25 m, couverture cherchée dans 12 m, course 6 m/s ; SWAT 3 tireurs, jeton 5 s, erreur 2°, rafales de 3 à 5, tir jusqu'à 30 m ; militaires 0 (ils ne tirent pas).
- **Interrupteur** `HotPoint.Police.Combat` (0 jamais, 1 sauf pendant les essais automatiques des autres tâches, 2 toujours), comme `HotPoint.Forces` : les essais des autres ne changent pas.
- **Essais** : `HotPoint.T07b.Interpeller` (posture ; plaqué et menotté sans tir), `.Tirer` (4 policiers, 2 tireurs au plus, couverture derrière un muret, mis à terre puis menotté sans tir de plus), `.Reseau` et `.ServeurDedie` (tirs au serveur, santé et effets vus par l'invité). Sur la carte du quartier (maillage de navigation).
- **Résultats (13/11, compilations S10-A 11:2x et S10-A2 14:27, code 0)** : `HotPoint.T07b.*` **4 sur 4 verts** : interpellé, plaqué puis menotté en 6,3 s sans aucun tir ; « armé » derrière un muret : à terre après 5 s et 26 tirs, **2 jetons au plus**, couverture trouvée, puis menotté sans tir de plus ; en réseau (écoute et serveur dédié) l'invité voit les tirs et ses effets, sa santé baisse. Non-régression : `T07a.*` 6 sur 6 verts. Journal : `Saved/Claude/S10/essais/lotA2/tests.log`.
- **Deux défauts trouvés par l'essai `.Tirer`, corrigés** : un policier IA retirait sur un menotté (il n'est plus « à terre ») → plus d'action sur une cible qui n'en est plus une ; chaque tir d'un policier IA diffuse un crime (S8, `RAFALE_MITRAILLETTE`) et le rendait « armé » → la posture ignore les auteurs de l'équipe Police (S8 prévenu : à lui de dire si un tir de policier est un crime).
- **Cour du commissariat (13/11)** : caméra dôme `CAMERA_COUR` retirée (demande de S9 : elle flottait, la cour de la carte n'a pas de mur à cet endroit). S2 a ajouté sa voiture de police `car_059` (Kestrane Sentinelle) en tête de liste : 11 modèles pour 10 places, `car_023` n'apparaissait donc plus → retirée de la liste (GD : 10 places), aucun changement à l'écran.
- **T07s après le lot A (14:33)** : 8 sur 9 verts (`Tables` revenu vert avec les 10 voitures). `T07s.Charge` rouge **sans lien avec le lot A** : l'habillage d'un agent à l'apparition mesure 4,2 à 4,6 ms selon les tours (plafond 4 ms ; machine chargée par les essais des autres, pièces des packs plus lourdes). Suite prévue au lot D : étaler l'habillage sur plusieurs images (une pièce par image) plutôt que monter le plafond.
- **Pas encore** : preuve à l'écran (capture du vrai lanceur, police IA qui tire), essai du créateur.

### Animations des policiers à pied (consigne §21, 13/11 soir)

- **Cherché d'abord** (sources 1 à 3, par noms de fichiers) : viser, tirer, recharger, sprinter, couverture basse, grenade (TPS/FPS), monter et descendre de voiture (CIA), à terre et blessé (IRAP), se relever sont déjà reciblés. **Touché debout** (`/Game/Characters/Mannequins/Anims/Rifle/HitReact`, `MM_HitReact_*`) et **mort** (`…/Anims/Death`, `MM_Death_*`, 4 côtés) sont déjà sur le squelette de Manny : rien à recibler. Le pack de police IA n'a aucune animation de personnage. Détail : note `s10-animations-manquantes.md`.
- **Reciblé** (`Tools/police/recibler_police.py`, même méthode et mêmes contrôles que S11, recibleur `RTG_GAS_Police_vers_Manny`) : 12 prises à deux de Game Animation Sample dans `/Game/Animations/Reciblees/GameAnimationSample_Police`. **Plaquage en courant** (`M_relaxed_ragdoll_tackle_run_{F,B,L,R}_Lfoot_{A,V}` : A le policier, V le voleur) et **prise par-derrière jusqu'au sol** pour les militaires (`M_relaxed_takedown_{stand,run}_B_{A,V}_`). Mouvement racine activé : la prise avance, le jeu la joue sur place. Contrôles : dos à 0,9-1,9° de la source ; avant-bras à 11,6-15,2°, le même décalage connu du coude entre UEFN et Manny que chez S11 (13,3° accepté).
- **Adapté** (source 4, pas de compte Mixamo ; `Tools/police/gestes_police.py`, même méthode que la pose « menotté à genoux » de S5 : pose existante, os orientés, bras à deux os, écrit image par image) dans `/Game/Police/Animations` :
  - `AS_Police_Menotter_AuSol` (4 s = `menottes_s`) : à genoux, buste penché ; les mains vont chercher les poignets dans le dos de l'homme allongé, les rapprochent, deux tractions, puis tiennent. Il a fallu 3 essais (à 45° puis 62°, les mains restaient 15 puis 11 cm trop haut ; le dos courbé de Manny mange l'angle).
  - `AS_Police_Couverture_Pencher_{G,D}_{Entree,Tenue,Sortie}` : la pose « viser debout au fusil » du pack TPS/FPS, buste incliné de 35° à gauche et 25° à droite (la pose de tir est déjà tournée vers la droite), entrée et sortie de 0,3 s, tenue d'1 s en boucle.
  - `AS_SeRendre_AGenoux` (4 s en boucle) : à genoux, mains croisées sur la tête, coudes écartés, souffle lent.
  - Contrôles tous verts : rien sous le sol, genoux au sol, mains sur les poignets à moins de 14 cm, mains sur la tête, tête sortie de plus de 15 cm sur le côté. Rapport : `Saved/Claude/S10/gestes_police.json`.
- **Photos** (`Tools/police/photos_gestes.py`, carte `/Game/Police/Tests/L_Gestes_Essai`, 10 vues) dans `Saved/Claude/S10/gestes/` (planches `planche.png`, `planche2.png`). Jugées correctes : menotter et se rendre sont nets, le plaquage et la prise par-derrière se lisent ; se pencher reste discret, à revoir à la première capture en jeu avec une arme en main. Aucun asset à demander pour l'instant.
- **Reste** : brancher ces animations dans le jeu (plaquer, menotter, se pencher, touché, mort : montages joués par le serveur et répliqués, avec S5 pour l'arrestation et S16 pour l'allure).

### Ce qui manque pour avancer

- Lot A : **fait, essais verts** (ci-dessus) ; reste sa preuve à l'écran. Décision : **cerveau de Narrative, tir de S8** plutôt que le personnage IA de Narrative entier (ses tirs passent par ses capacités GAS et sa propre vie, une deuxième voie de dégâts à côté de celle des joueurs, et S16 a relevé que son tir est décidé par le client pour les joueurs) ; référence *Payday 2* (peu de tireurs à la fois, couvertures). Note à S16 et S8 : `s10-police-swat-pour-s16-s8.md`.
- Lot B : une voiture de police roulante (S2) et les routes de la carte à 2 km² (S9).
- Les réglages chiffrés du pack (intervalles par niveau, plafond) sont dans les graphes : à lire dans l'éditeur au lot B (permis).

## Données (étape 3)

- `Data/PoliceForces.csv` : POLICE, SWAT, MILITAIRE (tenues, marche, vue, apparition, plafonds, par palier, par joueur, heures d'entrée et de fin, annonce, renforts, retrait, arrestation, intouchable).
- `Data/PoliceTenues.csv` : 7 tenues (pièces fixes, réserves de couvre-chefs, visages, lunettes, coupes, barbes, part de barbus, poids).
- `Data/PolicePieces.csv` : 54 pièces (emplacement, maillage, matière, teinte NOIR, SABLE ou VERT, ce qu'elle cache).
- Tables livrées : `/Game/Police/Donnees/DT_*` (`Atelier.CreerTablesPolice`).

## Fichiers

- **Les miens** : `Source/HotPoint/Police/` (`HotPointForcesDonnees`, `HotPointAllure`, `HotPointForces`, `HotPointMilitaireIA`, `HotPointCommissariat`, `HotPointPolice`, `HotPointPolicierIA`, `Tests/HotPointForcesTest.cpp`), `Data/Police*.csv`, `Content/Police/`, `Tools/police/`, cette fiche et T08c ; dans `Player/HotPointJeuGameMode.*`, la seule fonction `RestartPlayer` (accord de la session d'origine du 06/11, T08c).
- **Demandés aux autres** (notes partagées du 11/11, dossier `side-session-notes/local_a5e1a656…`, fichiers `s10-police-swat-pour-*.md`) :
  - S5 blessés-menottes : sur `OnArreteParMilitaires`, la posture « menotté à genoux » sans libération (son `ServeurMenotter(…, false)` exige un recherché plaqué : une entrée sans ces conditions) ;
  - S6 sacs : sur `OnArreteParMilitaires`, butin et équipement emportés perdus (sauf la poche sûre) ;
  - S12 ambiances : la sirène d'état d'urgence sur `OnPhase` (Alerte), et le grondement de l'assaut ;
  - coordinatrice : l'interface (bandeau « Assaut », compte à rebours) et le futur système de la partie appellent `ServeurCaler` ; les agents IA sont des « bots » dans les états de joueurs (`IsABot`) : l'interface et les scores les filtrent ;
  - S8 armes-tir (`s10-police-swat-pour-s8-armes.md`) : places de rangement des 4 armes nouvelles dans `Data/Personnages/PointsArme.csv` (`HotPoint.TP1.Donnees.Armes` rouge depuis 8be721b0) ; cadence de la rafale qui dépend des images par seconde (`HotPoint.T05c.Reseau` : 9 tirs à 43 images/s) ;
  - S13 commerces-banque : `DefinirPoste` est livré (les gardes de la banque) ; S2 : « E — Monter » pour un policier sur une voiture de police garée ; S9 : le rez-de-chaussée de COMMISSARIAT_1 ouvert.

## Essais (étape 9)

Fichier `Source/HotPoint/Police/Tests/HotPointForcesTest.cpp` : `HotPoint.T07s.Tables`, `.Allure`, `.Swat`, `.Assaut`, `.Postes`, `.Charge`, `.Reseau`, `.ServeurDedie`, et lot A `HotPoint.T07b.Interpeller`, `.Tirer`, `.Reseau`, `.ServeurDedie` (détail en tête du fichier). Rapport : `Saved/Claude/S10/essais/rapport.txt`. Suites voisines à garder vertes : `HotPoint.T07a.*`, `HotPoint.T08a.*`, `HotPoint.TP1.*`, `HotPoint.T05a.*`.

## Critères de fin

- [x] Compilation entière (`Build.bat -DisableAdaptiveUnity`) : code 0 (tours n° 25 et 33).
- [ ] `HotPoint.T07s.*` et `HotPoint.T08c.*` verts ; suites voisines vertes.
- [ ] Essai du créateur : `HotPoint.Forces.AllerA 39:30` dans la ville neuve, une note sur 20.

## Rapport de l'agent

- Fait (11/11) : recherche (`Saved/Claude/S10/recherche.md`), fiche, données, code (allure, état-major, militaires, horloge, commissariat), préchargement des pièces, 13 essais ; compilation entière verte ; 57/57 essais verts (dont les suites voisines).
- Mesures (`Saved/Claude/S10/essais/rapport.txt`) : apparition complète d'un agent 6,0 ms (dont habillage 2,6 ms, pièces préchargées), une fois ; état-major 0,04 à 0,10 ms par image ; 16 militaires 0,002 ms par image ; arrestation au contact après 2,02 s (pas avant 2 s) ; en réseau, un militaire parti de 8 m arrête l'invité en 4,8 s (écoute) et 6,5 s (dédié) ; l'invité voit les agents habillés 0,1 s après leur apparition, avec la même allure.
- Fait (11/11 soir, tour n° 33) : police jouable (7 lignes de `Data/Personnages`, 6 copies de pièces dont 3 avec formes de corpulence, `Atelier.CreerTablesPersonnages`), policiers postés, armes des forces, corrections de la relecture ; T07s 8/8, T08c 6/6, T07a 6/6.
- Trouvé au tour n° 33 :
  - `Copy-Item` garde la date du brouillon : la compilation a dit « à jour » sans rien compiler (2 s) ; fichiers remis à l'heure, puis compilation vraie (une erreur à moi, un `? :` ambigu entre `TObjectPtr` et pointeur, corrigée) ;
  - le béret ne bouge que de 0,01 cm avec la corpulence : forme vide refusée par Unreal (seuil 0,05 cm dans `Tools/police/morphs_joueurs.py`) ;
  - la tenue d'été à manches courtes enfreint la règle de TP1 (`HotPoint.TP1.Donnees.Regles`) : remplacée par la casquette souple, manches longues ;
  - un policier IA apparaissait parfois hors du maillage, sur une surface à 96 cm (`T07a.Arrivee`) : le secours de `ChoisirLieu` préférait un point hors maillage quand le chemin n'était pas encore confirmé ; maintenant : place libre (capsule), puis place du maillage sans chemin confirmé, puis secours, avec une ligne au journal ;
  - rouges venus d'ailleurs, notés dans la file : `TP1.Donnees.Armes` (S8 : rangement), `T05c.Reseau` (S8 : cadence ; un jeu lancé à côté occupait 4 cœurs, 43 images/s au lieu de 52), `T05a.ATerre` et `T07a.Apparition` par moments (`Data/PNJ/Foule.csv`, `Civils.csv` et `Gestes.csv` modifiés à 21 h 05 pendant mon tour : colonnes inconnues du code compilé), `T08a.DeplacementsReseau` une fois sur 5 (escalade en réseau, verte aux 4 autres passes).
- Trouvé : `UHotPointAllureForce` et une structure `FHotPointAllureForce` ne peuvent pas coexister (même nom pour Unreal) : structure renommée `FHotPointAllure` ; la compilation complète révèle un `#include` manquant chez S6 (`Sac/HotPointSacs.cpp`), prévenu ; l'essai T07a attendait encore 10 places de police (règle d'avant le 08/11 : 7).
