// Les réglages de la scène de crime (T04c, module Crime ; fiche TASKS/T04c-scene-de-crime.md).
// Quatre CSV de Data/, lus comme les autres tables du jeu (HotPointTableCsv.h : le CSV dans l'éditeur, la table livrée dans le jeu) :
//   - Indices.csv          : une ligne INDICES, tous les chiffres du système (durées, rayons, plafonds) ;
//   - Indices_Armes.csv    : quelle douille laisse chaque arme d'Armes.csv (et les armes à venir), et comment on la nomme ;
//   - Indices_Assets.csv   : TOUT le pack Content/Crime_Scenes, une ligne par maillage ou décalque, rangé par famille
//                            (DOUILLE_9MM, PLAQUETTE_CLASSIQUE, RUBAN_2, CRAIE_SILHOUETTE...) : le code choisit dans une famille ;
//   - Indices_Dessins.csv  : les dessins à la craie posés par la carte (marelle, dessins d'enfants), décalque par décalque.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "HotPointIndicesDonnees.generated.h"

class UStaticMesh;
class UMaterialInterface;

/** Indices.csv : une seule ligne, INDICES */
USTRUCT(BlueprintType)
struct FHotPointLigneIndices : public FTableRowBase
{
	GENERATED_BODY()

	/** Durée d'une douille au sol [s] (T04b S24 : 10 min) */
	UPROPERTY(EditAnywhere, Category = "Indices") float douille_duree_s = 600.f;
	/** Durée d'une douille tirée par la police [s] (décor : elle ne se lit pas) */
	UPROPERTY(EditAnywhere, Category = "Indices") float douille_police_duree_s = 120.f;
	/** Un tir rejoint le tas de son tireur s'il en est à moins de ce rayon [cm]... */
	UPROPERTY(EditAnywhere, Category = "Indices") float tas_rayon_cm = 250.f;
	/** ... et si le tir précédent date de moins de [s] */
	UPROPERTY(EditAnywhere, Category = "Indices") float tas_fenetre_s = 20.f;
	/** Douilles au plus dans un tas (au-delà, le compte s'arrête : on voit un tas plein) */
	UPROPERTY(EditAnywhere, Category = "Indices") int32 tas_max_douilles = 40;
	/** Rayon de dispersion des douilles autour du point d'éjection [cm] (qb-policejob : 1 à 2 m) */
	UPROPERTY(EditAnywhere, Category = "Indices") float douille_dispersion_cm = 110.f;
	/** Éjection à droite du tireur [cm] */
	UPROPERTY(EditAnywhere, Category = "Indices") float douille_ejection_droite_cm = 70.f;
	/** Part des douilles debout et abîmées [%] (variantes du pack) */
	UPROPERTY(EditAnywhere, Category = "Indices") float part_debout_pct = 12.f;
	UPROPERTY(EditAnywhere, Category = "Indices") float part_abimee_pct = 15.f;
	/** Relever un indice (police, E maintenu) [s] (T04b S24 : 2 s) */
	UPROPERTY(EditAnywhere, Category = "Indices") float lecture_police_s = 2.f;
	/** Ramasser ses douilles (bandit, E maintenu) [s] (T04b S24 : 1 s) */
	UPROPERTY(EditAnywhere, Category = "Indices") float effacer_bandit_s = 1.f;
	/** Une scène réunit les indices à moins de ce rayon de son centre [cm] (T04b S24 : 20 m) */
	UPROPERTY(EditAnywhere, Category = "Indices") float scene_rayon_cm = 2000.f;
	/** Scène grave (ruban posé) : au moins tant de douilles, ou une personne à terre, une arrestation, un mort */
	UPROPERTY(EditAnywhere, Category = "Indices") int32 scene_grave_douilles = 12;
	/** Un policier (humain ou IA) traite une scène sécurisée quand il reste à moins de ce rayon [cm]... */
	UPROPERTY(EditAnywhere, Category = "Indices") float traitement_ia_rayon_cm = 1200.f;
	/** ... pendant [s] d'affilée */
	UPROPERTY(EditAnywhere, Category = "Indices") float traitement_ia_s = 6.f;
	/** Ce qui reste d'un indice relevé (plaquette, craie, sachet) [s] */
	UPROPERTY(EditAnywhere, Category = "Indices") float marquage_duree_s = 300.f;
	/** Périmètre : marge autour des indices, rayon mini et maxi, écart entre deux poteaux [cm] ; durée après le traitement [s] */
	UPROPERTY(EditAnywhere, Category = "Indices") float perimetre_marge_cm = 300.f;
	UPROPERTY(EditAnywhere, Category = "Indices") float perimetre_rayon_min_cm = 400.f;
	UPROPERTY(EditAnywhere, Category = "Indices") float perimetre_rayon_max_cm = 1200.f;
	UPROPERTY(EditAnywhere, Category = "Indices") float perimetre_pas_poteau_cm = 300.f;
	UPROPERTY(EditAnywhere, Category = "Indices") float perimetre_duree_s = 300.f;
	/** Empreintes de fuite : suivi du tireur après son dernier tir [s], nombre de pas dessinés, écart entre deux pas [cm] */
	UPROPERTY(EditAnywhere, Category = "Indices") float empreintes_suivi_s = 3.f;
	UPROPERTY(EditAnywhere, Category = "Indices") int32 empreintes_nb = 4;
	UPROPERTY(EditAnywhere, Category = "Indices") float empreintes_pas_cm = 70.f;
	/** Une silhouette n'est dessinée qu'une fois la personne partie de plus de [cm] */
	UPROPERTY(EditAnywhere, Category = "Indices") float silhouette_depart_cm = 150.f;
	/** Mort : le corps est couvert d'un drap au traitement ; housse après [s] ; housse emportée après [s] */
	UPROPERTY(EditAnywhere, Category = "Indices") float housse_apres_s = 60.f;
	UPROPERTY(EditAnywhere, Category = "Indices") float housse_emportee_s = 180.f;
	/** Plafonds (les plus vieux partent d'abord, ceux de la police avant ceux des bandits) */
	UPROPERTY(EditAnywhere, Category = "Indices") int32 max_tas = 96;
	UPROPERTY(EditAnywhere, Category = "Indices") int32 max_scenes = 24;
	/** Carnet : lignes gardées, durée d'affichage d'une nouvelle ligne [s] */
	UPROPERTY(EditAnywhere, Category = "Indices") int32 carnet_lignes = 6;
	UPROPERTY(EditAnywhere, Category = "Indices") float carnet_affichage_s = 12.f;
	/** Distance de réplication des indices [m] (au-delà, un client ne les reçoit pas) */
	UPROPERTY(EditAnywhere, Category = "Indices") float distance_reseau_m = 150.f;
	/** Contrôle des rubans franchis, toutes les [s] */
	UPROPERTY(EditAnywhere, Category = "Indices") float controle_ruban_s = 0.2f;
	/** Rotation ajoutée aux décalques à la craie pour que le haut du dessin suive la direction voulue [degrés] (réglée à l'image) */
	UPROPERTY(EditAnywhere, Category = "Indices") float craie_rotation_deg = 0.f;
	/** Hauteur du ruban sur ses poteaux [cm] (poteau du pack : 90 cm) */
	UPROPERTY(EditAnywhere, Category = "Indices") float ruban_hauteur_cm = 84.f;
};

