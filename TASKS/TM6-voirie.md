# TM6 — Ville Neuve, rues et façades

Carte jouable mise à jour le 21 décembre. La circulation et les adresses de jeu restent en place. Le recalage porte sur les acteurs externes de L_VilleNeuve, dans 28 paquets verrouillés, et sur Mobilier_VilleNeuve.csv. Le jeu ne dépend pas de Python.

## Choix

La couche de façades avançait de 90 cm même dans les ruelles. Les potelets de la rue en pente suivaient un axe théorique et les 11 lampadaires doubles étaient implantés sur un terre-plein absent du sol chargé. Les outils lisent les triangles chargés dans l'éditeur et les emprises des bâtiments pour contrôler chaque implantation. Les vitrines et les couleurs proviennent du kit existant.

- Recul de l'habillage de 128 immeubles. Les seuils restent à la cote des bâtiments. Des soubassements en pierre descendent jusqu'au sol et des pans de murs dégagés reçoivent du lierre.
- Réservation des feux, des accès et des passages. Lampadaires avant les arbres, puis mobilier, puis bornes. Les doubles sont sur les côtés, leurs deux bras parallèles au trottoir. Les halos suivent les mâts.
- 985 fosses bordées de fonte et 13 411 segments de bordure sur le plat. Trois composants instanciés sans collision, visibles dans les 100 premiers mètres. Les terrasses gardées laissent au moins 1,55 m côté rue dans le calcul de leur emprise.
- Les objets déplacés et les suppressions sont synchronisés avec les places des passants, y compris les bancs absents de la scène. Les numéros des objets conservés restent stables.

## Contrôle après chargement

Depuis la racine du projet, avec NumPy et Shapely 2.1 ou plus dans Python ou dans Saved/Claude/TM6/deps, lancer les commandes suivantes.

```powershell
python -I Tools/ville_neuve/lancer_unreal.py releve_voirie
python -B Tools/ville_neuve/controler_voirie.py
```

Le contrôle lit les données enregistrées. Les 792 projections de dalles du kit, ses 3 168 angles de rez-de-chaussée, 770 auvents et 3 122 stores dégagent la chaussée. Avant intervention, 25 dalles recoupaient la route. Les pieds contrôlés des platanes, bornes, lampadaires, panneaux, bancs, abribus, jardinières et terrasses sont hors chaussée et au sol dans le contour jouable. 3 719 positions concordent avec les données du jeu. Les tests ne certifient pas tous les volumes des objets, les collisions des véhicules ou le cheminement des personnages dans chaque rue.

Les dix vues de contrôle à 14 h sont dans Saved/Claude/TM3/photos_jeu sous le suffixe final_TM6. Une ombre noire persistait sur la vue 60. Deux éclairages locaux de 19 et 12 cd ont été ajoutés dans le virage, sans couper les ombres dynamiques. Les six captures jour_TM6 et nuit_TM6 du boulevard, de la pente et de la ruelle ont été prises ensuite, à 14 h et à 22 h. Le comparatif local utilise neuf paires de captures en jeu. Le contrôle de carte d’Unreal donne zéro erreur et zéro avertissement. Avant l’ajout des deux points lumineux, l'essai de performances en 3 440 × 1 440, au départ immobile, donne 60 images/s en moyenne après démarrage et 47 au seuil du 1 % le plus lent. Le contrôle historique des voitures en attend six et en compte 27, toutes au-dessus du seuil de chute. Le test à 14 joueurs reste à faire.

Les 75 essais Python de Tools/ville_neuve donnent 69 réussites. Les six échecs sont reproduits sur les sources à 64b2c2569 avec les mêmes ressources locales. Ils concernent les tags, la surface d'une boucle, neuf FBX sources absents, le peuplier du catalogue de casse, l'ancienne limite de 2 km² et les catégories de places rares. Rapports dans Saved/Claude/TM6.

## Après une reconstruction complète de la ville

Le générateur historique reconstruit les acteurs à partir de la maquette. La passe de finition est distincte. Pour la refaire sur une maquette brute, conserver les anciens relevés à part, utiliser un nouveau dossier Saved/Claude/TM6 et le CSV brut de cette maquette. Ne pas initialiser sur une ville déjà traitée.

1. Lancer le relevé ci-dessus, puis `python -B Tools/ville_neuve/voirie.py --initialiser`. Les fichiers original.csv et original.json gardent la source de travail. Réutiliser `voirie.py` sans option pour recalculer à partir de cette même source.
2. Examiner les comptes, poses.json et mobilier.csv. Verrouiller les acteurs listés par paths.json avec Git LFS. Le script de pose ne prend pas les verrous.
3. Lancer `python -I Tools/ville_neuve/lancer_unreal.py appliquer_voirie`. Vérifier le nombre de paquets enregistrés dans le journal Unreal. Reporter mobilier.csv dans Data/VilleNeuve/Mobilier_VilleNeuve.csv et relancer les deux commandes de contrôle.
4. Pour les photos, utiliser `python -I Tools/ville_neuve/photos_voirie.py 64,60,61,62,63,33,36,47,50,51` avec un suffixe TM3_VERSIONS inédit.

Méthode fondée sur les outils existants de la ville, notamment construire.py, verifier.py, facades_kit.py, blender/sol.py et blender/ouvrages.py. Aucun achat ni service payant supplémentaire.
