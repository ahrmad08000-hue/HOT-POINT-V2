// Les deux guichets utilisent le catalogue et les soldes du joueur. Aucun prix ne vient du client.
#include "Core/HotPointEtatJoueur.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointViesPartie.h"
#include "Player/HotPointActeur.h"
#include "Police/HotPointCommissariat.h"
#include "Police/HotPointProcedure.h"
#include "Salon/HotPointBoutique.h"
#include "Salon/HotPointSalon.h"

namespace HotPointGuichet
{
	struct FOffre
	{
		FName Cle;
		FString Texte;
		TOptional<EHotPointService> Unite;
	};

	bool DevantBorne(const AHotPointEtatJoueur& E)
	{
		const APawn* P = E.GetPawn();
		const UHotPointPartie* Partie = UHotPointPartie::Get(&E);
		if (!P || !Partie || !Partie->EstJouee() || HotPointActeur::EnVoiture(P) || HotPointActeur::Neutralise(P)) { return false; }
		const bool bPort = E.GetEquipe() == EHotPointEquipe::Bandit;
		if (!bPort && E.GetService().FinS < 0.f) { return false; }
		for (TActorIterator<AHotPointBorneParc> It(E.GetWorld()); It; ++It)
		{
			if (It->IsA<AHotPointBorneConcession>() != bPort) { continue; }
			const FVector Oeil = P->GetPawnViewLocation();
			const FVector Point = It->GetActorLocation() + FVector(0,0,42);
			if (FVector::DistSquared(Oeil, Point) > FMath::Square(290.) ||
				FVector::DotProduct(Oeil - Point, It->GetActorForwardVector()) <= 0.) { continue; }
			FCollisionQueryParams Ligne(SCENE_QUERY_STAT(Guichet), false, P);
			Ligne.AddIgnoredActor(*It);
			if (!E.GetWorld()->LineTraceTestByChannel(Oeil, Point, ECC_Visibility, Ligne)) { return true; }
		}
		return false;
	}

	TArray<FOffre> Offres(const AHotPointEtatJoueur& E)
	{
		TArray<FOffre> Liste;
		if (!DevantBorne(E)) { return Liste; }
		if (E.EstCivil())
		{
			for (auto U : {EHotPointService::Patrouille, EHotPointService::Swat, EHotPointService::Militaire})
			{
				const TCHAR* Nom = U == EHotPointService::Patrouille ? TEXT("PATROUILLE") : U == EHotPointService::Swat ? TEXT("SWAT") : TEXT("MILITAIRE");
				Liste.Add(FOffre{FName(Nom), FString::Printf(TEXT("POSTE   /   %s   ·   %d min   ·   %d arrestations requises"), Nom,
					FMath::RoundToInt(FHotPointService::Duree(U) / 60.f), FHotPointService::Cout(U)), U});
			}
			return Liste;
		}
		const auto* S = UHotPointSalon::De(const_cast<AHotPointEtatJoueur*>(&E));
		if (!S) { return Liste; }
		const bool bPolice = E.GetEquipe() == EHotPointEquipe::Police;
		for (const auto& A : HotPointBoutique::Articles())
		{
			if (A.bKit || !A.PourCamp(bPolice) || (A.Categorie != EHotPointCategorieArticle::Voiture &&
				(!bPolice || A.Categorie != EHotPointCategorieArticle::Arme))) { continue; }
			const bool bPossede = A.Categorie == EHotPointCategorieArticle::Voiture && S->Possede(A.Nom) > 0;
			const FString Prix = bPossede ? FString(TEXT("Acquis")) : FString::Printf(TEXT("%d $"), S->Facturer(A));
			Liste.Add(FOffre{A.Nom, FString::Printf(TEXT("%s   /   %s   ·   Niv. %d   ·   %s"),
				bPolice ? TEXT("POSTE") : TEXT("CONCESSION DU PORT"), *A.NomAffiche, A.NiveauPour(bPolice), *Prix), {}});
		}
		return Liste;
	}
}

FString AHotPointEtatJoueur::TexteGuichet() const
{
	const auto Liste = HotPointGuichet::Offres(*this);
	if (Liste.IsEmpty()) { return {}; }
	const auto& Ligne = Liste[LigneGuichet % Liste.Num()];
	return (Confirmation == Ligne.Cle && FPlatformTime::Seconds() <= ConfirmerAvantS ? FString(TEXT("VALIDER ?   ")) : FString()) + Ligne.Texte;
}

void AHotPointEtatJoueur::NaviguerGuichet(APlayerController* PC)
{
	const bool bAvant = PC->WasInputKeyJustPressed(EKeys::Right) || PC->WasInputKeyJustPressed(EKeys::Gamepad_DPad_Right);
	const bool bRetour = PC->WasInputKeyJustPressed(EKeys::Left) || PC->WasInputKeyJustPressed(EKeys::Gamepad_DPad_Left);
	if (!bAvant && !bRetour && !PC->WasInputKeyJustPressed(EKeys::Enter) && !PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom)) { return; }
	const auto Liste = HotPointGuichet::Offres(*this);
	if (Liste.IsEmpty()) { Confirmation = NAME_None; return; }
	LigneGuichet = (LigneGuichet + Liste.Num() + int32(bAvant) - int32(bRetour)) % Liste.Num();
	if (bAvant || bRetour) { Confirmation = NAME_None; return; }
	const auto& Ligne = Liste[LigneGuichet];
	if (Confirmation == Ligne.Cle && FPlatformTime::Seconds() <= ConfirmerAvantS)
	{
		Confirmation = NAME_None;
		ServerGuichet(Ligne.Cle);
		return;
	}
	Confirmation = Ligne.Cle;
	ConfirmerAvantS = FPlatformTime::Seconds() + 4.;
}

void AHotPointEtatJoueur::ServerGuichet_Implementation(FName Choix)
{
	const double T = FPlatformTime::Seconds();
	if (T < ProchainAchatS) { return; }
	ProchainAchatS = T + 0.5;
	const auto* Vies = UHotPointViesPartie::Get(this);
	if (!Vies || Vies->GetEtat(this) != EHotPointEtatVie::EnJeu) { return; }
	const auto Liste = HotPointGuichet::Offres(*this);
	const auto* Ligne = Liste.FindByPredicate([Choix](const auto& L) { return L.Cle == Choix; });
	if (!Ligne) { return; }
	FString Dit;
	if (Ligne->Unite.IsSet())
	{
		const float Heure = UHotPointPartie::Get(this)->GetHeurePartieS();
		Dit = Service.Prendre(Heure, Ligne->Unite.GetValue()) ? TEXT("Prise de service confirmée") : TEXT("Arrestations confirmées insuffisantes");
	}
	else if (auto* S = UHotPointSalon::De(this))
	{
		S->ServeurAcheter(Choix, &Dit, false, true);
	}
	if (auto* Message = UHotPointProcedure::De(GetPawn())) { Message->ServeurDire(Dit, 4.f); }
	ForceNetUpdate();
}
