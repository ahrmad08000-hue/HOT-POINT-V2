#include "Partie/HotPointReapparitionPartie.h"

#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/PlayerState.h"
#include "HotPoint.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointDeconnexionPartie.h"
#include "Partie/HotPointPartieEtat.h"
#include "Partie/HotPointViesPartie.h"
#include "Police/HotPointMilitaireIA.h"
#include "Prison/HotPointArrestation.h"
#include "Police/HotPointPolicierIA.h"

namespace
{
	const FName ReapEtiquetteVoleur(TEXT("HotPoint.Reapparition.Voleur"));
	const FName ReapEtiquettePolice(TEXT("HotPoint.Reapparition.Police"));

	float ReapReglage(const TCHAR* Nom, float ParDefaut)
	{
		return HotPointPartieDonnees::Reglage(Nom, ParDefaut);
	}
}

UHotPointReapparitionPartie* UHotPointReapparitionPartie::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointReapparitionPartie>() : nullptr;
}

bool UHotPointReapparitionPartie::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld() && HotPointPartieDonnees::ReglesActives(); // interrupteur général (Partie.csv)
}

void UHotPointReapparitionPartie::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Hasard.GenerateNewSeed();
	UHotPointPartie* P = Collection.InitializeDependency<UHotPointPartie>();
	UHotPointViesPartie* V = Collection.InitializeDependency<UHotPointViesPartie>();
	if (P)
	{
		HAvance = P->OnAvance.AddUObject(this, &UHotPointReapparitionPartie::SurAvance);
		HMoment = P->OnMoment.AddUObject(this, &UHotPointReapparitionPartie::SurMoment);
	}
	if (V)
	{
		HVie = V->OnViePerdue.AddUObject(this, &UHotPointReapparitionPartie::SurViePerdue);
	}
	if (UHotPointDeconnexionPartie* D = Collection.InitializeDependency<UHotPointDeconnexionPartie>())
	{
		// parti pendant son attente : elle est annulée (il réapparaîtra sans écran s'il revient)
		HAbsent = D->OnAbsent.AddLambda([this](APlayerState* J, const FHotPointAbsence&)
		{
			Attentes.RemoveAll([J](const FAttente& A) { return A.Joueur.Get() == J; });
		});
	}
}

bool UHotPointReapparitionPartie::ServeurReapparaitreSansEcran(APlayerState* Joueur)
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	const UHotPointViesPartie* V = UHotPointViesPartie::Get(this);
	if (!EstServeur() || !P || !V || !Joueur || V->GetEtat(Joueur) != EHotPointEtatVie::AttenteRetour)
	{
		return false;
	}
	FAttente* A = Attentes.FindByPredicate([Joueur](const FAttente& X) { return X.Joueur.Get() == Joueur; });
	if (!A)
	{
		A = &Attentes.AddDefaulted_GetRef();
		A->Joueur = Joueur;
	}
	A->bVoleur = P->GetCamp(Joueur) == EHotPointEquipe::Bandit;
	A->bLieuConnu = false;
	A->Retour = FHotPointRetour();
	Reapparaitre(*A);
	return true;
}

bool UHotPointReapparitionPartie::ServeurReapparaitreIci(APlayerState* Joueur, const FTransform& Point)
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	const UHotPointViesPartie* V = UHotPointViesPartie::Get(this);
	if (!EstServeur() || !P || !V || !Joueur || V->GetEtat(Joueur) != EHotPointEtatVie::AttenteRetour)
	{
		return false;
	}
	FAttente* A = Attentes.FindByPredicate([Joueur](const FAttente& X) { return X.Joueur.Get() == Joueur; });
	if (!A)
	{
		A = &Attentes.AddDefaulted_GetRef();
		A->Joueur = Joueur;
	}
	A->bVoleur = P->GetCamp(Joueur) == EHotPointEquipe::Bandit;
	A->bLieuConnu = false;
	A->Retour = FHotPointRetour();
	Reapparaitre(*A, &Point);
	return true;
}

void UHotPointReapparitionPartie::Deinitialize()
{
	if (UHotPointPartie* P = UHotPointPartie::Get(this))
	{
		P->OnAvance.Remove(HAvance);
		P->OnMoment.Remove(HMoment);
	}
	if (UHotPointViesPartie* V = UHotPointViesPartie::Get(this))
	{
		V->OnViePerdue.Remove(HVie);
	}
	if (UHotPointDeconnexionPartie* D = UHotPointDeconnexionPartie::Get(this))
	{
		D->OnAbsent.Remove(HAbsent);
	}
	Super::Deinitialize();
}

