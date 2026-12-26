# TV5 · Ville-Neuve

Base 5be48a3e6. Relevé des instances réelles et des triangles de la voirie dans la carte ouverte. Les choix tiennent compte des entrées, murs, passages piétons, panneaux, lampadaires, bancs et places. Espacements ajustés selon le quartier et la proximité de la chaussée.

- 4 396 arbres retirés sur 33 952. Parmi les 12 577 de premier plan, 868 retraits en rue sur 1 543, 304 en parcs et berges sur 915 et 3 224 en bois et lisières sur 10 119. Les 21 375 de fond restent en place.
- 653 pieds de plantation pour 653 arbres distincts aux mêmes coordonnées. Suppression des cadres surnuméraires, de 77 collisions associées aux troncs retirés, de 242 arbustes et de 166 objets encombrants. Les lampadaires, halos et feux restent en place.
- 122 bancs réorientés, dont 71 vers le fleuve et 48 vers le centre des ronds de repos. Trois positions de la foule synchronisées. Le CSV du mobilier est un fichier historique de jeu, le relevé des objets visibles vient de la carte.
- Contrôle après fermeture et réouverture dans Unreal 5.9, 9 767 opérations vérifiées dans 143 groupes. 17 vues identiques avant et après à 14 h en jeu. Neuf tests réussis, TM3.Casse, T0815.Routes et TM4.Ville. Pas de partie multijoueur ni de mesure des performances.

Les scripts de Tools/nature travaillent dans Saved/Claude/TV5. Conserver le relevé et le plan de ce passage ensemble. Pour une nouvelle étude, choisir un dossier vierge. Dans l'éditeur sur Ville-Neuve, relever_quartiers.py, puis hors éditeur plan_quartiers.py avec les dépendances de voirie.py. Ce calcul est une proposition ponctuelle sur la base de départ. Le répéter sur la ville déjà allégée éclaircirait encore les bois. Vérifier les choix et les verrous avant appliquer_quartiers.py. Après réouverture, relever_quartiers.py avec le plan présent puis verifier_quartiers.py hors éditeur. Aucun achat.
