"""Comparaison des rues depuis des positions fixes. Même carte et même heure dans les deux séries."""
import os
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import photos_jeu as jeu


def vues(plan):
    return [(nom,)+jeu.vise(a,b) for nom,a,b in [
        ('90_rue',(-115,-498,7.4),(-145,-470,15.2)),
        ('91_rive',(-313,46,5.1),(-286,19,10.5)),
        ('92_avenue',(-313,559,14),(-297,534,13)),
        ('93_marche',(-154,-171,13),(-205,-202,14.4)),
        ('94_port',(-451,-48,13),(-425,-73,14)),
        ('95_toits',(-90,-446,32),(-146,-492,14)),
    ]]


if __name__=='__main__':
    jeu.vues=vues
    sys.exit(jeu.main())
