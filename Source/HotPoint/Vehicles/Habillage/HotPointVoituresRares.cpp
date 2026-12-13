#include "Vehicles/Habillage/HotPointVoituresRares.h"

#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "HotPoint.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Vehicles/Habillage/HotPointHabillage.h"
#include "Vehicles/Voiture/HotPointCarrosserie.h"
#include "Vehicles/Voiture/HotPointVoiture.h"

namespace
{
	TAutoConsoleVariable<int32> CVarRaresPoseAuDepart(
		TEXT("HotPoint.VoituresRares"),
		1,
		TEXT("Voitures rares posées au départ de la ville neuve : 0 jamais, 1 oui sauf pendant les essais automatiques, 2 toujours"));

	/** Les cellules d'une ligne CSV (guillemets permis, « "" » pour un guillemet) */
	TArray<FString> CellulesRares(const FString& Ligne)
	{
		TArray<FString> Out;
		FString Courante;
		bool bGuillemets = false;
		for (int32 I = 0; I < Ligne.Len(); ++I)
		{
			const TCHAR C = Ligne[I];
			if (C == TEXT('"'))
			{
				if (bGuillemets && I + 1 < Ligne.Len() && Ligne[I + 1] == TEXT('"'))
				{
					Courante.AppendChar(C);
					++I;
				}
				else
				{
					bGuillemets = !bGuillemets;
				}
			}
			else if (C == TEXT(',') && !bGuillemets)
			{
				Out.Add(Courante.TrimStartAndEnd());
				Courante.Reset();
			}
			else
			{
				Courante.AppendChar(C);
			}
		}
		Out.Add(Courante.TrimStartAndEnd());
		return Out;
	}

	/** La famille de lieux : la note jusqu'au « ; » */
	FString FamilleRare(const FString& Note)
	{
		int32 Position = INDEX_NONE;
		return (Note.FindChar(TEXT(';'), Position) ? Note.Left(Position) : Note).TrimStartAndEnd();
	}

	template <typename T>
	void MelangerRares(TArray<T>& Liste, FRandomStream& Hasard)
	{
		for (int32 I = Liste.Num() - 1; I > 0; --I)
		{
			Liste.Swap(I, Hasard.RandRange(0, I));
		}
	}
}

// ============================================================================================================
// Données
// ============================================================================================================

FString HotPointVoituresRares::CheminReglages()
{
	return FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Data") / TEXT("VoituresRares.csv"));
}

bool HotPointVoituresRares::LireReglagesTexte(const FString& Texte, FHotPointReglagesRares& Out, FString& Erreur)
{
	Out = FHotPointReglagesRares();
	Erreur.Reset();
	TArray<FString> Lignes;
	Texte.ParseIntoArrayLines(Lignes);
	if (Lignes.Num() < 2)
	{
		Erreur = TEXT("tableau vide");
		return false;
	}
	const TArray<FString> Entete = CellulesRares(Lignes[0]);
	const int32 ICle = Entete.IndexOfByKey(TEXT("Name"));
	const int32 IValeur = Entete.IndexOfByKey(TEXT("valeur"));
	if (ICle == INDEX_NONE || IValeur == INDEX_NONE)
	{
		Erreur = TEXT("colonnes Name et valeur attendues");
		return false;
	}
	for (int32 I = 1; I < Lignes.Num(); ++I)
	{
		const TArray<FString> C = CellulesRares(Lignes[I]);
		if (!C.IsValidIndex(FMath::Max(ICle, IValeur)) || C[ICle].IsEmpty())
		{
			continue;
		}
		const FString& Cle = C[ICle];
		const FString& Valeur = C[IValeur];
		if (Cle == TEXT("nombre_par_partie"))
		{
			Out.NombreParPartie = FMath::Max(0, FCString::Atoi(*Valeur));
		}
		else if (Cle == TEXT("type_place"))
		{
			Out.TypePlace = Valeur;
		}
		else if (Cle == TEXT("type_voiture"))
		{
			Out.TypeVoiture = FName(*Valeur);
		}
		else if (Cle == TEXT("graine"))
		{
			Out.Graine = FCString::Atoi(*Valeur);
		}
		else if (Cle == TEXT("hauteur_pose_cm"))
		{
			Out.HauteurPoseCm = FMath::Clamp(FCString::Atof(*Valeur), 0.f, 300.f);
		}
		else
		{
			Erreur = FString::Printf(TEXT("clé inconnue « %s » (ligne %d)"), *Cle, I + 1);
			return false;
		}
	}
	return true;
}

