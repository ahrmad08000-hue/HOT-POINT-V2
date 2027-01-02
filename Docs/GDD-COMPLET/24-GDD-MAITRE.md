# POINT CHAUD — GDD maître

**Direction du 02/01/2027 donnée par Ahrmad dans la conversation de travail.** Texte initial de Claude (01/01), révision par Codex dans ce même fichier. Les instructions du 2 janvier priment sur les règles antérieures. Les seuils marqués « essai » sont des réglages proposés et restent à mesurer. Le GDD décrit la cible. Le [journal de contrôle](../../TASKS/VILLE59.md) distingue les fonctions vérifiées des travaux en cours.

## 1. La promesse

**Braque, fuis, trahis. Ou traque, prouve, enferme. La ville se souvient de toi.**
Dans Ville-Neuve, dix voleurs affrontent cinq policiers. Une ville reste ouverte pendant 59 minutes. Les arrivées et les départs se font en cours de partie.

**Que des vrais joueurs** (créateur, 02/01). Seuls des joueurs poursuivent les joueurs voleurs. Aucune IA ne remplit une place vide ni ne vient en renfort : ni policier à pied ou en voiture, ni garde de police posté, ni SWAT, ni militaire, ni remplaçant d'un joueur parti. Les **bots** ne servent qu'à **simuler des joueurs pendant les essais**. Les civils, la circulation et les vigiles des commerces restent : ils font la ville, pas l'équipe adverse. Conséquence acceptée : sans policier joueur dans la ville, personne ne poursuit ; la recherche de ville envoie donc le voleur là où il y a le plus de policiers (§3).

| Pilier | Niveau visé |
|---|---|
| Tirer | nerveux et précis comme *Call of Duty* |
| Conduire | vitesse et poursuites comme *Forza Horizon* et *Need for Speed* |
| Vivre la ville | réactive et finie comme *GTA V*, sur 1,5 km², style coloré |
| Ruser | coups bas, bluff, revanche : le sel des joueurs toxiques |

## 2. Autocritique de l'ancien plan

| Problème | Ma réponse |
|---|---|
| Voleur mort = spectateur, parfois 40 min | retour au QG dès la mort confirmée (§5) |
| Tir mou face à la police | dégâts relevés (§9) |
| Arrestation = écran d'attente | prison jouable, évasion (§5) |
| La police attend les alarmes | le Dossier : elle enquête (§6) |
| SWAT et armée = la police gagne de plus en plus | les voleurs montent aussi (§8) |
| 20 mécaniques + 212 objets d'un coup | ordre en 3 vagues (§15) |
| 14 joueurs jamais tenus | cible de 15 joueurs humains, charge à mesurer |

## 3. Une ville de 59 minutes

**Multijoueur exclusivement.** Le joueur prépare son équipement et son apparence au QG. Il choisit son camp puis cherche une ville. Le jeu ne propose ni partie solo ni hébergement par un joueur. Les serveurs restent hors ligne pendant le développement. Le titre et le QG doivent fonctionner dans cet état. La silhouette, la tenue et le visage validés au QG doivent rester les mêmes en ville.

Le voleur cherche la ville qui compte le plus de policiers en service. Le policier cherche celle qui compte le plus de voleurs en jeu. Parmi les villes éligibles à égalité, préférer celle qui laisse le plus de temps. Ne compter ni les civils ni les bots d'essai parmi les adversaires en activité. Une place indisponible ou réservée ne peut être vendue comme libre. Chaque joueur de la police garde sa place après son service, même en civil. La population simultanée reste limitée à 10 voleurs et 5 participants du côté police.

| Horloge de ville | Règle |
|---|---|
| 00:00 à 48:59 inclus | Les nouveaux joueurs peuvent entrer dans leur camp sous réserve de place. |
| 08:00 | Ouverture de la phase des gros coups. |
| 20:00 | Renforts en alerte. La prime d’extraction de 25 % reste distincte du bonus de fouille. |
| 49:00 | Les dix dernières minutes commencent. Plus de nouvel entrant. Une reconnexion pendant les 120 secondes de réservation conserve le service et le temps de présence acquis. |
| 52:30 puis 53:00 | Avertissement puis dernier appel du passeur. |
| 56:00 puis 58:00 | Annonce « dernière chance » puis dernière navette. Premier passage à 04:00 puis toutes les trois minutes. |
| 59:00 | Bilan. Le butin resté en ville est perdu. Égalité en faveur de la police. |
| 60:00 | Fin de l’écran de bilan. |

