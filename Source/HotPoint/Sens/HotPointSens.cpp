#include "Sens/HotPointSens.h"
#include "Competences/HotPointCompetences.h"
#include "Carriere/HotPointCarriere.h"

#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointEvenements.h"
#include "Crime/HotPointTraces.h"
#include "Data/HotPointTablesJeu.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HotPoint.h"
#include "Piste/HotPointPiste.h"
#include "Player/HotPointActeur.h"
#include "Player/HotPointJoueurPack.h"
#include "Player/HotPointTouches.h"
#include "Sac/HotPointSac.h"
#include "UI/HotPointMenusPack.h"
#include "UI/HotPointTextes.h"
#include "Police/HotPointPolice.h"
#include "Police/HotPointPolicierIA.h"
#include "Salon/HotPointSalon.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Weapons/HotPointMods.h"

namespace HotPointSens
{
	const TArray<FSon>& Sons()
	{
		static TArray<FSon> Liste;
		if (Liste.IsEmpty())
		{
			TArray<TMap<FString, FString>> Lignes;
			HotPointUI::LireCsv(TEXT("Data/SonsIndices.csv"), Lignes);
			for (const TMap<FString, FString>& L : Lignes)
			{
				FSon& S = Liste.AddDefaulted_GetRef();
				S.Nom = FName(*HotPointUI::Chaine(L, TEXT("Name")));
				S.PorteeCm = HotPointUI::Nombre(L, TEXT("portee_m")) * 100.f;
				S.RepetitionS = HotPointUI::Nombre(L, TEXT("repetition_s"));
				const FString Sig = HotPointUI::Chaine(L, TEXT("signalement"));
				S.Signalement = Sig.IsEmpty() ? NAME_None : FName(*Sig);
				S.Affiche = HotPointUI::Chaine(L, TEXT("nom"));
				S.bIA = HotPointUI::Nombre(L, TEXT("ia")) > 0.f;
			}
		}
		return Liste;
	}

	const FSon* Son(FName Nom) { return Sons().FindByPredicate([Nom](const FSon& S) { return S.Nom == Nom; }); }

	float Reglage(const TCHAR* Nom, float ParDefaut)
	{
		static TMap<FName, float> Valeurs;
		if (Valeurs.IsEmpty())
		{
			TArray<TMap<FString, FString>> Lignes;
			HotPointUI::LireCsv(TEXT("Data/Sens.csv"), Lignes);
			for (const TMap<FString, FString>& L : Lignes) { Valeurs.Add(FName(*HotPointUI::Chaine(L, TEXT("Name"))), HotPointUI::Nombre(L, TEXT("valeur"))); }
		}
		const float* V = Valeurs.Find(FName(Nom));
		return V ? *V : ParDefaut;
	}

	bool Entend(const FSon& S, float DistanceCm, bool bEcoute)
	{
		return DistanceCm <= S.PorteeCm * (bEcoute ? Reglage(TEXT("ecoute_portee_x"), 1.5f) : 1.f);
	}

	bool EntendIA(const FSon& S, float DistanceCm, bool bNovice)
	{
		return S.bIA && DistanceCm <= S.PorteeCm * (bNovice ? Reglage(TEXT("ia_novice_ecoute_x"), 0.7f) : 1.f);
	}

	float CapAnnonce(float CapDeg, FRandomStream& Hasard)
	{
		const float Max = Reglage(TEXT("erreur_direction_deg"), 20.f) - 2.5f; // l'arrondi à 5° prend le reste
		return FRotator::NormalizeAxis(FMath::GridSnap(CapDeg + Hasard.FRandRange(-Max, Max), 5.f));
	}
}

// ---- Le joueur ----

UHotPointSens::UHotPointSens()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UHotPointSens::ServeurEntendre(FName Son, float CapDeg) { ClientEntendre(Son, static_cast<int16>(FMath::RoundToInt(CapDeg))); }

void UHotPointSens::ClientEntendre_Implementation(FName Son, int16 CapDeg)
{
	if (!GetWorld()) { return; }
	// le même son répété remplace sa flèche : quatre flèches au plus
	Entendus.RemoveAll([Son](const FHotPointSonEntendu& E) { return E.Son == Son; });
	if (Entendus.Num() >= 4) { Entendus.RemoveAt(0); }
	Entendus.Add({ Son, static_cast<float>(CapDeg), GetWorld()->GetTimeSeconds() });
}

