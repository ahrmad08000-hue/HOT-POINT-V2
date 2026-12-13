# Tools/joueur — le joueur à pied sur le pack RPG_Engine (session Joueur, fiche `TASKS/TJ1-joueur-rpg-engine.md`)

Le pack du créateur est copié dans `Content/RPG_Engine` (hors Git). **L'original du créateur + les scripts de ce dossier = le pack corrigé, à tout moment** : rien de ce qui a été corrigé ne dépend de la copie.

## Remettre le pack en état

```
.\Tools\joueur\tout_corriger.ps1             rejoue toutes les corrections sur la copie du projet (sans danger si déjà faites)
.\Tools\joueur\tout_corriger.ps1 -Recopier   repart d'une copie neuve de l'original, puis corrige
```

Ordre (un script par défaut ou par réglage, numéros de la fiche) :

| Script | Quoi |
|---|---|
| `corriger_pack_01_compilation_584.py` | les 4 Blueprints du pack qui ne compilent plus en 5.8.4 (Mutable, animation contextuelle, deux additions de vecteurs) |
| `corriger_pack_03_carte_inconnue.py` | un niveau absent de la table des cartes du pack bloquait tout le démarrage (écran de chargement sans fin) |
| `corriger_pack_04_apparence_simple.py` | corps du joueur figé bras écartés : apparence de départ en maillage simple (le chemin Mutable perd son reciblage en 5.8) |
| `corriger_pack_07_message_anglais.py` | le message anglais affiché en permanence sur le bord gauche de l'écran (« PRESS TAB… ») est replié |
| `corriger_pack_06_minicarte_sans_bornes.py` | la mini-carte ne suivait pas le joueur dans une carte sans les « bornes » du pack (son minuteur n'était lancé que dans la boucle sur ces bornes) |
| `regler_pack_08_kit_depart.py` | équipement de départ du joueur : pistolet et fusil avec leur chargeur, munitions |
| `styler_pack_09_interface.py` | première passe sur l'interface (façon Fortnite, ROB RUN) : barres de vie et d'énergie arrondies, chiffres en gras à liseré, fond arrondi des munitions, mini-carte ronde de notre ville ; faim, soif, niveau et expérience du pack repliés |
| `regler_pack_10_touches_hors_jeu.py` | les pouvoirs du pack qui ne sont pas notre jeu (odorat, télékinésie, téléportation, visions, scanner, escouade, danse, sauvegarde…) n'ont plus de touche ; rien n'est supprimé |
| `brancher_pack_11_endurance.py` | la course du pack obéit à notre endurance tenue par le serveur (sa fonction « CanSprint » demande `UHotPointPackJoueur::PeutCourir`) ; après la compilation du projet |
| `brancher_pack_12_endurance_stricte.py` | essoufflé : l'allure du pack devient la marche (« GetDesiredGait ») et l'écart est refusé (« AC Can Dodge ») ; le saut est refusé par notre code |
| `regler_pack_13_table_du_tir.py` | la table du créateur « ce qu'on peut faire selon le mouvement », réglée dans la table d'états du pack (`DT_CharacterStates`) : 16 règles, valeur d'avant au journal |
| `faire_interface_jeu.py` | les pièces de NOTRE interface de jeu (`/Game/HotPoint/Interface`, dans Git) : carte de la ville le nord en haut, matière de la mini-carte ronde, `Data/Interface/CarteVille.csv` |

Le n° 2 n'existe plus : c'était une hypothèse fausse, annulée (fiche). Notre code a aussi une garde : nos tenues (TP1) ne se posent plus que sur notre personnage (`Source/HotPoint/Personnages/HotPointApparenceEtat.cpp`).

`styler_pack_09_interface.py` fabrique ses propres pièces dans `/Game/RPG_Engine/HotPoint/Interface` (hors Git comme le pack, refaites à chaque passage) : la carte de la ville (`dessiner_carte_ville.py`, dessinée depuis `Data/VilleNeuve`, sans Unreal ni bibliothèque d'image), trois matières d'interface, et la ligne `L_VilleNeuve` de la table des cartes du pack. Les matières gardent les noms de paramètres du pack : ses graphes les pilotent sans changement.

## Les lanceurs

- `Tools\Jouer.bat` : le lanceur du créateur. Depuis le 14/11 au soir il ouvre le joueur du pack RPG_Engine dans la ville.
- `Tools\joueur\Jouer_base.bat` : l'ancien lanceur (notre personnage de base, voitures, police), gardé pour revenir en arrière.
- `Tools\joueur\Jouer_pack_brouillon.bat` : la ligne d'essai d'avant la bascule (même ligne que `Jouer.bat`, sans le masquage des messages du moteur).

## Lire le pack sans ouvrir l'éditeur

- `lancer_script.ps1 -Nom <script>` : lance un script de ce dossier dans Unreal sans écran.
- `lire_graphes.py` : écrit en texte les nœuds des graphes demandés (`Saved/Claude/TJ1/lire_demande.txt` → `lire_sortie.txt`).
- `analyser.py graphes | flux "<graphe>" | amont "<titre>" | noeud "<titre>"` : lecture compacte de cette sortie.
- `lister_variables.py` : variables et fonctions d'un Blueprint par mots (`lister_demande.txt` → `lister_sortie.txt`).
- `lire_ecrans.py` : l'arbre des écrans (Widget Blueprints) demandés (`ecrans_demande.txt` → `ecrans_sortie.txt`), par l'outil UMG du moteur ; `analyser_ecrans.py [mot]` : lecture compacte, une ligne par élément.

## Contrôler en jeu, sans fenêtre

```
.\Tools\joueur\controle.ps1 -Script controle_pack [-Dossier essai_createur]            Tools\Jouer.bat, le vrai lanceur : le joueur du pack dans la ville
.\Tools\joueur\controle.ps1 -Script controle_pack -Carte /Game/RPG_Engine/Map/L_FeaturesOverview_WP     le même sur la carte du pack
.\Tools\joueur\controle.ps1 -Script controle_base -Lanceur Tools\joueur\Jouer_base.bat  l'ancien lanceur : notre personnage de base, la voiture
python -I -B Tools/joueur/mesurer_son.py Saved/Claude/TJ1/<dossier>/son_tirs.wav <seconde du premier tir>   le son des tirs, mesuré
```

Les scripts de contrôle appuient sur les vraies actions d'entrée du pack (viser, tirer, molette) et écrivent des sondes au journal (`Saved/Claude/TJ1/<dossier>/journal_<rôle>.log`, lignes « TJ1 »). `controle_pack.py` enregistre aussi la sortie du son pendant les tirs (`son_tirs.wav`) et écrit au journal la seconde du premier tir (ligne « SON »).

Autres contrôles : `controle_enquete.py` (sons vraiment joués, champ de vision, rechargement pas à pas), `controle_essai2.py` (les 6 défauts de l'essai du 14/11 et notre interface : tirs jusqu'au quart, R, course jusqu'à l'essoufflement, champ de vision, états d'essai du dessin, page des réglages), `controle_armes.py` + `planche_armes.ps1` (le changement d'arme vu de face, image par image, mis en planche). `controle_mouvements.py` (inventaire des mouvements du pack : états, montages, tir pendant chaque geste), `controle_touches.py` (touches d'armes pressées au niveau du contrôleur : AZERTY, QWERTY, molette, demandes rapprochées), `controle_essai3.py` (recul mesuré, réticule, course jusqu'à l'essoufflement puis saut et écart essayés). `controle.ps1 -Ecran 3440x1440` change la taille demandée (sans effet sur les captures sans fenêtre, constat du 14/11).

## Essai à deux joueurs (réplication)

```
.\Tools\joueur\essai_deux_joueurs.ps1 [-Carte /Game/VilleNeuve/L_VilleNeuve]
```

Lance un serveur en écoute puis un client sur ce PC, sans fenêtre, avec la sonde `controle_reseau.py` : chaque machine écrit ce qu'elle voit (places, vie, arme, munitions) dans `Saved/Claude/TJ1/reseau/journal_serveur.log` et `journal_client.log` (lignes « TJ1 RESEAU »). Les deux jeux sont fermés à la fin.
- `corriger_pack_14_panneau_tab.py` : la touche TAB n ouvre plus le panneau de developpement en anglais du pack (3e essai, 14/11).
- `brancher_pack_16_chaleur.py` : notre chaleur portee par le joueur du pack : notre etat de joueur (Core/HotPointEtatJoueur) inscrit dans le mode de jeu du pack ; chaque tir du pack (« Spawn Shot Effects - ALL » et « ... No Hit - ALL », diffuses par le serveur) appelle `UHotPointPackJoueur::TirDuPack`, qui declare le tir comme delit chez le serveur (regle des rafales de nos armes). Dans `tout_corriger.py`.
- `programmes/chaleur.txt` : programme de controle de la chaleur (un tir de pistolet, trois rafales de fusil, attente), a copier dans `Saved/Claude/TJ1/menus_programme.txt` puis `controle.ps1 -Script controle_menus -Dossier chaleur` ; la commande `HotPoint.JoueurPack.Chaleur` ecrit la chaleur du joueur au journal (lignes « TJ1 CHALEUR »).
- `styler_pack_17_point_rouge.py` : le fusil vise par UN SEUL point rouge, sur la vitre de son collimateur (matiere MI_Collim_1 : texture `T_HP_PointRouge` fabriquee par le script, couleur rouge) ; plus rien n est dessine sur l ecran en visee. Dans `tout_corriger.py`.
- `mesurer_point.py <captures>` (hors Unreal) : ou tombe le point rouge sur l image, en pixels du centre de l ecran ; `controle_visee.py` avec `Saved/Claude/TJ1/cale.txt` (une ligne « droite haut » par reglage) prend les captures sur fond de ciel.
- `controle_saut.py` : le tir pendant le saut simple et le double saut (etats du pack image par image) ; `regler_pack_13_table_du_tir.py` porte la regle du 15/11 (tir interdit seulement pendant l impulsion du double saut : notre etiquette `HotPoint.ImpulsionDoubleSaut`, posee 0,30 s par le code).
- `lire_viseur.py`, `lire_matiere.py`, `lire_texture.py` : lecture seule des matieres, du graphe d une matiere et des textures de notre copie du pack.
- `controle_visee.py` + `planche_visee.ps1` : la visee dans le viseur et le choix de la vue, mesures (ecart axe du regard / reticule du viseur) et captures par arme ; si `Saved/Claude/TJ1/etude.txt` existe, essaie aussi le clic molette du pack. Depuis le 15/11 il mesure aussi : le canon par rapport au regard, la hausse et le guidon, le coup de recul de l arme, la vue a la hanche a la 1re personne (marche, course, regard haut et bas, recharge) et la place de l oeil image par image ; `Saved/Claude/TJ1/marche.txt` : seulement cette partie ; `Saved/Claude/TJ1/pivot.txt` : releve de la place de l oeil lie a l arme pour sept hauteurs de regard (calage du pivot du buste).
- `verdict_visee.py <dossier>` (hors Unreal) : lit le journal d un passage de `controle_visee.py` et dit VERT ou ROUGE pour chaque critere de la visee (canon sur l axe du regard, roulis, mire au centre en pixels, arme centree, hauteur de l oeil visee = hanche, retour apres une rafale, oeil qui ne bouge pas avec les mains).
- `planche_reference.ps1 -Dossier mire -Cases "6:visee:Fusil, visee", ...` : planche sans bandes noires, nos captures avec en jaune les proportions relevees sur de vrais jeux de tir (genres : visee, pistolet, hanche).

## Pack de menus du createur (Content/UltimateMenu, copie hors Git ; original : Assette/Exemples/Ultimate Menu System 4.27)

Copie : robocopy du dossier Content/UltimateMenu de l original, puis `python -I -B Tools/nettoyage/nettoyer_pack.py Content/UltimateMenu`. Puis, dans l ordre :

- `menus_10_socle.py` : l instance de jeu du joueur herite de celle des menus ; pause et erreur reseau du pack neutralisees ; ecran « en jeu » vide.
- `menus_11_ecrans.py` : pause et reglages du pack en francais avec notre contenu ; barres `HP_<Cle>` reliees a nos reglages (UI/HotPointMenusPack).
- Lecture seule : `menus_01_inventaire.py` (compilation en 5.8.4), `menus_02_lire_donnees.py`, `menus_03_lire_elements.py`, `lire_outils.py`.
- Controle : `controle_menus.py` (programme d etapes dans `Saved/Claude/TJ1/menus_programme.txt`). Le menu du pack s active par `HotPoint.MenusPack.Actif 1`.
- Les scripts 10 et 11 ne sont pas encore dans `tout_corriger.py` (a ajouter une fois le menu prouve).

## Essai serveur dédié + 2 clients (15/11)

```
.\Tools\joueur\essai_serveur_dedie.ps1
```

Lance un serveur dédié puis deux clients sur ce PC, sans fenêtre (environ 2 min 30). Journaux : `Saved/Claude/TJ1/dedie/journal_dedie.log`, `journal_client1.log`, `journal_client2.log` (lignes « TJ1 RESEAU » ; lignes « Sent RPC » : les appels réseau que chaque machine envoie). Le serveur écrit par notre code (`HotPoint.JoueurPack.JournalReseau 1`), les clients par la sonde `controle_dedie.py` ; une seule horloge, celle du serveur. À la fin, seuls les trois processus lancés sont fermés (par leur numéro) : jamais un autre Unreal.

Deux corrections vont avec : `corriger_narrative_serveur.py` (hors Unreal, puis recompiler : sans elle un serveur dédié plante au démarrage dans un menu d'éditeur de Narrative Pro) et `corriger_pack_18_canaux_de_trace.py` (dans `tout_corriger.py` : les rangs de canaux de tracé du pack, sans elle aucune balle du pack ne touche rien). Le branchement `brancher_pack_19_tir_serveur.py` (dans `tout_corriger.py` aussi) fait décider les dégâts par notre serveur : lignes « TIR de … ACCEPTE / REFUSE » du journal du serveur. Options : `-Retard 100` (retard simulé chez le client 2, 100 ms dans chaque sens), `-SansRembobinage` (le serveur ne remonte pas les cibles : pour comparer), `-Dossier` ; bilan chiffré d'un passage : `.\Tools\joueur\bilan_dedie.ps1 [-Dossier dedie]`. Jeu seul : `controle_regression.py` (armes, recharge, ÉCHAP, touche E, balle sur mur, voiture, civil) et `programmes/mort_seul.txt`.

## Une seule vie : la nôtre (point e1, 15/11)

Le joueur du pack porte notre santé (`UHotPointSante`, posée par le serveur) ; la vie du pack la suit (`UHotPointJoueurPackSysteme::AccorderVie`, règle `FHotPointVieCommune`). Aucun script de correction : rien n'est changé dans le pack.

- `programmes/vie_seul.txt` : contrôle en jeu seul (dégâts par le pack, 16 s sans remontée, dégâts à notre santé, mort, clic sur « RESPAWN », retour, fusil repris) ; à copier dans `Saved/Claude/TJ1/menus_programme.txt` puis `controle.ps1 -Script controle_menus -Dossier vie_seul`.
- `bilan_vie.ps1 [-Dossier dedie]` : sur un passage de `essai_serveur_dedie.ps1`, notre santé et la vie du pack de chaque joueur, vues par chaque machine, et le nombre de remontées. À t+49 le serveur met à zéro notre santé du 1er joueur ; à t+52 un client mort clique « RESPAWN » ; relevé 6 s vraies plus tard.
- Commandes : `HotPoint.JoueurPack.BlesserSante <points>` (notre santé du joueur local, chez le serveur), `HotPoint.JoueurPack.Blesser <points>` (fonction de dégâts du pack), `HotPoint.JoueurPack.EtatJoueur <nom>` (écrit notre santé ET la vie du pack).
- Réglage : `HotPoint.JoueurPack.GarderEquipementALaMort` (1 : le joueur revient avec ses armes ; 0 : mort d'origine du pack, tout tombe au sol). Provisoire, en attendant les règles de la mort.
- Python : `unreal.HotPointPackJoueur.sante_de(acteur)` rend notre santé telle que la machine la connaît (-1 si l'acteur n'en porte pas).

## Le joueur du pack et nos voitures (point e2, 15/11)

Composant `UHotPointConduitePack` (code seulement : rien n'est changé dans le pack ni dans la voiture).

- `controle_voiture.py` : jeu seul, sans fenêtre (`controle.ps1 -Script controle_voiture -Dossier voiture_seul`) : vol d'une voiture garée à la voie libre, gaz, frein, descente, fusil, remontée, saut en roulant.
- `essai_serveur_dedie.ps1 -Deroule voiture -Dossier dedie_voiture` : serveur dédié + 2 clients ; le serveur (`HotPoint.JoueurPack.JournalReseau 2`) pose le 1er joueur à 1,2 m d'une voiture garée, le 2e à 5 m ; sonde `controle_dedie_voiture.py` (le client 1 conduit, le client 2 regarde) ; bilan : `bilan_voiture.ps1`.
- `HotPoint.JoueurPack.EtatJoueur <nom>` écrit aussi « TJ1 ETAT VOITURE » quand le joueur est au volant ; le serveur écrit « TJ1 VOITURE » à chaque montée et descente.
- Réglage : `HotPoint.JoueurPack.VoitureMargeReseauCm` (150 : distance tolérée par le serveur en plus de `distance_interaction_cm`).
- Python : `unreal.HotPointPackJoueur.voiture_de(acteur)` rend la voiture conduite par ce joueur, telle que la machine la connaît.
- Pièges : une voiture garée a souvent un véhicule juste devant elle (elle patine sur place : choisir une voiture à la voie libre) ; un acteur n'a pas `is_hidden()` en Python (lire la propriété `hidden`) ; `pc.get_controlled_pawn()`, pas `get_pawn()`.

## Le gilet (point e3, 15/11)

- `programmes/gilet_seul.txt` : contrôle en jeu seul (gilet mis, dégâts encaissés, mort, retour) ; à copier dans `Saved/Claude/TJ1/menus_programme.txt` puis `controle.ps1 -Script controle_menus -Dossier gilet_seul`.
- `HotPoint.JoueurPack.Gilet <ligne de Data/Armure.csv> [plaques]` met un gilet au joueur local du pack (AUCUN pour l'enlever) ; `HotPoint.JoueurPack.EtatJoueur` écrit aussi le gilet.
- Essai réseau : le serveur met un gilet civil 1 au 2e joueur à t+15 ; `bilan_vie.ps1` écrit les lignes « GILET de ».
- Python : `unreal.HotPointPackJoueur.gilet_de(acteur)` (-1 sans composant).
- Piège : `HotPoint.S13` (photos des lieux) plante `UnrealEditor-Cmd` (pas de rendu) : ne pas le mettre dans un lot en ligne de commande.

## Banc d'essai du saut, partie A (16/11)

Outil d'essai (`Source/HotPoint/Player/HotPointCorpsEssai`), rien du pack n'est modifié ; réglage « d'origine » par défaut.

- En jeu : **F6** passe au réglage suivant de `Data/Corps.csv` (d'origine, entre-deux, cible) ; le nom s'affiche en haut à gauche.
- `HotPoint.JoueurPack.Corps [numéro]` : écrit les valeurs du déplacement du joueur local (« TJ1 CORPS VALEURS »), et choisit un réglage si un numéro est donné. Le jeu écrit chaque saut (« TJ1 CORPS (…) : SAUT … hauteur, montée, en l'air, distance »).
- `controle_corps.py` (jeu seul, `controle.ps1 -Script controle_corps -Dossier corps_A -Images 120`) puis `bilan_corps.ps1 -Dossier corps_A`.
- Réseau : `essai_serveur_dedie.ps1 -Deroule corps -Retard 100 -Dossier dedie_corps` (le retard va au sauteur ; corrections du serveur écrites par `p.NetShowCorrections 1`) puis `bilan_corps.ps1 -Dossier dedie_corps`. **Défaut connu au 16/11 : le réglage n'arrive pas au serveur.**
- Piège : un `.ps1` sans BOM abîme « » et les accents dans un motif de recherche ; n'y mettre que des caractères simples.

- Animations image par image : `controle.ps1 -Script controle_corps_images -Dossier corps_images -Images 60` (jeu ralenti 4 fois, une capture tous les 0,03 s de jeu, caméra en plongée) puis `planche_saut.ps1 -Dossier corps_images -Large 380 -Haut 500 -Pas 3 -Colonnes 7` : une planche par séquence.
- Franchissement volontaire : `controle.ps1 -Script controle_franchir -Dossier franchir -Images 60` ; réglages `HotPoint.JoueurPack.FranchirVolontaire` (0 par défaut) et `FranchirMaintienS` ; la règle est dans `regler_pack_13_table_du_tir.py` (étiquette `HotPoint.FranchirInterdit`).
- Piège : une commande de console lancée par un script Python tourne « en mode script d'éditeur » : une fonction réseau appelée dedans s'exécute sur place et ne part pas vers le serveur. Dans une commande d'essai, noter la demande et l'exécuter à l'image suivante.

- Cadence de l'animation de saut (16/11 : seconde tentative prouvée, `HotPoint.JoueurPack.CadenceSaut` 1 et `CorpsParDefaut` « cible » par défaut ; bilan chiffré : `python -I -B Tools/joueur/bilan_reception.py <dossier>`) : `controle_corps_images.py` filme aussi « saut en tirant », « saut en rechargeant » et mesure la mise en joue (lignes « VISEE ») ; `planche_zoom.ps1 -Dossier <d> -Serie "saut sur place, cible" -De 0.5 -A 1.0 -Sortie <nom>` : toutes les images d'un morceau de séquence, agrandies (pour juger une réception : une planche trop petite m'a fait écrire un constat faux).
- Saut vu par l'autre joueur : `essai_serveur_dedie.ps1 -Deroule corps` : le client 2 vise le sauteur (champ de vision 20°) et le photographie ; planche : `planche_saut.ps1 -Dossier dedie_corps -Journal journal_client2.log -Large 520 -Haut 860 -Pas 1`. Essayé le 16/11 (captures de 888 x 500 : agrandir avec `planche_zoom.ps1 -Journal journal_client2.log -Large 150 -Haut 210 -Bas -35`).
