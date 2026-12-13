# La piste : comment la police apprend un délit, ce que font les jeux appréciés (06/11)

> **Résumé pour le créateur**
> - **Ce que font les jeux appréciés** : la police ne doit rien savoir « par magie ». Le grand reproche fait à GTA V, c'est une police qui sait tout tout de suite ; ce qui plaît (Watch Dogs, Mafia III, Red Dead, GTA VI), c'est un témoin qu'on voit appeler, une alerte qui a une cause, et le joueur qui voit ce que la police sait de lui. Nos règles du 20/10 vont déjà dans ce sens.
> - **Les meilleurs chiffres** viennent des serveurs de jeu de rôle GTA (FiveM), dont les réglages sont publics : alerte immédiate pour une alarme, cercle de 60 à 130 m, point exact pour un magasin, repère gardé 2 min, 4 alertes à l'écran, alertes fusionnées pour ne pas noyer les policiers. Nos chiffres (`GAME_DESIGN.md` §5) sont dans ces fourchettes : je les garde.
> - **Chiffres nouveaux** (sourcés en §6) : voler une voiture de police = 20 points (le double d'un vol de voiture, comme les 2 étoiles de GTA V) ; percuter fort une voiture de police = 10, renverser un policier = 20 ; cambriolage discret = 5 ; caméra d'un lieu répétée toutes les 15 s ; 4 appels radio à l'écran, gardés 2 min ; un témoin et un coup de feu donnent un cercle décalé (le bandit reste toujours dedans).
> - **La méthode Unreal** est vérifiée dans les fichiers du moteur 5.8 : tout se calcule sur le serveur ; le bandit reçoit seulement son cercle ; les policiers seulement les leurs, par un acteur que les bandits ne reçoivent jamais.
> - **4 questions** pour toi (§8) : qui est signalé par l'alarme d'un lieu (tous les bandits recherchés présents, recommandé) ; voit-on le témoin appeler (oui, et on l'arrête seulement en lui arrachant son téléphone ou en le tuant, recommandé) ; peut-on enlever la balise d'un butin (oui, 10 s à l'arrêt et caché, recommandé) ; en version 1, la balise remplace-t-elle le ralentissement de l'oubli dû au butin (non, on garde les deux, recommandé).
> - Ces réponses, les 5 décisions générales du plan qui touchent la piste, et 3 ajouts dans le code commun (Ibrahim) bloquent le code ; tout le reste est prêt.

## 1. Ce que nos règles fixent déjà, et ce qui reste à décider

**Déjà fixé** (`GAME_DESIGN.md` §5, décidé par le créateur le 20/10 ; ajouts du 06/11)

- **Tout vient d'un signalement** (l.106) : une source réelle, un délai, une précision, une répétition, une description. La position n'est jamais donnée en continu (l.130).
- **9 sources** (l.108-118) : alarme d'un lieu, alarme d'une voiture volée, vu par un policier IA, vu par un policier humain, coup de feu, témoin civil, caméra de carrefour, traceur de voiture, traceur du sac. Le témoin est au prototype depuis le 06/11 (l.115).
- **Le palier traite** (l.120-129) : délai 20 / 10 / 5 / 2 s, précision × 2 / × 1,5 / × 1 / × 0,5 ; au palier 4, traque toutes les 5 s sauf en planque.
- **Le point chaud** (l.130) grandit de 3 m/s à pied, 12 m/s en voiture, plafond 400 m ; disparaît après 90 s sans signalement.
- **La description** (l.131) : la voiture (prototype), la tenue (version 1) ; hors description, jauge des IA × 2 plus lente, étiquette à 20 m au lieu de 50.
- **La posture** (l.93-100) : délit ou violence ; « armé » après une violence signalée, retombe à la perte d'un palier sans nouvelle violence.
- **Le central** (l.135-139) : envoie les IA au point le plus chaud et le plus frais ; fabrique les appels radio en texte (« [Alarme] Supérette du city stade, il y a 20 s ») ; prime en version 1.
- **Carte vivante** (§6, « La carte vivante », `TASKS/TM3-fonctions-elements.md`, validée le 06/11) : chaque réaction (alarme, caméra, garde, témoin) est un signalement ; gardes = policiers IA postés ; balise des caisses du yacht (`TRACEUR_SAC`, J2) ; sources proposées `CAMERA_LIEU` (2 s, 10 m) et `VU_VIGILE` (0 s, 5 m, 2 s) ; six actes nouveaux (`VOL_CIVIL_DISCRET` 2, `VOL_CIVIL_ARRACHE` 5, `DEGRADATION` 2, `SABOTAGE` 10, `ALARME_GRAND_COUP` 20, `CAISSE_LINGOTS` 15).
- **Civils** (§6, « Les civils ») : un civil qui voit un délit fuit puis appelle ; sans téléphone, il n'appelle pas ; tout vol sur un civil rend recherché.

**Contradictions trouvées, et ce qui en est fait**

| Où | Contradiction | Suite |
| --- | --- | --- |
| Fiche T04b du 20/10, l.42 | `TEMOIN`, `TRACEUR_SAC` en version 1 | Règles du 06/11 plus récentes : prototype (témoin) et J2 (balise du yacht). Fiche mise d'accord le 06/11 |
| TMF l.43 | `TEMOIN` « en version 1 » ; `CAMERA_LIEU` « la tenue est notée » | Témoin au prototype (§5, « La piste », tableau des sources). La tenue n'est notée qu'en version 1 (§5, « La piste ») : au prototype, la caméra note la voiture ou « à pied ». Message à la session carte-tm3 (propriétaire de TMF) par la liste L0 de la session documents |
| TMF l.64 | « Vigiles … ne prennent pas les places de police » | Contredit la décision 2 de la même fiche (gardes = policiers IA postés). Déjà dans la liste L0 |
| `GAME_DESIGN.md` §5, « La piste », tableau des sources | Coup de feu « Prototype (J2) », alors que le pistolet existe déjà (T05b) | Aucune décision du créateur ne l'avance : `COUP_DE_FEU` reste en J2. En J1, un tir donne sa chaleur et la posture « armé », sans cercle |
| `GAME_DESIGN.md` §8, « Déroulé » et §5, « Le central » | « Une prime est ajoutée sur sa tête » à l'arrestation (§8) ; la prime monte pendant la cavale et revient aux policiers qui arrêtent (§5) | La fiche suit §5 (élément S17). Point envoyé à la session documents pour la liste L0 |
| `GAME_DESIGN.md` §5, « La piste » et réponse de pnj-civils | Le délai du témoin dans `Civils.csv` ou dans `Signalements.csv` ? | `Signalements.csv` (GD §5, « La piste ») : lignes `TEMOIN` 15 s et `TEMOIN_SAUVETEUR` 5 s ; le civil lit son délai dans cette table (colonne `delai_tenu_par_source`), la piste ne l'ajoute pas deux fois |
| TMF l.332 | Une colonne `traceur_s` par élément de la carte vivante | La période vient de `Signalements.csv` (`TRACEUR_SAC` 30 s) et le « balisé » du type d'objet (`Data/Sac.csv`, accord d'argent-sac du 06/11). Point envoyé à la session documents pour la liste L0 |
| Fiche T04b du 20/10, colonne `signalement` d'un acte | L'alarme venait de l'acte `CAMBRIOLAGE` ; la carte vivante a des lieux sans alarme (station-service : caméra seule, TMF l.101) | La source vient du **type** du crime : un crime `Alarme` n'est envoyé que si le lieu a une alarme (colonne `alarme` des lieux, colonne `signalement` de TMF l.331) ; la colonne de l'acte ne sert plus qu'aux tirs |
| Fiche T04b du 20/10 | Rien sur le centre d'un point chaud : centre exact partout | Un témoin qui donne la position exacte rendrait la précision inutile. Règle : le centre du témoin est décalé (§6, « décalage ») |
| Fiche T04b du 20/10 | La posture se pose-t-elle au rapport ou après le délai du palier ? | Au rapport (§6) : sinon un policier visé attendrait 20 s avant de répondre |
| `Core/HotPointTypes.h` | `EHotPointTypeCrime` n'a ni vol sur un civil, ni dégradation, ni sabotage | Pas besoin de toucher l'énumération : l'acte (`FName`) porte la chaleur, et la source vient du **type** du crime (`Alarme`, `VolVoiture`, `Tir`) ; les sources sans crime passent par `OnRapport` (§7) |
| `Lieux_VilleNeuve.csv` | Pas de nom lisible pour l'appel radio (6 supérettes) | Colonne `nom_affiche` demandée aux sessions fouille et carte-tm3 ; en attendant, type + quartier (`Quartiers.csv`, `LieuxPlan.csv`) |

## 2. Les jeux en monde ouvert : comment la police apprend un délit

Sources numérotées [S1] à [S51] (section 9). « NV » = lu seulement dans un extrait de moteur de recherche, ou page bloquée : à ne pas prendre seul comme preuve. « — » = non trouvé. Reddit, Fandom et IGN n'ont pas pu être ouverts directement : leurs fils sont cités à travers les articles qui les reprennent.

| Jeu | Qui signale | Délai | Zone de recherche | Description | Ce que voit le joueur | Contre-jeu | Sources |
| --- | --- | --- | --- | --- | --- | --- | --- |
| **GTA V** (solo, et mode libre de GTA Online) | Policier qui voit ; civil au téléphone (l'appel prévu dans le jeu n'est pas vraiment utilisé : être vu suffit) ; même les animaux | Immédiat | Pas de cercle : la police part du dernier point vu ; étoiles perdues après **30 / 45 / 60 / 75 / 90 s** hors de vue (1 à 5 étoiles) ; être revu remet le minuteur à zéro | La radio de la police donne couleur, marque et modèle de la voiture | Cônes de vision des policiers sur la mini-carte ; étoiles qui clignotent, plus lentement vers la fin | Ruelles, tunnels, nuit ; changer de voiture ; atelier de peinture hors poursuite ; Online : Lester efface les étoiles (200 $ l'étoile) | [S1][S2][S3][S5][S10] |
| **GTA IV** | Policier ; civil au portable | Immédiat | **Cercle** centré sur le joueur tant qu'il est vu, **figé au dernier point vu** sinon, **recentré** s'il est revu ; taille : 1 étoile ≈ 2 pâtés de maisons, 4 ≈ un quartier, 6 ≈ deux arrondissements | Radio : marque et modèle, sinon couleur et carrosserie | Zone bleu-rouge qui clignote ; étoiles blanches (vu), grises (perdu), grises clignotantes (abandon proche) | Sortir du cercle et y rester quelques secondes ; peinture hors de vue | [S11] |
| **GTA VI** (annoncé, pas sorti : vidéo du 27/08/2026 et entretiens rapportés par la presse) | **Il faut un témoin ou une alarme** pour que la police sache ; caméras de surveillance | — | Zone sur la carte, où la police reste un moment puis reprend sa routine | Voiture, tenue, apparence, seul ou à deux | **Icônes sous les étoiles : ce que la police sait** (personne, deux personnes, tenue, caméra, voiture) ; étoile « creuse » = délit connu sans signalement | Changer de tenue (pas la coiffure), se séparer, changer de voiture ; casser une caméra (NV) | [S15][S16][S17][S18][S19] |
| **Red Dead Redemption 2** | Témoin « œil blanc » (ne sait pas qui c'est) ; témoin « œil rouge » (vous a reconnu) ; représentant de la loi | Le témoin doit atteindre la loi (non chiffré) | « Crime signalé », puis « Enquête » sur les lieux ; zone rouge pour la loi qui vous voit | Tenue : même tenue au délit suivant = reconnu tout de suite ; bandana | Œil au-dessus du témoin ; jauge « WANTED » rouge puis grise | Intimider, rattraper le témoin ; changer de tenue, coiffure, barbe ; payer la prime | [S20][S21] |
| **Watch Dogs** | Civil qui appelle le 911 | **≈ 10 s** (NV), triangle qui se remplit au-dessus de sa tête | Balayage de la police : cercles qui s'ajoutent, ≈ 30 s (NV) | Réputation basse : on vous reconnaît | Triangle de l'appel ; cercles du balayage | **Arracher le téléphone**, menacer, brouiller | [S26][S27][S28][S29][S30] |
| **Watch Dogs 2** (NV) | Civil, seulement après des délits répétés | — | — | — | — | Annuler l'appel : distraction piratée, faire tomber le téléphone | [S31] |
| **Cyberpunk 2077 2.0** | Patrouilles et agents sur place | Immédiat | « Dernier lieu connu et environs » à 2 étoiles ; à 1 étoile, rien si aucun policier n'est proche | — | Étoiles transparentes hors de vue, puis clignotantes avant l'abandon | Couper la ligne de vue | [S34][S35] |
| **Mafia III** | **Le témoin court à la cabine** (ou au policier proche) | Non chiffré | Zone bleue d'enquête « plusieurs minutes » | — | Icône de téléphone (NV) ; bleu = enquête, rouge = poursuite | L'arrêter avant la cabine ; casser la cabine ; payer pour **couper les lignes 2, 5 ou 7 min** | [S41][S42][S43] |
| **Mafia Definitive Edition** | Témoins | — | Icône d'œil : où vont les voitures de police | — | 1 étoile = une amende | Payer l'amende ; éviter les icônes | [S44] |
| **Hitman** | Témoin qui court prévenir le garde le plus proche ; caméra (alerte le garde, ou alarme si l'acte est grave) | Le temps de courir | — | Statut « compromis » : la tenue ne trompe plus | Image de la caméra qui vous voit ; témoin surligné | Changer de tenue ; casser la caméra sans témoin ; **détruire l'enregistreur** | [S45][S46][S47] |

**Ce que disent les joueurs**

- **La police qui sait tout énerve.** GTA V : être vu suffit, même un animal fait venir la police, « rigged against the player » [S5] ; « They will always find you » [S9] ; signalement instantané et passage direct à la fusillade, « stuck in 2004 » [S7]. Un mod de GTA V oblige le témoin à appeler et permet de l'en empêcher [S6].
- **Les apparitions près du joueur aussi** : Cyberpunk a dû corriger les policiers qui apparaissaient dans le dos (mise à jour 1.2) [S36] ; Watch Dogs : un seul tir et un appel d'un civil à un pâté de maisons, balayage centré sur le joueur même loin, « silly and downright unrealistic » [S27].
- **Le cercle de GTA IV contre les cônes de GTA V** : avis partagés ; le cercle est plus lisible mais rend la discrétion inutile [S13] ; dans V, se cacher quelques secondes suffit, et le cercle de IV paraît pénible à certains [S14].
- **Les témoins trop sévères frustrent** : RDR2, une prime en pleine nature parce qu'un témoin passait par là [S22] ; le système surréagit, les masques aident peu [S23] ; le bandana, flou, est « convoluted » [S24].
- **Montrer ce que la police sait plaît** : un journaliste se dit « obsessed » par les icônes de GTA VI [S19].
- **Un contre-jeu trop fort se critique aussi** : Hitman, une caméra qui « spots you directly » [S48] ; détruire un enregistreur gardé est « REALLY hard » [S47].

**Ce qu'on en retient**

1. **L'appel du témoin se voit et laisse une fenêtre pour l'arrêter** : triangle de Watch Dogs (≈ 10 s, NV) [S26][S30], cabine de Mafia III [S41], témoin à rattraper de RDR2 [S20]. Le reproche le plus fréquent à GTA V est le signalement instantané [S5][S7]. Notre témoin à 15 s (`GAME_DESIGN.md` §5, « La piste », tableau des sources) est dans la même famille ; ce que voit le bandit pendant l'appel est la question Q2.
2. **Pas de police qui sait tout** : chaque information a une cause (GTA VI [S15], le contraire de GTA V [S5]). C'est déjà notre règle (l.106).
3. **La description fait le jeu, à condition d'être nette** : voiture (GTA V [S2], GTA VI [S17]), tenue (RDR2 [S20], GTA VI [S18]). Le flou du bandana de RDR2 frustre [S24]. Chez nous : une icône par chose signalée (C7, C9 de la fiche).
4. **La zone vieillit de façon lisible** : figée au dernier point vu, recentrée si on est revu (GTA IV [S11]) ; 30 à 90 s hors de vue selon le niveau (GTA V [S2]). Nos 90 s de piste perdue sont le haut de GTA V (5 étoiles) : cohérent avec une police qui garde la piste plus longtemps qu'un jeu solo, puisque la barre d'oubli (60 s par palier) fait le reste.
5. **Chaque source a son contre-jeu** : caméra (la casser, couper le courant [S45][S46]), réseau (couper les lignes [S41]), téléphone (l'arracher [S26]), tenue (en changer [S18]).
6. **La réponse suit la gravité** : Mafia DE commence par une amende [S44] ; les joueurs rejettent la fusillade immédiate [S7]. Chez nous : la posture (« à interpeller » ou « armé »).

## 3. Les jeux multijoueurs et de braquage

Sources numérotées [M1] à [M43] (section 9). Les scripts des serveurs de jeu de rôle GTA (FiveM) sont la meilleure source chiffrée : leurs fichiers de réglage sont publics, et ils font exactement ce que fait notre central (des alertes de police à partir de délits, pour des policiers joueurs).

**Les alertes de police des serveurs FiveM**

| Script | Ce qui déclenche | Délai | Précision | Durée, répétition | Texte | Contre-jeu | Sources |
| --- | --- | --- | --- | --- | --- | --- | --- |
| **ps-dispatch** | Tirs, vol de voiture, bagarre, cambriolage, explosion, braquage de magasin ou de banque ; appel tapé par un joueur | **Immédiat** ; même type d'alerte : **5 s** au moins entre deux | Cercles : tirs **110 m**, vol de voiture **80 m**, cambriolage de maison **60 m**, activité suspecte 130 m ; **magasins et banques : point exact** ; les cercles (seulement eux) sont **décalés au hasard de 1 à 120 m** | Repère **2 min** avec un fondu ; **4 alertes** à l'écran à la fois, 5 s chacune ; appels du même type **fusionnés à moins de 45 s et 50 m** ; appel effacé après 30 min | Code + message + rue ; voiture : modèle, plaque, couleur, catégorie, portes, cap ; tirs : sexe, arme ; **3 niveaux de son**, le plus urgent sonne 2 fois | Silencieux = pas d'alerte de tir ; le 911 d'un joueur exige un téléphone | [M1][M2][M3][M4] |
| **core_dispatch** | Témoin PNJ (option) | 2 s ; témoin PNJ : **5 s** | Témoin à moins de **30 m** | — | — | Chance d'alerte : vol de voiture 60 %, vol 50 % | [M6] |
| **linden_outlawalert** | Vitesse, tirs, vol, bagarre | — | — | — | Rue et quartier ; plaque, portes, catégorie, couleur ; pas de direction | Chance d'environ **1 sur 3 à 1 sur 5** ; **moins d'alertes la nuit** (× 1,6) ; **aucun passant à moins de 80 m = aucune alerte** | [M7][M8][M9] |
| **qb-storerobbery** | Crocheter la caisse, ouvrir le coffre | **Immédiat**, avant la fin du mini-jeu | Point exact, nom de la rue | Repère **≈ 3 min** ; magasin refait en 30 min | Rue | Au moins **2 policiers** en service pour braquer | [M10][M11] |
| **qb-bankrobbery** | Alarme, caméras | — | — | Police rappelable après **5 min** seulement | — | **Coupure de courant de 10 min** : toutes les caméras éteintes | [M12][M13] |
| **Boosting** (vol de voitures sur contrat) | Traceur GPS de la voiture | — | Position | **Toutes les 20 s** jusqu'à ce que le traceur soit coupé | — | Le passager le pirate, **une fois par minute, au-dessus de ≈ 97 km/h** ; autre script : il faut 2 joueurs | [M14][M15] |
| **Realistic NPC Crime Report** | Témoin PNJ qui téléphone | Non chiffré | — | — | — | **L'appel, avec son animation, peut être interrompu** | [M17] |

**Les autres jeux**

| Jeu | Comment la police (ou l'adversaire) apprend | Chiffres | Contre-jeu | Sources |
| --- | --- | --- | --- | --- |
| **Payday 2** | Garde maîtrisé → bipeur ; opérateur de caméras ; alarme | **4 bipeurs** au plus par coup (certains niveaux : 2) ; temps pour répondre : témoignages contradictoires (3 à 10 s) | Tenir le bipeur ; brouilleur | [M22][M23][M24] |
| **Payday 3** | Gardes, caméras, alarme | **Réserve commune de 4 bipeurs** ; un bipeur raté compte double ; au 5ᵉ, une **phase de recherche sans alarme**, puis l'alarme | — | [M25][M26] |
| **Emergency Response: Liberty County** (Roblox) | Appel 911 tapé par un joueur (position, nom, description) ; appels automatiques des braquages | — | — | [M28][M29] |
| **Jailbreak** (Roblox) | La police est prévenue de chaque braquage, sauf exceptions (NV) ; tableaux de primes | Arrestation : **400 $ plus la prime** du bandit (ASR [42][43]) | — | [M30][M40] |
| **Hunt: Showdown** | Ramasser la prime révèle le porteur | Révélation de **5 s**, position approximative (≈ 10 m) | — | [M32][M33] |
| **The Division 2** | Statut Rogue, puis Manhunt | Les chasseurs voient la **zone générale** ; seul le traqué voit le point exact | 3 terminaux au hasard | [M34] |
| **Need for Speed Unbound** | Niveau de recherche | Poursuite dès qu'un policier vous voit au niveau élevé | Le joueur écoute le **scanner de la police** pour voir venir les encerclements | [M35] |
| **Sea of Thieves** | Drapeau d'émissaire | Position visible de tous, en permanence, **par choix du joueur** | — | [M36] |

**Le réel**

- **Traceur caché dans les billets** (fabricant 3Si) : il s'active quand on le sort du tiroir-caisse ; position envoyée **toutes les 6 s** ; la police est prévenue aussitôt [M37].
- **Appel au 17** : environ **28 s** pour décrocher en 2020 [M39] ; **9 min** en moyenne pour l'arrivée de Police-Secours en 2024 [M38].

**Ce que disent les joueurs**

| Jeu | Avis | Source |
| --- | --- | --- |
| FiveM (braquage de magasin) | « cops don't have time to react » : le gérant du serveur demande 60 à 90 s au lieu de 30 s, l'auteur accepte | [M18] |
| FiveM EchoRP (boosting) | « most mind numbingly boring call » : la police attend que le traceur soit coupé ; les petites alertes noient l'ordinateur de bord | [M19] |
| FiveM EchoRP | Traceur sans bip : le voleur ne savait plus si la police était prévenue (corrigé) | [M20] |
| GTA World (NV) | Réponse trop rapide : « seven cruisers… after five seconds » | [M21] |
| Script de témoins PNJ | Très attendu : « looking for many years » | [M17] |
| Payday 2 | Fenêtre du bipeur trop courte pour l'un, voulue pour les autres | [M22] |
| Payday 3 | « so much simpler than 2's », plus indulgent | [M26] |
| Hunt: Showdown | « wallhack » pour l'un ; « It's not a wallhack » (5 s, position approximative) pour les autres | [M32] |

**Ce qu'on en retient**

1. **Un lieu fixe est exact, un témoin est flou** : point exact pour un magasin ou une banque, cercle décalé pour un tir ou un témoin [M1]. Chez nous : centre exact pour l'alarme, la caméra, le traceur ; décalé pour le témoin et le coup de feu (§6).
2. **Le bandit doit avoir le temps de partir** : 30 s jugées trop courtes [M18] ; réel : 28 s pour décrocher, 9 min pour arriver [M38][M39]. Notre délai de traitement de 20 s au palier 1, plus le délai de la source, va dans ce sens.
3. **Pas de pluie d'alertes** : 5 s entre deux alertes du même type, fusion à 45 s et 50 m, 4 à l'écran [M1] ; les petites alertes qui noient les grosses énervent [M19]. Chez nous : répétition par source, fusion des appels radio, 4 appels visibles (§6).
4. **Le traceur doit donner un jeu aux deux camps** : impulsions régulières (20 s [M14], réel 6 s [M37]) et une façon de s'en débarrasser ; une police qui attend la fin du traceur s'ennuie [M19]. C'est la question Q3.
5. **Une révélation brève ou approximative passe mieux** qu'une révélation exacte [M32][M34] : notre traceur à 30 m toutes les 30 s.
6. **L'appel qu'on peut interrompre plaît** [M17], comme dans les jeux solo (§2) : Q2, réponse A (décidée le 06/11 au soir).
7. **Le texte d'alerte** : un code ou une étiquette, la rue ou le quartier, la voiture (modèle, couleur), la direction, et un son selon l'urgence [M1][M2].

## 4. Ce que voit et entend la police

- **Un appel = une ligne de texte** : étiquette de la source, lieu, description, direction, âge. Modèle : ps-dispatch (code + message + rue ; voiture : modèle et couleur ; son selon l'urgence) [M1][M2] ; radio de GTA V (couleur, marque, modèle) [S2] ; GTA IV (marque et modèle, sinon couleur et carrosserie) [S11].
- **Chez nous** (`GAME_DESIGN.md` §5, « Le central », fiche T04b C10) : « [Alarme] Supérette, Centre-ville — il y a 20 s » ; « [Témoin] Gérant, Bar-tabac du Port — sportive rouge, vers le nord — il y a 15 s » ; « [Coup de feu] Port — il y a 2 s — armé ». Pas de plaque (nos voitures n'en ont pas), pas de code « 10-xx » (jargon : une étiquette en clair suffit).
- **Le son** : deux niveaux, normal et urgent (armé, garde, alarme d'un grand coup), comme les 3 niveaux de ps-dispatch réduits à 2 [M1] ; sons faits par la session sons (TS3).
- **La carte de la police** : un cercle par piste, sans nom de joueur ; taille, couleur du palier, âge (le cercle pâlit, comme le fondu des repères de ps-dispatch [M4] et les étoiles de GTA [S1]) ; icône voiture ou à pied ; posture. Version 1 : traînée et flèche de direction (`GAME_DESIGN.md` §5, « La piste »).
- **Pas pour le prototype** : « je prends l'appel », renfort, fin de poursuite (TI1, Ibrahim, version 1).

## 5. Ce que voit le bandit

- **Son point chaud** : où on le cherche, à quelle précision, depuis quand (`GAME_DESIGN.md` §5, « La piste »). C'est l'idée la plus saluée dans GTA VI (icônes de ce que la police sait [S15][S19]), et Division 2 montre au traqué le point exact quand les chasseurs n'ont que la zone [M34].
- **Ce qui le trahit**, une icône par chose : voiture signalée, vu, sac à traceur ; tenue signalée en version 1 (GTA VI : personne, deux personnes, tenue, caméra, voiture [S15][S17]).
- **Le témoin qui appelle** : Q2, réponse A (décidée le 06/11 au soir) : téléphone visible 15 s au-dessus du civil (triangle de Watch Dogs [S26], cabine de Mafia III [S41]).
- **La balise** : un bip discret à chaque émission ; un traceur muet a dérouté des joueurs [M20].
- **Rien d'autre** : ni les appels radio, ni les points chauds des autres bandits (règle du créateur du 20/10 : le bandit voit **son** point chaud).

## 6. Les chiffres retenus, source par source

« GD » = chiffre déjà fixé par `GAME_DESIGN.md` §5 (décision du créateur du 20/10) : il ne change que sur sa décision ; la colonne « repères » dit s'il est cohérent avec les jeux. « Nouveau » = chiffre fixé par cette étude.

**`Signalements.csv`** (délai de la source, précision, décalage du centre, répétition par bandit)

| Source | Délai | Précision | Décalage | Répétition | Quand | Origine du chiffre | Repères |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `ALARME_LIEU` | 0 s | 30 m | 0 | une fois par visite | J1 | GD §5, « La piste », tableau des sources | Immédiat dans ps-dispatch et qb-storerobbery [M1][M11] ; point exact pour un magasin [M1] ; au palier 1 : 60 m = cambriolage de maison de ps-dispatch [M1] |
| `ALARME_VOITURE` | 0 s | 30 m | 0 | une fois | J1 | GD §5, « La piste », tableau des sources | Vol de voiture : 80 m dans ps-dispatch [M1] ; au palier 1 : 60 m |
| `ALARME_SILENCIEUSE` (gros lieu crocheté) | 20 s (ajoutées par la piste) | 60 m (« × 2 ») | 0 | une fois par visite | J2 (armurerie grise : Q9 et Q10 A de la fouille, 07/11) ; V1 (autres gros lieux) | GD §5, décision du créateur du 07/11 ; forcé = `ALARME_LIEU` (0 s, 30 m : les mêmes chiffres) | Alarme silencieuse de la banque de Payday 2 (GD §4) ; chiffres à tester à l'ARRÊT J2 |
| `DETECTEUR_MOUVEMENT` | 5 s | 30 m | 0 | une fois par visite, puis le lieu sonne (`ALARME_LIEU`) | J2 (armurerie grise) ; V1 | Catalogue des dispositifs du QG (`Docs/Propositions/Dispositifs-de-surveillance.md` §2), validé pour le quartier gris par le créateur le 07/11 (Q8 A de la fouille) | Détecteur qui se déclenche au-dessus de la vitesse accroupie (1,8 m/s) : chiffres du QG, à tester à l'ARRÊT J2 |
| `VU_POLICIER_IA` | 0 s | 5 m | 0 | 2 s | J1 | GD §5, « La piste », tableau des sources | Policier qui voit : immédiat dans tous les jeux [S1][S11][S34] |
| `VU_POLICIER_HUMAIN` | 0 s | 10 m | 0 | 5 s | J1 | GD §5, « La piste », tableau des sources | Idem ; 5 s = l'attente par type de ps-dispatch [M1] |
| `COUP_DE_FEU` | 0 s | 60 m | **50 %** (nouveau) | 5 s | J2 | GD §5, « La piste », tableau des sources ; décalage : nouveau | Tirs : 110 m, décalés, 5 s entre deux alertes, aucune alerte avec silencieux [M1] ; au palier 1 : 120 m. La **précision est un rayon**. ps-dispatch décale jusqu'à 120 m pour un cercle de 110 m : le tireur peut être hors du cercle, ce qui rendrait notre « précision » fausse ; on décale au plus de la moitié du rayon, pour qu'il soit dans la moitié intérieure au moment du tir et le reste un moment s'il court plus vite que les 3 m/s présumés (course 6 m/s, `Joueur.csv`). La moitié est un choix : aucun jeu ne publie mieux que ps-dispatch |
| `RAFALE` | 0 s | 40 m | 50 % | 5 s | J2 (T05c) | GD §5, « La piste », tableau des sources | Idem |
| `COUP_DE_FEU` tiré par un civil ou un PNJ | 0 s | 60 m | 50 % | 5 s | Avec les civils (TM2) et les armes (J2) | Décision du créateur du 06/11 au soir (GD §6, « Comme un vrai criminel » : « parfois le volé sort une arme et tire ») ; question de la session distributeurs | Aucun repère publié : un tir s'entend quel que soit le tireur ; point chaud pour le bandit visé, **ni chaleur ni posture** (fiche S5) |
| `TEMOIN` | 15 s, **tenues par le témoin** (son appel : `delai_tenu_par_source` = 1, la piste ne les ajoute pas) | 50 m + direction | **50 %** (nouveau) | une fois par témoin ; 30 s entre deux témoins pour le même bandit | Prototype (TM2) | GD §5, « La piste », tableau des sources ; décalage : nouveau | Watch Dogs ≈ 10 s (NV) [S30] ; témoin PNJ 5 s [M6] ; réel 28 s pour décrocher [M39] : 15 s est au milieu. Décalage : un témoin estime [M1] |
| `TEMOIN_SAUVETEUR` | 5 s, tenues par le témoin | 50 m + direction | 50 % | comme `TEMOIN` | V1 (plage) | TMF l.129 | Témoin PNJ de core_dispatch : 5 s [M6] |
| `VU_POLICIER_HUMAIN` (rappel) | — | — | — | — | — | — | Diffusé par le serveur de T09a par `OnRapport` toutes les 5 s tant que l'étiquette rouge est affichée (fiche S4) : `OnVuParPolice` ne sert qu'aux IA |
| `CACHETTE_VUE` | 0 s | aucune (pas de cercle : appel seul) | 0 | une fois par cachette | J2 (T06e) | TMF l.154 | — |
| `APPEL_FIGURANT` | 0 s | aucune (appel seul) | — | — | Après TM2, selon la question d'Ibrahim | GD §16 | — |
| `BROUILLAGE` | — | — | — | une fois toutes les 20 min | V1 | TMF l.292 | Change le traitement des autres (tableau de `Piste.csv`) |
| `COUPURE_CAMERAS` | 30 s après la coupure (tenues par la brique SABOTER de la carte vivante) | aucune (appel seul) | — | une fois par coupure | J2 (yacht) ; TB1 | TMF l.293 (comme la panne du relais) ; demande de la session banque | Coupure des caméras : qb-bankrobbery 10 min [M12] |
| `CORPS_TROUVE` | 15 s, tenues par le civil qui trouve le corps (comme `TEMOIN`) | aucune (appel seul) | — | une fois par corps | Avec les civils (TM2) et les armes (J2) | Décision du créateur du 06/11 au soir ; demande de la session distributeurs | RDR2 : meurtre devant témoin = prime tout de suite ; sans témoin qui identifie, rien [S51] : le corps dit « où », pas « qui » |
| `CAMERA_LIEU` | 2 s | 10 m + direction | 0 | **15 s** (nouveau) | J2 (yacht) ; TB1 | TMF l.43 ; répétition : nouveau | 15 s = la caméra de carrefour (GD §5, « La piste », tableau des sources) : une même règle pour toutes les caméras ; une caméra signale (Hitman [S45][S46], ps-dispatch « n° de caméra » [M2]) |
| `ENREGISTREUR` | 0 s (consultation : E 3 s, session commerces) | aucune (description seule, pas de cercle) | — | une fois par délit filmé | J3 (T06c O12) | Proposition de la session commerces (06/11 au soir) | Hitman : l'enregistreur des caméras, qu'on détruit pour effacer les images [S47] ; règle 3 de la fiche : l'information la plus récente gagne |
| `BLANCHIMENT` | 0 s | aucune (appel seul) | — | une fois par tranche | V1, après l'ARRÊT J2 | GD §16 (tranche de plus de 1 000 $, « selon le palier » : palier 2 ou plus, hypothèse) | — |
| `DEPOT` | 0 s | aucune (appel seul : le nom du point de dépôt) | — | une fois par dépôt | J2 (dépôt direct, argent-sac D1) | Décidé par la session d'origine le 07/11 (règle « Décider soi-même ») | Fusée d'extraction de la Dark Zone de The Division : alerte sur l'écran et la carte de tous les joueurs de la zone, 90 s avant l'hélicoptère [M42][M43] |
| `VU_VIGILE` | 0 s | 5 m | 0 | 2 s | J2 (yacht) | TMF l.43 | Le garde est un policier IA posté (TMF, décision 2) : mêmes chiffres que `VU_POLICIER_IA` ; Payday : le garde donne l'alarme [M23] |
| `TRACEUR_SAC` | 0 s | 30 m | 0 | 30 s | J2 (yacht) ; TB1 ; V1 | GD §5, « La piste », tableau des sources | Boosting 20 s [M14] ; réel 6 s [M37] ; Hunt 5 s de révélation [M32] : 30 s est le plus doux, avec la précision la plus large ; cohérent avec la leçon « approximatif passe mieux » |
| `ANNONCE` | 0 s | aucune (pas de cercle) | — | — | J2 (yacht) | Nouveau | Appel sans suspect (yacht à quai, TMF) |
| `TRACEUR_VOITURE` | 0 s | 20 m | 0 | 20 s | V1 | GD §5, « La piste », tableau des sources | Boosting : **20 s** [M14] |
| `CAMERA_CARREFOUR` | 2 s | 10 m + direction | 0 | 15 s | V1 | GD §5, « La piste », tableau des sources | — |
| `TEMOIN_VOITURE` | 0 s ici (appel du conducteur : 15 s) | 50 m + direction | 50 % | comme `TEMOIN` | V1 | Nouveau : comme le témoin à pied | Mêmes repères que `TEMOIN` |
| `TRAQUE` (palier 4) | 0 s, sans délai de traitement | 10 m | 0 | 5 s | J1 | GD §5, « La piste », tableau des paliers ; 10 m : l'actuelle ligne `PALIER_4` de `Chaleur.csv` | Hunt 5 s [M32] ; réel 6 s [M37] |
| `ALERTE` (palier 3) | 0 s, sans délai de traitement | 100 m | **50 %** | 10 s | J1 | GD §5, décision du créateur du 07/11 (chiffres du QG, hypothèse) ; décalage : nouveau (un cercle centré sur la vraie position la donnerait) | Ne remplace qu'un point chaud de plus de 10 s ou plus large (fiche C6) |

Autres colonnes : `delai_tenu_par_source` (1 pour `TEMOIN`, `TEMOIN_SAUVETEUR`, `TEMOIN_VOITURE`, `CORPS_TROUVE` : le témoin attend lui-même, la piste n'ajoute rien), `direction` (1 pour témoin, caméras), `description` (1 si la source voit la voiture : toutes sauf traceurs, annonce), `muet_planque` (1 pour traceurs et traque), `muet_sous_terre` (1 pour les traceurs), `radio_libelle` (« Alarme », « Témoin », « Caméra »…), `radio_priorite` (2 pour `COUP_DE_FEU`, `RAFALE`, `VU_VIGILE`, `CORPS_TROUVE` et toute source qui rend « armé » ; 1 sinon), `version`.

**`Chaleur.csv`** (par palier) : `traitement_delai_s` 20 / 10 / 5 / 2 et `precision_mult` 2 / 1,5 / 1 / 0,5 (GD §5, « La piste », tableau des paliers) ; `traque_periode_s` 0 / 0 / 10 / 5, `traque_rayon_m` 0 / 0 / 100 / 10 et `traque_decalage_pct` 0 / 0 / 50 / 0 (palier 3 : GD §5, 07/11 ; palier 4 : GD §5, « La piste », tableau des paliers et ligne `PALIER_4` actuelle) ; plancher de l'argent sale (fiche C14) : `plancher_diviseur_chaud` 400, `plancher_diviseur_froid` 1 600, `plancher_max` 50 (`Docs/Propositions/Relais-cachettes-carte.md` §1, hypothèses). Repères : 30 s jugées trop courtes pour que la police réagisse [M18] → un délai à bas palier est voulu ; GTA V, signalement instantané critiqué [S5][S7].

**`Piste.csv`**

| Colonne | Valeur | Origine | Repères |
| --- | --- | --- | --- |
| `vitesse_presumee_pied_m_s` | 3 | GD §5, « La piste » | Aucun jeu ne fait grandir le cercle ; logique du réel : une course à pied |
| `vitesse_presumee_voiture_m_s` | 12 | GD §5, « La piste » | Logique du réel : environ 43 km/h, vitesse en ville |
| `rayon_max_m` | 400 | GD §5, « La piste » | GTA IV : 4 étoiles ≈ un quartier [S11] |
| `piste_oubli_s` | 90 | GD §5, « La piste » | GTA V : 30 à 90 s hors de vue selon le niveau [S2] ; repère ps-dispatch 2 min [M4], qb-storerobbery ≈ 3 min [M11] |
| `rediffusion_pas_m`, `rediffusion_periode_s` | 10, 5 | Fiche T04b du 20/10 | Technique : pas plus d'une zone toutes les 5 s aux policiers IA |
| `radio_appels_max` | **4** (nouveau) | ps-dispatch : 4 alertes à l'écran [M1] | — |
| `radio_duree_s` | **120** (nouveau) | ps-dispatch : repère 2 min [M4] | qb-storerobbery ≈ 3 min [M11] |
| `radio_fusion_s`, `radio_fusion_m` | **45, 50** (nouveau) | ps-dispatch : fusion à 45 s et 50 m [M1] | Contre la pluie d'alertes [M19] : même source et même bandit, moins de 45 s, et à moins de 50 m **ou** dans le même quartier (une voiture à 12 m/s sort des 50 m en 4 s) → la ligne est **mise à jour** au lieu d'en ajouter une |
| `brouillage_duree_s`, `brouillage_delai_s`, `brouillage_precision_mult`, `brouillage_recharge_s` (V1) | 60, 15, 1,5, 1 200 | TMF l.292 | Mafia III : lignes coupées 2, 5 ou 7 min [S41] ; qb-bankrobbery : caméras coupées 10 min [M12] |
| `trainee_s` (V1) | 30 | GD §5, « La piste » | — |
| `prime_fixe`, `prime_par_minute`, `prime_pct_butin`, `prime_plafond_pct_butin` (V1) | 50, 10, 10, 100 | Nouveau | `prime_fixe` et `prime_pct_butin` : Jailbreak, 400 $ par arrestation plus la prime, pour des sacs de 750 à 8 000 $ (ASR [41][42]) ; 400 / 1 500 (le plus petit coup de Jailbreak, la station) ≈ 1/4, appliqué à notre plus petit coup (la supérette, 200 de moyenne) → 50 ; 400 / 3 750 (banque) ≈ 10 % → 10 % du butin. `prime_par_minute` : Need for Speed Most Wanted fait monter la prime avec le temps et la chaleur (NV) [M41], **sans chiffre publié trouvé** ; 10 par minute est un choix (la part fixe toutes les 5 min), à régler avec les mesures T10a (élément T5). Plafond : un principe (la police ne gagne pas plus que ce que le bandit risque), pas une source |

**`ChaleurActes.csv`** (points ; `violence` ; `signalement` ; `rend_recherche`, ajoutée le 07/11 : 1 sauf mention)

| Acte | Points | Violence | Signalement | Origine | Repères |
| --- | --- | --- | --- | --- | --- |
| `COUP_COUTEAU`, `TIR_PISTOLET`, `RAFALE_*`, `CAMBRIOLAGE`, `BUTIN_PAR_100_PIECES`, `VOL_VOITURE` | inchangés (1, 2, 4, 10, 15, 3, 10) | 1, 1, 1, 0, 0, 0 | vide, `COUP_DE_FEU`, `RAFALE`, vide, vide, vide (l'alarme et l'alarme de voiture viennent du **type** du crime : fiche, règle 10) | T04 ; violence : GD §5, « La chaleur » | — |
| `VOL_VOITURE_POLICE` | **20** | 1 | vide (crime de type `VolVoiture` → `ALARME_VOITURE`) | Nouveau (la fiche du 20/10 disait 15, sans source) | GTA V : voler une voiture de police = **2 étoiles**, une voiture ordinaire = 1 [S1] → le double de `VOL_VOITURE` (10) |
| `PERCUTER_POLICIER` | **10** par choc fort (pas un frottement) | 1 | vide (le policier percuté le sait : posture tout de suite) | Nouveau (la fiche du 20/10 disait 5, sans source) | GTA V : percuter fort une voiture de police occupée = 1 étoile, comme un vol de voiture ; pas d'étoile pour un frottement [S1] → comme `VOL_VOITURE` (10). Choc fort = au moins 5 % de vie retirés à la voiture de police (dégâts de T02h) : `GAME_DESIGN.md` §14 dit qu'un frottement à 60 km/h abîme « de quelques pour cent » |
| `RENVERSER_POLICIER` | **20** | 1 | vide | Nouveau | GTA V : renverser un policier à pied = 2 étoiles [S1] → comme `VOL_VOITURE_POLICE` |
| `CAMBRIOLAGE_DISCRET` | **2** | 0 | vide | Décision du créateur du 07/11 (GD §4 : petit lieu crocheté = « +1 ou +2 », aucun signalement) ; remplace le 5 de T06a | GTA V : un délit non signalé ne donne aucune étoile [S1] → bien moins que `CAMBRIOLAGE` ; mais jamais 0, sinon le porteur du sac perdrait son statut recherché (chaleur 0 = plus recherché, GD §5, « Se faire oublier »). Supérette discrète : 2 + 6 = 8 (palier 1) ; banque discrète : 2 + 82 = 84 (palier 4) : le gros coup reste chaud, et son alarme silencieuse prévient quand même (fiche S22) |
| `VOL_CIVIL_DISCRET` (`rend_recherche` 0), `VOL_CIVIL_REMARQUE`, `VOL_CIVIL_ARRACHE` | 2, 2, 5 | 0 | vide (sans témoin : rien ; devant un témoin ou à l'arraché : `TEMOIN`) | GD §6, « La carte vivante », l.418 ; `VOL_CIVIL_REMARQUE` et le vol discret qui ne rend pas recherché : réponse du créateur du 07/11 (« Ne s'aperçoit de rien ») | GTA V : renverser ou frapper un piéton = 1 étoile [S1] |
| `DEGRADATION`, `SABOTAGE`, `ALARME_GRAND_COUP`, `CAISSE_LINGOTS` | 2, 10, 20, 15 par caisse | 0 | vide (l'alarme d'un grand coup est un crime de type `Alarme`) | GD §6, « La carte vivante » | — |
| `VOL_ETALAGE` | **2** | 0 | vide (le gérant passe par `TEMOIN`) | Demandé par la session commerces (06/11), fixé ici, confirmé par son étude (`TASKS/JEU-commerces.md` §7) | Petit vol sans violence ni alarme : au niveau de `VOL_CIVIL_DISCRET` (GD §6, « La carte vivante ») ; vol à l'étalage de GTA V et GTA Online, rayons vidés de RDR2 qui alertent la loi (étude commerces) |
| `RETRAIT_CARTE_VOLEE` | **2** | 0 | vide (carte valide : personne ne sait) | Demandé par la session distributeurs (06/11), fixé ici | Même raison que `VOL_ETALAGE` ; l'argent retiré compte en plus par `BUTIN_PAR_100_PIECES` |
| `BRAQUAGE_CIVIL` (civil ou PNJ) | **10** | **1** | vide (le braqué appelle : `TEMOIN`) | Décision du créateur du 06/11 au soir (GD §5, §6 « Comme un vrai criminel ») ; demandé par la session distributeurs, fixé ici | GTA V : « tenter de voler un civil » = 1 étoile [S2], braquer une supérette = 1 à 2 [S50] ; 1 étoile = 10 (`VOL_VOITURE`). Violence : un braquage arme au poing signale un homme armé (posture « suspect armé et dangereux », GD §5, « La chaleur ») |
| `BRAQUAGE_GERANT` (menacer ou braquer un employé) | **20** | 1 | vide (un témoin qui voit la menace ; l'alarme de l'employé 3 s après la fin de la menace) | Demandé par la session fouille (06/11 au soir) ; 20 confirmés par le créateur le 07/11 (« Vrai criminel gagne », GD §4) | GTA V : braquer une supérette = 2 étoiles [S2] (1 quand la caisse est vidée, 2 en sortant [S50]) → comme `VOL_VOITURE_POLICE` (20) ; au-dessus de `CAMBRIOLAGE` (15) : c'est une violence |
| `BRAQUAGE_GERANT_REUSSI` (marqueur) | **0** | 0 | vide | Demandé par la session fouille (06/11 au soir, T06a E19) | Second crime (`ButinPorte`) à la fin d'un braquage réussi : il dit au lieu de remettre la caisse ; la chaleur est déjà comptée au début par `BRAQUAGE_GERANT` |
| `MENACE_EMPLOYE_CLE` (marqueur) | **0** | 0 | vide | Demandé par la session fouille (07/11, T06a E22) | Envoyé par les commerces au bout des 6 s de menace : le lieu ouvre le coffre ou la réserve |
| `CIVIL_TUE` (civil ou PNJ) | **10**, plus les coups ou tirs | 1 | vide (témoin du meurtre : `TEMOIN` ; corps trouvé : `CORPS_TROUVE`) | Idem | GTA V : attaquer ou tuer un civil = 1 étoile [S2] |
| `GERANT_TUE` (PNJ qui tient une caisse ; l'employé peut être tué : « Vrai criminel gagne », créateur, 07/11) | **20**, plus les coups ou tirs | 1 | vide (témoin du meurtre ou corps trouvé ; texte radio « commerçant tué ») | Proposition de la session commerces (06/11 au soir), fixée ici | Principe : tuer ne coûte jamais moins que menacer (`BRAQUAGE_GERANT` 20) ; GTA V ne distingue pas un commerçant d'un piéton (1 étoile [S2]) |

Les braquages comptent **dès la menace** (mise en joue d'un PNJ ou « À terre ! » crié arme en main), qu'ils réussissent ou non : un acte par braquage (GD §5 ; GTA V, « tenter de voler un civil » = 1 étoile [S2] ; propositions 3 et 4 de la session commerces, 06/11 au soir). Arme du gérant prise : aucun acte à part (fiche A6). Enregistreur cassé : `DEGRADATION` (fiche A5).

**Débit réseau** (élément T4) : au plus **1 000 octets par seconde** en moyenne par client policier pour la piste, soit 1 % du débit maximal d'un client dans le moteur (`MaxInternetClientRate=100000`, `Engine/Config/BaseEngine.ini` l.1861).

**Les trois versions de l'ARRÊT J1** (`GAME_DESIGN.md` §8, « Plaquage » ; même commande que la session arrestation, `HotPoint.Version`)

| Levier | FACILE (pour le bandit) | MOYEN (GD) | DUR | Repères |
| --- | --- | --- | --- | --- |
| Délai de traitement (× les délais du palier) | × 1,5 (palier 1 : 30 s) | × 1 (20 s) | × 0,5 (10 s) | « Pas le temps de réagir » à 30 s, 60 à 90 s demandées [M18] ; signalement instantané critiqué [S5][S7] |
| Piste perdue | 60 s | 90 s | 120 s | GTA V : 30 à 90 s selon le niveau [S2] ; ps-dispatch : repère 2 min [M4] |
| Barre d'oubli pleine (par palier) | 45 s | 60 s | 90 s | GTA V : 30 à 90 s [S2] |

Les autres chiffres restent ceux de MOYEN : trois leviers seulement, pour que l'essai du créateur se lise. Les écarts (× 1,5 et × 0,5 ; 45 et 90 s) sont des choix placés dans la fourchette des repères, pas des chiffres tirés d'un jeu : c'est le but de l'essai que de trancher.

**Règles nouvelles, avec leur source**

- **Le centre** : exact pour un lieu, une caméra, un traceur, un policier ; décalé d'au plus la moitié de la précision pour un témoin et un coup de feu [M1] (le bandit reste toujours dans le cercle).
- **L'information la plus récente gagne** (fiche C3) : un témoin qui appelle 15 s après ne déplace pas un cercle plus récent ; il donne quand même un appel radio. Logique du réel ; GTA IV recentre la zone sur la dernière vue [S11].
- **La posture se pose au rapport**, pas après le délai du palier (fiche C8) : le policier visé n'attend pas.
- **Un rapport sur un joueur non recherché** donne un appel radio sans cercle (fiche, règle 6) : la police sait qu'il s'est passé quelque chose, mais n'agit que sur un recherché (GD §8).
- **Pas de tirage au sort pour les témoins** : les scripts FiveM tirent au hasard (1 sur 3 à 1 sur 5 [M8], 50 à 60 % [M6]) parce que leurs témoins sont imaginaires ; les nôtres sont de vrais civils qui voient (pnj-civils : 30 m, 120°, ligne de vue) et le créateur veut qu'ils appellent (§6, « Les civils »). La règle de linden « aucun passant à moins de 80 m, aucune alerte » [M8] est déjà vraie chez nous : sans civil qui voit, pas de témoin.
- **Mesures** (T5, pour T10a) : temps moyen avant la piste perdue, part des évasions, source du dernier signalement avant chaque arrestation ; but : environ 50 % de victoires par camp (GD §10).

## 7. La méthode technique dans Unreal 5.8 (vérifiée dans les en-têtes)

Chemins relatifs à `C:\Program Files\Epic Games\UE_5.8\Engine\` ; « l. » = ligne relue le 06/11.

| Besoin | Méthode retenue | Sources |
| --- | --- | --- |
| Où vit la piste | Un sous-système du monde qui avance à chaque image, **sur le serveur seulement**, comme `UHotPointChaleur` et `UHotPointPolice` : `UHotPointPiste` (`Heat/Piste/`). Les essais le font avancer à la main (`Avancer(DeltaS)`), comme T04 : résultats identiques à chaque fois | `Source/Runtime/Engine/Public/Subsystems/WorldSubsystem.h` l.80 (`UTickableWorldSubsystem`) ; projet : `Heat/HotPointChaleur.h`, `Core/HotPointEvenements.h` (`DiffuseDans`) |
| Délais (source + palier) | Une **file d'attente** triée par heure d'échéance, lue à chaque pas. Pas un minuteur par rapport : la file se vide, se relit et s'essaie à temps fixe | `Source/Runtime/Engine/Classes/GameFramework/GameStateBase.h` l.72 (`GetServerWorldTimeSeconds` : heure du serveur, connue des clients) |
| « Il y a N s » chez chaque joueur | Chaque appel et chaque point chaud portent l'**heure du serveur** de l'observation ; le client calcule l'âge lui-même : aucune mise à jour à envoyer chaque seconde | `GameStateBase.h` l.72 |
| Le point chaud du bandit, à lui seul | Propriété répliquée **au propriétaire** de l'état du joueur, comme `Reperage` aujourd'hui | `Source/Runtime/Engine/Public/Net/UnrealNetwork.h` l.277 (`DOREPLIFETIME_CONDITION`) ; `Source/Runtime/CoreUObject/Public/UObject/CoreNetTypes.h` l.20 (`COND_OwnerOnly`) ; projet : `Core/HotPointEtatJoueur.cpp` l.87-89 |
| Posture et description, à tous | Propriétés répliquées sans condition | `UnrealNetwork.h` (`DOREPLIFETIME`) |
| Points chauds et appels radio, **aux policiers seulement** | Un acteur `AHotPointCentralRadio` (un `AInfo` posé par le serveur) avec deux tableaux répliqués (au plus 5 points chauds, au plus quelques appels). Il redéfinit `IsNetRelevantFor` : vrai seulement si le contrôleur du joueur a un état de joueur de la police. Un joueur de la police qui arrive le reçoit tout de suite (première réplication) ; un client de bandit ne l'a jamais | `Source/Runtime/Engine/Classes/GameFramework/Info.h` l.20 ; `Source/Runtime/Engine/Classes/GameFramework/Actor.h` l.3080-3089 (`IsNetRelevantFor`, « RealViewer … typically player controller »), l.333 (`bAlwaysRelevant` laissé faux) ; `Source/Runtime/Engine/Classes/GameFramework/Controller.h` l.50 (`PlayerState`) |
| Cette méthode marche-t-elle chez nous ? | Oui : Iris est éteint par défaut et le projet ne l'allume nulle part, donc la réplication classique s'applique, et c'est elle qui appelle `IsNetRelevantFor`. Attention : un `AInfo` ne se réplique pas de lui-même ; l'acteur du central doit mettre `bReplicates` à vrai | `Source/Runtime/Net/Iris/Private/Iris/IrisConfig.cpp` l.15 (`GUseIrisReplication = 0`) ; `Source/Runtime/Engine/Private/Info.cpp` l.45 (`bReplicates = false`) ; projet : aucune mention d'Iris dans `HotPoint.Build.cs` ni `Config/*.ini` (recherche du 06/11) |
| Un policier qui passe chez les bandits | L'acteur cesse d'être pertinent ; son canal se ferme après `RelevantTimeout` (5 s) | `NetDriver.h` l.923-928 ; `Config/BaseEngine.ini` l.1864 (`RelevantTimeout=5.0`) |
| Méthodes écartées pour les policiers | (1) Un appel du serveur vers chaque policier (`Client, Reliable`) : rien pour celui qui arrive en cours de partie. (2) `COND_Custom` : s'allume ou s'éteint pour **toutes** les connexions à la fois, pas par équipe. (3) Tableau à éléments suivis (`FFastArraySerializer`) : demande le module `NetCore`, que le projet n'a pas (leçon de la casse, TM3e) ; un tableau simple suffit pour moins de 20 éléments | `Source/Runtime/CoreUObject/Public/UObject/ObjectMacros.h` l.1012, l.1019 ; `CoreNetTypes.h` l.26 (`COND_Custom` : « toggle on/off via SetCustomIsActiveOverride ») ; `UnrealNetwork.h` l.311 ; projet : `TASKS/TM3e-casse.md` |
| Envoi rapide d'un nouvel appel | `ForceNetUpdate()` à chaque appel ; fréquence de base basse (les données changent au plus toutes les 5 s) | `Actor.h` l.3723 (`ForceNetUpdate`), l.4624 (`SetNetUpdateFrequency`) |
| Zones muettes (tunnel) | Boîtes lues dans un CSV de la carte ; test « le porteur est-il dedans ? » | `Source/Runtime/Core/Public/Math/Box.h` l.494 (`IsInside`) ; autre possibilité, si la carte pose des volumes : `Source/Runtime/Engine/Classes/GameFramework/Volume.h` l.52 (`EncompassesPoint`) |
| Direction de fuite (témoin, caméra) | Vitesse du bandit au moment de l'observation, ramenée à 8 directions | `Actor.h` l.1619 (`GetVelocity`) |
| Ligne de vue (témoin, caméra, garde) | Chez leurs propriétaires (pnj-civils, Police) : un tracé de rayon, une fois par 0,5 s au plus, seulement pour les bandits proches | `Source/Runtime/Engine/Classes/Engine/World.h` l.2161 (`LineTraceSingleByChannel`) ; TMF l.65 |
| Les chiffres | CSV de `Data/` → tables livrées (outil `Atelier.CreerTablesJeu` de T03) | `Source/Runtime/Engine/Classes/Engine/DataTable.h` l.33 (`FTableRowBase`) ; projet : `Source/HotPoint/Data/HotPointLignesJeu.h` |
| D'où vient la source | Par le **type** du crime : `Alarme` → `ALARME_LIEU` (seulement si le lieu a une alarme), `VolVoiture` → `ALARME_VOITURE`, `Tir` → colonne `signalement` de l'acte (`COUP_DE_FEU` ou `RAFALE`). Les sources sans crime (témoin, policier humain qui voit, caméra, garde, cachette vue, annonce, figurant, brouillage) passent par un seul événement d'entrée, `OnRapport(FHotPointRapport)` ; les traceurs par `OnBalise`. Trois ajouts de Core, au lieu d'un événement par source | projet : `Core/HotPointEvenements.h`, `Core/HotPointTypes.h` (`EHotPointTypeCrime`) |
| Essais réseau | 2 joueurs simulés dans un seul programme, 50 ms par sens et 1 % de pertes chez l'invité, comme T05a ; serveur dédié simulé comme TP1 | `NetDriver.h` l.458 (`FPacketSimulationSettings` : `PktLag`, `PktLoss`) ; `Source/Editor/UnrealEd/Classes/Settings/LevelEditorPlaySettings.h` l.100 (`PIE_Client`), l.380 (`bLaunchSeparateServer`) ; projet : `Tests/HotPointT05aTest.cpp` l.1079, `Personnages/Tests/HotPointTP1ReseauTest.cpp` l.656, l.692 |

**Ce qu'on ne prend pas** : la perception d'Unreal (`AIPerception`) pour les témoins et les caméras : les témoins réagissent à des événements (délit commis près d'eux) et la jauge de T07a existe déjà (`TASKS/JEU-COMPLET.md` §8) ; le « Gameplay Ability System » (il remplacerait T05a et T05b).

## 8. Les questions au créateur (posées le 06/11, en une seule fois)

**Réponses du créateur (06/11 au soir) : « Oui, les 4 »** : Q1 B, Q2 A, Q3 B, Q4 A (les recommandations ci-dessous).

Les décisions générales du plan (`TASKS/JEU-COMPLET.md` §7) ne sont pas reposées. Celles qui bloquent la piste : **1** (la carte : où sont les caméras et les lieux), **2** (Core et interface sur l'ordinateur d'Ibrahim), **4** (le gérant donne une alarme ou un témoin), **5** (les lieux de J2, donc les sources de J2), **7** (les gardes postés, donc `VU_VIGILE`).

**Q1. L'alarme d'un lieu (qui ne voit personne) : qui est signalé ?** Un témoin, une caméra ou un garde, eux, ne signalent que les bandits qu'ils voient (`GAME_DESIGN.md` §5, « La piste », tableau des sources).
- A : seulement le bandit qui a déclenché l'alarme.
- B : tous les bandits recherchés qui sont à moins de 30 m du lieu à ce moment (la précision de l'alarme).
- C : un seul cercle commun pour le groupe.
- **Recommandation : B.** La police cherche autour du lieu, pas une personne ; GTA VI note « seul ou à deux » [S17] ; les alertes de ps-dispatch visent un lieu [M1]. Avec A, un complice recherché qui pille pendant que l'autre force garderait un vieux cercle et filerait sans risque. C casse « le point chaud, c'est toi ».

**Q2. Le témoin qui appelle : le bandit le voit-il, peut-il l'en empêcher ?**
- A : on voit un téléphone au-dessus du civil pendant son appel (15 s), tous les joueurs à moins de 30 m (la distance à laquelle un civil voit un délit, session pnj-civils : celui qui peut être vu peut voir) ; on ne l'arrête qu'en lui arrachant son téléphone, ce qui est un nouveau vol (délit, autres témoins possibles), ou en le tuant (`CIVIL_TUE`, violence ; suite de la décision « Comme un vrai criminel » du 06/11 au soir, demande de la session commerces).
- B : comme A, et en plus, s'approcher à moins de 5 m coupe l'appel (proposition de la session civils).
- C : on ne voit rien ; on découvre l'appel quand son cercle apparaît.
- **Recommandation : A.** Les joueurs aiment voir l'appel et pouvoir le couper : triangle de Watch Dogs [S26], cabine de Mafia III [S41], témoins de RDR2 [S20], appel interruptible très attendu sur FiveM [M17] ; le signalement invisible et immédiat est le grand reproche fait à GTA V [S5][S7]. B rend l'appel trop facile à couper et ressemble à une menace, que la carte vivante exclut (aucun civil menacé, `TASKS/TM3-fonctions-elements.md` l.356).

**Q3. La balise d'un butin (caisses du yacht, sacs de la banque, bijoux) : peut-on l'enlever ?**
- A : non ; elle se tait seulement en planque, au point d'extraction et sous terre (tunnel).
- B : oui : E maintenu 10 s, à l'arrêt et hors de vue de la police ; elle émet une dernière fois quand on l'arrache (la police sait où elle a été jetée).
- C : on la brouille en roulant vite, comme les jeux de vol de voitures sur contrat (une tentative par minute au-dessus de 97 km/h [M14]).
- **Recommandation : B.** Sur les serveurs FiveM, une police qui ne fait qu'attendre la fin du traceur s'ennuie [M19] : il faut un choix des deux côtés. Avec B, le bandit choisit entre s'arrêter 10 s (et risquer l'arrivée de la police, prévenue toutes les 30 s) ou fuir en étant suivi ; la police a une dernière position à visiter. 10 s = le temps prévu pour couper le traceur d'une voiture au garage (TMF l.286). C demande une voiture rapide et ne marche pas à pied.

**Q4. En version 1, la balise remplace-t-elle le « ×0,5 » de la barre d'oubli quand on porte du butin ?** (`GAME_DESIGN.md` §5, « Se faire oublier » laisse la porte ouverte.)
- A : non, on garde les deux : tout butin porté ralentit l'oubli (× 0,5), et le butin à balise envoie en plus sa position.
- B : oui : seul le butin à balise ralentit l'oubli ; le petit butin (caisse d'une supérette) ne le ralentit plus.
- **Recommandation : A.** Les deux ne font pas la même chose : la barre dit **combien** la ville réagit, la balise dit **où** est le butin. Avec B, voler une supérette deviendrait presque gratuit, alors que la leçon des jeux est que porter un butin doit exposer (Hunt [M32], Division [M34], Sea of Thieves [M36]).

**Q5 (posée le 07/11). Le vol en douce sur un civil : prévient-il la police ?** Le QG a écrit le 07/11 « vol sur un civil en douce sans témoin : aucun signalement » (GD §5) ; le créateur, le 06/11 au soir : « si il le vole le PNJ s'en rend compte tout de suite » (GD §6).
- A : le volé s'en rend toujours compte et appelle (`TEMOIN`) ; « discret » ne vaut que pour crocheter un petit lieu.
- B : volé de dos sans autre témoin = rien ; le volé ne remarque pas.
- C : le volé remarque au bout de 20 s (ancienne règle de la carte vivante), puis appelle.
- **Recommandation : A.** C'est la phrase du créateur, la plus précise sur ce point ; elle garde la leçon des jeux (l'appel du témoin se voit et laisse une fenêtre pour l'arrêter, §2 point 1) ; et le jeu discret reste possible par le crochetage des petits lieux (GD §4).
- **Réponse du créateur (07/11) : B** (« Ne s'aperçoit de rien », question posée aussi par la session des civils) : de dos et sans témoin, le vol n'est pas remarqué ; à l'arraché ou devant un témoin, il l'est tout de suite (fiche A4).

**À transmettre à Ibrahim** (par le créateur, `TASKS/SESSIONS-SYSTEME.md` « Règles ») : les ajouts de Core de la fiche T04b (section « Interfaces ») : deux champs de posture et de description, le point chaud et `bTraceurActif` au propriétaire, `OnSignalement`, `OnRapport`, `OnBalise` ; T09a envoie `OnRapport(VU_POLICIER_HUMAIN)` ; T07b répartit les IA (fiche C13) ; dans `Police.csv`, `tire_si_arme_seulement`, `jauge_mult_hors_description` (2), `etiquette_hors_description_m` (20).

## 9. Sources

Lues le 06/11/2026 par deux agents de recherche (sauf mention). « NV » = lu seulement dans un extrait de moteur de recherche, ou page bloquée. Les fils Reddit cités le sont à travers les articles qui les reprennent ([S22], [S23]).

**Jeux en monde ouvert [S]**

1. https://gta.wiki/wiki/Wanted_Level_in_GTA_V (relue le 06/11 par la session piste pour les étoiles par délit)
2. https://www.grandtheftwiki.com/Wanted_Level_in_GTA_V (relue le 06/11 au soir par la session piste : « tenter de voler un civil » et « attaquer ou tuer un civil » = 1 étoile ; braquer une supérette = 2)
3. https://charlieintel.com/gta/how-to-lower-wanted-level-fast-in-gta-5-cheat-code-hiding-locations-321316
4. https://www.gta5-mods.com/misc/dispatch-meta-cop-cars-helio-gang-car-variations
5. https://gameranx.com/updates/id/28959/article/gta-5-mod-fixes-some-of-the-things-fans-hate-the-most/
6. https://gta5mod.net/gta-5-mods/misc/crime-and-police-rebalance-enhancement-v1-402/
7. https://www.gtabase.com/articles/gta-6/gta-6-needs-to-reinvent-the-series-outdated-wanted-system
8. https://gameranx.com/updates/id/218525/article/new-video-shows-how-police-are-summoned-in-grand-theft-auto-v
9. https://www.gtplanet.net/forum/threads/do-cops-have-in-gta5.323013
10. https://gurugamer.com/pc-console/how-to-escape-the-police-in-gta-online-20240
11. https://gta.wiki/wiki/Wanted_Level_in_GTA_IV
12. https://www.gta5-mods.com/scripts/wanted-zone
13. https://thegtaplace.com/forums/topic/27707-evasion-in-five
14. https://steamcommunity.com/app/12210/discussions/0/3216031607503657879
15. https://www.svg.com/2246084/gta-6-wanted-system-explained-rockstar/
16. https://insider-gaming.com/gta-6-reactive-npcs-criminal-profiles-police/
17. https://pasqualepillitteri.it/en/news/18652/gta-6-police-remember-car-clothes-criminal-profile
18. https://www.notebookcheck.net/GTA-6-details-Red-Dead-Redemption-2-systems-taken-to-the-next-level-physical-intimacy-and-more.1418407.0.html
19. https://www.pushsquare.com/news/2026/08/im-obsessed-with-gta-6s-next-gen-wanted-system
20. https://www.rdr2.org/wiki/wanted-system/
21. https://www.gamepressure.com/red-dead-redemption-2/wanted-system/z2b7e4
22. https://www.gamepressure.com/newsroom/heres-what-players-hate-in-rdr2/zf45ea (reprend https://www.reddit.com/r/reddeadredemption/comments/ve3olg/whats_something_you_actually_hate_in_red_dead/)
23. https://www.gamingbible.com/news/red-dead-redemption-3-needs-common-sense-change-316062-20251125 (reprend https://www.reddit.com/r/reddeadredemption/comments/1p1ptcw/the_one_thing_i_genuinely_hate_about_this_game/)
24. https://www.gamepressure.com/newsroom/these-rdr2-mechanic-worked-much-better-in-first-game/z74676
25. https://www.nexusmods.com/reddeadredemption2/mods/4748 (NV)
26. https://www.pcgames.de/Watch-Dogs-Spiel-41939/Tipps/Watch-Dogs-Anrufe-bei-der-Polizei-verhindern-Video-Guide-1130588/
27. https://steamcommunity.com/app/243470/discussions/0/591764421283480179
28. https://www.gamepressure.com/watchdogs/how-to-escape-the-police/zf6324
29. https://www.ludo.guide/guide/watch-dogs/gameplay/game-features/citizen-interactions
30. https://tvtropes.org/pmwiki/pmwiki.php/VIdeoGame/WatchDogs (NV)
31. https://watchdogs.fandom.com/wiki/Heat_Level_in_Watch_Dogs_2 (NV)
32. https://watchdogs.fandom.com/wiki/Heat_Level_in_Watch_Dogs:_Legion (NV)
33. https://gamertweak.com/wanted-level-watch-dogs-legion
34. https://www.shacknews.com/article/137150/cyberpunk-2077-update-2-patch-notes
35. https://gamerguides.com/cyberpunk-2077/guide/introduction/guide-information/police-and-wanted-levels-in-cyberpunk-patch-2-0
36. https://www.purexbox.com/news/2021/03/cyberpunk_2077s_patch_1_2_will_attempt_to_fix_the_much_complained_about_police_ai
37. https://www.pcgamer.com/cyberpunk-2077-hotfix-stops-cops-from-teleporting-behind-you-during-roof-crimes (titre seulement)
38. https://gamesradar.com/cyberpunk-2077-2-0-update-whats-new (NV)
39. https://press.cdprojektred.com/news/1393/update-2-0-for-cyberpunk-2077-is-now-available
40. https://en.wikipedia.org/wiki/Sleeping_Dogs_(video_game)
41. https://mafia.wiki.gg/wiki/Operator
42. https://mafia.wiki.gg/wiki/New_Bordeaux_Police_Department
43. https://steamcommunity.com/app/360430/discussions/0/343787283769459991
44. https://www.gamepressure.com/mafia-definitive-edition/police-how-to-avoid/zad994
45. https://gameinformer.com/feature/2021/01/24/hitman-3-beginners-guide-essential-tips-to-become-a-silent-assassin
46. https://www.gamepressure.com/hitman-2/cameras-how-to-avoid/z3b908
47. https://steamcommunity.com/app/1659040/discussions/0/3792632416042380386
48. https://www.hitmanforum.com/t/hitman-iii-tweaked-master-difficulty-discussion/14760
49. https://www.pcgamer.com/cyberpunk-2077-20s-revamped-police-force-is-finally-good-enough (titre seulement)
50. https://www.grandtheftwiki.com/Armed_Robbery_in_GTA_V (lue le 06/11 au soir par la session piste : braquage de supérette, 1 étoile, puis 2 en sortant)
51. https://www.rdr2.org/wiki/bounty-system/ (lue le 06/11 au soir : rôle du témoin ; meurtre devant témoin = prime tout de suite ; aucun montant par délit publié)

**Jeux multijoueurs, scripts de serveurs, réel [M]**

1. https://raw.githubusercontent.com/Project-Sloth/ps-dispatch/main/shared/config.lua
2. https://raw.githubusercontent.com/Project-Sloth/ps-dispatch/main/client/alerts.lua
3. https://raw.githubusercontent.com/Project-Sloth/ps-dispatch/main/client/eventhandlers.lua
4. https://raw.githubusercontent.com/Project-Sloth/ps-dispatch/main/client/main.lua
5. https://docs.codesign.pro/paid-scripts/dispatch
6. https://docs.c8re.store/core-dispatch/configuration
7. https://raw.githubusercontent.com/thelindat/linden_outlawalert/main/config.lua
8. https://raw.githubusercontent.com/thelindat/linden_outlawalert/main/client/main.lua
9. https://github.com/thelindat/linden_outlawalert
10. https://raw.githubusercontent.com/qbcore-framework/qb-storerobbery/main/config.lua
11. https://raw.githubusercontent.com/qbcore-framework/qb-storerobbery/main/client.lua
12. https://raw.githubusercontent.com/qbcore-framework/qb-bankrobbery/main/cl_config.lua
13. https://raw.githubusercontent.com/qbcore-framework/qb-bankrobbery/main/sv_config.lua
14. https://rpscripts.net/car-boosting-vinscratch/
15. https://forum.cfx.re/t/paid-rahe-boosting-system-esx-qb-custom/4858796
16. https://spark-developments.gitbook.io/dev/roleplay/dispatch/config
17. https://forum.cfx.re/t/free-standalone-realistic-npc-crime-report/5288594
18. https://forum.cfx.re/t/release-esx-loffe-robbery/668033?page=3
19. https://feedback.echorp.net/p/make-boosting-more-engaging
20. https://feedback.echorp.net/p/boosting-no-beeppossibly-not-tracking
21. https://forum.gta.world/en/topic/43532-thoughts-on-police-response-times/ (NV)
22. https://steamcommunity.com/app/218620/discussions/8/1698294337780392688
23. https://steamcommunity.com/app/218620/discussions/8/135514402719919292
24. https://payday.fandom.com/wiki/Legacy_Skills (NV)
25. https://steamcommunity.com/app/1272080/discussions/0/3879344463506474555
26. https://steamcommunity.com/app/1272080/discussions/0/3879344844058141022
27. https://re-actor.net/payday-3-guide-to-loud-breaching-equipment-damage-mechanics/ (NV)
28. https://docs.sonoransoftware.com/cad/integration-plugins/erlc/emergency-calls
29. https://emergency-response-liberty-county.pages.dev/guides/complete-overview/
30. https://jailbreak.fandom.com/wiki/Police (NV)
31. https://devforum.roblox.com/t/notoriety-a-payday%C2%AE-experience-version-395/3307537 (NV)
32. https://steamcommunity.com/app/594650/discussions/8/3184614758380596572
33. https://huntshowdown.fandom.com/wiki/Game_Modes (NV)
34. https://www.ubisoft.com/en-us/game/the-division/the-division-2/news-updates/7nBxXk282sd9nKU4OfqXv4/intelligence-annex-pvp-in-the-division-2
35. https://gamerant.com/need-for-speed-unbound-police-mechanics-explained-heat-levels/
36. https://seaofthieves.wiki.gg/wiki/Emissary
37. https://www.3sisecurity.com/wp-content/uploads/2025/02/Cash_Tracker_Financial_Data_Sheet.pdf
38. https://www.plus.transformation.gouv.fr/police-nationale?print=1
39. https://questions.assemblee-nationale.fr/dyn/15/questions/QANR5L15QE40157.pdf
40. https://jailbreak.fandom.com/wiki/Arrest (NV ; même chiffre dans `TASKS/JEU-argent-sac-rangement.md` [42])
41. https://nfs.fandom.com/wiki/Bounty (NV)
42. https://www.pcgamer.com/dark-zone-guide-the-division (NV, lu dans un extrait le 07/11 : fusée d'extraction, 90 s avant l'hélicoptère)
43. https://thedivision.wiki.fextralife.com/Dark+Zone (NV, lu dans un extrait le 07/11 : chaque agent de la Dark Zone reçoit l'alerte sur son écran et sa carte)

**Dans le dépôt** : `GAME_DESIGN.md` §5, §6, §8 ; `Docs/Recherche/Chaleur-systemes-existants.md` (QG, 20/10) ; `Docs/Propositions/Chaleur-point-chaud.md` ; `TASKS/TM3-fonctions-elements.md` (TMF) ; `TASKS/JEU-argent-sac-rangement.md` (ASR) ; `TASKS/JEU-COMPLET.md` ; réponses des sessions pnj-civils, fouille, commerces, distributeurs, banque et argent-sac (06/11, rapportées dans la fiche T04b).

**Non trouvé** : la durée de l'appel d'un civil dans Payday 2 ; le délai de la première vague de police de Payday 2 ; Mad City ; les réglages publics de cd_dispatch ; le rythme exact de la prime de Need for Speed. Saints Row (2022) n'a pas été étudié.
