# T119 · Tu vois le coup venir (danger annoncé)

Vague 1 · [Règle et risques, page 9](../Docs/GDD-COMPLET/22-20-MECANIQUES.md) · En cours.

## 1er janvier · Mouvements retenus provisoirement

Le créateur accepte cette base pour le moment. Aucune note de ressenti attribuée. Voir aussi [les priorités du jeu entier](URGENCES-POINT-CHAUD-0101.md).

- Le coup de poing du civil volé et la frappe par défaut des commerces utilisent maintenant la mêlée Blender. La riposte civile cale le son du contact et les dégâts sur la même règle de 600 ms. L’ancien délai de 350 ms de la foule sert seulement en l’absence de cette règle.
- L’aperçu des objets et le jeu appellent la même lecture des gestes. Crochet pour le poing américain, gestes distincts du taser et du spray, frappe descendante pour la matraque, la batte, le bâton électrique, la hache et la machette. Cette frappe partagée reste temporaire. Les poses de tir et de dégainé au pistolet des civils sont conservées.
- Les tables `DT_PnjGestes` et `DT_CommercesGestes` ont été reconstruites avec les filtres `-TablePnj=DT_PnjGestes` et `-TableS13=DT_CommercesGestes`. Conserver les verrous LFS jusqu’à l’intégration. Les tests de commerce, de mêlée et de riposte réseau sont passés dans `Saved/Claude/T119/tests8.log`. Le serveur garde la santé initiale avant le contact et la réduit avant le tir suivant.
- Contrôle par `Tools/Jouer.bat` en ville, 70 images du déclenchement habituel dans `Saved/Claude/TJ1/t119_11`, puis 70 dans `t119_12` avec `-ApercuContact` pour matraque, poing américain, taser et spray. Les deux vues montrent les sept mouvements sur place. Une voiture masque la fin du plaquage au premier passage et la fin du spray au second. Les instants de contact sont visibles. Extrait du journal réseau TM2 — « T119 aucun dégât avant le contact de la riposte civile » puis « T119 le coup de poing atteint le joueur avant le tir ».
- Reste à juger les prises avec accessoires, la vue avec arme équipée, la course et les transitions sur les deux clients. Pour la suite du projet, suivre le [plan d’ensemble](URGENCES-POINT-CHAUD-0101.md).

## Reprise des mouvements dans Blender

Retour d’Ahrmad du 01/01 sur les premières propositions · mouvements rejetés. Une pose photographiée ne permet pas de juger l’action. Refaire le geste dans un logiciel d’animation et contrôler la séquence complète en jeu dans les deux vues avant de demander une note. Le choix précédent à 18/20 concernait la direction de quatre annonces à venir.

**Atelier**. Blender 5.2, mannequin du projet importé en FBX. Sept actions de corps entier et sept versions de bras pour la vue du joueur à mains nues. Les prises de main et la garde s’appuient sur les poses d’origine du jeu. Pistes de bassin, flexion du dos répartie entre les vertèbres, coudes et genoux résolus à deux os, mains dirigées vers le point de contact. Les pieds restent plantés dans les actions sur place. L’image 18 marque le contact à 30 images/s. Le mouvement revient progressivement au repos à l’image 45.

**Lecture dans le jeu**. Le montage suit l’heure de début serveur, avec rattrapage du temps déjà écoulé. La confirmation d’un coup applique le son et la courte pause d’impact. Elle ne relance plus un deuxième geste. Les bras du porteur à mains nues suivent une trajectoire dédiée, calée sur les mêmes images. Le mode à la première personne avec une arme déjà équipée et les gestes propres aux vendeurs restent à vérifier séparément.

### Vérification Blender et Unreal

- Compilation réussie et sept essais ciblés réussis dans `Saved/Claude/T119/tests5.log`. T119 charge les quatorze séquences, contrôle leur durée et l’absence de déplacement de la racine. T38 mesure sur le second client un déplacement de main de 89 cm pour la matraque et confirme que dix demandes simultanées donnent un seul coup. Le signal est arrivé avant les dégâts.

- La première passe laissait sortir les mains du champ au plaquage. Sur le lancer le coude gauche changeait de côté entre deux images. Après correction des trajectoires et de la direction des coudes, les quatorze actions ont été rouvertes depuis le fichier Blender et contrôlées. La dérive des pieds au repos est inférieure à 0,01 cm. Aucune articulation ne saute de plus de 70° en une image. L’écart maximal mesuré à l’import Unreal sur les six points suivis est de 0,094 cm.
- Le contrôle suivant a montré les mains du corps derrière les bras du porteur. Le propriétaire à mains nues affiche maintenant les bras dédiés et les autres joueurs reçoivent le mouvement du corps. Le lot final `Saved/Claude/TJ1/t119_10` contient 644 captures de Ville-Neuve et la vidéo muette `Point-Chaud-T119.mp4` de 32,2 s. Ouvrir `atelier.html` dans le même dossier pour voir un geste en boucle.
- À revoir avec l’objet réellement tenu, en courant, en changeant d’arme et face à un autre joueur. La mêlée emploie encore un geste générique pour plusieurs objets. En particulier, un crochet à main nue reste à distinguer d’un coup de batte ou de hache. La prise du fusil est illustrée sur le mannequin témoin. Un policier IA ne joue pas en vue subjective.
- Guide local `ue-animation-system`, sections montages et mouvement de racine. Sources utilisées dans UE 5.9 · `Animation/AnimInstance.h`, `Animation/AnimMontage.h` et `Animation/AnimData/IAnimationDataController.h`. Transfert basé sur les outils locaux `Tools/police/gestes_police.py` et `Tools/pnj/exporter_mannequin.py`.

