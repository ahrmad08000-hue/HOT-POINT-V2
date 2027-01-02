# DA12 · Ville-Neuve avec Bob · en cours, 02/01/2027

Départ c88f4ebef. DA3 et palette B, image A de DA5, décisions du 02/01. Préserver les accès, la météo, la conduite, les lots DA4 et DA7. Pas de généralisation du témoin avant 16/20 donné par Ahrmad.
Méthode retenue avant intervention
- Reprendre photos_jeu.py, photos_da7.py et les cotes de fournil.py. Caméra fixe, contrôle de position, même profil isolé, UE 5.9 en jeu hors écran. Risques de variation de circulation, pluie et exposition. Examiner aussi les défauts de nuit et en mouvement. Aucun réglage DA11 expérimental installé.
- Recalculer par polygones du plan réel et isoler les cas ambigus. Les lignes CSV sont des données de construction, pas des preuves en jeu.
- [Bob](https://github.com/bndrwe/bob), version locale 2.0, spec et skill du dépôt. Contrôler le témoin existant, séparer les parties, vérifier avant tout import. Aucun nouveau modèle hors Bob.
- Réemploi des pièces de la boutique validées pour essai dans DA7, sans réécriture des paquets. Vérifier les dimensions, le passage, les tests DA7 et le profil de jeu avant livraison. Règles UE 5.9 de .agents/ue-project-context.md.

## Inventaire vérifié

Le GDD maître du 02/01 et VILLE59 priment sur les 40 + 5 minutes et le 7 contre 7 du README. Ville de 59 minutes, 10 voleurs et 5 policiers. Le test historique à 14 n'est donc pas une recette de charge actuelle. Conserver DA9 et sa nuit de 13 minutes. Pas de serveur permanent, titre et QG seuls par le lanceur. Bob prime sur les anciennes prescriptions de modélisation. DA11 est une expérience ouverte. Les choix historiques de DA3, DA5 et DA7 n'autorisent aucune diffusion du témoin.

Les 1 018 centres et dimensions correspondent à un seul secteur chacun dans les polygones de Quartiers.csv. Le champ quartier seul aurait mélangé les Halles et le centre. La baisse de 10 lignes depuis DA2 correspond à 119 îlots fermés remplacés par 109 modernes. Le marché reste distinct. 734 lignes sur 1 018, soit 72,1 %, portent encore CENTRE_ILOT_FERME. Ce libellé ne prouve pas une identité des maillages. Le contour moderne d'indice 40 comporte le coin du Fournil (-155,86 m, 18,77 m), soit BAT_2041, lieu HALLES_B042.

| Secteur | Centres audités | Îlots fermés | Témoins modifiés | Bâtiments validés ici | Repère de jour à 14 h |
|---|---:|---:|---:|---:|---|
| Halles | 110 | 0 | 2 | 0 | 95_halles_dessus |
| Centre et plage | 356 | 331 | 0 | 0 | C1_place_centre_ouest |
| Gare | 245 | 215 | 0 | 0 | G0_gare_face |
| Vieille ville et colline | 197 | 188 | 0 | 0 | 76_ruelle_vieille_ville |
| Faubourg du Port | 97 | 0 | 0 | 0 | 77_rue_du_port |
| Port, entrepôts, parc de l'Arc | 13 | 0 | 0 | 0 | 47_port |

Données des bâtiments 100 %, interventions localisées 2/1018 (0,20 %), validation intégrale 0 %. Les vues des six secteurs ne permettent pas de certifier chaque bâtiment. Les tuiles indicatives découlent du centre et du découpage de sol.py. Les faces peuvent relever de plusieurs tuiles ou d'un équipement spécialisé. Ne pas s'en servir comme liste d'édition automatique. 115 tronçons, 24,528 km de lignes, 169 nœuds et 271 arêtes, graphe régénéré en mémoire identique au JSON. Aucune erreur ni remarque de Plan.controler. Cela ne couvre ni les ressauts du modèle 3D ni les parcours à vitesse réelle. Largeur de ligne CSV à examiner sur 7 lignes de Cassables et 2 d'Objets3D, sans modification des données.

## Étude des volumes à confronter à la rue

À partir des fonctions de découpe, de retrait et de couronnement de moderne.py, étudier ces douze familles avant de décliner une rue. Garder les implantations, portes et gabarits de passage. Aucune famille nouvelle produite ou approuvée à ce stade.

| Rue | Première famille | Seconde famille | Point à préserver |
|---|---|---|---|
| Halles | Angle à deux travées et loggias | Galerie d'arcades sur cour | Perspective vers la nef et livraison |
| Centre | Résidence à terrasses en gradins | Hôtel sur socle traversant | Vue mer, accès du front de mer |
| Gare | Tour en retrait sur socle de bureaux | Îlot de bureaux à atrium | Parvis et quais |
| Vieille ville | Maison étroite à génoise | Maison en escalier adossée à la pente | Marches et seuils |
| Faubourg | Atelier à cour latérale | Logements sur porche de garage | Passage de service |
| Port | Halle à sheds | Magasin sur quai à pignons décalés | Circulation des engins |

## Reproduction

Depuis la racine, python -I -B puis le chemin indiqué. Pour Unreal, même réservation que CONSIGNE.md et un dossier neuf par série.
- Tools/ville_neuve/inventaire_da12.py régénère Saved/Claude/DA12/batiments.csv et inventaire.json. Modifier uniquement TASKS/DA12-suivi.json pour l'avancement par ID. Les huit états sont dans ETATS. Un champ Bob vide signifie qu'aucun remplacement Bob n'est rattaché à cet immeuble.
- Tools/bob/controler_corbeille.py puis la même commande avec --export après inspection des vues. NumPy de Saved/Claude/TM6/deps. Sous Saved/Claude/Bob/DA12, groupes statiques sans caméra, empreinte du script et des réglages, vérification des volumes, normales, orientation, indices, UV et dimensions. modele.glb garde les cinq pièces avec dépliage. palette.glb échantillonne une case par couleur et matière via --merge, sans UV de lumière. Ne pas appliquer ce regroupement aux portes, vitrines ou accessoires interactifs. Rue 1 252, quai 1 300, passage 1 156 triangles. La collision proposée dans export.json sert à contrôler les cotes. La scène avec personnage et voiture reste à faire. Le dépôt contient M_FAC_Stylise et plusieurs parents M_VN, pas de M_HP_Stylise trouvé sous Content. Aucun ajout de shader.
- Tools/ville_neuve/photos_da12.py avec le nom du lot, option --bas pour les quatre contrôles légers. Les 37 autres vues sont en Épique. Avant = avant et bas_avant, intermédiaire = apres, référence de cette passe = final et bas_final. Les PNG et journaux sont dans Saved/Claude/DA12. Tools/ville_neuve/galerie_da12.py contrôle chaque paire et génère Ville-Neuve.html et mesures.json. Prises en mode HotPointJeuGameMode sur L_VilleNeuve, 3440 × 1440, angle 90°, TSR à 100 %, ombres virtuelles coupées, Lumen actif en Épique et coupé en Bas, profils isolés. Le jeu reste en mouvement entre les prises.

## Résultat de la passe et avis artistique

Les modifications de la carte se limitent à deux témoins. Chêne et objets déjà dans le jeu, 22 produits et accessoires, 4 moulures, 216 poses au total en 27 séries sans collision contre 190 en 18 séries au départ. Cinq pièces sur le marbre haut à 128,5 cm du seuil, deux tablettes à 139 et 185 cm. L'éclairage du pan passe de 32 à 24 cd, celui de la vitrine gauche est à 16 cd sous le store. Les deux sources suivent HP_Nuit. Les deux points des primeurs passent de 68 à 8 cd. Les porches et le cycle ne changent pas. Le journal de chaque lot final retrouve les deux points et les sept lampes existantes du Fournil. Pas de modification de la foule, des portes, des parties, des véhicules ou des cartes binaires.

Choix après comparaison avec les deux vues A de DA5. Première passe à 14 cd sur les fruits, 11 cd à gauche. Fruits encore blanchis et vitrine peu présente, pain trop régulier. Deuxième passe avec les réglages ci-dessus, correction du dernier intervalle de 34 cm sur le comptoir signalé en relecture, taille et orientation des pains variées. Relecture des images en Bas et Épique. À 23 h sous la pluie, gris médian dans la vitrine gauche (x 1220 y 860, 130 × 165), Épique 43 → 74 et Bas 29 → 44. Sur le panneau du marché (x 1200 y 475, 1040 × 200), Épique 222 → 153 et Bas 180 → 82. Niveaux 8 bits, effets de la circulation et de l'exposition non isolés. Les gouttes se voient sous la nef et les tonneaux restent anguleux. Les deux côtés du Fournil restent inégaux.

### Notes provisoires sur les cadrages uniquement

Avis interne sur les vues de jour du tableau précédent et, aux Halles, les vues supplémentaires de la galerie. Les points non démontrés, dont le mouvement des cinq autres secteurs, ne sont pas crédités. Pas de note de réception d'un secteur, ni de note du créateur. Un échantillon de rue peut ignorer les pires défauts d'un quartier.

| Vue | Architecture /3 | Matières /3 | Lumière /3 | Détail /2 | Cohérence /2 | Identité /2 | Végétation /1 | Vie /1 | Lecture /2 | Raccords /1 | Total /20 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Halles | 2 | 1,5 | 2 | 1,5 | 1,5 | 1,5 | 0,5 | 0,5 | 1,5 | 0,5 | 13 |
| Centre | 1 | 1 | 2 | 1 | 1 | 1 | 0,5 | 0 | 1,5 | 0,5 | 9,5 |
| Gare | 2,5 | 1,5 | 2 | 1 | 1,5 | 2 | 0,5 | 0 | 1,5 | 0,5 | 13 |
| Vieille ville | 1,5 | 1,5 | 2 | 1 | 1,5 | 1,5 | 0,5 | 0 | 1,5 | 0,5 | 11,5 |
| Faubourg | 1 | 1,5 | 2 | 1 | 1 | 0,5 | 0,5 | 0 | 1,5 | 0,5 | 9,5 |
| Port | 1 | 1 | 1,5 | 0,5 | 1 | 1,5 | 0,5 | 0 | 1,5 | 0,5 | 9 |

Hors Halles, aucune correction visuelle cette passe. Centre, pelouse uniforme et kiosque isolé, vérifier le front de mer. Gare, silhouette réussie mais parvis vide et palmier dans l'axe, tester la dépose. Vieille ville, pignon plat et transition de la ruelle, reprendre les tableaux de fenêtres. Faubourg, gabarits très proches et rue peu typée, vérifier les ateliers et cours. Port, grues et pavillon trop sommaires, revoir les silhouettes et les appuis sur quai.

Carte de repérage via Tools/ville_neuve/carte_da12.py. Pour prioriser la visite, 318 paires de même famille et secteur, centres à 35 m au plus, même nombre de niveaux, écart de hauteur ≤ 1 m et de longueur et profondeur ≤ 2 m. Par secteur dans l'ordre, 11, 125, 68, 109, 5, 0. Une paire est une alerte à regarder, pas une preuve de doublon.

### Contrôles techniques

UE 5.9.0 CL 61469031, compilation de HotPointEditor Development réussie. 27/27 réussis, dont quatre avec avertissements, Saved/Claude/DA12/tests/rapport_tests/index.json. Filtre HotPoint.DA7+HotPoint.TM2.Tables+HotPoint.TM2.Suites+HotPoint.TM2.Trottoirs+HotPoint.TM3.Vitres.Reseau+HotPoint.TC4.Options+HotPoint.TM3.Ciel+HotPoint.TG4+HotPoint.TM3.Casse. Réseau local de test uniquement. À suivre, 142 avertissements NetPackageMap, 14 poses à actualiser, navigation, physique, 35 apparitions refusées, LOD de la douille 9 mm. Au lancement de Python, six erreurs de liaison Narrative déjà présentes avant. Tests Python du plan 16, formes 21, vitrines 6, test_moderne.py réussi sur 683 cas générés. Les 683 ne sont pas des bâtiments contrôlés sur la carte.

Essai Bob dans un éditeur vierge dédié seulement, lancé sur /Engine/Maps/Entry avec DA12_IMPORT=1 dans son environnement, -DA12ImportSeul -RenderOffScreen -unattended et un port MCP libre. Envoyer Tools/bob/essai_import.py par Tools/mcp_unreal.py après initialisation. Ce contrôle ferme son propre éditeur. La réponse MCP peut alors être annulée. Exiger les trois résultats frais sans erreur dans Saved/Claude/Bob/DA12/import_ue.json et FOURNIL CONTROLE OK dans le journal éditeur. Aucun paquet enregistré. GLB rue 54 × 54 × 82, quai 62 × 62 × 94, passage 48 × 48 × 71 cm. Base à zéro, une enveloppe NDOP10_Z par objet, vérifiée via get_convex_collision_count après un premier échec du compteur de primitives. Un matériau M_VN_Facade instancié avec la palette de chaque modèle. Restent à juger le rendu des matières sur place, les contacts avec piétons et voitures et la pertinence des implantations.

Tools/ville_neuve/parcours_da7.py DA12_film --niveaux --soir puis verifier_parcours_da7.py DA12_film dans le même dossier d’outils. Sur L_VilleNeuve, 630 images à pas fixe pour parcours.mp4, 97 par vue pour le comparatif seuil.mp4. Entrée et sortie du marché, accès au Fournil et deux prises en voiture. Déplacement entre les points extrêmes 48,6 m et 48,2 m. Le joueur dépasse le seuil de 4,28 à 4,65 m et la caméra de 0,95 à 1,32 m suivant la qualité graphique. Contrôle en éditeur des trajets, murs, comptoir et vue du vendeur réussi. Contraste trop fort sur les vêtements au porche et devant le four, pneus sombres et reflets rouges au retour. Ni parcours continu ni poursuite avec policiers. Reprendre le raccord marché, rue et boutique sous la pluie avant de demander une note sur la boutique.

Tools/ville_neuve/mesures_da12.py cout. Prises dans le mode FPS, caméra fixe à 10 m du Fournil à 23 h sous la pluie, Épique, TSR 100 %, jeu hors écran. Dimensions contrôlées sur les PNG. Deux fenêtres courtes de CsvProfile après stabilisation, sans limite de cadence ni synchronisation verticale. Moyenne et inverse du temps moyen des 1 % d’images les plus lentes, calculés sur FrameTime. Résultats dans Saved/Claude/DA12/cout/bilan.json.

| Sortie | Images | Durée | FPS moyens | FPS 1 % bas | GPU médian |
|---|---:|---:|---:|---:|---:|
| 1920 × 1080 | 765 | 8,04 s | 95,2 | 75,9 | 9,11 ms |
| 2560 × 1440 | 624 | 8,03 s | 77,7 | 40,4 | 11,33 ms |

Sous les deux cibles historiques en 1440p. Pas de référence chronométrée avant modification, de mesure mémoire dédiée ni de charge multijoueur. La vidéo à pas fixe ne renseigne pas sur les performances.
