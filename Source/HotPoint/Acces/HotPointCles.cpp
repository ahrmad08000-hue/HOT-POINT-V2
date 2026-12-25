#include "Acces/HotPointCles.h"
#include "Competences/HotPointCompetences.h"

#include "Acces/HotPointSerrures.h"
#include "Carriere/HotPointCarriere.h"
#include "Crime/Lieux/HotPointLieu.h"
#include "Crime/Lieux/HotPointObjectif.h"
#include "Data/HotPointHorloge.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HotPoint.h"
#include "PNJ/HotPointCivil.h"
#include "PNJ/HotPointPnjTables.h"
#include "Prison/HotPointBlessure.h"
#include "Sac/HotPointSac.h"
#include "Salon/HotPointSalon.h"
#include "UI/HotPointTextes.h"
#include "Ville/Commerces/HotPointEmploye.h"

namespace HotPointCles
{
	namespace ClesInterne
	{
		/** Un civil doit passer aussi près d'un porteur tué pour le trouver [cm] */
		constexpr double TrouveCm = 1500.0;

		struct FTout
		{
			TArray<FModele> Modeles;
			TMap<FName, float> Reglages;
			TMap<FName, FString> Lieux;
		};

		FTout Charger()
		{
			FTout T;
			TArray<TMap<FString, FString>> L;
			if (!HotPointUI::LireCsv(TEXT("Data/Acces/Cles.csv"), L) || L.IsEmpty()) { UE_LOG(LogHotPoint, Error, TEXT("Clés : Data/Acces/Cles.csv illisible")); }
			for (const TMap<FString, FString>& C : L)
			{
				FModele& M = T.Modeles.AddDefaulted_GetRef();
				M.Nom = FName(*C.FindRef(TEXT("Name")));
				M.Objet = FName(*C.FindRef(TEXT("objet")));
				M.Affiche = C.FindRef(TEXT("nom"));
				M.Niveau = FCString::Atoi(*C.FindRef(TEXT("niveau")));
				M.Usages = FCString::Atoi(*C.FindRef(TEXT("usages")));
				M.bNuit = FCString::Atoi(*C.FindRef(TEXT("nuit"))) != 0;
				TArray<FString> Mots;
				C.FindRef(TEXT("types_serrure")).ParseIntoArray(Mots, TEXT(";"));
				for (const FString& Mot : Mots) { M.Types.Add(FName(*Mot)); }
			}
			L.Reset();
			if (!HotPointUI::LireCsv(TEXT("Data/Acces/Trousseau.csv"), L) || L.IsEmpty()) { UE_LOG(LogHotPoint, Error, TEXT("Clés : Data/Acces/Trousseau.csv illisible")); }
			for (const TMap<FString, FString>& C : L) { T.Reglages.Add(FName(*C.FindRef(TEXT("Name"))), FCString::Atof(*C.FindRef(TEXT("valeur")))); }
			L.Reset();
			HotPointUI::LireCsv(TEXT("Data/Lieux.csv"), L);
			for (const TMap<FString, FString>& C : L) { T.Lieux.Add(FName(*C.FindRef(TEXT("Name"))), C.FindRef(TEXT("nom_affiche"))); }
			return T;
		}

		const FTout& Donnees()
		{
			static const FTout T = Charger();
			return T;
		}
	}

	const FModele* Modele(FName Cle) { return ClesInterne::Donnees().Modeles.FindByPredicate([Cle](const FModele& M) { return M.Nom == Cle; }); }
	float Reglage(FName Nom) { return ClesInterne::Donnees().Reglages.FindRef(Nom); }

	FName DuObjet(FName Objet, FName TypeLieu)
	{
		int32 Voulu = 0;
		for (const HotPointSerrures::FSerrure& S : HotPointSerrures::Toutes()) { if (S.TypeLieu == TypeLieu) { Voulu = FMath::Max(Voulu, S.Niveau); } }
		const FModele* Mieux = nullptr;
		for (const FModele& M : ClesInterne::Donnees().Modeles)
		{
			if (M.Objet == Objet && (!Mieux || (M.Niveau <= Voulu && M.Niveau > Mieux->Niveau))) { Mieux = &M; }
		}
		return Mieux ? Mieux->Nom : NAME_None;
	}

