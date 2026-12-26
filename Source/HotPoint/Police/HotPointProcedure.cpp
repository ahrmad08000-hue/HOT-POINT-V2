#include "Police/HotPointProcedure.h"
#include "Competences/HotPointCompetences.h"

#include "Carriere/HotPointCarriere.h"
#include "Carriere/HotPointCarriereTables.h"
#include "Core/HotPointEtatJoueur.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HotPoint.h"
#include "PNJ/HotPointCivil.h"
#include "Player/HotPointActeur.h"
#include "Player/HotPointTouches.h"
#include "Prison/HotPointArrestation.h"
#include "Sac/HotPointSac.h"
#include "Sens/HotPointSens.h"
#include "UI/HotPointMenusPack.h"

namespace HotPointProcedure
{
	FName Juger(const FCas& C)
	{
		if (C.bCivil) { return TEXT("BAVURE_CIVIL"); }
		if (C.bMenotte || !C.bRecherche) { return TEXT("BAVURE_GRAVE"); }
		return C.bNonLetal || C.bArme || (C.bSomme && C.bFui) ? NAME_None : FName(TEXT("BAVURE"));
	}
	bool DejaFouille(const AActor* Policier, const AActor* Menotte)
	{
		const UHotPointProcedure* P = UHotPointProcedure::De(Policier);
		return P && P->Fouille == Menotte;
	}
	static float R(const TCHAR* Cle, float Defaut) { return HotPointSens::Reglage(Cle, Defaut); }
}

UHotPointProcedure::UHotPointProcedure()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UHotPointProcedure::ServeurSommer_Implementation() { Sommer(); }

bool UHotPointProcedure::EstSomme() const
{
	return GetWorld()->GetTimeSeconds() - Recue.Le < HotPointProcedure::R(TEXT("sommation_s"), 3.f);
}

bool UHotPointProcedure::Sommer()
{
	APawn* P = Pion();
	const AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(P);
	const AGameStateBase* G = GetWorld()->GetGameState();
	const double T = GetWorld()->GetTimeSeconds();
	if (!G || !E || !P->HasAuthority() || E->GetEquipe() != EHotPointEquipe::Police || HotPointActeur::Neutralise(P)
		|| T - DerniereSommation < HotPointProcedure::R(TEXT("sommation_reprise_s"), 2.f)) { return false; }
	DerniereSommation = T;
	const FVector Oeil = P->GetPawnViewLocation();
	const FVector Regard = P->GetViewRotation().Vector();
	APawn* Mieux = nullptr;
	double MieuxCos = 0.7; // 45° autour du regard
	const double PorteeCm = 100.0 * (HotPointProcedure::R(TEXT("sommation_portee_m"), 15.f) + HotPointCompetences::Bonus(P, TEXT("SOMMATION")));
	for (const APlayerState* J : G->PlayerArray)
	{
		APawn* Lui = J ? J->GetPawn() : nullptr;
		const AHotPointEtatJoueur* S = AHotPointEtatJoueur::De(Lui);
		if (!S || S->GetEquipe() != EHotPointEquipe::Bandit || !S->EstRecherche() || HotPointActeur::Neutralise(Lui)) { continue; }
		const FVector Vers = Lui->GetActorLocation() - Oeil;
		if (Vers.Size() > PorteeCm) { continue; }
		const double Cos = FVector::DotProduct(Vers.GetSafeNormal(), Regard);
		if (Cos <= MieuxCos) { continue; }
		FHitResult H;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(HotPointSommation), false, P);
		Q.AddIgnoredActor(Lui);
		if (AActor* Voiture = Lui->GetAttachParentActor()) { Q.AddIgnoredActor(Voiture); }
		if (GetWorld()->LineTraceSingleByChannel(H, Oeil, Lui->GetPawnViewLocation(), ECC_Visibility, Q)) { continue; }
		Mieux = Lui;
		MieuxCos = Cos;
	}
	// le cri s'entend, qu'il vise quelqu'un ou non
	if (UHotPointOuie* O = UHotPointOuie::Get(this)) { O->ServeurBruit(TEXT("SOMMATION"), P->GetActorLocation(), P); }
	UHotPointProcedure* Sien = De(Mieux);
	if (!Sien)
	{
		ClientDire(TEXT("Personne à sommer ici"), 1.5f);
		return false;
	}
	if (T - Sien->Recue.MeriteLe >= HotPointProcedure::R(TEXT("sommation_merite_s"), 60.f))
	{
		Sien->Recue.MeriteLe = T;
		if (UHotPointCarriere* C = UHotPointCarriere::De(P)) { C->ServeurNoterMerite(TEXT("SOMMATION")); }
	}
	Sien->ServeurEtreSomme();
	ClientDire(TEXT("Sommation faite"), 1.5f);
	return true;
}

void UHotPointProcedure::ServeurEtreSomme()
{
	if (!GetOwner()->HasAuthority()) { return; }
	const double T = GetWorld()->GetTimeSeconds();
	// sommer encore un fuyard ne remet pas sa fuite à zéro
	if (T - Recue.Le > HotPointProcedure::R(TEXT("sommation_vaut_s"), 30.f)) { Recue.bFui = false; }
	if (!Recue.bFui) { Recue.Ou = GetOwner()->GetActorLocation(); }
	Recue.Le = T;
	ClientDire(TEXT("POLICE ! NE BOUGEZ PLUS !"), HotPointProcedure::R(TEXT("sommation_s"), 3.f));
}

