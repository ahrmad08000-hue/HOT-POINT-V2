# T89 : la carte de la ville (touche M) et les noms des lieux

Demande du créateur (24/12) : « Le nom des structures doit être visible sur la carte, pas sur l'écran du joueur. Un peu comme dans ARC Raiders. » T89 est en couche 2 du GDD ; elle passe avant la porte 1 parce qu'il l'a demandée.

Skills utilisés : `ue-ui-umg-slate` (règle appliquée : l'image de la carte est tenue par un `UPROPERTY`, sinon elle peut être effacée de la mémoire pendant qu'on la dessine : `HotPointInterfaceJeu.h`, `ImageVille`).

## Constat

La touche M était écrite sur la mini-carte mais n'ouvrait rien. À l'écran : « EXTRACTION NORD / PORT / PLAGE » posés sur le monde et le nom du quartier sous la mini-carte.

## Ce qui est fait

- **M ouvre la carte, M la range.** La partie continue. Tirer ou viser à pied, tomber, être menotté, un menu ou l'écran de fin la rangent.
- Sur la carte : le nom des 35 lieux, les quartiers, ma flèche, les médecins et la planque (voleurs seulement), les cercles où la police cherche, les sorties ouvertes avec leur temps ; à droite l'heure, l'acte, mon quartier, la distance de chaque sortie.
- **Plus aucun nom de lieu posé sur l'écran.** Il reste un point vert, sa distance et son temps, pour la sortie la plus proche seulement (deux points se superposaient).
- Les accents en majuscules : « SUPéRETTE » devient « SUPÉRETTE », partout dans l'interface et le salon (`HotPointUI::Majuscules`).

## Décisions

| Question | Décision | Raison |
|---|---|---|
| Nom long ou court ? | Court (« BANQUE ») : `Data/Interface/CarteLieux.csv` | se lit d'un coup d'œil ; le quartier donne le reste |
| La police voit-elle les planques ? | Non | sinon un policier attend devant |
| Et les sorties ? | Seulement celles que le serveur a ouvertes à ce camp | la carte n'apprend rien de plus que la règle |
| Un joueur malin en abuse ? | Non : elle cache l'écran pendant qu'on la lit, et n'ajoute aucune information cachée | |
| Les messages (« ALARME : Bijouterie du Centre ») | Gardés, 4 s | c'est l'appel du central, il faut savoir où aller |

## Essais

- `HotPoint.T89.Noms` (tous les lieux, dans le cadre, aucun nom sur un autre, planques aux voleurs), `HotPoint.T89.Image` (carte graphique nécessaire, images dans `Saved/Claude/T89/`), `HotPoint.T86.*` : verts.
- Vraie ville : `.\Tools\joueur\controle.ps1 -Script controle_carte -Dossier t89 -LigneEnPlus "-Lobby"`.

## À savoir

- Si la ville change : `Tools/joueur/faire_interface_jeu.py` refait l'image ; les noms suivent `Lieux_VilleNeuve.csv`. Cadre montré : `HotPointGrandeCarte::Fenetre()`.
- Reste de T89 : le personnage qui déplie une vraie carte de papier dans ses mains (il faut un objet et une animation).
