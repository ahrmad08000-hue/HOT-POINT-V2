#include "Sens/HotPointRadio.h"
#include "Competences/HotPointCompetences.h"

#include "Core/HotPointEtatJoueur.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Piste/HotPointPiste.h"
#include "Player/HotPointActeur.h"
#include "Player/HotPointTouches.h"
#include "Police/HotPointPolicierIA.h"
#include "Sens/HotPointSens.h"
#include "UI/HotPointMenusPack.h"
#include "UI/HotPointTextes.h"

namespace HotPointRadio
{
	const TArray<FAppel>& Appels()
	{
		static TArray<FAppel> Liste;
		if (Liste.IsEmpty())
		{
			TArray<TMap<FString, FString>> Lignes;
			HotPointUI::LireCsv(TEXT("Data/AppelsRadio.csv"), Lignes);
			for (const TMap<FString, FString>& L : Lignes)
			{
				FAppel& A = Liste.AddDefaulted_GetRef();
				A.Cle = FName(*HotPointUI::Chaine(L, TEXT("Name")));
				A.RepriseS = HotPointUI::Nombre(L, TEXT("reprise_s"));
				A.MarqueS = HotPointUI::Nombre(L, TEXT("marque_s"));
				A.Nom = HotPointUI::Chaine(L, TEXT("nom"));
				A.Texte = HotPointUI::Chaine(L, TEXT("texte"));
			}
		}
		return Liste;
	}
	const FAppel* Appel(FName Cle) { return Appels().FindByPredicate([Cle](const FAppel& A) { return A.Cle == Cle; }); }

	int32 Case(const FVector2D& M, int32 Nombre)
	{
		if (M.Size() < 12.0 || Nombre <= 0) { return -1; }
		const double Angle = FMath::RadiansToDegrees(FMath::Atan2(M.X, M.Y)); // 0 en haut, positif à droite
		return FMath::RoundToInt32(FRotator::ClampAxis(Angle) / (360.0 / Nombre)) % Nombre;
	}
}

UHotPointRadio::UHotPointRadio()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UHotPointRadio::ServeurAppeler_Implementation(FName Appel) { Appeler(Appel); }

APawn* UHotPointRadio::VoleurVu() const
{
	const UHotPointPiste* Piste = UHotPointPiste::Get(this);
	const AGameStateBase* G = GetWorld()->GetGameState();
	if (!Piste || !G) { return nullptr; }
	const FVector Oeil = Pion()->GetPawnViewLocation();
	const FVector Regard = Pion()->GetViewRotation().Vector();
	APawn* Mieux = nullptr;
	double MieuxCos = -1.0;
	for (const APlayerState* J : G->PlayerArray)
	{
		APawn* Lui = J ? J->GetPawn() : nullptr;
		const AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(Lui);
		if (!E || E->GetEquipe() != EHotPointEquipe::Bandit || !E->EstRecherche() || !Piste->PolicierReconnait(Pion(), Lui)) { continue; }
		const double Cos = FVector::DotProduct((Lui->GetActorLocation() - Oeil).GetSafeNormal(), Regard);
		if (Cos > MieuxCos) { Mieux = Lui; MieuxCos = Cos; }
	}
	return Mieux;
}

bool UHotPointRadio::EnvoyerRenfort(const FVector& Lieu) const
{
	AHotPointPolicierIA* Mieux = nullptr;
	double MieuxD = FMath::Square(60000.0);
	for (TActorIterator<AHotPointPolicierIA> It(GetWorld()); It; ++It)
	{
		// libre : il ne suit personne, et il n'est ni posté (rayon nul) ni d'une autre force
		const APawn* P = It->GetPawn();
		if (!P || It->GetCible() || It->EstHorsQuota() || (It->ZoneConnue() && It->GetZoneRayonCm() <= 0.f)) { continue; }
		const double D = FVector::DistSquared(P->GetActorLocation(), Lieu);
		if (D < MieuxD) { Mieux = *It; MieuxD = D; }
	}
	if (Mieux) { Mieux->DefinirZone(Lieu, 1500.f); }
	return Mieux != nullptr;
}