FName UHotPointProcedure::ServeurJugerTir(AActor* Victime, bool bNonLetal)
{
	APawn* P = Pion();
	const AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(P);
	const AHotPointEtatJoueur* S = AHotPointEtatJoueur::De(Victime);
	const bool bCivil = Cast<AHotPointCivil>(Victime) != nullptr;
	if (!E || !P->HasAuthority() || E->GetEquipe() != EHotPointEquipe::Police || (!bCivil && (!S || S->GetEquipe() != EHotPointEquipe::Bandit))) { return NAME_None; }
	const double T = GetWorld()->GetTimeSeconds();
	HotPointProcedure::FCas Cas;
	Cas.bCivil = bCivil;
	Cas.bNonLetal = bNonLetal;
	if (S)
	{
		const UHotPointArrestation* A = Victime->FindComponentByClass<UHotPointArrestation>();
		Cas.bMenotte = A && A->EstMenotte();
		Cas.bRecherche = S->EstRecherche();
		Cas.bArme = S->EstArme();
		if (const UHotPointProcedure* Sien = De(Victime))
		{
			Cas.bSomme = T - Sien->Recue.Le < HotPointProcedure::R(TEXT("sommation_vaut_s"), 30.f);
			Cas.bFui = Sien->Recue.bFui;
		}
	}
	const FName Faute = HotPointProcedure::Juger(Cas);
	if (Faute.IsNone()) { return NAME_None; }
	// une rafale, une cartouche de chevrotine : une seule faute
	double& Dernier = DernierTir.FindOrAdd(Victime, -1e9);
	const bool bMeme = T - Dernier < HotPointProcedure::R(TEXT("bavure_rafale_s"), 10.f);
	Dernier = T;
	if (bMeme) { return NAME_None; }
	UHotPointCarriere* C = UHotPointCarriere::De(P);
	if (C) { C->ServeurNoterMerite(Faute); }
	Bavures.RemoveAll([T](double Le) { return T - Le > HotPointProcedure::R(TEXT("rapport_bavure_s"), 1200.f); });
	Bavures.Add(T);
	const bool bRapport = Bavures.Num() >= 2;
	FString Rapport = TEXT("RAPPORT DE BAVURE : deux en moins de 20 minutes");
	if (bRapport)
	{
		if (C)
		{
			const int32 Avant = C->GetGrade();
			C->ServeurNoterMerite(TEXT("RAPPORT_BAVURE"));
			if (C->GetGrade() < Avant) { Rapport = FString::Printf(TEXT("RAPPORT DE BAVURE : tu redeviens %s jusqu'à la fin de la partie"), *HotPointCarriereTables::NomGrade(C->GetGrade())); }
		}
		Bavures.Reset();
	}
	ClientDire(bRapport ? *Rapport : Faute == TEXT("BAVURE") ? TEXT("BAVURE : tir sans sommation") : TEXT("BAVURE GRAVE : cette personne ne risquait pas la force"), 5.f);
	UE_LOG(LogHotPoint, Display, TEXT("T31 : %s de %s sur %s%s"), *Faute.ToString(), *P->GetName(), *Victime->GetName(), bRapport ? TEXT(", rapport") : TEXT(""));
	return Faute;
}

void UHotPointProcedure::ServeurFouilleFaite(AActor* Menotte)
{
	const UHotPointSac* Sac = UHotPointSac::De(Menotte);
	const AHotPointEtatJoueur* S = AHotPointEtatJoueur::De(Menotte);
	if (!Sac || !S || !GetOwner()->HasAuthority()) { return; }
	ClientFouille(Menotte);
	const FString Texte = FString::Printf(TEXT("FOUILLE de %s : %d $ et %d objet(s), butin de %d $"), *S->GetPlayerName(), Sac->GetArgent(), Sac->GetContenu().Cases.Num(), Sac->GetValeurButin());
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APawn* Autre = It->Get() ? It->Get()->GetPawn() : nullptr;
		const AHotPointEtatJoueur* J = AHotPointEtatJoueur::De(Autre);
		UHotPointProcedure* R = J && J->GetEquipe() == EHotPointEquipe::Police ? De(Autre) : nullptr;
		if (R) { R->ClientDire(Texte, 5.f); }
	}
}

void UHotPointProcedure::ClientDire_Implementation(const FString& Texte, float DureeS)
{
	Invite = Texte;
	InviteFin = GetWorld()->GetTimeSeconds() + DureeS;
}

void UHotPointProcedure::ClientFouille_Implementation(AActor* Menotte) { Fouille = Menotte; }

void UHotPointProcedure::TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Fonction)
{
	Super::TickComponent(Delta, Type, Fonction);
	APawn* P = Pion();
	if (!P) { return; }
	const double T = GetWorld()->GetTimeSeconds();
	if (P->HasAuthority() && !Recue.bFui && T - Recue.Le < HotPointProcedure::R(TEXT("sommation_vaut_s"), 30.f)
		&& FVector::Dist2D(P->GetActorLocation(), Recue.Ou) > HotPointProcedure::R(TEXT("sommation_fuite_m"), 3.f) * 100.0)
	{
		Recue.bFui = true;
	}
	const APlayerController* PC = Cast<APlayerController>(P->GetController());
	if (!PC || !PC->IsLocalController()) { return; }
	if (T >= InviteFin) { Invite.Reset(); }
	if (Fouille.IsValid())
	{
		// relâché ou emmené : on pourra le refouiller s'il est repris
		const UHotPointArrestation* A = Fouille->FindComponentByClass<UHotPointArrestation>();
		if (!A || !A->EstMenotte()) { Fouille = nullptr; }
	}
	const AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(P);
	const bool bF = PC->IsInputKeyDown(HotPointTouches::Touche(TEXT("Sommer")));
	if (bF && !bTenue && E && E->GetEquipe() == EHotPointEquipe::Police && !HotPointActeur::EnVoiture(P) && !HotPointActeur::Neutralise(P) && !UHotPointMenusPack::EstOuvert(GetWorld())) { Demander(); }
	bTenue = bF;
}
