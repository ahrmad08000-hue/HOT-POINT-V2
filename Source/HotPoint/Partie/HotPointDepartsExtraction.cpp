#include "Partie/HotPointDepartsExtraction.h"

#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "HotPoint.h"
#include "Partie/HotPointExtractionPartie.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointPartieEtat.h"
#include "Partie/HotPointPasseurExtraction.h"

namespace
{
	float R(const TCHAR* Nom, float ParDefaut)
	{
		return HotPointPartieDonnees::ReglageExtraction(Nom, ParDefaut);
	}

	TOptional<bool>& DepartsForces()
	{
		static TOptional<bool> Valeur;
		return Valeur;
	}

	/** gd1_fenetres_s : « 600|1200|1800 » */
	TArray<float> Fenetres()
	{
		TArray<FString> Morceaux;
		HotPointPartieDonnees::ReglageExtractionTexte(TEXT("gd1_fenetres_s")).ParseIntoArray(Morceaux, TEXT("|"));
		TArray<float> Heures;
		for (const FString& M : Morceaux)
		{
			if (M.TrimStartAndEnd().IsNumeric())
			{
				Heures.Add(FCString::Atof(*M));
			}
		}
		return Heures;
	}
}

UHotPointDepartsExtraction* UHotPointDepartsExtraction::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointDepartsExtraction>() : nullptr;
}

void UHotPointDepartsExtraction::ForcerActive(TOptional<bool> Valeur)
{
	DepartsForces() = Valeur;
}

bool UHotPointDepartsExtraction::EstActive()
{
	if (DepartsForces().IsSet())
	{
		return DepartsForces().GetValue();
	}
	// une seule façon à la fois : si le passeur de B est allumé (table ou essai), les départs se taisent
	return !UHotPointPasseurExtraction::EstActive()
		&& HotPointPartieDonnees::ReglageExtractionTexte(TEXT("facon")).TrimStartAndEnd().Equals(TEXT("GD1"), ESearchCase::IgnoreCase);
}

FString UHotPointDepartsExtraction::Quartier(FName NomPoint)
{
	FString S = NomPoint.ToString();
	S.RemoveFromStart(TEXT("EXTRACTION_"));
	S = S.Replace(TEXT("_"), TEXT(" ")).ToLower();
	if (S.Len() > 0)
	{
		S[0] = FChar::ToUpper(S[0]);
	}
	return S;
}

bool UHotPointDepartsExtraction::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld() && HotPointPartieDonnees::ReglesActives();
}

void UHotPointDepartsExtraction::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	if (UHotPointPartie* P = Collection.InitializeDependency<UHotPointPartie>())
	{
		HAvance = P->OnAvance.AddUObject(this, &UHotPointDepartsExtraction::SurAvance);
		HMoment = P->OnMoment.AddUObject(this, &UHotPointDepartsExtraction::SurMoment);
	}
	if (UHotPointExtractionPartie* X = Collection.InitializeDependency<UHotPointExtractionPartie>())
	{
		HLancee = X->OnLancee.AddUObject(this, &UHotPointDepartsExtraction::SurLancee);
	}
}

void UHotPointDepartsExtraction::Deinitialize()
{
	if (UHotPointPartie* P = UHotPointPartie::Get(this))
	{
		P->OnAvance.Remove(HAvance);
		P->OnMoment.Remove(HMoment);
	}
	if (UHotPointExtractionPartie* X = UHotPointExtractionPartie::Get(this))
	{
		X->OnLancee.Remove(HLancee);
	}
	Super::Deinitialize();
}

bool UHotPointDepartsExtraction::EstServeur() const
{
	const UWorld* Monde = GetWorld();
	return Monde && Monde->GetNetMode() != NM_Client;
}