FHotPointReglagesRares HotPointVoituresRares::LireReglages()
{
	FHotPointReglagesRares Reglages;
	FString Texte, Erreur;
	if (!FFileHelper::LoadFileToString(Texte, *CheminReglages()) || !LireReglagesTexte(Texte, Reglages, Erreur))
	{
		UE_LOG(LogHotPoint, Warning, TEXT("Voitures rares : %s illisible (%s) : réglages par défaut"), *CheminReglages(), *Erreur);
		Reglages = FHotPointReglagesRares();
	}
	return Reglages;
}

TArray<FHotPointPlaceRare> HotPointVoituresRares::LirePlaces(const FString& TexteCsv, const FString& TypePlace)
{
	TArray<FHotPointPlaceRare> Places;
	TArray<FString> Lignes;
	TexteCsv.ParseIntoArrayLines(Lignes);
	if (Lignes.Num() < 2)
	{
		return Places;
	}
	const TArray<FString> Entete = CellulesRares(Lignes[0]);
	const int32 INom = Entete.IndexOfByKey(TEXT("Name"));
	const int32 IType = Entete.IndexOfByKey(TEXT("type"));
	const int32 IX = Entete.IndexOfByKey(TEXT("x_m"));
	const int32 IY = Entete.IndexOfByKey(TEXT("y_m"));
	const int32 IZ = Entete.IndexOfByKey(TEXT("z_m"));
	const int32 ILacet = Entete.IndexOfByKey(TEXT("lacet_deg"));
	const int32 INotes = Entete.IndexOfByKey(TEXT("notes"));
	if (INom == INDEX_NONE || IType == INDEX_NONE || IX == INDEX_NONE || IY == INDEX_NONE || IZ == INDEX_NONE || ILacet == INDEX_NONE)
	{
		return Places;
	}
	const int32 Max = FMath::Max(FMath::Max(FMath::Max(INom, IType), FMath::Max(IX, IY)), FMath::Max(IZ, ILacet));
	for (int32 I = 1; I < Lignes.Num(); ++I)
	{
		const TArray<FString> C = CellulesRares(Lignes[I]);
		if (C.Num() <= Max || C[INom].IsEmpty() || C[IType] != TypePlace)
		{
			continue;
		}
		FHotPointPlaceRare Place;
		Place.Nom = FName(*C[INom]);
		// le repère de la ville neuve : en mètres, x et y comme Unreal (comme UHotPointCommissariat::ReperesVilleNeuve)
		Place.Repere = FTransform(FRotator(0.f, FCString::Atof(*C[ILacet]), 0.f),
			FVector(FCString::Atod(*C[IX]), FCString::Atod(*C[IY]), FCString::Atod(*C[IZ])) * 100.0);
		Place.Famille = C.IsValidIndex(INotes) ? FamilleRare(C[INotes]) : FString();
		if (Place.Famille.IsEmpty())
		{
			Place.Famille = Place.Nom.ToString();   // sans note : une famille à elle seule
		}
		Places.Add(Place);
	}
	return Places;
}

TArray<FHotPointPlaceRare> HotPointVoituresRares::PlacesVilleNeuve(const FString& TypePlace)
{
	FString Texte;
	const FString Chemin = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Data") / TEXT("VilleNeuve") / TEXT("Reperes_VilleNeuve.csv"));
	if (!FFileHelper::LoadFileToString(Texte, *Chemin))
	{
		UE_LOG(LogHotPoint, Warning, TEXT("Voitures rares : %s illisible"), *Chemin);
		return {};
	}
	return LirePlaces(Texte, TypePlace);
}

