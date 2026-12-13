// Les voitures du plugin de conduite du pack : voir HotPointVoitureDVK.h

#include "Vehicles/Voiture/HotPointVoitureDVK.h"
#include "HotPoint.h"
#include "DVKCarGeometry.h"
#include "DVKCarPreset.h"
#include "DVKVehicleDataAsset.h"
#include "Engine/DataTable.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/Csv/CsvParser.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
	/** Les deux tableaux du plugin, lus une fois (fil du jeu) et gardés pour toute la session */
	TStrongObjectPtr<UDataTable> Preglages;
	TStrongObjectPtr<UDataTable> Geometries;

	UDataTable* LireTableau(TStrongObjectPtr<UDataTable>& Tableau, UScriptStruct* Ligne, const TCHAR* Fichier)
	{
		if (Tableau.IsValid())
		{
			return Tableau.Get();
		}
		const FString Chemin = FPaths::ConvertRelativePathToFull(FPaths::ProjectPluginsDir() / TEXT("DriftVehicleKit") / Fichier);
		FString Texte;
		if (!FFileHelper::LoadFileToString(Texte, *Chemin))
		{
			UE_LOG(LogHotPoint, Error, TEXT("Conduite V2 : %s ne se lit pas"), *Chemin);
			return nullptr;
		}
		UDataTable* Lu = NewObject<UDataTable>(GetTransientPackage());
		Lu->RowStruct = Ligne;
		const TArray<FString> Problemes = Lu->CreateTableFromCSVString(Texte);
		if (Problemes.Num() > 0)
		{
			UE_LOG(LogHotPoint, Warning, TEXT("Conduite V2 : %s : %d problèmes de lecture (premier : %s)"), Fichier, Problemes.Num(), *Problemes[0]);
		}
		Tableau.Reset(Lu);
		return Lu;
	}

	UDataTable* TableauPreglages() { return LireTableau(Preglages, FDVKCarPresetRow::StaticStruct(), TEXT("DVK_CarPresets.csv")); }
	UDataTable* TableauGeometries() { return LireTableau(Geometries, FDVKCarGeometryRow::StaticStruct(), TEXT("DVK_CarGeometry.csv")); }

	/** Data/VoitureDVK_Moteurs.csv : les cylindres de chaque voiture, lus une fois */
	const TMap<FName, int32>& Moteurs()
	{
		static TMap<FName, int32> Lus;
		static bool bLu = false;
		if (!bLu)
		{
			bLu = true;
			FString Texte;
			if (FFileHelper::LoadFileToString(Texte, *FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Data") / TEXT("VoitureDVK_Moteurs.csv"))))
			{
				const FCsvParser Lecteur(Texte);
				const FCsvParser::FRows& Rangs = Lecteur.GetRows();
				for (int32 Index = 1; Index < Rangs.Num(); ++Index)
				{
					if (Rangs[Index].Num() >= 2)
					{
						Lus.Add(FName(Rangs[Index][0]), FCString::Atoi(Rangs[Index][1]));
					}
				}
			}
			else
			{
				UE_LOG(LogHotPoint, Warning, TEXT("Conduite V2 : Data/VoitureDVK_Moteurs.csv ne se lit pas : 4 cylindres pour toutes les voitures"));
			}
		}
		return Lus;
	}

	FHotPointVoitureDVKInfo InfoDe(FName Ligne, const FDVKCarPresetRow& Preglage, const FDVKCarGeometryRow& Geometrie)
	{
		FHotPointVoitureDVKInfo Info;
		Info.Ligne = Ligne;
		Info.Nom = Preglage.DisplayName.IsEmpty() ? Ligne.ToString() : Preglage.DisplayName;
		Info.Chevaux = Preglage.CatalogPS;
		Info.VitesseKmh = Preglage.CatalogTopSpeedKph;
		Info.MasseKg = Geometrie.MassKg > 0.f ? Geometrie.MassKg : Preglage.MassKg;
		if (const int32* Cylindres = Moteurs().Find(Ligne))
		{
			Info.Cylindres = FMath::Clamp(*Cylindres, 2, 12);
		}
		return Info;
	}
}

TArray<FHotPointVoitureDVKInfo> HotPointVoitureDVK::ListerVoitures()
{
	TArray<FHotPointVoitureDVKInfo> Liste;
	UDataTable* P = TableauPreglages();
	UDataTable* G = TableauGeometries();
	if (!P || !G)
	{
		return Liste;
	}
	for (const FName& Ligne : P->GetRowNames())
	{
		const FDVKCarPresetRow* Preglage = P->FindRow<FDVKCarPresetRow>(Ligne, TEXT("HotPointVoitureDVK"), false);
		const FDVKCarGeometryRow* Geometrie = G->FindRow<FDVKCarGeometryRow>(Ligne, TEXT("HotPointVoitureDVK"), false);
		if (Preglage && Geometrie)
		{
			Liste.Add(InfoDe(Ligne, *Preglage, *Geometrie));
		}
	}
	return Liste;
}

namespace
{
	/** La valeur d'une clé de Data/VoitureDVK.csv (colonnes Cle, Valeur, Explication) ; vide si elle manque */
	FString ReglageDVK(const TCHAR* Cle)
	{
		const FString Chemin = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Data") / TEXT("VoitureDVK.csv"));
		FString Texte;
		if (!FFileHelper::LoadFileToString(Texte, *Chemin))
		{
			UE_LOG(LogHotPoint, Warning, TEXT("Conduite V2 : %s ne se lit pas"), *Chemin);
			return FString();
		}
		const FCsvParser Lecteur(Texte);
		for (const TArray<const TCHAR*>& Rang : Lecteur.GetRows())
		{
			if (Rang.Num() >= 2 && FCString::Strcmp(Rang[0], Cle) == 0)
			{
				return FString(Rang[1]).TrimStartAndEnd();
			}
		}
		return FString();
	}
}

FName HotPointVoitureDVK::VoitureDepart()
{
	const FString Valeur = ReglageDVK(TEXT("voiture_depart"));
	return Valeur.IsEmpty() ? FName(TEXT("Thunderbolt_T40")) : FName(*Valeur);
}

bool HotPointVoitureDVK::AntiDerapageAuDepart()
{
	return ReglageDVK(TEXT("anti_derapage")) != TEXT("0");
}

namespace
{
	/** Une option 1 / 0 de Data/VoitureDVK.csv ; absente ou illisible : Defaut (celui du paquet), avec un avertissement */
	bool OptionDVK(const TCHAR* Cle, bool bDefaut)
	{
		const FString Valeur = ReglageDVK(Cle);
		if (Valeur == TEXT("1") || Valeur == TEXT("0"))
		{
			return Valeur == TEXT("1");
		}
		UE_LOG(LogHotPoint, Warning, TEXT("Conduite V2 : Data/VoitureDVK.csv : %s absente ou illisible ('%s') : %d, le défaut du paquet"), Cle, *Valeur, bDefaut ? 1 : 0);
		return bDefaut;
	}
}

FDVKPlayerOptions HotPointVoitureDVK::OptionsJoueur()
{
	// les défauts du paquet (DVKTypes.h, FDVKPlayerOptions) : ABS oui, TCS non, aide de direction oui
	const FDVKPlayerOptions Paquet;
	FDVKPlayerOptions Options;
	Options.bABS = OptionDVK(TEXT("option_abs"), Paquet.bABS);
	Options.bTCS = OptionDVK(TEXT("option_tcs"), Paquet.bTCS);
	Options.bSteeringAid = OptionDVK(TEXT("option_aide_volant"), Paquet.bSteeringAid);
	Options.SteeringDevice = EDVKSteeringDevice::Keyboard;
	return Options;
}

float HotPointVoitureDVK::AdherenceSolSansMatiere()
{
	constexpr float Defaut = 0.9f;
	const FString Valeur = ReglageDVK(TEXT("adherence_sol_sans_matiere"));
	const float Lue = Valeur.IsNumeric() ? FCString::Atof(*Valeur) : -1.f;
	if (Lue <= 0.f)
	{
		UE_LOG(LogHotPoint, Warning, TEXT("Conduite V2 : Data/VoitureDVK.csv : adherence_sol_sans_matiere absente ou illisible ('%s') : %.2f"), *Valeur, Defaut);
		return Defaut;
	}
	return Lue;
}

namespace
{
	/** La force de la nitro du pack (touche Maj) : NitroTorqueGain, la part du couple du moteur ajoutée tant qu'elle brûle, lue dans
	 *  Data/VoitureDVK.csv (nitro_gain_couple) ; absente, illisible ou hors de ]0 ; 2] (une virgule décimale, « 0,35 », se lit 0) :
	 *  le défaut du paquet (DVKTypes.h, 0,35), avec un avertissement */
	float GainNitro()
	{
		const float Defaut = FDVKEngineSettings().NitroTorqueGain;
		const FString Valeur = ReglageDVK(TEXT("nitro_gain_couple"));
		const float Lue = Valeur.IsNumeric() ? FCString::Atof(*Valeur) : -1.f;
		if (Lue <= 0.f || Lue > 2.f)
		{
			UE_LOG(LogHotPoint, Warning, TEXT("Conduite V2 : Data/VoitureDVK.csv : nitro_gain_couple absente ou illisible ('%s') : %.2f, le défaut du paquet"), *Valeur, Defaut);
			return Defaut;
		}
		return Lue;
	}
}

UDVKVehicleDataAsset* HotPointVoitureDVK::Construire(FName Ligne, float CentreBoiteCm, FHotPointVoitureDVKInfo& Info, FString& Erreur)
{
	UDataTable* P = TableauPreglages();
	UDataTable* G = TableauGeometries();
	if (!P || !G)
	{
		Erreur = TEXT("les tableaux du plugin (Plugins/DriftVehicleKit/DVK_CarPresets.csv, DVK_CarGeometry.csv) ne se lisent pas");
		return nullptr;
	}
	const FDVKCarPresetRow* Preglage = P->FindRow<FDVKCarPresetRow>(Ligne, TEXT("HotPointVoitureDVK"), false);
	const FDVKCarGeometryRow* Geometrie = G->FindRow<FDVKCarGeometryRow>(Ligne, TEXT("HotPointVoitureDVK"), false);
	if (!Preglage || !Geometrie)
	{
		Erreur = FString::Printf(TEXT("pas de ligne %s dans %s"), *Ligne.ToString(), Preglage ? TEXT("DVK_CarGeometry.csv") : TEXT("DVK_CarPresets.csv"));
		return nullptr;
	}

	// comme DVKVehiclePawn::SetupCar (PACK_CONDUITE\DVKGame_Host\Source\DVKGameHost\DVKVehiclePawn.cpp) ; rangée dans le paquet
	// temporaire (le plugin marque son paquet « modifié » : jamais celui d'une carte)
	UDVKVehicleDataAsset* Donnees = NewObject<UDVKVehicleDataAsset>(GetTransientPackage());
	UDVKGeometryLibrary::ApplyCarSetup(Donnees, *Preglage, *Geometrie);
	Donnees->ApplyOriginalPreset(*Preglage);
	// la nitro (touche Maj) : aucun tableau du paquet ne la règle ; sa force vient de Data/VoitureDVK.csv. L'embrayage doit laisser
	// passer le couple qu'elle donne, (1 + turbo + nitro) × (couple maxi + frottement au régime maxi) au plus : sinon il la rabote
	// (17 voitures du paquet sur 80 avec 0,70). 0 = embrayage sans limite, laissé tel quel.
	FDVKEngineSettings& Moteur = Donnees->Engine;
	Moteur.NitroTorqueGain = GainNitro();
	if (Donnees->Gearbox.ClutchMaxTorqueNm > 0.f)
	{
		const float Omega = Moteur.LimitRpm * 2.f * PI / 60.f;
		const float Frottement = Moteur.EngineBrakingNm + Moteur.EngineRotationalFriction * Omega + FMath::Square(Moteur.EngineViscousFriction) * Omega * Omega;
		const float CoupleNitro = (1.f + (Moteur.bTurbo ? Moteur.TurboTorqueGain : 0.f) + Moteur.NitroTorqueGain) * (Moteur.PeakTorqueNm * Moteur.TorqueMultiplier + Frottement);
		Donnees->Gearbox.ClutchMaxTorqueNm = FMath::Max(Donnees->Gearbox.ClutchMaxTorqueNm, 1.05f * CoupleNitro);
	}
	for (FDVKWheelSetup* Roue : { &Donnees->FrontLeft, &Donnees->FrontRight, &Donnees->RearLeft, &Donnees->RearRight })
	{
		Roue->Location.Z -= CentreBoiteCm;
	}
	Info = InfoDe(Ligne, *Preglage, *Geometrie);
	return Donnees;
}