**Reproduire**. Depuis la racine du projet, en respectant la file Unreal.

1. Lancer `Tools/pnj/exporter_mannequin.py` si le FBX manque, puis `Tools/animations/t119/sources.py` dans Unreal. Le script extrait les poses d’origine.
2. Exécuter `blender -b --factory-startup --python-exit-code 1 --python Tools/animations/t119/atelier.py`. Le fichier local `Saved/Claude/T119/Blender/T119.blend` contient les actions modifiables. Sauvegarder une copie des retouches avant de régénérer.
3. Pour exporter les retouches de l’animateur, utiliser `blender -b chemin_du_fichier.blend --python-exit-code 1 --python Tools/animations/t119/atelier.py -- --relire`. Le contrôle vérifie les appuis et les sauts de rotation. Importer via `Tools/animations/t119/integrer.py` dans Unreal. Les seules séquences écrites sont les quatorze `AS_PC_*` de ce lot.
4. Capturer via `Tools/joueur/controle.ps1 -Script controle_t119_mouvement -Dossier t119_film -Ecran 1280x720 -LigneEnPlus "-EssaiT119 -FilmT119 -UseFixedTimeStep -FPS=30 -unattended" -Images 30` avec un dossier libre. Puis `python -I -B Tools/animations/t119/film.py t119_film`. Les deux vues sont prises successivement à pas fixe. Le témoin sans accessoire n’exerce aucun dégât.

## Règle jouable

Le joueur voit le départ du geste et peut sortir de portée. Le serveur attend 600 ms, autorise un impact unique pendant 100 ms puis impose 800 ms de repos, y compris si le coup est annulé. Le défenseur peut riposter. Les tirs du joueur restent immédiats. Voir [§8](../GAME_DESIGN.md) et [réglages](../Data/Mecaniques/Annonces.csv).

- Les actions raccordées sont le plaquage, la matraque, les autres frappes de mêlée, le taser, le spray, le premier tir de l’IA et le lancer de grenade. Les employés gardent les animations de leurs états. Leur mouvement vers la cible est fixé au départ du coup.
- Choix d’Ahrmad pour la suite, proposition estimée à 18/20 · chien qui s’abaisse, appel de phares, pied à la porte, bouclier reculé. Les quatre lignes réservent les temps et les noms. Le jeu refuse de les armer sans ressources. Le chien dépend de T33 et le bouclier de T38 et T117. Le code de conduite évite les collisions. Aucune action dédiée de bélier ou de coup de pied à la porte trouvée.
- La note de ressenti du plaquage reste à recueillir en jeu. Les accessoires tenus ne sont pas représentés par le témoin. Le taser emploie provisoirement un mécanisme d’armement accéléré. Le spray utilise une pulvérisation du pack Interact Sound Effects.

## Vérification

Les guides locaux `ue-networking` et `game-feel` ont servi à séparer les décisions du serveur du rendu et à régler la préparation, l’impact et la récupération. Le signal répliqué contient le geste et son heure, sans cible ni coordonnées. Références moteur UE 5.9 dans `Engine/Source/Runtime/Engine` · `Classes/GameFramework/GameStateBase.h`, `Public/TimerManager.h` et `Classes/Components/ActorComponent.h`.

### Essais de la première version du 01/01

- Compilation de l’éditeur réussie. Quatorze essais réussis dans `Saved/Claude/T119/tests3.log`. Six d’entre eux ont été rejoués avec succès après les derniers réglages sonores dans `tests4.log`. Le serveur dédié et les deux clients tournent sur ce PC, avec 50 ms par trajet et 1 % de pertes dans T38. Le test déplace la cible une fois le signal reçu, sans simuler le temps de réaction d’une personne.
- Le serveur et le client confirment le plaquage à portée. Le test confirme aussi l’esquive, le blocage d’une seconde attaque après annulation, et la perte de santé pendant le repos. L’essai des commerces vérifie la riposte. Un essai sur deux PC reste à faire.
- Les erreurs de démarrage Python de NarrativeArsenal sont distinctes des résultats des essais. La carte de code Graphify n’a pas pu être actualisée, son lanceur uv ne trouve plus le script. Contrôles de références effectués dans les sources.
- La première pose du spray ressemblait au taser. La suivante restait trop basse. Le contrôle par `Tools/Jouer.bat` a permis de retenir la main tendue depuis le lot `t119_4`.

### Ancien contrôle des poses et des sons, avant reprise Blender