/** Indices_Armes.csv : une ligne par arme (nom de la ligne d'Armes.csv ; DEFAUT pour une arme inconnue) */
USTRUCT(BlueprintType)
struct FHotPointLigneIndiceArme : public FTableRowBase
{
	GENERATED_BODY()

	/** L'acte de chaleur de ses tirs (ChaleurActes.csv : TIR_PISTOLET...) : retrouve l'arme quand le tireur n'a plus l'arme en main */
	UPROPERTY(EditAnywhere, Category = "Indices") FName acte;
	/** Famille de douilles d'Indices_Assets.csv (DOUILLE_9MM...) ; AUCUNE : l'arme ne laisse rien (couteau) */
	UPROPERTY(EditAnywhere, Category = "Indices") FName douille;
	/** Le calibre lu par la police (« 9 mm ») */
	UPROPERTY(EditAnywhere, Category = "Indices") FString calibre;
	/** Le genre d'arme (« pistolet ») */
	UPROPERTY(EditAnywhere, Category = "Indices") FString genre;
};

/** Indices_Assets.csv : une ligne par maillage ou décalque du pack */
USTRUCT(BlueprintType)
struct FHotPointLigneIndiceAsset : public FTableRowBase
{
	GENERATED_BODY()

	/** La famille (le code choisit dans une famille) */
	UPROPERTY(EditAnywhere, Category = "Indices") FName famille;
	/** Rang dans la famille (numéro d'une plaquette, lettre A = 1...) ; 0 : sans numéro */
	UPROPERTY(EditAnywhere, Category = "Indices") int32 ordre = 0;
	/** Variante : COUCHEE, DEBOUT, ABIMEE, ABIMEE_DEBOUT (douilles) ; 100, 200, 300 (longueur d'un ruban) ; vide sinon */
	UPROPERTY(EditAnywhere, Category = "Indices") FName variante;
	/** Le maillage, ou la matière du décalque (chemin d'objet) */
	UPROPERTY(EditAnywhere, Category = "Indices") FString chemin;
	/** Une matière qui remplace celle du maillage (barrières), vide sinon */
	UPROPERTY(EditAnywhere, Category = "Indices") FString matiere;
	/** Taille d'un décalque au sol [cm] (côté) ; 0 pour un maillage */
	UPROPERTY(EditAnywhere, Category = "Indices") float taille_cm = 0.f;
	/** À quoi il sert, en clair */
	UPROPERTY(EditAnywhere, Category = "Indices") FString usage;
};

