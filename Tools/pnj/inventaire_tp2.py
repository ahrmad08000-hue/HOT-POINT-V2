"""TP2 : inventaire en lecture seule des modèles désignés par les tables du jeu."""
from pathlib import Path
import csv
import json
import unreal as u

racine = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
sortie = racine / "Saved/Claude/PNJ_Ville/inventaire.json"


def table(nom):
    with (racine / "Data" / (nom + ".csv")).open(encoding="utf-8-sig", newline="") as f:
        return list(csv.DictReader(f))


def objet(p):
    return p.get_path_name().split(".")[0] if p else None


def civil(ligne):
    m = u.load_asset(ligne["maillage"])
    fiche = {k: ligne[k] for k in ("Name", "type", "roles", "marche", "fuite", "objets_portes", "maillage")}
    fiche["squelette"] = objet(m.get_editor_property("skeleton")) if m else None
    fiche["matieres"] = []
    for slot in m.get_editor_property("materials") if m else []:
        mi = slot.get_editor_property("material_interface")
        mat = {"nom": objet(mi)}
        if isinstance(mi, u.MaterialInstanceConstant):
            mat["parent"] = objet(mi.get_editor_property("parent"))
            for nature in ("texture", "scalar"):
                valeurs = mi.get_editor_property(nature + "_parameter_values")
                mat[nature] = {}
                for v in valeurs:
                    cle = str(v.get_editor_property("parameter_info").get_editor_property("name"))
                    val = v.get_editor_property("parameter_value")
                    mat[nature][cle] = objet(val) if nature == "texture" else val
        fiche["matieres"].append(mat)
    return fiche


def existe(p):
    return bool(p) and u.EditorAssetLibrary.does_asset_exist(p.split(".")[0])


def inventorier():
    civils = [civil(ligne) for ligne in table("PNJ/Civils")]
    caisses = {r["Name"]: r for r in table("Carrosseries")}
    parc = []
    for v in table("VoituresJouables"):
        c = caisses.get(v["id"], {})
        parc.append(dict(id=v["id"], nom=v["nom"], camp=v["camp"], livree=v["livree"],
                         meme_camp=c.get("camp") == v["camp"], caisse=existe(c.get("maillage")),
                         modele=existe(c.get("modele3d")), empattement_cm=round(float(c.get("essieu_avant_cm", 0)) - float(c.get("essieu_arriere_cm", 0)), 1)))
    trafic = [dict(nom=r["Name"], caisse=existe(r["modele"]), roues=existe(r["roue_modele"]),
                   empattement_m=float(r["empattement_m"])) for r in table("CirculationVoitures")]
    sortie.parent.mkdir(exist_ok=True, parents=True)
    sortie.write_text(json.dumps(dict(civils=civils, parc=parc, trafic=trafic), ensure_ascii=False, indent=2), encoding="utf-8")
    u.log("TP2 inventaire enregistré " + str(sortie))


inventorier()

