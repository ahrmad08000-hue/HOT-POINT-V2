# T16 (+ effets de T39) — L'atelier d'armes et les accessoires

| Champ | Valeur |
| --- | --- |
| Statut | fait et essayé par programme (01/01) ; pas encore essayé par le créateur |
| Agent / modèle | Claude / Sonnet 5.6 |
| Lire | `Docs/GDD-COMPLET/05` §4, `03` §D ; chiffres : `Data/Catalogue/Chiffres.csv` |
| Réseau | le joueur demande, le serveur décide ; ses montages ne partent qu'à lui, les accessoires portés se voient de tous |

Skills utilisés : fps-shooter, balance-check, ue-networking.
- **fps-shooter** : le même modèle d'arme chez le joueur et chez le serveur (`ModeleArme/`) : les accessoires changent ses chiffres des deux côtés, sinon les tirages divergent.
- **balance-check** : chaque accessoire a un coût (dégâts, bruit, temps de visée, place dans l'emplacement) ; aucun ne bat tous les autres de son emplacement.
- **ue-networking** : le client envoie l'intention (monter, démonter) ; le serveur vérifie et répond ; un état répliqué, jamais un message isolé.

## Règles

- 3 emplacements : **bouche**, **optique**, **crosse** (poignée et chargeur compris). On achète au salon, on monte à l'atelier, on démonte quand on veut (retour en réserve).
- **Établi** (planque, commissariat) : niveau 1, 2, 3 = 1, 2, 3 accessoires par arme. Niveau joueur 5, 10, 15 ; 400, 1 200, 3 000 $.
- Un accessoire monté est **sur l'arme** : voleur pas sorti (mort, arrêté) = perdu, même s'il réapparaît dans la partie ; le policier ne perd rien. Le pistolet offert est concerné aussi (sinon : silencieux impossible à perdre).
- Armes et accessoires : `Data/Mods.csv` (colonne `armes`).
- La valeur des accessoires montés sur les armes emportées compte dans la **valeur emportée** (même plafond que le reste) ; revendre la dernière arme d'un modèle rend ses accessoires à la réserve.

## Trous du GDD, décidés ici

| Trou | Décision | Raison |
|---|---|---|
| « Visée +10 % » | mise en joue 10 % plus rapide et 10 % plus juste (15 % pour l'holographique) | un effet qui se sent |
| « Sortie de l'arme » : le joueur neuf n'a pas de temps de sortie | la colonne `sortie_pct` règle le **temps de mise en joue** | sinon la poignée et la crosse stable n'auraient aucun coût |
| « Balancement −20 % » : le balancement ne déplace pas la visée | −20 % de la gêne de la marche **en visant** | utile, mesurable |
| Lunettes sans autre coût que la vue étroite | mise en joue +25 % (×4), +50 % (×8) | sinon ×4 bat tous les viseurs |
| Lunettes sur le fusil de précision (il en a déjà une) | pas de ×4 ni de point rouge sur lui ; la ×8 la remplace | ×4 serait plus large que la sienne |
| Crosse pliante (« tient dans le sac ») | **pas en vente** | le sac ne range aucune arme |
| « Outils de précision » (confiance de l'Armurier), coffre d'armes, râtelier | pas construits | les contacts (T25) n'existent pas ; le coffre et le râtelier sont du décor ou du rangement |
| Calibrage | déjà là : « Banc de réglage » (recul) | pas de doublon |
| Laser et lampe, classés « optique » dans le GDD | rangés avec la crosse et la poignée (ils se fixent sur le côté) | sinon ils interdiraient tout viseur : personne ne les prendrait |
| Prix et niveaux des accessoires | repris tels quels du GDD `03` §D | déjà posés |

- **Abus** : acheter, monter, revendre ne rapporte rien (la revente est sur l'article en réserve seulement). Démonter avant de mourir est impossible en ville (on ne monte qu'au salon).
- **Perdant** : il perd l'arme et ses accessoires ; ceux en réserve restent.
- **Identité** : oui, un criminel s'équipe.

## Mise en œuvre

1. `Data/Mods.csv` et `Weapons/HotPointMods` : tables, compatibilité, effets cumulés.
2. Salon : montages sauvegardés ; `Monter` / `Demonter` demandés au serveur ; établi dans `Data/Planque/`.
3. Départ : les accessoires vont sur le personnage (`UHotPointAccessoires`, répliqué à tous).
4. Effets : dégâts, recul, dispersion, mise en joue, zoom, chargeur, recharge, bruit, flash, laser, lampe.
5. Écran : onglet « Atelier » avec avant / après.
6. Modèles : accessoires des packs (`ModernGunsBundle/_Common/Meshes/`).

## Preuves

- Essais automatiques verts (01/01) : `HotPoint.T16.Regles` et `HotPoint.T16.Reseau` (serveur dédié + 2 clients, retard 50 ms, 1 % de perte), avec T13, T14, T15, T26b, T38, TJ1, TL1.
- Images regardées : `Saved/Claude/seances/t16_atelier/` (atelier, équipement, marché, planque).
- Défaut trouvé sur ces images et corrigé : la 9e installation passait sous la fiche de détail de la Planque (et la 7e côté police).
- En jeu, `Saved/Claude/seances/t16_armes`, `t16_armes2`, `t16_armes3` : accessoires à leur place sur fusil d'assaut, mitraillette, pompe, précision, mitrailleuse, pistolet ; viseurs point rouge et holographique en visée ; lunettes ×4 et ×8 plein écran.
- Corrigés d'après ces images : la lampe éblouissait le silencieux ; la poignée de la mitrailleuse flottait ; lampe trop forte de nuit (1 200 cd, ramenée à 220, comme les phares) ; le point du laser ne s'affichait pas du tout (la matière à projeter du pack reste invisible, même agrandie vingt fois) : remplacé par une petite bille rouge lumineuse, comme les halos de police.
- Lampe et laser en image de jour et de nuit : `t16_armes5`, `t16_armes8`, `t16_armes9` (le point reste petit en plein jour).
- Dernier passage d'essais après ces corrections (`Saved/Claude/T16/essais4`) : T16, T14, T15, T26b, TJ1 et appels du joueur, 14 verts.
- Commandes d'essai (profil d'essai seulement) : `HotPoint.Atelier.Exemple`, `.Poser`, `.Viser`, `.Voir`.
- À passer au nettoyage (dans Unreal) : la matière du laser du pack porte un mot interdit ; le jeu ne l'utilise plus et elle n'est pas dans Git.
- Pas vérifié : la sensation (recul, mise en joue) à la main ; l'établi côté commissariat en image.