	FName DuPorteur(FName Porteur, FName TypeLieu, FName DejaOuvert)
	{
		FName Mieux;
		float Plus = 0.f;
		for (const HotPointSerrures::FSerrure& S : HotPointSerrures::Toutes())
		{
			if (S.TypeLieu != TypeLieu || S.Objectif.IsNone() || S.Objectif == DejaOuvert || S.Cles.IsEmpty() || !S.Porteurs.Contains(Porteur)) { continue; }
			const float SansCle = HotPointSerrures::Choisir(S, nullptr, false).DureeS;
			if (SansCle > Plus) { Plus = SansCle; Mieux = S.Cles[0]; }
		}
		return Mieux;
	}

	bool Ouvre(const FHotPointCle& Cle, const HotPointSerrures::FSerrure& S, FName Lieu, bool bNuit)
	{
		const FModele* M = Modele(Cle.Cle);
		if (!M || Lieu.IsNone() || Cle.Lieu != Lieu || !M->Types.Contains(S.Type) || (M->bNuit && !bNuit)) { return false; }
		// un badge de niveau N ouvre les niveaux 1 à N ; une clé, seulement les serrures qui la citent
		return M->Niveau > 0 ? M->Niveau >= S.Niveau : S.Cles.Contains(Cle.Cle);
	}

	int32 Choisir(const TArray<FHotPointCle>& Cles, const HotPointSerrures::FSerrure& S, FName Lieu, bool bNuit)
	{
		const auto Rang = [](const FHotPointCle& C) { return (C.bSure ? 100000 : 0) + (C.Usages > 0 ? C.Usages : 10000); };
		int32 Mieux = INDEX_NONE;
		for (int32 I = 0; I < Cles.Num(); ++I)
		{
			if (Ouvre(Cles[I], S, Lieu, bNuit) && (Mieux == INDEX_NONE || Rang(Cles[I]) < Rang(Cles[Mieux]))) { Mieux = I; }
		}
		return Mieux;
	}

	bool Ranger(TArray<FHotPointCle>& Dans, const FHotPointCle& Cle, int32 Places)
	{
		if (FHotPointCle* Deja = Dans.FindByPredicate([&Cle](const FHotPointCle& C) { return C.Est(Cle.Cle, Cle.Lieu); }))
		{
			Deja->Usages = FMath::Max(Deja->Usages, Cle.Usages);
			Deja->Version = FMath::Max(Deja->Version, Cle.Version);
			Deja->bSure |= Cle.bSure;
			return true;
		}
		if (Dans.Num() >= Places) { return false; }
		Dans.Add(Cle);
		return true;
	}

	int32 Places(const APawn* Joueur)
	{
		const UHotPointCarriere* C = Joueur ? UHotPointCarriere::De(Joueur->GetPlayerState()) : nullptr;
		const int32 Legende = C ? FMath::Min(FMath::FloorToInt32(C->Legende(false) * Reglage(TEXT("places_par_legende"))), static_cast<int32>(Reglage(TEXT("places_legende_max")))) : 0;
		return FMath::Clamp(static_cast<int32>(Reglage(TEXT("places"))) + Legende + FMath::RoundToInt(HotPointCompetences::Bonus(Joueur, TEXT("CLES_PLACES"))), 1, FMath::Max(1, static_cast<int32>(Reglage(TEXT("places_max")))));
	}

	bool EstProtege(const APawn* Joueur)
	{
		const UHotPointSalon* S = UHotPointSalon::De(Joueur);
		return S && S->GetNiveau(false) <= static_cast<int32>(Reglage(TEXT("niveau_protege")));
	}

	bool Nuit(const UObject* Contexte)
	{
		const UHotPointHorloge* H = UHotPointHorloge::Get(Contexte);
		float Heure = 12.f;
		const FHotPointLigneFoule& F = HotPointPnjTables::Foule();
		return H && H->Heure(Heure) && UHotPointHorloge::DansLaPlage(Heure, F.nuit_debut_h, F.nuit_fin_h);
	}

	FString NomLieu(FName Lieu)
	{
		const FString* Nom = ClesInterne::Donnees().Lieux.Find(Lieu);
		return Nom && !Nom->IsEmpty() ? *Nom : (Lieu.IsNone() ? FString() : Lieu.ToString().Replace(TEXT("_"), TEXT(" ")));
	}

	FString Texte(const FHotPointCle& Cle)
	{
		const FModele* M = Modele(Cle.Cle);
		const FString Nom = M ? M->Affiche : Cle.Cle.ToString();
		return Cle.Lieu.IsNone() ? Nom : Nom + TEXT(" — ") + NomLieu(Cle.Lieu);
	}
}

UHotPointCles* UHotPointCles::Get(const UObject* Contexte)
{
	const UWorld* W = Contexte ? Contexte->GetWorld() : nullptr;
	return W ? W->GetSubsystem<UHotPointCles>() : nullptr;
}

