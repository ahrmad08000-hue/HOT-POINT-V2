"""Essais des outils de la ville neuve (fiche TM3), en Python pur.

  python -I -B Tools/ville_neuve/test_outils.py
"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))  # python -I n'ajoute pas le dossier du script
sys.dont_write_bytecode = True
import lancer_unreal  # noqa: E402
import reliefs  # noqa: E402


class EssaisLanceur(unittest.TestCase):
    def test_un_unreal_ou_une_compilation_bloque_le_lancement(self):
        # lignes « nom<tab>ligne de commande » (liste des programmes de Windows, voir lancer_unreal.unreal_tourne)
        taches = ["chrome.exe\tC:/Program Files/Google/Chrome/chrome.exe",
                  "UnrealBuildTool.exe\tUnrealBuildTool.exe HotPointEditor Win64 Development",
                  "UnrealEditor-Cmd.exe\tUnrealEditor-Cmd.exe D:/Hot Point/HotPoint/HotPoint.uproject",
                  "python.exe\tpython -I Tools/ville_neuve/lancer_unreal.py construire"]
        self.assertEqual(lancer_unreal.genants(taches), ["UnrealBuildTool.exe", "UnrealEditor-Cmd.exe"])

    def test_la_compilation_de_build_bat_par_dotnet_bloque_le_lancement(self):
        # UE 5.8 : Build.bat lance « dotnet ../../Engine/Binaries/DotNET/UnrealBuildTool/UnrealBuildTool.dll » (Build.bat l.48 et 79) :
        # le programme s'appelle dotnet.exe, pas UnrealBuildTool.exe ; il faut lire sa ligne de commande.
        ubt = ("dotnet.exe\tdotnet  \"..\\..\\Engine\\Binaries\\DotNET\\UnrealBuildTool\\UnrealBuildTool.dll\" "
               "HotPointEditor Win64 Development -Project=\"D:\\Hot Point\\HotPoint\\HotPoint.uproject\" -WaitMutex")
        autre_dotnet = "dotnet.exe\tdotnet C:\\outils\\autre\\Serveur.dll"
        self.assertEqual(lancer_unreal.genants([ubt]), ["dotnet.exe (UnrealBuildTool)"])
        self.assertEqual(lancer_unreal.genants([autre_dotnet]), [])

    def test_rien_ne_bloque_sans_unreal_ni_compilation(self):
        self.assertEqual(lancer_unreal.genants(["chrome.exe\tchrome.exe", "System\t", "Idle", ""]), [])

    def test_une_erreur_python_du_script_fait_echouer_le_lancement(self):
        journal = ("LogPython: Display: rien\n"
                   "LogPython: Error: Traceback (most recent call last):\n"
                   "LogPython: Error:   File \"D:\\Hot Point\\HotPoint\\Tools\\ville_neuve\\construire.py\", line 12\n")
        self.assertTrue(lancer_unreal.erreur_du_script(journal, "construire"))
        autre = "LogPython: Error:   File \"C:/Users/Ahramd/Epic Games/UE_5.9/Engine/Plugins/x/init_unreal.py\", line 5\n"
        self.assertFalse(lancer_unreal.erreur_du_script(autre, "construire"))


class EssaisMoulures(unittest.TestCase):
    """24/12 : pas de moulure en l'air (vue 50) : chaque pose de reliefs.poser doit toucher un mur réel."""

    def poses(self, module, z_cm):
        return reliefs.poser(module, (0.0, 0.0), (1000.0, 0.0), z_cm, (0.0, 1.0))

    def test_les_moulures_devant_un_vrai_mur_restent(self):
        for module, z in (("bandeau", 450.0), ("corniche", 1060.0)):
            poses = self.poses(module, z)
            gardees, otees = reliefs.avec_mur(poses, [(0.0, 0.0, 10.0, 0.0, 0.0, 11.0)], module)
            self.assertEqual((len(gardees), len(otees)), (5, 0), module)

    def test_les_moulures_sans_mur_sont_otees(self):
        poses = self.poses("corniche", 1060.0)
        for murs in ([], [(0.0, 3.0, 10.0, 3.0, 0.0, 11.0)], [(0.0, 0.0, 0.0, 10.0, 0.0, 11.0)], [(0.0, 0.0, 10.0, 0.0, 0.0, 8.0)]):
            self.assertEqual(len(reliefs.avec_mur(poses, murs, "corniche")[1]) >= 4, True, murs)

    def test_un_mur_court_ne_garde_que_ses_moulures(self):
        gardees, otees = reliefs.avec_mur(self.poses("bandeau", 450.0), [(0.0, 0.0, 4.0, 0.0, 0.0, 11.0)], "bandeau")
        self.assertEqual((len(gardees), len(otees)), (2, 3))


if __name__ == "__main__":
    unittest.main()
