#include "Crime/HotPointTraces.h"

#include "CollisionQueryParams.h"
#include "Components/SphereComponent.h"
#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointEvenements.h"
#include "Crime/HotPointIndices.h"
#include "Crime/HotPointIndicesCarnet.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"
#include "Player/HotPointActeur.h"
#include "UI/HotPointTextes.h"

namespace HotPointTraces
{
	const TArray<FGenre>& Genres()
	{
		static TArray<FGenre> Liste;
		if (Liste.IsEmpty())
		{
			TArray<TMap<FString, FString>> Lignes;
			HotPointUI::LireCsv(TEXT("Data/Indices_Traces.csv"), Lignes);
			for (const TMap<FString, FString>& L : Lignes)
			{
				FGenre& G = Liste.AddDefaulted_GetRef();
				G.Nom = FName(*HotPointUI::Chaine(L, TEXT("Name")));
				G.DureeS = HotPointUI::Nombre(L, TEXT("duree_s"));
				G.LectureS = HotPointUI::Nombre(L, TEXT("lecture_s"));
				G.EffacerS = HotPointUI::Nombre(L, TEXT("effacer_s"));
				G.bPreuve = HotPointUI::Nombre(L, TEXT("preuve")) > 0.f;
				G.bDirection = HotPointUI::Nombre(L, TEXT("direction")) > 0.f;
				G.Affiche = HotPointUI::Chaine(L, TEXT("nom"));
				G.Apprend = HotPointUI::Chaine(L, TEXT("apprend"));
			}
		}
		return Liste;
	}
	const FGenre* Genre(FName Nom) { return Genres().FindByPredicate([Nom](const FGenre& G) { return G.Nom == Nom; }); }
}

// ---- La trace ----

AHotPointTrace::AHotPointTrace()
{
	Zone = CreateDefaultSubobject<USphereComponent>(TEXT("Zone"));
	Zone->SetupAttachment(Racine);
	Zone->InitSphereRadius(50.f);
	Zone->SetRelativeLocation(FVector(0.f, 0.f, 20.f));
	// comme les douilles : la touche E la trouve, rien d'autre ne la touche
	Zone->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Zone->SetCollisionObjectType(ECC_WorldDynamic);
	Zone->SetCollisionResponseToAllChannels(ECR_Ignore);
	Zone->SetGenerateOverlapEvents(false);
	Zone->SetCanEverAffectNavigation(false);
}

void AHotPointTrace::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointTrace, Genre);
	DOREPLIFETIME(AHotPointTrace, bReleve);
	DOREPLIFETIME(AHotPointTrace, bFuite);
	DOREPLIFETIME(AHotPointTrace, FuiteLacetDeg);
}

void AHotPointTrace::SuivreEtat() { Zone->SetCollisionEnabled(bReleve ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryOnly); }

void AHotPointTrace::Dessiner()
{
	if (!bReleve)
	{
		// une plaquette numérotée au sol, en attendant les dessins de pneus, d'éclats et de serrure (assets à choisir par le créateur)
		const int32 Ordre = 1 + FMath::Max(0, HotPointTraces::Genres().IndexOfByPredicate([this](const HotPointTraces::FGenre& G) { return G.Nom == Genre; }));
		PoserMaillage(TEXT("PLAQUETTE_CLASSIQUE"), Ordre, FVector::ZeroVector, 0.f);
		return;
	}
	PoserMaillage(TEXT("CONE_PREUVE"), 0, FVector::ZeroVector, 0.f);
	if (bFuite)
	{
		// +90 : les flèches du pack pointent à gauche de leur lacet (image du 20/12)
		const float Lacet = FuiteLacetDeg - GetActorRotation().Yaw;
		PoserCraie(TEXT("CRAIE_FLECHE"), 1, FRotator(0.f, Lacet, 0.f).Vector() * 60.f, Lacet + 90.f);
	}
}

FHotPointInfoInteraction AHotPointTrace::DonnerInfoInteraction(const APawn* Acteur) const
{
	FHotPointInfoInteraction I;
	const AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(Acteur);
	const HotPointTraces::FGenre* G = HotPointTraces::Genre(Genre);
	if (!E || !G || bReleve) { return I; }
	const bool bPolice = E->GetEquipe() == EHotPointEquipe::Police;
	if (!bPolice && E->GetEquipe() != EHotPointEquipe::Bandit) { return I; }
	I.bDisponible = true;
	I.DureeMaintienS = bPolice ? G->LectureS : G->EffacerS;
	I.Message = FText::FromString(FString::Printf(TEXT("E (maintenir) — %s %s"), bPolice ? TEXT("Relever") : TEXT("Effacer"), *G->Affiche));
	return I;
}

void AHotPointTrace::Interagir(APawn* Acteur)
{
	if (UHotPointTraces* T = UHotPointTraces::Get(this)) { T->ServeurAgir(this, Acteur); }
}

// ---- Le service ----

UHotPointTraces* UHotPointTraces::Get(const UObject* Contexte)
{
	const UWorld* W = Contexte ? Contexte->GetWorld() : nullptr;
	return W ? W->GetSubsystem<UHotPointTraces>() : nullptr;
}