Les horaires intermédiaires sont des réglages d’essai. La ville continue si le dernier voleur sort et que des policiers restent. Un serveur vide sans place réservée peut recycler la ville.

**Fouille.** Le bonus personnel augmente avec le temps réellement passé en ville. Essai de +1 % relatif par minute, jusqu’à +50 %. Un objet à 10 % atteint 15 %. Ce bonus vise les armes et objets à 25 % de chance de base ou moins. Une arrivée à la minute 45 démarre à zéro. Une absence ne rapporte rien. Ni les pièces, ni les munitions, ni le contenu déjà révélé ne sont relancés.

## 4. Les deux camps

**Voleurs** : voler, grossir leur **Mise**, sortir avec. Entre eux, tout est permis.
**Police** : arrêter, prouver, saisir. Tirer seulement sur un voleur « armé ». Une arrestation rapporte 3 fois plus qu'un mort.

**La Mise** : chaque lieu vidé sans sortir multiplie le sac (×1 → ×2). Arrêté ou mort = perdu.

## 5. Personne ne regarde

### Arrestation
1. Plaquer, menotter : 30 s sur place. Un complice peut libérer.
2. Au bout de ce temps, le voleur est **téléporté automatiquement en cellule**. Prime normale.
3. En cellule (3 minutes), il sort :
   - **en payant une grosse somme** (caution, voir ci-dessous) ;
   - **grâce à un joueur** qui force la grille (casser le commissariat est un coup à part entière) ;
   - **en crochetant** la serrure sans bruit, entre deux rondes.
4. Personne ne vient et il ne paie pas : il perd son sac et sort au bout de 3 minutes, « fiché » (plus vite reconnu).