void UHotPointDepartsExtraction::SurAvance(float Avant, float Apres)
{
	if (!EstServeur() || !EstActive())
	{
		return;
	}
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	if (!P || !P->EstJouee())
	{
		return;
	}
	const float Duree = R(TEXT("gd1_fenetre_duree_s"), 120.f);
	const float Continu = R(TEXT("gd1_continu_s"), 2100.f);
	const float Rotation = FMath::Max(30.f, R(TEXT("gd1_rotation_s"), 180.f));
	const float Preavis = R(TEXT("gd1_preavis_s"), 30.f);
	const float Fermeture = R(TEXT("fermeture_s"), 2700.f);
	auto Passe = [Avant, Apres](float T) { return Avant < T && T <= Apres; };

	// 1. les départs de 10:00, 20:00, 30:00 (2 min)
	for (const float F : Fenetres())
	{
		if (F < Continu && Passe(F))
		{
			Tirer(F + Duree, true);
		}
	}
	// 2. le continu de 35:00 à 45:00 : un tirage toutes les 3 min, annoncé aux voleurs 30 s avant (le premier est dit par le moment)
	for (float T = Continu; T < Fermeture - 1.f; T += Rotation)
	{
		if (Passe(T))
		{
			Tirer(FMath::Min(T + Rotation, Fermeture), false);
		}
		if (T > Continu && Preavis > 0.f && Passe(T - Preavis))
		{
			UHotPointPartie::Get(this)->ServeurAnnoncer(TEXT("ROTATION_BIENTOT"));
		}
	}
	// 3. les fermetures (un compteur lancé va au bout : c'est le tronc commun qui le garde)
	const int32 Avant1 = Ouverts.Num();
	Ouverts.RemoveAll([Apres](const FOuvert& O) { return O.JusquAS < Apres - KINDA_SMALL_NUMBER; });
	if (Ouverts.Num() != Avant1)
	{
		ProchainePublication = -1.f;
	}
	// 4. ce que voit chacun : à chaque changement, et une fois par seconde (« en cours » chez la police)
	if (Apres >= ProchainePublication)
	{
		Publier(Apres);
		ProchainePublication = Apres + 1.f;
	}
}

void UHotPointDepartsExtraction::Tirer(float JusquAS, bool bAnnoncerVoleurs)
{
	UHotPointExtractionPartie* X = UHotPointExtractionPartie::Get(this);
	UHotPointPartie* P = UHotPointPartie::Get(this);
	if (!X || !P || X->GetPoints().Num() == 0)
	{
		return;
	}
	Fermer();
	const TArray<FHotPointPointExtraction>& Points = X->GetPoints();
	// un point par tiers de la carte, d'ouest en est (rangés par X)
	TArray<int32> Ordre;
	for (int32 I = 0; I < Points.Num(); ++I)
	{
		Ordre.Add(I);
	}
	Ordre.Sort([&Points](int32 A, int32 B) { return Points[A].Centre.X < Points[B].Centre.X; });
	const int32 Voulus = FMath::Clamp(FMath::RoundToInt32(R(TEXT("gd1_points_ouverts"), 3.f)), 1, Points.Num());
	TArray<int32> Tirage;
	for (int32 Essai = 0; Essai < 12; ++Essai)
	{
		Tirage.Reset();
		for (int32 Tiers = 0; Tiers < Voulus; ++Tiers)
		{
			const int32 De = Tiers * Ordre.Num() / Voulus;
			const int32 A = FMath::Max(De, (Tiers + 1) * Ordre.Num() / Voulus - 1);
			Tirage.Add(Ordre[FMath::RandRange(De, A)]);
		}
		Tirage.Sort();
		// jamais les mêmes que la fois d'avant, quand la carte a d'autres points
		if (Tirage != Precedents || Points.Num() <= Voulus)
		{
			break;
		}
	}
	Precedents = Tirage;
	const float Zone = R(TEXT("zone_police_m"), 250.f) * 100.f;
	TArray<FString> Noms;
	for (const int32 I : Tirage)
	{
		FOuvert O;
		O.Point = I;
		O.JusquAS = JusquAS;
		// la zone montrée à la police contient le point, sans le mettre au centre (GD §10 : le quartier, pas la place)
		const FVector2D Decalage = FVector2D(FMath::VRand()).GetSafeNormal() * FMath::FRandRange(0.f, Zone * 0.6f);
		O.ZonePolice = Points[I].Centre + FVector(Decalage.X, Decalage.Y, 0.0);
		Ouverts.Add(O);
		X->ServeurOuvrir(I, UHotPointExtractionPartie::TousLesGroupes, JusquAS);
		Noms.Add(Quartier(Points[I].Nom));
	}
	const FString Liste = FString::Join(Noms, TEXT(", "));
	UE_LOG(LogHotPoint, Display, TEXT("Extraction (GD1) : %s ouverts jusqu'à %d:%02d"), *Liste, FMath::FloorToInt32(JusquAS) / 60, FMath::FloorToInt32(JusquAS) % 60);
	if (bAnnoncerVoleurs)
	{
		P->ServeurAnnoncer(TEXT("EXTRACTION_VOLEURS"));
	}
	P->ServeurAnnoncer(TEXT("EXTRACTION_POLICE"), nullptr, Liste);
	ProchainePublication = -1.f;
}

