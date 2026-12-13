# Session Joueur (TJ1), reglage n° 17 : LE FUSIL VISE PAR UN SEUL POINT ROUGE, SUR LA VITRE DE SON COLLIMATEUR (essai du createur du
# 15/11, fusil 14/20 : « le viseur doit seulement avoir un point rouge dans le viseur, pas dans l'ecran »).
# Le collimateur du pack (SM_Collimator_1) porte sur sa vitre un grand anneau violet a quatre reperes : matiere MI_Collim_1 (instance
# de M_AimCollimator : texture T_Aim, couleur violette, projetee en profondeur comme un vrai viseur a point rouge). On garde cette
# matiere et sa projection, on change seulement, dans notre copie :
#   - la texture : un point fin et net, fabrique ici (128 x 128, disque blanc de RAYON pixels a bord doux sur fond transparent,
#     meme convention que la texture du pack) et range chez nous
#     (/Game/HotPoint/Interface/T_HP_PointRouge) ;
#   - la couleur : rouge.
# Le viseur du pistolet (MI_Collim_2) n'est pas touche : le pistolet vise par sa hausse et son guidon (plus de collimateur dans son kit).
# Sauvegarde : Saved/Claude/TJ1/avant/. Sans danger si rejoue. Journal : « TJ1 REGLAGE 17 ».
import os
import shutil
import struct
import zlib

import unreal

MATIERE = "/Game/RPG_Engine/World/Meshes/Modifications/Collimators/MI_Collim_1"
DOSSIER = "/Game/HotPoint/Interface"
NOM = "T_HP_PointRouge"
TAILLE = 128
RAYON = 8.0          # rayon du disque plein [pixels de la texture] : toute la texture couvre environ 2,7 degres de l'image,
                     # le point fait donc 0,35 degre (4 pixels sur une image large de 888, 8 sur 1600)
BORD = 1.5           # largeur du bord doux [pixels]
CENTRE = 3.0         # rayon du centre tres lumineux [pixels de la texture]
CORPS = 0.25         # part de la force de la matiere dans le corps rouge (le centre en recoit 1)
HALO = 2.4           # le halo s etend jusqu a HALO fois le rayon
FORCE_HALO = 0.45    # opacite du halo au bord du corps (0 a 1)
ROUGE = unreal.LinearColor(1.0, 0.0, 0.0, 0.0)        # rouge pur : avec la force de la matiere il reste rouge vif, le coeur seul tire sur le clair
MEL = unreal.MaterialEditingLibrary
racine = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
vert = True


def log(m):
    unreal.log_warning("TJ1 REGLAGE 17 : " + m)


def ecrire_png(chemin):
    """Un PNG RGBA 8 bits ecrit a la main (pas de bibliotheque d'images sur ce PC)."""
    lignes = bytearray()
    c = (TAILLE - 1) / 2.0
    for y in range(TAILLE):
        lignes.append(0)
        for x in range(TAILLE):
            d = ((x - c) ** 2 + (y - c) ** 2) ** 0.5
            # Convention de la texture du pack (T_Aim, lue le 15/11) : la couleur dit COMBIEN ca brille (la matiere la teinte en rouge et la
            # multiplie par sa force), la transparence dit ce qui cache le fond.
            #   - le centre (rayon CENTRE) brille a plein : tres lumineux, il tire sur le clair et se voit meme sur une peinture rouge ;
            #   - le corps (jusqu a RAYON) brille au quart : il reste ROUGE VIF, opaque, lisible sur un mur blanc au soleil ;
            #   - le halo s eteint doucement jusqu a HALO fois le rayon.
            centre = max(0.0, min(1.0, (CENTRE + 1.0 - d) / 1.0))
            brille = CORPS + (1.0 - CORPS) * centre
            coeur = max(0.0, min(1.0, (RAYON + BORD - d) / BORD))
            halo = FORCE_HALO * max(0.0, 1.0 - (d - RAYON) / (RAYON * (HALO - 1.0))) ** 2 if d > RAYON else 0.0
            opaque = max(coeur, halo)
            nb = int(round(brille * 255))
            lignes += bytes((nb, nb, nb, int(round(opaque * 255))))

    def bloc(nom, donnees):
        return struct.pack(">I", len(donnees)) + nom + donnees + struct.pack(">I", zlib.crc32(nom + donnees) & 0xFFFFFFFF)

    png = b"\x89PNG\r\n\x1a\n" + bloc(b"IHDR", struct.pack(">IIBBBBB", TAILLE, TAILLE, 8, 6, 0, 0, 0)) + bloc(b"IDAT", zlib.compress(bytes(lignes), 9)) + bloc(b"IEND", b"")
    os.makedirs(os.path.dirname(chemin), exist_ok=True)
    with open(chemin, "wb") as f:
        f.write(png)


