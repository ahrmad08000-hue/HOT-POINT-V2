# 05 — Le voleur et l'économie

> Session Production, agent du lot 05, 15/11/2026 vers 18 h 30. Lu : `IDEES-CREATEUR-1511-pour-le-QG.md` (en entier), `_SOCLE-COMMUN.md` (en entier), `00_VISION.md`, `GAME_DESIGN.md` §1, §2, §4, §6, §7, §8, §9, §10, §16, §17, `TL1-salon-boutique.md` (en entier), `TL2-salon-maquette.md` §0 à §6 et §8.1 à §8.5, `T06s` (décisions D-S6, R2, R3, BL1, L1), `Voitures-deblocage.md`, `Objets-du-jeu.md`, les CSV du lot, le code `Salon/`, `Sac/`, `Equipement/` (par graphify, puis lignes choisies), les fiches 02, 03 et 06 du dossier. **Corrigée le 15/11 au soir** d'après les constats des deux relecteurs et la section L du socle (L1, L2, L3, L8, L10, L11, L16 à L19, L24 à L29, L35, L40). **Puis alignée le 15/11 au soir sur la section M** (règle du créateur du 15/11, 19 h 49, `IDEES-1511` §8 et §9 : ce qu'on perd et comment on se rééquipe), qui **prime sur L et sur A à K** : L16, L18 et L19 sont remplacées par M1 et M3 ; les renvois « M<n> » donnent la décision suivie.
>
> **Alignée le 16/11 sur la section Q** du socle (réponses du créateur) : M2 tranché (Q1 : à la mort, ce que portait le voleur tombe au sol avec son sac 4 min ; variante « disparaît » retirée) ; le départ « dès 35:00 » (L1) est **à revoir** : le créateur veut l'extraction à tout moment (16/11), propositions dans `96_EXTRACTION-A-TOUT-MOMENT.md` ; d'ici là, B2 reste la base de travail.

Tout ce qui suit est une **proposition** : le QG écrit les règles dans `GAME_DESIGN.md`. Mots utiles : **serveur** = l'ordinateur de la partie, qui seul fait foi ; **CSV** = tableau de données qu'on modifie sans toucher au code ; **réserve** = l'inventaire du joueur au salon ; **sale / propre** = les deux argents du jeu.

## (a) Ce que le créateur a demandé

| Sujet | Ses mots | Source |
| --- | --- | --- |
| Radar à police | « les voleurs pourront acheter sur eux, via le darkweb, des radars à police pour scanner la police, connaître leur emplacement, mais elle doit coûter cher pour ne pas que ce soit accessible à tout le monde » | `IDEES-CREATEUR-1511` §3.4 (15/11) |
| Le butin est un risque | « si ça part directement à la planque, c'est trop facile » | GD §1 (08/11) |
| Salon, boutique, garage | « les armes et les équipements se font au lobby avant de lancer un matchmaking […] chaque voiture, chaque arme se fait en fonction des niveaux et se mérite en achetant ; absolument tous les équipements s'achètent et peuvent être stockés au lobby dans son inventaire une fois achetés, dans le shop, comme dans *Arc Raiders* » | GD §7 point 6 (12/11) |
| Voitures | les voitures « s'achètent à la boutique selon le niveau, restent au garage du salon et se choisissent avant la partie » ; « seule une voiture volée pendant la partie n'est jamais gardée » | GD §17 (12/11) |
| Deux argents | idée du créateur : argent sale et propre, blanchiment | GD §7 point 4 (08/11), §16 (07/11) |
| Maquette du salon | « La maquette (20/20) » (écrans Équipement, Réserve, Boutique, Receleur, Garage) | `IDEES-CREATEUR-1511` §1 (15/11) |
| Méthode | « Pour chaque décision, se mettre en réflexion pour les prochaines méthodes » | `IDEES-CREATEUR-1511` §6.5 (15/11) |
| Perte et retour en jeu | « l'arme équipée sur lui disparaît s'il meurt ou s'il est arrêté par la police, sauf s'il est libéré » ; il s'équipe de sa base « via un raccourci rapide, mais ne peut pas acheter d'armes » ; il perd « tout ce qu'il possède sur lui » | `IDEES-CREATEUR-1511` §9 (15/11, 19 h 49) ; socle M |

## (b) Les règles proposées

### B1. L'équipement emporté
| Règle | Chiffre | Raison | Jeu de référence |
| --- | --- | --- | --- |
| Tout se prépare au salon ; **rien ne s'achète en partie** (créateur, M5) | ni boutique, ni marché noir, ni radar en partie ; seule exception proposée : la **nourriture** des commerces, payée avec les **billets portés** (police servie gratuitement), à confirmer par le QG | le salon prépare, la ville est le terrain ; manger reste un petit geste de partie | *Arc Raiders*, *Tarkov* |
| **Kit de base** gratuit et illimité, ne sort jamais de la réserve, ne compte pas au plafond, **toujours proposé sur l'écran de retour en jeu** (M6) | voleur : couteau, pistolet, 36 balles légères, crochets simples ; **2 pansements** au départ de la partie (pas à chaque retour) ; police : couteau, pistolet, gilet de service +100, 3 pansements (`Sac.csv`) | personne n'est jamais bloqué | *Arc Raiders* (kit gratuit) |
| **Plafond de valeur** de ce qu'on emporte, au départ **et à chaque retour en jeu** (M4) | **300 $ + 100 $ par niveau au-dessus du 1er**, 3 000 $ au plus (`Salon.csv` : `plafond_base`, `plafond_par_niveau`, `plafond_max`, baissés dans le même rapport que l'équipement, B11 et F1) | on choisit au lieu de tout prendre ; le débutant n'est pas écrasé | *DMZ* |
| Ce qui compte au plafond | prix d'achat de : arme 2 achetée, gilet, plaques renforcées, soins, outils, boîtes de munitions, objet de la poche sûre ; **pas le radar** (déjà limité à 1 par partie et à 2 500 $, au-dessus du plafond du niveau 15) | la poche sûre compte, sinon elle servirait à dépasser le plafond | — |
| Ne compte pas | le kit, la voiture, une arme **trouvée** en partie (rapportée par le convoi, elle compte quand on l'emporte à nouveau, à 20 % de son prix de boutique) | une trouvaille ne doit pas bloquer le départ | *Tarkov* |
| **« Ce que tu risques »** (M9 ; écran : lot 06) | panneau à bord rouge de l'écran Équipement : la valeur emportée, puis **« Mort ou arrêté : tu perds tout ce que tu emportes, sauf la poche sûre ; extrait ou délivré : tu gardes tout »** ; en partie, la valeur de ce qu'on porte s'affiche près du sac | le risque se lit avant de partir (pilier « le butin est un risque ») | *Tarkov*, *Arc Raiders* |

### B2. Ce qui revient, ce qui se perd (voleur)
**Partir avec le convoi** (règle et geste : **lot 01**, L1) : **dès 35:00**, à un point d'extraction ouvert, à la fin des 30 s d'extraction, E maintenu 2 s : le voleur quitte la partie avec son butin **et** son équipement. Avant 35:00 il ne fait que déposer le butin et reste en ville. Ce lot écrit seulement **ce qui revient et ce qui se perd** (tableau). Raison : tout voleur encore libre à 45:00 perd son équipement ; il faut donc une sortie, mais tard, sinon la police n'a plus personne en face (*Hunt: Showdown* : on sort quand on veut ; ici, seulement dans les 10 dernières minutes). **À revoir** : le créateur veut l'extraction à tout moment (16/11), propositions dans `96` ; d'ici là, cette règle reste la base de travail.

| Issue | Butin et argent ramassé | Armes (emportées ou trouvées), gilet, plaques | Soins, outils (sac) | Poche sûre | Voiture achetée |
| --- | --- | --- | --- | --- | --- |
| Butin déposé (extraction) | → profil : billets **sale**, objets → réserve | restent sur lui | restent | reste | — |
| Parti avec le convoi | → profil | **→ réserve** (arme trouvée comprise) | **→ réserve** | → réserve | revient au garage si intacte |
| **Délivré à temps** (M1) | **gardé** | **gardés** | gardés | gardée | — |
| **Mort** (vie perdue ; créateur : tout est perdu, M1) | **perdu** : tout tombe avec le sac et reste **4 min** au sol (M2, décidé par le créateur le 16/11) ; ramassé par un policier : 50 % du butin comptés pour la police (M3) | **perdus** (au sol avec le sac, M2) | **perdus** (idem) | **la seule chose qui revient** : reste sur lui pour la vie suivante | perdue pour la partie si détruite |
| **Arrestation confirmée** (et mort par le décor d'un recherché près d'une force, L8 ; « Se rendre », L3) | **100 % saisi** (M1, M3) ; plus aucun « 10 % crédités » | **saisis** (scellés, M2) | **saisis** | gardée (revient) | idem |
| Encore en ville à 45:00, arrêté au bouclage, partie quittée, inactif retiré (L11) | perdu pour le voleur ; libre à 45:00 ou arrêté au bouclage : **compté pour la police** (M3, lot 01) | **perdus** | perdus | **→ réserve** | → garage, « à réparer » si détruite ou saisie |
| **Éliminé** (4e vie perdue) | sa dernière perte suit la ligne Mort ou Arrestation ; **rien de plus** (L18 sans objet : tout est déjà perdu à chaque vie, M1) | — | — | **→ réserve** | idem |

- « Se rendre » donne maintenant le même résultat qu'une arrestation (tout saisi) : il ne fait gagner que du temps (lot 02).
- **Déconnexion** d'un voleur libre (L10, lot 01) : son sac tombe au sol ; revenu dans les 120 s, il ne perd rien d'autre ; sinon, « partie quittée ».
- L'argent et la réserve **du salon** ne sont jamais touchés en partie (M1) : seul ce qui est porté se perd.
- La police ne perd jamais son équipement (M7) : l'armoire le lui redonne à chaque retour ; son risque, c'est le temps, les vies, le malus et la réputation. Un gilet de police pris sur un policier à terre est un objet volé du voleur : il suit les règles ci-dessus.

### B2 bis. Le retour en jeu : choisir dans sa réserve (créateur, M4 ; écran : lot 07 B3 bis ; réapparition : lot 01 B12)
| Règle | Chiffre | Raison | Jeu |
| --- | --- | --- | --- |
| Quand | dès une vie perdue (mort ou arrestation confirmée), s'il lui reste une vie ; **jamais** pour un délivré (il n'a rien perdu) ni pour le policier (M7) | — | — |
| Ce qu'on choisit | armes, gilet, plaques, soins, outils, munitions **de sa réserve du salon**, sous le **plafond de valeur** de son niveau (B1) ; le **kit de base**, gratuit, est toujours en tête (M6) ; un radar seulement s'il n'en a pas déjà emporté un dans la partie (B7) | il s'équipe « sans rentrer dans sa base » (créateur) ; le plafond garde la même règle qu'au départ | *Warzone* (équipement choisi à l'avance) |
| Durée | **20 s** au plus ; réapparition dès qu'il valide (**10 s au moins**) ; à 20 s : son **dernier choix** si la réserve l'a encore, sinon le kit de base (chiffres : `Partie.csv`, lot 01 ; défaut : `Salon.csv`, F2) | l'attente reste courte : 4 min 28 s au pire en tout (M8, lot 02) | — |
| Le raccourci | marche **seulement sur cet écran**, jamais en plein jeu | sinon la réserve devient une armurerie de poche (changer d'arme en plein combat) | — |
| Réserve consommée (M11) | ce qu'il prend **sort de la réserve** tout de suite et est à nouveau en jeu : perdu à la vie suivante, rendu s'il part avec le convoi | chaque mort use la réserve : c'est ce qui donne envie de gagner pour racheter | *Tarkov*, *ARC Raiders* |
| Aucun achat (M5) | l'écran ne vend rien ; réserve vide = kit de base | on achète au salon, entre deux parties | — |
| Pas de voiture | la voiture de départ ne revient pas après une vie perdue (lot 01) | — | — |

### B3. Le sac (règles S6 gardées, détail `T06s` D-S6-1 à D-S6-10)
| Règle | Chiffre | Raison | Jeu |
| --- | --- | --- | --- |
| Emplacements | **6** ; **+1 par rang de « Dos solide »**, 8 au plus (compétence seulement, pas le niveau ; lot 06) | grandir le sac doit rester un choix de compétence | *Payday 2* |
| Hors emplacements | 2 armes, gilet, munitions, billets | — | — |
| Une pile par emplacement | pansements ×5, auto-injecteurs ×3, dose ×2, plaques de rechange ×3, le reste ×1 (`SacObjets.csv`, colonne `pile`) | — | *Apex* |
| Charge | billets ÷ 1 000 + charge des objets ; **léger** < 3, **moyen** 3-8 (course 88 %), **lourd** 8-15 (marche 92 %, course 75 %), **très lourd** ≥ 15 (marche 80 %, ni course ni saut) | 4 paliers se lisent d'un coup d'œil | *Payday 2*, *Sea of Thieves* |
| Poser / lancer | G court = poser (70 cm) ; G maintenu 0,35 s = lancer (7 m/s, × 0,85 moyen, × 0,6 lourd, × 0,35 très lourd) ; ramasser E 1 s ; **un sac posé à la fois** ; G ne lâche que le butin | passer le butin par-dessus un mur à un allié | *Payday 3* |
| Butin visible | plus de **200 $** porté (billets + valeur des objets) = sac visible = **recherché** (GD §8 ; lot 03) | voler gros se voit | *GTA* |
| Sac au sol | 5 min puis scellés ; sac d'un mort 4 min, **avec tout ce qu'il portait** (armes, gilet, objets : M2, créateur, 16/11) (`Sac.csv`, F8) | — | *Hunt* |
| Vol sur un joueur | seulement un sac tombé ou un menotté (D-S6-10) | pas de vol à la tire entre joueurs debout | *DayZ* |

### B4. La poche sûre
- **Une case**, sur le corps, jamais dans le sac. Elle accepte **un objet d'équipement** (outil, soin, plaque de rechange, radar) : jamais une arme, un gilet, des billets ni un objet de butin (déjà vérifié par le code, voir (d)).
- C'est **la seule chose qui revient toujours** (M1) : mort ou arrêté, il la garde sur lui pour sa vie suivante (elle compte au plafond de l'écran de retour), puis elle rentre dans la réserve à la fin de la partie, quoi qu'il arrive. Elle ne protège pas du vol du sac. Elle compte au plafond (B1).
- Raison : on garde sa pièce fétiche (la disqueuse, les crochets électroniques) sans protéger le butin. Jeu : le conteneur sûr de *Tarkov*, sans son défaut (y cacher le butin le plus cher).

