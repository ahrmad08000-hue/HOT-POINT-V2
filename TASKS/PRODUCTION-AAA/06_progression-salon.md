# 06 — Progression et salon

> Session Production, agent du lot 06, 15/11/2026 vers 18 h 30. Lu : `IDEES-CREATEUR-1511-pour-le-QG.md` (en entier), `_SOCLE-COMMUN.md`, `00_VISION.md`, `GAME_DESIGN.md` §3, §7, §15, §16, `TL2-salon-maquette.md` (en entier), `TL1-salon-boutique.md`, haut de `TJ1-joueur-rpg-engine.md`, `LISEZMOI.md` de la maquette, images `00_ensemble`, `01_accueil`, `06_competences`, `08_fin_voleur`, `accueil_style_valide` et l'exemple du créateur ; code de `Source/HotPoint/Salon` et `UI` (en-têtes), `Data/Salon.csv`, `Data/Boutique.csv`, `competences.js`. Tout ici est **proposition** : le QG écrit les règles.
>
> **Corrigée le 15/11 au soir** après la relecture adverse : alignée sur la section L du socle (L1, L2, L5, L6, L8, L11, L20, L24, L25, L26, L34, L35, L37), puis sur la **section M** (règle du créateur du 15/11, 19 h 49 : ce qu'on perd et comment on se rééquipe ; M1, M2, M3, M4, M5, M6, M7, M8, M9, M11), qui prime sur L et sur tout le reste. L3 (chiffre), L16, L18 et L19 sont remplacés par M8, M3 et M1. Puis, après 23 h 20, sur la **section P** (aucune voix, musique faite par le chef) : sons de (h) seulement.
>
> **Alignée le 16/11 sur la section Q** du socle (réponses du créateur) : M2 tranché (Q1 : tombe au sol 4 min) ; salon en **scène 3D au crépuscule**, vrais personnages et vraie voiture, **décidé par le créateur** (Q3) ; vente payante à prix modéré, rien contre de l'argent réel qui donne un avantage (Q4) ; le départ « dès 35:00 » (L1) est **à revoir** (extraction à tout moment, `96`).

## (a) Ce que le créateur a demandé

| Ses mots | Source |
| --- | --- |
| « La maquette (20/20) » | `IDEES-CREATEUR-1511` §1, 15/11 |
| « J'accepte le point 2 que tu as proposé » (victoire au compteur, +20 % d'expérience au camp gagnant) | idem §1, 15/11 |
| « L'interface que tu as générée je n'aime pas, trop enfantin, le rendu pas assez affiné et mature, voici ce que je propose comme exemple » (son image `exemple_createur_salon.png`) | `TL2` §0, 15/11 |
| « avant de lancer, oui, ça serait bien de connaître qui est le plus recherché, avec une prime un peu plus avantagée s'il est arrêté » | `IDEES` §3.6, 15/11 |
| « soit il retourne au menu, soit il regarde son équipe, voleur ou policier » | `IDEES` §3.5, 15/11 |
| « Un policier a droit de devenir SWAT mais il doit avoir de l'expérience et un titre qui se gagne avec des parties (comme un insigne de SWAT par exemple, qu'il pourra utiliser pour être SWAT, valable pour 3 parties), mais suivre toujours une logique » | `IDEES` §6, 15/11, 16 h 41 |
| « les armes et les équipements se font au lobby avant de lancer un matchmaking […] chaque voiture, chaque arme se fait en fonction des niveaux et se mérite en achetant […] comme dans Arc Raiders » | `GAME_DESIGN.md` §7 point 6, 12/11 |
| « tout le monde doit pouvoir évoluer, policier ou voleur » | `GAME_DESIGN.md` §3, 08/11 |
| « Pourquoi ne pas utiliser le pack que j'ai donné (UI) et que ce soit possible de modifier directement dans les réglages ? » | `TJ1`, 14/11, 22 h 35 |
| Liste du chef validée par lui : « Maquette : ajouter les **vies** à l'écran de jeu et aux écrans de fin » | `IDEES` §5 point 9, 15/11 |
| « l'arme équipée sur lui disparaît s'il meurt ou s'il est arrêté par la police, sauf s'il est libéré […] il peut l'équiper sans rentrer dans sa base, via un raccourci rapide, mais ne peut pas acheter d'armes […] ne perd pas seulement son arme, mais aussi tout ce qu'il possède sur lui » | `IDEES` §9, 15/11, 19 h 49 ; socle M |

## (b) Les règles proposées

### B1. Expérience et niveaux (socle G et L26)

| Règle | Chiffre | Raison | Jeu de référence |
| --- | --- | --- | --- |
| Deux carrières, deux niveaux | voleur 1 à 30, policier 1 à 30, rien ne passe de l'une à l'autre sauf l'héritage (B4) | GD §7 point 1 | *GTA Online* (rangs), *Hunt: Showdown* |
| XP pour passer de n à n+1 | **600 + 235 × (n − 1)** (L26, recalée le 16/11 par le simulateur du lot 05 ; le chef aligne L26) ; niveau 12 = **19 525 XP (≈ 14 parties)** ; niveau 30 = **112 810 XP (≈ 64 parties)** | courbe douce : chaque partie fait bouger la barre | *ARC Raiders* |
| Point de compétence | 1 par niveau, du 2 au 30 (29 points) | une décision à chaque niveau | *Payday 2* |
| Ce que débloque un niveau | les articles de `Boutique.csv` à ce niveau (1 à 28) + le point ; montré sur l'écran de fin (« Débloqué : … ») | chaque niveau ouvre quelque chose | *Payday 3* |
| Après le niveau 30 | **paliers de réputation** tous les 10 000 XP (« 30 ★2 »), seulement des récompenses visibles | pas de niveaux vides ni de puissance infinie | prestige de *Hunt: Showdown* |
| Plafond de valeur emportée | 300 $ + 100 $ par niveau au-dessus du 1er, 3 000 $ au plus (`Salon.csv`, lot 05, prix divisés par cinq) | TL1 L5 | *DMZ* |

- **Partie moyenne de référence** (L29 : un joueur seul ; `partie_moyenne_xp`) : **≈ 1 750 XP** (simulateur du 16/11, joueur moyen avant le niveau 30, `simulateur/RESULTAT.md`). Voleur : butin extrait ≈ 460 + extractions ≈ 310 + temps ≈ 420 + police semée ≈ 180 + contrats ≈ 190 + victoire ≈ 130 + relever et délivrer ≈ 70. Policier : 2 arrestations au palier 2 (2 × 600) + temps (450) ≈ 1 650 (non simulé). **Non vérifié** : à mesurer sur 20 parties ; si la vraie moyenne s'écarte de plus de 20 %, on change la courbe, pas le niveau 12.

### B2. Sources d'expérience (TL2 §4 + socle C, D et L20)

| Voleur | Gain | Policier | Gain |
| --- | --- | --- | --- |
| Butin extrait | 1 XP pour 2 $ | Arrestation confirmée | 400 + 100 × palier de chaleur ; 10 points de service |
| Coup sans aucune alerte | +50 % de l'XP de ce coup | Prime d'un recherché (B7) | la prime en argent propre, partagée ; la moitié en XP |
| Extraction réussie (ou départ avec le convoi, L1) | +300 la première de la partie ; +100 chaque suivante qui dépose au moins 200 $ | Butin saisi (tout le sac de l'arrêté, M2, M3) | 1 XP pour 2 $ ; 10 % de sa valeur en argent propre au policier ; 1 point par 100 $ |
| Temps bonus (40:00 à 45:00) | +25 % sur le butin (lot 01) | Poursuite gagnée, collègue relevé, scène relevée, civil secouru | +300, +75, +50, +50 |
| Allié délivré / relevé | +200 / +75 | Appel radio traité | 1 point de service |
| Police semée au palier 2 / 3 / 4 | +100 / +200 / +400 | Solde de service | 300 $ + 100 $ par grade |
| Temps vivant en partie | 10 XP / min (450 au plus) ; rien si retiré pour inactivité (L11) | Temps de service vivant | idem |
| Contrats du jour (B6) | 300 à 600 XP ou 300 à 400 $ | Contrats du jour (B6) | idem |
| Victoire du camp | +20 % de toute l'XP de la partie (socle D) | Victoire du camp | +20 % |
| Tirer, mettre à terre, tuer | **0 XP** | Voleur mort après sa mise à terre | **−5 %** XP et solde par mort, **plafond −50 %** (L20) |

- **XP de l'extraction : décision de la session Production (16/11), à confirmer à l'essai.** +300 à chaque extraction payait autant un dépôt de 40 $ qu'un dépôt de 3 000 $ : le voleur prudent, qui dépose souvent de petites sommes, montait au niveau 30 aussi vite que le joueur moyen (49 contre 50 parties) ; avec +300 la première puis +100 par dépôt d'au moins 200 $ (le seuil du sac visible), il arrive après lui (68 contre 64, simulateur) et les petits dépôts répétés ne paient plus, ce qui comptera quand on pourra s'extraire à tout moment (`96` ; calage à refaire quand la façon d'extraire sera décidée). Jeu : *Escape from Tarkov* (la sortie réussie paie une fois par raid ; une sortie trop rapide est marquée « Run Through »).
- **Malus de mort, détail (L20)** : il touche le policier qui a mis le voleur à terre (le déclenchement est au lot 02). **Pas de malus** si ce policier a été mis à terre ou éliminé pendant l'agonie du voleur. À partir de la **3e mort** dans une partie, ce policier perd aussi son droit à l'insigne SWAT pendant **24 h** et de l'Intégrité. Tirer sur un « à interpeller » : Intégrité seulement, aucun point de service retiré. Un abandon ne donne aucun malus. Morts du décor : ni prime ni malus, sauf le cas du recherché compté comme arrestation (L8, lot 02).
- **Chef de bande** (maîtrise voleur) : +10 % sur l'XP du coup pour les alliés à moins de 15 m, appliqué avant la victoire. Les bonus s'additionnent, ils ne se multiplient pas (plafond total +60 %).
- **Anti-entente** (*Call of Duty*, *GTA Online* contre le « boosting ») : une arrestation du même voleur par le même policier ne rapporte XP qu'**une fois par jour** ; les garde-fous de la prime sont en B7 (L2).

### B3. Ce que garde le joueur selon sa fin (côté progression ; règle de perte : M1, créateur ; circuit du butin et de la réserve : lot 05)