bool UHotPointCles::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* W = Cast<UWorld>(Outer);
	return W && W->IsGameWorld() && Super::ShouldCreateSubsystem(Outer);
}

TStatId UHotPointCles::GetStatId() const { RETURN_QUICK_DECLARE_CYCLE_STAT(UHotPointCles, STATGROUP_Tickables); }

void UHotPointCles::ServeurVol(FName Lieu, AActor* Porteur)
{
	const UWorld* W = GetWorld();
	// un second vol dans le même lieu ne lui rend pas du temps : la première alerte reste
	if (!W || W->GetNetMode() == NM_Client || Lieu.IsNone() || Vols.ContainsByPredicate([Lieu](const FVol& V) { return V.Lieu == Lieu; })) { return; }
	FVol& V = Vols.AddDefaulted_GetRef();
	V.Lieu = Lieu;
	V.Porteur = Porteur;
	V.DepuisS = W->GetTimeSeconds();
}

void UHotPointCles::Tick(float Delta)
{
	Super::Tick(Delta);
	Attente -= Delta;
	if (Attente > 0.f) { return; }
	Attente = 1.f;
	const double T = GetWorld()->GetTimeSeconds();
	TArray<FName> Changer;
	for (FVol& V : Vols)
	{
		const AActor* P = V.Porteur.Get();
		const AHotPointEmploye* E = Cast<AHotPointEmploye>(P);
		const AHotPointCivil* C = Cast<AHotPointCivil>(P);
		if (!((E && !E->EstVivant()) || (C && (C->EstMort() || (C->GetBlessure() && C->GetBlessure()->EstATerre())))))
		{
			V.TombeS = -1.0;
			if (T - V.DepuisS >= HotPointCles::Reglage(TEXT("serrure_changee_s"))) { Changer.Add(V.Lieu); }
			continue;
		}
		if (V.TombeS < 0.0) { V.TombeS = T; }
		if (T - V.TombeS < HotPointCles::Reglage(TEXT("porteur_trouve_s"))) { continue; }
		for (TActorIterator<AHotPointCivil> It(GetWorld()); It; ++It)
		{
			if (*It != P && !It->EstMort() && FVector::DistSquared(It->GetActorLocation(), P->GetActorLocation()) < FMath::Square(HotPointCles::ClesInterne::TrouveCm)) { Changer.Add(V.Lieu); break; }
		}
	}
	for (const FName Lieu : Changer) { ServeurChangerSerrure(Lieu); }
}

void UHotPointCles::ServeurChangerSerrure(FName Lieu)
{
	UWorld* W = GetWorld();
	if (!W || W->GetNetMode() == NM_Client || Lieu.IsNone()) { return; }
	++Versions.FindOrAdd(Lieu);
	Vols.RemoveAll([Lieu](const FVol& V) { return V.Lieu == Lieu; });
	UE_LOG(LogHotPoint, Log, TEXT("CLES : la serrure de %s est changée (version %d)"), *Lieu.ToString(), Version(Lieu));
	// les sacs au sol et ce qui attend un joueur sont triés quand on les reprend (UHotPointSac)
	for (TActorIterator<ACharacter> It(W); It; ++It) { if (UHotPointSac* Sac = UHotPointSac::De(*It)) { Sac->ServeurTrierCles(true); } }
}

#if !UE_BUILD_SHIPPING
/** Essais : le joueur de cette machine (si elle est le serveur) reçoit une clé : HotPoint.Cles.Donner CLE_PORTE <lieu> */
static FAutoConsoleCommandWithWorldAndArgs GClesDonner(TEXT("HotPoint.Cles.Donner"), TEXT("Essais (T49) : clé, lieu (ICI : le plus proche)"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
	{
		const APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
		UHotPointSac* Sac = PC && A.Num() > 0 ? UHotPointSac::De(PC->GetPawn()) : nullptr;
		if (!Sac) { return; }
		FName Lieu = A.Num() > 1 ? FName(*A[1]) : NAME_None;
		if (Lieu == TEXT("ICI"))
		{
			double Pres = MAX_dbl;
			for (TActorIterator<AHotPointObjectif> It(W); It; ++It)
			{
				const double D = FVector::DistSquared(It->GetActorLocation(), PC->GetPawn()->GetActorLocation());
				if (It->GetLieu() && D < Pres) { Pres = D; Lieu = It->GetLieu()->GetNomLieu(); }
			}
		}
		Sac->ServeurRecevoirCle(FName(*A[0]), Lieu);
	}));
#endif