bool UHotPointReapparitionPartie::EstServeur() const
{
	const UWorld* Monde = GetWorld();
	return Monde && Monde->GetNetMode() != NM_Client;
}

UHotPointReapparitionPartie::FAttente* UHotPointReapparitionPartie::Trouver(const APlayerState* Joueur)
{
	return Joueur ? Attentes.FindByPredicate([Joueur](const FAttente& A) { return A.Joueur.Get() == Joueur; }) : nullptr;
}

const UHotPointReapparitionPartie::FAttente* UHotPointReapparitionPartie::Trouver(const APlayerState* Joueur) const
{
	return Joueur ? Attentes.FindByPredicate([Joueur](const FAttente& A) { return A.Joueur.Get() == Joueur; }) : nullptr;
}

const FHotPointRetour* UHotPointReapparitionPartie::GetRetour(const APlayerState* Joueur) const
{
	const FAttente* A = Trouver(Joueur);
	return A ? &A->Retour : nullptr;
}

// ---- Vie perdue → attente -------------------------------------------------------------------------------------

void UHotPointReapparitionPartie::SurViePerdue(APlayerState* Joueur, EHotPointCauseVie Cause, int32 Restantes, const TArray<AActor*>& Auteurs)
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	if (!EstServeur() || !P || !Joueur)
	{
		return;
	}
	// T133 : en cellule, ni écran de retour ni point de réapparition : la cellule le rendra au jeu
	const APawn* Detenu = Joueur->GetPawn();
	const UHotPointArrestation* Arr = Detenu ? Detenu->FindComponentByClass<UHotPointArrestation>() : nullptr;
	if (HotPointPartie::EstArrestation(Cause) && Arr && Arr->EstEnCellule())
	{
		return;
	}
	FAttente* A = Trouver(Joueur);
	if (!A)
	{
		A = &Attentes.AddDefaulted_GetRef();
		A->Joueur = Joueur;
	}
	const float Maintenant = P->GetHeurePartieS();
	A->bVoleur = P->GetCamp(Joueur) == EHotPointEquipe::Bandit;
	A->bLieuConnu = false;
	if (const APawn* Pion = Joueur->GetPawn())
	{
		A->LieuPerte = Pion->GetActorLocation();
		A->bLieuConnu = true;
	}
	FHotPointRetour& R = A->Retour;
	R = FHotPointRetour();
	if (Restantes <= 0)
	{
		// éliminé : ni écran de retour ni réapparition (B9) ; l'entrée reste pour la protection (vide)
		Envoyer(*A);
		return;
	}
	R.bEnAttente = true;
	R.OuvertA = Maintenant;
	if (A->bVoleur)
	{
		R.bEcran = true;
		R.ValiderDesA = Maintenant + ReapReglage(TEXT("retour_min_s"), 10.f);
		R.OfficeA = Maintenant + ReapReglage(TEXT("retour_max_s"), 20.f);
	}
	else
	{
		R.ValiderDesA = Maintenant + ReapReglage(TEXT("reapparition_police_s"), 10.f);
		R.OfficeA = R.ValiderDesA;
	}
	Envoyer(*A);
	if (R.bEcran)
	{
		OnRetourOuvert.Broadcast(Joueur, R);
	}
}

bool UHotPointReapparitionPartie::ServeurValider(APlayerState* Joueur)
{
	FAttente* A = EstServeur() ? Trouver(Joueur) : nullptr;
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	if (!A || !P || !A->Retour.bEnAttente || !A->Retour.bEcran || A->Retour.bValide)
	{
		UE_LOG(LogHotPoint, Display, TEXT("Réapparition : « Valider » refusé (%s n'est pas sur l'écran de retour)"), Joueur ? *Joueur->GetPlayerName() : TEXT("?"));
		return false;
	}
	A->Retour.bValide = true;
	UE_LOG(LogHotPoint, Display, TEXT("Réapparition : « Valider » accepté pour %s à %.1f s (écran ouvert à %.1f s, valide dès %.1f s)"),
		*Joueur->GetPlayerName(), P->GetHeurePartieS(), A->Retour.OuvertA, A->Retour.ValiderDesA);
	if (P->GetHeurePartieS() + KINDA_SMALL_NUMBER >= A->Retour.ValiderDesA)
	{
		Reapparaitre(*A);
	}
	else
	{
		Envoyer(*A); // le choix est gardé, la réapparition aura lieu à ValiderDesA
	}
	return true;
}

