# Session Joueur (TJ1) : rejoue TOUTES les corrections et tous les reglages du pack RPG_Engine, dans l'ordre, sur la copie du projet
# (Content/RPG_Engine). L'original du createur + ces scripts = le pack corrige, a tout moment (demande du chef, 14/11).
# Chaque script est sans danger s'il est rejoue (il ne touche que ce qui n'est pas encore corrige).
# Lancement : .\Tools\joueur\tout_corriger.ps1 (option -Recopier pour repartir d'une copie neuve de l'original).
import os

import unreal

ICI = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "Tools", "joueur")
ORDRE = ["corriger_pack_01_compilation_584", "corriger_pack_03_carte_inconnue", "corriger_pack_04_apparence_simple",
         "corriger_pack_06_minicarte_sans_bornes", "corriger_pack_07_message_anglais", "regler_pack_08_kit_depart", "styler_pack_09_interface",
         "regler_pack_10_touches_hors_jeu", "brancher_pack_11_endurance", "brancher_pack_12_endurance_stricte", "regler_pack_13_table_du_tir", "corriger_pack_14_panneau_tab", "corriger_pack_15_reglages_image",
         "brancher_pack_16_chaleur", "styler_pack_17_point_rouge", "corriger_pack_18_canaux_de_trace", "brancher_pack_19_tir_serveur", "regler_pack_20_cadence_fusil", "corriger_pack_21_echo_armes", "brancher_pack_22_modele_arme",
         "faire_interface_jeu",
         # le pack de menus du createur (Content/UltimateMenu) : l instance de jeu du joueur herite de celle des menus, ecrans en francais
         "menus_10_socle", "menus_11_ecrans"]
for nom in ORDRE:
    chemin = os.path.join(ICI, nom + ".py")
    unreal.log_warning("TJ1 TOUT : ===== " + nom)
    try:
        exec(compile(open(chemin, encoding="utf-8").read(), chemin, "exec"), {"__name__": "__main__", "__file__": chemin})
    except Exception as e:
        unreal.log_warning("TJ1 TOUT : ECHEC de %s : %s" % (nom, str(e)[:300]))
        break
unreal.log_warning("TJ1 TOUT : FINI")
