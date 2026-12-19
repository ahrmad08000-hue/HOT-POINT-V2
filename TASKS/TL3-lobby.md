# TL3 — LE LOBBY COMPLET (session du lobby, ouverte le 19/12)

> Demande du créateur (19/12) : « il manque le lobby complet. Avec tous les objets qui doivent exister ». Rapport envoyé au QG : `RAPPORT-QG-LOBBY.md` (22 décisions, mes propositions appliquées tant que le QG n'a pas répondu). Elle reprend `05.4` (départ équipé), `05.6` (retours et pertes), `07.15` (salon).

## (a) Fini quand

titre → lobby → Solo / Duo / Trio / Quatuor, camp, équipement, voiture → LANCER → partie avec **exactement** ce qui a été choisi → retour au lobby avec gains et pertes. Preuves : `HotPoint.TL1.*` et `HotPoint.TL3.*` verts, réseau 2 joueurs (100 ms, 1 %), captures regardées.

## (b) Méthode (une seule mise en œuvre)

- **Le lobby est une pièce du même serveur que la ville** : la partie reste en `Attente` tant que personne n'a lancé. Raison : aucun serveur à louer ni compte, et le choix ne change jamais de machine (rien à transmettre, donc rien à falsifier). Plus tard, Nakama remplacera seulement « qui est dans la pièce ».
- **Pas de personnage au lobby** : `AHotPointJeuGameMode::RestartPlayer` refuse de le créer tant que le joueur n'est pas parti. Il naît au lancement, avec son équipement, comme à une réapparition.
- **Allumé seulement quand on le veut** : `-Titre` (lanceur du créateur) ou `-Lobby` (serveur dédié, essais) ; `-SansLobby` l'éteint. Les anciens essais ne changent pas.
- Fichiers : `Salon/HotPointLobbyRegles.*` (équipes, prêts, assemblage : sans monde, donc essayable), `Salon/HotPointLobby.*` (service du serveur, liste publique, canal privé du joueur, mémoire entre deux parties), `Salon/HotPointSalonDepart.cpp` (équiper, rendre, perdre), `UI/HotPointEcranLobby.*` (l'écran).
- **Tout passe par un canal privé** possédé par le contrôleur du joueur (`AHotPointLobbyJoueur`) : le 09/12, les appels posés sur l'état du joueur ne partaient pas. Le client envoie « je veux », jamais un résultat ; un clic = un écart (+1, −1), pas la liste entière, pour que deux clics rapides à 100 ms ne s'effacent pas.

## (c) Décisions (abus · vécu du perdant · identité)

| Règle | Choix | Pourquoi |
| --- | --- | --- |
| Départ | tout le monde prêt : 5 s ; sinon 60 s après la première équipe prête ; arrivée en cours jusqu'à 15:00 | personne ne bloque les autres en ne lançant pas |
| Compléter mon équipe | coché sauf en Solo ; deux équipes ne sont réunies que si les deux l'acceptent | un solo n'est jamais mis avec des inconnus contre son gré |
| Changer d'équipement retire « prêt » | oui, pour lui seul | on ne part pas avec autre chose que ce qu'on voit |
| Perte (voleur) | mort, arrêté, pas sorti à 45:00 : perdu, sauf poche sûre. Parti par l'extraction : tout revient | GD §7.3 ; le kit gratuit revient toujours : jamais bloqué |
| Perte (police) | rien n'est perdu | GD §7.3 |
| Kit de départ | déduit de ce qui revient | sinon lancer puis sortir fabriquerait des soins gratuits |
| Armes tenues | pistolet et fusil d'assaut seulement, les autres marquées « BIENTÔT » et non vendues | le joueur neuf n'en tient que deux ; vendre une arme invisible serait du vol |
| Fusil prêté | gratuit, le temps que les autres armes existent | sinon personne n'essaie le fusil avant le niveau 10 |
| Plus personne en ville | la partie finit tout de suite, une autre s'ouvre | un joueur seul n'attend pas 30 min |
| Policier | niveau 12 de voleur, toute l'équipe | GD §7.1 |

## (d) Skills (règle appliquée)

- `ue-networking` : appels serveur seulement depuis un acteur possédé par le joueur ; état répliqué, appels pour les intentions ; argent et réserve au propriétaire seul ; essai en serveur dédié avec retard et pertes.
- `ue-ui-umg-slate` : le mode de saisie est donné par le code qui pose l'écran ; ordre d'affichage explicite ; l'écran est retiré, pas caché.

## (e) Ce qui attend

- Le QG (22 décisions) ; un compte ou de l'argent : Nakama, Steam, serveurs loués, amis.
- La session principale : plus de deux armes en main, apparence du joueur (création du personnage).
- Compétences, receleur et blanchiment, tenues : après le chemin jouable.

## (f) Reprise

Ordre : règles → service → départ équipé → écran → essais → réseau → habillage d'après `Docs/Style/salon_maquette_1511/images_v2/`. État : voir (g).

## (g) État

- 19/12 : méthode écrite, code commencé.