void UHotPointDepartsExtraction::Fermer()
{
	if (UHotPointExtractionPartie* X = UHotPointExtractionPartie::Get(this))
	{
		for (const FOuvert& O : Ouverts)
		{
			X->ServeurFermer(O.Point, UHotPointExtractionPartie::TousLesGroupes, false);
		}
	}
	Ouverts.Reset();
	ProchainePublication = -1.f;
}

void UHotPointDepartsExtraction::SurLancee(int32 Point, int32 Groupe)
{
	const UHotPointExtractionPartie* X = UHotPointExtractionPartie::Get(this);
	UHotPointPartie* P = UHotPointPartie::Get(this);
	if (EstServeur() && EstActive() && X && P && X->GetPoints().IsValidIndex(Point))
	{
		// la police l'apprend (fiche 01 B6 : « extraction en cours » quand un voleur lance les 30 s), au quartier
		P->ServeurAnnoncer(TEXT("EXTRACTION_EN_COURS"), nullptr, Quartier(X->GetPoints()[Point].Nom));
		ProchainePublication = -1.f;
	}
}

void UHotPointDepartsExtraction::Publier(float Heure)
{
	UHotPointPartie* P = UHotPointPartie::Get(this);
	const UHotPointExtractionPartie* X = UHotPointExtractionPartie::Get(this);
	if (!P || !X)
	{
		return;
	}
	const float Rayon = R(TEXT("rayon_m"), 10.f);
	const float Zone = R(TEXT("zone_police_m"), 250.f);
	TArray<FHotPointPointOuvert> PourVoleurs, PourPolice;
	for (const FOuvert& O : Ouverts)
	{
		if (!X->GetPoints().IsValidIndex(O.Point))
		{
			continue;
		}
		const FHotPointPointExtraction& Pt = X->GetPoints()[O.Point];
		FHotPointPointOuvert V;
		V.Nom = Pt.Nom;
		V.Quartier = Quartier(Pt.Nom);
		V.Centre = Pt.Centre;
		V.RayonM = Rayon;
		V.JusquAS = O.JusquAS;
		PourVoleurs.Add(V);
		FHotPointPointOuvert Po = V;
		Po.Centre = O.ZonePolice;
		Po.RayonM = Zone;
		Po.bZone = true;
		Po.bEnCours = X->EstEnCours(O.Point);
		PourPolice.Add(Po);
	}
	for (APlayerState* J : P->GetJoueurs())
	{
		if (AHotPointPartieJoueur* Canal = J ? P->GetCanal(J) : nullptr)
		{
			const EHotPointEquipe Camp = P->GetCamp(J);
			Canal->ServeurDefinirPointsOuverts(Camp == EHotPointEquipe::Bandit ? PourVoleurs
				: Camp == EHotPointEquipe::Police ? PourPolice : TArray<FHotPointPointOuvert>());
		}
	}
}

void UHotPointDepartsExtraction::SurMoment(EHotPointMomentPartie Ancien, EHotPointMomentPartie Nouveau)
{
	if (Nouveau == EHotPointMomentPartie::MiseEnPlace)
	{
		Ouverts.Reset();
		Precedents.Reset();
		ProchainePublication = -1.f;
	}
	else if (Nouveau == EHotPointMomentPartie::Bilan && EstServeur())
	{
		Fermer();
		Publier(0.f);
	}
}
