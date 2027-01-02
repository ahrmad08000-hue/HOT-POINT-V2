#include "Piste/HotPointDossiers.h"

#include "Core/HotPointEtatJoueur.h"
#include "Crime/HotPointIndices.h"
#include "Crime/HotPointIndicesCarnet.h"
#include "Crime/HotPointTraces.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HotPoint.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointViesPartie.h"
#include "Piste/HotPointPiste.h"
#include "Piste/HotPointPisteDonnees.h"
#include "Sens/HotPointSens.h"
#include "UI/HotPointTextes.h"

namespace
{
	/** Ce qu'un signalement dit de sa façon de faire (Data/Dossiers.csv) ; vide : rien */
	FString MethodeDe(FName Source)
	{
		static TMap<FName, FString> T;
		if (T.IsEmpty())
		{
			TArray<TMap<FString, FString>> Lignes;
			HotPointUI::LireCsv(TEXT("Data/Dossiers.csv"), Lignes);
			for (const TMap<FString, FString>& L : Lignes) { T.Add(FName(*HotPointUI::Chaine(L, TEXT("Name"))), HotPointUI::Chaine(L, TEXT("methode"))); }
		}
		return T.FindRef(Source);
	}
}

#if !UE_BUILD_SHIPPING
static bool GDossiersEssai = false;
/** Essais : le premier joueur devient policier et lit deux dossiers inventés */
static FAutoConsoleCommandWithWorld GDossierEssai(TEXT("HotPoint.Dossier.Essai"), TEXT("le joueur devient policier et lit deux dossiers d'essai"),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* W)
	{
		const APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
		AHotPointEtatJoueur* E = PC ? PC->GetPlayerState<AHotPointEtatJoueur>() : nullptr;
		if (!E || W->GetNetMode() == NM_Client) { return; }
		E->ServeurDefinirEquipe(EHotPointEquipe::Police);
		GDossiersEssai = true;
	}));
#endif

UHotPointDossiers* UHotPointDossiers::Get(const UObject* Contexte)
{
	const UWorld* W = Contexte ? Contexte->GetWorld() : nullptr;
	return W ? W->GetSubsystem<UHotPointDossiers>() : nullptr;
}

void UHotPointDossiers::OnWorldBeginPlay(UWorld& Monde)
{
	Super::OnWorldBeginPlay(Monde);
	if (Monde.GetNetMode() == NM_Client) { return; }
	if (UHotPointOuie* O = Monde.GetSubsystem<UHotPointOuie>()) { O->OnConstat.AddUObject(this, &UHotPointDossiers::SurConstat); }
	if (UHotPointIndices* I = Monde.GetSubsystem<UHotPointIndices>()) { I->OnRapportIndice.AddUObject(this, &UHotPointDossiers::SurRapport); }
	if (UHotPointPiste* P = Monde.GetSubsystem<UHotPointPiste>()) { P->OnSignalementTraite.AddUObject(this, &UHotPointDossiers::SurSignalement); }
	if (UHotPointViesPartie* V = Monde.GetSubsystem<UHotPointViesPartie>()) { V->OnViePerdue.AddUObject(this, &UHotPointDossiers::SurVie); }
}

void UHotPointDossiers::Deinitialize()
{
	if (UWorld* W = GetWorld())
	{
		if (UHotPointOuie* O = W->GetSubsystem<UHotPointOuie>()) { O->OnConstat.RemoveAll(this); }
		if (UHotPointIndices* I = W->GetSubsystem<UHotPointIndices>()) { I->OnRapportIndice.RemoveAll(this); }
		if (UHotPointPiste* P = W->GetSubsystem<UHotPointPiste>()) { P->OnSignalementTraite.RemoveAll(this); }
		if (UHotPointViesPartie* V = W->GetSubsystem<UHotPointViesPartie>()) { V->OnViePerdue.RemoveAll(this); }
	}
	Super::Deinitialize();
}

