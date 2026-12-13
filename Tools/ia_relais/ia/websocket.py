"""Un petit serveur WebSocket local (RFC 6455), sans bibliothèque à télécharger (fiche TIA, IA1).

Il n'écoute que 127.0.0.1 et n'accepte que le serveur du jeu, qui envoie le jeton tiré au lancement dans
l'en-tête `X-HotPoint-Jeton` (côté Unreal : `FWebSocketsModule::CreateWebSocket(Url, Protocole, UpgradeHeaders)`).
Messages texte en JSON ; les demandes sont traitées par ordre de priorité de l'aiguilleur (IA21).
"""
import base64
import hashlib
import hmac
import itertools
import json
import queue
import socket
import struct
import threading

GUID = "258EAFA5-E914-47DA-95CA-C5AB0DC85B11"


class Connexion:
    def __init__(self, sock):
        self.sock = sock
        self.verrou = threading.Lock()
        self.ouverte = True

    def _lire(self, n):
        donnees = b""
        while len(donnees) < n:
            bout = self.sock.recv(n - len(donnees))
            if not bout:
                raise ConnectionError("fermée")
            donnees += bout
        return donnees

    def lire_message(self):
        """Le prochain message texte (None si la connexion se ferme)."""
        morceaux = []
        while True:
            entete = self._lire(2)
            fin, code = entete[0] & 0x80, entete[0] & 0x0F
            masque, longueur = entete[1] & 0x80, entete[1] & 0x7F
            if longueur == 126:
                longueur = struct.unpack(">H", self._lire(2))[0]
            elif longueur == 127:
                longueur = struct.unpack(">Q", self._lire(8))[0]
            if longueur > 4 * 1024 * 1024:
                raise ConnectionError("message trop gros")
            cle = self._lire(4) if masque else b""
            charge = bytearray(self._lire(longueur))
            if masque:
                for i in range(len(charge)):
                    charge[i] ^= cle[i % 4]
            if code == 0x8:
                self.envoyer_cadre(0x8, b"")
                return None
            if code == 0x9:
                self.envoyer_cadre(0xA, bytes(charge)); continue
            if code == 0xA:
                continue
            morceaux.append(bytes(charge))
            if fin:
                return b"".join(morceaux).decode("utf-8")

    def envoyer_cadre(self, code, charge):
        n = len(charge)
        if n < 126:
            entete = struct.pack(">BB", 0x80 | code, n)
        elif n < 65536:
            entete = struct.pack(">BBH", 0x80 | code, 126, n)
        else:
            entete = struct.pack(">BBQ", 0x80 | code, 127, n)
        with self.verrou:
            if self.ouverte:
                self.sock.sendall(entete + charge)

    def envoyer(self, objet):
        self.envoyer_cadre(0x1, json.dumps(objet, ensure_ascii=False).encode("utf-8"))


def poignee_de_main(sock, jeton):
    """Lit la demande d'ouverture ; rend vrai si elle est acceptée (bon jeton, demande WebSocket)."""
    donnees = b""
    while b"\r\n\r\n" not in donnees:
        bout = sock.recv(4096)
        if not bout or len(donnees) > 16384:
            return False
        donnees += bout
    lignes = donnees.split(b"\r\n\r\n")[0].decode("latin-1").split("\r\n")
    entetes = {}
    for l in lignes[1:]:
        if ":" in l:
            k, v = l.split(":", 1)
            entetes[k.strip().lower()] = v.strip()
    cle = entetes.get("sec-websocket-key")
    if not lignes[0].startswith("GET ") or entetes.get("upgrade", "").lower() != "websocket" or not cle:
        sock.sendall(b"HTTP/1.1 400 Bad Request\r\nContent-Length: 0\r\n\r\n")
        return False
    if not hmac.compare_digest(entetes.get("x-hotpoint-jeton", ""), jeton):
        sock.sendall(b"HTTP/1.1 403 Forbidden\r\nContent-Length: 0\r\n\r\n")
        return False
    accept = base64.b64encode(hashlib.sha1((cle + GUID).encode("ascii")).digest()).decode("ascii")
    sock.sendall(("HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
                  f"Sec-WebSocket-Accept: {accept}\r\n\r\n").encode("ascii"))
    return True


class Serveur:
    def __init__(self, service, jeton, port, ouvriers=16):
        self.service = service
        self.jeton = jeton
        self.port = port
        self.file = queue.PriorityQueue()
        self.ordre = itertools.count()
        self.ouvriers = ouvriers
        self.ecoute = None
        self.arrete = threading.Event()

    def _travailler(self):
        while not self.arrete.is_set():
            try:
                _, _, demande, connexion = self.file.get(timeout=0.2)
            except queue.Empty:
                continue
            try:
                for message in self.service.traiter(demande):
                    connexion.envoyer(message)
            except Exception as e:   # une demande qui échoue ne fait jamais tomber le relais
                try:
                    connexion.envoyer({"id": demande.get("id"), "secours": f"erreur du relais ({type(e).__name__})"})
                except OSError:
                    pass

    def _servir(self, sock, adresse):
        try:
            if adresse[0] != "127.0.0.1" or not poignee_de_main(sock, self.jeton):
                return
            connexion = Connexion(sock)
            while True:
                texte = connexion.lire_message()
                if texte is None:
                    break
                try:
                    demande = json.loads(texte)
                except ValueError:
                    connexion.envoyer({"secours": "demande illisible"}); continue
                reglage = self.service.aiguilleur.choisir(demande.get("demande"), demande.get("pnj", {}).get("role"),
                                                           int(demande.get("echange", 1) or 1), None)
                self.file.put((reglage.priorite, next(self.ordre), demande, connexion))
        except (ConnectionError, OSError):
            pass
        finally:
            try:
                sock.close()
            except OSError:
                pass

    def demarrer(self):
        self.ecoute = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        self.ecoute.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        self.ecoute.bind(("127.0.0.1", self.port))      # jamais 0.0.0.0 : personne d'autre ne peut s'y connecter
        self.ecoute.listen(4)
        self.port = self.ecoute.getsockname()[1]
        for _ in range(self.ouvriers):
            threading.Thread(target=self._travailler, daemon=True).start()
        threading.Thread(target=self._accepter, daemon=True).start()
        return self.port

    def _accepter(self):
        while not self.arrete.is_set():
            try:
                sock, adresse = self.ecoute.accept()
            except OSError:
                break
            threading.Thread(target=self._servir, args=(sock, adresse), daemon=True).start()

    def arreter(self):
        self.arrete.set()
        try:
            self.ecoute.close()
        except OSError:
            pass
