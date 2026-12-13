// S16 systemes-complets (fiche TASKS/TS16-systemes-complets.md) : les données et les calculs des deux systèmes repris des packs
// « CMC Mover Shooter » (AC_FallDamage, AC_FoleyEvents, sons Foley) et « Narrative Pro » (sons Foley de terre et de métal), réécrits dans
// notre C++ (aucun Blueprint ni classe de ces packs n'est chargé) :
//   - les BRUITS DE PAS (HotPointPas.h) : Data/Pas.csv (les sons par sol et par allure) et Data/Pas_Allures.csv (foulée, portée) ;
//   - les DÉGÂTS DE CHUTE (HotPointChute.h) : Data/Chute.csv.
// Les calculs sont des fonctions pures (essais HotPoint.TS16.Calcul) ; les champs s'appellent comme les colonnes (FHotPointTableCsv).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "HotPointSystemesDonnees.generated.h"

class FHotPointTableCsv;
class UScriptStruct;

/** Une ligne de Data/Pas.csv, nommée « SOL.ALLURE » (BETON.COURSE, TERRE.MARCHE…) : les sons d'un pas sur ce sol à cette allure */
USTRUCT(BlueprintType)
struct FHotPointLignePas : public FTableRowBase
{
	GENERATED_BODY()

	/**
	 * Les variantes, séparées par « | » : un chemin d'objet complet (/Game/.../X.X), ou un motif numéroté « /Game/.../Nom_## »
	 * avec `nombre` variantes (Nom_01 à Nom_<nombre>). Une ligne vide reprend la même allure sur le BETON.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pas")
	FString sons;

	/** Nombre de variantes du motif (« ## ») */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pas")
	int32 nombre = 0;

	/** Niveau de ce sol par rapport au béton [dB] : la terre étouffe, le métal sonne */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pas")
	float volume_db = 0.f;

	/** Hauteur tirée au hasard entre ces deux valeurs : deux pas de suite ne sonnent jamais pareil */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pas")
	float hauteur_min = 0.95f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pas")
	float hauteur_max = 1.05f;
};

/** Une ligne de Data/Pas_Allures.csv, nommée par l'allure : quand elle s'applique, la longueur d'un pas et jusqu'où on l'entend */
USTRUCT(BlueprintType)
struct FHotPointLignePasAllure : public FTableRowBase
{
	GENERATED_BODY()

	/** À partir de cette vitesse au sol [cm/s] (COURSE, MARCHE) ; les autres allures se lisent dans le mode de déplacement */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pas")
	float vitesse_min_cm_s = 0.f;

	/** Vitesse où la cadence atteint `cadence_max_pas_s` [cm/s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pas")
	float vitesse_max_cm_s = 0.f;

	/**
	 * Pas par seconde à `vitesse_min_cm_s` et à `vitesse_max_cm_s` (entre les deux, en ligne droite) : la longueur d'un pas est la
	 * vitesse divisée par la cadence (un civil qui flâne fait de petits pas lents, un joueur qui court de grands pas rapides).
	 * 0 : un seul son par événement (saut, atterrissage, mains).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pas")
	float cadence_min_pas_s = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pas")
	float cadence_max_pas_s = 0.f;

	/** Les autres l'entendent jusqu'à cette distance [m] (joueurs et policiers) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pas")
	float portee_m = 15.f;

	/** Même chose pour un PNJ (civil, employé) : la foule ne doit pas couvrir les pas des joueurs [m] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pas")
	float portee_pnj_m = 8.f;

	/** Niveau de l'allure [dB] (0 = la course) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pas")
	float volume_db = 0.f;

	/** Ses propres pas, entendus sans distance (vue à la 1re personne) [dB] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pas")
	float volume_soi_db = -8.f;

	/** Voix de cette allure jouées en même temps au plus (au-delà, la plus lointaine s'arrête) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pas")
	int32 voix_max = 8;
};

/** Une ligne de Data/Chute.csv (JOUEUR) : les dégâts d'une chute, décidés par le serveur */
USTRUCT(BlueprintType)
struct FHotPointLigneChute : public FTableRowBase
{
	GENERATED_BODY()

