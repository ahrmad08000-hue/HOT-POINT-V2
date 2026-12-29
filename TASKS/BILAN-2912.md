# Bilan du 29/12 — ce qui est branché, ce qui est resté de côté

Demande du créateur : avant tout, savoir si tout ce qui est construit fait bien partie du jeu. Méthode : lecture du code et des réglages, suivi des références de chaque fichier à partir de la carte, des tables et du lanceur, journal, puis tous les essais automatiques. **Rien n'a été modifié dans le jeu.**

## En une phrase

Le cœur du jeu est branché quand on lance `Tools\Jouer.bat` ; en dehors de ce lanceur il ne l'est pas, on ne peut pas jouer à deux depuis le jeu, et environ un tiers de ce qui était prévu n'est pas construit.

## 1. Branché (par `Jouer.bat`)

Ville Neuve (seule carte), joueur à pied à la première personne, tir décidé par le serveur, police IA à pied et en voiture, conduite, circulation, civils, arrestation et prison, argent et prix, salon et ses écrans (QG, marché, garage, planque, compétences, carrière), carte, radio, dossier, indices, serrures et clés, extraction à tout moment, vol aux boutiques, à la banque, à la bijouterie, à l'armurerie, à la cathédrale, sons, météo et nuit.

## 2. Pas branché (le plus grave)

| Trou | Preuve | Conséquence |
| --- | --- | --- |
| Le joueur actuel et les menus ne sont chargés **que par le lanceur** | `Jouer.bat` passe `?game=…HotPointModeFPS` et `GameInstanceClass=UMS_GameInstance` ; le réglage de la carte (`DefaultEngine.ini`) donne `HotPointJeuGameMode`, donc l'ancien personnage | une version à donner, ou un serveur, démarrerait avec **l'ancien joueur et sans les menus** |
| **Pas de jeu à deux** depuis le jeu | aucun code pour héberger ou rejoindre ; le pack de menus a les pages (`WB_HostGame`, `WB_FindGame`) mais elles ne sont pas branchées | ni vous et votre frère, ni 7 contre 7 |
| **Aucune version à partager** | la dernière fabriquée date du 06/12 | rien de récent n'est jouable hors de ce PC |
| `main` sur GitHub n'avance plus | dernier palier le 13/12, 227 enregistrements derrière | aucun palier « tout vert » depuis |

## 3. Construit mais mis de côté

- **Ancien joueur `RPG_Engine`** : 4,2 Go, encore 42 fichiers utilisés sur 7 240 (à déménager, puis retirer).
- **Packs ajoutés jamais utilisés** : `CitySampleVehicles` (7,9 Go, les voitures Fab du 28/12), `Deko_MatrixDemo` (6,2 Go, mobilier de rue), `EasyGameUI`, `FluidFlux` (eau), `TPSFPSCharacterSystemV2`. À peine utilisés : `PoliceAI` (5 sur 331), `HM_Warehouse` (28 sur 628), `Vendors_And_Customers` (20 sur 336 : les clients et vendeurs animés dorment là).
- **Lieux posés dans la ville mais qu'on ne peut pas braquer** : musée, villa, entrepôt, banque internationale, tours de bureaux, parkings, gare, marché, 3 maisons.
- **En cours chez Codex, non enregistré** : police, secours, prison, armes (14 fichiers).
- **Ancienne ville** : retirée le 06/12, en quarantaine (volontaire).
- Trois meubles du commissariat générés mais jamais validés.

## 4. Prévu, pas construit

| Thème | Manque |
| --- | --- |
| Objets | **38 objets sur 212** font quelque chose en jeu |
| Lieux de police (T94 à T100) | règles écrites, rien de construit |
| Accès (T50 à T57) | codes, porteurs et cachettes, cloneur, mandat, courant, établi et recettes |
| Détection (T61 à T64) | détecteurs de la police, radar du voleur |
| Police (T32 à T35) | chien pisteur, négociation, contrôle routier, recoupement, ordres de mission |
| Salon | champ d'essai, contacts et confiance (T24, T25) |
| Éclat (T67 à T78, T92, T93) | masques, événements de ville, vigilance du quartier, mutateurs, balancer |
| Économie | marché d'occasion (T106), tirage des objets (T109, T110) |

