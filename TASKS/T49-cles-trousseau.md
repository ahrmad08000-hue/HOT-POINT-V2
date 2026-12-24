# T49 — Les clés et le trousseau

| Champ | Valeur |
| --- | --- |
| Statut | construit le 24/12 |
| Agent | Claude |
| Modèle | Opus 5.6 |
| Réseau | le serveur donne, use, saisit et tue les clés ; le client reçoit les siennes seules et demande « jeter » ou « poche sûre » |
| Dépend de | T47, T48 |

Skills utilisés : ue-actor-component-architecture, ue-networking-replication.
- **ue-actor-component-architecture** : « rien à chaque image quand un événement suffit » : le changement de serrure tourne une fois par seconde, et seulement s'il y a un vol en cours.
- **ue-networking-replication** : « `COND_OwnerOnly` pour ce qui ne regarde que son propriétaire » : les clés voyagent avec le contenu du sac, jamais chez les autres.

## (a) Méthode
- Une clé = un modèle (`Cles.csv`) + un lieu + des usages + la version de la serrure du lieu.
- Les clés vivent dans le contenu du sac, à part des emplacements : la chute, la saisie, la poche sûre et le ramassage déjà essayés servent tels quels.
- E propose la clé dès qu'on a la bonne (2 s, badge 1 s) ; l'usage est pris par le serveur au moment où ça s'ouvre.
- Un commerçant tenu en joue 6 s donne sa clé (déjà dans le jeu : il ouvrait seulement le coffre). 3 min après, il change la serrure : toutes les clés du lieu meurent.
- **X maintenu** (à pied, debout) : l'anneau. La souris choisit la clé, puis vers la droite « poche sûre » ou « jeter » ; relâcher valide.

## (b) Décisions
| Décision | Raison |
|---|---|
| Une clé ouvre les serrures de **son lieu** qui la citent, pas une seule porte | chercher la bonne clé parmi quatre du même magasin n'amuse personne |
| Le commerçant donne la clé de la serrure la plus longue qui reste | la menace doit rapporter autre chose que ce qu'il a déjà ouvert |
| Jeter = la poser par terre, dans un petit sac | on peut la passer à un équipier |
| La clé de menottes se prend avec le gilet, même geste | aucun geste de plus sur un corps ; possible aussi quand on a déjà un gilet |
| Une clé en poche sûre survit à la mort et à l'arrestation, mais meurt si la serrure de son lieu change | sinon elle annulerait la course contre la montre |
| La clé de sa voiture ne se perd jamais (R6 disait le contraire) | la fiche T49 et `Cles.csv` le disent, plus récentes ; perdre sa voiture deux fois est une punition de trop |
| Badge et manifeste quittent le sac | décision n° 14 du GDD |
| Deux clés, deux badges, clé et brouilleur : T50 | ils demandent deux serrures posées dans un lieu |
| La table des lieux disait « Bank » : devenu « Banque » | c'est ce nom que le joueur lit sur sa clé |

## (c) Preuves
- `HotPoint.T49.Regles` et `HotPoint.T49.Reseau` (serveur dédié, 2 clients, 100 ms, 1 % ; réseau vert 3 fois sur 3) : la clé ouvre en 2,1 s et perd un passage ; l'autre joueur ne reçoit pas le trousseau ; serrure changée pendant qu'il tourne, la porte reste fermée ; clé jetée puis ramassée entière ; arrêté, badge saisi et serrure changée ; poche sûre gardée ; 5e clé refusée ; à 172 s la clé volée sert, à 3 min elle est morte ; niveau 3 garde tout à la mort, niveau 4 non ; un client ne peut pas jeter une clé qu'il n'a pas.
- `HotPoint.L02.Menottes` (avec la clé : 2 s) et `HotPoint.L02.Armure` (la clé vient avec le gilet), complétés.
- Le commerçant : dans l'essai de menace de la supérette (`S13`), le journal montre « reçoit CLE_PORTE ».
- Voisins verts : L02, T06a, T06s, T08a, T30, T31, T48, T65, S13, TL1, Revue ; `verifier_acces.py` 0 erreur.
- Vraie ville (`Tools/joueur/controle_cles.py`, `Saved/Claude/TJ1/t49`) : « Clé (2 s) » lu à la banque, à la supérette et au bar-tabac ; l'anneau ouvert, 4 clés. Images 1 et 3 regardées.

## (d) Pas fait, pas vérifié
- X maintenu et la souris : jamais essayés à la main (l'anneau vu à l'écran a été ouvert par une commande d'essai).
- Le civil qui trouve un porteur tué (60 s) : codé, sans essai.
- Le badge du coffre de la banque qui va au trousseau : la règle est essayée, pas le geste entier.
- Les autres porteurs et les cachettes : T51. Le tableau à clés de la planque : plus tard.
- Si le gilet du policier a déjà été pris, on ne peut plus lui prendre la clé.
