# TG4 · Rendu de Ville-Neuve

Suite de TG3, base baf4e03a3, Unreal 5.9. Le rendu s'applique à la vue du joueur, sans modification de la simulation, des entrées ou du réseau. Les aperçus d'objets hors du monde dans les menus conservent leur éclairage de studio.

## Lumière et image

- Capture HDR en direct du ciel de TG3, asservie à l'heure et aux nuages. Le soleil est déjà une source directionnelle et n'entre pas une seconde fois dans l'image. Le moteur garde ses choix selon la qualité. Pas de panorama fixe. Volume de la ville commun aux vues, courbe filmique, bloom 0,35, protection locale des façades éclairées et des ombres. Moins de voile en plein jour, brume de hauteur et volumétrique conservées.
- Ombres de contact de 42 cm en espace monde. Lumen logiciel et tracés écran. Le seuil de rugosité passe de 0,36 à sec à 0,40 sous la pluie, où la reconstruction des reflets reçoit plus d'échantillons. Ce calcul garde les limites de visibilité des tracés écran et des sondes. Les ombres virtuelles instables sur cette machine restent désactivées.
- TSR à la résolution de sortie native avec historique à 150 % au niveau Épique. Vecteurs de mouvement des surfaces opaques pendant la passe de profondeur et sortie de vitesse propre au vitrage translucide. Durée de flou réglée sur une référence fixe de 48 images/s et plafond global de 2,5 % avant les réglages des caméras. L'arme et la conduite gardent leur réglage de quantité.
- Références locales du moteur dans Engine/Source/Runtime. Voir Engine/Classes/Engine/Scene.h, Engine/Classes/Components/SkyLightComponent.h, Engine/Public/Materials/Material.h, Renderer/Private/SceneVisibility.cpp et Renderer/Private/Lumen/LumenReflections.cpp.

## Surfaces

- Trois cartes originales périodiques de 256 px, BC7 linéaire. Rouge et vert contiennent les composantes XY de la normale, bleu contient les variations de rugosité. Relief filtré en fonction de la distance. Douze matières du décor, trois matières automobiles et le vitrage ont été mis à jour. La peinture suit la carrosserie, les roues et les garnitures réagissent selon la matière. Les vitres utilisent les reflets de la scène, sans rayures bleues peintes. Les feux conservent leurs données de commande.
- Deux corrections locales supplémentaires dans Fab_VilleNeuve, dossier ignoré par Git. Les cartes de rugosité du conteneur et de la bitte d'amarrage étaient interprétées comme une couleur de métal. Elles sont maintenant linéaires, sur la rugosité, avec une couche de peinture diélectrique. La correction reproductible est dans Tools/graphismes/peinture_port.py.
- Relevé après sauvegarde de la carte et de ses dépendances, 61 matières et 264 instances. Sur 48 matières de surface opaques éclairées, 44 ont les deux entrées directement branchées, deux utilisent des attributs groupés et deux pilotent des feux ou des lueurs. Les vitres, écrans, masques, effets et sources lumineuses gardent leurs besoins propres. Ce relevé ne couvre pas chaque objet chargé à la demande.

## Mesures

HotPointJeuGameMode, 3440 × 1440, sans plafond, 3 secondes de mesure par vue après stabilisation, un passage de référence et deux avec le nouveau rendu. Chiffres sur la machine du projet. Les personnages, la circulation et les particules varient. Le 99e centile du temps d'image est mesuré au deuxième passage seulement.

| Vue | Avant (i/s) | Après (i/s) | Contrôle (i/s) | 99e centile (ms) |
| --- | ---: | ---: | ---: | ---: |
| Boulevard | 76 | 80 | 81 | 14,98 |
| Vieille ville | 76 | 79 | 78 | 16,61 |
| Marina | 88 | 91 | 92 | 14,15 |
| Cathédrale sous la pluie | 59 | 65 | 65 | 17,86 |

La cathédrale dépasse encore ponctuellement 16,67 ms. Ces mesures n'établissent ni un minimum garanti ni le coût de chaque effet pris isolément.

Après correction du port, lancement séparé avec les deux matières rechargées. Aucun avertissement de compilation des matières en jeu. Port au soleil à 83 i/s et rue du port sous la pluie à 70 i/s. Les avertissements transitoires de changement de type de texture dans l'éditeur ont disparu après branchement du nouvel échantillonneur.

## Vérification et reprise

- Compilation réussie et 19 essais Unreal réussis (TG4, TG1F, TM3.Ciel, TM3.Casse et TJ8). Partie supplémentaire avec HotPointModeFPS, commandes injectées comme dans Tools/joueur/controle_souris_ville.py, visée de 90° à 70°, chargeur de 30 à 29, caméra libre puis recentrée, conduite sous la pluie de nuit. Pas de validation sur une autre machine ou dans une version empaquetée.
- Journaux et captures dans Saved/Claude/TG4. Pour refaire le parcours seul, utiliser python -I -B Tools/graphismes/mesurer_rendu.py suivi d'un nouveau nom alphanumérique. Comparatif local Ville-Neuve-Rendu-TG4.html.
- Si les matières sont régénérées, verrouiller les fichiers, exécuter Tools/graphismes/grains.py hors éditeur puis poser_grains.py via MCP dans l'éditeur ouvert sur Entry. Après réimport des deux modèles du port, appliquer peinture_port.py dans le même éditeur.
- Aucune dépense ni ressource externe ajoutée.