void UHotPointSens::DemanderEcoute(bool bTenir) { ServeurEcoute(bTenir); }
void UHotPointSens::DemanderObserver(APawn* Cible) { ServeurObserver(Cible); }

void UHotPointSens::ServeurEcoute_Implementation(bool bTenir)
{
	bEcoute = bTenir && !HotPointActeur::Neutralise(Pion()) && !HotPointActeur::EnVoiture(Pion());
}

void UHotPointSens::ServeurObserver_Implementation(APawn* Cible)
{
	Observe = PeutObserver(Cible) ? Cible : nullptr;
	UE_LOG(LogHotPoint, Verbose, TEXT("Sens : %s observe %s à %.0f cm : %s"), *GetNameSafe(GetOwner()), *GetNameSafe(Cible), Cible ? FVector::Dist(Pion()->GetActorLocation(), Cible->GetActorLocation()) : -1.f, Observe.IsValid() ? TEXT("oui") : TEXT("non"));
	ObserveDepuis = GetWorld()->GetTimeSeconds();
}

bool UHotPointSens::PeutObserver(const APawn* Cible) const
{
	const APawn* P = Pion();
	const AHotPointEtatJoueur* Moi = AHotPointEtatJoueur::De(P);
	const AHotPointEtatJoueur* Lui = AHotPointEtatJoueur::De(Cible);
	if (!P || !Cible || !Moi || !Lui || Moi->GetEquipe() != EHotPointEquipe::Police || Lui->GetEquipe() != EHotPointEquipe::Bandit
		|| HotPointActeur::Neutralise(P) || FVector::Dist(P->GetActorLocation(), Cible->GetActorLocation()) > 100.f * HotPointSens::Reglage(TEXT("observer_portee_m"), 60.f)) { return false; }
	// T36 : observer s'apprend au grade de Brigadier (Data/Grades.csv)
	if (const UHotPointCarriere* C = UHotPointCarriere::De(P->GetPlayerState()); C && !C->GradeOuvre(TEXT("OBSERVER"))) { return false; }
	FCollisionQueryParams Q(SCENE_QUERY_STAT(Observer), false, P);
	TArray<AActor*> Portes;
	P->GetAttachedActors(Portes, true, true);
	Q.AddIgnoredActors(Portes);
	Cible->GetAttachedActors(Portes, true, true);
	Q.AddIgnoredActors(Portes);
	Q.AddIgnoredActor(Cible);
	if (const AActor* V = UHotPointPackJoueur::VoitureDe(Cible)) { Q.AddIgnoredActor(V); }
	if (const AActor* V = UHotPointPackJoueur::VoitureDe(P)) { Q.AddIgnoredActor(V); }
	FHitResult H;
	if (!GetWorld()->LineTraceSingleByChannel(H, P->GetPawnViewLocation(), Cible->GetPawnViewLocation(), ECC_Visibility, Q)) { return true; }
	UE_LOG(LogHotPoint, Verbose, TEXT("Sens : observation cachée par %s (%s) à %.0f cm"), *GetNameSafe(H.GetActor()), *GetNameSafe(H.GetComponent()), H.Distance);
	return false;
}

APawn* UHotPointSens::Regarde() const
{
	const APawn* P = Pion();
	const FVector Oeil = P->GetPawnViewLocation();
	const FVector Regard = P->GetViewRotation().Vector();
	APawn* Mieux = nullptr;
	double MieuxCos = FMath::Cos(FMath::DegreesToRadians(6.0));
	const AGameStateBase* G = GetWorld()->GetGameState();
	for (const APlayerState* J : G ? G->PlayerArray : TArray<TObjectPtr<APlayerState>>())
	{
		APawn* Lui = J ? J->GetPawn() : nullptr;
		const double Cos = Lui && Lui != P ? FVector::DotProduct((Lui->GetActorLocation() - Oeil).GetSafeNormal(), Regard) : -1.0;
		if (Cos > MieuxCos && PeutObserver(Lui)) { Mieux = Lui; MieuxCos = Cos; }
	}
	return Mieux;
}

void UHotPointSens::ClientConstat_Implementation(bool bArme, bool bSac, bool bEnVoiture)
{
	TexteConstat = FString::Printf(TEXT("CONSTAT : %s · %s%s"), bArme ? TEXT("arme en main") : TEXT("mains vides"), bSac ? TEXT("porte du butin") : TEXT("aucun butin visible"), bEnVoiture ? TEXT(" · en voiture") : TEXT(""));
	ConstatJusqua = GetWorld()->GetTimeSeconds() + 5.0;
}