UHotPointDossiers::FFiche* UHotPointDossiers::Fiche(APlayerState* Suspect)
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	if (!Suspect || !P || GetWorld()->GetNetMode() == NM_Client || P->GetCamp(Suspect) != EHotPointEquipe::Bandit) { return nullptr; }
	if (const FFiche* F = Trouver(Suspect)) { return const_cast<FFiche*>(F); }
	FFiche& F = Fiches.AddDefaulted_GetRef();
	F.Suspect = Suspect;
	return &F;
}

void UHotPointDossiers::ServeurPreuve(APlayerState* Suspect, FName Cle, const FString& Texte, const FVector& Lieu)
{
	FFiche* F = Fiche(Suspect);
	if (!F) { return; }
	F->Preuves.Add(Cle, Texte);
	F->Lieu = Lieu;
	F->HeureS = UHotPointPartie::Get(this)->GetHeurePartieS();
	const bool bAssez = F->Preuves.Num() >= FMath::RoundToInt(HotPointPisteDonnees::Reglage(TEXT("identifie_preuves"), 2.f));
	if (!bAssez || F->bIdentifie) { return; }
	F->bIdentifie = true;
	const FString Nom = Suspect->GetPlayerName();
	UE_LOG(LogHotPoint, Display, TEXT("Dossier : %s identifié (%d preuves)"), *Nom, F->Preuves.Num());
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		const AHotPointEtatJoueur* E = PC ? PC->GetPlayerState<AHotPointEtatJoueur>() : nullptr;
		if (E == Suspect) { AHotPointIndicesCarnet::Ecrire(PC, TEXT("La police vous a identifié : elle vous reconnaît de plus loin"), Lieu); }
		else if (E && E->GetEquipe() == EHotPointEquipe::Police) { AHotPointIndicesCarnet::Ecrire(PC, Nom + TEXT(" est identifié"), Lieu); }
	}
}

void UHotPointDossiers::ServeurFermer(const APlayerState* Suspect)
{
	Fiches.RemoveAll([Suspect](const FFiche& F) { return F.Suspect.Get() == Suspect; });
}

void UHotPointDossiers::ServeurFicher(APlayerState* Suspect)
{
	FFiche* F = Fiche(Suspect);
	if (!F) { return; }
	F->bIdentifie = true;
	F->Preuves.Add(TEXT("PRISON"), TEXT("Sorti de cellule"));
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	F->HeureS = P ? P->GetHeurePartieS() : 0.f;
}

bool UHotPointDossiers::EstIdentifie(const APlayerState* Suspect) const { const FFiche* F = Trouver(Suspect); return F && F->bIdentifie; }
int32 UHotPointDossiers::NbPreuves(const APlayerState* Suspect) const { const FFiche* F = Trouver(Suspect); return F ? F->Preuves.Num() : 0; }

void UHotPointDossiers::SurConstat(const FHotPointConstat& C)
{
	APlayerState* S = C.Suspect.Get();
	const APawn* P = S ? S->GetPawn() : nullptr;
	if (!P) { return; }
	// revoir le même homme met le constat à jour, sans compter deux fois
	ServeurPreuve(S, TEXT("CONSTAT"), FString::Printf(TEXT("Vu : %s%s%s"), C.bArme ? TEXT("armé") : TEXT("sans arme"), C.bSac ? TEXT(", porte du butin") : TEXT(""), C.bEnVoiture ? TEXT(", en voiture") : TEXT("")), P->GetActorLocation());
}