| Fin | XP des actes et du temps | Victoire | Contrats | Prime | Ce qu'il portait (M1) |
| --- | --- | --- | --- | --- | --- |
| Extrait, ou parti avec le convoi (dès 35:00, L1) | gardée | oui | oui | +250 $ | gardé (convoi : tout revient à la réserve, lot 05) |
| Arrêté puis **délivré à temps** (aucune vie perdue) | gardée | oui | oui | inchangée | **tout gardé** (créateur) |
| Arrêté (confirmé, vie perdue) | gardée | oui | oui | remise à 0 | **tout perdu sauf la poche sûre** ; la police saisit tout (100 %, M2, M3) |
| Mort (vie perdue) | gardée | oui | oui | inchangée | **tout perdu sauf la poche sûre** ; tombe au sol 4 min (M2, décidé par le créateur le 16/11) |
| **Éliminé** (4 vies perdues) | gardée jusqu'à l'élimination | **oui**, créditée à la fin de la partie même s'il est parti | oui | inchangée (remise à 0 si la dernière vie est une arrestation) | perdu à chaque vie, comme les deux lignes au-dessus |
| Pas sorti à 45:00 | gardée | oui | oui | inchangée | perdu sauf la poche sûre (lot 05) |
| Partie quittée vivant, ou retiré pour inactivité (L11) | gardée, sans XP de temps si inactif | **non** | non | inchangée ; 3 départs dans la journée : 10 min d'attente (TL2 ; chiffre dans `MiseEnRelation.csv`, lot 08) | perdu sauf la poche sûre (lot 05) |

- **Perte à chaque vie (M1, créateur ; remplace L18, L19 et les « 10 % gardés »)** : un voleur mort, ou arrêté sans être délivré à temps, perd **tout ce qu'il porte** : armes équipées (emportées du salon ou trouvées), gilet et plaques, objets, soins, outils, sac, argent ramassé. **Seule la poche sûre revient.** L'argent et la réserve **du salon** ne sont jamais touchés. L18 devient sans objet (tout est déjà perdu à chaque vie) ; « sans pénalité » veut seulement dire : aucune attente avant la partie suivante. Le **policier** n'est pas concerné : il retrouve son armoire à chaque retour (M7).
- **Retour en jeu (M4, M5, M6 ; écran : lot 07 ; règle et réserve : lot 05 ; réapparition : lot 01)** : après une vie perdue, l'écran « Retour en jeu : choisis dans ta réserve » (20 s au plus, sous le plafond de valeur, **kit de base toujours gratuit**) est le seul endroit où le raccourci marche ; aucun achat en partie. Ce lot n'y fournit que le kit de style (chose 4) et, **proposition**, la présélection : le même équipement que l'écran 2 tant que la réserve en contient encore, sinon le kit de base (c'est le « dernier choix » de M4 au premier retour).

### B4. Compétences (TL2 §3, gardé, avec 5 retouches)

- 3 branches de 7 nœuds par camp, 1 point par rang, maîtrise 3 points ; portes : rangée 2 = 3 points dans la branche et niveau 6, rangée 3 = 6 points et niveau 12, maîtrise = 10 points et niveau 20 ; 29 points = une branche pleine et une presque pleine. **Rien sur le tir** (dégâts, vie, recul, précision). Remise à zéro : la première gratuite, puis 200 $ propres par point.
- **Retouches imposées par le socle** :
  1. *Menottes rapides* (L5) : menottage de **8 s à toutes les difficultés** ; −0,4 s par rang (8 → 6,8 s). Tous bonus cumulés (*Étau* −1 s, *Chef d'équipe* −0,5 s), **jamais sous 6 s**.
  2. *Frère d'armes* : relever (5 s) **et délivrer un menotté** (5 s) −1 s par rang ; *Garde à vue* (+2 s au délivreur) s'applique après : jamais moins de 3 s.
  3. *Négociateur* : +10 % par rang sur la prime **de base**, avant la majoration des recherchés présents.
  4. *Turbo nerveux* et *Conduite de poursuite* : la conduite est gelée à 20/20 ; l'effet est un seul multiplicateur sur la recharge de la jauge, lu par notre code, sans toucher aux réglages DriftVehicleKit. Branchés **en dernier** de leur rangée, avec la question « la conduite est-elle toujours à 20/20 ? ».
  5. *Œil de lynx* et *Coupe-circuit* s'appliquent aux **3 niveaux de sécurité** du socle H ; ils sont branchés par le lot 04 (n° 13).
- **Héritage** : la branche du voleur la plus remplie offre 1 rang gratuit au policier (crochetage → *Œil du limier*, conduite → *Conduite de poursuite*, force → *Souffle de flic*), recalculé à chaque déblocage, jamais retiré.

| Branche | Nœuds (TL2 §3) | Systèmes à brancher | Lot |
| --- | --- | --- | --- |
| Crochetage | Doigts de fée, Œil de lynx, Pas de velours, Coupe-circuit, Mains propres, Vol à la tire, **Fantôme** | crochetage, dispositifs, repérage IA, chaleur, vol sur civil, signalement de tenue | 04, 03 |
| Conduite | Démarreur, Turbo nerveux, Carrosserie, Cascadeur, Fausses plaques, Antivol coupé, **Échappée belle** | vol de voiture, jauge du turbo, dégâts (« moteur cassé » gardé), saut de voiture, oubli, traceur, caméras | 08, 03 |
| Force | Dos solide, Souffle, Mains fortes, Pince-monseigneur, Lanceur, Frère d'armes, **Chef de bande** | sac (6 → 8 cases), endurance, objet lourd, forcer, lancer du sac, relève et délivrance, XP | 05, 02, 06 |
| Enquête | Rapports rapides, Œil du limier, Zone serrée, Interrogatoire, Relevé express, Lecteur de plaques, **Profileur** | signalements, étiquette rouge, cercle de recherche, témoins, indices, plaques | 03 |
| Poursuite | Souffle de flic, Plaqueur, Herses, Conduite de poursuite, Marquage, Barrage éclair, **Étau** | endurance, plaquage, herses, turbo, marquage, barrage, menottage | 02, 03, 08 |
| Intervention | Menottes rapides, Secouriste, Prise ferme, Plaques ajustées, Garde à vue, Négociateur, **Chef d'équipe** | menottage, relève, plaquage, armure, délivrance, prime | 02, 06 |

### B5. Récompenses

- **Écran de fin, dans cet ordre** (une ligne qui monte à la fois, son court, *The Finals*, *Apex*) : 1) titre et camp gagnant, compteur des camps ; 2) vies (B10) ; 3) butin ou arrestations, puis « Revenu à la réserve » et « Perdu » vie par vie (B10, M1) ; 4) XP qui remplit la barre, « Niveau N atteint », « +1 point » ; 5) « Débloqué : … » (articles du niveau) ; 6) prime ; 7) bandeaux : contrat réussi, récompense visible, insigne SWAT, « Policier débloqué ». Le bilan (qui a gagné, chiffres de la partie) est fourni par le lot 01 ; les écrans sont faits ici (L25).
- **Récompenses visibles dès la version 1** (le créateur les a vues sur la maquette notée 20/20) : un premier lot de **10**, purement visuelles, jamais à vendre, gagnées aux seuils du profil (`Recompenses.csv`). Voleur : tatouages Chaîne brisée, Hirondelle, Étoile du fantôme, Rose des vents ; plaques de voiture argentée et dorée. Police : écusson « Traque », écusson doré, médaille du secouriste, plaque de service dorée. Le mot « brassard » est réservé au policier en civil (GD §15) : la récompense devient **écusson**. Le reste en version 2.
- **Titres** (GD §7, un seul porteur) : calculés sur la **semaine** (remise le lundi à 6 h), pour que plus de joueurs les portent ; montrés dans le profil F2 (lot 07, L37) et l'onglet Carrière. Un vrai classement entre joueurs demande le service des comptes (Nakama, lot 08).
- **Paliers de réputation** : B1.

### B6. Contrats du jour

| Règle | Chiffre | Raison, référence |
| --- | --- | --- |
| Nombre | 3 par carrière et par jour : un facile (300 XP ou 300 $), un moyen (450 XP ou 350 $), un difficile (600 XP ou 400 $) | une raison de revenir, sans corvée (*Fortnite*, *Warzone* : défis du jour) |
| Renouvellement | chaque jour à 6 h (heure de Paris) ; **1 changement gratuit** par jour | même heure que le budget de la police (TL2) |
| Progrès | compté sur toutes les parties du jour, par le serveur | |
| Interdits | aucun contrat « tuer », « tirer », « mourir », « se faire arrêter », « perdre une vie » | sert « arrêter contre s'échapper » |
| Exemples voleur | crocheter 3 lieux sans alerte ; couper 2 dispositifs ; semer la police au palier 2 ; délivrer un allié menotté ; extraire 1 500 $ en une partie ; extraire au dernier convoi | maquette, socle H |
| Exemples policier | arrêter 1 voleur sans avoir tiré ; reprendre 1 000 $ ; relever 2 collègues ; traiter 5 appels ; arrêter une voiture à la herse ; empêcher une délivrance | |

### B7. Prime et recherchés (GD §7 point 5, socle C, L2 ; règle ici, versement : lot 03)

- **Prime** d'un voleur (L2) : **+250 $ par extraction réussie, plafond 5 000 $**, gardée d'une partie à l'autre ; **remise à 0** à l'arrestation confirmée ; **inchangée par une mort** (sinon mourir exprès protégerait la prime). Aucun argent pour le voleur (*Hunt: Showdown*) : sa prime est son trophée et son danger.
- **Garde-fous du versement** (L2, contre les comptes doubles) : la prime n'est versée que si le voleur portait **au moins 500 $** au moment du menottage, ou était au **palier ≥ 3** dans les 2 dernières minutes ; **jamais entre deux comptes qui ont joué dans le même groupe depuis 30 jours** ; **3 primes par jour au plus** par policier. Le versement et ces contrôles sont faits par le lot 03 (n° 12) ; les chiffres sont dans `Progression.csv`.
- **Flammes** de la prime : 1 dès 250 $, 2 dès 750 $, 3 dès 1 250 $, 4 dès 2 000 $ (accueil, commissariat, fin de partie).
- **Rang** (« n°2 des recherchés ») : classement de la semaine de la région ; « n°X » dans les 100 premiers, sinon « Top X % » (classement commun : Nakama, lot 08).
- **Recherchés présents** (socle C) : les 3 plus fortes primes de la partie, vues par les deux camps à l'arrivée (mise en place : lot 01 n° 12 ; écran : lot 07 n° 19) ; prime touchée seulement par une arrestation confirmée, **×1,5 pour le n°1, ×1,25 pour les n°2 et 3** ; argent propre partagé entre menotteur et gardiens (GD §8), la moitié en XP.

