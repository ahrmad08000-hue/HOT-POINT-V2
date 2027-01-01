"""DA11 : ombres des lampadaires du code allumées (1) ou éteintes (0), pendant une séance de photos en jeu.

Commande de console : py <ce fichier> 0|1. Le code les crée sans ombres (HotPointCiel.cpp, « F->SetCastShadows(false) ») ;
on ne les allume que pour la version MegaLights, pour la juger avec des ombres. Rien n'est enregistré.
"""
import sys

import unreal

oui = sys.argv[1] == "1"
monde = unreal.find_object(None, "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve")
nombre = 0
for ciel in unreal.GameplayStatics.get_all_actors_of_class(monde, unreal.load_class(None, "/Script/HotPoint.HotPointCiel")):
    for lampe in ciel.get_components_by_class(unreal.SpotLightComponent):
        lampe.set_cast_shadows(oui)
        nombre += 1
unreal.log("LAMPES %d ombres %s" % (nombre, oui))
