# TJ8 · Commandes, conduite et cohérence de Ville-Neuve

Signalement du 26 décembre. Le journal de 14 h 14 montre une arme équipée, 28 actions, la prise du volant et le retour à pied. La souris physique ne figure pas dans le journal. Ne pas déduire d'un appui injecté dans le contrôleur que le clic arrive depuis la fenêtre.

Méthode fondée sur le moteur installé, PlayerController.cpp (FInputModeGameOnly, GetInputMouseDelta), GameViewportClient.h, UserInterface/PlayerInput.cpp, et les chemins du lanceur Tools/Jouer.bat. Vérifier la restitution du premier clic, la perte de capture, la visée, la consommation de munitions et le retour de caméra après 3,5 s à plusieurs fréquences. Préserver le clavier reconfigurable, la manette, les menus et le contrôle serveur. Utiliser CasseMonde et les composants groupés existants pour le décor. Aucun achat.

## Résultat sur la base 23b0136fc

- La fenêtre affecte la souris sans identifiant au seul joueur local. Reprise de la capture en jeu, respect des menus et protection contre les commandes en double. Caméra indépendante à l'arrêt et en roulant, retour progressif après 3,5 secondes.
- Compilation Unreal 5.9 et dix tests réussis (TJ8.Camera, T0815.Routes, TM3.Casse et TM4.Ville). Tools/joueur/controle_souris_ville.py lance le mode FPS et injecte les commandes au niveau de la fenêtre hors écran. Visée 90° vers 70°, chargeur 30 vers 29. En voiture, décalage sur les deux axes encore présent à 3,05 s, retour complet à 4,9 s. Les premiers essais en déplaçant le joueur jusqu'à une voiture arbitraire ont échoué. Le test vise désormais une voiture proche et immobile. À vérifier manuellement avec la souris physique.
- Deux troncs dégagés après huit impacts simulés chacun. La détection précise des tirs reste locale autour des joueurs à pied. 202 obstacles en double retirés à l'exécution sur les rives et la marina.
- Six formes de toiture, 399 accents sur le bâti existant et 43 048 éléments de façade recolorés. Pose de l'usure sur huit morceaux de chaussée avec contrôle Blender des positions et matériaux. Relief physique inchangé.
- Saved/Claude/TJ8/fps.txt en 3440 × 1440 sur le parcours de référence après démarrage, 69 images/s en moyenne et 44 au centile bas. Le contrôle de population attend exactement six voitures et en relève 27 à 12 s. Aucun passage sous le seuil de chute observé. Cette mesure seule ne démontre aucun gain. Aucun achat ni crédit utilisé.