# ---- la texture du point
png = racine + "Saved/Claude/TJ1/point_rouge/%s.png" % NOM
ecrire_png(png)
tache = unreal.AssetImportTask()
tache.set_editor_property("filename", png)
tache.set_editor_property("destination_path", DOSSIER)
tache.set_editor_property("destination_name", NOM)
tache.set_editor_property("automated", True)
tache.set_editor_property("replace_existing", True)
tache.set_editor_property("save", False)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([tache])
texture = unreal.EditorAssetLibrary.load_asset(DOSSIER + "/" + NOM)
if not texture:
    log("texture non importee")
    vert = False
else:
    # un seul point : la texture ne se repete pas ; pas de reduction qui le brouillerait de pres
    texture.set_editor_property("address_x", unreal.TextureAddress.TA_CLAMP)
    texture.set_editor_property("address_y", unreal.TextureAddress.TA_CLAMP)
    texture.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    texture.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
    unreal.EditorAssetLibrary.save_loaded_asset(texture, False)
    log("texture %s/%s : %d x %d, disque de rayon %.1f px, bord %.1f px" % (DOSSIER, NOM, TAILLE, TAILLE, RAYON, BORD))

# ---- la matiere de la vitre du collimateur du fusil
mi = unreal.EditorAssetLibrary.load_asset(MATIERE)
if not mi or not texture:
    log("matiere introuvable : " + MATIERE)
    vert = False
else:
    source = racine + "Content" + MATIERE[len("/Game"):] + ".uasset"
    copie = racine + "Saved/Claude/TJ1/avant/MI_Collim_1_avant_reglage_17.uasset"
    if os.path.exists(source) and not os.path.exists(copie):
        os.makedirs(os.path.dirname(copie), exist_ok=True)
        shutil.copy2(source, copie)
        log("sauvegarde : " + copie)
    avant_t = MEL.get_material_instance_texture_parameter_value(mi, "Texture")
    avant_c = MEL.get_material_instance_vector_parameter_value(mi, "Color")
    log("avant : texture %s, couleur (%.2f ; %.2f ; %.2f ; %.2f), echelle %.3f" % (avant_t.get_name() if avant_t else None, avant_c.r, avant_c.g, avant_c.b, avant_c.a,
                                                                               MEL.get_material_instance_scalar_parameter_value(mi, "Texture Scale")))
    MEL.set_material_instance_texture_parameter_value(mi, "Texture", texture)
    MEL.set_material_instance_vector_parameter_value(mi, "Color", ROUGE)
    MEL.update_material_instance(mi)
    relu_t = MEL.get_material_instance_texture_parameter_value(mi, "Texture")
    relu_c = MEL.get_material_instance_vector_parameter_value(mi, "Color")
    if relu_t != texture or relu_c.r < 0.9 or relu_c.b > 0.1:
        log("la matiere n'a pas pris les valeurs")
        vert = False
    else:
        unreal.EditorAssetLibrary.save_loaded_asset(mi, False)
        log("MI_Collim_1 : texture %s, couleur rouge ; enregistree" % relu_t.get_name())
log("FINI " + ("vert" if vert else "ROUGE"))