bool UHotPointRadio::Appeler(FName Cle)
{
	APawn* P = Pion();
	const AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(P);
	const HotPointRadio::FAppel* A = HotPointRadio::Appel(Cle);
	if (!A || !E || !P->HasAuthority() || E->GetEquipe() != EHotPointEquipe::Police || HotPointActeur::Neutralise(P)) { return false; }
	const double T = GetWorld()->GetTimeSeconds();
	if (const double* D = Derniers.Find(Cle); D && T - *D < HotPointCompetences::Reduire(P, TEXT("RADIO"), A->RepriseS)) { return false; }

	FVector Lieu = P->GetActorLocation();
	const auto Refuser = [&](const TCHAR* Pourquoi) { ClientReponse(Cle, false, Pourquoi); return false; };
	if (Cle == TEXT("VU"))
	{
		APawn* Lui = VoleurVu();
		if (!Lui) { return Refuser(TEXT("Aucun recherché en vue")); }
		Lieu = Lui->GetActorLocation();
		FHotPointSignalement S;
		S.Source = TEXT("VU_POLICIER_HUMAIN");
		S.Suspect = Lui->GetPlayerState();
		S.Position = Lieu;
		S.bEnVoiture = HotPointActeur::EnVoiture(Lui);
		S.Description = HotPointActeur::Arme(Lui).IsNone() ? TEXT("sans arme en main") : TEXT("armé");
		S.Emetteur = P;
		if (UHotPointPiste* Piste = UHotPointPiste::Get(this)) { Piste->ServeurSignaler(S); }
	}
	else if (Cle == TEXT("RENFORT") && !EnvoyerRenfort(Lieu)) { return Refuser(TEXT("Aucun agent libre")); }
	else if (Cle == TEXT("ZONE_SURE"))
	{
		// la réponse ne dit jamais si un voleur est là : le policier seul juge
		UHotPointPiste* Piste = UHotPointPiste::Get(this);
		if (!Piste || !Piste->ServeurZoneVerifiee(Lieu, HotPointSens::Reglage(TEXT("radio_zone_sure_x"), 0.65f), HotPointSens::Reglage(TEXT("radio_zone_min_m"), 20.f))) { return Refuser(TEXT("Vous n'êtes pas dans une zone de recherche")); }
	}
	Derniers.Add(Cle, T);
	ClientReponse(Cle, true, TEXT("Appel radio : ") + A->Nom);
	if (UHotPointOuie* O = UHotPointOuie::Get(this)) { O->ServeurBruit(TEXT("RADIO"), P->GetActorLocation(), P); }
	if (A->MarqueS > 0.f)
	{
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			APawn* Autre = It->Get() ? It->Get()->GetPawn() : nullptr;
			const AHotPointEtatJoueur* J = AHotPointEtatJoueur::De(Autre);
			UHotPointRadio* R = Autre && Autre != P && J && J->GetEquipe() == EHotPointEquipe::Police ? De(Autre) : nullptr;
			if (R) { R->ClientMarque(Cle, E->GetPlayerName(), Lieu, Cle == TEXT("POURSUITE") ? P : nullptr, Cle == TEXT("VU") ? HotPointCompetences::Bonus(P, TEXT("MARQUE")) : 0.f); }
		}
	}
	return true;
}

void UHotPointRadio::ClientMarque_Implementation(FName Cle, const FString& Auteur, FVector_NetQuantize Lieu, APawn* Suivi, float EnPlusS)
{
	const HotPointRadio::FAppel* A = HotPointRadio::Appel(Cle);
	if (!A) { return; }
	Marques.RemoveAll([&](const FHotPointMarqueRadio& M) { return M.Appel == Cle && M.Auteur == Auteur; });
	if (Marques.Num() >= 6) { Marques.RemoveAt(0); }
	FHotPointMarqueRadio& M = Marques.AddDefaulted_GetRef();
	M.Appel = Cle;
	M.Auteur = Auteur;
	M.Lieu = Lieu;
	M.Suivi = Suivi;
	M.Fin = GetWorld()->GetTimeSeconds() + A->MarqueS + FMath::Clamp(EnPlusS, 0.f, 30.f);
}

void UHotPointRadio::ClientReponse_Implementation(FName Cle, bool bParti, const FString& Texte)
{
	Invite = Texte;
	InviteFin = GetWorld()->GetTimeSeconds() + 2.5;
	// l'hôte a déjà l'heure de l'appel ; chez un client, on la note pour griser la case
	if (bParti) { Derniers.Add(Cle, GetWorld()->GetTimeSeconds()); }
}

float UHotPointRadio::Reprise(FName Cle) const
{
	const HotPointRadio::FAppel* A = HotPointRadio::Appel(Cle);
	const double* D = Derniers.Find(Cle);
	return A && D ? FMath::Max(0.f, HotPointCompetences::Reduire(GetOwner(), TEXT("RADIO"), A->RepriseS) - static_cast<float>(GetWorld()->GetTimeSeconds() - *D)) : 0.f;
}

void UHotPointRadio::FermerRoue()
{
	if (!bRoue) { return; }
	bRoue = false;
	if (APlayerController* PC = Pion() ? Cast<APlayerController>(Pion()->GetController()) : nullptr) { PC->SetIgnoreLookInput(false); }
}

void UHotPointRadio::EndPlay(const EEndPlayReason::Type Raison)
{
	FermerRoue();
	Super::EndPlay(Raison);
}

void UHotPointRadio::TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Fonction)
{
	Super::TickComponent(Delta, Type, Fonction);
	APawn* P = Pion();
	APlayerController* PC = P ? Cast<APlayerController>(P->GetController()) : nullptr;
	if (!PC || !PC->IsLocalController()) { return; }
	const double T = GetWorld()->GetTimeSeconds();
	Marques.RemoveAll([T](const FHotPointMarqueRadio& M) { return T >= M.Fin; });
	if (T >= InviteFin) { Invite.Reset(); }
	const AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(P);
	const bool bPeut = E && E->GetEquipe() == EHotPointEquipe::Police && !HotPointActeur::Neutralise(P) && !UHotPointMenusPack::EstOuvert(GetWorld());
	const bool bTenue = PC->IsInputKeyDown(HotPointTouches::Touche(TEXT("Radio")));
	if (bPeut && bTenue)
	{
		if (!bRoue)
		{
			// la souris choisit l'appel : la vue ne tourne pas pendant ce temps
			bRoue = true;
			Mouvement = FVector2D::ZeroVector;
			Choix = -1;
			PC->SetIgnoreLookInput(true);
		}
		float DX = 0.f, DY = 0.f;
		PC->GetInputMouseDelta(DX, DY);
		Mouvement = (Mouvement + FVector2D(DX, DY) * 10.0).GetClampedToMaxSize(60.0);
		Choix = HotPointRadio::Case(Mouvement, HotPointRadio::Appels().Num());
	}
	else if (bRoue)
	{
		FermerRoue();
		if (bPeut && HotPointRadio::Appels().IsValidIndex(Choix)) { Demander(HotPointRadio::Appels()[Choix].Cle); }
	}
}