void UHotPointSens::SentirPolicier(APawn* P, double T)
{
	if (T < SentirA) { return; }
	SentirA = T + HotPointCompetences::Reglage(TEXT("sixieme_sens_s"), 5.f);
	const float PorteeCm = 100.f * HotPointCompetences::Bonus(P, TEXT("SIXIEME_SENS"));
	if (PorteeCm <= 0.f || HotPointActeur::Neutralise(P)) { return; }
	// le plus proche qu'il ne voit pas : une direction fausse de 20° au plus, comme un bruit ; jamais une position ni une distance
	const FVector Oeil = P->GetPawnViewLocation();
	const APawn* Mieux = nullptr;
	double MieuxD = FMath::Square(static_cast<double>(PorteeCm));
	const auto Juger = [&](const APawn* Lui)
	{
		if (!Lui || HotPointActeur::Neutralise(Lui)) { return; }
		const double D = FVector::DistSquared(Lui->GetActorLocation(), P->GetActorLocation());
		if (D >= MieuxD) { return; }
		FHitResult H;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(HotPointSixiemeSens), false, P);
		Q.AddIgnoredActor(Lui);
		if (!GetWorld()->LineTraceSingleByChannel(H, Oeil, Lui->GetPawnViewLocation(), ECC_Visibility, Q)) { return; }
		Mieux = Lui;
		MieuxD = D;
	};
	const AGameStateBase* G = GetWorld()->GetGameState();
	for (const APlayerState* J : G ? G->PlayerArray : TArray<TObjectPtr<APlayerState>>())
	{
		const AHotPointEtatJoueur* E = Cast<AHotPointEtatJoueur>(J);
		if (E && E->GetEquipe() == EHotPointEquipe::Police) { Juger(E->GetPawn()); }
	}
	if (const UHotPointPolice* Police = UHotPointPolice::Get(this))
	{
		for (const AHotPointPolicierIA* Agent : Police->GetPoliciers()) { Juger(Agent ? Agent->GetPawn() : nullptr); }
	}
	if (!Mieux) { return; }
	FRandomStream Hasard(static_cast<int32>(GFrameCounter));
	ServeurEntendre(TEXT("SIXIEME_SENS"), HotPointSens::CapAnnonce((Mieux->GetActorLocation() - P->GetActorLocation()).Rotation().Yaw, Hasard));
}

