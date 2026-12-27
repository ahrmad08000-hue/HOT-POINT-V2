# POURSUITE-2712 : la police suit partout, on peut la semer, tirer par les vitres, voler toute voiture, lumières

Demande du créateur (27/12) : la police ne vient pas sur la verdure et tourne en rond ; semée, elle retrouve sans raison ; bugs de lumière dans certains quartiers ; tirer à travers les vitres, « n'importe qui » dans une voiture ; voitures un peu plus grandes, 5 % de décor seulement, tout le reste volable et crochetable.

**Skills appliqués** : `ue-ai-navigation` (chemin partiel accepté puis relais à pied ; requêtes de chemin sur un minuteur, jamais à chaque image) ; `ai-behavior-trees-utility-ai` (garde vérifiée à chaque décision : perdu de vue, il cherche là où il a VU, puis lâche) ; `fps-shooter` (un seul tracé caméra puis arme ; cibles remontées au retard du tireur, assises comprises).

## Causes et corrections

| Plainte | Cause trouvée | Correction |
| --- | --- | --- |
| Tourne en rond autour de l'herbe | Les voitures ne connaissaient que les rues : 41 % du sol est à plus de 80 m d'une rue. L'agent descendait trop loin, perdait la vue, remontait | Grille de cases de 2,5 m à la largeur d'une voiture (sol, pente, eau, place), jugées au besoin (`FHotPointTerrainVoiture`) ; rue, puis herbe jusqu'à lui ; si la voiture ne passe plus, il descend et court ; à pied il garde sa cible à 65 m et court au dernier endroit vu ; une zone dans un parc se fouille dans le parc |
| Semée, elle retrouve | Paliers 3 et 4 : la vraie position était donnée toute seule, toutes les 10 s puis 5 s | Il faut qu'un passant le voie (`PassantReconnait`) ; l'écran dit « un passant t'a reconnu ». Sinon la police n'a que son dernier cercle, qui grandit et que les policiers IA fouillent. Un policier à pied n'apparaît plus sous les yeux d'un joueur |
| Balles et vitres | Les occupants d'une voiture étaient retirés des cibles ; une vitre arrêtait la balle | `FHotPointBalle`, commun aux deux tirs : vitre = elle casse, la balle continue ; tôle = arrêtée ; tête et épaules touchables au siège ; conducteurs de la circulation et policiers IA compris. La police voit aussi à travers une vitre |
| Voitures | Garées : une boîte trop longue empêchait la vraie voiture d'apparaître ; circulation : jamais volable | +8 % (`Data/VoituresDeRue.csv`) ; 5 % de décor tirés par le lieu ; E crocheter (4 s, sans alarme), Maj + E casser la vitre (1,2 s, alarme) ; circulation : E, sortir le conducteur (1,2 s), qui fuit et appelle |
| Lumières | 1 : 1 177 vitrines noires : hors du centre, le mur de l'immeuble passait devant l'étalage. 2 : fenêtres et portes vitrées allumées en blanc brûlé (lueur 5 et 0,9 pour une nuit bien plus claire depuis TG3). 3 : les lampes des boutiques s'allumaient à 35 m, sous les yeux du joueur | 1 : étalage à la même profondeur partout (`HotPointCiel`, `implantation_vitrines.py`). 2 : lueur 0,22, ambre, dans les deux matières et leurs outils. 3 : fondu de 30 à 55 m |

**Trois questions** (abus, perdant, identité). *Semer* : le malin reste dans un parc vide : la police a toujours son dernier cercle et les policiers joueurs leurs yeux, il doit bien revenir pour gagner. *Crocheter* : quatre secondes immobile et visible ; la chaleur monte comme avant. *Voler en route* : pas au-dessus de 15 km/h, et le conducteur est un témoin.

**Pas touché** : la voiture du joueur (conduite notée 20/20) garde sa taille. Les 42 scooters du bord de rue restent du décor : le jeu n'a pas de conduite à deux roues.

## Où c'est

- Police : `Vehicles/Poursuite/HotPointTerrainVoiture` (grille), `Police/HotPointPolicierIAVoiture.cpp` (`CheminVoiture`, `ChoisirConduite`), `HotPointPolicierIA.cpp` (`SuivreLaPiste`, vue de poursuite), `HotPointPolice.cpp` (`FaireApparaitre`). Chiffres : `Data/Police.csv` (`voiture_terrain_kmh`, `poursuite_*`).
- Semer : `Piste/HotPointPiste.cpp` ; `Data/Piste.csv`, `Data/PisteReglages.csv` (`passant_vue_*`, `zone_elargir_s`).
- Vitres : `Weapons/HotPointBalleVitres`. Voitures : `Data/VoituresDeRue.csv`, `HotPointStationnement`, `UHotPointCirculationSousSysteme::ServeurVider`, `UHotPointConduitePack::ServeurSortirConducteur`.
- Essais : `HotPoint.POURSUITE.Vitres` (serveur dédié, 2 invités, 100 ms, 1 % de pertes), `HotPoint.T0815.Parc`, `HotPoint.TR1.Piste.Paliers`. En ville : `HotPoint.Police.EssaiPieton <palier> <secondes>` là où se trouve le joueur.

## Vu et mesuré (27/12)

- En ville : au milieu d'une pelouse (85 m de toute rue), la voiture traverse l'herbe, l'agent descend, plaque et menotte. En forêt dense, la voiture s'arrête où elle ne passe plus et l'agent continue à pied ; arrêté aussi. 0,35 ms par image et par conducteur en forêt, 0,11 ms sur une pelouse.
- 289 voitures garées, dont 16 de décor (5,5 %). Nuit : 127 à 137 images par seconde à trois endroits.
- Essais : 210 verts (police, piste, vitres, voitures, civils, partie), dont les essais réseau. `T07s.Tables` était rouge depuis la nouvelle course du joueur : militaires à 530 cm/s, soit 80 % de son sprint, la règle écrite.

**Pas vérifié** : une vraie partie jouée ; l'invite de vol et le conducteur sorti, regardés à l'écran (seulement prouvés par l'essai réseau) ; un conducteur de la circulation touché par une balle (code écrit, aucun essai) ; les lampes des boutiques en marchant. **Reste** : les rues étroites sont plus sombres depuis que les fenêtres ne sont plus blanches ; pelouses presque noires la nuit au faubourg.
