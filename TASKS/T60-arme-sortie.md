# T60 — Arme sortie = menace locale

| Champ | Valeur |
| --- | --- |
| Statut | construit le 24/12 |
| Agent | Claude |
| Modèle | Opus 5.6 |
| Réseau | le serveur seul regarde qui a une arme en main et qui la voit ; le policier adverse ne reçoit aucune position |
| Dépend de | T47, T48, T49 |
| Règle | `Docs/GDD-COMPLET/11` §2 (validée le 19/12) |

Skills utilisés : ue-ai-navigation, ue-networking-replication.
- **ue-ai-navigation** : « pas de regard à chaque image, et les tests bon marché avant le tracé » : chaque passant regarde deux fois par seconde ; distance, puis angle, puis seulement le tracé (`HotPointCivilIA.cpp`, `VerifierArmeVue`).
- **ue-networking-replication** : « `COND_OwnerOnly` pour ce qui ne regarde que son propriétaire » : l'avertissement « ton arme se voit » ne part qu'à son joueur ; rien de neuf n'est envoyé aux autres.

## (a) Méthode
- `UHotPointArmeSortie` (serveur, deux fois par seconde) tient la liste des voleurs à pied, arme à feu en main. Dehors ou filmé : recherché, sans chaleur, sans signalement.
- Les yeux : passant (15 m, devant lui, sans mur), caméra (`CAMERA_LIEU`, « arme visible »), vigile (sommation), policier (déjà dans la piste).
- Tous les chiffres : `Data/PisteReglages.csv` (`arme_*`).

## Problèmes trouvés et réparés
1. **La règle ne marchait qu'avec l'ancien joueur** : avec le joueur actuel, sortir une arme ne faisait rien.
2. **L'appel d'un témoin n'arrivait nulle part** : le passant téléphonait 15 s, puis personne n'écoutait. Branché sur la piste. Vaut aussi pour les coups de feu et les vols vus.
3. **Un voleur commençait la partie arme en main** : il aurait été recherché dès la première seconde. Il commence les mains vides ; 1 ou 2 sort l'arme.
4. **Un policier joueur ne signalait pas un recherché sans chaleur** (arme ou butin visible). Il le signale.
5. **L'alarme silencieuse de la banque prévenait le voleur** (elle partait comme une alarme sonore). Elle est muette pour lui.
6. **Le vigile tirait à vue** sur toute arme en main, même baissée.
7. **18 lieux ont un bouton d'alarme muet** (supérettes, bars, armureries, bijouterie…) mais le voleur était prévenu comme si elle sonnait. La police reçoit maintenant une alarme silencieuse.
8. **Le salon mettait le fusil en main au départ** (vu seulement en vraie ville) : un voleur part mains vides, arme sur lui.
9. **Lever son arme faisait fuir la victime avant qu'on la vise** : braquer un passant devenait presque impossible. Une seconde pour choisir sa cible.
10. Deux essais périmés corrigés : `T03.Tables` (27 lieux depuis T01), `T14.Catalogue` (le badge a trois niveaux depuis T47).
11. Le statut « recherché » venu de l'arme seule ne retombait jamais.

## (b) Décisions
| Décision | Raison |
|---|---|
| Arme rangée et hors de vue 30 s : plus recherché, s'il n'y a pas de chaleur | sinon une seconde d'erreur coûte toute la partie ; 30 s, un policier qui l'a vu a le temps d'arriver |
| Filmé arme en main, même dedans : recherché | sinon le policier prévenu arrive et n'a pas le droit de l'interpeller |
| Vigile : 6 s pour ranger, puis alarme silencieuse ; il ne tire que si on met quelqu'un en joue ou après une violence | un vrai garde somme d'abord ; mourir sans avertissement est injuste |
| Un seul avertissement par visite | sinon on sort et range l'arme sans fin |
| Le guichetier et le bijoutier laissent les mêmes 6 s si l'arme est baissée | sinon la sommation du vigile ne servirait à rien |
| Les 15 s du témoin sont son appel, visible et qu'on peut couper ; le délai de la table passe à 0 | les deux s'ajoutaient : 30 s |
| Le cercle d'un témoin n'est pas centré sur l'endroit exact | « adresse approximative » (GDD) ; sans cela le centre du cercle donnait la position |
| La foule ne cache pas l'arme, les murs et les voitures si | sinon la moitié d'un groupe ne réagirait pas |
| Arme pointée ailleurs que sur lui : le passant réagit après 1 s (le GDD disait « tout de suite ») ; couché de peur, on peut encore le dévaliser | trouvé à l'essai : la victime fuyait avant d'être en joue, braquer un passant devenait presque impossible |
| 40 % fuient, 25 % se couchent, 25 % lèvent les mains, 10 % se figent | les quatre réactions du GDD, tirées pour chaque passant |
| Un voleur commence les mains vides, un policier arme en main | l'arme sortie est un choix, et la règle s'apprend d'elle-même (message à l'écran, une fois) |
| Un passant qui fuit entraîne une partie de ses voisins | vu en ville : deux personnes restaient plantées, dos tourné, pendant que les autres couraient |

## (c) Preuves
- **Essais neufs** (serveur dédié, 2 clients, 100 ms, 1 %) : `HotPoint.T60.Rue` et `HotPoint.T60.Yeux`, verts. Mains vides au départ ; ruelle vide 12 s : recherché, 0 signalement, 0 chaleur, 0 point sur la carte du policier ; statut tombé 30 s après l'arme rangée ; 6 passants sur 6 réagissent après 3 s ; personne n'appelle tant qu'il est là ; témoin 29 s après son départ, à 12 m de l'endroit ; caméra « arme visible » ; policier joueur ; plaquage possible ; premier tir : règle normale.
- **Voisins verts** : T03, T05b, T26b, T27 à T31, T36, T37, T48, T49, T65, T86, T91, L03, T06a, S13, TM2, T08a (arrestation), TR1 (piste, partie, départs, fin, profil), TL1, TL3, T11, T14, Revue.
- **Vraie ville**, par le salon (`Tools/joueur/controle_arme.py`, 12 photos regardées, `Saved/Claude/TJ1/t60`) : départ mains vides ; « RECHERCHÉ : TON ARME SE VOIT » ; un passant lève les mains ; à la banque, le vigile met en joue et dit « RANGE TON ARME (6 s) » sans tirer, puis les deux policiers postés plaquent et menottent, sans un tir.

## Pas vérifié
- Rien n'a été joué à la main ; le guichetier qui appuie après 6 s et l'alarme silencieuse de la banque n'ont pas été vus à l'écran (la police postée est arrivée avant).
- Le civil armé qui riposte à une arme pointée : non construit ici (il riposte déjà quand on le vole).
- Panneau STOP dont le texte est à l'envers vu de dos (ville, à corriger avec le décor).