void UHotPointSens::TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Fonction)
{
	Super::TickComponent(Delta, Type, Fonction);
	APawn* P = Pion();
	if (!P) { return; }
	const double T = GetWorld()->GetTimeSeconds();
	const float DureeObserver = FMath::Max(0.3f, HotPointSens::Reglage(TEXT("observer_s"), 1.5f) - HotPointCompetences::Bonus(P, TEXT("OBSERVER")));
	if (P->HasAuthority())
	{
		SentirPolicier(P, T);
		// l'écoute se rompt : courir, tomber, monter en voiture
		if (bEcoute && (P->GetVelocity().Size2D() > HotPointSens::Reglage(TEXT("ecoute_vitesse_max_cm_s"), 250.f) || HotPointActeur::Neutralise(P) || HotPointActeur::EnVoiture(P))) { bEcoute = false; }
		if (Observe.IsValid())
		{
			if (!PeutObserver(Observe.Get())) { Observe.Reset(); }
			else if (T - ObserveDepuis >= DureeObserver)
			{
				APawn* Lui = Observe.Get();
				Observe.Reset();
				FHotPointConstat C;
				C.Policier = P->GetPlayerState();
				C.Suspect = Lui->GetPlayerState();
				C.bArme = !HotPointActeur::Arme(Lui).IsNone();
				const UHotPointSac* Sac = UHotPointSac::De(Lui);
				C.bSac = Sac && Sac->GetArgent() + Sac->GetValeurButin() > 0;
				C.bEnVoiture = HotPointActeur::EnVoiture(Lui);
				ClientConstat(C.bArme, C.bSac, C.bEnVoiture);
				if (UHotPointOuie* O = UHotPointOuie::Get(this)) { O->OnConstat.Broadcast(C); }
			}
		}
	}

	const APlayerController* PC = Cast<APlayerController>(P->GetController());
	if (!PC || !PC->IsLocalController()) { return; }
	const double Duree = HotPointSens::Reglage(TEXT("fleche_s"), 10.f) + HotPointCompetences::Bonus(P, TEXT("MEMOIRE"));
	Entendus.RemoveAll([=](const FHotPointSonEntendu& E) { return T - E.A > Duree; });
	const bool bLibre = !UHotPointMenusPack::EstOuvert(GetWorld());
	const bool bE = bLibre && PC->IsInputKeyDown(HotPointTouches::Touche(TEXT("Ecouter")))
		&& !PC->IsInputKeyDown(HotPointTouches::Touche(TEXT("Courir"))) && !PC->IsInputKeyDown(HotPointTouches::Touche(TEXT("Tirer")));
	if (bE != bToucheEcoute) { bToucheEcoute = bE; DemanderEcoute(bE); }
	const bool bO = bLibre && PC->IsInputKeyDown(HotPointTouches::Touche(TEXT("Observer")));
	APawn* Lui = bO && !bConstatFait ? Regarde() : nullptr;
	if (!bO) { bConstatFait = false; }
	if (Lui != ObserveIci.Get())
	{
		ObserveIci = Lui;
		ObserveIciDepuis = T;
		DemanderObserver(Lui);
	}
	Invite.Reset();
	InviteAvancee = -1.f;
	if (Lui)
	{
		InviteAvancee = FMath::Clamp(static_cast<float>(T - ObserveIciDepuis) / DureeObserver, 0.f, 1.f);
		Invite = TEXT("Observation…");
		// laisser le temps de la réponse au serveur avant de le relâcher
		if (T - ObserveIciDepuis > DureeObserver + 0.5) { bConstatFait = true; }
	}
	else if (T < ConstatJusqua) { Invite = TexteConstat; }
	else if (bO)
	{
		// la touche tenue sans le grade : dire pourquoi il ne se passe rien
		const AHotPointEtatJoueur* Moi = AHotPointEtatJoueur::De(P);
		const UHotPointCarriere* C = UHotPointCarriere::De(P->GetPlayerState());
		FString Raison;
		if (Moi && Moi->GetEquipe() == EHotPointEquipe::Police && C && !C->GradeOuvre(TEXT("OBSERVER"), &Raison)) { Invite = TEXT("Observer : ") + Raison; }
	}
	else if (bToucheEcoute) { Invite = TEXT("Écoute attentive"); }
}

// ---- Les bruits ----

UHotPointOuie* UHotPointOuie::Get(const UObject* Contexte)
{
	const UWorld* W = Contexte ? Contexte->GetWorld() : nullptr;
	return W ? W->GetSubsystem<UHotPointOuie>() : nullptr;
}

void UHotPointOuie::OnWorldBeginPlay(UWorld& Monde)
{
	Super::OnWorldBeginPlay(Monde);
	Hasard.GenerateNewSeed();
	if (Monde.GetNetMode() == NM_Client) { return; }
	if (UHotPointEvenements* E = Monde.GetSubsystem<UHotPointEvenements>())
	{
		HCrime = E->OnCrime.AddUObject(this, &UHotPointOuie::SurCrime);
		HArrestation = E->OnArrestation.AddUObject(this, &UHotPointOuie::SurArrestation);
	}
}

void UHotPointOuie::Deinitialize()
{
	if (UHotPointEvenements* E = GetWorld() ? GetWorld()->GetSubsystem<UHotPointEvenements>() : nullptr)
	{
		E->OnCrime.Remove(HCrime);
		E->OnArrestation.Remove(HArrestation);
	}
	Super::Deinitialize();
}

