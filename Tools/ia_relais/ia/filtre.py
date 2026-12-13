"""Les garde-fous de sortie, phrase par phrase, avant la voix (fiche TIA, IA9, IA10, IA18)."""
import re
import unicodedata

FIN_DE_PHRASE = re.compile(r"(?<=[.!?…])\s+(?=[A-ZÀ-ÖØ-Þ«\"—–-])")
QUATRE_CHIFFRES = re.compile(r"(?<!\d)\d{4}(?!\d)")
DESIGNATION = re.compile(r"\bc['’]est (lui|elle)\b", re.IGNORECASE)
CODE = "{CODE}"


def sans_accents(texte):
    return "".join(c for c in unicodedata.normalize("NFD", texte.lower()) if unicodedata.category(c) != "Mn")


def decouper_phrases(texte):
    """Les phrases complètes d'un texte (la dernière peut être incomplète : à garder pour la suite)."""
    return [p for p in FIN_DE_PHRASE.split(texte.strip()) if p]


class Filtre:
    def __init__(self, reglages):
        self.max_caracteres = int(reglages.parler["reponse_max_caracteres"])
        self.mots = [sans_accents(m) for m in reglages.mots_refuses]

    def verifier(self, phrase, contexte, deja=0):
        """(phrase à dire, None) ou (None, raison). `deja` = caractères déjà dits dans cette réplique.

        contexte : dict avec, au besoin, `code` (le vrai code, seulement si la règle du rôle a décidé DIRE_CODE),
        `pseudos` (les pseudos des joueurs présents : le PNJ ne désigne jamais un joueur)."""
        p = phrase.strip()
        if not p:
            return None, "phrase vide"
        if deja + len(p) > self.max_caracteres:
            return None, "réplique trop longue"
        brut = sans_accents(p)
        for mot in self.mots:
            if re.search(r"(?<![a-z])" + re.escape(mot) + r"(?![a-z])", brut):
                return None, "mot refusé"
        for pseudo in contexte.get("pseudos", []) or []:
            if pseudo and sans_accents(pseudo) in brut:
                return None, "désigne un joueur"
        if DESIGNATION.search(p):
            return None, "désigne un joueur"
        if QUATRE_CHIFFRES.search(p):
            return None, "nombre à 4 chiffres"           # seul le vrai code peut sortir, par {CODE}
        if CODE in p:
            code = contexte.get("code")
            if not code:
                return None, "code sans décision DIRE_CODE"
            p = p.replace(CODE, str(code))
        if "{" in p or "}" in p:
            return None, "marque inconnue"
        return p, None