### B5. La réserve du salon
| Règle | Chiffre | Raison | Jeu |
| --- | --- | --- | --- |
| Places | **100**, +10 tous les 5 niveaux (160 au niveau 30) ; le kit ne compte pas | ni corvée ni stock infini | *Arc Raiders* |
| Une réserve qui se **consomme** (M11) | tout ce qui est emporté (départ ou écran de retour, B2 bis) en sort ; seul le convoi le rend ; ouverte en partie **seulement** sur l'écran de retour | la réserve devient la vraie dépense du voleur | *Tarkov*, *ARC Raiders* |
| Une place | un article et sa quantité (99 au plus) ; une arme par place ; un objet de butin par place (même objet et mêmes flammes s'empilent) | — | — |
| Réserve pleine au retour | les objets de butin en trop sont **vendus tout seuls** au receleur au prix du jour, avec un message ; rien n'est détruit | jamais de perte bête | — |
| Revente | tout article acheté se revend **20 %** de son prix, en propre (armes comprises : GD §16) ; une seule ligne `revente_pct` (ce lot, L24) | vider la réserve sans faire de profit | *Payday 2* |
| Aucun échange entre joueurs hors partie | ni argent ni objet | pas de marché entre joueurs = pas de hausse des prix, pas de revente d'argent du jeu | *Hunt* |
| Deux carrières | réserve, niveau et argent séparés voleur / police, sans échange (GD §16) | — | — |

### B6. Les deux argents, la boutique et le marché noir
| Argent | D'où il vient | Ce qu'il paie | Où |
| --- | --- | --- | --- |
| **Sale** | billets extraits (+25 % au temps bonus) ; **30 % du prix du receleur** (B8) ; plus rien de l'arrêté (M1) | **marché noir** : armes à feu, munitions, crochets 2 et 3, disqueuse, **radar** | onglet « Marché noir », sous-titre **« darkweb »** (le marchand « Le Garagiste » de la maquette notée 20/20), **au salon seulement** (M5) |
| **Propre** | blanchiment, receleur (70 % de son prix), contrats du jour (lot 06), solde et primes de la police, départ 500 $ | **boutique** « Chez Dédé » : gilets, plaques, soins, pied-de-biche ; **garage** ; remise en état ; compteur de billets ; remise à zéro des compétences (lot 06) ; tenues (lot 06) | onglets Boutique et Garage |

- La police paie tout en propre (elle n'a pas de sale). Les prix de ses armes restent ceux de `Boutique.csv`.
- Le sale ne redevient jamais propre autrement que par le blanchiment ou le receleur. Le propre ne devient jamais sale.
- Raison : un seul coup d'œil dit quel argent sert à quoi. Jeu : *Payday 2* (deux argents), *Tarkov* (un marchand par spécialité).

### B7. Le radar à police (socle F, détaillé)
| Règle | Chiffre |
| --- | --- |
| Achat | marché noir **du salon seulement**, jamais en partie (M5 ; le « darkweb » du créateur est l'onglet du salon), **niveau 15**, **2 500 $ sale**, usage unique |
| Emporté | **1 au plus** par joueur et par partie, écran de retour compris ; prend un emplacement du sac (ou la poche sûre) ; ne compte pas au plafond (B1) |
| Effet | allumé (touche d'objet, 1 s ; lot 07) : les forces de l'ordre (joueurs, IA, SWAT, militaires) à moins de **150 m du porteur** apparaissent **20 s** sur la mini-carte du porteur et de son groupe, mises à jour **chaque seconde** (L40) |
| Pas de suite de radars | **un radar par groupe toutes les 2 min** (sinon 4 radars à la suite = 80 s de vue) |
| Contre-jeu | toute la police reçoit **« Brouillage détecté »** et le **quartier** (lot 03, R11) ; chaleur **+5** au porteur (acte `RADAR_POLICE`, lot 03) |
| Perdu | mort : il tombe avec le sac (M2, 16/11) ; arrêté : saisi ; délivré : gardé ; non utilisé et parti avec le convoi : revient à la réserve |
| Trouvé | la **caisse du largage** (14:00, lot 08) contient 1 radar ou 1 brouilleur (outil du lot 04), au hasard ; un radar trouvé ne compte pas dans le « 1 emporté » mais suit le délai de groupe |

Raison : un instant de vue, cher et qui se paie en chaleur, sans tuer la surprise du policier. Jeu : le drone de repérage de *Warzone*, le scanner de *GTA Online*.

### B8. Le receleur et la cote du jour
- **Trois filières** (bijoutier, casse auto, galerie-bar), **deux ouvertes par jour** (tirage à 6 h), à l'écran 4B du salon (pas sur la carte).
- **Prix d'un objet** = sa valeur (tirée à la prise, `SacObjets.csv`) × (1 + **cote du jour** de sa famille) × (1 − **commission**).
- **Cote du jour** : une par famille (bijoux, montres, or, électronique, art, divers, voitures), tirée à 6 h entre **−30 % et +30 %**, la même pour tous les joueurs ; chaque vente du **même objet par le même joueur** retire 10 % (jusqu'à −30 %), qui reviennent en 30 min.
- **Commission** = **20 % + 5 % par flamme** (0 à 4 flammes : 20, 25, 30, 35, 40 %) ; la filière spécialisée de la famille retire 2 points. Le receleur paie **70 % en propre** (sa commission tient lieu de blanchiment) **et 30 % en argent sale froid** (0 flamme ; `receleur_part_sale_pct`, F3).
- **Part en sale : décision de la session Production (16/11), à confirmer à l'essai.** Raison : le sale ne venait que des billets, alors que les gros lieux rapportent surtout des objets ; le joueur moyen partait sans l'arme voulue dans 30 % des parties de la bande C (47 % avant le recalage) ; avec 30 % en sale, moins d'une partie sur cinq dans chaque bande ; baisser les armes chères ne réglait pas la bande C (simulateur, `simulateur/RESULTAT.md` §4). Jeu : *Payday 2* (chaque coup paie en deux argents).
- **Flammes** (« le butin garde la chaleur du coup ») : à la prise, l'objet ou le billet reçoit le **palier de chaleur** du voleur (0 à 4), +1 s'il a été pris en forçant (alarme), 4 au plus. Il perd **une flamme par jour** en réserve.
- Raison : vendre devient un petit choix (vendre chaud tout de suite ou attendre), jamais une corvée : l'écran dit le meilleur jour. Jeu : les comptoirs de *Sea of Thieves*, le receleur de *GTA Online*.

### B9. Le blanchiment
- On confie une **tranche** d'argent sale (2 000 $ au plus) à une filière ouverte ; **1 min par 500 $** ; **2 tranches à la fois** ; le temps est celui du serveur et **tourne joueur déconnecté**.
- Commission : la même règle que B8 (20 % à 40 % selon les flammes de l'argent ; on blanchit d'abord le plus froid). Compteur de billets : 400 $ propres (800 $ dans GD §16, divisé par deux comme tous les prix), +15 % de vitesse chacun, 3 au plus (GD §16).
- **Perquisition** : une fois par jour, une filière tirée au hasard est annoncée « surveillée » 10 min avant, puis **fermée 20 min** : ses tranches sont **gelées** (le temps s'arrête), **jamais saisies**.
- Raison : perdre de l'argent hors ligne, sans rien pouvoir faire, est vécu comme une injustice (question 2) ; la perquisition reste un contretemps visible. Jeu : les affaires qui tournent hors ligne de *GTA Online*.

### B10. Les voitures et le garage
| Règle | Chiffre | Raison | Jeu |
| --- | --- | --- | --- |
| Achat | par niveau à la boutique (niveaux de `Boutique.csv` inchangés : 1, 3, 5, 8, 11, 14, 17, 20, 24, 28) ; **prix revus le 16/11** (F1) : voleur 0 / 150 / 200 / 400 / 600 / 800 / 1 050 / 1 350 / 1 700 / 2 150 $ propres (8 400 $ en tout) ; police inchangée (0 à 7 600 $, 29 800 $ en tout) | le voleur perd son équipement à chaque vie (M1) et ne met de côté qu'≈ 215 $ par partie : avec ces prix, le joueur moyen finit son garage vers la 63e partie (simulateur, non vérifié) ; la police ne perd rien (M7) : ses prix ne baissent pas, comme ceux de ses armes (F1) ; une voiture ne se perd jamais (remise en état), elle reste le grand achat durable | *GTA Online*, *Forza Horizon* |
| Voiture de départ | gratuite, jamais à réparer : voleur `car_002` Volute Vrille, police `car_053` Volute Quadrille | jamais bloqué | *Arc Raiders* |
| Une par partie | posée à 6 m du joueur au départ ; **détruite (moteur cassé) ou saisie : perdue pour le reste de la partie** (le voleur vole ensuite) | — | — |
| Remise en état (voleur) | **10 % du prix**, en propre, à payer avant de la reprendre ; sinon elle attend au garage « à réparer » (jamais de dette) | perdre une voiture achetée n'est jamais définitif | assurance de *GTA Online* |
| Remise en état (police) | **gratuite** (voiture de service, réparée au commissariat, GD §6) | percuter est le métier du policier : il ne doit pas payer pour bien faire | — |
| Voitures volées | jamais gardées ; une **voiture rare** livrée se vend comme un objet de la famille « voitures » (détail : lot 04) | carte neuve à chaque partie | *GTA Online* « Exotic Exports » |
| Peinture | gratuite (8 couleurs ; TL2 D9) | la couleur sert à la description (chaleur) | — |
| Puissance | une voiture chère gagne surtout en accélération et tenue, jamais de quoi semer à coup sûr une voiture de départ bien conduite (détail : lot 08) | l'argent n'achète pas la fuite | TL1 L12 |

### B11. Le circuit complet de l'argent
**Ce qui fait entrer l'argent** : billets extraits (sale) ; objets vendus (propre) ; contrats du jour (propre, lot 06) ; police : solde (`Grades.csv`, lot 06), 10 % du butin repris, primes des recherchés (règle : lot 06 ; versement : lot 03 ; L2). Plus aucun « 10 % de l'arrêté » (M1).
**Ce qui le fait sortir** : achats ; **ce qu'on porte, perdu à chaque vie perdue** (M1, M11 : c'est la grande dépense du voleur) ; consommables utilisés ; commissions de 20 à 40 % ; remises en état ; radar ; remise à zéro des compétences ; tenues. Le butin saisi (100 %) n'entre jamais.

**Partie moyenne d'un joueur seul** (L29 ; modèle à mesurer) : butin pris par **l'équipe** (tableau maître du lot 04, montants de L27) **÷ 2,5** (équipe moyenne) × **55 %** (part extraite). Parties par bande : courbe 600 + 235 × (n − 1) (`Progression.csv`, recalée le 16/11 ; L26 à aligner), **≈ 1 750 XP par partie** (simulateur, non mesuré). **Pertes** (hypothèses, `EconomieCibles.csv`) : **1,2 vie perdue** par partie + **0,3** fin sans convoi = **1,5 équipement perdu** par partie ; le **kit complet** (1re vie) est perdu 3 fois sur 4, le reste des pertes porte sur le **kit de retour**, plus léger, pris sur l'écran de retour. **Prix** : équipement du voleur **÷ 5** (F1 refait : il se perd maintenant à chaque vie), voitures à la grille F1 (jamais perdues), radar 2 500 $ (socle F).

| Bande (parties) | Coups de l'équipe (butin pris) | Revenu (extrait + contrats) | Kit complet / kit de retour | Perdu (0,75 × complet + 0,75 × retour) | Autres (consommables + remise + radar) | Reste |
| --- | --- | --- | --- | --- | --- | --- |
| A, niv. 1-5 (~5) | 3 à 4 petits coups N1 (≈ 930 $) | 212 + 145 = 357 $ | pistolet lourd (180 $) / soins, boîte (≈ 20 $) | ≈ 105 $ | ≈ 10 $ | **≈ 230 $** |
| B, niv. 6-11 (~9) | 3 à 4 coups N1 et N2 (≈ 1 850 $) | 403 + 162 = 565 $ | pistolet lourd, gilet +30, pansement (≈ 270 $) / gilet +30 (80 $) | ≈ 260 $ | ≈ 10 $ | **≈ 255 $** |
| C, niv. 12-19 (~19) | 3 à 4 coups, dont la bijouterie, la villa ou l'entrepôt (≈ 3 300 $) | 706 + 160 = 866 $ | fusil à pompe, soins (≈ 480 $) / gilet +30, soins, boîte (≈ 140 $) | ≈ 465 $ | ≈ 50 $ | **≈ 230 $** |
| D, niv. 20-30 (~31) | 3 à 4 coups, un grand coup tenté une partie sur deux (≈ 5 200 $) | 1 147 + 172 = 1 319 $ | fusil à pompe, gilet +50, soins (≈ 700 $, 26 % du plafond du niveau 25 (2 700 $)) / gilet +50, pansement (≈ 210 $) | ≈ 690 $ | ≈ 235 $ (1 radar sur 10 compris) | **≈ 200 $** |

(Chiffres du simulateur du 16/11, joueur moyen seul, 200 joueurs (`simulateur/RESULTAT.md`) : **non vérifiés dans le jeu**. Second nombre du revenu : contrats et +25 % du temps bonus. Le reste retire aussi les commissions du receleur et du blanchiment (≈ 15 / 40 / 120 / 190 $). Avec les anciens prix ÷ 2, le kit de la bande C (~2 400 $) perdu 1,5 fois par partie coûtait trois fois le revenu : ruine assurée, d'où le ÷ 5.)

**Combien de parties pour chaque achat clé** (parties jouées avant de pouvoir l'acheter, joueur moyen du milieu, simulateur du 16/11, non vérifié ; armes, gilets, radar : ouvert à son niveau et payable ; voitures : achetées dans l'ordre en gardant de quoi se rééquiper) :

| Achat (niveau) | Prix | Parties |
| --- | --- | --- |
| Gilet +30 (2) | 80 $ propres | 1 (les 500 $ de départ en paient 6) |
| Pistolet lourd (3) / Mitraillette (5) | 180 / 300 $ sale | 2 / 4 |
| Violane Riff, 2e voiture (3) | 150 $ propres | 3 |
| Volute Rebond (8) | 400 $ propres | 9 |
| Fusil d'assaut (10) / Gilet lourd +70 (11) | 750 sale / 500 propres | 11 / 12 |
| Radar à police, un usage (15) | 2 500 $ sale | 31 : « très cher », comme demandé |
| Mitrailleuse (18) | 1 500 $ sale | 30 : on ne l'emporte que pour un grand coup |
| Embrun Frisson (20) / Kestrane Alibi, la plus chère (28) | 1 350 / 2 150 $ propres | 36 / 63 (garage complet) |

**Police** (aucune perte, armoire gratuite, M7) : gagne ≈ 450 $ (gardien) à 1 200 $ (commissaire) par partie (non vérifié) ; tout lui reste. Ses armes (12 200 $, prix inchangés) en ≈ 18 parties ; ses voitures (29 800 $, prix inchangés le 16/11 : elle ne perd rien) en ≈ 35 parties.

**Jamais à court plus de 2 parties** (M11) : pire partie = 4 vies perdues (kit complet + 3 kits de retour) et rien d'extrait, soit 330 / 515 / 915 / 1 330 $ selon la bande ; l'argent du salon, lui, ne bouge pas. Même sans un dollar d'avance, une partie au **kit de base** (revenu supposé à 60 % : 214 / 339 / 520 / 791 $) rachète un kit complet (180 / 275 / 495 / 700 $) : **1 partie à court, 2 si elle tourne mal aussi**. Règle de prix qui en découle : **kit complet type ≤ 60 % du revenu d'une partie de sa bande** ; le simulateur (n° 1) le vérifie : 48 à 55 %, à court dans 0,4 % des parties, jamais plus d'une partie de suite pour 19 joueurs moyens sur 20 (16/11).
**Pas de blocage** : l'argent ne descend jamais sous 0 (aucun achat à crédit, la remise en état attend) ; le kit de base est toujours proposé (M6) et la voiture de départ est là au début de chaque partie ; aucun lieu n'exige un objet qu'on ne trouve **qu'**à la boutique (lot 04) ; un voleur qui perd tout garde son XP, son argent et sa réserve du salon, et ses contrats.
**Pas d'inflation** : en ~64 parties (niveau 30), le joueur moyen met de côté ≈ 14 100 $ (5 × 230 + 9 × 253 + 19 × 232 + 31 × 202) ; une part reste en réserve (kits de retour, argent sale du prochain radar), le reste paie les 9 voitures à acheter (8 400 $) : la dernière tombe vers la 63e partie (simulateur). Pendant ce temps, l'équipement perdu en a retiré ≈ 33 000 $ (5 × 105 + 9 × 261 + 19 × 464 + 31 × 689) : la perte à chaque vie est un puits d'argent qui **grandit avec la richesse** (plus on emporte, plus on perd). Sans échange entre joueurs, un stock d'argent ne fait monter aucun prix. **Après le garage complet**, l'argent dort (bande D : ≈ 7 parties de reste au milieu, simulateur) ; la police aussi accumule en fin de collection : tenues, saisons et récompenses sans avantage (lot 06) doivent servir de débouché.
**Seuils de surveillance** (essai `ECO.Simulation`, puis mesure réelle) : argent dormant médian d'une bande < 3 parties de « reste » ; part des joueurs sans aucun équipement acheté emporté < 30 % (au-delà, la peur de perdre est trop forte) ; part des joueurs ruinés (moins que le gilet +30) après le niveau 6 < 5 % ; **parties de suite au seul kit faute d'argent : 2 au plus pour le joueur médian, 3 au plus pour 95 %**.

## (c) Les trois questions

| Règle | (1) Abus | (2) Vécu du perdant | (3) Identité | Verdict |
| --- | --- | --- | --- | --- |
| B1 plafond | acheter cher puis tout cacher en poche sûre → la poche compte au plafond | le débutant ne croise pas un équipement à 3 000 $ qu'il ne peut pas emporter lui-même avant longtemps ; l'écart reste borné | « ce que tu risques » rend le départ tendu | gardée |
| B2 convoi dès 35:00 | sortir à 10:00 avec un butin facile → interdit avant 35:00, on ne fait que déposer le butin | qui doit partir tôt quitte la partie et perd son équipement, il le savait (panneau) | la fin de partie devient une course vers les points, la police les campe | tranché : L1 (règle du lot 01) ; à revoir (Q8, `96`) |
| B2 tout perdu à chaque vie perdue (créateur, M1) | se faire tuer par un ami pour lui « passer » son matériel au sol → il ne vaut que ce qu'on a emporté, sous le plafond, et l'ami doit le porter (charge, sac visible) ; se faire arrêter exprès pour priver la police → l'arrestation donne tout à la police (100 %, M3) ; quitter la partie pour sauver son matériel → « partie quittée » le perd aussi | dur, mais juste et lisible : le panneau « Ce que tu risques » l'a dit avant de partir ; il garde XP, argent et réserve du salon, poche sûre et kit gratuit ; délivré à temps, il garde tout | c'est un jeu d'extraction (« le butin n'est gardé qu'à l'extraction ») ; la poche sûre prend tout son sens (*Tarkov*, *ARC Raiders*) | créateur ; gardée |
| B2 où va ce qu'il portait (M2) | « au sol 4 min » : tuer pour piller → c'est voulu, et la police n'y gagne que 50 % du butin, moins qu'une arrestation | au sol, son équipe peut tout reprendre en 4 min : une seconde chance qui se joue | la ville se pille | **décidé par le créateur le 16/11** (Q1) |
| B2 bis écran de retour (M4) | raccourci en plein combat → seulement sur cet écran ; mourir exprès pour changer d'arme ou de place → coûte une vie et tout ce qu'il porte, il se punit seul ; dépasser le plafond en plusieurs retours → le plafond vaut à chaque retour | il repart en 20 s au plus avec ce qu'il possède, jamais les mains vides (kit) ; l'attente reste ≤ 4 min 28 s (M8) | l'équipement choisi à l'avance (*Warzone*) ; la réserve s'use, il faut voler pour la remplir | gardée |
| B1 aucun achat en partie (M5) | acheter un radar au moment voulu → impossible, on prépare au salon ; seule la nourriture reste, sans effet sur le combat | il savait ce qu'il emportait | le salon prépare, la ville est le terrain | créateur ; nourriture à confirmer par le QG |
| B11 prix de l'équipement ÷ 5 | tout acheter tôt et faire un stock → la réserve a des places (B5), et chaque vie en consomme | le perdant rachète un kit complet en une partie au kit de base (B11) | perdre fait mal sans ruiner | proposée (suite de M11) |
| B3 sac visible > 200 $ | se répartir le butin à 199 $ chacun → c'est du jeu d'équipe, et chacun porte un risque | — | voler gros se voit | gardée |
| B4 poche sûre | y garder la disqueuse : voulu ; y cacher du butin : refusé par le serveur | il garde au moins sa pièce fétiche | le butin reste un risque | gardée |
| B5 revente 20 % | acheter au marché noir et revendre propre = blanchir à 80 % de perte : pire que le blanchiment | — | — | gardée |
| B7 radar | 4 radars à la suite dans un groupe → 1 par groupe toutes les 2 min ; radar permanent impossible (usage unique, 20 s) | le policier apprend le brouillage et le quartier : il n'est pas pris en traître | la police sait qu'on la regarde ; le porteur chauffe : « le point chaud, c'est toi » | corrigée (délai de groupe ajouté) |
| B8 cote | vendre 30 bijoux d'un coup à +30 % → −10 % par vente du même objet ; tout garder 4 jours pour perdre les flammes → limité par les places de la réserve | vendre « au mauvais jour » coûte au pire 30 %, jamais tout | le butin chaud coûte cher : la chaleur suit le voleur jusqu'au salon | gardée |
| B8 receleur 30 % en sale | changer du propre en sale : impossible, seuls les objets volés se vendent au receleur (l'équipement acheté se revend 20 % en propre, B5) ; garder ce sale pour le marché noir : voulu | le voleur qui a perdu son arme la rachète avec ses objets volés, sans attendre des billets | voler des objets arme le voleur : le marché noir vit du butin | décision de la session Production (16/11), à confirmer à l'essai |
| B9 blanchiment | régler l'horloge de son PC → seul le temps du serveur compte | aucune perte hors ligne (perquisition = gel) | — | corrigée (GD §16 disait « tranche saisie ») |
| B10 remise 10 % | laisser sa voiture intacte quelque part pour éviter la remise → elle revient gratuite : voulu | la voiture n'est jamais perdue ; au pire elle attend au garage | la voiture saisie est une victoire visible de la police | gardée ; police gratuite (corrigée) |
| B10 prix des voitures (grille F1, revue le 16/11) | aucun nouvel abus (pas d'échange entre joueurs) | le débutant achète sa 2e voiture vers la 3e partie ; le joueur moyen finit son garage vers la 63e | « ce que tu risques » reste lisible : le plafond baisse aussi ; la police, qui ne perd rien, garde ses prix | proposée (suite de L29 ; simulateur du 16/11) |
| B11 collusion | un ami policier arrête son ami voleur pour toucher sa prime → le voleur perd tout son butin et tout ce qu'il porte (M1) et sa prime retombe à 0 ; garde-fous de L2 (jamais entre deux comptes du même groupe depuis 30 jours, 3 primes par jour au plus par policier, butin ≥ 500 $ ou palier ≥ 3) | — | — | tranché : L2 (lot 06) ; à surveiller (k) |

## (d) Ce qui existe déjà

| Quoi | Noms exacts | État |
| --- | --- | --- |
| Boutique | `Source/HotPoint/Salon/HotPointBoutique.h` : `FHotPointArticle` (`Nom`, `Categorie`, `Camp`, `Niveau`, `Prix`, `bSale`, `Objet`, `Quantite`, `bKit`, `NomAffiche`), `EHotPointCategorieArticle` (Arme, Munitions, Gilet, Plaque, Soin, Outil, Voiture, Inconnue) ; `HotPointBoutique.cpp` : `Plafond()`, `VoitureDeDepart()`, `Trouver()` | lu ; essais TL1 verts le 12/11 (fiche TL1), **non relancés depuis** |
| Salon du joueur | `HotPointSalon.h` : `UHotPointSalon` (sauvegarde par `INarrativeSavableComponent`), `FHotPointChoixSalon` (`Arme`, `Gilet`, `Plaques`, `Objets`, `Voiture`), `ServeurAcheter`, `ServeurChoisir`, `ServeurRemettreEnEtat`, `ServeurLancer`, `ServeurAppliquer`, `ServeurRendre`, `ServeurFinDePartie`, `ServeurVoitureAbimee`, `ServeurDonnerArgent`, `ServeurSauver`/`ServeurCharger` ; répliqués : `NiveauVoleur`, `NiveauPolice`, `ArgentSale`, `ArgentPropre`, `Reserve` | lu. **Vérifié** : `FHotPointChoixSalon` n'a **pas** de poche sûre ; `ValeurChoix` compte arme, gilet, plaques renforcées et objets (munitions comprises) ; `ServeurRendre` n'est appelé nulle part ; le départ met soins et outils par `RecevoirObjet`, pas par `ServeurChargerEquipement` |
| Écran | `HotPointEcranSalon` (commande `HotPoint.Salon.Ecran`), écran simple sans style | lu par le lot 06 ; non vu par moi |
| Essais salon | `Salon/Tests/HotPointTL1Test.cpp` : `HotPoint.TL1.Donnees`, `HotPoint.TL1.Reseau`, `HotPoint.TL1.ServeurDedie` | verts le 12/11 selon la fiche ; non relancés |
| Gilet | `Equipement/HotPointArmure.h` : `UHotPointArmure` (`ServeurAbsorber`, `ServeurEquiperGilet`, `ServeurAjouterPlaques`, `ServeurAjouterPlaquesRechange`, `ServeurMisATerre`), `UHotPointArmures` | lu (en-tête) ; non vérifié en jeu |
| Sac | `Sac/HotPointSac.h` : `UHotPointSac` (`ServeurPoser(bLancer)`, `ServeurLacher`, `ServeurPrendre`, `ServeurArrestationConfirmee(PartSaisie)`, `ServeurReprendreGarde`, `ServeurExtraire(bTempsBonus, PartChaude)`, `ServeurChargerEquipement(Objets, ObjetPocheSure)`, `ServeurFinDePartie`, `ServeurArreteParMilitaires`) ; `HotPointSacAuSol`, `HotPointSacContenu` (`PocheSure`) | lu. **Vérifié** : la poche sûre refuse le butin et les contenants (`HotPointSac.cpp` l. 417) ; `ServeurExtraire` n'est appelé que par les essais (aucune extraction en jeu) ; « chaud » = une seule part chaude, pas des flammes. Essais `HotPoint.T06s.*` verts (11-12/11, fiche) ; essai du créateur attendu |
| Receleur, cote, filières, blanchiment, radar, marché noir séparé | — | **rien dans `Source/`** (recherche faite) |
| Données | `Boutique.csv` (51 articles, lu en entier) ; `Salon.csv` (8 réglages) ; `Sac.csv` (`emplacements` 6, `butin_visible_min` 200, `charge_moyen/lourd/tres_lourd` 3/8/15, `kit_voleur` CROCHETS_1:1;PANSEMENT:2, `kit_police` PANSEMENT:3, `arrestation_garde_pct` 10, `tue_au_sol_s` 240, `extraction_bonus_pct` 25) ; `SacObjets.csv` (36 objets, pas de colonne de famille) ; `VoituresJouables.csv` (20) ; `VoituresRares.csv` ; `Nourriture.csv` (8) ; `Soins.csv` (5) ; `Armure.csv` (7) | lus |
| Fiches | TL1 (chemin principal fait, 12/11) ; TL2 (maquette 20/20 le 15/11) ; T06s (vert, essai du créateur attendu) | lues |
| Base du joueur | `ARCHITECTURE.md` §5 : joueur, armes, tir, **inventaire** = pack RPG_Engine ; Narrative Pro en réserve ; l'ancien système du joueur est arrêté (`BILAN-1411` §2) | TL1 et T06s ont été prouvés **sur l'ancienne base** seulement |

## (e) Ce qui manque

1. Le **pont** entre l'inventaire du pack RPG_Engine et notre sac et notre salon (qui tient quoi) : non vérifié, rien d'écrit.
2. Poche sûre au salon (`FHotPointChoixSalon`) et départ par `ServeurChargerEquipement`.
3. Pertes **à chaque vie perdue** et retours de fin de partie (B2, M1 ; le geste « Partir avec le convoi » est au lot 01) : tout ce qu'on porte perdu sauf la poche sûre, délivré qui garde tout, saisie à 100 % (`ServeurArrestationConfirmee(PartSaisie)` appelé avec 100 % ; `arrestation_garde_pct` de `Sac.csv` à 0) ; l'appel de `ServeurRendre` ; plus de « 10 % crédités ».
3 bis. **Écran de retour en jeu** côté serveur (B2 bis, M4) : la liste permise de la réserve sous le plafond, le kit en tête, le dernier choix, la sortie de la réserve, le refus hors de l'écran ; rien n'existe (l'écran est au lot 07).
4. Réserve à places (B5), vente automatique, revente 20 % ; plafond qui compte la poche sûre et les armes trouvées.
5. Flammes du butin (0 à 4) au lieu de la seule « part chaude ».
6. Receleur, cote du jour, filières, blanchiment par tranches au temps du serveur, perquisition (B8, B9).
7. Radar (achat, emport, allumage, envoi des positions au seul groupe, délai de groupe) ; côté police : lot 03.
8. Voiture perdue pour la partie quand elle est détruite ou saisie ; remise gratuite pour la police ; prix revus.
9. Sauvegarde de tout ce qui précède (aujourd'hui : sauvegarde de la machine serveur par Narrative ; demain le profil sur Nakama, lot 08 ; rien d'ouvert à un joueur extérieur avant, L35).
10. Simulateur de l'économie (B11) et mesures réelles.

## (f) Données (prêtes à devenir des CSV ; rien n'est écrit dans `Data/`)

**F1. `Data/Boutique.csv` (existante) : changements.** Supprimer `OUTIL_CROCHETS_1` (les crochets simples sont dans le kit). Ajouter une colonne `marchand` (`BOUTIQUE`, `MARCHE_NOIR`, `GARAGE`). Ajouter :
`RADAR_POLICE,OUTIL,VOLEUR,15,2500,SALE,RADAR_POLICE,1,0,MARCHE_NOIR,Radar à police (usage unique)` (même ligne que le lot 06, plus la colonne `marchand`) ;
`COMPTEUR_BILLETS,OUTIL,VOLEUR,6,400,PROPRE,COMPTEUR_BILLETS,1,0,BOUTIQUE,Compteur de billets (+15 % de vitesse de blanchiment)`.
**Prix de l'équipement du voleur divisés par cinq** (refait le 15/11 au soir : il se perd maintenant à chaque vie, M1, M11 ; arrondis à 10 $ sous 200 $, à 50 $ au-dessus ; colonne `prix`) : armes, munitions, gilets, outils, soins, plaques ; **sauf** `RADAR_POLICE` (2 500 $, socle F) et `COMPTEUR_BILLETS` (400 $, objet du salon qui ne se perd pas). Prix : pistolet lourd 180, mitraillette 300, fusil à pompe 450, fusil d'assaut 750, fusil de précision 1 050, mitrailleuse 1 500 ; munitions légères 10, lourdes 30 ; gilets 80 / 200 / 500 ; plaque renforcée 120, plaque de rechange 30 ; pansement 10, auto-injecteur 20, dose de relevage 50, trousse 70 ; pied-de-biche 20, crochets de précision 120, disqueuse 500, crochets électroniques 350. Les lignes `TOUS` (plaques, soins) baissent aussi pour la police, qui n'en perd jamais : sans effet sur son équilibre. Les prix des armes de police ne changent pas. Seule source de ces prix : `Boutique.csv` (ce lot).
Prix des voitures, rang 1 à 10 (colonne `prix` ; voleur revu le 16/11 d'après le simulateur, police inchangée : elle ne perd rien, M7) :

| Rang | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Voleur | car_002 | car_047 | car_051 | car_017 | car_046 | Taipan | RoebuckStriker | Cotes_Legend | Thunderbolt_T40 | car_016 |
| Police | car_053 | car_028 | car_015 | car_031 | Stalion69 | car_037 | car_048 | DelrayVenom | car_023 | car_039 |
| Prix voleur ($ propres) | 0 | 150 | 200 | 400 | 600 | 800 | 1 050 | 1 350 | 1 700 | 2 150 |
| Prix police ($ propres) | 0 | 500 | 800 | 1 400 | 2 100 | 2 800 | 3 800 | 4 800 | 6 000 | 7 600 |

**F2. `Data/Salon.csv` (existante)** (`Name,valeur,description`). **À changer** : `plafond_base` 300, `plafond_par_niveau` 100, `plafond_max` 3 000 (au départ et à chaque retour en jeu, M4). **À ajouter** (ce lot en est le seul propriétaire, L24 ; le lot 06 renvoie ici et retire `revente_arme_pct`) : `reserve_places_base,100` ; `reserve_places_par_5_niveaux,10` ; `reserve_pile_max,99` ; `revente_pct,20` ; `poche_sure_cases,1` ; `remise_etat_police_pct,0` ; `arme_trouvee_valeur_pct,20` ; `pansements_depart_voleur,2` (remplace `PANSEMENT:2` de `kit_voleur` dans `Sac.csv`, pour ne pas en redonner à chaque retour en jeu) ; `retour_defaut,DERNIER` (à 20 s sur l'écran de retour : le dernier choix si la réserve l'a encore, sinon `KIT`, M4) ; `radar_au_plafond,0`. Les 20 s et les 10 s de l'écran de retour ne sont **pas** ici : `Partie.csv` (lot 01, L24). L'heure du convoi n'est **pas** ici : `Extraction.csv` `partir_des_s` 2100 (lot 01, L1). Une seule `Salon.csv` (`tables/05/Salon.csv`) : le lot 06 y ajoute ses 8 lignes (insigne SWAT et contrats du jour, fiche 06 (f)), dont il reste le propriétaire.

**F3. `Data/Blanchiment.csv` (nouvelle)** `Name,valeur,description` :
`commission_base_pct,20` ; `commission_par_flamme_pct,5` ; `commission_max_pct,40` ; `filiere_specialisee_points,2` ; `receleur_part_sale_pct,30` (B8, 16/11) ; `secondes_par_500,60` ; `tranche_max,2000` ; `tranches_simultanees,2` ; `compteur_vitesse_pct,15` ; `compteur_max,3` ; `flamme_perte_par_jour,1` ; `flammes_max,4` ; `flamme_forcer,1` ; `perquisitions_par_jour,1` ; `perquisition_annonce_min,10` ; `perquisition_duree_min,20` ; `cote_amplitude_pct,30` ; `cote_baisse_vente_pct,10` ; `cote_baisse_max_pct,30` ; `cote_remontee_min,30` ; `heure_du_jour,6` ; `filieres_ouvertes,2` ; `graine,0` (0 = hasard ; autre nombre = toujours le même tirage, pour les essais).

**F4. `Data/Filieres.csv` (nouvelle)** `Name,nom,familles_specialite` : `BIJOUTIER,Le bijoutier,BIJOUX;MONTRES;OR` ; `CASSE_AUTO,La casse auto,VOITURES;ELECTRONIQUE` ; `GALERIE_BAR,La galerie-bar,ART;DIVERS`.

**F5. `Data/Radar.csv` (nouvelle)** `Name,valeur,description` : `portee_m,150` ; `duree_s,20` ; `rafraichi_s,1` (L40 ; seule source, le lot 07 la lit ici) ; `allumage_s,1` ; `emportes_max,1` ; `delai_groupe_s,120` ; `largage_objets,RADAR_POLICE;BROUILLEUR` (code du brouilleur : lot 04, non vérifié). La chaleur (+5) n'est pas ici : acte `RADAR_POLICE` du lot 03, seule source.

**F6. `Data/SacObjets.csv` (existante) : colonne `famille` à ajouter** : TELEPHONE, ECOUTEURS, RADIO, APPAREIL_PHOTO, ORDINATEUR = `ELECTRONIQUE` ; MONTRE, MONTRE_OR = `MONTRES` ; BIJOUX = `BIJOUX` ; LINGOT = `OR` ; SACOCHE, MALLETTE, CARTOUCHES et les contenants = `DIVERS` ; SAC_BILLETS = `ARGENT` (devient de l'argent sale à l'extraction) ; équipement, soins, nourriture = vide (pas vendables au receleur, revente 20 %). Nouvelle ligne : `RADAR_POLICE,EQUIPEMENT,0,0,1,0.3,0,,0,radar à police (lot 05)` (famille vide).

**F7. `Data/EconomieCibles.csv` (nouvelle, lue par le simulateur et les essais)** `Name,niveau_min,niveau_max,butin_pris_equipe,equipe_moyenne,part_extraite_pct,contrats,kit_complet,kit_retour,vies_perdues,fin_sans_convoi_pct,kit_complet_perdu_pct,revenu_kit_base_pct,consommables,voiture_rang,destruction_pct,radar_frequence` (l'extrait par joueur se calcule : pris ÷ équipe × part ; équipements perdus par partie = vies perdues + fin sans convoi ; l'XP par partie se lit au lot 06, L26) :
`BANDE_A,1,5,950,2.5,55,150,180,50,1.2,30,75,60,20,2,30,0` ; `BANDE_B,6,11,1850,2.5,55,150,275,80,1.2,30,75,60,30,4,30,0` ; `BANDE_C,12,19,3300,2.5,55,150,495,140,1.2,30,75,60,50,6,30,0.05` ; `BANDE_D,20,30,5200,2.5,55,150,700,210,1.2,30,75,60,60,8,30,0.1` (16/11 : butin aux chiffres du tableau maître du lot 04, kits C et D baissés, simulateur).

**F8. `Data/Sac.csv` (existante) : changements** (M1, M2). `arrestation_garde_pct` 10 → **0** (plus rien n'est gardé ni crédité). `tue_au_sol_s` 240 inchangé (seule table de cette durée ; `Combat.csv` du lot 02 y renvoie, L24). Pas de colonne ici pour le choix de M2 : il est lu dans `Combat.csv` (`mort_porte_va`, lot 02, une seule case) : SOL (M2, décidé par le créateur le 16/11 : armes, gilet et objets tombent avec le sac, 4 min). La part comptée pour la police (`sac_mort_saisi_police_pct`) reste au lot 02.

## (g) Le serveur décide

| Qui | Envoie | Reçoit |
| --- | --- | --- |
| Client au salon | intentions : « j'achète X », « je choisis cet équipement », « je mets Y en poche sûre », « je vends Z », « je confie 2 000 $ », « je répare » | son argent, sa réserve, ses tranches et leur temps restant, la cote du jour, les prix calculés, les refus et leur raison |
| Client en partie | « je pose / lance mon sac », « je ramasse », « j'allume le radar », « je pars avec le convoi », « je paie à manger » ; **sur l'écran de retour seulement** : « je prends X de ma réserve », « je valide » | la charge de son sac, la valeur portée, le refus éventuel ; pendant 20 s, les positions du radar s'il en est le porteur ou du groupe ; sur l'écran de retour : la liste permise de sa réserve (sous le plafond), l'heure de fin de l'écran |
| Serveur de partie | — | vérifie et décide tout ; à **chaque vie perdue**, ce qui est perdu (M1), où il va (au sol 4 min, M2) et ce qui sort de la réserve (M4) ; en fin de partie, la liste de ce qui revient et de ce qui est perdu, écrite dans le profil |

**Le client n'a jamais le droit de décider** : un prix, une cote, une commission, une flamme, la valeur d'un objet, son argent, ce qu'il possède, le plafond, ce qui revient ou se perd, la poche sûre, la charge et le palier du sac, le seuil de 200 $, le temps d'une tranche (jamais l'horloge du PC), la perquisition, l'état d'une voiture, la remise en état, qui voit le radar, s'il a été délivré à temps, ce qu'il prend de sa réserve au retour (le serveur vérifie qu'il le possède, le plafond et les 20 s), le dernier choix. **Toute demande d'achat ou de vente venue d'un client en partie est refusée** (M5) ; toute prise dans la réserve hors de l'écran de retour aussi. Les positions de la police ne sont **jamais** envoyées à un client voleur hors des 20 s de son radar, et seulement celles à moins de 150 m. La réserve n'est envoyée qu'à son propriétaire (en partie : seulement pendant son écran de retour).

## (h) Écrans et sons touchés

- **Salon** (construction et habillage : lot 06, d'après la maquette 20/20) : écran 2 Équipement (2 armes, sac 6 cases, poche sûre, « ce que tu risques » au nouveau texte de M9, valeur / plafond) ; écran 3 Réserve (places, filtres, flammes, revente) ; écran 4A Boutique et marché noir « darkweb » (radar avec son cadenas « Niveau 15 ») ; écran 4B Receleur et blanchiment (cote du jour, filières ouvertes et surveillée, flammes, prix, tranches, minuteries) ; écran 5 Garage (prix revus, « à réparer · 10 % », voiture de départ « Gratuite »). Changement de la maquette : les prix (« Volute Rebond · 7 000 $ » devient 1 400 $ ; l'infobulle de remise en état affiche 10 % du prix, soit 140 $ pour elle ; l'équipement ÷ 5) ; le bloc « Ce que tu risques » et la fiche TL2 (« ses 2 armes et son gilet acheté reviennent ») à corriger (M9, lot 06).
- **Écran de retour en jeu** (écran : lot 07 B3 bis ; M4) : ce lot fournit la liste de la réserve permise (sous le plafond), le kit de base en tête, le dernier choix, la valeur choisie / plafond ; aucun prix, aucun achat.
- **En partie** (lot 07) : sac avec ses cases, pictogramme du palier de charge, valeur de ce qu'on porte (perdu à la mort ou à l'arrestation), alerte « Sac visible » à 200 $ ; poche sûre ; radar : 20 s de points sur la mini-carte et compte à rebours ; message « Partir avec le convoi » au point d'extraction dès 35:00 (règle : lot 01).
- **Fin de partie** (écrans : lot 06 ; bilan : lot 01 ; L25) : ce lot fournit la liste « Revenu à la réserve » et « Perdu » (vie par vie), avec leur valeur ; plus de ligne « 10 % crédités » (M1).
- **Sons** (fabrication : lot 07) : achat (caisse), refus, vente au receleur (billets comptés), tranche prête (notification courte), perquisition annoncée, fermeture éclair du sac, sac lancé et reçu, souffle du joueur au palier très lourd, allumage du radar (court balayage) et bip de fin, « Brouillage détecté » côté police (lot 03), voiture « à réparer ».

## (i) Essais automatiques à écrire

| Nom | Ce qu'il vérifie | Preuve à l'écran (capture de `Tools\Jouer.bat`) |
| --- | --- | --- |
| `HotPoint.ECO.Simulation` | 200 joueurs simulés sur 60 parties par bande (`EconomieCibles.csv`), pertes à chaque vie (M11) : jamais d'argent négatif, kit toujours disponible, seuils de B11 respectés (dont **2 parties à court au plus** pour le joueur médian), kit complet ≤ 60 % du revenu, parties par achat clé à ±25 % du tableau | tableau de résultats (outil sans Unreal) |
| `HotPoint.ECO.Depart` | sur la base du pack : arme 2, gilet, sac, poche sûre, voiture à 6 m ; refus au-dessus du plafond (poche sûre comprise) | joueur posé dans la ville avec son équipement et sa voiture |
| `HotPoint.ECO.Retours` | les issues de B2 (déposé, convoi, **délivré à temps**, mort, arrêté, « se rendre », mort par le décor comptée arrestation, 45:00, bouclage, éliminé, partie quittée, déconnexion revenue à 119 s) : mort ou arrêté = tout perdu sauf la poche sûre, délivré = tout gardé, saisie à 100 %, aucun argent crédité, matériel du mort au sol 4 min (`mort_porte_va` SOL, `Combat.csv`, M2 décidé le 16/11), argent et réserve du salon intacts, part comptée pour la police (le refus du convoi avant 35:00 est essayé par le lot 01) | écran de fin « Revenu / Perdu » |
| `HotPoint.ECO.RetourEnJeu` | 2 clients, 50 ms : après une mort, l'écran propose la réserve sous le plafond et le kit en tête ; ce qui est pris sort de la réserve ; validé à 10 s, réapparition ; à 20 s sans choix : dernier choix, ou kit si la réserve ne l'a plus ; réserve vide = kit ; 2e radar refusé ; aucun achat proposé ; prise dans la réserve hors de l'écran refusée ; policier : aucun écran | écran « Retour en jeu » avec la réserve et le compte à rebours |
| `HotPoint.ECO.Sac` | 6 cases, piles, 4 paliers, poser/lancer, un sac posé à la fois, recherché à 201 $ et pas à 200 $ | sac au dos, étiquette rouge à 201 $ |
| `HotPoint.ECO.Reserve` | places selon le niveau, piles de 99, vente automatique si pleine, revente 20 % | écran Réserve « 100 / 100 » et message de vente |
| `HotPoint.ECO.Receleur` | prix = valeur × cote × commission ; graine fixe ; −10 % par vente du même objet et retour en 30 min ; flamme perdue en un jour (temps simulé) ; filière spécialisée −2 points | écran 4B avec la cote et le prix attendu |
| `HotPoint.ECO.Blanchiment` | tranche de 2 000 $ en 4 min, 2 à la fois, temps qui avance joueur déconnecté, commission selon les flammes, perquisition qui gèle sans saisir, compteur +15 % | minuterie « Prêt dans … » |
| `HotPoint.ECO.Radar` | 2 clients voleurs du même groupe + 1 voleur d'un autre groupe + 1 policier : seuls les 2 premiers reçoivent les positions, à moins de 150 m, pendant 20 s, rafraîchies chaque seconde ; « Brouillage détecté » et quartier chez le policier ; +5 de chaleur ; 2e radar du groupe refusé avant 2 min | mini-carte du porteur avec les points ; message chez le policier |
| `HotPoint.ECO.Garage` | voiture détruite ou saisie : perdue pour la partie, « à réparer 10 % » au salon ; voiture de départ jamais à réparer ; police gratuite ; voiture volée jamais gardée | écran Garage « À réparer » |
| `HotPoint.ECO.Tricheur` | client qui envoie un faux prix, un achat sans argent ou sous le niveau, un objet non possédé, du butin en poche sûre, une tranche « déjà finie », un radar non emporté, **un achat en partie**, une prise dans la réserve hors de l'écran de retour, le même objet pris deux fois, un faux « délivré » : tout refusé | message de refus au salon ou en partie |
| `HotPoint.ECO.Sauvegarde` | serveur arrêté puis relancé : réserve, argent par flamme, tranches en cours, garage, cote du jour retrouvés | salon rouvert, mêmes chiffres |
| `HotPoint.ECO.Reseau14` | 14 joueurs au salon et en partie (50 ms, 1 % de pertes) : achats, départs, sacs et radar sans écart entre serveur et clients ; trafic du salon < 2 ko/s par client au repos | relevé de trafic |

## (j) Découpage en choses finies (ordre conseillé)

| N° | Chose finie | Heures | Dépend de | Jalon | Question au créateur (note sur 20) |
| --- | --- | --- | --- | --- | --- |
| 1 | Simulateur de l'économie (outil Python lisant les CSV, sans Unreal) : modèle d'un joueur seul (L29), pertes à chaque vie et réserve qui s'use (M11), parties à court, parties par achat | 6 | lot 04 (tableau maître, L27) ; lot 06 (courbe d'XP, L26) | salon | « Le temps pour chaque achat te paraît-il juste ? » |
| 2 | Tables F1 à F8 écrites et relues (prix ÷ 5, plafond), vérifiées par le simulateur (sans Unreal) | 4 | 1 | salon | aucune (données) |
| 3 | Pont inventaire du pack RPG_Engine (Blueprints binaires) ↔ sac et salon : qui tient quoi, écrit, apparition essayée en réseau | 10 | session Joueur (base posée) ; lot 06 n° 3 | joueur | aucune (pas visible) |
| 4 | Départ équipé sur la nouvelle base : arme 2, gilet, sac, voiture, poche sûre au salon, plafond | 8 | 2, 3 | 2 PC | « Tu pars avec ce que tu as choisi : est-ce clair ? » |
| 5 | Sac en jeu sur la nouvelle base, tenu par le serveur : 6 cases, 4 paliers, poser/lancer, 200 $ | 10 | 3 | joueur | « Le poids du sac se sent-il ? » |
| 6 | Pertes à chaque vie perdue et retours de fin de partie (B2, M1) : tout perdu sauf la poche sûre, délivré qui garde tout, saisie à 100 %, matériel au sol 4 min (`mort_porte_va` de `Combat.csv`, lot 02 ; M2, 16/11), écrits au profil | 9 | 4, 5 ; lot 01 n° 7, 8, 9 (extraction, convoi, fin) ; lot 02 n° 9 (mort) et n° 14 (arrestation) | 2 PC | « Après une partie perdue, as-tu envie de relancer ? » |
| 6 bis | Geste « Partir avec le convoi » dès 35:00 : faite par lot 01 n° 8, 0 h ; chute du matériel du mort (M2) : lot 02 n° 9, 0 h ; « Ce que tu risques » (M9) : lot 06, 0 h | 0 | lots 01, 02, 06 | 2 PC | — |
| 7 | Réserve à places, réserve qui se consomme (M11), vente automatique, revente 20 % (règles serveur ; écran : lot 06 n° 10, 0 h) | 5 | 2, 4 | salon | « La réserve est-elle juste ? » |
| 7 bis | **Retour en jeu : choisir dans sa réserve** (M4, M6), côté serveur : liste permise sous le plafond, kit gratuit, 20 s, dernier choix, sortie de la réserve, refus hors de l'écran, 2 clients (écran : lot 07 B3 bis, 0 h ; réapparition : lot 01 B12, 0 h) | 8 | 6, 7 ; lot 01 (vies, `Partie.csv`) ; lot 07 (écran) | 2 PC | « Choisir dans ta réserve en 20 s, est-ce rapide et clair ? » |
| 8 | Garage : voiture perdue pour la partie, remise en état, police gratuite, prix revus (écran : lot 06 n° 12, 0 h) | 6 | 4 ; lot 08 n° 7 (moteur cassé) | salon | « Réparer ta voiture te paraît-il juste ? » |
| 9 | Flammes du butin (0 à 4) à la prise, gardées jusqu'au salon | 4 | 5 ; lot 03 (paliers) | salon | aucune (vue au n° 10) |
| 10 | Receleur et cote du jour (serveur ; écran 4B : lot 06 n° 22, 0 h) | 8 | 7, 9 | salon | « Vendre ton butin est-il plaisant ? » |
| 11 | Blanchiment par tranches, temps du serveur, hors ligne, perquisition | 7 | 10 | salon | « Attendre ton argent propre est-il gênant ? » |
| 12 | Radar à police : achat au salon seulement (écran 4A : lot 06 n° 11, 0 h), emport (écran de retour compris), allumage, envoi au seul groupe chaque seconde, délai, caisse du largage | 10 | 4, 5 ; lot 03 n° 14 ; lot 07 n° 13 et 15 ; lot 08 n° 18 | 7c7 | « Le radar vaut-il son prix ? » |
| 13 | Sauvegarde complète du profil et relance du serveur (jusqu'au profil Nakama du lot 08 n° 26 ; L35) | 6 | 7, 8, 11 | salon | aucune |
| 14 | Tricheur et 14 joueurs (salon, sac, radar, écran de retour, achat en partie refusé) | 9 | 13 ; 7 bis | 7c7 | aucune |
| 15 | Mesure sur 10 vraies parties, prix retouchés dans les CSV | 6 | 14 ; lot 01 n° 16 (partie complète) | montrable | « L'argent du jeu te semble-t-il juste ? » |

Total : **116 heures** (71 avant la relecture : pont du pack, sac et radar en réseau comptés plus large ; 104 après ; +12 pour la section M : simulateur +1, tables +1, pertes +1, retour en jeu 8, tricheur +1). Jalons : joueur = joueur complet ; 2 PC = première partie à 2 PC ; 7c7 = partie 7 contre 7 avec IA ; salon = salon habillé ; montrable = version montrable.

## (k) Risques

- **Deux inventaires** : le pack RPG_Engine a le sien ; notre sac (6 cases, charge, poche sûre) et notre salon sont prouvés sur l'ancienne base. Sans le pont du n° 3, on aura deux vérités. Proposition : l'inventaire du pack garde les armes en main ; notre sac reste la seule autorité pour l'argent, le butin, les 6 cases, la charge et la poche sûre ; l'écran d'inventaire du pack est caché.
- **Sauvegarde Narrative** : le salon s'appuie sur la sauvegarde de Narrative Pro, que `ARCHITECTURE.md` §5 range en réserve. À confirmer par le chef qu'on la garde comme pièce, jusqu'au profil Nakama (lot 08 n° 26).
- **Profil avant Nakama (L35)** : en partie locale ou hébergée par un joueur, celui-ci peut modifier sa sauvegarde, donc son argent, son XP et sa réserve. Tant que le profil n'est pas sur Nakama, argent, XP et réserve ne sont ouverts à **aucun joueur extérieur** ; aucun essai public avant.
- **Temps réel hors ligne** (blanchiment, cote, perquisition) : il faut un profil tenu par un serveur qui tourne toujours ; sur la machine serveur d'aujourd'hui, l'horloge s'arrête quand elle s'éteint.
- **Peur de perdre** : avec la perte totale à chaque vie (M1), elle est plus forte qu'avant ; si trop de joueurs partent avec le seul kit, l'équipement acheté ne sert plus et l'argent s'entasse (seuil de 30 % en B11). Contrepoids : prix ÷ 5, kit gratuit, délivrance qui sauve tout.
- **Pertes supposées** (1,2 vie perdue et 0,3 fin sans convoi par partie, revenu à 60 % au kit de base) : non mesurées ; si les joueurs perdent plus de vies, la règle « kit complet ≤ 60 % du revenu » fera encore baisser les prix (simulateur n° 1, puis mesure n° 15).
- **M2 tranché** (créateur, 16/11, Q1) : « au sol 4 min » ; `mort_porte_va` de `Combat.csv` (lot 02) reste à SOL ; aucune heure ne change.
- **Chiffres de revenu non mesurés** : tout B11 repose sur ≈ 210 à 1 150 $ extraits par joueur et par partie selon la bande (simulateur du 16/11 : tableau maître du lot 04, ÷ 2,5, part extraite calée à 55 %, 3 à 4 coups par partie) ; aucune partie complète n'existe encore (pas d'extraction en jeu, `ServeurExtraire` n'est appelé que par les essais). Non vérifié.
- **XP par partie** : ≈ 1 750 XP par partie (simulateur du 16/11) n'est pas mesuré ; le butin n'en donne qu'un quart (≈ 460), le reste vient du temps (≈ 420), des extractions (≈ 310), des contrats, de la police semée et de la victoire. Si l'XP réelle est plus basse, chaque bande dure plus longtemps et l'argent mis de côté monte d'autant : relancer le simulateur. Le calage est à refaire quand la façon de s'extraire « à tout moment » sera décidée (`96`).
- **Prix de l'équipement divisés par cinq** : conséquence de L29 (gains d'un joueur seul) et de M11 (perte à chaque vie), proposée par ce lot au QG ; le plafond suit (÷ 2,5) pour garder son sens ; le radar, lui, devient relativement bien plus cher (le « très cher » du créateur). La maquette du salon (20/20) montre les anciens prix : seuls les chiffres changent.
- **Collusion** entre un ami policier et un ami voleur pour les primes : garde-fous de L2 (lot 06 pour la règle, lot 03 pour le versement).
- **Prix des voitures** : le seul grand achat durable du voleur (l'équipement, lui, se perd) ; si la puissance suit le prix, l'argent achète la fuite (lot 08 doit borner l'écart).
- **Convoi dès 35:00** (L1) : chaque départ retire un voleur du compteur « Voleurs x/7 » (L17) ; à mesurer pour que la police ne s'ennuie pas en fin de partie. **À revoir** avec l'extraction à tout moment (Q8, `96`) : ce risque grandit si l'on peut partir plus tôt.
- Ancienne objection au socle (niveau 12 en ~10 parties) : **tranché : L26**, retirée.

## (l) Contradictions avec GAME_DESIGN.md

1. **§16, « Butin chaud et blanchiment »** — actuel : « seul l'argent propre achète kit et compétences ; l'argent sale ne paie que la **nourriture** ». Remplacer par :
   « L'argent sale paie le **marché noir** du salon (armes à feu, munitions, crochets de précision et électroniques, disqueuse, radar à police) ; l'argent propre paie la boutique (gilets, plaques, soins, pied-de-biche), le garage, les remises en état et les compétences. En partie, la nourriture des commerces se paie avec les billets portés. »
2. **§16, même ligne** — actuel : « si la police **perquisitionne** pendant l'attente, la tranche est saisie ». Remplacer par :
   « Une fois par jour, une filière est annoncée surveillée 10 minutes à l'avance, puis fermée 20 minutes : ses tranches sont gelées, jamais saisies. »
3. **§16, « Commissariat, receleur et cote du jour »** — actuel : « Receleur = les 3 filières (bijoutier, casse auto, galerie-bar) : prix = valeur de base × cote du jour (±30 % par catégorie…) × (1 − commission 25 à 40 % selon la chaleur) ». Remplacer la partie receleur par :
   « Receleur = les 3 filières (bijoutier, casse auto, galerie-bar), au salon, 2 ouvertes par jour : prix = valeur de l'objet × (1 + cote du jour de sa famille, de −30 % à +30 %, tirée à 6 h, −10 % par vente du même objet par le même joueur, revenue en 30 min) × (1 − commission). Commission = 20 % + 5 % par flamme (0 à 4), 2 points de moins dans la filière spécialisée. Le receleur paie 70 % en argent propre et 30 % en argent sale. Tout article acheté se revend 20 % de son prix. »
4. **§6, « Armure », point Bandit** — actuel : « gilet civil acheté à la Planque avec de l'argent propre ». Remplacer par : « gilet civil acheté à la boutique du salon avec de l'argent propre ».
5. **§6, « Armure », point Arrestation** — actuel : « le gilet acheté et ses plaques renforcées font partie du kit et sont rendus ». Remplacer par :
   « Mort, ou arrêté sans être délivré à temps, le voleur perd son gilet et ses plaques comme tout ce qu'il porte, sauf la poche sûre (règle du créateur, 15/11) ; délivré à temps, il les garde. Au retour en jeu, il en reprend d'autres dans sa réserve. Le gilet revient à la réserve s'il part avec le convoi. »
6. **§7, « 6. Équipes et apparition »** (texte de référence pour ce passage : les lots 01 et 06 renvoient ici) — actuel : « Les voleurs **n'ont pas de voiture au départ** : ils **volent** celles de la carte ». Remplacer par :
   « Chaque joueur apparaît à pied près de la voiture choisie au garage du salon (la voiture de départ est gratuite). Détruite ou saisie, elle est perdue pour le reste de la partie : le voleur vole ensuite celles de la carte. »
7. **§7, point 6, « À trancher par la session du salon »** — actuel : « ce que devient une voiture achetée quand elle est détruite ou saisie (hypothèse : elle n'est pas perdue, on paie une remise en état…) ». Remplacer par :
   « Une voiture achetée détruite ou saisie revient au garage « à réparer » : 10 % de son prix en argent propre pour la reprendre (aucune dette : elle attend). La voiture de départ et toutes les voitures de police sont réparées gratuitement. Prix des voitures selon le rang : de 0 à 2 150 $ propres pour le voleur, de 0 à 7 600 $ pour la police, qui ne perd rien (`Data/Boutique.csv`). »
8. **§7, point 6** — actuel : « on apparaît en partie avec ce qu'on a choisi ; rien ne s'achète pendant la partie ». Remplacer par : « … rien ne s'achète pendant la partie : ni boutique, ni marché noir, ni radar (règle du créateur, 15/11) ; seule la nourriture des commerces (section 6) se paie avec les billets portés (proposition, à confirmer). »
9. **§7, point 3** — ajouter après « Une poche sûre … » : « Elle accepte un objet d'équipement (outil, soin, plaque de rechange, radar), jamais une arme, un gilet, des billets ni du butin ; elle compte au plafond de valeur. **Partir avec le convoi** : dès 35:00, à un point d'extraction ouvert, à la fin des 30 s d'extraction, le voleur maintient E 2 s et quitte la partie avec son butin et son équipement (règle détaillée : lot 01). **Mort, ou arrêté sans être délivré à temps, le voleur perd tout ce qu'il porte** (armes, gilet, objets, soins, outils, sac, argent ramassé), **sauf la poche sûre** ; délivré à temps, il garde tout ; l'argent et la réserve du salon ne bougent jamais (règle du créateur, 15/11). Il perd aussi ce qu'il porte s'il est encore en ville à 45:00, arrêté au bouclage ou s'il quitte la partie. **Retour en jeu** : un écran de 20 s lui fait choisir dans sa réserve, sous le plafond de valeur, le kit de base toujours gratuit ; c'est le seul endroit où ce raccourci marche ; ce qu'il prend sort de sa réserve. » (« dès 35:00 » : à revoir, extraction à tout moment, `96`.)
10. **§4, point 2, « Ce qu'on porte »** — actuel : « Le sac à dos a **six emplacements au départ**, améliorables (niveau, compétences) ». Remplacer par : « Le sac à dos a **six emplacements**, +1 par rang de la compétence « Dos solide » (8 au plus) ; le niveau ne les change pas. »
11. **§1, tableau « Le risque du butin », ligne Arrêté** (et la décision du 11/11 de §8 et §9) — actuel : « garde 10 % et les armes qu'il avait équipées ». Remplacer par : « perd tout ce qu'il porte (butin saisi à 100 %, armes, gilet, objets, argent ramassé), sauf la poche sûre ; délivré à temps, il garde tout (règle du créateur, 15/11). » Même règle pour la ligne **Tué**.
12. **§1, « Après la partie »** — actuel : « **Jamais** : le butin porté ou caché, ni les voitures ». Remplacer par : « **Jamais** : le butin porté ou caché, ni les voitures volées pendant la partie (les voitures achetées restent au garage). »
13. **§2, dernier point** — actuel : « Sont permis hors de la partie : l'écran de création du personnage (une fois, section 3) et un écran de file d'attente […]. La boutique de skins est un lieu de la ville. » Remplacer par : « Hors de la partie, le **salon** (section 7, point 6) : création du personnage, équipement, réserve, boutique et marché noir, receleur et blanchiment, garage, compétences, file d'attente. La ville ne vend rien, sauf la nourriture des commerces. »
14. **§16, compteur de billets** — actuel : « 800 $ propres ». Remplacer par : « 400 $ propres » (objet du salon, jamais perdu ; l'équipement emporté, lui, est divisé par cinq ; seule source : `Data/Boutique.csv`).
15. **§9, réapparition** — actuel : « il réapparaît avec le kit de base ». Remplacer par : « il réapparaît avec ce qu'il choisit dans sa réserve sur l'écran de retour (20 s au plus, sous le plafond de valeur), ou avec le kit de base, toujours gratuit (règle du créateur, 15/11). Le policier, lui, retrouve son armoire. »
## (m) 05.3 et 05.5 — méthode écrite avant le code (04/12, session Développement)

**Qui tient quoi (le pont, 05.3)** — décidé d'après le code lu (`Sac/HotPointSac.cpp`, `Prison/HotPointSoins.cpp` l. 480-526, `Player/HotPointJoueurPack.cpp` l. 3735-3880) :

| Chose | Tenue par | Pourquoi |
| --- | --- | --- |
| 2 armes, chargeur, cartouches | l'inventaire du pack (armes) + `UHotPointMunitionsJoueur` (réserve de munitions du serveur, atelier B) | déjà prouvé en réseau ; le pack sait les tenir en main, les ranger, les animer |
| gilet et plaques posées | `UHotPointArmure` | déjà posé par le serveur |
| soins, outils, plaques de rechange, nourriture, butin, billets, poche sûre | **notre sac `UHotPointSac`**, posé par le serveur sur le joueur du pack comme l'arrestation | un seul endroit pour la charge, les 6 cases, la perte à la mort, la saisie et le vol du sac (B3, D-S6) |

- L'inventaire du pack ne garde que les armes : tout ce qui se ramasse, s'achète ou se vole passe par notre sac (le serveur l'écrit, le joueur le reçoit, propriétaire seul pour le contenu). Les soins quittent la « réserve » provisoire de 02.16 : dès qu'un sac est là, `UHotPointSoins` lit et retire dans le sac (déjà prévu par le code). La remise à chaque apparition (`SoinsDepart.csv`) complète le sac **jusqu'à** ces nombres (jamais en double) ; le kit d'outils reste celui de `Sac.csv`.
- `UHotPointSac` ne dépend plus de l'ancien personnage : il lit son porteur par ce que le joueur du pack a déjà (voiture : `UHotPointPackJoueur::VoitureDe` ; neutralisé : `UHotPointATerrePack::EstNeutralise` ; mort : `UHotPointSante` ; arrestation : le composant). L'ancien personnage garde son chemin.

**Le sac tenu par le serveur (05.5)** — règles B3 inchangées (`Sac.csv`) : 6 cases, piles, 4 paliers de charge, G court poser / G maintenu 0,35 s lancer, un sac posé à la fois, plus de 200 $ portés = sac visible = recherché.
- **Le poids chez le joueur du pack** : la base réécrit sa vitesse entre deux pas (mesuré au 02.11, fiche 02) ; donc, comme pour ramper, **le pas est borné à la fin de chaque pas**, chez le serveur et le joueur (`ACharacter::OnCharacterMovementUpdated`) : borne = vitesse de l'allure du pas (marche ou course, seuil `HotPoint.JoueurPack.SeuilCourse`) × facteur du palier (moyen : course × 0,88 ; lourd : marche × 0,92, course × 0,75 ; très lourd : marche × 0,8, ni course — `UHotPointPackJoueur::PeutCourir` faux — ni saut). Même borne des deux côtés : aucune correction.
- **Le serveur décide** : contenu, charge, palier, valeur, seuil de 200 $, pose et lancer (refus : en voiture, neutralisé, policier, sans butin, trop tôt, un sac déjà posé). Le client n'envoie que « G court / G long ».
- **Essais** : `HotPoint.L02.Sac` (monde construit : sac posé par le serveur, kit, soins pris dans le sac, 4 paliers et leurs bornes, 201 $ recherché et pas 200 $, poser refusé sans butin, un seul sac posé) ; réseau serveur dédié + 2 clients à 100 ms / 1 % (déroulé `sac`) : contenu chez le propriétaire seul, taille du butin chez l'autre, vitesse bornée mesurée, tricheur (pose répétée, pose sans butin) refusé ; captures regardées. Non-régression : chargeur, rafales, dispersion, `L02.*`, T02 réseau.
- **Risque noté** : la touche G est lue telle quelle ; si le pack s'en sert, le conflit se verra à l'essai.

**Résultat (04/12, soir)** — `HotPoint.L02.Sac` vert ; réseau `sac` (serveur dédié + 2 clients, 100 ms / 1 %) **vert, 18/18** : kit voleur (1 crochets, 2 pansements), soins police (4 pansements) ; paliers léger → lourd → très lourd ; vitesse mesurée chez le serveur 500 / **460** / **400** cm/s (bornes exactes), 544 pas bornés ; très lourd : ni course ni saut ; butin posé, kit gardé ; policier et poses répétées refusés ; l'autre client voit la taille du butin, jamais l'argent. Captures regardées (`Saved/Claude/TJ1/dedie_sac/ecran_3.png` : gros sac de butin sur le dos ; `ecran_6.png` : butin posé, sac à dos seul).
- **Correction du 1er rouge (policier à 3 pansements)** : il change de camp après la remise des soins, et le serveur lui redonne le kit de son camp (vidé puis rempli) sans les soins. Essai écarté : aligner les kits de `Sac.csv` sur `SoinsDepart.csv` (casse `T06s.Livrees` — la table livrée `DT_Sac` doit rester identique au CSV, et elle est bloquée par le budget LFS — et les poids de `T06s.Cycle`/`Reseau`). Retenu : au changement de camp, chez le joueur du pack, le sac rappelle la remise des soins du nouveau camp (`UHotPointSoins::ServeurRemplirReserve`, complétée sans double) ; `Sac.csv` inchangé.
- 2e rouge du 1er passage : « très lourd 0 cm/s » = la sonde poussait le voleur contre un mur dès t+34 (pas un défaut du sac) ; la sonde fait maintenant des allers-retours de 3 s.

## (n) 05.7 bis — choix dans la réserve au retour en jeu : méthode écrite avant le code (08/12, session Développement)

Repère : l'écran d'équipement de *Warzone* (Résurgence, compté) et la cache de *Hunt* : on choisit dans ce qu'on possède, le serveur vérifie et retire ; aucun achat (M5).

- **Où** : `UHotPointSalon` (la réserve y vit déjà, `ServeurChoisir` y fait déjà les vérifications du salon). Le contrôle est **sorti** dans `Verifier(Choix, Pourquoi)` et sert aux deux : salon et retour. Une seule règle, pas deux copies.
- **Demande** : `DemanderChoixRetour(Choix)` → RPC fiable → `ServeurChoisirRetour`. **Refusé** si l'écran de retour n'est pas ouvert pour ce joueur (`UHotPointReapparitionPartie::GetRetour` : en attente ET écran), si le joueur est policier (M7), si une voiture est demandée (sans voiture au retour, B12), puis les refus du salon (possédé, camp, abîmé, plaques, plafond). Le refus ne change rien ; la raison va au message du salon (écran 07.20 bis).
- **Retenue** : `ChoixRetour` (envoyé au seul propriétaire) ; il n'est **pas** retiré de la réserve tant qu'il n'est pas donné.
- **Don** : à `OnReapparition` du voleur, marqué « à donner » ; le tic du serveur (0,25 s) le donne **après** la remise sur pied du pack (qui vide et redonne le kit) : choix en cours, sinon **dernier choix donné** de la partie, sinon rien (= kit de base seul, M6). Revérifié au moment du don (la réserve a pu changer) ; refusé → kit seul, message. Donné : gilet et plaques (`UHotPointArmure::ServeurEquiperGilet`), munitions (registre `ServeurDonner(calibre, quantité × lots)`), plaques de rechange, soins et outils (`UHotPointSac::RecevoirObjet`, ce qui ne tient pas reste dans la réserve), arme (registre `ServeurDonnerArme` : **le pack ne montre pas encore l'arme choisie en main**, dit dans la preuve). Puis **retiré de la réserve**, sauvé.
- **Abus** : demander hors écran pour s'équiper en plein jeu → refusé (raccourci seulement sur l'écran) ; demander deux fois → seul le dernier compte, rien n'est donné deux fois ; demander un objet qu'on n'a plus → revérifié au don ; mourir exprès pour changer d'arme → coûte une vie et tout ce qu'il porte.
- **Perdant** : le kit de base gratuit fait que personne ne repart sans rien ; le dernier choix est repris d'office s'il ne touche à rien.
- **Essais** : automatique `HotPoint.Salon.Retour` (refus hors écran, refus policier, refus voiture, plafond, choix retenu, retiré de la réserve au don, dernier choix repris) ; réseau 100 ms / 1 % : un client demande hors écran (refusé), meurt, demande pendant l'écran (accepté), réapparaît avec.
- **État (09/12, 0 h)** : code écrit, non compilé, rangé dans `Tools/joueur/reprise/` (voir le journal) ; reprise : `git apply Tools/joueur/reprise/retour_0912.patch`, recoller le déroulé 52, compiler, `essai_serveur_dedie.ps1 -Deroule retour -Dossier retour -Retard 100 -Pertes 1`.
- **VERT (09/12, 22 h 50)** (serveur dédié + 2 clients, 100 ms / 1 %, port 17777, 2 joueurs sur 2 (`Saved/Claude/TJ1/retour`, 09/12 22 h 50)) : demandes hors de l'écran **refusées** (« la réserve ne s'ouvre que sur l'écran de retour en jeu », les deux clients) ; pendant l'écran, choix **retenu** (gilet civil + munitions légères + pansement, 100 $ / plafond 800 $) ; à la réapparition **donné** (« choix de l'écran : GILET_CIVIL_1, LEGERx1, PANSEMENTx1 ; retiré de la réserve »), gilet du joueur 0 → 30. Deux défauts trouvés et corrigés : (1) les appels « Server » lancés par un script Python partaient en local (moteur, `GAllowActorScriptExecutionInEditor`) : la demande part au tic suivant, par le canal privé `AHotPointPartieJoueur::ServerChoisirRetour` ; (2) le gilet n'était pas donné au joueur du pack (`Assurer` ne sert qu'à nos personnages) : on prend son armure existante. Essais `HotPoint.TL1` et `HotPoint.TR1` : 76 verts, 1 rouge hors de ce travail (`TR1.Progression.Releve`, fichiers de progression en cours de modification par Équilibrage).