int32 UHotPointOuie::ServeurBruit(FName Nom, const FVector& Lieu, AActor* Auteur, float PorteeCm)
{
	UWorld* W = GetWorld();
	const HotPointSens::FSon* S = HotPointSens::Son(Nom);
	if (!W || W->GetNetMode() == NM_Client || !S) { return 0; }
	const double T = W->GetTimeSeconds();
	double& Dernier = Derniers.FindOrAdd({ Auteur, Nom }, -1000.0);
	if (T - Dernier < S->RepetitionS) { return 0; }
	Dernier = T;
	HotPointSens::FSon Regle = *S;
	if (PorteeCm > 0.f) { Regle.PorteeCm = PorteeCm; }
	S = &Regle;
	int32 N = 0;
	bool bPolicier = false;
	for (FConstPlayerControllerIterator It = W->GetPlayerControllerIterator(); It; ++It)
	{
		APawn* P = It->Get() ? It->Get()->GetPawn() : nullptr;
		UHotPointSens* Sens = UHotPointSens::De(P);
		if (!Sens || P == Auteur) { continue; }
		const FVector Vers = Lieu - P->GetActorLocation();
		if (!HotPointSens::Entend(*S, Vers.Size() / HotPointCompetences::Augmenter(P, TEXT("ECOUTE"), 1.f), Sens->EcouteAttentive())) { continue; }
		Sens->ServeurEntendre(Nom, HotPointSens::CapAnnonce(Vers.Rotation().Yaw, Hasard));
		const AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(P);
		bPolicier |= E && E->GetEquipe() == EHotPointEquipe::Police;
		++N;
	}
	bPolicier |= AlerterIA(*S, Lieu, Auteur);
	// un bruit nouveau devient un signalement seulement si un policier l'a entendu
	const APawn* PA = Cast<APawn>(Auteur);
	UHotPointPiste* Piste = UHotPointPiste::Get(W);
	if (bPolicier && PA && PA->GetPlayerState() && Piste && !S->Signalement.IsNone())
	{
		FHotPointSignalement X;
		X.Source = S->Signalement;
		X.Suspect = PA->GetPlayerState();
		X.Position = Lieu;
		X.bEnVoiture = HotPointActeur::EnVoiture(PA);
		X.Emetteur = Auteur;
		Piste->ServeurSignaler(X);
	}
	return N;
}

bool UHotPointOuie::AlerterIA(const HotPointSens::FSon& S, const FVector& Lieu, AActor* Auteur)
{
	UHotPointPolice* Police = UHotPointPolice::Get(this);
	const AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(Auteur);
	if (!S.bIA || !Police || !E || E->GetEquipe() == EHotPointEquipe::Police) { return false; }
	const UHotPointSalon* Salon = UHotPointSalon::De(Auteur);
	const bool bNovice = Salon && Salon->GetNiveau(false) <= HotPointSens::Reglage(TEXT("ia_novice_niveau_max"), 4.f);
	TArray<TPair<double, AHotPointPolicierIA*>> Ceux;
	for (AHotPointPolicierIA* Agent : Police->GetPoliciers())
	{
		const APawn* P = Agent->GetPawn();
		if (!P || HotPointActeur::Neutralise(P)) { continue; }
		const double D = FVector::Dist(P->GetActorLocation(), Lieu);
		if (HotPointSens::EntendIA(S, D, bNovice)) { Ceux.Emplace(D, Agent); }
	}
	Ceux.Sort([](const TPair<double, AHotPointPolicierIA*>& A, const TPair<double, AHotPointPolicierIA*>& B) { return A.Key < B.Key; });
	int32 Places = FMath::RoundToInt(HotPointSens::Reglage(TEXT("ia_ecoute_nb"), 2.f));
	for (const TPair<double, AHotPointPolicierIA*>& C : Ceux)
	{
		if (Places <= 0) { break; }
		// comme un joueur : la distance se devine, la direction est fausse de 20° au plus, jamais la position
		const FVector Moi = C.Value->GetPawn()->GetActorLocation();
		const FVector Vers = Lieu - Moi;
		const FVector Cru = Moi + FRotator(0.0, HotPointSens::CapAnnonce(Vers.Rotation().Yaw, Hasard), 0.0).Vector() * Vers.Size2D() + FVector(0.0, 0.0, Vers.Z);
		if (C.Value->AllerVoir(Cru, HotPointSens::Reglage(TEXT("ia_ecoute_duree_s"), 20.f))) { --Places; }
	}
	return Ceux.Num() > 0;
}