**Caution** (réglages d'essai, décidés le 02/01) : **750 $ d'argent sale** déjà en banque (environ deux parties d'un voleur moyen, T102), **doublée** à chaque nouvelle caution dans la même ville (1 500, 3 000) ; possible après 30 s en cellule. Il sort à une planque, sans être fiché. Le policier qui l'a arrêté touche 25 %, le reste disparaît. Pourquoi : un joueur riche ne doit pas rendre l'arrestation sans effet ; le policier garde sa prime et gagne un supplément ; le butin de la partie en cours ne paie pas la sortie.

### Mort et neutralisation

- **Voleur** — une fois la mort confirmée, retour au QG et libération de la place. Pas de mode spectateur ni de nouvelle entrée dans la même manche. Un joueur à terre peut encore être secouru avant la mort.
- **Policier** — pas de mort. Une neutralisation interrompt l’action. Essai de relève automatique après 10 secondes. Le temps de service continue à courir.
- **Civil** — après son service, le joueur reste en ville sans pouvoir de police. Il ne peut pas tirer. Les coups ne peuvent lui enlever plus de 90 % de sa santé maximale. Quatre secondes sans nouveau coup déclenchent la récupération. Essai de récupération complète immédiate au terme du délai.

## 6. Le Dossier (la police enquête)

Pour chaque voleur, 5 preuves séparées : **visage, tenue, voiture, arme, complices**. Icônes visibles par le voleur.
- 1 preuve : zone large. 3 : reconnu de loin. 5 : **mandat** (prime doublée).
- Effacer : masque, changer de tenue, repeindre, jeter l'arme, se séparer.
- **Coup spécial** : cambrioler le commissariat pour brûler son dossier.
- La police gagne des points en **ajoutant** des preuves, même sans arrestation.

## 7. La ville se souvient

Chaque quartier (6) a une **confiance**, remise à zéro à chaque partie.

| Le camp fait | Le quartier répond |
|---|---|
| Voleur frappe ou tire sur des civils | ils appellent 2 fois plus vite |
| Voleur jette des billets (« Robin des bois ») | ils cachent, mentent à la police, ouvrent des portes |
| Policier fait une bavure | faux renseignements, rue bloquée |
| Policier protège un civil | ils montrent où le voleur est parti |

Les joueurs « terreur » et « héros du peuple » ont chacun leur chemin.

## 8. L'escalade miroir

### Service de police

Le temps de service commence à l’entrée effective en ville. Le premier service de patrouille est gratuit. À expiration, le joueur devient civil. Seule la borne du commissariat permet de reprendre du service, après suffisamment d’arrestations confirmées. La fin de la ville interrompt tout service en cours. Aucun temps civil ne compte pour la solde.

| Fonction | Durée maximale | Arrestations consommées pour reprendre, en essai | Protection supplémentaire en essai |
|---|---|---|---|
| Patrouille | 30 min | 2 | Aucune |
| SWAT | 15 min | 3 | 15 % de dégâts absorbés |
| Militaire | 5 min | 4 | 30 % de dégâts absorbés |

Les arrestations sont individuelles. Un agent reçoit au plus un crédit par arrestation confirmée à laquelle il participe. Les crédits restants se conservent jusqu’au bilan. Pas de cumul de services. Les pouvoirs spécialisés, le bouclier et le matériel d’assaut restent à éprouver.

### Voleurs (la réponse)

| Rang | Condition d'équipe | Gagne |
|---|---|---|
| Voleur | départ | discrétion, escalade |
| Professionnel | 2 gros coups **sortis** | brouilleur 20 s (cache les icônes) |
| Caïd | 4 gros coups sortis, ou la police a l'armée | grenade anti-blindage, gilet maison +70 |

Règles : une arrestation compte à **l'entrée en cellule** (même si le voleur s'évade ensuite), une fois par policier présent ; compté par le serveur ; changer ne rend ni vie ni santé ; l'armée jouable n'est **pas** invincible ; pas de dégâts par balle en plus ; rien à acheter avec de l'argent réel.
Contres : plaquer un bouclier par derrière le fait tomber ; l'armée est lente, bruyante, et lâche des plaques à terre.

## 9. Le tir (niveau Call of Duty)

| Arme | Dégâts (avant) | Temps pour tuer sans gilet |
|---|---|---|
| « Furet 9 » pistolet | 34 (12) | 0,6 s |
| « Taureau » lourd | 55 (30) | 0,8 s |
| « Guêpe » mitraillette | 20 (7) | 0,4 s |
| « Corsaire » fusil d'assaut | 25 (10) | 0,33 s |
| « Marteau » mitrailleuse | 22 (9) | 0,33 s |
| « Bélier » pompe | 8×14 (8×7) | 1 tir de près |
| « Faucon » précision | 80 (55) | tête 1 tir, corps 2 |

**Déplacement à pied** (02/01/2027) — Marche à 3,25 m/s et course à 6,60 m/s hors charge, fatigue ou blessure. Accélération au sol de 20 m/s². Saut d’environ 90 cm sur terrain plat, avec une impulsion de 420 cm/s. Les obstacles hauts relèvent du franchissement. Les valeurs de [Joueur.csv](../../Data/Joueur.csv) et de la table embarquée doivent rester identiques.

**Ressenti obligatoire** : visée en 0,2 s, course puis tir en 0,15 s, glissade, franchissement, recul propre à chaque arme, marque et son de touche, son d'arme différent dedans et dehors, caméra de la mort (3 s), atelier d'accessoires (déjà construit).
**Contre le « tout tirer »** : la police ne tire que sur un « armé » ; un mort vaut moins qu'une arrestation ; chaque tir ajoute au Dossier.
**Test** : 10 duels notés sur 20 par Ahrmad, réseau à 100 ms.

## 10. La conduite (Forza et Need for Speed)

**Décision du 02/01/2027.** Poursuite arcade avec des virages progressifs, une glisse volontaire et une caméra libre. Les références guident la sensation de vitesse et la lisibilité des poursuites.

- **Virage** — En conduite normale, conserver de l’adhérence pour accélérer sans faire pivoter le châssis plus vite que sa trajectoire. Les voitures gardent leurs différences de poids, de puissance et de transmission. À vitesse élevée, la course du stick est répartie sur le braquage disponible. Un grand coup de volant accélère la mise en virage. Le frein principal coupe immédiatement la poussée et le turbo, même si les gaz restent appuyés. Garder le frein enfoncé au-delà de 10 % à très faible vitesse, gaz relâchés, demande la marche arrière.
- **Manette** — Dans « Conduite et compteur », régler la zone morte du stick gauche à 5, 12 ou 20 % et celle des deux gâchettes à 0, 3 ou 10 %. Valeurs par défaut de 12 et 3 %. Ces réglages locaux n’affectent ni le clavier ni la marche à pied.
- **Drift** — Braquer et tirer le frein à main (Espace). En propulsion et intégrale, maintenir les gaz pour garder la dérive. Contre-braquer ou lever le pied pour la refermer. Une traction revient en ligne plus tôt. Le frein principal et la relance au turbo permettent de sortir de la dérive.
- **Turbo** — Maj gauche avec l’accélérateur. La pression monte en 0,25 s et la poussée supplémentaire diminue à grande vitesse. La pointe de la fiche reste la limite. Une jauge pleine donne cinq secondes de poussée si les conditions restent réunies. Recharge de base en dix secondes. Pendant une dérive volontaire suffisamment inclinée, le compteur indique « DÉRIVE +… % ». Seul le supplément effectivement ajouté à la réserve est affiché. Il faut au moins deux roues en appui. Une jauge déjà pleine ne rapporte rien.
- **Vue conducteur** — Suivi arrière au départ. Souris ou stick droit pour tourner librement à 360°, y compris à l’arrêt. La vue garde son orientation quand la voiture tourne. Molette pour régler la distance. Clic molette ou pression du stick droit pour retrouver le suivi et le recul initial. La caméra garde l’horizon horizontal. Elle se rapproche immédiatement devant un obstacle et reprend progressivement sa distance quand le passage se dégage.
- **Coupure réseau** — Après 0,5 s sans commande distante reçue, le serveur relâche les commandes de conduite. La place reste réservée 120 s pendant la partie, même si les nouvelles entrées sont fermées. Le bonus de présence reste suspendu pendant l’absence. Le temps de service de la police continue de s’écouler.

[Comparaison des références de course et mesures dans Point Chaud](../../TASKS/CONDUITE-COMPARATIF.md)

Autres objectifs de conduite et de poursuite à valider séparément :
- **Vitesse ressentie** : champ de vision qui s'ouvre, caméra qui vibre, vent, fumée des pneus.
- **Turbo gagné au risque** — Dérive et réception de saut prises en charge. Frôlements et contresens restent à étudier en circulation.
- **Poursuite** : police qui pousse l'arrière pour faire tourner, herse, barrage ; le voleur a fumée et huile.
- **Chaleur** : plus elle monte, plus les voitures de police sont fortes.
- **Casse visible** : phares, vitres, pneu crevé, fumée, « moteur cassé ».
- **Nuit et pluie** : phares utiles ; on peut les éteindre pour disparaître.
- **Garage** : réglages et style payés en argent du jeu.
- **Moment signature** : saut au ralenti pour soi seul si la police suit (0,8 s, sans freiner le serveur).

## 11. Lieux et grands coups

13 lieux, du petit (supérette) au maximum (banque centrale, musée). Chacun a **une route sûre et une route risquée (gain ×3)**.
**Otages** : à la banque, la police négocie (voiture, temps, argent) en voix de proximité. Entrer en force avec otages = risque de bavure. Bluff garanti.

## 12. Toxiques et joueurs plaisir

**Dans le jeu, on peut être méchant** : trahir, voler le sac d'un allié, mettre une **prime** sur un rival, laisser une **carte de visite** sur le lieu (la police la ramasse), klaxonner, provoquer.
**La police aussi** : photo d'identité de l'arrêté affichée au commissariat jusqu'à sa prochaine sortie réussie.
**Rivalité** : qui t'a arrêté devient ton rival ; le battre rapporte un bonus. Simple compteur entre vrais joueurs (le système « Némésis » de Warner est breveté : ne pas l'imiter, à faire vérifier).
**Le Journal du soir** : au bilan, un faux journal avec 3 photos de la partie et des titres drôles. À partager.
**Limites** : jamais contre la personne (origine, religion, physique) ; couper la voix en 1 touche, bloquer, signaler ; dessins prédéfinis seulement.
**Hypothèse secondaire après disponibilité et densité adverse** : les joueurs agressifs se retrouvent plus souvent entre eux (comme *Arc Raiders*), sans mur.