void UHotPointReapparitionPartie::SurAvance(float Avant, float Apres)
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	if (!P || !P->EstJouee())
	{
		return;
	}
	for (int32 I = 0; I < Attentes.Num(); ++I)
	{
		FAttente& A = Attentes[I];
		if (!A.Retour.bEnAttente)
		{
			continue;
		}
		const bool bValideEtPret = A.Retour.bValide && Apres + KINDA_SMALL_NUMBER >= A.Retour.ValiderDesA;
		const bool bOffice = Apres + KINDA_SMALL_NUMBER >= A.Retour.OfficeA;
		if (bValideEtPret || bOffice)
		{
			Reapparaitre(A);
		}
	}
}

void UHotPointReapparitionPartie::SurMoment(EHotPointMomentPartie Ancien, EHotPointMomentPartie Nouveau)
{
	if (Nouveau == EHotPointMomentPartie::MiseEnPlace || Nouveau == EHotPointMomentPartie::Bilan)
	{
		// partie neuve ou finie : plus aucune réapparition
		for (FAttente& A : Attentes)
		{
			A.Retour = FHotPointRetour();
			Envoyer(A);
		}
		Attentes.Reset();
	}
}

void UHotPointReapparitionPartie::ServeurSignalerTir(APlayerState* Joueur)
{
	if (FAttente* A = EstServeur() ? Trouver(Joueur) : nullptr; A && A->Retour.ProtegeJusquA >= 0.f)
	{
		A->Retour.ProtegeJusquA = -1.f;
		Envoyer(*A);
	}
}

bool UHotPointReapparitionPartie::EstProtege(const APlayerState* Joueur) const
{
	const FAttente* A = Trouver(Joueur);
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	return A && P && A->Retour.ProtegeJusquA >= 0.f && P->GetHeurePartieS() < A->Retour.ProtegeJusquA;
}

// ---- La réapparition ------------------------------------------------------------------------------------------

void UHotPointReapparitionPartie::Reapparaitre(FAttente& A, const FTransform* PointImpose)
{
	APlayerState* PS = A.Joueur.Get();
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	UHotPointViesPartie* V = UHotPointViesPartie::Get(this);
	if (!PS || !P || !V)
	{
		A.Retour = FHotPointRetour();
		return;
	}
	FTransform Point = FTransform::Identity;
	FString Raison;
	bool bPoint = false;
	if (PointImpose)
	{
		Point = *PointImpose;
		Raison = TEXT("réanimé chez le médecin");
		bPoint = true;
	}
	else
	{
		bPoint = ChoisirPoint(PS, Point, &Raison);
	}
	const float Protection = ReapReglage(A.bVoleur ? TEXT("protection_voleur_s") : TEXT("protection_police_s"), A.bVoleur ? 5.f : 10.f);
	A.Retour.bEnAttente = false;
	A.Retour.bEcran = false;
	A.Retour.ProtegeJusquA = P->GetHeurePartieS() + Protection;
	UE_LOG(LogHotPoint, Display, TEXT("Réapparition : %s à %s (%s), protégé %.0f s"), *PS->GetPlayerName(),
		bPoint ? *Point.GetLocation().ToCompactString() : TEXT("(aucun point de son camp)"), *Raison, Protection);
	V->ServeurRetourEnJeu(PS);

	// l'exécutant par défaut : téléporter son personnage, ou en faire un par le mode de jeu en cours
	if (bPoint && ReapReglage(TEXT("executer_reapparition"), 1.f) > 0.5f)
	{
		AController* Controleur = Cast<AController>(PS->GetOwner());
		if (APawn* Pion = PS->GetPawn())
		{
			Pion->TeleportTo(Point.GetLocation(), Point.Rotator(), false, true);
		}
		else if (AGameModeBase* Mode = GetWorld() ? GetWorld()->GetAuthGameMode() : nullptr; Mode && Controleur)
		{
			Mode->RestartPlayerAtTransform(Controleur, Point);
		}
	}
	Envoyer(A);
	OnReapparition.Broadcast(PS, Point, Protection);
}

void UHotPointReapparitionPartie::Envoyer(const FAttente& A)
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	if (AHotPointPartieJoueur* Canal = P ? P->GetCanal(A.Joueur.Get()) : nullptr)
	{
		Canal->ServeurDefinirRetour(A.Retour);
	}
}