TArray<FName> HotPointVoituresRares::LignesRares()
{
	TArray<FName> Lignes;
	for (const TPair<FName, FHotPointCarrosserie>& Paire : HotPointCarrosserie::Toutes())
	{
		if (Paire.Value.Camp == TEXT("rare") && !Paire.Value.Modele3D.IsNull())
		{
			Lignes.Add(Paire.Key);
		}
	}
	Lignes.Sort(FNameLexicalLess());
	return Lignes;
}

TArray<int32> HotPointVoituresRares::ChoisirPlaces(const TArray<FHotPointPlaceRare>& Places, int32 Nombre, FRandomStream& Hasard)
{
	TArray<int32> Choisies;
	const int32 Max = FMath::Min(Nombre, Places.Num());
	if (Max <= 0)
	{
		return Choisies;
	}
	// les familles dans l'ordre du fichier (tirage reproductible pour une graine), puis mélangées, ainsi que les places de chacune
	TArray<FString> Familles;
	TArray<TArray<int32>> ParFamille;
	for (int32 I = 0; I < Places.Num(); ++I)
	{
		int32 F = Familles.IndexOfByKey(Places[I].Famille);
		if (F == INDEX_NONE)
		{
			F = Familles.Add(Places[I].Famille);
			ParFamille.AddDefaulted();
		}
		ParFamille[F].Add(I);
	}
	TArray<int32> Ordre;
	for (int32 F = 0; F < Familles.Num(); ++F)
	{
		Ordre.Add(F);
		MelangerRares(ParFamille[F], Hasard);
	}
	MelangerRares(Ordre, Hasard);
	for (int32 Tour = 0; Choisies.Num() < Max; ++Tour)
	{
		for (const int32 F : Ordre)
		{
			if (ParFamille[F].IsValidIndex(Tour) && Choisies.Num() < Max)
			{
				Choisies.Add(ParFamille[F][Tour]);
			}
		}
	}
	return Choisies;
}

// ============================================================================================================
// Le sous-système
// ============================================================================================================

UHotPointVoituresRares* UHotPointVoituresRares::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointVoituresRares>() : nullptr;
}

bool UHotPointVoituresRares::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld();
}

bool UHotPointVoituresRares::EstServeur() const
{
	const UWorld* Monde = GetWorld();
	return Monde && Monde->GetNetMode() != NM_Client;
}

void UHotPointVoituresRares::OnWorldBeginPlay(UWorld& Monde)
{
	Super::OnWorldBeginPlay(Monde);
	const int32 Pose = CVarRaresPoseAuDepart.GetValueOnGameThread();
	if (Monde.GetNetMode() != NM_Client && (Pose >= 2 || (Pose == 1 && !GIsAutomationTesting)))
	{
		ServeurPoserDepuisCarte();
	}
}

bool UHotPointVoituresRares::ServeurPoserDepuisCarte()
{
	const UWorld* Monde = GetWorld();
	if (!Monde || !EstServeur() || bPose || !Monde->GetMapName().EndsWith(TEXT("L_VilleNeuve")))
	{
		return false;
	}
	const FHotPointReglagesRares Reglages = HotPointVoituresRares::LireReglages();
	const TArray<FHotPointPlaceRare> Places = HotPointVoituresRares::PlacesVilleNeuve(Reglages.TypePlace);
	if (Places.Num() == 0)
	{
		UE_LOG(LogHotPoint, Warning, TEXT("Voitures rares : aucune place %s dans Data/VilleNeuve/Reperes_VilleNeuve.csv : aucune voiture rare"), *Reglages.TypePlace);
		return false;
	}
	return ServeurPoser(Places, Reglages.NombreParPartie, Reglages.Graine);
}

