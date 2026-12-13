# Grille complète : arme, visée, maniement, retours, réseau, déplacement

> Écrite par la session chef le 15/11/2026 au soir, après l'essai du créateur : « 15,9/20 : une arme et une visée ont plusieurs paramètres, tout n'a pas été pris en compte, par exemple la dispersion de balle ; peut-être qu'il faut revoir entièrement tout le code de FPS ; peut-être que le pack que j'ai donné finalement n'est pas bon ? Avant de faire quoi que ce soit, trouver la bonne méthode et faire des choix cohérents. Les sauts ne sont pas naturels aussi. »
> But : ne plus découvrir les manques un par un à ses essais. Chaque ligne se remplit en trois colonnes : **Référence** (ce que font les grands jeux, avec chiffres et source), **Chez nous** (fait / en partie / absent, avec la preuve), **Bloqué par le pack ?** (non / oui, et pourquoi). Tant que la grille n'est pas remplie et le choix de la base fait, **aucun code de tir, de visée ni de déplacement n'est changé**.

## A. Le tir
1. Cadence par arme. 2. Mode de tir (automatique, coup par coup, rafale). 3. Dégâts par zone (tête, corps, membres). 4. Baisse des dégâts avec la distance. 5. Portée utile. 6. Balle instantanée ou projectile. 7. Traversée des matières (bois, vitre, tôle). 8. **Dispersion de base** à la hanche et en visée. 9. **Dispersion selon l'état** : immobile, marche, course, accroupi, saut, glissade. 10. **Dispersion qui grossit à chaque tir**, et son retour. 11. Premier tir précis. 12. Recul vertical par tir. 13. Recul de côté, motif fixe ou hasard. 14. Retour du recul à l'arrêt du tir. 15. Recul en visée contre recul à la hanche. 16. Secousse de l'écran au tir. 17. Visée dérangée quand on est touché.

## B. La visée
18. Temps de mise en joue. 19. Zoom selon le viseur. 20. Sensibilité de la souris en visée. 21. Balancement de l'arme (respiration), immobile et en marche. 22. Ralentissement du joueur en visée. 23. Alignement de l'arme sur l'œil. 24. Réticule qui montre la vraie dispersion. 25. Viseurs (point rouge, hausse et guidon, lunette). 26. Épaule gauche ou droite à la 3e personne. 27. Arme qui se relève contre un mur. 28. Aide à la visée à la manette.

## C. Le maniement
29. Temps pour sortir et ranger l'arme. 30. Changement d'arme (touches, molette, délai). 31. Recharge : chargeur vide ou entamé, annulation. 32. Chargeur et réserve. 33. Délai entre la course et le tir. 34. Tir en saut, en élan, en glissade (règles du 15/11). 35. Poids de l'arme et vitesse du joueur. 36. Coup au corps à corps.

## D. Les retours (ce qu'on voit et ce qu'on entend)
37. Flamme du canon, trait, impacts selon la matière. 38. Douilles. 39. Sons : tir de près et de loin, en intérieur, recharge, chargeur vide. 40. Marque de touche et d'élimination. 41. Flèche qui montre d'où vient le tir reçu. 42. Vibration de la manette. 43. Mouvement de recul de l'arme à l'image. 44. Réticule, point rouge.

## E. Le réseau
45. Le serveur décide : cadence, munitions, ligne de tir, dégâts. 46. Compensation du retard. 47. Tir affiché tout de suite chez le tireur. 48. **Même dispersion chez le joueur et chez le serveur** (même tirage). 49. Bornes contre la triche.

## F. Le déplacement
50. Vitesses : marche, course, accroupi. 51. Accélération et freinage. 52. **Saut : hauteur et durée.** 53. **Gravité à la montée et à la descente.** 54. Contrôle en l'air. 55. Saut mis en mémoire juste avant l'atterrissage, et tolérance au bord d'un rebord. 56. Hauteur selon la durée de l'appui. 57. **Réception** : animation, court ralentissement. 58. Double saut, élan, glissade : règles et sensation. 59. Franchissement : enjamber, grimper. 60. Pentes et escaliers. 61. Mouvement de la caméra à la marche et à la réception. 62. Pas et sons de pas. 63. Endurance. 64. **Transitions d'animation** : départ, arrêt, demi-tour. 65. Déplacement en réseau (prédiction, pas de saccade chez les autres).

## Ce qu'il faudra décider d'après la grille
- **Base du joueur à pied** : (A) garder le pack du créateur et finir les lignes manquantes ; (B) garder notre cœur (santé, tir, munitions, chaleur, voiture, déjà à nous et côté serveur) et changer le corps : personnage du moteur avec les animations de l'exemple d'Epic déjà dans le projet (Game Animation Sample) ; (C) une autre base de tir en réseau. Pour chaque option : plafond de qualité, heures pour retrouver l'état d'aujourd'hui, ce qu'on garde, risques.
- Rappel : `ARCHITECTURE.md` §5 fixe une base par système jusqu'au 21/11 ; seul le créateur, avec le chef, peut la changer.