void UHotPointTraces::OnWorldBeginPlay(UWorld& Monde)
{
	Super::OnWorldBeginPlay(Monde);
	if (Monde.GetNetMode() == NM_Client) { return; }
	if (UHotPointEvenements* E = Monde.GetSubsystem<UHotPointEvenements>()) { HCrime = E->OnCrime.AddUObject(this, &UHotPointTraces::SurCrime); }
}

void UHotPointTraces::Deinitialize()
{
	if (UHotPointEvenements* E = GetWorld() ? GetWorld()->GetSubsystem<UHotPointEvenements>() : nullptr) { E->OnCrime.Remove(HCrime); }
	Super::Deinitialize();
}

void UHotPointTraces::SurCrime(const FHotPointCrime& C)
{
	const FString Acte = C.Acte.ToString();
	const FName Genre(C.Acte == TEXT("VITRE_BRISEE") ? TEXT("VITRE") : C.Acte == TEXT("CAMBRIOLAGE") ? TEXT("PORTE_FORCEE") : C.Acte == TEXT("CAMBRIOLAGE_DISCRET") ? TEXT("PORTE_CROCHETEE")
		: Acte.StartsWith(TEXT("VOL_CIVIL_")) ? TEXT("SAC_VIDE") : TEXT(""));
	if (!Genre.IsNone() && C.Auteur && !C.bSurSerrure) { ServeurPoser(Genre, C.Auteur, C.Lieu.IsNearlyZero() ? C.Auteur->GetActorLocation() : C.Lieu); }
}

AHotPointTrace* UHotPointTraces::ServeurPoser(FName Nom, AActor* Auteur, const FVector& Lieu)
{
	UWorld* W = GetWorld();
	const HotPointTraces::FGenre* G = HotPointTraces::Genre(Nom);
	AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(Auteur);
	if (!W || W->GetNetMode() == NM_Client || !G || !E || E->GetEquipe() != EHotPointEquipe::Bandit) { return nullptr; }
	const double T = W->GetTimeSeconds();
	for (const TWeakObjectPtr<AHotPointTrace>& X : Traces)
	{
		// la même trace du même voleur à moins de 5 m : elle dure, il n'y en a pas deux
		if (X.IsValid() && !X->bReleve && X->Genre == Nom && X->Auteur == E && FVector::Dist2D(X->GetActorLocation(), Lieu) < 500.0)
		{
			X->FinA = T + G->DureeS;
			return nullptr;
		}
	}
	// au plus 60 traces : la plus vieille part
	if (Traces.Num() >= 60 && Traces[0].IsValid()) { Traces[0]->Destroy(); Traces.RemoveAt(0); }
	FHitResult H;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(Trace), false, Auteur);
	Q.bFindInitialOverlaps = false; // le lieu d'une serrure est dans sa porte : la trace se pose au sol, pas dedans
	const FVector Sol = W->LineTraceSingleByObjectType(H, Lieu + FVector(0, 0, 50), Lieu - FVector(0, 0, 400), FCollisionObjectQueryParams(ECC_WorldStatic), Q) ? H.ImpactPoint : Lieu;
	AHotPointTrace* N = W->SpawnActorDeferred<AHotPointTrace>(AHotPointTrace::StaticClass(), FTransform(Sol), nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!N) { return nullptr; }
	N->Genre = Nom;
	N->Auteur = E;
	N->PoseeA = T;
	N->FinA = T + G->DureeS;
	N->FinishSpawning(FTransform(Sol));
	Traces.Add(N);
	return N;
}

