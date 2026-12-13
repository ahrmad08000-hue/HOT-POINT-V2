// Les lignes des deux tables des sons d'interaction (S7, fiche TASKS/TS-sons-interaction.md) :
//   - Data/SonsInteraction.csv (écrit à la main) : une ligne par « OBJET.ACTION » ;
//   - Data/SonsInteraction_Mesures.csv (écrit par Tools/sons_interaction/mesurer_sons.py) : une ligne par Sound Cue du pack
//     Interact_Sound_Effects, avec sa sonie mesurée (UIT-R BS.1770), qui sert à égaliser les variantes d'une même ligne.
// Les champs s'appellent comme les colonnes (lecture par FHotPointTableCsv, Data/HotPointTableCsv.h).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "HotPointLignesSons.generated.h"

/** Une ligne de Data/SonsInteraction.csv : ce que joue « OBJET.ACTION » */
USTRUCT(BlueprintType)
struct FHotPointLigneSonInteraction : public FTableRowBase
{
	GENERATED_BODY()

	/**
	 * Les variantes, séparées par « | » : un nom de Sound Cue du pack sans « _Cue » (Door_4_Open_1), un motif (Door_4_Open_*,
	 * toutes les variantes numérotées), ou un chemin complet (/Game/.../X.X) pour un son hors du pack. Vide = muet exprès
	 * (empêche le repli sur une ligne plus générale).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sons")
	FString cues;

	/** Niveau voulu en dB : 0 = une porte qu'on ferme normalement ; -6 = deux fois moins fort ; chaque variante est égalisée */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sons")
	float volume_db = 0.f;

	/** Distance où le son s'éteint [m] (au-delà : rien n'est joué ni envoyé) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sons")
	float portee_m = 20.f;

	/** Rayon où le son garde tout son volume [m] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sons")
	float portee_pleine_m = 1.f;

	/** Hauteur tirée au hasard entre ces deux valeurs (1 = telle quelle) : deux portes de suite ne sonnent jamais pareil */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sons")
	float hauteur_min = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sons")
	float hauteur_max = 1.f;

	/** TOUS (chaque joueur à portée) ou ACTEUR (le joueur qui agit, seul) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sons")
	FString ecoute;

	/** Pour un état qui dure : rejoué toutes les `repeter_s` secondes (±15 %) jusqu'à sa fin ; 0 = une fois */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sons")
	float repeter_s = 0.f;

	/** Attente avant de jouer [s] (enchaînements : ouverture puis butin) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sons")
	float retard_s = 0.f;

	/** Ligne jouée juste après celle-ci (avec son propre retard), vide = rien */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sons")
	FString puis;

	/** Nombre de sons de cette ligne joués en même temps au plus (au-delà : le plus lointain, puis le plus ancien, s'arrête) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sons")
	int32 max_simultanes = 3;

	/** 1 : étouffé à travers les murs (rayon de visibilité) ; 0 : non (petits sons proches) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sons")
	int32 occlusion = 1;

	/** Qui s'en sert (système et fiche) : documentation, rien n'est lu par le code */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sons")
	FString usage;
};

/** Une ligne de Data/SonsInteraction_Mesures.csv : un Sound Cue du pack et la mesure de sa SoundWave */
USTRUCT(BlueprintType)
struct FHotPointLigneMesureSon : public FTableRowBase
{
	GENERATED_BODY()

	/** Le dossier de la famille dans le pack (Doors/Door_4, Paper...) : chemin /Game/Interact_Sound_Effects/<famille>/CUE/<Name> */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sons")
	FString famille;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sons")
	int32 frequence = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sons")
	int32 canaux = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sons")
	float duree_s = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sons")
	float duree_utile_s = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sons")
	float crete_dbfs = 0.f;

	/** Sonie la plus forte sur 400 ms (LUFS, « momentanée max » de BS.1770) : la mesure qui égalise les sons courts */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sons")
	float lufs_m_max = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sons")
	float lufs_i = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sons")
	int32 centre_hz = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sons")
	float graves_pct = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sons")
	float t_crete_s = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sons")
	int32 decroissance_db_s = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sons")
	float aigus_pct = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sons")
	float platitude = 0.f;
};
