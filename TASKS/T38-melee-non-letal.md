# T38 — Mêlée et non létal (26/12)

> `Docs/GDD-COMPLET/03` §A et C. Ligne 3 de `REPRISE-2612.md`. **Construit, essais verts, geste regardé en jeu le 27/12 ; pas noté.**

Skills utilisés : aucun nouveau (`ue-performance`, `ue-assets` pour TG5, `balance-check` pour T101).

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

## Reprendre

0. **Mal fait, vu le 27/12** : par ses yeux, le bras cache la moitié de l'écran au début du coup, puis disparaît ; le spray et le taser font le même grand geste que la batte. Refaire un geste court pour chacun (skills `fps-shooter`, `game-feel`, `unreal-animation` à ouvrir avant : ils ne l'ont pas été).
1. Pas regardés : écran noir du spray, images des objets au marché, porte ouverte à la hache, geste vu par un autre joueur en réseau.
2. Relancer `Tools/economie/rarete.py` avec T109 (huit objets de plus en jeu).
3. Pas faits : bouclier et fusil à bean-bag (modèle 3D), lacrymogène (T43).

## Attendu du créateur

Modèles 3D de ces objets (rien n'apparaît en main ; aucun de vos packs n'en contient, cherché le 27/12), bruit du taser.
