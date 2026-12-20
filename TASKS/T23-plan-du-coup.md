# T23 — Le Plan du coup et la Commande (P9)

| Champ | Valeur |
| --- | --- |
| Statut | construite (20/12) ; « Le client » et « Le trophée » **ouverts** depuis le pont de la touche E (`T26b-pont-touche-e.md`) ; avis d'Ahrmad à la porte 1 |
| Agent | Claude (Opus 5.5) |
| Réseau | le joueur demande, le serveur décide ; son plan ne part qu'à lui |
| Branche | `agent/claude/T23-plan-du-coup` |
| Dépend de | T12, T22 |
| Budget prévu | aucun |

Skill utilisé : ue-gameplay-framework.
- **ue-gameplay-framework** — une règle de partie vit côté serveur, hors du pion : `Partie/HotPointPlanPartie` est un service du monde, nourri par les événements existants.

## (a) Ce qui existe

- Salon, ÉQUIPEMENT → **Plan du coup** : sans plan, ou un des 6 plans ouverts, avec sa récompense, le but à son niveau et « ce que tu risques ».
- Le plan est figé à l'entrée en ville. Le serveur le juge ; « Plan réussi » s'annonce en jeu, « PLAN RÉUSSI » ou « PLAN RATÉ » au bilan, au journal et dans les compteurs.
- Récompenses : XP (`bonus_xp_pct`), notoriété **en jeu** (perdue si on est arrêté ensuite). Le +25 % de notoriété du Gros coup s'applique avec l'encaissement (T26).
- Le **+50 % d'XP du coup sans alerte** et les **200 XP d'un allié délivré** étaient écrits dans `Experience.csv` mais n'arrivaient jamais : branchés.
- `BIJOUX_PRESTIGE` manquait dans `SacObjets.csv` (le coffre de la bijouterie donnait un objet refusé par le sac) : ajouté, 600 $.
- Photos : `Tools/joueur/controle_plan.py`. Essais : `HotPoint.Plan.Tous 1` ouvre aussi les plans fermés.

## (b) Décisions

| Trou | Décision | Raison |
|---|---|---|
| Le joueur à pied actuel ne peut pas fouiller boutiques et banque avec E | CLIENT et TROPHÉE fermés (`pret = 0`, `Data/Plans.csv`) | un plan impossible à réussir est un piège ; les ouvrir = passer à 1 |
| Injecteurs et trousses s'achètent | l'objet doit avoir été **volé dans cette partie, dans le bon lieu**, par lui ou un allié | sinon : acheter 20 $, livrer 30 $ |
| Un soin ne se vend pas au receleur | le client le paie au prix du magasin × 1,5 | il quitte le sac |
| Sortir aussitôt les mains vides | Coup propre, Coup en bande et Défi demandent 100 $ extraits d'un coup (`plan_extraction_min`) | sinon récompense gratuite |
| Commande avec tous les plans ? | seulement avec le plan CLIENT | un vrai choix, pas un cumul |
| Choix de filière (Navette, Fourgon, Trappe) | pas montré | ne ferait rien avant T79 à T85 |

- **Abus** : un plan paie une fois. **Perdant** : un plan réussi compte même partie perdue ; un plan raté ne coûte rien. **Identité** : on part avec une intention.

## (c) Preuves

- `T23.Plans` : 6 plans réussis et ratés au seuil près (699 $ / 700 $, à deux / à trois, 4 min 10 / 5 min). `T23.Commande` : refus, objet acheté, mauvais lieu, paiement unique, vitrine, sauvegarde, bilan.
- `T12.Reseau` étendu : plan inventé ou fermé refusé au tricheur à 100 ms / 1 % ; l'autre joueur ne voit pas son plan.
- Voisins verts : T06s, T06a, T12, T14, T22, T91, TL1, TL3, TR1 entier.
- Photos du vrai jeu regardées.

## (d) Reste à faire / pas vérifié

- Ouvrir CLIENT et TROPHÉE quand le joueur à pied pourra fouiller les lieux.
- Pas vérifié : la ligne du bilan à l'écran (le verdict, lui, est essayé) ; un plan joué en vraie partie par un humain.
