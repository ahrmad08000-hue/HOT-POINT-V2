"""L'aiguilleur des modèles (fiche TIA, IA23 ; décision du créateur du 06/11 : Haiku pour les petites choses,
Sonnet pour les autres ; règle du créateur : payer le moins possible). Des règles écrites, pas une IA qui choisit l'IA."""
from dataclasses import dataclass

# Ce que le serveur du jeu demande (il fixe toujours le type : un client ne le choisit jamais)
DEMANDES = {"PARLER", "MENACE", "CENTRAL", "AIDE", "DIRECTEUR", "MODERATION", "MEMOIRE", "LOT_REPLIQUES", "REACTION"}


@dataclass(frozen=True)
class Reglage:
    type: str
    modele: str
    effort: str
    reflexion: str
    max_tokens: int
    delai_s: float
    priorite: int

    @property
    def sans_api(self):
        return self.modele == "AUCUN"


class Aiguilleur:
    def __init__(self, reglages):
        self.r = reglages
        self._conversations_sur_sonnet = set()   # une conversation passée sur Sonnet y reste (IA23)

    def _ligne(self, type_):
        ligne = self.r.aiguillage.get(type_) or self.r.aiguillage["DEFAUT"]
        nom = type_ if type_ in self.r.aiguillage else "DEFAUT"
        return Reglage(nom, ligne["modele"], ligne["effort"] or "", ligne["reflexion"] or "",
                       int(ligne["max_tokens"] or 0), float(ligne["delai_s"] or 0), int(ligne["priorite"] or 0))

    def choisir(self, demande, role=None, echange=1, conversation=None):
        """Le réglage d'un appel. `echange` compte les phrases du joueur dans la conversation (1 = la première)."""
        if demande not in DEMANDES:
            return self._ligne("DEFAUT")
        if demande == "PARLER":
            a_role = bool(self.r.roles.get(role, {}).get("a_role", 0))
            seuil = int(self.r.parler["passage_sonnet_echange"])
            if conversation is not None and conversation in self._conversations_sur_sonnet:
                return self._ligne("CONVERSATION")
            if a_role or echange >= seuil:
                if conversation is not None:
                    self._conversations_sur_sonnet.add(conversation)
                return self._ligne("CONVERSATION")
            return self._ligne("REPLIQUE_COURTE")
        if demande == "MENACE":
            return self._ligne("REPLIQUE_COURTE")   # la vitesse compte ; l'acte vient des règles (IA9)
        return self._ligne(demande)

    def finir_conversation(self, conversation):
        self._conversations_sur_sonnet.discard(conversation)
