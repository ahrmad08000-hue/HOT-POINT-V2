#include "Crime/HotPointArmeSortie.h"

#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointEvenements.h"
#include "Core/HotPointTypes.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "HotPoint.h"
#include "Piste/HotPointPiste.h"
#include "Piste/HotPointPisteDonnees.h"
#include "Player/HotPointActeur.h"
#include "Police/HotPointProcedure.h"
#include "Ville/Commerces/HotPointCommerceObjets.h"

UHotPointArmeSortie* UHotPointArmeSortie::Get(const UObject* Contexte)
{
	const UWorld* W = Contexte ? Contexte->GetWorld() : nullptr;
	return W ? W->GetSubsystem<UHotPointArmeSortie>() : nullptr;
}

bool UHotPointArmeSortie::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* W = Cast<UWorld>(Outer);
	return W && W->IsGameWorld() && Super::ShouldCreateSubsystem(Outer);
}

TStatId UHotPointArmeSortie::GetStatId() const { RETURN_QUICK_DECLARE_CYCLE_STAT(UHotPointArmeSortie, STATGROUP_Tickables); }

void UHotPointArmeSortie::OnWorldBeginPlay(UWorld& Monde)
{
	Super::OnWorldBeginPlay(Monde);
	if (Monde.GetNetMode() == NM_Client) { return; }
	Lieux = HotPointLieuxGeometrie::LieuxDeLaCarte(Monde.GetMapName());
	if (UHotPointEvenements* E = Monde.GetSubsystem<UHotPointEvenements>()) { HObjet = E->OnObjetIllegalSorti.AddUObject(this, &UHotPointArmeSortie::SurObjet); }
}

void UHotPointArmeSortie::Deinitialize()
{
	if (UHotPointEvenements* E = UHotPointEvenements::Get(this)) { E->OnObjetIllegalSorti.Remove(HObjet); }
	Super::Deinitialize();
}

void UHotPointArmeSortie::Tick(float Delta)
{
	Super::Tick(Delta);
	const UWorld* W = GetWorld();
	Attente -= Delta;
	if (Attente > 0.f || !W || W->GetNetMode() == NM_Client) { return; }
	Attente = 0.5f;
	EnMain.Reset();
	const AGameStateBase* G = W->GetGameState();
	if (!G) { return; }
	for (APlayerState* PS : G->PlayerArray)
	{
		const AHotPointEtatJoueur* E = Cast<AHotPointEtatJoueur>(PS);
		APawn* P = PS ? PS->GetPawn() : nullptr;
		if (!E || !P || E->GetEquipe() == EHotPointEquipe::Police || P->IsHidden() || !HotPointActeur::ArmeAFeu(P) || HotPointActeur::EnVoiture(P) || HotPointActeur::Neutralise(P)) { continue; }
		EnMain.Add(P);
	}
	for (const TWeakObjectPtr<APawn>& Faible : EnMain)
	{
		APawn* P = Faible.Get();
		if (!P) { continue; }
		// filmé, le central est prévenu : qu'il soit dedans ou dehors, le policier qui arrive doit pouvoir l'interpeller
		const bool bFilme = Filmer(P);
		const AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(P);
		if (E && !E->EstRecherche() && (bFilme || EstDehors(P->GetActorLocation()))) { ServeurRendreRecherche(P); }
	}
	Oublier(W->GetTimeSeconds());
}

bool UHotPointArmeSortie::EstDehors(const FVector& Position)
{
	// les volumes d'un intérieur ne se relisent que si on est dans la boîte d'un lieu
	return !Lieux.ContainsByPredicate([&Position](const HotPointLieuxGeometrie::FHotPointLieuPose& L) { return HotPointLieuxGeometrie::EstDansPose(L, Position); })
		|| !HotPointLieuxGeometrie::EstDedans(GetWorld(), Position);
}

