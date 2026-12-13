# Dispositifs de surveillance : le catalogue (proposition du 07/11)

> **Validé le 07/11 : la parade « menace »** (§2 bis). Le reste est une proposition du QG, **à valider par le créateur**. Rien n'est codé. Elle complète `GAME_DESIGN.md` §4 (« Dispositifs de surveillance ») et `TASKS/T04b-piste.md`. Chaque dispositif est une **source de signalement** (`GAME_DESIGN.md` §5) : il envoie un point avec un délai et une précision, jamais une information magique. Chiffres = hypothèses, à régler à l'essai dans `Data/Dispositifs.csv`.

## 1. Principes

1. **Rien d'injuste** : tout dispositif se **découvre** en jeu. Soit on le voit (voyant rouge, caméra), soit on l'apprend (jumelles, compétence Œil de lynx, **plan du lieu**), soit il se révèle (fumigène : lasers visibles 8 s).
2. **Toujours une parade** : chaque dispositif a une contre-mesure (couper, brouiller, ralentir, contourner) et revient après 15 min (hypothèse de `GAME_DESIGN.md` §4).
3. **Deux points de coupure** à l'extérieur d'un gros lieu, pour un petit casse-tête :
   - le **coffret électrique** coupe caméras, lasers et détecteurs ;
   - le **boîtier de ligne** coupe l'alarme silencieuse (elle n'envoie plus rien). Couper l'un sans l'autre ne suffit pas.
4. **Plus le lieu est gros, plus il y a de couches**, mais jamais plus de 8 : au-delà, plus personne ne comprend ce qui l'a trahi.
5. Un expert peut braquer un gros lieu **sans alerte** en préparant (plan, jumelles, coupures). Un débutant improvise et déclenche l'alarme : c'est voulu.

**Mouvements** (décision du créateur, 07/11) : accroupi (1,8 m/s), ramper (0,9 m/s), sauter, grimper. Ils servent à passer les détecteurs (par la vitesse) et les lasers (par la hauteur) : `Relais-cachettes-carte.md` §5.

## 2. Le catalogue

Signal = délai avant que la police le reçoive / précision (rayon du point sur la carte). « Palier » = palier de chaleur (`GAME_DESIGN.md` §5).

