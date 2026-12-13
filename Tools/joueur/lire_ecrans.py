# Session Joueur (TJ1) : ecrit en texte l'arbre des ecrans (Widget Blueprints) demandes, sans ouvrir l'editeur. Rien n'est modifie.
# Demande : Saved/Claude/TJ1/ecrans_demande.txt, un chemin de Widget Blueprint par ligne. Sortie : Saved/Claude/TJ1/ecrans_sortie.txt
# Une ligne par element : retrait = profondeur ; nom, classe, visibilite, et selon le cas le texte, l'image, la couleur, la place.
import io

import unreal

NL = chr(10)
P = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Saved/Claude/TJ1/"
sortie = []


def lire(o, nom):
    try:
        return o.get_editor_property(nom)
    except Exception:
        return None


def decrire(w, niveau):
    infos = [w.get_name(), w.get_class().get_name()]
    vis = lire(w, "visibility")
    if vis is not None and "VISIBLE" != str(vis).split(".")[-1].split(":")[0].strip("<> "):
        infos.append("vis=" + str(vis).split(".")[-1].split(":")[0])
    if isinstance(w, unreal.TextBlock):
        infos.append("texte=« %s »" % str(lire(w, "text"))[:70])
    if isinstance(w, unreal.Image):
        b = lire(w, "brush")
        r = lire(b, "resource_object") if b else None
        infos.append("image=%s" % (r.get_name() if r else None))
    if isinstance(w, unreal.ProgressBar):
        infos.append("barre, couleur=%s" % str(lire(w, "fill_color_and_opacity"))[:60])
    s = lire(w, "slot")
    if isinstance(s, unreal.CanvasPanelSlot):
        d = lire(s, "layout_data")
        if d is not None:
            o = lire(d, "offsets")
            a = lire(d, "anchors")
            infos.append("place=%s ancres=%s" % (str(o)[:70], str(a)[:70]))
    sortie.append("  " * niveau + " | ".join(str(x) for x in infos))
    enfants = []
    if isinstance(w, unreal.PanelWidget):
        enfants = list(w.get_all_children())
    for e in enfants:
        decrire(e, niveau + 1)


for ligne in io.open(P + "ecrans_demande.txt", encoding="utf-8-sig").read().splitlines():
    chemin = ligne.strip()
    if not chemin:
        continue
    wbp = unreal.EditorAssetLibrary.load_asset(chemin)
    if not wbp:
        sortie.append("##### %s : introuvable" % chemin)
        continue
    sortie.append("##### " + chemin)
    nom = chemin.split("/")[-1]
    arbre = lire(wbp, "widget_tree") or unreal.find_object(None, "%s.%s:WidgetTree" % (chemin, nom))
    racine = lire(arbre, "root_widget") if arbre else None
    if racine is None:
        # deuxieme chemin : l'outil UMG du moteur, appele par son nom de fonction
        try:
            outil = unreal.get_default_object(unreal.UMGToolSet)
            d = outil.call_method("GetWidgetDescription", (wbp, None, -1))
            sortie.append("(par l'outil UMG) " + (d.export_text() if hasattr(d, "export_text") else str(d))[:30000])
        except Exception as e:
            sortie.append("arbre illisible (arbre=%s) ; outil UMG refuse : %s" % (arbre, str(e)[:200]))
        continue
    decrire(racine, 0)
io.open(P + "ecrans_sortie.txt", "w", encoding="utf-8").write(NL.join(sortie) + NL)
unreal.log_warning("TJ1 ECRANS : FINI, %d lignes" % len(sortie))
