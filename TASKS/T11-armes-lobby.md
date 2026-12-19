# T11 — Les cinq armes en main et le personnage du lobby (19/12)

Demande du créateur (« Termine-les ») : finir les cinq armes marquées « BIENTÔT » et relier son personnage au lobby et à la ville. Suite de `TL3-lobby.md`.

Skills utilisés : fps-shooter, ue-networking.
- **fps-shooter** — une arme est une ligne de données, jamais une exception dans le code : `Data/Armes_Mains.csv` ; temps pour abattre calculé pour chaque arme (tableau plus bas) ; sensibilité réduite avec la lunette.
- **ue-networking** — le serveur décide et on réplique un état, pas un évènement : `ArmePrincipaleFPS` (`HotPointJoueurFPS`), tenue vérifiée par `ServeurAppliquer` ; preuve sur serveur dédié avec 100 ms et 1 % de pertes.

## (a) Ce qui existe maintenant

| Arme | Où | Visée | Particularité |
|---|---|---|---|
| Pistolet lourd « Taureau » | case 1 | organes de visée | tenu comme une arme de poing |
| Mitraillette « Guêpe » | case 1 | organes de visée | rafale |
| Fusil à pompe « Bélier » | case 1 | organes de visée | 8 plombs |
| Fusil de précision « Faucon » | case 1 | lunette plein écran | l'arme se cache quand on regarde dedans |
| Mitrailleuse « Marteau » | case 1 | organes de visée | 100 balles, porteur ralenti à 70 % |

- Elles se vendent, s'équipent, se tiennent, tirent, se rechargent et se voient chez les autres joueurs. Une arme sans ligne dans `Armes_Mains.csv` resterait « bientôt ».
- En ville, la case 1 disparaît si on n'a pas d'arme principale, et montre un pistolet si c'est le Taureau.
- **Lobby** : le personnage est en 3D sur la page JOUER (toute l'équipe, avec l'arme dans le dos) ; nouvel onglet **PERSONNAGE** : tenue, peau, cheveux, barbe, couleur, carrure, au hasard, rotation, et « LES TÉMOINS » (ce qu'un témoin dira de toi). Même personnage en ville, chez soi et chez les autres.

## (b) Temps pour abattre un joueur sans gilet (100 points, toutes les balles au corps, sans perte de distance)

| Arme | Dégâts | Coups/s | Balles | Temps | Portée |
|---|---|---|---|---|---|
| Pistolet | 12 | 3,33 | 9 | 2,4 s | 40 m |
| Taureau | 30 | 1,25 | 4 | 2,4 s | 45 m |
| Guêpe | 7 | 10 | 15 | 1,4 s | 25 m |
| Bélier | 7 × 8 | 1,1 | 2 | 0,9 s | 20 m |
| Corsaire | 10 | 9 | 10 | 1,0 s | 60 m |
| Faucon | 55 | 0,7 | 2 | 1,4 s | 150 m |
| Marteau | 9 | 12 | 12 | 0,9 s | 50 m |

Aucun chiffre de `Data/Armes.csv` n'a été changé. Le Taureau n'abat pas plus vite que le pistolet gratuit : il gagne au premier coup (30 d'un coup) et contre un gilet ; à revoir si le créateur le trouve inutile.

## (c) Décisions

| Décision | Comment un malin en abuse | Ce que vit le perdant | Identité du jeu |
|---|---|---|---|
| Une seule arme principale + le pistolet toujours | pas de combinaison fusil à pompe + fusil de précision | il sait à quoi s'attendre en face | on choisit son rôle avant le braquage (*Payday 2*, *Hunt*) |
| Le Taureau prend la case principale | pas deux armes puissantes | — | choix assumé, léger et discret |
| Le personnage ne change qu'au lobby | impossible de se déguiser en pleine fuite pour casser un signalement | la police peut se fier au signalement | les témoins comptent |
| Une tenue par camp ; uniforme réservé à la police, vérifié par le serveur | pas de voleur en uniforme | — | on reconnaît la police de loin |
| Enregistrement automatique, pas de bouton | — | rien n'est perdu par oubli | — |
| Armes prêtées pour son essai (`HotPoint.Lobby.ArmesOuvertes 1` dans `Tools/Jouer.bat`) | éteint par défaut ; à retirer du lanceur après ses notes | — | il peut tout noter sans acheter |

## (d) Défauts trouvés aux essais et corrigés

- Personnages brun-gris au lobby : la brume de la ville entrait dans l'image. Le moteur remet les options de la caméra à zéro à son enregistrement ; il faut passer par `SetShowFlagSettings`.
- Le jeu plantait 60 s après la fermeture : deux commandes d'essai portaient le même nom (`HotPoint.Armes.Donner`). La nouvelle s'appelle `HotPoint.ArmesMains.Donner`.
- Au clavier, Entrée ouvrait PERSONNAGE au lieu de lancer : une souris immobile reprenait la main à chaque image. On ne la suit plus que si elle bouge ; revenir sur JOUER tient LANCER LA PARTIE.
- Une arme prêtée comptait dans la valeur emportée et pouvait être refusée.
- Mire de la mitrailleuse trop haute ; lunette dessinée par-dessus l'interface ; dessin de la case 1 caché par son fond.
- Les essais n'écrivent plus jamais dans le personnage enregistré du créateur (`-ProfilPersonnage=essai_…`).
- `PointsArme.csv` : toutes les armes ont une place où se ranger (ancien essai rouge `HotPoint.TP1.Donnees.Armes`).

## (e) Preuves

- Essais automatiques `T11`, `TL1`, `TL3`, `TP1`, `TR1` : 99 verts sur 99.
- Réseau, serveur dédié, 2 joueurs, 100 ms, 1 % de pertes : les cinq armes, 36 balles jugées par le serveur, 36 acceptées, 0 refus, chacun voit l'arme de l'autre (`Saved/Claude/TJ1/t11_reseau`) ; fusil et pistolet d'origine, 0 refus (`t11_fps`) ; lobby à deux : chacun voit la tenue de l'autre, mitraillette achetée, emportée, perdue ; uniforme refusé à un voleur (`t11_lobby_reseau`).
- Seul : les cinq armes, images regardées, visée alignée à 0,000 cm (`t11_armes`) ; vrai lanceur, titre → lobby → ville au clavier (`t11_seul`) ; fermeture propre (code 0).

## (f) Pas vérifié

- La sensation : recul, son et lunette à la main. Rien n'est « fini » avant les notes du créateur.
- Personne n'a été touché dans ces essais réseau : les dégâts des cinq armes sur un vrai joueur en face restent à essayer.
- Équipes de 3 et 4 au lobby ; souris et manette à la main.
- Icônes du marché : la mitraillette et la mitrailleuse ont encore le dessin du fusil.

## (g) Reprise

- Armes seul : `.\Tools\joueur\controle.ps1 -Script controle_armes_mains -Dossier <nom>` ; réseau : `.\Tools\joueur\essai_serveur_dedie.ps1 -Deroule armes -Dossier <nom>`.
- Lobby en images : `controle_lobby_t11` ; lampes : `controle_lampes_t11` (`HotPoint.Lobby.Lampes face/remplissage/orange/bleu`) ; fermeture : `controle_fermeture` (code 0 attendu).