- Galerie locale `Saved/Claude/TJ1/t119_7/gestes.html` · huit images regardées, huit extraits du mix du jeu mesurés et écoutés. Le témoin sans accessoire aide à comparer les gestes. Il ne valide pas les attitudes de tous les modèles ni la distance d’écoute.
- Les semelles ressortent mieux et le spray souffle. Le premier tir se distingue par la culasse. La goupille reste discrète au passage de la voiture. La hauteur du son du taser et la lisibilité de la matraque et de la mêlée restent à juger en partie. Les niveaux de crête du mix mono mesurés par `Tools/son/analyse_son.py` vont de −31,6 à −26,1 dBFS pour les sept gestes. Le trafic varie entre les prises.
- Les quatorze chemins d’animation et de bruit sont couverts par la configuration d’empaquetage après ajout des répertoires du fusil. Seul le lancement en développement a été contrôlé.

### Reproduire sur le PC de développement

1. Compiler `HotPointEditor`. Lancer `HotPoint.T119`, `HotPoint.T38`, `HotPoint.L02.Plaquage`, `HotPoint.T08a.Plaquage`, `HotPoint.T05b.Reseau`, `HotPoint.T05c.Grenades`, `HotPoint.T07s.Assaut`, `HotPoint.T07s.ServeurDedie`, `HotPoint.S13` et `HotPoint.T91`. Le test de table vérifie les temps et les paires sur onze lignes, les ressources sur sept seulement.
2. Pour l’image, utiliser `Tools/joueur/controle.ps1 -Script controle_t119 -Dossier t119_relecture -Lanceur "$PWD/Tools/Jouer.bat" -LigneEnPlus "-EssaiT119 -unattended" -Images 30`. Choisir un dossier de sortie libre. Les images vont dans `Saved/Claude/TJ1/t119_relecture` et le mix dans `Saved/BouncedWavFiles/T119/t119_relecture`. Contrôler les gestes de face et comparer le mix de chaque geste à celui au repos avec `Tools/son/analyse_son.py`.
3. Essai humain à faire sur le plaquage. Tenter de s’écarter au premier crissement, puis laisser le policier approcher et essayer de le toucher après un échec. Demander si le signal permet de décider à temps et noter sur 20. Partie de 45 minutes prévue après la vague complète.

## Ressources proposées au créateur

Notes de présélection selon la silhouette vue de loin, le geste disponible et le travail d’adaptation estimé. Les liens mènent aux fiches des auteurs. Compatibilité UE 5.9, licences et contenu précis à contrôler avant utilisation. Aucun achat ni téléchargement.

| Besoin | Premier choix | Deuxième choix | Troisième choix |
|---|---|---|---|
| Chien abaissé | 18/20 [German Shepherd Dog](https://www.fab.com/listings/9365a2ea-535d-423a-a31b-1aedd002b50f) · attaque listée | 17/20 [German Shepherd K9](https://www.fab.com/listings/6a2c189e-f9db-4d2e-81f4-5a87d7e6c21b) · variante police | 16/20 [Animalia German Shepherd](https://www.fab.com/listings/f4d98a0f-6a16-49d9-ab3b-54c453a7d965) · animations à adapter |
| Grognement | 18/20 [The Animal Symphony – Dogs Vol 1](https://www.fab.com/listings/d9103c3c-e72a-423d-bda7-21365ab4fe08) · plusieurs chiens | 17/20 [Animal Sound Effects 253](https://www.fab.com/listings/31c3c53d-3787-42e2-83f2-2c6d06b3b133) · prises isolées | 12/20 [Small Barking Dog](https://www.fab.com/listings/9151c99f-d96d-438b-ba65-87695f62e7eb) · plus petit gabarit |
| Pied à la porte | 18/20 [Free Interaction Animation](https://www.fab.com/listings/db51ee37-e209-4834-a7f5-7e71c14011ad) · coups gauche et droite | 17/20 [MC Doors Animation Pack](https://www.fab.com/listings/38cfa3bb-94e1-49bc-a2fa-6c8a748bcfbe) · effractions | 13/20 [Door Interaction Animation Pack](https://www.fab.com/listings/d8c73e20-c243-4c33-99d7-03d3c773e066) · vérifier le mouvement du pied |
| Bouclier reculé | 17/20 [Riot Police Character](https://www.fab.com/listings/e02052c3-89f8-4b25-962f-4bf0b46392b0) · équipement, recul à adapter | 15/20 [ToonTastic Police & Security](https://www.fab.com/listings/6a285b49-849a-4fd7-92ba-5cdc828077f1) · accessoires stylisés | 12/20 [Police Shield FPS Animation Pack](https://www.fab.com/listings/291e2de8-fa9b-4ee2-9e2c-97efca26a3c8) · vue du porteur, geste extérieur à prévoir |

Pour le bélier, réutiliser les phares et le moteur de la voiture dès qu’une intention de charge existe. Un accident ne doit pas déclencher l’annonce après le choc. Pour le métal et les coups à la porte, écouter d’abord les sons physiques disponibles dans le projet.