bool UHotPointTraces::ServeurAgir(AHotPointTrace* X, APawn* Acteur)
{
	const AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(Acteur);
	const HotPointTraces::FGenre* G = X ? HotPointTraces::Genre(X->Genre) : nullptr;
	if (!E || !G || X->bReleve || !X->HasAuthority() || HotPointActeur::Neutralise(Acteur) || FVector::Dist(X->GetActorLocation(), Acteur->GetActorLocation()) > 400.0) { return false; }
	if (E->GetEquipe() == EHotPointEquipe::Bandit)
	{
		Traces.Remove(X);
		X->Destroy();
		return true;
	}
	if (E->GetEquipe() != EHotPointEquipe::Police) { return false; }
	const double T = GetWorld()->GetTimeSeconds();
	X->bReleve = true;
	X->bFuite = G->bDirection && X->bDirectionVue;
	X->FuiteLacetDeg = X->DirectionVueDeg;
	X->FinA = FMath::Max(X->FinA, T + 60.0);
	X->EtatChange();

	AHotPointEtatJoueur* Auteur = X->Auteur.Get();
	FHotPointRapportIndice R;
	R.Genre = X->Genre;
	R.Lecteur = Acteur;
	R.Lieu = X->GetActorLocation();
	R.AgeS = T - X->PoseeA;
	R.bSuspectRecherche = Auteur && Auteur->EstRecherche();
	// comme pour les douilles : un voleur pas recherché n'est pas nommé
	static const TCHAR* Caps[] = { TEXT("nord"), TEXT("nord-est"), TEXT("est"), TEXT("sud-est"), TEXT("sud"), TEXT("sud-ouest"), TEXT("ouest"), TEXT("nord-ouest") };
	R.Texte = FString::Printf(TEXT("[Indice] %s, il y a %.0f s%s%s"), *G->Apprend, R.AgeS,
		X->bFuite ? *FString::Printf(TEXT(", parti vers le %s"), Caps[FMath::RoundToInt32(FRotator::ClampAxis(X->FuiteLacetDeg) / 45.f) % 8]) : TEXT(""),
		G->bPreuve && R.bSuspectRecherche ? *FString::Printf(TEXT(" — %s"), *Auteur->GetPlayerName()) : TEXT(""));
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		const AHotPointEtatJoueur* J = PC ? PC->GetPlayerState<AHotPointEtatJoueur>() : nullptr;
		if (J && J->GetEquipe() == EHotPointEquipe::Police) { AHotPointIndicesCarnet::Ecrire(PC, R.Texte, R.Lieu); }
		else if (J && J == Auteur && G->bPreuve) { AHotPointIndicesCarnet::Ecrire(PC, FString::Printf(TEXT("La police a relevé %s"), *G->Affiche), R.Lieu); }
	}
	if (G->bPreuve && Auteur)
	{
		// une méthode : une preuve au dossier (T28)
		R.Suspect = Auteur->GetPawn();
		R.EtatSuspect = Auteur;
		R.NomSuspect = Auteur->GetPlayerName();
		if (UHotPointIndices* I = UHotPointIndices::Get(this)) { I->OnRapportIndice.Broadcast(R); }
	}
	return true;
}

TArray<AHotPointTrace*> UHotPointTraces::GetTraces() const
{
	TArray<AHotPointTrace*> R;
	for (const TWeakObjectPtr<AHotPointTrace>& X : Traces) { if (X.IsValid()) { R.Add(X.Get()); } }
	return R;
}

bool UHotPointTraces::DansUnPerimetre(const FVector& Lieu) const
{
	const UHotPointIndices* I = UHotPointIndices::Get(this);
	for (const AHotPointIndicesPerimetre* P : I ? I->GetPerimetres() : TArray<AHotPointIndicesPerimetre*>())
	{
		if (P && FVector::Dist2D(P->GetActorLocation(), Lieu) < 1200.0) { return true; }
	}
	return false;
}

void UHotPointTraces::Tick(float Delta)
{
	Super::Tick(Delta);
	Attente -= Delta;
	if (!GetWorld() || GetWorld()->GetNetMode() == NM_Client || Attente > 0.f) { return; }
	Attente = 0.5f;
	const double T = GetWorld()->GetTimeSeconds();
	for (int32 K = Traces.Num() - 1; K >= 0; --K)
	{
		AHotPointTrace* X = Traces[K].Get();
		if (!X) { Traces.RemoveAt(K); continue; }
		// vers où il part : la première position à plus de 4 m, dans les 10 s
		if (!X->bDirectionVue && !X->bReleve && T - X->PoseeA < 10.0)
		{
			const APawn* P = X->Auteur.IsValid() ? X->Auteur->GetPawn() : nullptr;
			const FVector Vers = P ? P->GetActorLocation() - X->GetActorLocation() : FVector::ZeroVector;
			if (Vers.Size2D() > 400.0) { X->bDirectionVue = true; X->DirectionVueDeg = Vers.Rotation().Yaw; }
		}
		if (T < X->FinA) { continue; }
		const HotPointTraces::FGenre* G = HotPointTraces::Genre(X->Genre);
		// scène protégée par le ruban : elle dure deux fois plus longtemps
		if (G && !X->bReleve && T < X->FinA + G->DureeS && DansUnPerimetre(X->GetActorLocation())) { continue; }
		X->Destroy();
		Traces.RemoveAt(K);
	}
}

#if !UE_BUILD_SHIPPING
/** Essais : une trace de chaque genre, en ligne devant le premier joueur ; une sur deux déjà relevée */
static FAutoConsoleCommandWithWorld GHotPointTracesEssai(TEXT("HotPoint.Traces.Essai"), TEXT("une trace de chaque genre devant le premier joueur"),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* W)
	{
		APawn* P = W && W->GetFirstPlayerController() ? W->GetFirstPlayerController()->GetPawn() : nullptr;
		UHotPointTraces* T = UHotPointTraces::Get(W);
		if (!P || !T) { return; }
		const FRotator R(0.f, P->GetViewRotation().Yaw, 0.f);
		int32 K = 0;
		for (const HotPointTraces::FGenre& G : HotPointTraces::Genres())
		{
			AHotPointTrace* X = T->ServeurPoser(G.Nom, P, P->GetActorLocation() + R.Vector() * 260.f + FRotationMatrix(R).GetUnitAxis(EAxis::Y) * (70.f * (K - 2)));
			if (X && K % 2) { X->bReleve = true; X->bFuite = true; X->FuiteLacetDeg = R.Yaw; X->EtatChange(); }
			++K;
		}
	}));
#endif