| Dispositif | Se déclenche quand | Signal | Parade | Où |
| --- | --- | --- | --- | --- |
| **Voisin ou témoin** (existe) | un civil voit le bandit agir | 10 s / 60 m, note la tenue | être discret, attendre qu'il parte | maisons, rues |
| **Caméra fixe** (existe) | le bandit passe dans son champ | 2 s / 10 m, **tenue notée** | couper au coffret ; aveugler avec la bombe de peinture (2 s, la caméra reste aveugle 15 min) ; masque | tous les commerces |
| **Caméra tournante** | balaie 90° en 8 s | comme la caméra fixe | passer pendant l'angle mort (se repère avec les jumelles) ; couper au coffret | pharmacie, bijouterie, banque, hypermarché |
| **Détecteur de mouvement** | le bandit va plus vite que l'accroupi (1,8 m/s) dans son cône (90°, 8 m), voyant rouge visible | 5 s / 30 m, puis alarme du lieu | rester accroupi ou ramper ; brouilleur 60 s ; couper au coffret | réserve de pharmacie, armurerie, entrepôt, bureaux de banque |
| **Faisceaux laser** | le bandit touche un rayon (grille dans un couloir ou autour d'un objet) | **tout de suite** / 15 m | invisibles : jumelles, Œil de lynx ou fumigène (visibles 8 s) ; rayons **bas** (sauter par-dessus) et **hauts** (passer accroupi ou en rampant) ; couper au coffret ; brouilleur | bijouterie (arrière-boutique), banque (couloir des coffres), villa, yacht |
| **Capteur de bris de vitre** | on casse une vitrine (Maj + E) | tout de suite / 30 m | **ventouse et coupe-verre** (nouvel outil, 6 s, silencieux) ; brouilleur | bijouterie, vitrines |
| **Capteur de vibrations** | on perce, frappe ou fait sauter un coffre ou un mur | tout de suite / 30 m | **perceuse thermique** lente (30 s, silencieuse, nouvel outil) ; brouilleur ; la charge de démolition le déclenche toujours | coffre d'armurerie, salle des coffres |
| **Capteur de poids** | on soulève un objet posé dessus sans le remplacer | tout de suite / 15 m | **contrepoids** (sac de sable, nouvel outil, 1 emplacement) ; brouilleur | tableau de la villa, lingots du yacht, vitrines de la bijouterie |
| **Porte à code ou à badge** | on la force au lieu de l'ouvrir | forcée : tout de suite / 30 m ; crochetée : silencieux (règle du petit lieu) | code (carnet ou bureau du gérant), badge volé, crochets | réserve de pharmacie fermée, bureaux, sas |
| **Alarme silencieuse** (existe) | action bruyante, ou action discrète dans un gros lieu | 20 s si crochetée / tout de suite si forcée | boîtier de ligne coupé à l'extérieur ; brouilleur de relais | gros lieux |
| **Garde posté** (existe) | il voit le bandit | 0 s / 5 m, toutes les 2 s | leurre sonore, fumigène, éviter son cône de vue | banque, hypermarché, entrepôts, yacht |
| **Sas de sécurité** | alarme déclenchée : la porte de la salle des coffres se verrouille **5 s après un signal sonore** | verrou pendant 60 s | badge, pied-de-biche (20 s), partir avant la fin du compte à rebours | salle des coffres de la banque et de la banque internationale |
| **Brouillard de sécurité** | alarme : le local se remplit en 3 s, **visibilité 2 m pendant 30 s**, pour tous | aucun | connaître le trajet ; rien ne l'empêche | bijouterie, banque |
| **Serrure à retardement** | on lance l'ouverture du coffre | compte à rebours **bruyant** de 90 s (180 s à la banque internationale), raccourci à 20 s par la charge de démolition (bruyante) | tenir la position ; la police arrive pendant l'attente | coffre de la banque et de la banque internationale |
| **Traceur de sac, coffre à balise** (existent) | le sac ou le coffre quitte le lieu | 20 s / 20 m, toutes les 20 s | brouilleur de traceur ; le jeter | bijouterie, banque, fourgon, concession |
| **Sac à encre** (idée, `Objets-du-jeu.md`) | on ouvre le sac piégé | tenue signalée 5 min | se changer à la Planque | banque |
| **Drone de surveillance** (version 2) | patrouille en l'air, cône de vue 40° | comme un garde | fumigène, leurre sonore, brouilleur | yacht, banque internationale |

**§2 bis. Parade « menace »** (décision du créateur, 07/11 ; vue dans *ROB RUN*). Contre tout dispositif tenu par un **employé** (alarme silencieuse du caissier, du pharmacien, du gérant), le bandit peut **braquer l'employé** : à moins de 8 m, arme pointée, l'employé ne déclenche pas l'alarme, et au bout de 6 s il donne la clé ou le code de la réserve ou du coffre. Il rappuie sur l'alarme 3 s après si l'arme baisse, si le bandit s'éloigne ou tire. Règle complète : `GAME_DESIGN.md` §4.

## 3. Les lieux, avec leurs couches

Nombre = dispositifs. Les anciennes valeurs (« une supérette 1, une banque 4 ou 5 ») montent un peu.

| Lieu | N | Dispositifs |
| --- | --- | --- |
| Supérette | 1 | caméra fixe |
| Maison | 1 | voisin (certaines maisons : alarme silencieuse) |
| **Pharmacie** | **3** | caméra tournante ; pharmacien-témoin (ouverte) ; **détecteur de mouvement** dans la réserve (fermée) + porte à code |
| Armurerie | 4 | caméra fixe ; détecteur de mouvement (dépôt) ; capteur de vibrations (coffre d'armes) ; alarme silencieuse |
| Bijouterie | 5 | caméra tournante ; capteur de bris de vitre ; lasers (arrière-boutique) ; brouillard de sécurité ; coffre à balise |
| Hypermarché | 3 | caméras tournantes ; garde posté ; porte à code (réserve) |
| Entrepôt, bureau du port | 3 | caméra ; garde posté ; détecteur de mouvement |
| Banque | 7 | 2 caméras tournantes ; garde posté ; alarme silencieuse ; lasers (couloir des coffres) ; sas ; serrure à retardement ; traceurs de sacs |
| Banque internationale | 8 | caméras tournantes ; 2 gardes ; alarme silencieuse ; lasers ; capteurs de vibrations ; sas ; serrure à retardement (180 s) ; badge obligatoire ; drone (version 2) |
| Yacht du milliardaire | 7 | 3 caméras ; gardes et guetteur ; capteurs de poids (lingots) ; alarme du coffre ; lasers sur le pont ; drone (version 2) |
| Villa du collectionneur | 5 | gardien ; caméras ; lasers dans le couloir ; capteur de poids (tableau) ; alarme silencieuse |

### Exemple : cambrioler la pharmacie fermée, la nuit

1. Les jumelles (ou le plan du lieu) montrent la caméra tournante, le voyant du détecteur et la porte à code.
2. Il peut couper le coffret (caméra et détecteur) puis crocheter la porte à code : **aucune alerte**.
3. Sans coffret : il passe la caméra dans son angle mort, entre **accroupi** dans la réserve et ne se fait pas voir par le détecteur.
4. Il court ou force la porte : alerte après 5 s, point de 30 m. La police arrive en 1 à 2 minutes : il a le temps de prendre une trousse et de repartir.

## 4. Nouveaux objets et outils que ce catalogue demande

| Outil | Effet | Emplacement |
| --- | --- | --- |
| Ventouse et coupe-verre | casse une vitrine sans alarme de bris de vitre, 6 s | 1 |
| Perceuse thermique | perce un coffre ou un mur sans vibration, 30 s | 1 |
| Contrepoids (sac de sable) | remplace un objet sur un capteur de poids | 1 (jusqu'à 2) |

À ajouter à `Docs/Propositions/Objets-du-jeu.md` §4 après validation.

## 5. Données à créer (T06a, Ibrahim)

`Data/Dispositifs.csv` : `Name, lieu, type, delai_s, precision_m, duree_s, signal, parade, visible, revient_apres_s`. Exemple de ligne : `PHARMACIE_1_DETECTEUR, PHARMACIE_1, MOUVEMENT, 5, 30, 0, ALARME_LIEU, ACCROUPI;BROUILLEUR;COFFRET, VOYANT, 900`.

Valeurs de `parade` proposées : `COFFRET`, `BOITIER_LIGNE`, `BROUILLEUR`, `ACCROUPI`, `RAMPER`, `PEINTURE`, `CODE`, `BADGE`, `OUTIL`. Seule **`MENACE`** (employé) est validée (07/11).

Au prototype, seuls les **3 lieux gris** (supérette, maison, armurerie) ont des dispositifs (caméra fixe, voisin, détecteur de mouvement et alarme silencieuse). Le reste vient en version 1, un dispositif à la fois, **chacun avec ses tests réseau** (le serveur décide quand une alarme part).

## 6. Repères et risques

- *Payday 2* : le jeu mélange caméras, gardes et lasers sur la porte de sécurité (un joueur dit que ce sont toujours les lasers déclenchés), une serrure à retardement dans le casse de la grande banque, un brouilleur qui retarde l'alarme et bloque pagers et caméras [Steam, payday.fandom.com, gameplayinside.com]. *Payday 3* donne même un détecteur de mouvement comme outil du joueur [payday.fandom.com]. Nos dispositifs reprennent cette logique, adaptée à un monde ouvert.
- **Risque : trop de couches** donnent un jeu « de repérage » long. D'où le plan du lieu, qui résume tout, et la limite de 8.
- **Risque : le piège invisible** (lasers) frustre. D'où la règle 1 : il se révèle par un outil.
- **Risque : le sas** enferme un joueur contre son gré ; il a un signal sonore de 5 s et une sortie par pied-de-biche.
- **Coût réseau et calcul** : chaque dispositif est une règle côté serveur (le serveur décide) ; 8 dispositifs par lieu à 15 joueurs sont à mesurer en T11.

## 7. À décider

1. Le catalogue tel quel ou en retirer (sas, brouillard, drone) ?
2. Les seuils de vitesse des détecteurs (accroupi 1,8 m/s) et les hauteurs des lasers.
3. Les 3 nouveaux outils (ventouse, perceuse thermique, contrepoids).
4. Le nombre de couches par lieu (§3).
