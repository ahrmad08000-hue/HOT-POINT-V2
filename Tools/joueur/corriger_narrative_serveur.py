# Session Joueur (TJ1, 15/11) : un SERVEUR DEDIE lance avec l'editeur (UnrealEditor.exe -server) plantait au demarrage dans le module
# d'editeur de Narrative Pro : ses menus de sauvegarde construisent des boutons alors qu'un serveur dedie n'a pas d'interface
# (« Assertion failed: CurrentBaseApplication.IsValid() », NarrativeEditorSaveMenus.cpp:302, appele par
# NarrativeArsenalEditorModule.cpp:210 ; journal Saved/Claude/TJ1/dedie/avant_*/journal_dedie.log du 15/11 a 17 h 22).
# Correction : ces deux menus d'editeur ne sont plus construits sur un serveur dedie (une condition ajoutee, rien d'autre).
# Le plugin n'est pas dans Git : ce script rejoue la correction sur une copie neuve (sans effet si elle est deja la) ; l'original
# est garde dans Saved/Claude/TJ1/avant/. Puis recompiler (Build.bat HotPointEditor).
#   python -I -B Tools/joueur/corriger_narrative_serveur.py
import io
import os
import shutil

R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
F = os.path.join(R, "Plugins", "NarrativePro", "Source", "NarrativeArsenalEditor", "Private", "NarrativeArsenalEditorModule.cpp")
AVANT = "\tif(!IsRunningCommandlet())\n\t{\n\t\t// project setup checking"
APRES = "\t// POINT CHAUD (TJ1, 15/11) : pas d'interface sur un serveur dedie, ces menus d'editeur y plantaient (Tools/joueur/corriger_narrative_serveur.py)\n\tif(!IsRunningCommandlet() && !IsRunningDedicatedServer())\n\t{\n\t\t// project setup checking"

b = io.open(F, "rb").read()
bom = b.startswith(b"\xef\xbb\xbf")
s = b.decode("utf-8-sig")
crlf = "\r\n" in s
s = s.replace("\r\n", "\n")
if "!IsRunningDedicatedServer())\n\t{\n\t\t// project setup checking" in s:
    print("deja corrige")
elif s.count(AVANT) != 1:
    raise SystemExit("texte attendu introuvable dans %s : le plugin a change, relire avant de corriger" % F)
else:
    garde = os.path.join(R, "Saved", "Claude", "TJ1", "avant", "NarrativeArsenalEditorModule_avant_serveur_dedie.cpp")
    os.makedirs(os.path.dirname(garde), exist_ok=True)
    if not os.path.exists(garde):
        shutil.copy2(F, garde)
    s = s.replace(AVANT, APRES, 1)
    if crlf:
        s = s.replace("\n", "\r\n")
    io.open(F, "wb").write((b"\xef\xbb\xbf" if bom else b"") + s.encode("utf-8"))
    print("corrige :", F)