void UHotPointDossiers::SurRapport(const FHotPointRapportIndice& R)
{
	// un rapport par tireur et par scène : chaque scène est une preuve de plus
	if (R.Genre == TEXT("ARRESTATION") || !R.EtatSuspect.IsValid()) { return; }
	const FName Cle(*FString::Printf(TEXT("%s_%d_%d"), *R.Genre.ToString(), FMath::RoundToInt32(R.Lieu.X / 1000.0), FMath::RoundToInt32(R.Lieu.Y / 1000.0)));
	ServeurPreuve(R.EtatSuspect.Get(), Cle, R.Genre == TEXT("DOUILLES") ? (R.Calibre.IsEmpty() ? FString(TEXT("Douilles relevées")) : TEXT("Douilles ") + R.Calibre)
		: R.Genre == TEXT("MORT") ? FString(TEXT("Un mort")) : R.Genre == TEXT("CHUTE") ? FString(TEXT("Une personne à terre"))
		: HotPointTraces::Genre(R.Genre) ? HotPointTraces::Genre(R.Genre)->Apprend : R.Genre.ToString(), R.Lieu);
}

void UHotPointDossiers::SurSignalement(const FHotPointSignalement& S, const FHotPointPointChaud& P)
{
	FFiche* F = Fiche(S.Suspect);
	if (!F) { return; }
	F->Lieu = P.Centre; // le centre du cercle de recherche, jamais la vraie position
	F->HeureS = P.SignaleA;
	if (!S.Description.IsEmpty()) { F->Vu = S.Description; }
	const FString M = MethodeDe(S.Source);
	if (!M.IsEmpty()) { F->Methodes.AddUnique(M); }
}

void UHotPointDossiers::SurVie(APlayerState* Joueur, EHotPointCauseVie Cause, int32 Restantes, const TArray<AActor*>& Auteurs) { ServeurFermer(Joueur); }

void UHotPointDossiers::Tick(float Delta)
{
	Super::Tick(Delta);
	Attente -= Delta;
	if (!GetWorld() || GetWorld()->GetNetMode() == NM_Client || Attente > 0.f) { return; }
	Attente = 1.f;
	Publier();
}

void UHotPointDossiers::Publier()
{
	Fiches.RemoveAll([](const FFiche& F) { return !F.Suspect.IsValid(); });
	TArray<FHotPointDossier> Liste;
	for (const FFiche& F : Fiches)
	{
		const AHotPointEtatJoueur* E = Cast<AHotPointEtatJoueur>(F.Suspect.Get());
		if (!E || !E->EstRecherche()) { continue; } // pas recherché : le dossier dort
		FHotPointDossier& D = Liste.AddDefaulted_GetRef();
		D.Nom = E->GetPlayerName();
		D.bIdentifie = F.bIdentifie;
		D.HeureS = F.HeureS;
		D.Lieu = F.Lieu;
		TArray<FString> Textes;
		F.Preuves.GenerateValueArray(Textes);
		D.Preuves = FString::Join(Textes, TEXT(" · "));
		D.Methode = FString::Join(F.Methodes, TEXT(", "));
		D.Vu = F.Vu;
	}
#if !UE_BUILD_SHIPPING
	if (GDossiersEssai)
	{
		FHotPointDossier D;
		D.Nom = TEXT("Volute");
		D.Preuves = TEXT("Vu : armé, porte du butin · Douilles 9 mm");
		D.Methode = TEXT("force les lieux, tire");
		D.Lieu = FVector(20000.0, 9000.0, 0.0);
		D.HeureS = 180.f;
		D.bIdentifie = true;
		Liste.Add(D);
		D.Nom = TEXT("Vrille");
		D.Preuves = TEXT("Vu : sans arme, en voiture");
		D.Methode = TEXT("vole des voitures");
		D.bIdentifie = false;
		Liste.Add(D);
	}
#endif
	Liste.Sort([](const FHotPointDossier& A, const FHotPointDossier& B) { return A.bIdentifie != B.bIdentifie ? A.bIdentifie : A.HeureS > B.HeureS; });
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		const AHotPointEtatJoueur* E = PC ? PC->GetPlayerState<AHotPointEtatJoueur>() : nullptr;
		if (E) { AHotPointIndicesCarnet::PublierDossiers(PC, E->GetEquipe() == EHotPointEquipe::Police ? Liste : TArray<FHotPointDossier>()); }
	}
}
