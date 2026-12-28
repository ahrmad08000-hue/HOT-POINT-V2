"""Trois études de palette DA1 sur les vues 70 et 72, seulement dans la partie hors écran."""
from pathlib import Path
import os, sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"ville_neuve"))
import photos_jeu as photos

photos.SCRIPT=photos.SCRIPT.replace('elif etat["pas"] == "photo":', '''elif etat["pas"] == "photo":
        cmd(monde,"HotPoint.TC4.Palette "+nom[-1])
        etat["pas"],etat["attente"]="capture",1.3
    elif etat["pas"] == "capture":''')
photos.DOSSIER=str(Path(photos.RACINE)/'Saved/Claude/TC4/carrefour')
photos.lancer_unreal.SORTIE=photos.DOSSIER
os.environ.update(TM3_VERSIONS='{"0":[],"A":[],"B":[],"C":[]}',TM3_VITE="1",PHOTOS_QUAND_MEME="1")
sys.argv[1:]=['70,72']
sys.exit(photos.main())