« Aucune trace » veut dire : ni fiche, ni code sous ce nom. Une partie peut exister sous une forme plus simple.

## 5. Pas vérifié depuis longtemps

Aucune partie entière de 45 minutes jouée et notée ; aucun essai à deux sur deux PC ; la charge à 14 joueurs n'est pas tenue (dernier constat : 5 au plus sur ce PC).

## 6. Essais automatiques

Passage complet après le branchement (29/12, 22 h) : **472 essais, 10 rouges**, aucun dû au branchement. Trois des dix sont réglés depuis ; **restent 7**.

| Essai rouge | Cause | Suite |
| --- | --- | --- |
| `T02p.Plat.30/.60/.144`, `T02q.Effets`, `T02q.SansAssets` | conduite ; déjà rouges avant le branchement | à reprendre avec les voitures |
| ~~`T03.Livrees`~~ | la table des lieux livrée n'avait pas suivi les 3 échoppes réunies (DA5) | **corrigé par DA5** (`bfa116c40`), vert chez elle |
| `T08a.Tables` | l'essai attend marche 4,1 / course 5 m/s ; la table dit 3,25 / 6,6 depuis TC3 (27/12) | choisir la vitesse, puis aligner |
| `T89.Noms` | les noms des boutiques des Halles se recouvrent sur la carte (DA2, 28/12) | à traiter avec les 12 grandes boutiques |
| ~~`T91.Astuces`~~ | virgule non protégée dans `Astuces.csv` : l'astuce s'affichait coupée | **corrigé**, vert |
| ~~`TS.Charge14`~~ | PC chargé pendant la mesure (2,99 ms) | **vert seul** (0,41 ms sur 0,5) |

## 7. Branché le 29/12 au soir (« Oui, branche »)

Skills utilisés : `ue-gameplay-framework`, `ue-networking`.

| Fait | Comment | Vu |
| --- | --- | --- |
| Joueur actuel sans le lanceur | `HotPointJeuGameMode::InitGame` prend le joueur du pack (`-AncienJoueur` pour revenir) | essai à deux sans `?game=` |
| Menus sans le lanceur | `DefaultEngine.ini` : `GameInstanceClass` = celui du pack ; écran de création du personnage coupé | images |
| **HÉBERGER** | rouvre la ville ouverte aux autres ; l'adresse à donner s'affiche au QG | essai à deux, image |
| **REJOINDRE** | on tape l'adresse (retenue pour la fois suivante), message et retour à la case si ça échoue | essai à deux, image |
| Essais automatiques | ils gardent l'ancien démarrage du moteur (`HotPoint.cpp`) : les menus du pack y écrivaient des erreurs qui les faisaient échouer | 12 sur 12 verts (`S13`, `TM3.Vitres`, `TU1`) |

- **Règle des skills appliquée** : le serveur décide, l'hôte est serveur et joueur à la fois ; essai sur deux programmes séparés, pas dans l'éditeur (`Tools/joueur/essai_deux.py`, 8 points verts).
- **Décision** : l'écran titre montre nos deux boutons, pas les pages `WB_HostGame` / `WB_FindGame` du pack (recherche de salons : il faudrait un service en ligne, donc un compte).
- **Abus / perdant / identité** : l'adresse n'est donnée qu'à qui l'hôte veut (pas de liste publique) ; si l'hôte part, l'autre revient à la case de l'adresse avec un message ; à deux on prépare son équipe au même QG.
- **À savoir** : au niveau 1 les deux joueurs sont voleurs (police au niveau 12), la police est tenue par l'ordinateur.
- **Pas vérifié** : deux PC différents, par Internet (même box seulement ; sinon ouvrir le port UDP 7777), jeu empaqueté, pare-feu de Windows.

## Ce que je propose, dans l'ordre

1. ~~Brancher~~ : fait.
2. **Jouer à deux** : fait sur ce PC ; reste l'essai sur vos deux PC.
3. **Une version à partager**, puis avancer `main`.
4. Ensuite seulement : la boutique témoin ([DA5](DA5-grandes-boutiques-qualite.md)) et le reste.