/** Indices_Dessins.csv : une ligne par décalque d'un dessin à la craie (recette = plusieurs lignes du même dessin) */
USTRUCT(BlueprintType)
struct FHotPointLigneIndiceDessin : public FTableRowBase
{
	GENERATED_BODY()

	/** Le dessin (MARELLE, SOLEIL...) */
	UPROPERTY(EditAnywhere, Category = "Indices") FName dessin;
	/** Famille et rang dans Indices_Assets.csv */
	UPROPERTY(EditAnywhere, Category = "Indices") FName famille;
	UPROPERTY(EditAnywhere, Category = "Indices") int32 ordre = 0;
	/** Place dans le dessin [cm] (x devant, y à droite) et rotation [degrés] ; taille 0 : celle de l'asset */
	UPROPERTY(EditAnywhere, Category = "Indices") float x_cm = 0.f;
	UPROPERTY(EditAnywhere, Category = "Indices") float y_cm = 0.f;
	UPROPERTY(EditAnywhere, Category = "Indices") float rotation_deg = 0.f;
	UPROPERTY(EditAnywhere, Category = "Indices") float taille_cm = 0.f;
};

/** Lecture des quatre tables (fonctions sans état : chaque appel relit le CSV s'il a changé, dans l'éditeur) */
namespace HotPointIndicesDonnees
{
	/** La ligne INDICES (valeurs par défaut du code si elle manque, avec une erreur au journal) */
	const FHotPointLigneIndices& Reglages();

	/** La ligne de l'arme, sinon DEFAUT ; faux si aucune des deux */
	bool TrouverArme(FName Arme, FHotPointLigneIndiceArme& Sortie);

	/** L'arme dont les tirs ont cet acte de chaleur (TIR_PISTOLET → PISTOLET) ; NAME_None si aucune */
	FName ArmeParActe(FName Acte);

	/** Les assets d'une famille, triés par ordre puis par nom (vide si la famille est inconnue) */
	TArray<FHotPointLigneIndiceAsset> Famille(FName NomFamille);

	/** L'asset de la famille au rang `Ordre` ; faux s'il n'y en a pas */
	bool TrouverRang(FName NomFamille, int32 Ordre, FHotPointLigneIndiceAsset& Sortie);

	/** Les assets d'une famille avec cette variante */
	TArray<FHotPointLigneIndiceAsset> Variantes(FName NomFamille, FName Variante);

	/** Toutes les lignes d'Indices_Assets.csv (essais, inventaire) */
	TArray<FHotPointLigneIndiceAsset> TousLesAssets();

	/** Toutes les lignes d'un dessin d'Indices_Dessins.csv */
	TArray<FHotPointLigneIndiceDessin> Dessin(FName NomDessin);
	TArray<FName> NomsDessins();

	/** Charge le maillage ou la matière d'une ligne (nul, avec une erreur au journal, s'il manque) */
	UStaticMesh* Maillage(const FHotPointLigneIndiceAsset& Asset);
	UMaterialInterface* Matiere(const FString& Chemin);

	/** Les chemins des tables livrées (Atelier.CreerTablesIndices les fabrique ; un essai les compare aux CSV) */
	struct FTableLivree
	{
		const TCHAR* Asset;
		const TCHAR* Csv;
		UScriptStruct* (*Structure)();
	};
	TArray<FTableLivree> TablesLivrees();
}
