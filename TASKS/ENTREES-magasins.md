# Entrées des magasins : BLOQUE LA PORTE 1 (trouvé le 24/12)

**État : constat fait, rien de réparé.**

## Le défaut

Les petits magasins sont enfermés dans des immeubles sans ouverture : la porte est peinte sur le mur. On ne peut pas y entrer à pied. Personne ne l'avait vu, parce que les essais y posaient le joueur par téléportation.

- **Marche réelle depuis la rue** (touche avant tenue 4,5 s) vers 4 magasins (supérette 1, bar-tabac 1, boulangeries 1 et 5) : arrêté au mur 4 fois. Deux photos regardées (supérette 1, boulangerie 5) : `Saved/Claude/TJ1/entrees/`.
- **De l'intérieur on traverse le mur** (une seule face) : 4 essais sur 4 (`Saved/Claude/TJ1/chemins/`). Des étagères dépassent sur le trottoir (supérette 1).
- **Chemins de la police** (`controle_chemins.py`) : 7 employés sur 23 reliés à la rue (6 à la banque, 1 à l'armurerie 1), 16 non. Pour 15 d'entre eux la coupure est à la façade ; pour l'armurerie 3, la mesure n'a rien donné, un conteneur occupe la place (à regarder). Un policier IA ne peut donc pas y rejoindre un voleur.
- Le braquage lui-même marche : la machine a braqué la boulangerie 5 jusqu'au bout (`porte1a`, 22:24).

## Cause

`Tools/ville_neuve/blender/batiments.py` : `batiment()` sait percer une porte (`ouvertures`, fait pour le commissariat, 10/12), mais les petits commerces (`profil is None`) l'appellent sans ouverture. La banque et l'armurerie 1 sont des bâtiments de packs, déjà ouverts.

## Réparation prévue

1. Percer la façade de chaque magasin en face de son `PORTE_ENTREE` ou de son entrée d'intérieur, et retirer la porte et la vitre peintes à cet endroit ; ramener dedans les étagères qui dépassent.
2. Le faire dans l'outil de la ville, donc **avec la session « Ville aux rues naturelles »**, qui possède ces fichiers : sinon la nouvelle ville aura le même défaut. À décider : réparer aussi la ville d'aujourd'hui, ou attendre la nouvelle.
3. Refaire `navigation.py`, puis relancer les deux contrôles.

## Limites des contrôles

- `controle_entrees.py` : sa marche réelle est fiable. **Son comptage case par case (14 sur 23, 36 sur 58) ne l'est pas** : il part jusqu'à 1,9 m autour du but et peut commencer de l'autre côté du mur. À corriger avant de s'en servir.
- Maisons, villa, entrepôt, gare et marché : pas vérifiés.
