# Ville-Neuve · Suivi du 2 janvier 2027

[Décisions de jeu](../Docs/GDD-COMPLET/24-GDD-MAITRE.md) · [Données de partie](../Data/Partie/Partie.csv) · [Horloge](../Data/Partie/PartieMoments.csv) · [Contrôles spécifiques](../Source/HotPoint/Partie/Tests/HotPointVille59Test.cpp)

## Ce que le créateur peut essayer maintenant

Le raccourci POINT CHAUD du Bureau et **Jeu/Jouer.bat** désignent la même installation. Le titre propose le QG, les réglages et la sortie. Avant l’ouverture des serveurs, le joueur peut préparer son visage, sa tenue et son équipement au QG. Le bouton de recherche indique que les serveurs sont hors ligne. Les anciens raccourcis réseau renvoient au même titre.

L’absence de ville active est volontaire. Ne créer aucune seconde installation. Aucun service de jeu n’est déployé. Les anciens essais de banque et les livraisons PC30 sont des références historiques. L’ancien mode local ne sert plus de parcours joueur.

## Décisions et état des vérifications

| Élément | Implémentation | Preuve et limite |
|---|---|---|
| Horloge et arrivées | 59 minutes, 10 places voleurs, 5 côté police. Fermeture à 49:00. Réservations soustraites de la capacité. | Le test fait avancer le temps par étapes. Vérification du dixième voleur, du refus du onzième et du passage à 49:00. Aucune mesure sur quinze machines. |
| Recherche de ville | Priorité aux adversaires humains, puis à la ville la moins avancée. Adresse précédente exclue après une élimination. | Test sur liste fictive, y compris cible invalide et places réservées. Les services de présence, d’identité et de réservation en ligne restent à connecter. |
| Voleur | Sa mort confirmée écarte le joueur de la manche. Retour prévu au QG via le client. | État éliminé démontré, pas de réanimation après la mort. Il reste à voir la transition réseau, le sac au sol, le bilan du joueur et la libération de la place. |
| Service | Échéance personnelle à partir de l’entrée réelle. Le statut civil coupe les pouvoirs de police. Les crédits et l’échéance survivent à la reconnexion réservée. | Horaires, crédits, solde, non-cumul et sauvegarde du service testés en mémoire. Le tir est refusé pour un civil. Vérifier en réseau les véhicules, les menottes et la perte des droits pendant une action. |
| Santé | Les agents à terre se relèvent. Un civil conserve 10 % de sa santé et récupère après quatre secondes sans coup. | Dégâts répétés et survie du civil vérifiés. Chronométrer la récupération et la relève en situation. |
| Butin | Bonus personnel sur le premier tirage des objets rares, au plus +50 % relatif. Pas de nouveau tirage sur le contenu restant. | Vérifications des seuils, du plafonnement et des catégories. Mesurer les gains moyens par quartier et par durée de partie. |
| QG et apparence | Suppression de la correction de corpulence en ville. Le choix du QG accompagne la demande de départ et le serveur le valide avec le camp et le chargement. | Les tests de personnage et d’équipement passent. Comparer les vues d’un partenaire avant et après voyage, en véhicule, à pied et après une reprise de service. Les mains de visée utilisent encore les pièces FPS. |
| Ventes | Une borne sur le parvis de la concession du Port, une borne au poste. Consulter avec les flèches puis confirmer deux fois avec Entrée. Les prix et droits viennent du catalogue du serveur. | Test de refus à distance. À éprouver sur place pour le débit unique, la livraison et les angles d’accès aux deux bornes. Le bâtiment du Port existait déjà. |

## Raccordement futur, uniquement après accord du créateur

Le client peut lire un annuaire HTTPS configuré dans la section PointChaud.Villes de Game.ini, clé Annuaire. Aucune URL n’est définie. Une réponse contient une liste de villes avec les champs hote, port, secondes, voleurs, policiers, reservesV et reservesP. Les deux compteurs de réservations incluent toute place occupée qui ne représente pas un adversaire actif, notamment un agent devenu civil. Le serveur revérifie l’admissibilité et les places au départ.

Avant toute ouverture publique, prévoir une identité authentifiée et un identifiant unique de manche. L’exclusion locale par adresse doit alors devenir une exclusion par identifiant de manche. Vérifier le transfert du profil et de la progression d’un serveur à l’autre, la réservation atomique du dernier emplacement et le parcours de groupe. Sans ces services, la sélection sur liste et les contrôles du jeu ne suffisent pas à assurer le multijoueur réel.

## Critères de la prochaine séance

1. Au QG, régler le visage, les cheveux et la corpulence, puis valider immédiatement. Comparer le résultat à distance dans les deux camps.
2. À 48:59 puis 49:00, tenter une dernière entrée de chaque côté et une reconnexion réservée. Répéter avec des demandes simultanées.
3. Mettre un agent à terre juste avant la fin de son service. Vérifier le retour civil, les droits et la solde. Reprendre le service au poste avec puis sans crédit suffisant.
4. Essayer de confirmer une commande après avoir quitté la borne, puis deux fois au même instant. Contrôler le débit, le stock et le garage.
5. Mesurer les vitesses des voitures de service et le temps de fuite du voleur avec le même conducteur. Les valeurs 2, 3 et 4 arrestations et les protections de 15 et 30 % sont à équilibrer.
6. Effectuer une vraie partie de 59 minutes sans avance de temps après accord pour l’hébergement. Mesurer les arrivées, la charge de la ville à quinze et la fréquence de départs sans adversaire.

## Journaux locaux

Les 23 contrôles ciblés du deuxième passage ont réussi dans Saved/ControleVille/tests2.log. Le premier passage a révélé une attente obsolète de quatre places dans T07a.Tables. Le contrôle a été corrigé pour la capacité de cinq. La sélection exclut les essais réseau et ne vaut pas validation de la suite historique complète.

## Contrôle de l’installation

Le 2 janvier à 14 h 53, le script de fabrication a mis à jour Jeu/ en place depuis la révision 3879e29c5. Les quatre contrôles ajoutés au manifeste couvrent le catalogue, les règles de butin, le commissariat et les repères de Ville-Neuve. Les vérifications avant et après installation ont réussi. L’atelier de fabrication contient zéro fichier de jeu après le transfert. Le raccourci du Bureau pointe sur Jeu/HotPoint.exe et les sauvegardes restent sous Jeu/HotPoint/Saved/.

Unreal a traité 24 898 paquets, sans erreur, avec 518 avertissements à examiner dans Saved/Claude/Jeu_fabrication/empaquetage.log, dont des maillages, des Blueprints et des animations. Le démarrage DirectX 12 hors écran avec profil isolé et sans son est consigné dans Saved/ControleVille/demarrage1.log. Le client a franchi le titre, ouvert le QG et affiché le personnage après 1,9 seconde de préparation de la scène, avec un retard de textures signalé. La partie est restée en attente et le processus s’est fermé avec le code 0. Aucun serveur de jeu lancé. Cette mesure ne constitue pas un essai à quinze ni une validation visuelle en ville.