## 13. Progression et économie

**Ventes en ville.** Les véhicules de police et les armes de police hors kit de base s’achètent au commissariat, selon le grade. Les véhicules des voleurs s’achètent uniquement à la concession du Port, sur le parvis du bâtiment BAT_0993. Le QG permet de consulter les prix et de sélectionner les biens déjà possédés. Le serveur vérifie la présence au bon comptoir, le camp, le niveau et le solde avant tout débit. Le kit gratuit reste disponible. Les différences de performances entre véhicules de service et civils restent à chronométrer.


- Un profil, deux carrières (voleur, police). Police au niveau 12, ou 5 par l'examen.
- Compétences = **nouvelles options**, pas plus de force.
- Argent sale et propre ; kit de base gratuit ; chaque objet a un prix, une rareté, une utilité (documents 19 à 21).
- Aucun avantage contre argent réel.
- Les unités et rangs de partie ne touchent ni XP ni argent.

## 14. « Qualité GTA V » : comment on la mesure

Honnêtement : GTA V, c'est des centaines de personnes et des années. On ne copie pas sa taille, on copie sa **finition** sur 1,5 km².
1. 60 images/s au réglage choisi (DLSS ou équivalent).
2. Chaque porte visible des 13 lieux s'ouvre.
3. Les civils réagissent : fuient, filment, appellent, mentent.
4. Chaque quartier a sa lumière et son son.
5. Aucun objet provisoire à l'écran.
6. Chaque action a une réponse image et son en moins de 0,1 s.

