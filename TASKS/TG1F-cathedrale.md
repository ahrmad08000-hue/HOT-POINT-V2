# TG1F — La cathédrale de la colline : monument et grand coup

> Demande du créateur, 25/12 : « A, mais elle doit entièrement être exploitable et je pense que ça doit être l'un des monuments les plus sécurisés et importants du jeu ; si c'est indiqué dans le GDD, le faire. »
> **Ce que dit le GDD : rien.** Une seule note sur la carte (« décor ; trésor plus tard, S13 »). La sécurité « maximum » n'existe que pour le musée, la banque centrale et le yacht. **Décision (règle « décider soi-même »)** : la cathédrale devient le **11e grand coup**, écrit dans `GAME_DESIGN.md` §4 et §6. Le musée garde sa place et ses œuvres.

Skills utilisés : `level-design` (graphe des pièces : tout but atteignable, aucune pièce sans deux sorties, vérifié par programme) ; `ue-networking-replication` (l'état des faisceaux est une propriété envoyée, jamais un message d'un coup) ; `ue-assets` (Nanite, collision exacte pour ce qui se marche, aucune pour le décor fin). ; `superpowers:systematic-debugging` (la cause avant la correction : alarme, mur, ombres, chacune prouvée par une trace).

## Méthode

- Dessin choisi : `Saved/Claude/TG1/monument/choix_A.jpg`. **Écarts voulus** (il rappelait une vraie cathédrale) : deux clochers de hauteurs différentes à toits bleus, un grand pignon entre eux, porches à pignons, vitraux au phare, à la vigne, au soleil et au cerf, armes inventées (couronne et deux clés).
- **Aucun creux dans le terrain** : la crypte est dans le socle, au-dessus de la colline (sommet à 25,9 m, sol de la crypte à 26,3 m, sol de l'église à 31,7 m).
- Modèle écrit par programme : `Tools/cathedrale/` (Blender), textures par programme, vitraux, rose, médaillon et tentures par ElevenLabs.
- Jeu : la base de la banque (`AHotPointBanque` : vigiles, caméras, coffret, tiroir du code, porte blindée, alarme) sert telle quelle, réglée par des données ; aucun système en double.

## Les pièces (tout se visite)

| Pièce | Accès | À quoi elle sert |
| --- | --- | --- |
| Parvis et rampe | allée depuis la route de la colline ; rampe pour voitures | arrivée, fuite, combat |
| Narthex | 3 porches | entrer en visiteur |
| Nef, bas-côtés | narthex, clochers, transept | bancs et piliers pour se cacher |
| Transept (2 bras) | 2 portes de côté | 2 escaliers vers la crypte |
| Chœur, déambulatoire | transept | autel ; porte de la sacristie |
| Sacristie | déambulatoire, porte arrière | **le code** (tiroir du sacristain) ; calices |
| Clochers (2) | porches de côté | escalier jusqu'aux cloches, poste de guet |
| Tribune de l'orgue, 2 galeries | clochers | voir la nef d'en haut, passer au-dessus des vigiles |
| Chemin de ronde (2) | clochers | vue sur la ville, fuite par les toits |
| Crypte : salle des gisants | 2 escaliers, porte de la crypte (derrière) | carrefour |
| Salle des gardes | salle des gisants | **le coffret** : coupe caméras et faisceaux |
| Couloir des faisceaux | salle des gisants | 3 rayons mobiles |
| Salle du trésor | porte blindée | 6 reliquaires |

## La sécurité (N3, sept protections)

1. 6 vigiles le jour (8 h à 19 h), **2 la nuit, qui se retournent toutes les 12 s** ; ils ne menottent pas.
2. 5 caméras : nef, chœur, sacristie, salle des gisants, couloir.
3. Zone interdite : sacristie et crypte (vu 2 s = alarme silencieuse).
4. Faisceaux du couloir, mobiles : on passe au bon moment ; touché = alarme silencieuse au lieu exact.
5. Porte blindée : code et 90 s d'attente (la nuit), ou perceuse 180 s (bruyant).
6. Alarme silencieuse à l'ouverture de la nuit, 60 s après.
7. Une seule fois par partie.

## Le butin

6 reliquaires : 750 à 1 050 $ chacun (4 500 à 6 300 $), et une chance de bijoux de prestige ou de lingot ; tronc des dons (60 à 150 $) ; calices de la sacristie (200 à 350 $). Total visé **5 000 à 7 500 $** : au-dessus du musée (4 500 à 6 000), sous la banque centrale (6 000 à 9 000). Niveau 28 quand les niveaux seront ouverts.

| Question | Réponse |
| --- | --- |
| Comment un malin en abuse ? | Un complice tient le parvis pendant que l'autre vide tout : trois autres sorties laissent la police entrer. Couper le coffret ne dure que 3 min pour les faisceaux. |
| Que vit le perdant ? | Jamais coincé : deux sorties au moins par pièce, sauf la salle du trésor. Il sait ce qui l'a trahi (nom du piège au bilan). |
| L'identité du jeu ? | Le lieu qu'on voit de partout est celui dont on rêve. |

## Avancement

- [x] Modèle entier (681 000 triangles), 4 images d'ElevenLabs (rose, vitraux, médaillon, tentures)
- [x] Pose ; 213 arbres ôtés de l'emprise, ancien volume ôté
- [x] Chemins : **29 pièces sur 29** reliées à pied, aller et retour (`Tools/cathedrale/chemins.py`)
- [x] Jeu branché : 6 vigiles, 5 caméras, 3 faisceaux, porte blindée, code, coffret, 9 points à fouiller
- [x] **Contrôles** (ci-dessous) : portes 34 sur 34, 29 pièces et 6 vigiles joignables en jeu (`controle_cathedrale.py`), 63 images/s dehors et dedans, jour et nuit (47 avant)

## Contrôles du 26/12

1. **Alarme des faisceaux : verte.** L'essai se trompait : l'invité, voleur, était filmé avant le faisceau (une alarme par visite). Il est maintenant policier, ce qui prouve qu'un policier traverse sans rien déclencher. Un vigile détruit « voyait » encore jusqu'au ménage du moteur : corrigé.
2. **Braquage joué en entier dans la vraie ville**, avec les vraies touches (`Tools/joueur/controle_coup.py`) : coffret, secrétaire, couloir, code, 90 s, porte ronde, 6 reliquaires, tronc, sortie. La police vient, entre et plaque.
3. **Défaut trouvé : personne ne pouvait passer sans être vu** (vigile de la crypte immobile, face au couloir). Les deux vigiles de nuit se retournent : 12 s devant, 12 s derrière (`vigile_ronde_s` de `Banque.csv`). Refait en discrétion : aucune alarme avant celle de la porte (60 s).
   - Abus : attendre dans le noir sans fin ? Les faisceaux reviennent au bout de 3 min. Perdant : il voit le vigile bouger, il sait pourquoi il est vu. Identité : le casse au bon moment.
4. **Défaut trouvé : le secrétaire se crochetait du dehors**, à travers le mur. Deux causes : la boîte d'un objet tourné débordait du mur (`HotPointActeur::Voit`, corrigé pour toute la ville), et les vitraux n'étaient pas solides (ils le sont).
5. **Images** regardées : jour, pluie, nuit, dehors et dedans.
6. **Vitesse** (3440 × 1440) : 47 images/s, à cause des ombres de la forêt et non de l'église (`Tools/ville_neuve/couts_image.py`). Réglage : `Config/DefaultScalability.ini`, ombres moins détaillées et 3 paliers ; lampe à ombre ôtée. Avant et après comparés : aucune différence vue.
7. **Outils d'accord** : `monuments()` ne fait plus les boîtes blanches, `vegetation.py` laisse l'emprise libre (`Tools/cathedrale/emprise.py`), cloches à la bonne place. **Carte M** : la cathédrale dessinée, son nom en or, « Colline de la Cathédrale ».

**Refaire** : `textures.py`, `cathedrale.py -- fbx` (Blender), éditeur ouvert : `importer.py`, `poser.py`, `navigation.py`, `chemins.py` ; données : `donnees.py`. Raccourci : `Saved/Claude/TG1/tour2.sh`.

**Essais verts** : TG1F.Donnees, TG1F.Faisceau, S13 (Reseau, ServeurDedie, Tables, Regles), T03, T06a, T12, T23, T26, T48, T49, T89.

**Pièges** : une matière créée par programme doit porter `used_with_nanite`, sinon le jeu dessine la version de secours ; détruire un acteur ne supprime pas son fichier (5 copies en quarantaine : `HorsProjet/quarantaine_2512_cathedrale`) ; une liste de verrous écrite sous Windows finit par un caractère invisible (6 verrous inutiles posés le 25/12, que seul un administrateur peut ôter : sans effet).