### B8. Le policier débloqué au niveau 12

- Au niveau 12 du voleur (19 525 XP, ≈ 14 parties, L26 recalée le 16/11) : bandeau « POLICIER DÉBLOQUÉ » sur l'écran de fin ; au salon, la carte POLICIER du choix du camp perd son cadenas ; à la première prise de service, un écran court « Prise de fonction » (grade, armoire, héritage).
- Le policier commence **niveau 1, gardien de la paix**, 500 $ propres (`Salon.csv`), kit et voiture de service gratuits, plus le rang hérité (B4).
- Avant le niveau 12, la carte POLICIER dit « Niveau 12 du voleur · encore N ». Le chiffre 12 reste un réglage (`Progression.csv`) à baisser si la police humaine manque (GD §7 point 1).

### B9. L'insigne SWAT vu du salon (socle E, L20, L34)

- **Gagné** au grade major (500 points de service) **et** après 3 services de suite sans malus de mort ; **un service ne compte que s'il contient au moins une arrestation confirmée ou un appel radio traité** (L34 : un policier inactif ne gagne rien). **3 parties** ; **un seul insigne à la fois** (le regagner remet à 3, jamais plus).
- **Au commissariat** (écran 10A), panneau « INSIGNE SWAT » : verrouillé (« Major · 3 services sans malus · 1/3 »), puis « 3 parties », interrupteur « Utiliser cette partie ». Petit insigne avec ses crans dans la barre du haut.
- **Consommé** seulement si la partie passe 20:00, que le policier est encore en jeu à 20:00 et qu'il fait partie des 2 premiers activés. Sinon l'écran de fin dit « Insigne non utilisé, toujours 3 parties ». Le passage en SWAT pendant la partie est fait par le lot 03 (n° 13).
- **Perdu** (toutes ses parties) si son porteur, en SWAT, laisse mourir un voleur mis à terre (malus de mort) : l'élite arrête, elle ne tue pas. **Droit suspendu 24 h** pour tout policier à sa 3e mort de voleur dans une partie (L20).
- **Dessin** : insigne inventé (GD §13 : aucun insigne réel), pictogramme du lot (chose n° 2). Le look SWAT est réservé à l'insigne : le « kit intervention » du catalogue de police (GD §3) est **retiré** (L6) ; le kit « équipe de braqueurs » reste.

### B10. Éliminé, vies et pertes sur les écrans de fin (socle B, M1, M3, L25)

