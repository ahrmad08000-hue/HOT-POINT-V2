"""Le relais IA de POINT CHAUD (fiche TASKS/TIA-ia-du-jeu.md, éléments IA1 à IA25).

Un petit programme à côté du serveur du jeu : il garde la clé de l'API (variable d'environnement
ANTHROPIC_API_KEY, lue par le SDK officiel seulement), choisit le modèle (aiguilleur), compte l'argent,
filtre les répliques et rejoue des réponses enregistrées pour les essais (aucun appel payant).
"""
