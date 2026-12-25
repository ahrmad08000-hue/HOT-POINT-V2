# Entrées des magasins : BLOQUE LA PORTE 1 (trouvé le 24/12)

**État (25/12, 10 h) : RÉPARÉ dans la ville d'aujourd'hui.** Photos regardées (intérieurs, station, restaurant, snack, armurerie 3), 104 essais verts sur 104 (commerces, lieux, police, réseau, tricheurs, circulation). Reste : images par seconde non mesurées ; intérieur des planques trop sombre (ampoules ajoutées pour la ville D).

## Point de reprise (25/12)

**Fait**
- 15 petits magasins et 2 planques ont le bâtiment du kit : porte ouverte sur la rue, porte arrière, vitrines, intérieur. Outil : `Tools/ville_neuve/devantures.py` (`raser`, `degager`, `appliquer`), acteur `VN_Fac_Lieux`. `raser()` ne se lance qu'une fois : il est **déjà passé** sur la ville d'aujourd'hui. `BOUTIQUE_1` reste fermée (rien à y faire).
- Enseignes ramenées sur le bandeau blanc (elles étaient à moitié cachées par la corniche).
- 126 conteneurs du port ôtés de l'armurerie 3, de l'entrepôt 2, de la station et du restaurant (`degager()`).
- Socle de pierre sous le snack, qui flottait au-dessus du sable. Sa porte arrière donne sur la plage, 1 m plus bas : le joueur saute, la police fait le tour.
- Faux étalages supprimés dans les vrais magasins (`HotPointCiel.cpp`, `Garnir`), compilé. Étagères de supérette raccourcies ; plafonniers ajoutés (`Commerces_Mobilier.csv`, `Commerces_Kit.csv`).
- Chemins de la police recalculés, plus fins autour de 37 lieux (`navigation.py`, `affiner()`).

**Mesuré**
- À pied, touche avant tenue : 34 portes sur 34 (`portes`, `portes_court`), avant les conteneurs et le socle.
- Police : 22 employés sur 23 (7 avant) et 54 objectifs sur 58 (12 avant), **avant** d'ôter les conteneurs. Les manquants étaient tous dans l'armurerie 3.
- Dans l'éditeur, après tout : la police franchit 33 portes sur 34 (il manque l'arrière du snack, voulu).
- **Dernier contrôle en jeu, après tous les changements (`portes2`, 25/12)** : 34 portes sur 34 à pied ; police 23 employés sur 23 et 58 objectifs sur 58.

**À faire, dans l'ordre**
1. *(Fait le 25/12 au matin.)* Photos.
2. *(Fait le 25/12 au matin.)* Essais ; les images par seconde restent à mesurer.
3. Ville D (`TM6-rues-naturelles.md`, « Passation ») : la critiquer, l'améliorer, la construire dans la copie, puis remplacer la ville du jeu (demande du créateur, 25/12). Y reprendre `devantures.py`, `navigation.py`, les deux CSV, `DefaultEngine.ini`, `HotPointCiel.cpp`. `MAGASINS_DU_KIT` et `devantures.appliquer()` se complètent : là-bas, pas besoin de `raser()`.
4. Partie de 45 min par une machine, puis Porte 1.

**Pièges trouvés**
- Une forme modifiée garde son ancienne solidité, invisible : `solidifier()` la fait recuire ; elle ne se voit qu'après avoir rouvert la ville.
- Dalles de navigation : la taille doit être un multiple des deux tailles de case (988 = 52 × 19 = 104 × 9,5), sinon elles ne se raccordent pas.
- `take_high_res_screenshot` a figé l'éditeur ouvert par le MCP : faire les photos dans le jeu. Cause vue le 25/12 : la compilation des matières se bloque après 1 000 calculs quand elle est demandée par le MCP ; `-noshaderworker` au lancement évite le blocage (un seul cœur, plus lent).
- Deux Unreal ouverts se disputent le port 18765 : l'ordre peut partir dans le mauvais projet. `-ModelContextProtocolPort=` donne un port à part (`lancer_tests.ps1` le fait) ; `Tools/mcp_unreal.py` parle à ce port et vérifie le projet.
- `git checkout` remet un fichier LFS en lecture seule : l'enregistrement échoue ensuite.
- Boulangerie 3 : un conteneur à ordures est à 1,5 m devant la porte (on passe quand même).

## Le défaut

Les petits magasins sont enfermés dans des immeubles sans ouverture : la porte est peinte sur le mur. On ne peut pas y entrer à pied. Personne ne l'avait vu, parce que les essais y posaient le joueur par téléportation.

- **Marche réelle depuis la rue** (touche avant tenue 4,5 s) vers 4 magasins (supérette 1, bar-tabac 1, boulangeries 1 et 5) : arrêté au mur 4 fois. Deux photos regardées (supérette 1, boulangerie 5) : `Saved/Claude/TJ1/entrees/`.
- **De l'intérieur on traverse le mur** (une seule face) : 4 essais sur 4 (`Saved/Claude/TJ1/chemins/`). Des étagères dépassent sur le trottoir (supérette 1).
- **Chemins de la police** (`controle_chemins.py`) : 7 employés sur 23 reliés à la rue (6 à la banque, 1 à l'armurerie 1), 16 non. Pour 15 d'entre eux la coupure est à la façade ; pour l'armurerie 3, la mesure n'a rien donné, un conteneur occupe la place (à regarder). Un policier IA ne peut donc pas y rejoindre un voleur.
- Le braquage lui-même marche : la machine a braqué la boulangerie 5 jusqu'au bout (`porte1a`, 22:24).

## Cause

`Tools/ville_neuve/blender/batiments.py` : `batiment()` sait percer une porte (`ouvertures`, fait pour le commissariat, 10/12), mais les petits commerces (`profil is None`) l'appellent sans ouverture. La banque et l'armurerie 1 sont des bâtiments de packs, déjà ouverts.

## Réparation prévue le 24/12 (remplacée par le point de reprise)

1. Percer la façade de chaque magasin en face de son `PORTE_ENTREE` ou de son entrée d'intérieur, et retirer la porte et la vitre peintes à cet endroit ; ramener dedans les étagères qui dépassent.
2. Le faire dans l'outil de la ville, donc **avec la session « Ville aux rues naturelles »**, qui possède ces fichiers : sinon la nouvelle ville aura le même défaut. À décider : réparer aussi la ville d'aujourd'hui, ou attendre la nouvelle.
3. Refaire `navigation.py`, puis relancer les deux contrôles.

## Limites des contrôles

- `controle_entrees.py` : sa marche réelle est fiable. **Son comptage case par case (14 sur 23, 36 sur 58) ne l'est pas** : il part jusqu'à 1,9 m autour du but et peut commencer de l'autre côté du mur. À corriger avant de s'en servir.
- Maisons, villa, entrepôt, gare et marché : pas vérifiés.