- **Éliminé** (4 vies perdues) : l'écran « ÉLIMINÉ » en partie, avec ses deux boutons « Regarder mon équipe » (spectateur de son camp seulement) et « Retour au salon », est fait par le lot 07 (n° 20), la règle par le lot 01. Au salon, ce lot fait l'**écran de sortie** : ce qui est déjà acquis (XP des actes et du temps, objets extraits avant) et ce qui est perdu (tout ce qu'il portait à chaque vie, sauf la poche sûre, M1) ; le résultat final (victoire, contrats) arrive à la fin de la partie par la **cloche** de notifications (« Ta partie est finie : victoire des voleurs, +312 XP »). Il peut relancer une partie aussitôt.
- **Vies sur les écrans de fin 8 et 9** : sous le titre, « Vies : ■■□□ » (même pictogramme que l'écran de jeu, lot 07) ; dans le panneau GROUPE / ÉQUIPE, chaque joueur a son état (Extrait, Arrêté, Éliminé, Pas sorti) et ses vies restantes ; titres possibles du voleur : EXTRAIT, PAS SORTI, ÉLIMINÉ ; du policier : FIN DE SERVICE (avec « Éliminé à 31:20 » s'il l'a été).
- **Pertes sur l'écran de fin 8 (voleur, M1)** : bloc « Revenu à la réserve » (ce qui est extrait ou parti avec le convoi, et la poche sûre) et bloc « Perdu », **une ligne par vie perdue** (« Vie 2 · mort à 18:40 · fusil, gilet, 2 soins, 640 $ » ; « Vie 3 · arrêté à 27:05 · pistolet, sac 1 100 $ ») ; « Délivré à 22:10 · rien perdu » quand c'est le cas. Listes et valeurs fournies par le lot 05. **Plus aucune ligne « 10 % crédités »** ni « armes gardées » (retirées, M1). La mention « tombé au sol » suit M2, décidé par le créateur le 16/11 (clé `FIN_TOMBE_SOL`).
- **Écran de fin 9 (policier, M3)** : « Butin saisi » = **100 %** du butin des arrêtés (armes aux scellés comprises), avec sa part du compteur de la police ; « Sacs ramassés » (50 %, M2 décidé le 16/11). Plus de « 90 % saisis ».

### B11. Style et fabrication des écrans

- **Style validé** : l'exemple du créateur et `01_accueil.png`. Panneaux **noirs translucides** à coins arrondis, fin bord gris ; **une seule couleur d'accent, le jaune d'or** (choisi, onglet actif, gros bouton) ; titres **blancs, gras, en italique** soulignés de jaune ; personnages **adultes** ; ni noir plat ni enfantin. Orange (voleurs) et bleu (police) seulement pour dire le camp (compteur, étiquettes) ; flamme de chaleur orange-rouge = un état. Argent sale `#D9A441`.
- **Grille commune** (TL2 §8.0) : onglets en haut, colonne gauche ~30 %, scène au centre, colonne droite ~25 %, gros bouton jaune en bas au centre avec sa ligne de rappel, touches d'aide tout en bas. Onglets voleur : JOUER · ÉQUIPEMENT · RÉSERVE · MARCHÉ · GARAGE · COMPÉTENCES · **CARRIÈRE** (nom de l'image validée ; contient Personnage, Profil, titres, réputation). Police : SERVICE · ARMOIRE · RÉSERVE · BOUTIQUE · GARAGE · COMPÉTENCES · CARRIÈRE.
- **Fabrication** : écrans en **UMG** (l'outil d'Unreal pour dessiner les écrans ; ce sont des fichiers binaires, verrouillés avant chaque modification), sur des classes C++ qui lisent l'état du salon (`UHotPointSalon`) ; l'écran actuel en Slate (code d'écran plus bas niveau) reste comme écran de secours (`HotPoint.Salon.Ecran`) jusqu'à la note du créateur. Police d'écriture : **Barlow Condensed** (celle du dessin officiel, libre de droits) ; Bahnschrift de la maquette ne peut pas être livrée.
- **Scène** (décidée par le créateur le 16/11, Q3) : une petite carte `L_Salon` en **3D** (parking de cité au crépuscule, sol mouillé, gyrophares au loin) avec **le vrai personnage du joueur et sa vraie voiture**, une caméra par écran, pour les écrans 1, 2, 5, 7, 8, 9 et 10A (ils doivent montrer le vrai choix du joueur, comme *Warzone*, *Fortnite*) ; **fond fixe** pour 3, 4A, 4B, 6, 10B. Décor pris dans les packs du créateur ; avant toute création, 3 choix d'assets lui sont demandés (règle du 12/11).
- **Écran large** 3440 × 1440 : blocs collés aux bords, le milieu s'ouvre (`LISEZMOI.md`). Rien sous 14 points en 1080. Textes dans la table des cinq langues (lot 07, L37), jamais écrits dans le code.
- **Réglages** : ceux du **pack de menus du créateur**, déjà en service sur ÉCHAP (TJ1, 15/11 : pages Jeu, Touches, Son, Image), **rhabillés** au style ci-dessus et ouverts aussi par la roue dentée du salon. Une seule source de valeurs (`UI/HotPointMenusPack`).

### B12. Plan de construction, écran par écran

| N° | Écran | Ce qui existe (TL1, vérifié dans le code) | Ce qui est à faire | Données | Ordre |
| --- | --- | --- | --- | --- | --- |
| 1 | Accueil voleur | `UHotPointSalon` : niveaux, argent sale et propre, choix (`FHotPointChoixSalon`), « Lancer » (`DemanderLancer`) | scène 3D, choix du camp (cartes), groupe (local d'abord, Nakama au lot 08), argent, chaleur et prime, « je pars avec », véhicule, contrats, barre de niveau | `Salon.csv`, `Progression.csv`, `Contrats.csv` | 1 |
| 2 | Équipement | choix vérifié par le serveur et plafond (`ServeurChoisir`, `Plafond`) | 2 armes (couteau fixe), protection, sac, poche sûre, panneau « CE QUE TU RISQUES » réécrit (B13, M9) avec la somme en jeu, valeur / plafond | `Boutique.csv`, `Salon.csv` | 2 |
| 3 | Réserve | réserve envoyée au seul propriétaire (`GetReserve`) | grille, 100 places + 10 par 5 niveaux, filtres, fiche comparée, revente (taux : `revente_pct` du lot 05) | `Salon.csv` (places), `Boutique.csv` | 3 |
| 4A | Boutique et marché noir | achat vérifié (`ServeurAcheter` : niveau, prix, monnaie, camp) | sous-onglets, deux marchands, cadenas de niveau, article en grand, radar à la vente (lot 05) | `Boutique.csv` | 4 |
| 5 | Garage | voiture posée au départ, remise en état 10 % (`ServeurRemettreEnEtat`) | voiture 3D réelle, 5 barres, pastille traceur, peinture | `VoituresJouables.csv`, `Boutique.csv` | 5 |
| 6 | Compétences voleur | rien | arbre, portes, achat serveur, fiche du nœud, remise à zéro | `Competences.csv` | 7 |
| 7 | Carrière (personnage) | écran de création TP1 (`UHotPointApparenceEtat`, `Tenues.csv`) sur l'ancien joueur | tenues, récompenses, profil, titres, réputation | `Recompenses.csv`, `Tenues.csv` | 12 |
| 8 | Fin voleur | `ServeurRendre`, `ServeurFinDePartie` (signatures lues, non essayées en partie) | titre, compteur des camps, **vies**, butin, **revenu et perdu par vie** (B10), XP, niveau, prime, groupe, bandeaux | bilan du lot 01, listes du lot 05 | 6 |
| 9 | Fin policier | événement d'arrestation confirmée (Prison) | arrestations, **butin saisi 100 %** (M3), **vies**, XP, solde, grade, insigne, équipe | idem | 6 |
| 10A | Commissariat | voiture et gilet de service | prise de service, recherchés, armoire par grade, solde, grade, **insigne SWAT** | `Grades.csv` | 9 |
| 10B | Compétences policier | rien | comme 6, héritage | `Competences.csv` | 10 |
| 4B | Receleur, blanchiment | rien | cote du jour, ventes, tranche, minuterie (règles : lot 05) | lot 05 | 11 |
| — | Réglages (ÉCHAP et roue dentée) | pack de menus en service (TJ1) | habillage au style | — | 1 bis |
| — | Sortie, « Policier débloqué », « Prise de fonction » | rien | 3 petits écrans de passage (l'écran ÉLIMINÉ en partie : lot 07 n° 20) | — | avec 8 et 9 |
| — | Retour en jeu : choisis dans ta réserve (en partie, M4) | rien | **fait par le lot 07** (écran), lot 05 (règle et réserve), lot 01 (réapparition) ; ici : kit de style et présélection (B3) | réserve (lot 05), `Partie.csv` (lot 01) | — |

### B13. « Ce que tu risques » et corrections de la maquette (M9, ce lot)

- **Bloc de l'écran 2** (colonne droite, bord rouge, titre « CE QUE TU RISQUES ») :
  1. « Extrait ou parti avec le convoi : tu gardes tout. »
  2. « Mort ou arrêté : tu perds tout ce que tu emportes, sauf la poche sûre. »
  3. « Délivré à temps : tu gardes tout. »
  4. « Pas sorti à 45:00 : tu perds tout, sauf la poche sûre. »
  5. « En jeu : 3 450 $ » (valeur de ce qui est emporté, calculée par le serveur) ; dessous, en petit : « À chaque retour en jeu, tu reprends dans ta réserve. Kit de base toujours gratuit. »
- **Corrections de `TL2-salon-maquette.md`** (liste remise au chef ; ce lot ne touche pas TL2) : la ligne « Arrêté » de la fin de partie (« ses 10 % de butin sont crédités à la fin […] ; ses 2 armes et son gilet acheté reviennent ; le reste du sac est saisi ») devient « Arrêté (confirmé) : garde l'XP de ses actes et du temps et la victoire du camp ; perd tout ce qu'il porte, sauf la poche sûre ; délivré à temps, il garde tout » ; la question 9 (« les 10 % gardés par l'arrêté ») est **sans objet** ; le panneau de l'écran 2 (« Arrêté : 90 % du butin saisi » ; « Tué : ton sac tombe ») prend les 5 lignes ci-dessus ; la ligne des écrans (« ce que tu risques (extrait, arrêté, tué, pas sorti) ») ajoute « délivré » ; la ligne « Butin repris » de la police dit « Butin saisi (100 %) ». Images `02` et `08` de `images_v2/` redessinées (chose 9 bis).

## (c) Les trois questions

| Règle | (1) Abus | (2) Vécu du perdant | (3) Identité | Verdict |
| --- | --- | --- | --- | --- |
| Courbe d'XP (B1) | jouer long sans rien faire pour le temps : plafonné à 450 XP, rien pour l'inactif (L11) | même un arrêté progresse (temps, actes) | neutre : l'XP vient du vol et de l'arrestation | gardée |
| 0 XP au tir, malus de 5 % (B2) | le policier tire puis menotte : voulu ; il laisse mourir : −5 % par mort jusqu'à −50 %, et dès la 3e mort plus d'insigne pendant 24 h (L20) | le voleur à terre sait que la police a intérêt à le menotter, pas à le laisser mourir ; un policier mis à terre pendant l'agonie n'est pas puni | **oui** : la police gagne à arrêter | gardée |
| Anti-entente (B2, B7) | deux comptes qui se font arrêter à tour de rôle : 500 $ ou palier 3 exigés, rien entre comptes du même groupe depuis 30 jours, 3 primes par jour par policier (L2) | aucun | protège la valeur de l'arrestation | gardée |
| Compétences sans tir (B4) | empiler les réductions de menottage : plancher 6 s (L5) | celui qui a moins de points perd du temps, jamais un duel | oui : options de vol et de traque | gardée |
| Contrats (B6) | contrat qui pousserait à mourir ou se faire arrêter : interdits | un contrat raté ne coûte rien | oui : tous parlent de vol, fuite, arrestation | gardée |
| XP de l'extraction (B2, 16/11) | multiplier les petits dépôts pour l'XP : seule la première extraction donne 300, les suivantes 100 et seulement à partir de 200 $ | l'éliminé qui a déposé une fois garde ses 300 XP ; un dépôt n'est jamais puni, il paie seulement moins | oui : voler gros et s'enfuir paie plus que transporter des miettes | décision de la session Production (16/11), à confirmer à l'essai |
| Prime (B7) | mourir exprès pour la garder : la mort ne la touche pas, seule l'arrestation la remet à 0 ; et mourir coûte une vie et tout ce qu'on porte (M1) | la remise à 0 fait mal, mais la prime ne prend rien au salon (ce qu'il portait est perdu par M1, pas par la prime) | **oui** : « le point chaud, c'est toi », plus connu = plus chassé | gardée |
| Policier au niveau 12 (B8) | monter vite pour ne jouer que police : on peut, c'est voulu | le voleur débutant n'affronte pas de policier humain trop tôt | oui : « il faut un voleur pour attraper un voleur » | gardée |
| Insigne SWAT (B9) | l'activer puis quitter avant 20:00 : non consommé, rien gagné ; rester inactif pour enchaîner les services : un service sans arrestation ni appel ne compte pas (L34) ; être SWAT pour tuer : perte de l'insigne | les voleurs voient 2 SWAT joueurs au plus, seulement après 20:00 | oui : l'élite arrête | gardée |
| Récompenses visibles et titres (B5) | rien à acheter : aucun | rien d'injuste : aucun effet | oui : on montre son casier | gardée |
| Éliminé : victoire créditée (B10) | se faire éliminer vite pour rejouer : il perd l'XP de temps, le butin et tout ce qu'il a emporté, à chaque vie (M1) | **jamais plus de 4 min 30 s sans jouer** (4 min 28 s au pire : 2 min 30 à terre + 8 s de menottes + 90 s menotté + 20 s d'écran de retour, M8, lot 02), puis nouvelle partie | oui | gardée |
| Perte de tout à chaque vie, retour par la réserve (M1, M4, B3, B13 ; **règle du créateur**) | changer d'arme en plein combat par le raccourci : il ne marche que sur l'écran de retour, 20 s, sous le plafond ; mourir exprès pour changer d'arme ou de place : coûte une vie et tout ce qu'on porte ; ranger son meilleur objet en poche sûre : elle compte au plafond et a sa taille (lot 05) ; se faire « délivrer » sans risque : la délivrance demande 5 s au contact du menotté, là où est la police (lot 02) | dur mais lisible : l'écran 2 dit la somme en jeu avant de partir, la fin liste ce qui est perdu vie par vie ; personne n'est bloqué (kit de base gratuit) ; ne jamais être à court plus de 2 parties (M11, lot 05) | **oui** : jeu d'extraction (« le butin n'est gardé qu'à l'extraction ») ; donne son sens à la poche sûre et à la délivrance. *Escape from Tarkov*, *ARC Raiders*, *Warzone* | gardée |

## (d) Ce qui existe déjà

| Chose | Nom exact | État |
| --- | --- | --- |
| Composant du salon (serveur, répliqué, sauvegardé) | `Source/HotPoint/Salon/HotPointSalon.h` : `UHotPointSalon` (`NiveauVoleur`, `NiveauPolice`, `ArgentSale`, `ArgentPropre`, `Reserve`, `Choix`, `ServeurAcheter`, `ServeurChoisir`, `ServeurLancer`, `ServeurAppliquer`, `ServeurRendre`, `ServeurFinDePartie`, `ServeurDonnerArgent`, `ServeurDefinirNiveau`, `ServeurSauver`) ; `UHotPointSalons` (sous-système du monde) | code lu (et retrouvé par `graphify query` le 15/11 au soir) ; essais `HotPoint.TL1.Donnees`, `TL1.Reseau`, `TL1.ServeurDedie` verts **le 12/11 selon TL1**, non revérifiés depuis le changement de joueur (TJ1) |
| Boutique | `HotPointBoutique.h` : `FHotPointArticle` (`Nom`, `Niveau`, `Prix`), `EHotPointCategorieArticle` | lu |
| Écran actuel | `HotPointEcranSalon.h` : `FHotPointEcranSalon` en Slate (listes boutique et réserve, `bCampPolice`), commande `HotPoint.Salon.Ecran` | lu ; écran simple, sans style |
| Sauvegarde | interface de Narrative Pro (`INarrativeSavableComponent`, module `NarrativeSaveSystem` dans `HotPoint.Build.cs`) | lu ; marche avec le joueur actuel : **non vérifié** |
| Niveaux | seulement deux nombres (`NiveauVoleur`, `NiveauPolice`) ; **aucune XP, aucun point, aucune compétence dans le code** (recherche faite) | vérifié |
| Arrestation confirmée | `Prison/HotPointPrison.h` (prime et points de service « aux policiers de la liste », commentaire), `Core/HotPointEvenements.h` : `OnArrestation` | lu ; avec le joueur du pack : non vérifié |
| Personnalisation (TP1) | `Personnages/HotPointApparenceEtat`, `HotPointEcranCreation`, `HotPointProfilPersonnage` (sauvegarde sur le PC), `Data/Personnages/Tenues.csv` (6 tenues) | lu ; faite pour l'ancien joueur, non vérifiée sur le joueur du pack |
| Réglages | `UI/HotPointMenusPack.h/.cpp` ; pack de menus du créateur sur ÉCHAP (pages Jeu, Touches, Son, Image), essai `HotPoint.TU1.MenuPause` vert | **selon TJ1 du 15/11**, non revu par moi |
| Textes en 5 langues | `UI/HotPointTextes` lit `Data/Interface_Textes.csv` | **ce fichier est absent de `Data/`** (vérifié) |
| Données | `Data/Salon.csv` (8 réglages : plafond, remise en état, départ) ; `Data/Boutique.csv` (51 articles : 12 armes, 4 gilets, 4 munitions, 5 outils, 2 plaques, 4 soins, 20 voitures ; colonnes `Name,categorie,camp,niveau,prix,monnaie,objet,quantite,kit,nom`) | vérifié |
| Maquette et règles | `TL2-salon-maquette.md`, 12 écrans `Docs/Style/salon_maquette_1511/images_v2/` (1280 × 720), `competences.js` (42 nœuds) | vérifié ; CommonUI n'est pas dans `HotPoint.uproject` (TL2 le dit actif par Narrative Pro : non vérifié) |
| Absents de `Data/` | `Progression.csv`, `Experience.csv`, `Niveaux.csv`, `Competences.csv`, `Grades.csv` | vérifié |

## (e) Ce qui manque

1. Tout le calcul de l'**expérience** côté serveur (relevé de la partie, barème, malus, victoire, contrats) et son écriture dans le profil.
2. Les **compétences** : données, achat, portes, remise à zéro, et chacun des 42 effets branché dans son système.
3. Les **contrats du jour**, la **prime** et son **rang**, l'affichage des **grades** et de l'**insigne SWAT** (calcul en partie : lot 03), les **récompenses visibles**, les **titres de la semaine**, les **paliers de réputation**.
4. Les **12 écrans** au style validé, la **scène 3D** du salon, la police Barlow, les pictogrammes, les 3 écrans de passage, l'habillage des réglages.
5. Un **seul profil** : aujourd'hui deux sauvegardes (salon par Narrative, apparence TP1 sur le PC) ; à réunir dans le salon, écrit par le serveur seul, puis Nakama (lot 08).
6. Le trajet salon → file → partie → salon (lot 08) ; le bilan de fin de partie, le compteur des camps et les vies (lot 01, L25).
7. La table des textes en cinq langues (`Interface_Textes.csv` introuvable ; lot 07, L37).

## (f) Données (prêtes à devenir des CSV ; rien n'est écrit dans `Data/`)

Ce lot est le **seul propriétaire** des grades et des barèmes d'XP (L24) ; ailleurs, seulement un renvoi.

**`Data/Progression.csv`** (nouvelle) : `Name,valeur,description`

| Name | valeur | description |
| --- | --- | --- |
| xp_base / xp_par_niveau | 600 / 235 | XP du niveau 1 au 2 ; XP en plus par niveau (L26, recalée le 16/11) |
| extraction_suivante_min / partie_moyenne_xp | 200 / 1750 | dépôt minimal pour l'XP des extractions suivantes (B2) ; partie de référence (B1, simulateur) |
| niveau_max / points_par_niveau | 30 / 1 | par carrière ; point de compétence |
| niveau_deblocage_police | 12 | niveau du voleur |
| reputation_palier_xp | 10000 | après le niveau 30 |
| temps_xp_par_min / temps_xp_max | 10 / 450 | temps vivant |
| victoire_bonus_pct / bonus_cumul_max_pct | 20 / 60 | camp gagnant ; bonus additionnés |
| malus_mort_pct / malus_mort_plafond_pct | 5 / 50 | policier (L20) |
| malus_insigne_des_mort / malus_insigne_suspension_h | 3 / 24 | 3e mort dans la partie : insigne suspendu (L20) |
| remise_zero_prix_point | 200 | argent propre |
| meme_couple_par_jour | 1 | arrestations du même voleur qui donnent de l'XP |
| prime_par_extraction / prime_max | 250 / 5000 | voleur (L2) |
| prime_butin_min / prime_palier_min / prime_palier_fenetre_s | 500 / 3 / 120 | conditions du versement (L2) |
| prime_groupe_jours / primes_par_jour_policier | 30 / 3 | garde-fous (L2) |
| prime_major_n1_pct / prime_major_n23_pct | 150 / 125 | recherchés présents |
| flammes_seuils | 250\|750\|1250\|2000 | |

**`Data/Experience.csv`** (nouvelle) : `Name,camp,xp,xp_pct,argent_propre,points_service,description` — lignes : `BUTIN_EXTRAIT,VOLEUR,0.5,,,,1 XP pour 2 $` ; `COUP_SANS_ALERTE,VOLEUR,,50,,,` ; `EXTRACTION,VOLEUR,300,,,,première de la partie, convoi compris` ; `EXTRACTION_SUIVANTE,VOLEUR,100,,,,au moins extraction_suivante_min (B2)` ; `ALLIE_DELIVRE,VOLEUR,200,,,,` ; `ALLIE_RELEVE,TOUS,75,,,,` ; `POLICE_SEMEE_P2|P3|P4,VOLEUR,100|200|400,,,,` ; `ARRESTATION,POLICE,400,,,10,+100 par palier` ; `BUTIN_REPRIS,POLICE,0.5,,10 %,1 par 100 $,valeur saisie : 100 % du sac de l'arrêté (M3)` ; `POURSUITE_GAGNEE,POLICE,300,,,,` ; `SCENE_RELEVEE,POLICE,50,,,,` ; `CIVIL_SECOURU,POLICE,50,,,,` ; `APPEL_TRAITE,POLICE,0,,,1,` ; `SOLDE,POLICE,,,,,lu dans Grades.csv (colonne solde)` ; `MORT_APRES_TERRE,POLICE,,-5,,,plafond -50`.

**`Data/Competences.csv`** (nouvelle, recopie de `competences.js` + 3 colonnes) : `Name,camp,branche,rangee,nom,rangs,cout,niveau_requis,points_branche_requis,cle_effet,valeur_par_rang,plancher,systeme` — exemples : `DOIGTS_DE_FEE,VOLEUR,CROCHETAGE,1,Doigts de fée,3,1,2,0,CROCHETAGE_S,-0.5,4.5,crochetage` ; `MENOTTES_RAPIDES,POLICE,INTERVENTION,1,Menottes rapides,3,1,2,0,MENOTTAGE_S,-0.4,6,menottage` ; `FANTOME,VOLEUR,CROCHETAGE,4,Fantôme,1,3,20,10,TENUE_MUETTE_S,60,,signalements`. 42 lignes.

**`Data/Contrats.csv`** (nouvelle) : `Name,camp,difficulte,objectif,cible,recompense_xp,recompense_propre,texte` — ex. `CROCHETER_SANS_ALERTE,VOLEUR,FACILE,LIEU_CROCHETE_SANS_ALERTE,3,300,,Crocheter 3 lieux sans alerte` ; `SEMER_P2,VOLEUR,MOYEN,POLICE_SEMEE_P2,1,,350,Semer la police` ; `DELIVRER_ALLIE,VOLEUR,DIFFICILE,ALLIE_DELIVRE,1,600,,Délivrer un allié menotté` ; `ARRETER_SANS_TIR,POLICE,DIFFICILE,ARRESTATION_SANS_TIR,1,600,,Arrêter un voleur sans avoir tiré` ; 12 lignes par camp.

**`Data/Grades.csv`** (nouvelle ; remplace `PoliceGrades.csv` du lot 03, L24) : `Name,points_service,places_armoire,solde,nom` — `GARDIEN,0,2,300,Gardien de la paix` ; `BRIGADIER,100,3,400` ; `BRIGADIER_CHEF,250,4,500` ; `MAJOR,500,4,600,Major (insigne SWAT possible)` ; `LIEUTENANT,900,5,700` ; `CAPITAINE,1500,5,800` ; `COMMANDANT,2400,6,900` ; `COMMISSAIRE,3600,6,1000`.

**`Data/Recompenses.csv`** (nouvelle) : `Name,camp,type,caracteristique,seuil,nom` — ex. `HIRONDELLE,VOLEUR,TATOUAGE,GROS_COUPS,2,Hirondelle` ; `PLAQUE_DOREE,VOLEUR,PLAQUE,GROS_COUPS,3,Plaque dorée` ; `ECUSSON_TRAQUE,POLICE,ECUSSON,TRAQUE,3,Écusson « Traque »` ; 10 lignes ; seuils à régler à l'essai.

**`Data/Salon.csv`** (une seule table, tenue au lot 05 avec la réserve : `tables/05/Salon.csv` ; le lot 06 y ajoute ses 8 lignes, dont il reste le seul propriétaire ; seule table de l'insigne) : `insigne_points_service,500` ; `insigne_services_sans_malus,3` ; `insigne_service_actes_min,1` (arrestation confirmée ou appel traité, L34) ; `insigne_parties,3` ; `swat_joueurs_max,2` ; `contrats_par_jour,3` ; `contrats_changements,1` ; `heure_remise_jour,6`. **Renvois** : réserve = `reserve_places_*` du lot 05 ; revente = `revente_pct` du lot 05 ; départs par jour et attente = `MiseEnRelation.csv` du lot 08 ; vies, inactif, déconnexion, durée de l'écran de retour (20 s, 10 s au moins) = `Partie.csv` du lot 01 (L24) ; ce qui se perd et ce qui revient, kit de base = lot 05 (M1, M6).

**Textes du bloc « Ce que tu risques » et des pertes** (table des cinq langues du lot 07, L37 ; clés proposées) : `RISQUE_EXTRAIT`, `RISQUE_MORT_ARRETE`, `RISQUE_DELIVRE`, `RISQUE_PAS_SORTI`, `RISQUE_EN_JEU`, `RISQUE_RETOUR_RESERVE`, `FIN_REVENU`, `FIN_PERDU_VIE`, `FIN_DELIVRE_RIEN_PERDU`, `FIN_TOMBE_SOL` (M2, 16/11 ; `FIN_DISPARU` retirée), `FIN_BUTIN_SAISI`.

**`Data/Boutique.csv`** : la ligne du radar est écrite par le lot 05 (`RADAR_POLICE,OUTIL,VOLEUR,15,2500,SALE,…`) ; rien ici.

## (g) Le serveur décide

| Le client envoie (une intention) | Le serveur vérifie et décide |
| --- | --- |
| « je prends ce nœud » | points libres, porte de niveau et de branche, camp ; écrit le profil |
| « je remets mes compétences à zéro » | gratuité ou 200 $ par point, argent propre suffisant |
| « je change ce contrat » | 1 changement par jour ; tire le nouveau |
| « j'utilise mon insigne cette partie » | insigne valable et non suspendu ; consommé seulement à 20:00 (2 premiers) |
| « je lance la partie », « je choisis ce camp » | niveau 12 pour la police, places libres (lot 08) |
| rien (écran 2 ouvert ou choix changé) | calcule la **somme en jeu** du bloc « Ce que tu risques » (valeur de ce qui est emporté, poche sûre à part) et l'envoie au seul joueur |
| rien à la fin de partie | le serveur fait seul le **relevé** (événements de la partie, bilan du lot 01), calcule XP, argent, points, malus, victoire, contrats, prime, récompenses, reprend du lot 05 les listes « revenu » et « perdu » par vie (M1), puis écrit le profil (aujourd'hui sauvegarde de la machine serveur, demain Nakama en une seule écriture) |

**Le client n'a jamais le droit de décider** : son XP, son niveau, ses points, l'effet d'une compétence, la réussite d'un contrat, sa prime ou son rang, son grade, l'insigne, une récompense, un titre, ce qu'il garde en fin de partie, ce qu'il perd à chaque vie, la somme « en jeu », ce qu'il reprend de sa réserve au retour (lot 05). Le client ne fait qu'**afficher** ce que le serveur lui envoie (à lui seul : sa réserve, son profil). **Tant que le profil n'est pas sur Nakama**, argent, XP et réserve ne sont ouverts à aucun joueur extérieur (L35).

## (h) Écrans et sons touchés

- **Écrans** : les 12 de la maquette (B12), les réglages rhabillés, 3 écrans de passage (sortie, Policier débloqué, Prise de fonction), la cloche de notifications, la barre du haut (niveau, argent, groupe, insigne). Écran d'arrivée des recherchés présents : lot 07 (données ici) ; écran ÉLIMINÉ en partie : lot 07 ; écran « Retour en jeu : choisis dans ta réserve » : lot 07 (M4). Ici : bloc « Ce que tu risques » de l'écran 2 réécrit (B13), blocs « Revenu » et « Perdu » de l'écran 8 et « Butin saisi » de l'écran 9 (B10).
- **Sons** (lot 07 pour la fabrication) : survol et clic des onglets, achat (caisse), refus (cadenas), point de compétence pris, barre d'XP qui monte puis « niveau atteint », contrat réussi, récompense, insigne gagné, « Policier débloqué », ligne « Perdu » de l'écran de fin (son sourd et court, jamais moqueur). Ambiance de la scène : la ville au crépuscule. **Musique et signaux musicaux** (niveau atteint, insigne, « Policier débloqué ») : à refaire par le chef (verdict du créateur du 15/11, 23 h 20, socle P4) ; seul `J_PARTIE_TROUVEE_3s.mp3` est gardé (partie trouvée, file d'attente). Où joue la musique : choix du chef d'après la recherche (`TASKS/RECHERCHE-musique-1511.md`, P5) : musique aux menus, donc au salon, pas de musique de fond en partie. Aucune voix (P1).

## (i) Essais automatiques à écrire

| Nom proposé | Ce qu'il vérifie | Preuve attendue (capture de `Tools\Jouer.bat`) |
| --- | --- | --- |
| `HotPoint.Prog.Courbe` | XP par niveau, 19 525 au 12, 112 810 au 30, paliers de réputation | barre « Niv. 12 » juste à l'accueil après la commande d'essai |
| `HotPoint.Prog.Releve` | barème complet, 0 XP au tir, malus 5 % et plafond 50 %, suspension de l'insigne à la 3e mort, rien pour un policier mis à terre pendant l'agonie, victoire +20 %, bonus plafonnés, rien pour l'inactif | écran de fin voleur et policier avec les bons totaux |
| `HotPoint.Prog.Competences` | portes, coût de la maîtrise, remise à zéro, refus d'un client tricheur (sans point, mauvaise porte) | écran 6 : pastille prise, « 1 POINT » restant |
| `HotPoint.Prog.Effets.<Branche>` | chaque effet change la bonne valeur, plancher compris (menottes ≥ 6 s) | relevé chiffré dans le journal de l'essai |
| `HotPoint.Prog.Contrats` | tirage du jour, progrès sur plusieurs parties, changement unique, remise à 6 h | panneau CONTRATS DU JOUR avec « 2/3 » et « FAIT » |
| `HotPoint.Prog.Prime` | +250 par extraction, 0 à l'arrestation, mort sans effet ; versement refusé sous 500 $ et sous le palier 3, entre comptes du même groupe (30 jours), au-delà de 3 par jour ; ×1,5 / ×1,25 | panneau CHALEUR et flammes |
| `HotPoint.Prog.DeblocagePolice` | carte POLICIER verrouillée avant 12, ouverte au 12, héritage d'un rang | bandeau « POLICIER DÉBLOQUÉ » puis carte sans cadenas |
| `HotPoint.Prog.Insigne` | gain, service compté seulement avec arrestation ou appel, 3 parties, consommation à 20:00 (2 au plus), perte sur malus, suspension 24 h | panneau INSIGNE SWAT de l'écran 10A |
| `HotPoint.Prog.Risques` | écran 2 : les 5 lignes de B13, somme en jeu calculée par le serveur (un client tricheur qui envoie une autre somme n'est pas cru) ; écran 8 : une ligne « Perdu » par vie (mort, arrêté), « rien perdu » si délivré à temps ; écran 9 : butin saisi 100 % ; **aucun texte « 10 % » ni « 90 % »** sur les 12 écrans | captures des écrans 2, 8 et 9 |
| `HotPoint.Prog.Reseau` | serveur dédié + 2 clients : tout ci-dessus, chaque client ne reçoit que son profil | deux captures côte à côte |
| `HotPoint.Salon.Tour` | ouvre les 12 écrans + réglages en 1920 × 1080 et 3440 × 1440 : aucun texte manquant ou anglais, rien sous 14 points | 26 captures regardées une par une |
| `HotPoint.TL1.*` (existants) | rejoués à chaque chose finie | — |

## (j) Découpage en choses finies (ordre conseillé)

Heures revues le 15/11 au soir : chaque écran UMG est un fichier binaire (verrou, pas de fusion), la scène 3D aussi, et tout passe par le réseau (serveur dédié + 2 clients).

| N° | Chose finie | Heures | Dépend de | Jalon | Question au créateur (note sur 20) |
| --- | --- | --- | --- | --- | --- |
| 1 | Tables `Progression`, `Experience`, `Competences`, `Contrats`, `Grades`, `Recompenses` écrites et relues (sans Unreal) | 4 | — | premiere_partie_2pc | aucune (données) |
| 2 | Pictogrammes en SVG : onglets, cadenas, flammes, XP, grades, crans de vies, insigne SWAT inventé (sans Unreal) | 5 | — | salon_habille | « Les pictogrammes vont-ils avec la maquette ? » |
| 3 | Salon de TL1 remis à niveau sur le joueur actuel (3 essais TL1 verts, sauvegarde relue) | 8 | session Joueur (TJ1) | premiere_partie_2pc | aucune (pas visible) |
| 4 | Kit de style (couleurs, Barlow, panneau, bouton jaune, onglets, touches) + réglages du pack rhabillés | 14 | 2 | salon_habille | « Les réglages ont-ils l'allure de la maquette ? » |
| 5 | Scène 3D `L_Salon` (créateur, 16/11) : parking au crépuscule, vrai personnage, vraie voiture, caméras | 16 | 4 ; 3 choix d'assets au créateur | salon_habille | « La scène ressemble-t-elle à ton exemple ? » |
| 6 | Écran 1 Accueil sur TL1 (camp, groupe local, argent, équipement, véhicule, LANCER) | 12 | 3, 4, 5 | salon_habille | « L'accueil vaut-il l'image notée 20/20 ? » |
| 7 | XP, niveaux et points calculés par le serveur ; relevé de partie ; barre de niveau ; commande d'essai | 12 | 1, 3 ; relevé d'essai puis lot 01 n° 11 (bilan) ; lot 02 n° 14 | premiere_partie_2pc | « La montée de niveau se voit-elle bien ? » |
| 8 | Écrans de fin 8 et 9, version de base : titre, compteur des camps, vies, butin ou arrestations, **revenu et perdu par vie** (sans « 10 % »), butin saisi 100 %, XP (M1, M3) | 9 | 7 ; lot 01 n° 3 (vies) et n° 11 (bilan) ; listes « revenu / perdu » du lot 05 | premiere_partie_2pc | « Sais-tu d'un coup d'œil ce que t'a rapporté et coûté la partie ? » |
| 8 bis | Écrans de fin habillés (bandeaux, débloqués, prime) + écran de sortie de l'éliminé au salon | 10 | 4, 8 ; lot 07 n° 20 (écran ÉLIMINÉ) | salon_habille | « La fin de partie donne-t-elle envie de rejouer ? » |
| 9 | Écran 2 Équipement (bloc « Ce que tu risques » réécrit selon M9 avec la somme en jeu calculée par le serveur, poche sûre, présélection du retour) | 12 | 6, 9 bis ; lot 05 n° 4 | salon_habille | « Comprends-tu ce que tu risques avant de partir ? » |
| 9 bis | Maquette remise à la règle M : liste des corrections de TL2 (B13) remise au chef, images `02` et `08` redessinées avec le nouveau bloc et la ligne « Perdu » (sans Unreal) | 3 | — | salon_habille | « Le nouveau "Ce que tu risques" est-il clair ? » |
| 10 | Écran 3 Réserve | 10 | 6 ; lot 05 n° 7 | salon_habille | « La réserve est-elle claire ? » |
| 11 | Écran 4A Boutique et marché noir (+ radar) | 8 | 6 ; lot 05 n° 12 | salon_habille | « Acheter est-il simple et plaisant ? » |
| 12 | Écran 5 Garage | 10 | 5, 6 ; lot 05 n° 8 ; lot 08 n° 11 | salon_habille | « Le garage donne-t-il envie de ses voitures ? » |
| 13 | Compétences voleur : achat serveur, écran 6, remise à zéro | 12 | 1, 4, 7 | salon_habille | « L'arbre est-il lisible ? » |
| 14 | Effets de la rangée 1 du voleur (sans *Œil de lynx* : lot 04 n° 13) | 10 | 13 ; lots 02, 04, 05, 08 | salon_habille | « Sens-tu la différence, sans que ce soit de la puissance ? » |
| 15 | Contrats du jour (serveur, accueil, bandeau de fin) | 10 | 6, 7 | salon_habille | « Les contrats donnent-ils envie de revenir ? » |
| 16 | Prime (valeur, remise à 0), flammes, rang local ; données des recherchés présents | 8 | 7 ; lot 02 n° 14 ; versement : lot 03 n° 12 | salon_habille | « Te sens-tu chassé quand ta prime monte ? » |
| 17 | Effets des rangées 2 et 3 et maîtrises du voleur (sans *Coupe-circuit* : lot 04 n° 13) | 18 | 14 ; lots 03, 04 | salon_habille | idem 14 |
| 18 | Policier débloqué au niveau 12 + écran 10A Commissariat (grades, armoire, solde, recherchés) | 12 | 7, 16 ; lot 03 n° 11 (points de service en partie) | salon_habille | « Le commissariat donne-t-il envie d'être policier ? » |
| 19 | Écran 10B, achat et effets de la rangée 1 du policier, héritage | 12 | 13, 18 | salon_habille | « L'héritage du voleur se sent-il ? » |
| 20 | Effets des rangées 2 et 3 et maîtrises du policier | 16 | 19 ; lots 02, 03 | salon_habille | idem 14 |
| 21 | Insigne SWAT au salon (gain, services comptés, 3 parties, suspension, activation, bandeaux) | 8 | 18 ; lot 03 n° 11 et n° 13 (SWAT en partie) | salon_habille | « L'insigne donne-t-il un but au policier ? » |
| 22 | Écran 4B Receleur et blanchiment | 10 | 11 ; lot 05 n° 10 et 11 | salon_habille | « Vendre et blanchir est-il clair ? » |
| 23 | Écran 7 Carrière : tenues, récompenses visibles, profil, titres, réputation | 16 | 7, 8 bis ; TP1 ; lot 07 (profil F2, L37) | salon_habille | « Es-tu fier de montrer ton personnage ? » |
| 24 | Profil du salon écrit dans Nakama (une écriture par fin de partie), rang et titres de la semaine réels, groupe des 30 jours | 6 | 7, 16, 23 ; lot 08 n° 26 et identifiant, amis, groupe (L37) | version_montrable | « Ton profil et ta prime sont-ils retrouvés sur un autre PC ? » |
| 25 | Tour final des 12 écrans (deux tailles, cinq langues, rien de provisoire) | 8 | tous ; lot 07 (textes en 5 langues, accessibilité, L37) | version_montrable | « Note d'ensemble du salon ? » |
| 26 | **Terrain d'entraînement** (angle mort relevé par le chef, `94` §4) : une cour du salon où l'on essaie seul, sans rien risquer, ce que la première partie demande (tirer sur cibles, menotter un mannequin, crocheter, couper un piège, voler et conduire une voiture, extraire), chaque geste avec son astuce ; proposé d'office au premier lancement, passable. Repères : le terrain de *Valorant*, le champ de tir d'*Apex* | 16 | 6 ; lots 02, 04, 05 (gestes) ; lot 07 (astuces) | version_montrable | « Après 5 minutes ici, sais-tu jouer ta première partie ? » |
| 27 | **Faire durer au-delà du niveau 30** (`94` §4) : saisons de 6 semaines (contrats de saison, classement de la saison, récompenses visibles seulement, paliers de réputation remis à l'affiche), un lieu ou un événement nouveau par saison ; **passe de saison : gratuite et au mérite** (vente décidée par le créateur le 16/11 : jeu payant à prix modéré, rien contre de l'argent réel qui donne un avantage) | 20 | 7, 15, 23 ; lot 08 (Nakama) | apres | « Aurais-tu envie de revenir pour la saison suivante ? » |
| — | Écran ÉLIMINÉ en partie, spectateur | 0 | faite par lot 07 n° 20 (règle : lot 01 n° 10) | — | — |
| — | Points de service et grade gagnés en partie ; passage en SWAT à 20:00 ; versement de la prime | 0 | faites par lot 03 n° 11, n° 13, n° 12 | — | — |
| — | *Œil de lynx* et *Coupe-circuit* branchés | 0 | faite par lot 04 n° 13 | — | — |
| — | Écran « Retour en jeu : choisis dans ta réserve » (20 s, plafond, kit de base) | 0 | faite par lot 07 (écran), lot 05 (règle, réserve), lot 01 (réapparition) (M4) | — | — |
| — | Perte de tout ce qui est porté, saisie à 100 %, compteur de la police | 0 | faites par lot 02 (issues), lot 05 (circuit), lot 01 (compteur) (M1, M2, M3) | — | — |
| | **Total** | **315** (279 + 16 du terrain d'entraînement + 20 des saisons, angles morts du chef) | | | |

## (k) Risques

- **Le salon est « en réserve »** (`CONSIGNE.md`, socle gelé jusqu'au 21/11) : aucune session ne le porte ; le chef décide quand l'ouvrir. Les choses 1, 2 et 3 peuvent commencer sans gêner personne.
- **Profil ouvert avant Nakama** (L35) : la sauvegarde est sur la machine serveur (Narrative) et l'apparence sur le PC ; une partie hébergée par un joueur lui permettrait de changer son argent et son XP. Donc **aucun joueur extérieur** n'accède à l'argent, à l'XP ni à la réserve, et **aucun essai public**, avant la chose 24 (lot 08 n° 26).
- **La maquette n'est pas le jeu** : personnages et voiture des images sont dessinés ; les vrais modèles (packs du créateur) peuvent faire baisser la note. Parade : capture de la scène 3D notée **avant** d'habiller les autres écrans (chose 5).
- **Écrans qui attendent d'autres lots** : bilan, compteur et vies (01), arrestation (02), police jouable et insigne en partie (03), receleur (05), profil F2 et textes (07), trajet en ligne et Nakama (08). Faire chaque écran avec des données d'essai, puis le brancher.
- **Écrans binaires** : chaque écran UMG et la carte `L_Salon` se verrouillent (`git lfs lock`) avant modification et ne se fusionnent pas ; une seule session les touche.
- **Deux sauvegardes** (Narrative pour le salon, fichier du PC pour l'apparence) et une sauvegarde Narrative alors que le joueur Narrative est retiré : à vérifier en premier (chose 3).
- **Conduite gelée** : *Turbo nerveux* et *Conduite de poursuite* touchent la jauge du turbo ; à retirer si la note de conduite baisse.
- **Police Barlow et décor** : un fichier de police et des décors à faire entrer pendant le gel des packs : accord du chef.
- **Table des textes absente** (`Interface_Textes.csv`) : sans elle, pas de cinq langues ; à refaire par le lot 07 (L37).
- **Nombre de parties non vérifié** : ≈ 14 parties au niveau 12 et ≈ 64 au niveau 30 reposent sur une partie moyenne de ≈ 1 750 XP (simulateur du 16/11, `simulateur/RESULTAT.md`) ; équilibre des 29 points et des contrats : hypothèses, à mesurer sur 20 parties (critère 9 de la vision).
- **Règle de perte dure (M1, créateur)** : perdre tout son équipement à chaque vie peut décourager un débutant ; parade : somme en jeu affichée avant de partir (B13), pertes listées vie par vie, kit de base gratuit, simulateur du lot 05 (M11 : jamais à court plus de 2 parties) ; à mesurer sur 20 parties (départs du salon juste après une grosse perte).
- **M2 tranché** (créateur, 16/11, Q1) : à la mort, ce qu'il portait tombe au sol 4 min ; les écrans 8 et 9 gardent la clé `FIN_TOMBE_SOL` ; le second texte est retiré.
- **Objection au socle (malus de mort)** : tranché : L20 (plafond −50 %, pas de malus pour un policier mis à terre pendant l'agonie, clause du menottage commencé retirée). Rien d'autre en objection.

## (l) Contradictions avec GAME_DESIGN.md

1. **§3 « Police, SWAT et militaires »**, phrase « **Seule la police est jouable.** » : texte porté par le lot 03 (l) 4 (un seul propriétaire par passage) ; rien ici.
2. **§3, puce « Évoluer, pour tout le monde »** (ce lot en est le seul propriétaire ; le lot 01 renvoie ici). Actuel : « Il n'y a pas de classe SWAT ou militaire à jouer : on évolue sans changer de rôle. […] un kit « intervention » (bouclier, armure lourde, look SWAT) à la police […] ». Remplacer par : « - **Évoluer, pour tout le monde** (décision du créateur, 08/11 : « tout le monde doit pouvoir évoluer, policier ou voleur »). On évolue sans changer de camp : l'expérience débloque des compétences et des objets (section 7). Le seul rôle d'élite est le **SWAT par insigne** (section 7, point 7), une récompense rare qui se gagne et se dépense ; le look SWAT lui est réservé et le kit « intervention » est retiré. Les paliers hauts du catalogue donnent aux voleurs un **kit « équipe de braqueurs »** (masque, armure, perceuse). Ouvert à tous, au mérite et au temps de jeu : ni tirage au sort, ni achat avec de l'argent réel. »
3. **§7 point 2, dernière puce**. Actuel : « Il n'y a ni classe SWAT ni classe militaire à jouer : on **évolue sans changer de rôle** (section 3). » Remplacer par : « - **Niveaux 1 à 30 par carrière** ; XP pour passer de n à n+1 : 600 + 235 × (n − 1) (niveau 12 : 19 525 XP ; niveau 30 : 112 810 XP) ; 1 point de compétence par niveau (29 en tout) ; 3 branches de 7 nœuds par camp, portes aux niveaux 6, 12 et 20 ; **aucune compétence ne touche au tir** ; remise à zéro : la première gratuite, puis 200 $ propres par point. Après le niveau 30 : des paliers de réputation tous les 10 000 XP, seulement visibles. Aucune XP pour tirer ou mettre à terre ; le policier qui laisse mourir un voleur qu'il a mis à terre perd 5 % de son XP et de sa solde (50 % au plus par partie). Chiffres : `Data/Progression.csv`, `Data/Competences.csv`. Pas de classe militaire à jouer ; le SWAT se joue seulement par l'insigne (point 7). »
4. **§7, nouveau point 7 à ajouter après « Le salon »**. Texte : « **7. L'insigne SWAT** (créateur, 15/11) : gagné au grade major et après 3 services de suite sans malus de mort (un service ne compte qu'avec au moins une arrestation confirmée ou un appel radio traité) ; valable 3 parties ; un seul à la fois. On choisit au commissariat du salon de l'utiliser ; il ne sert et ne se consomme qu'à 20:00, pour les 2 premiers policiers qui l'activent ; il est perdu si son porteur laisse mourir un voleur mis à terre ; un policier à sa 3e mort de voleur dans une partie n'y a plus droit pendant 24 h. Insigne inventé, aucun insigne réel. »
5. **§7 point 5 « Les plus recherchés »** (ce lot en est le seul propriétaire). Actuel : « Un tableau du commissariat affiche les 3 voleurs les plus recherchés de la partie. […] le voleur qui extrait malgré la chasse touche un bonus. » Remplacer par : « Chaque extraction réussie fait monter la **prime** du voleur de 250 $ (5 000 $ au plus), gardée d'une partie à l'autre, remise à 0 par une arrestation confirmée, jamais changée par une mort. Au début de chaque partie, les deux camps voient les **3 plus recherchés présents** ; la police qui en arrête un touche sa prime (×1,5 pour le n°1, ×1,25 pour les n°2 et 3) en argent propre et la moitié en XP. Elle n'est versée que si le voleur portait au moins 500 $ au menottage ou était au palier 3 ou plus dans les 2 dernières minutes, jamais entre deux comptes qui ont joué dans le même groupe depuis 30 jours, et 3 fois par jour au plus par policier. Le voleur ne touche pas d'argent : sa prime et son rang de la semaine sont son trophée. En jeu, l'étiquette rouge d'un recherché vu porte son rang ; aucune position n'est donnée. »
6. **§7 « Profil », puce « Récompenses visibles »**. Actuel : « des tatouages, brassards et plaques de voiture […] les objets viennent en version 2 (section 15). » Remplacer par : « des **tatouages, écussons et plaques de voiture** offerts aux seuils du profil (exemple : « Gros coups 3 » = plaque dorée). Purement visuels : aucun effet, rien à acheter. **Un premier lot de 10 en version 1** (`Data/Recompenses.csv`), le reste en version 2. » Et **§15**, dernière puce, remplacer « tatouages, brassards et plaques de voiture débloqués aux seuils du profil » par « les récompenses visibles au-delà du premier lot de la version 1 (section 7) ».
7. **§7 « Profil », puce « Titres »**. Ajouter à la fin : « Les titres se calculent sur la semaine (remise le lundi à 6 h). »
8. **§4, « Progression (version 1) »**. Actuel : « objets et armes ne passent pas d'une partie à l'autre (section 1) ». Remplacer par : « ce qui est extrait (objets, armes, équipement emporté) revient dans la réserve du salon ; ce qui est perdu ne revient pas : mort, ou arrêté sans être délivré à temps, le voleur perd tout ce qu'il porte, sauf la poche sûre (créateur, 15/11, section 9). »
9. **§7 point 6 « Équipes et apparition »** : texte porté par le lot 05 (l) 6 ; rien ici.
10. **§16, ligne « Deux carrières séparées »**. Actuel : « Planque (bandit) et Commissariat (police) comme QG dans la ville […] Charge portée en hausse avec le niveau […] « revivre » seul une fois par 30 min ». Remplacer la proposition par : « **Décidé** : deux carrières séparées, préparées au **salon** (section 7) ; le « commissariat » est un écran du salon (grades, armoire, insigne). La charge portée ne monte que par la compétence *Dos solide* ; pas de « revivre » seul (relève par un allié, section 8). »
11. **§16, ligne « Progression, équipement, argent et primes »**. Remplacer la colonne « Proposition actuelle » par : « Décidé (section 7) ; chiffres dans `Data/Progression.csv`, `Experience.csv`, `Competences.csv`, `Contrats.csv`, `Grades.csv` ; à régler sur 20 parties. »
12. **§16, ligne « Victoire d'équipe »** : texte porté par le lot 01 (l) 15 ; rien ici.
13. **§7, premier point 6 « Le salon : boutique, inventaire, garage »** (M9 : ce lot porte ce passage ; la règle de perte elle-même, point 3 et §9, est portée par les lots 05 et 02). Ajouter à la fin : « Avant de partir, l'écran d'équipement dit **ce qu'on risque**, avec la somme en jeu : extrait, parti avec le convoi ou délivré à temps, on garde tout ; mort, arrêté ou pas sorti à 45:00, on perd tout ce qu'on emporte, sauf la poche sûre. L'écran de fin liste ce qui est revenu et ce qui est perdu, vie par vie. On n'achète rien pendant la partie : après une vie perdue, on reprend seulement dans sa réserve, sur l'écran de retour (section 9). »
14. Hors de mon lot, relevés en passant : §8 et §9 « garde 10 % de son butin et les armes qu'il avait équipées », « réapparaît avec le kit de base », chiffre « 4 min 20 s » (lots 02 et 05, M1, M4, M8) ; §7 point 3 « il réapparaît toujours » (vies : lot 01, L25) ; §1 « assaut à 40:00 » (lot 01) et « SWAT et militaires : PNJ, jamais jouables » (lot 03) ; §16 « l'argent sale ne paie que la nourriture » (lot 05).

## (m) Contrôle d'équilibrage du 2026-12-08 (`/balance-check Data/`, lecture seule)

**Verdict : à surveiller (CONCERNS).** Contrôle partiel, aucun essai en jeu : armes, tir à la tête, santé, armure, soins, arrestation, sac, butin, objets, boutique, expérience, progression (`Data/` a 98 CSV à sa racine). Références : `GAME_DESIGN.md`, `_SOCLE-COMMUN.md`, cette fiche, `tables/`.

### Temps pour mettre à terre (calcul : tirs au corps, courte portée, tous au but)

| Arme | Sans gilet (100) | Policier avec gilet (200) |
| --- | --- | --- |
| Pistolet | 2,7 s | 6,5 s (rechargement compris) |
| Pistolet lourd | 2,4 s | 6,6 s (rechargement compris) |
| Mitraillette | 1,4 s | 2,8 s |
| Fusil à pompe | 0,9 s | 2,7 s |
| Fusil d'assaut | 1,0 s | 2,1 s |
| Mitrailleuse | 0,9 s | 1,8 s |
| Fusil de précision | 1,4 s | 4,3 s |

### Progression (parties à environ 1 750 XP, non mesuré)

| Total | `Data/` (+200 par niveau) | Plan (+235) |
| --- | --- | --- |
| Niveau 12 | 17 600 XP, environ 10 parties | 19 525 XP, environ 11 parties |
| Niveau 30 | 98 600 XP, environ 56 parties | 112 810 XP, environ 64 parties |

La section (b) annonce environ 14 parties au niveau 12 : à recalculer.

### Point 1 : écarts entre `GAME_DESIGN.md`, `Data/` et le plan

| Sujet | `GAME_DESIGN.md` | `Data/` | Plan | Qui a décidé le plan |
| --- | --- | --- | --- | --- |
| Se relever seul | après 30 s | 30 s | supprimé (agonie 2 min 30) | créateur 15/11 (socle B) |
| Butin gardé à l'arrestation | 10 % | 10 % | 0 % | créateur 15 et 16/11 (M1, M2, Q1) |
| Cadence du pistolet | 3 tirs/s | 3 | 3,33 | chef (M10), d'après l'arme notée 19,5/20 |
| Délai menotté | 2 min 30 | non comparé | 90 s | proposition du chef (socle B), à régler à l'essai |

Le plan est ici plus récent : les remplacements prévus pour `GAME_DESIGN.md` sont dans `92_POUR-LE-QG.md` et n'y sont pas reportés.

### Autres points

- Boutique (`Data/Boutique.csv`) : prix du voleur environ cinq fois ceux de `tables/05` ; prix et butin se reprennent ensemble.
- Bijoux : 800 à 1 500 $ dans `Data/`, 150 à 300 $ dans `tables/04`.
- Policier avec gilet : 17 balles de pistolet pour un chargeur de 12. À essayer en jeu.
- Relever un allié : 75 XP sans limite écrite ; gain non trouvé dans le code (abus théorique).
- `Data/Arrestation.csv` : délivrance à 4, 5 et 6 s selon la ligne ; ligne utilisée par le jeu non vérifiée.
- Non jugé : prix et butin sans cible dans `GAME_DESIGN.md`, rareté du butin, voitures.

**Suite (08/12, accord du créateur)** : les quatre règles du point 1 sont inscrites dans `GAME_DESIGN.md` (agonie sans relève seul, arrestation = tout perdu sauf la poche sûre, pistolet 3,33 tirs/s, 90 s menotté). `Data/` et le jeu restent à aligner, avec essais réseau.

**Fait le 08/12 au soir** : `Data/` et le jeu alignés sur ces quatre règles ; détail et ce qui reste à vérifier : fiche 02.

### Équilibrage posé dans `Data/` (09/12, session Équilibrage)

D'après `balance-check`, lecture des tables du plan (`tables/04`, `05`, `06`) contre `Data/`, `GAME_DESIGN.md` ne fixant aucun de ces chiffres (le plafond y est une « hypothèse »).
- **Boutique et butin ensemble** : prix du voleur ÷ 5 (39 lignes, voitures de la grille F1 comprises ; la police garde ses prix), plafond de valeur 300 + 100 par niveau, 3 000 au plus. Raison : le voleur perd tout à chaque vie (M1) ; avec les anciens prix il ne rachetait jamais son équipement. Seuls les lieux hors de la cible du plan (`TypesLieux.butin_min` / `butin_max`) ont leur butin remplacé : bijouterie 7 385 $ → 1 500 (cible 1 200 à 1 800), maison 337 → 225, armurerie 450 → 650, pharmacie 150 → 375, tabac 340 → 300 ; bijoux 150 à 300 $. Les autres lieux étaient déjà dans leur cible ; la banque garde ses lignes (butin écrit par son propre système). Les scripts `Tools/commerces/fouille.py` et `bijouterie.py` suivent, sinon une régénération annulerait le changement.
- **Progression** : `xp_par_niveau` 235 (niveau 12 = 19 525 XP, niveau 30 = 112 810 XP, environ 11 et 64 parties à 1 750 XP). Raison : décision L26 du plan, courbe un peu plus longue pour un joueur qui reperd son équipement à chaque vie. Les 19 autres réglages de `Progression.csv` du plan (primes, insignes) attendent leurs systèmes.
- **Pas repris** : lignes neuves de la boutique (radar, compteur de billets), objets de prestige du sac, lieux sans système (appartement, boutique du rez-de-chaussée), tout `Experience.csv` du plan.
- Code : valeurs par défaut alignées (`HotPointProgression.cpp`, `HotPointBoutique.cpp`), essais `TL1` (plafonds, prix, remise en état 15 $) et `TR1.Progression` mis à jour. `T03` (53 lignes de butin), `T06a.Tables` et `T06a.Reste` (maison 150 à 300, armurerie 500 à 800 pièces) mis à jour ; tables embarquées `DT_Butin` et `DT_SacObjets` régénérées et verrouillées, **en local seulement** (quota LFS).
- **Essais** : `TL1`, `TR1` (dont `Progression.Releve`, départ à 18 925 XP), `T06a`, `T06s`, `T03`, `T04`, `T05`, `S13.Tables`, `S13.Regles`, `L02`, `TJ1` verts. Pas verts : `T05b.Reseau` rouge en lot après `T03` mais vert seul avec les nouvelles données (3 fois), cause non trouvée ; `T05c.Charge14` 1,022 ms pour un budget de 1,0 (machine chargée, pas rejoué) ; `S13.Armurerie` (photos) plante sans écran, sans lien avec l'équilibrage.
