"""L'emprise de la cathédrale (TG1F) : la seule définition, pour la pose (poser.py) et pour les arbres de la ville (vegetation.py)."""
import math

X, Y, LACET = 175.0, -575.0, 121.5      # ligne CATHEDRALE_1 de Data/Lieux.csv


def emprise(a, b):
    """Repère de la cathédrale (m, a vers la façade) : l'église et le parvis, l'esplanade et le chemin d'accès"""
    return (-57 < a < 82 and -37 < b < 36) or (30 < a < 110 and -36 < b < -8) or (80 < a < 142 and abs(b) < 10) or (98 < a < 126 and -34 < b < 6)


def couvre(x, y):
    """Même question, en mètres de la ville"""
    c, s = math.cos(math.radians(LACET)), math.sin(math.radians(LACET))
    return emprise((x - X) * c + (y - Y) * s, -(x - X) * s + (y - Y) * c)
