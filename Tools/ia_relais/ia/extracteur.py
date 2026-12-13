"""Lire, au fil de l'eau, la valeur d'un champ texte d'une réponse JSON (la réplique), pour dire la première
phrase avant la fin de la réponse (fiche TIA, IA20 ; étude §8.3)."""
import json
import re

# une phrase finit par . ! ? ou … suivi d'un espace et d'une majuscule (ou d'un guillemet, d'un tiret) :
# « parti… vers le port » reste une seule phrase ; si le caractère suivant n'est pas encore arrivé, on attend
FIN = re.compile(r"[.!?…]+\s+(?=[A-ZÀ-ÖØ-Þ«\"—–-])")


class ExtracteurChamp:
    def __init__(self, champ="replique"):
        self.cle = f'"{champ}"'
        self.tampon = ""          # tout le texte JSON reçu
        self.debut = None         # position du premier caractère de la valeur
        self.fini = False
        self.dit = 0              # caractères de la valeur déjà rendus en phrases

    def _valeur_brute(self):
        """La valeur reçue jusqu'ici (échappements JSON compris), et si elle est terminée."""
        if self.debut is None:
            i = self.tampon.find(self.cle)
            if i < 0:
                return None, False
            j = i + len(self.cle)
            m = re.match(r'\s*:\s*"', self.tampon[j:])
            if not m:
                return None, False
            self.debut = j + m.end()
        brut = []
        k = self.debut
        while k < len(self.tampon):
            c = self.tampon[k]
            if c == "\\":
                if k + 1 >= len(self.tampon):
                    break                                   # échappement coupé : attendre la suite
                if self.tampon[k + 1] == "u":
                    if k + 6 > len(self.tampon):
                        break
                    brut.append(self.tampon[k:k + 6]); k += 6; continue
                brut.append(self.tampon[k:k + 2]); k += 2; continue
            if c == '"':
                return "".join(brut), True
            brut.append(c); k += 1
        return "".join(brut), False

    def ajouter(self, morceau):
        """Ajoute du texte reçu ; rend la liste des phrases nouvelles et complètes."""
        if self.fini:
            return []
        self.tampon += morceau
        brut, termine = self._valeur_brute()
        if brut is None:
            return []
        try:
            texte = json.loads('"' + brut + '"')
        except ValueError:
            return []
        reste = texte[self.dit:]
        phrases = []
        if termine:
            self.fini = True
            if reste.strip():
                phrases.append(reste.strip())
            self.dit = len(texte)
            return phrases
        dernier = 0
        for m in FIN.finditer(reste):
            phrases.append(reste[dernier:m.end()].strip())
            dernier = m.end()
        self.dit += dernier
        return [p for p in phrases if p]