bool UHotPointVoituresRares::ServeurPoser(const TArray<FHotPointPlaceRare>& Places, int32 Nombre, int32 Graine)
{
	UWorld* Monde = GetWorld();
	if (!Monde || !EstServeur() || bPose)
	{
		return false;
	}
	const FHotPointReglagesRares Reglages = HotPointVoituresRares::LireReglages();
	TArray<FName> Lignes = HotPointVoituresRares::LignesRares();
	if (Lignes.Num() == 0 || Places.Num() == 0 || Nombre <= 0)
	{
		UE_LOG(LogHotPoint, Warning, TEXT("Voitures rares : rien à poser (%d voitures rares, %d places, %d demandées)"), Lignes.Num(), Places.Num(), Nombre);
		return false;
	}
	// le tirage : une graine fixe (essais) ou le hasard de la partie ; jamais deux fois la même voiture
	FRandomStream Hasard(Graine != 0 ? Graine : static_cast<int32>(FPlatformTime::Cycles64() & 0x7fffffff));
	const TArray<int32> Choix = HotPointVoituresRares::ChoisirPlaces(Places, FMath::Min(Nombre, Lignes.Num()), Hasard);
	MelangerRares(Lignes, Hasard);
	for (int32 K = 0; K < Choix.Num(); ++K)
	{
		const FHotPointPlaceRare& Place = Places[Choix[K]];
		const FTransform Ou(Place.Repere.GetRotation(), Place.Repere.GetLocation() + FVector(0.f, 0.f, Reglages.HauteurPoseCm));
		AHotPointVoiture* Voiture = Monde->SpawnActorDeferred<AHotPointVoiture>(AHotPointVoiture::StaticClass(), Ou, nullptr, nullptr,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (!Voiture)
		{
			continue;
		}
		// garée : un voleur la vole (E maintenu, alarme, crime « vol de voiture ») ; un policier peut la prendre comme toute voiture garée
		Voiture->bGaree = true;
		Voiture->TypeVoiture = Reglages.TypeVoiture;
		Voiture->FinishSpawning(Ou);
		if (!Voiture->ChoisirVoiture(Lignes[K].ToString()))
		{
			UE_LOG(LogHotPoint, Warning, TEXT("Voitures rares : %s n'a pas pu devenir %s : retirée"), *Place.Nom.ToString(), *Lignes[K].ToString());
			Voiture->Destroy();
			continue;
		}
		const int32 NbPeintures = HotPointHabillage::Peintures(Voiture->GetNomCarrosserie()).Num();
		if (NbPeintures > 0)
		{
			Voiture->DefinirHabillage(static_cast<uint8>(Hasard.RandRange(0, FMath::Min(NbPeintures, 256) - 1)), false);
		}
		Voitures.Add(Voiture);
		Occupees.Add(Place);
		UE_LOG(LogHotPoint, Log, TEXT("Voiture rare : %s (%s, peinture %d) sur %s (%s)"), *Voiture->GetNomCarrosserie(), *Lignes[K].ToString(),
			Voiture->GetHabillage().Couleur, *Place.Nom.ToString(), *Place.Famille);
	}
	bPose = true;
	UE_LOG(LogHotPoint, Display, TEXT("Voitures rares posées : %d (demandées %d, %d places, %d voitures rares)"), Voitures.Num(), Nombre, Places.Num(), Lignes.Num());
	return Voitures.Num() > 0;
}

void UHotPointVoituresRares::ServeurRetirer()
{
	if (!EstServeur())
	{
		return;
	}
	for (const TWeakObjectPtr<AHotPointVoiture>& V : Voitures)
	{
		if (AHotPointVoiture* Voiture = V.Get())
		{
			Voiture->Destroy();
		}
	}
	Voitures.Reset();
	Occupees.Reset();
	bPose = false;
}

TArray<AHotPointVoiture*> UHotPointVoituresRares::GetVoitures() const
{
	TArray<AHotPointVoiture*> Liste;
	for (const TWeakObjectPtr<AHotPointVoiture>& V : Voitures)
	{
		if (AHotPointVoiture* Voiture = V.Get())
		{
			Liste.Add(Voiture);
		}
	}
	return Liste;
}
