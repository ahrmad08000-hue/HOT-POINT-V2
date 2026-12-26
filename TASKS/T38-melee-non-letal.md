# T38 — Mêlée et non létal (26/12)

> `Docs/GDD-COMPLET/03` §A et C. Ligne 3 de `REPRISE-2612.md`. **Construit, essais verts ; jamais regardé en jeu ni noté.**

Skills utilisés : aucun nouveau (`ue-performance`, `ue-assets` pour TG5, `balance-check` pour T101).

## Fait

- **A** (clavier AZERTY) frappe avec l'arme de mêlée du sac ; **W** se sert de l'objet non létal. L'arme à feu reste en main (gestes de crosse du pack). Touches modifiables.
- Huit objets en vente et utilisables : matraque, batte, machette, poing américain, hache de pompier, taser, spray, bâton électrique (`Data/Contact.csv`, chiffres égaux au catalogue).
- Code : `Source/HotPoint/Weapons/HotPointContact.*`. Le serveur décide (sac, cadence, charges, cible, mur entre deux) ; cible jugée là où le joueur la voyait ; 6 s de protection après un étourdissement ; jamais son propre camp.
- Police : taser ou spray sur un recherché n'est pas une bavure, même sans sommation ; aucun effet sur un non recherché.

## Trois questions

Abus : enchaîner le taser → 2 cartouches, 40 s de recharge, 6 s de protection. Perdant : 3 s sans défense au plus, jamais tué d'un coup. Identité : la police arrête vivant.

## Preuves

`Saved/Claude/T38/a` et `b` : T38.Regles, T38.Reseau (serveur dédié, 2 joueurs, 100 ms, 1 % de pertes, triches), T31, T27, T36, T60, TL1, TL3, T14 (sauf Catalogue), TG5 verts.

## Reprendre

1. **Rouge : `HotPoint.T14.Catalogue`**, « au moins 150 articles à venir » (`HotPointT14Test.cpp` l.54) : seuil dépassé parce que des objets entrent en jeu. Le remplacer par un contrôle qui ne dépend pas du nombre.
2. Relancer `Tools/economie/rarete.py` avec T109 (huit objets de plus en jeu).
3. Regarder en jeu : geste, écran noir du spray, images des objets au marché, porte ouverte à la hache.
4. Pas faits : bouclier et fusil à bean-bag (modèle 3D), lacrymogène (avec les grenades du joueur actuel, T43).

## Attendu du créateur

Modèles 3D de ces objets (rien n'apparaît encore en main), bruit du taser.
