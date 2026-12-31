# T38 — Mêlée et non létal (26/12)

> `Docs/GDD-COMPLET/03` §A et C. Ligne 3 de `REPRISE-2612.md`. **Construit ; gestes refaits le 31/12, essais verts, regardés en images ; pas noté.**

Skills utilisés : `ue-performance`, `ue-assets` (TG5), `balance-check` (T101). Le 31/12 : `game-feel` (tout mouvement adouci : arrivée qui ralentit, sortie douce, arrêt à l'impact ; `HotPointBrasMelee::Placer`) ; `fps-shooter` et `unreal-animation` ouverts, aucune règle pour des bras de mêlée.

## Fait

- **A** (clavier AZERTY) frappe avec l'arme de mêlée du sac ; **W** se sert de l'objet non létal. L'arme à feu reste en main (gestes de crosse du pack). Touches modifiables.
- Huit objets en vente et utilisables : matraque, batte, machette, poing américain, hache de pompier, taser, spray, bâton électrique (`Data/Contact.csv`, chiffres égaux au catalogue).
- Code : `Source/HotPoint/Weapons/HotPointContact.*`. Le serveur décide (sac, cadence, charges, cible, mur entre deux) ; cible jugée là où le joueur la voyait ; 6 s de protection après un étourdissement ; jamais son propre camp.
- Police : taser ou spray sur un recherché n'est pas une bavure, même sans sommation ; aucun effet sur un non recherché.

## Trois questions

Abus : enchaîner le taser → 2 cartouches, 40 s de recharge, 6 s de protection. Perdant : 3 s sans défense au plus, jamais tué d'un coup. Identité : la police arrête vivant.

## Preuves

`Saved/Claude/T38/a` et `b` : T38.Regles, T38.Reseau (serveur dédié, 2 joueurs, 100 ms, 1 % de pertes, triches), T31, T27, T36, T60, TL1, TL3, T14, TG5 verts.

## Regardé en jeu (27/12) : trois défauts trouvés et corrigés

- **Le coup ne se voyait pas.** À mains nues, l'animation du pack (ABP_Manny) repose le haut du corps après « DefaultSlot » : le geste passe maintenant par « UpperBody ». Arme en main, le schéma des bras (ABP_FP_ArmsProcedural) ignorait les gestes du corps : `AHotPointJoueurFPS::RelierGestesFPS`.
- **Le rechargement était invisible lui aussi**, pour la même raison (mains : 1 cm de mouvement avant, 50 cm après). Le tir n'est pas relié exprès : sa sensation a été notée par le créateur.
- **La tenue d'un joueur mince ou fort était grise en jeu** : les matières des packs n'acceptaient pas la corpulence. Copies à nous (`Tools/personnages/matieres_morph.py`, `Data/Personnages/MatieresCopies.csv`), originaux intacts.
- `T14.Catalogue` : plus de nombre fixe ; un article est en vente si, et seulement si, son objet est en jeu.
- Outils : `Tools/joueur/seance_photos.py` (jouer une petite séance et photographier), `planche.py`, commande `HotPoint.Contact.Frapper`.

## Refait le 31/12 : les gestes

Cause (mesurée, `Tools/joueur/mesurer_gestes_melee.py`) : depuis le joueur « libre » (27/12 après-midi), à mains nues la couche « UpperBody » ne bouge plus les mains (0 cm) : coup invisible pour tous. Avec « DefaultSlot » les mains bougent mais ne passent jamais devant l'œil (0 % de l'écran). Les animations de coup entières, posées devant l'œil, mettaient torse et dos en plein écran (`Saved/Claude/seances/poses_3112.jpg`).

- **Par ses yeux** (mains nues, 1re personne) : des bras à lui seul (`HotPointBrasMelee.*`), une pose propre (bras tendus) animée autour des épaules. Spray, taser : un bras qui vise. Batte, hache : revers à deux mains. Poing américain : droite puis gauche. Matraque, machette, bâton : revers d'une main. Arrivée 0,08 s, sortie 0,14 s.
- **Pour les autres** : le corps joue une courte fenêtre d'animation, sans avancer (avancée coupée : le joueur n'a pas bougé d'un cm, journal de la séance).
- Durée par objet : `geste_s` dans `Data/Contact.csv`, plus courte que la cadence (contrôlé par T38.Regles). Raison : le milieu reste libre, le geste ne change aucune règle (le serveur décide).
- Arme en main : gestes du pack, inchangés.
- Essai : `HotPoint.Contact.Geste OBJET`. Preuves : `Saved/Claude/seances/gestes_reels_3112.jpg`, `poings_3112.jpg` ; `Saved/Claude/T38/gestes_3112c` (T38.Regles, T38.Reseau) et `gestes_3112` (S13.Tables), verts.
- Le contrôle réseau « ÉTOURDI » échouait une fois : le message peut arriver après l'état (1 % de pertes) ; il attend les deux.
- Limite : la main vient d'une pose de tir, elle reste à moitié ouverte (pas un poing fermé) ; une pose faite exprès la remplacerait (animation à proposer au créateur, 3 choix).
- **Vu par les autres** : T38.Reseau le contrôle (chez le policier, la main du voleur bouge de 129 cm) ; la panne du 27/12 aurait été vue.
- **Magasin** : les huit objets montraient la meuleuse et « Ouvre les portes en force ». Un dessin et une phrase par objet (`HotPointEcranLobby.cpp`) ; `Saved/Claude/seances/marche3_3112.jpg`.
- **Spray** : écran assombri à 99,5 % (à 97 % on reconnaissait rues et silhouettes) ; `subir2_3112.jpg`. Essai : `HotPoint.Contact.Subir SPRAY_POIVRE`.
- **Pas vérifié** : note du créateur ; accroupi.

## Reprendre

1. Porte à la hache : la règle existe (portes blindées, `Data/Acces/TypesSerrure.csv`), mais la ville actuelle n'a aucune porte fermée à clé : rien à voir en jeu tant qu'il n'y en a pas.
2. Relancer `Tools/economie/rarete.py` quand T109 sera construit (huit objets de plus en jeu).
3. Pas faits : bouclier et fusil à bean-bag (modèle 3D), lacrymogène (T43).

## Attendu du créateur

Modèles 3D de ces objets (rien n'apparaît en main ; aucun de vos packs n'en contient, cherché le 27/12), bruit du taser.