## 15. Les 20 mécaniques (aucune supprimée)

| Vague | Mécaniques (détail : document 22) |
|---|---|
| **V1, le cœur** | bonne porte, La Mise, danger annoncé, geste net (crochetage, recharge, plaquage), bouclage (de 20 à 27 min), dernier mètre, lois de la ville (feu, eau, verre) |
| **V2, les choix** | atouts, mélanges, contres (fondus dans l'escalade), coup de pouce, clac du coffre, passages, grappin |
| **V3, la maîtrise** | combo, sang-froid, valise noire, reprise, fantôme, souffle |

## 16. Ordre de construction

1. Tir : dégâts, ressenti, 10 duels notés.
2. Conduite : couches, poursuite police.
3. Arrestation : cellule, évasion, caution, retour du voleur mort au QG.
4. Dossier, puis escalade miroir.
5. Après accord pour héberger, partie complète à deux PC puis charge à quinze joueurs.
6. Ville qui se souvient, otages, Journal du soir.
7. Vagues 2 et 3.

Une étape n'est finie que jouée et notée.

## 17. Réglages à surveiller

| Mesure | Cible |
|---|---|
| Parties gagnées par chaque camp | 45 à 55 % |
| Temps sans jouer | 90 s au plus |
| SWAT débloqué | 1 partie sur 2 |
| Armée débloquée | moins de 1 sur 6 |
| Évasion réussie | 1 partie sur 3 |

## 18. Historique du 1er janvier, remplacé par les décisions du 2 janvier

| Avant | Maintenant | Pourquoi |
|---|---|---|
| 45 min | 30 min | moins d'attente, plus de « encore une » |
| 14 joueurs d'abord | 8 d'abord | 14 jamais tenu |
| menotté 90 s, ni fourgon ni prison | 30 s puis cellule | ta demande « prison », et du jeu |
| voleur mort = spectateur | retour en 90 s | personne ne regarde |
| dégâts bas | dégâts relevés | niveau Call of Duty |
| armée à 5 arrestations | 5 d'équipe + SWAT | 5 à soi : presque impossible |
| annonces « SWAT » à heure fixe | « renforts en alerte » | le SWAT peut venir tôt |
| cellule : balancer un complice | retiré | demande du créateur |
| arrêté : le policier choisit envoi direct ou convoi | téléporté automatiquement en cellule ; sortie en payant une grosse somme ou grâce à un joueur | demande du créateur |
| places vides et renforts tenus par des policiers IA ; militaires IA à 56:00 ; convoi de police | que de vrais joueurs ; bots pour les essais seulement ; convoi retiré | demande du créateur |

## 19. Risques

1. **Trop gros pour 2 personnes** : finir V1 avant le reste.
2. **Tir rapide** : les arrestations peuvent disparaître. Mesurer.
3. **Cellule** : beaucoup de réseau à tester.
4. **Rien n'a été joué à 2 PC.**

## 20. Jeux regardés

| Jeu | Ce qu'on prend |
|---|---|
| Call of Duty | tir, glissade, accessoires, caméra de mort |
| Forza Horizon | sensation de vitesse, garage |
| Need for Speed | poursuites et chaleur |
| GTA V et VI | ville réactive ; preuves séparées (visage, tenue, voiture) |
| Hunt: Showdown | sortir avec le butin, la tension |
| Arc Raiders | matchmaking selon le style |
| Payday 2 | coups à plusieurs routes, otages |
| Rainbow Six Siege | brèche, bouclier, négociation |
| Dead by Daylight | être pris reste du jeu |
| Sea of Thieves | trahison et prison du navire |
| Red Dead Redemption 2 | la réputation change les gens |
| Battlefield | géant pour équilibrer le camp qui perd |