void UHotPointOuie::SurCrime(const FHotPointCrime& Crime)
{
	const FVector Ou = Crime.Lieu.IsNearlyZero() && Crime.Auteur ? Crime.Auteur->GetActorLocation() : Crime.Lieu;
	if (Crime.Type == EHotPointTypeCrime::Tir)
	{
		FHotPointLigneActeChaleur L;
		const FName Arme = HotPointActeur::Arme(Cast<APawn>(Crime.Auteur));
		FHotPointLigneArme A;
		// les balles qui suivent la première d'une rafale n'ont pas d'acte : rien à chercher dans la table
		const bool bRafale = !Crime.Acte.IsNone() && HotPointTablesJeu::TrouverActeChaleur(Crime.Acte, L) && L.signalement == TEXT("RAFALE");
		const bool bLourd = !Arme.IsNone() && HotPointTablesJeu::TrouverArme(Arme, A) && A.chargeur > 0 && A.chargeur <= 8 && A.cadence_par_s < 2.f;
		const FName NomSon(bRafale ? TEXT("RAFALE") : bLourd ? TEXT("TIR_LOURD") : TEXT("TIR_LEGER"));
		// T16 : un silencieux raccourcit la portée du coup de feu, un frein de bouche l'allonge
		const float Bruit = HotPointMods::DuPersonnage(Crime.Auteur, Arme).Bruit;
		const HotPointSens::FSon* Son = HotPointSens::Son(NomSon);
		ServeurBruit(NomSon, Ou, Crime.Auteur, Son && !FMath::IsNearlyEqual(Bruit, 1.f) ? FMath::Max(100.f, Son->PorteeCm * Bruit) : 0.f);
	}
	else if (Crime.Acte == TEXT("VITRE_BRISEE")) { ServeurBruit(TEXT("VITRE"), Ou, Crime.Auteur); }
	else if (Crime.Type == EHotPointTypeCrime::Alarme)
	{
		ServeurBruit(TEXT("ALARME"), Ou, Crime.Auteur);
		if (Crime.Acte == TEXT("CAMBRIOLAGE") && !Crime.bSurSerrure) { ServeurBruit(TEXT("PORTE_FORCEE"), Ou, Crime.Auteur); }
	}
}

void UHotPointOuie::SurArrestation(AActor* Policier, AActor* Bandit)
{
	if (Bandit) { ServeurBruit(TEXT("ARRESTATION"), Bandit->GetActorLocation(), Policier); }
}

void UHotPointOuie::SurChoc(AHotPointVoiture* Voiture, AActor* Autre, float VitesseKmh, FVector Point, FVector Normale)
{
	if (VitesseKmh < HotPointSens::Reglage(TEXT("choc_min_kmh"), 25.f)) { return; }
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APawn* P = It->Get() ? It->Get()->GetPawn() : nullptr;
		if (P && UHotPointPackJoueur::VoitureDe(P) == Voiture) { ServeurBruit(TEXT("COLLISION"), Point, P); return; }
	}
}

void UHotPointOuie::Tick(float Delta)
{
	Super::Tick(Delta);
	UWorld* W = GetWorld();
	Attente -= Delta;
	if (!W || W->GetNetMode() == NM_Client || Attente > 0.f) { return; }
	Attente = 0.25f;
	for (FConstPlayerControllerIterator It = W->GetPlayerControllerIterator(); It; ++It)
	{
		APawn* P = It->Get() ? It->Get()->GetPawn() : nullptr;
		if (!P) { continue; }
		if (AHotPointVoiture* V = Cast<AHotPointVoiture>(UHotPointPackJoueur::VoitureDe(P)))
		{
			bool bDeja = false;
			Suivies.Add(V, &bDeja);
			if (!bDeja) { V->OnChoc.AddUObject(this, &UHotPointOuie::SurChoc); }
			if (FMath::Abs(V->GetGlisseDeg()) >= HotPointSens::Reglage(TEXT("derapage_min_deg"), 20.f) && V->GetVitesseKmh() >= HotPointSens::Reglage(TEXT("derapage_min_kmh"), 45.f))
			{
				ServeurBruit(TEXT("DERAPAGE"), V->GetActorLocation(), P);
				if (UHotPointTraces* Traces = UHotPointTraces::Get(W)) { Traces->ServeurPoser(TEXT("PNEUS"), P, V->GetActorLocation()); } // T29
			}
		}
		else if (P->GetVelocity().Size2D() >= HotPointSens::Reglage(TEXT("pas_vitesse_min_cm_s"), 420.f)) { ServeurBruit(TEXT("PAS"), P->GetActorLocation(), P); }
	}
}

#if !UE_BUILD_SHIPPING
/** Essais : HotPoint.Sens.Bruit <son> <degrés à droite du regard> : un bruit à 30 m du premier joueur (serveur) */
static FAutoConsoleCommandWithWorldAndArgs GHotPointSensBruit(TEXT("HotPoint.Sens.Bruit"), TEXT("<son> <angle> : un bruit a 30 m du premier joueur"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
	{
		const APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
		UHotPointOuie* O = UHotPointOuie::Get(W);
		if (!PC || !PC->GetPawn() || !O || A.Num() < 2) { return; }
		const FRotator R(0.f, PC->GetPawn()->GetViewRotation().Yaw + FCString::Atof(*A[1]), 0.f);
		O->ServeurBruit(FName(*A[0]), PC->GetPawn()->GetActorLocation() + R.Vector() * 3000.f, nullptr);
	}));
#endif
