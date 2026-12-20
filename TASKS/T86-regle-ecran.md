# T86 — Règle d'écran : le monde d'abord

| Champ | Valeur |
| --- | --- |
| Statut | construite et mesurée (20/12) ; l'agrément se note à la porte 1 |
| Agent | Claude |
| Modèle | Opus 5.5 |
| Réseau | aucun : chaque écran décide de ce qu'il montre ; rien de nouveau n'est envoyé |
| Branche | `agent/claude/T86-regle-ecran` |
| Dépend de | — |
| Budget prévu | aucun |

L'écran se vide quand rien ne se passe. Ce qui change ou devient dangereux s'allume. **TAB maintenu montre tout.**

Skills utilisés : ue-ui-umg-slate.
- **ue-ui-umg-slate** — le dessin ne calcule rien : `FHotPointEcranRegles` tient les opacités, l'écran les applique ; l'essai peut donc tourner sans image.

## (a) Ce qui existe

- `Data/Interface/RegleEcran.csv` : tous les chiffres (opacités, durées, limites).
- `Source/HotPoint/UI/HotPointEcranRegles.*` : opacité de chaque bloc et message unique.
- `HotPointInterfaceJeu` : dessine avec ces opacités. Touche **Consulter** : TAB.
- Console d'essai : `HotPoint.Interface.Consulter 1`. Photos : `Tools/joueur/controle_ecran_propre.py`.

| Bloc | Au repos | S'allume |
|---|---|---|
| Vie, bouclier | 35 % | 4 s s'ils changent, 8 s en combat, toujours sous 50 % |
| Endurance | effacée (déjà fait) | quand elle sert |
| Munitions | toujours, arme en main | — |
| Cases d'armes, quartier | effacés | 4 s au changement |
| Viseur | effacé sans arme | arme en main |
| Boussole, mini-carte | 50 % ; 15 % après 3 s immobile | restent à 50 % quand on est recherché |
| Chaleur | effacée à 0 | dès 1 |
| Recherchés (police) | effacé à 0, sinon 35 % | 4 s au changement |
| Heure, camps, balance, vies | effacés | 4 s à chaque acte ou vie perdue |
| Fil du central, renfort, « trahi par » | effacés | leur message, puis TAB |

**Message unique** : en haut au centre, une ligne, 4 s au plus. Dernière vie, alarme et repérage passent devant ; puis les annonces ; puis le central (seul le plus frais attend).

## (b) Trous du GDD, décidés ici

| Trou | Décision | Raison |
|---|---|---|
| « Pas de minuterie permanente », mais la montre et le téléphone n'existent pas encore | TAB maintenu, jusqu'à T87 à T89 | sinon le joueur perd l'heure ; regarder doit rester un geste |
| Durée du « combat » non écrite | 8 s après un tir, une touche ou une blessure | le temps d'un échange |
| Points chauds et médecins sur une carte pâle | restent nets | une carte qui cache le danger ne sert à rien |
| Message grave pendant un message ordinaire | coupe après 1,5 s | le temps de lire un mot, sans clignoter |
| Messages en trop | 3 en attente, le moins important est jeté | une alerte vieille de 20 s trompe |

La partie « s'estompent à l'arrêt » de **T89** est faite ici ; il reste à T89 la carte papier.

## (c) Preuves

Part de l'image couverte, comptée pixel par pixel (`HotPoint.T86.Couverture`) :

| Scène | 16:9 | 21:9 | Limite |
|---|---|---|---|
| Calme | 3,0 % | 2,2 % | 10 % |
| Au volant (compteur ajouté) | 4,1 % | 2,6 % | 10 % |
| Combat | 5,7 % | 4,2 % | 18 % |
| Fuite, 3 sorties ouvertes | 8,3 % | 6,1 % | 18 % |
| *Avant T86, calme* | *6,5 %* | *4,8 %* | — |

- `HotPoint.T86.Regles`, `.Messages`, `.Couverture` verts ; 36 voisins verts, dont la partie en réseau (`TR1.Partie.Reseau`).
- Première mesure **fausse** (1,1 % au calme) : la mini-carte n'était pas dessinée dans l'essai. Vu sur l'image, corrigé par un disque de même taille.
- Photos du vrai jeu regardées, en 16:9 et en écran large : repos, TAB, combat, vie basse.
- **L'essai de couverture demande une carte graphique** : `Tools\lancer_tests.ps1 -Filtre HotPoint.T86 -Dossier … -Editeur -Plus "-RenderOffscreen"`. Sans elle, il avertit « non mesurée ».
- **Pas vérifié** : un message photographié dans le vrai jeu (vu seulement dans l'image d'essai) ; la vue au volant en photo ; les écrans du policier.
- **Reste à faire** : TAB n'est pas dans la page Touches du menu (ses lignes sont fixées dans l'asset du pack, `Tools/joueur/menus_11_ecrans.py`) ; on ne peut donc pas encore la changer.
