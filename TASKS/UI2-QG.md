# UI2 · Préparer la partie à Ville-Neuve

Décision du 29 décembre. Le créateur confie la direction au GDD. Conserver les fonds originaux et la scène du salon. Encre froide, ivoire et reflets turquoise pour les commandes, couleur du camp sur l’insigne, or réservé aux valeurs et au butin. Afficher le délai de sortie et le risque avant de partir.

## Méthode et critères

- [GDD §1 et §7](../GAME_DESIGN.md), [charte validée DA3](DA3-charte-fortnite-robrun.md), [recherches sur le salon](UI1-menu-qg.md). Poursuivre la méthode Slate déjà en place dans HotPointEcranLobby et HotPointLanceur. Préserver la scène 3D et les validations serveur.
- Dessiner à partir des dimensions de la fenêtre. Une même géométrie pour le dessin et la souris. Réutiliser les mesures de texte et les valeurs stables. Aucune nouvelle texture chargée par image. Effets courts en temps réel, repli sans déplacement en mode confort.
- Risques à vérifier en priorité. Raccourcis sous une invitation, entrée validée sur une page déjà quittée, perte du choix au retour, variations de cadence, débordements de texte.
- Vérifier les neuf onglets, les sous-pages, les deux camps et le passage en jeu. Mesurer le temps entre images avec la même définition et les mêmes choix, hors chargements et enregistrements des captures. Les chiffres de ce PC hors écran ne garantissent pas la cadence en partie.

## Reprise après arrêt demandé le 29 décembre

- Dans le projet principal, titre, accueil, neuf onglets du QG, sous-pages de carrière, menu de pause et réglages Ultimate Menu. Pictogrammes Slate, indicateur animé, panneaux allégés, rotation du personnage, cadence des présentoirs adaptée à l’usage, mode confort. Montant exposé au départ, informations par camp et délais de sortie. Navigation protégée sous les dialogues.
- Commande Agir répercutée sur les interactions, la réanimation, le véhicule et la sortie. Les indications de radio conservent leur propre touche. Contrôler aussi les échanges de touches pendant une partie.
- Compilation finale de HotPointEditor réussie, voir Saved/Claude/TC4/build_qg3.txt. La série précédente dans Saved/Claude/TC4/test_ui2/tests/index.json compte 7 succès sans avertissement et 4 avec avertissements. Relancer après les derniers correctifs avec Automation RunTests HotPoint.TL3.+HotPoint.TU1.+HotPoint.TC4.Options+HotPoint.TJ8.Camera+HotPoint.TL1.+HotPoint.T02c.QuartierAPied.
- Comparer Saved/Claude/UI2/avant et qg2. La visite qg3 était en cours au moment de la demande d’arrêt. Vérifier les 25 PNG et mesures.json ou relancer depuis la racine avec python -X utf8 -B Tools/joueur/essai_ui2.py reprise. Puis exécuter le même script avec les arguments large 3440x1440. Contrôler les superpositions, le contraste de l’onglet Affichage avec Tools/joueur/essai_menu_tc4.py pause_ui2b, et la navigation à la manette physique. Les mesures portent sur les intervalles entre rappels Slate hors écran.
- Reste à préparer le comparatif interactif, tester le ressenti en partie et reprendre les priorités du journal. Voir aussi TC4-sensations.md. Aucun coût ni crédit ElevenLabs.

## UI2 · Départ et lisibilité du 29 décembre

- Dans le QG, la jauge suit le délai communiqué par le serveur. Elle se recale pour un départ à 3 ou 5 secondes et ne se montre que sur les dix dernières secondes d’une attente longue. Le mode confort conserve le chiffre. La croix et le son de retour distinguent l’annulation du départ. Le décor au repos ne défile plus automatiquement.
- Préparation et équipement reprennent les horaires de PartieMoments. Le dernier convoi, le bouclage et la fin restent à la même place dans les deux camps. Le statut du véhicule accompagne le choix au garage.
- HotPointEditor compilé avec succès. Saved/Claude/UI2/tests_qg4/rapport_tests/index.json recense 12 succès dont 4 avec avertissements, notamment navigation de foule et nettoyage de monde. Le nouveau test TL3.DecompteDepart passe sans avertissement.
- Visite hors écran. Écarter qg4, où les noms de captures cachaient un lanceur resté sur le titre. Le script force désormais le départ de la visite depuis le titre et vérifie le passage à Jouer. Voir Saved/Claude/UI2/qg5 en 1600 × 900 et large en 3440 × 1440. Comparer aux séries avant et qg2. Une autre instance Unreal a tourné pendant une partie de la visite large. Ne pas en déduire une cadence en jeu.
- Saved/Claude/TC4/pause_ui2b contient les neuf vues des réglages. Deux annulations audio et une de palette confirmées. Revoir le contraste des options inactives de l’onglet Affichage sur fond clair. Restent les essais à la manette physique, les permutations de touches en jeu, les invitations et l’annulation en groupe. Aucun crédit externe.