bool UHotPointArmeSortie::Filmer(APawn* Voleur)
{
	bool bFilme = false;
	UHotPointPiste* Piste = UHotPointPiste::Get(this);
	const HotPointPisteDonnees::FSource* Source = HotPointPisteDonnees::Source(TEXT("CAMERA_LIEU"));
	const double T = GetWorld()->GetTimeSeconds();
	for (TActorIterator<AHotPointCameraVille> It(GetWorld()); It; ++It)
	{
		if (!It->Filme(Voleur->GetActorLocation() + FVector(0.f, 0.f, 40.f), Voleur)) { continue; }
		bFilme = true;
		double& Le = Filmes.FindOrAdd({ TWeakObjectPtr<AActor>(*It), TWeakObjectPtr<APawn>(Voleur) }, -1e9);
		if (!Piste || !Source || T - Le < Source->RepetitionS) { continue; }
		Le = T;
		FHotPointSignalement S;
		S.Source = TEXT("CAMERA_LIEU");
		S.Suspect = Voleur->GetPlayerState();
		S.Position = Voleur->GetActorLocation();
		S.Description = TEXT("arme visible");
		S.Emetteur = *It;
		HotPointLieuxGeometrie::FHotPointLieuPose Lieu;
		if (HotPointLieuxGeometrie::LieuA(GetWorld(), It->GetActorLocation(), Lieu)) { S.Lieu = Lieu.Nom; }
		Piste->ServeurSignaler(S);
	}
	return bFilme;
}

void UHotPointArmeSortie::ServeurRendreRecherche(APawn* Voleur)
{
	UHotPointEvenements* Canal = UHotPointEvenements::Get(this);
	const AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(Voleur);
	if (!Canal || !E || E->EstRecherche() || !GetWorld() || GetWorld()->GetNetMode() == NM_Client) { return; }
	Canal->DiffuserObjetIllegalSorti(Voleur, HotPointActeur::Arme(Voleur));
	FHotPointCrime Crime;
	Crime.Type = EHotPointTypeCrime::ObjetIllegalSorti; // UHotPointCrimes le rend recherché ; aucun acte : ni chaleur, ni signalement
	Crime.Auteur = Voleur;
	Crime.Lieu = Voleur->GetActorLocation();
	Canal->DiffuserCrime(Crime);
}

void UHotPointArmeSortie::SurObjet(AActor* Joueur, FName Objet)
{
	const AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(Joueur);
	APlayerState* PS = const_cast<AHotPointEtatJoueur*>(E);
	if (!PS) { return; }
	Suivis.RemoveAll([PS](const FSuivi& S) { return S.Joueur == PS; });
	const APawn* P = E->GetPawn();
	// l'évènement précède le crime : à cet instant son statut est encore l'ancien. Un sac ou un gilet qui se voit ne s'oublie pas en rangeant l'arme
	if (P && Objet == HotPointActeur::Arme(P) && HotPointActeur::ArmeAFeu(P) && !E->EstRecherche() && E->GetChaleur() <= 0.f)
	{
		Suivis.Add({ PS });
		if (UHotPointProcedure* Ecran = UHotPointProcedure::De(E->GetPawn())) { Ecran->ServeurDire(TEXT("RECHERCHÉ : TON ARME SE VOIT"), 4.f); }
	}
}

void UHotPointArmeSortie::Oublier(double T)
{
	UHotPointEvenements* Canal = UHotPointEvenements::Get(this);
	const UHotPointPiste* Piste = UHotPointPiste::Get(this);
	for (int32 I = Suivis.Num() - 1; I >= 0; --I)
	{
		FSuivi& S = Suivis[I];
		AHotPointEtatJoueur* E = Cast<AHotPointEtatJoueur>(S.Joueur.Get());
		// un vrai délit a suivi : la chaleur décide seule, comme toujours
		if (!E || !E->EstRecherche() || E->GetChaleur() > 0.f) { Suivis.RemoveAt(I); continue; }
		APawn* P = E->GetPawn();
		if (!P) { continue; }
		bool bVu = E->GetReperage() > 0.f; // l'œil d'un policier IA
		for (const APlayerState* Autre : GetWorld()->GetGameState()->PlayerArray)
		{
			const AHotPointEtatJoueur* A = Cast<AHotPointEtatJoueur>(Autre);
			bVu |= A && A->GetEquipe() == EHotPointEquipe::Police && Piste && Piste->PolicierReconnait(A->GetPawn(), P);
		}
		if (bVu || HotPointActeur::ArmeAFeu(P) || HotPointActeur::Neutralise(P)) { S.RangeeDepuis = -1.0; continue; }
		if (S.RangeeDepuis < 0.0) { S.RangeeDepuis = T; }
		if (T - S.RangeeDepuis < HotPointPisteDonnees::Reglage(TEXT("arme_oubli_s"), 30.f)) { continue; }
		Suivis.RemoveAt(I);
		E->ServeurDefinirRecherche(false);
		if (Canal) { Canal->DiffuserStatutRechercheChange(P, false); }
	}
}