void UHotPointReapparitionPartie::Positions(TArray<FVector>& Forces) const
{
	UWorld* Monde = GetWorld();
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	if (!Monde || !P)
	{
		return;
	}
	for (APlayerState* J : P->GetJoueurs())
	{
		if (P->GetCamp(J) == EHotPointEquipe::Police && J->GetPawn())
		{
			Forces.Add(J->GetPawn()->GetActorLocation());
		}
	}
	for (TActorIterator<AHotPointPolicierIA> It(Monde); It; ++It)
	{
		if (const APawn* Pion = It->GetPawn())
		{
			Forces.Add(Pion->GetActorLocation());
		}
	}
	for (TActorIterator<AHotPointMilitaireIA> It(Monde); It; ++It)
	{
		if (const APawn* Pion = It->GetPawn())
		{
			Forces.Add(Pion->GetActorLocation());
		}
	}
}

void UHotPointReapparitionPartie::Points(bool bVoleur, TArray<FTransform>& Sortie) const
{
	UWorld* Monde = GetWorld();
	if (!Monde)
	{
		return;
	}
	const FName Etiquette = bVoleur ? ReapEtiquetteVoleur : ReapEtiquettePolice;
	const FName Depart = bVoleur ? FName(TEXT("Voleur")) : FName(TEXT("Police"));
	for (TActorIterator<AActor> It(Monde); It; ++It)
	{
		const APlayerStart* Depart_ = Cast<APlayerStart>(*It);
		if (It->ActorHasTag(Etiquette) || (Depart_ && Depart_->PlayerStartTag == Depart))
		{
			Sortie.Add(It->GetActorTransform());
		}
	}
}

bool UHotPointReapparitionPartie::ChoisirPoint(APlayerState* Joueur, FTransform& Sortie, FString* Raison)
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	if (!P || !Joueur)
	{
		return false;
	}
	const bool bVoleur = P->GetCamp(Joueur) == EHotPointEquipe::Bandit;
	TArray<FTransform> Candidats;
	Points(bVoleur, Candidats);
	if (Candidats.Num() == 0)
	{
		if (Raison)
		{
			*Raison = TEXT("aucun point de son camp sur la carte");
		}
		return false;
	}
	if (!bVoleur)
	{
		// policier : l'un des points du commissariat (à l'intérieur, hors de vue de la rue : placement du lot 08)
		Sortie = Candidats[Hasard.RandRange(0, Candidats.Num() - 1)];
		if (Raison)
		{
			*Raison = TEXT("commissariat");
		}
		return true;
	}
	// voleur : au hasard parmi les points à plus de 150 m de toute force et à plus de 200 m de sa perte ; sinon le moins mauvais
	TArray<FVector> Forces;
	Positions(Forces);
	const FAttente* A = Trouver(Joueur);
	const float LoinForces = ReapReglage(TEXT("reapparition_loin_forces_m"), 150.f) * 100.f;
	const float LoinPerte = ReapReglage(TEXT("reapparition_loin_mort_m"), 200.f) * 100.f;
	TArray<int32> Bons;
	int32 Meilleur = 0;
	float MeilleureMarge = -UE_BIG_NUMBER;
	for (int32 I = 0; I < Candidats.Num(); ++I)
	{
		const FVector L = Candidats[I].GetLocation();
		float MinForce = UE_BIG_NUMBER;
		for (const FVector& F : Forces)
		{
			MinForce = FMath::Min(MinForce, static_cast<float>(FVector::Dist(L, F)));
		}
		const float DPerte = (A && A->bLieuConnu) ? static_cast<float>(FVector::Dist(L, A->LieuPerte)) : UE_BIG_NUMBER;
		if (MinForce >= LoinForces && DPerte >= LoinPerte)
		{
			Bons.Add(I);
		}
		// le moins mauvais : la plus grande marge sur la plus serrée des deux règles
		const float Marge = FMath::Min(MinForce - LoinForces, DPerte - LoinPerte);
		if (Marge > MeilleureMarge)
		{
			MeilleureMarge = Marge;
			Meilleur = I;
		}
	}
	if (Bons.Num() > 0)
	{
		Sortie = Candidats[Bons[Hasard.RandRange(0, Bons.Num() - 1)]];
		if (Raison)
		{
			*Raison = FString::Printf(TEXT("tiré parmi %d points sûrs sur %d"), Bons.Num(), Candidats.Num());
		}
	}
	else
	{
		Sortie = Candidats[Meilleur];
		if (Raison)
		{
			*Raison = FString::Printf(TEXT("aucun point sûr sur %d : le moins exposé"), Candidats.Num());
		}
	}
	return true;
}