	/** En dessous de cette hauteur de chute [m], aucun dégât (un étage, un muret, le toit d'une voiture) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chute")
	float hauteur_sans_degats_m = 4.f;

	/** À partir de cette hauteur [m], toute la santé part : le personnage est mis à terre (jamais tué : GAME_DESIGN §6) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chute")
	float hauteur_a_terre_m = 16.f;

	/** Les atterrissages juste après l'apparition (réapparition, téléportation d'essai) ne comptent pas [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chute")
	float ignorer_apres_apparition_s = 2.f;

	/** À partir de cette vitesse verticale [cm/s], l'atterrissage s'entend et secoue la vue de celui qui tombe */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chute")
	float atterrissage_sonore_cm_s = 350.f;

	/** Force de la secousse de vue à la hauteur « à terre » (0 : coupée) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chute")
	float secousse_max = 1.f;
};

/** Le sol sous les pieds, d'après les noms (matière physique, maillage, acteur), comme les impacts de balles (T05c) */
enum class EHotPointSolPas : uint8
{
	Beton,      // bitume, pavés, dalles, carrelage, intérieur : le cas par défaut
	Terre,      // terre, herbe, gravier, sable, boue
	Metal,      // tôle, conteneur, grille, échelle, toit de voiture
	Bois        // planches, ponton, parquet (sons du béton, plus graves, tant qu'aucun son de bois n'est fourni)
};

/** Ce que fait le personnage quand un son de pas part */
enum class EHotPointAllurePas : uint8
{
	Aucune,
	Marche,
	Course,
	Accroupi,
	Rampe,
	Saut,
	Atterrissage,
	Mains        // les mains qui prennent appui (début d'une escalade)
};

namespace HotPointSystemes
{
	// ---- tables (la source de vérité est le CSV de Data/ ; la table livrée est /Game/Donnees/DT_*) ----
	HOTPOINT_API FHotPointTableCsv& TablePas();
	HOTPOINT_API FHotPointTableCsv& TablePasAllures();
	HOTPOINT_API FHotPointTableCsv& TableChute();
	HOTPOINT_API UScriptStruct* StructurePas();
	HOTPOINT_API UScriptStruct* StructurePasAllure();
	HOTPOINT_API UScriptStruct* StructureChute();

	/** La ligne JOUEUR de Data/Chute.csv (valeurs du code si elle manque) */
	HOTPOINT_API FHotPointLigneChute LireChute();

	HOTPOINT_API const TCHAR* NomSol(EHotPointSolPas Sol);
	HOTPOINT_API const TCHAR* NomAllure(EHotPointAllurePas Allure);

	/** Le sol d'après les noms réunis de la matière physique, du composant, de sa matière et de l'acteur (insensible à la casse) */
	HOTPOINT_API EHotPointSolPas SolDepuisNoms(const FString& Noms);

	/**
	 * L'allure d'un pas d'après la vitesse au sol et le mode de déplacement (HotPointMouvement : accroupi, rampe).
	 * Sous `VitesseMarcheMin` : aucune ; à partir de `VitesseCourseMin` : course.
	 */
	HOTPOINT_API EHotPointAllurePas AllureDepuis(float VitesseSolCmS, bool bAccroupi, bool bRampe, float VitesseMarcheMin, float VitesseCourseMin);

	/** La hauteur de chute équivalente [m] à une vitesse verticale d'arrivée [cm/s] sous une gravité [cm/s², valeur absolue] : v² / 2g */
	HOTPOINT_API float HauteurEquivalenteM(float VitesseVerticaleCmS, float GraviteCmS2);

	/**
	 * Les dégâts d'une chute de `HauteurM` mètres : 0 jusqu'à `hauteur_sans_degats_m`, puis proportionnels à la hauteur (donc à
	 * l'énergie de l'impact) jusqu'à la santé entière à `hauteur_a_terre_m`.
	 */
	HOTPOINT_API float DegatsDeChute(float HauteurM, float SanteMax, const FHotPointLigneChute& Ligne);

	/** La longueur d'un pas [cm] à cette vitesse pour cette allure (0 : allure sans pas, faite d'un seul son) */
	HOTPOINT_API float FouleeCm(const FHotPointLignePasAllure& Allure, float VitesseSolCmS);

	/** Les chemins d'objets d'une ligne de Pas.csv (motifs « ## » développés) */
	HOTPOINT_API TArray<FString> CheminsSons(const FHotPointLignePas& Ligne);
}
