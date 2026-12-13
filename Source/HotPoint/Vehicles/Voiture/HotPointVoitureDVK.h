// Les voitures du plugin de conduite du pack (Plugins/DriftVehicleKit, conduite V2, fiche T02z-conduite-V2, 30/10).
//
// Le plugin construit une voiture depuis ses deux tableaux, copiés tels quels avec lui : DVK_CarPresets.csv (moteur, boîte, freins,
// direction, ressorts, pneus…) et DVK_CarGeometry.csv (place des roues, masse, centre de gravité). On la construit comme le pion du
// projet de démonstration du pack (DVKGame_Host, DVKVehiclePawn::SetupCar). La voiture posée au départ : Data/VoitureDVK.csv. Le
// nombre de cylindres de chaque moteur (pour son son) : Data/VoitureDVK_Moteurs.csv, tiré des réglages du pack.

#pragma once

#include "CoreMinimal.h"
#include "DVKTypes.h"

class UDVKVehicleDataAsset;

/** Une voiture des tableaux du plugin, pour le menu et l'écran */
struct FHotPointVoitureDVKInfo
{
	/** Sa ligne dans les deux tableaux (exemple : Thunderbolt_T40) */
	FName Ligne;
	/** Son nom à l'écran (colonne DisplayName) */
	FString Nom;
	/** Fiche du catalogue : chevaux, vitesse maximale [km/h] ; masse [kg] */
	float Chevaux = 0.f;
	float VitesseKmh = 0.f;
	float MasseKg = 0.f;
	/** Cylindres du moteur (Data/VoitureDVK_Moteurs.csv ; 4, la valeur par défaut du jeu, si la voiture n'y est pas) */
	int32 Cylindres = 4;
};

namespace HotPointVoitureDVK
{
	/** Les voitures que le plugin sait construire : les lignes présentes dans les deux tableaux, dans l'ordre du premier */
	HOTPOINT_API TArray<FHotPointVoitureDVKInfo> ListerVoitures();

	/** La voiture posée au départ (Data/VoitureDVK.csv, clé voiture_depart) */
	HOTPOINT_API FName VoitureDepart();

	/** L'anti-dérapage du jeu d'origine en service au départ (Data/VoitureDVK.csv, clé anti_derapage : 1 ou 0) */
	HOTPOINT_API bool AntiDerapageAuDepart();

	/**
	 * Les options du joueur du plugin (PluginPackage du 01/11, FDVKPlayerOptions), lues dans Data/VoitureDVK.csv : option_abs,
	 * option_tcs, option_aide_volant (1 ou 0). Une valeur absente garde le défaut du paquet, avec un avertissement. Appareil : le
	 * clavier (le jeu se conduit au clavier). bESC n'est lu par personne dans le plugin : la voiture le recopie de son anti-dérapage (F6).
	 */
	HOTPOINT_API FDVKPlayerOptions OptionsJoueur();

	/**
	 * L'adhérence d'une roue sur un sol sans matériau physique ou au matériau absent de la table du plugin (Data/VoitureDVK.csv,
	 * adherence_sol_sans_matiere ; 0,9 si absente, avec un avertissement) : UDVKVehicleComponent::UnknownMaterialGrip
	 */
	HOTPOINT_API float AdherenceSolSansMatiere();

	/**
	 * Construit la voiture Ligne comme le pion de démonstration du pack : préréglage puis géométrie (ApplyCarSetup), puis les courbes de
	 * pneus du jeu (ApplyOriginalPreset, nom du PluginPackage du 01/11). Les attaches des roues du tableau sont mesurées depuis le sol : elles sont ramenées au repère de la
	 * boîte, dont le centre est CentreBoiteCm au-dessus du sol. Nul si une ligne manque (Erreur dit laquelle). À garder par celui qui
	 * l'appelle (propriété UPROPERTY) : elle est rangée dans le paquet temporaire.
	 */
	HOTPOINT_API UDVKVehicleDataAsset* Construire(FName Ligne, float CentreBoiteCm, FHotPointVoitureDVKInfo& Info, FString& Erreur);
}
