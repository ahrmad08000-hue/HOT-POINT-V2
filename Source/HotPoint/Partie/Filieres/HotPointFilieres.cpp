#include "Partie/Filieres/HotPointFilieres.h"
#include "Competences/HotPointCompetences.h"

#include "CollisionQueryParams.h"
#include "Core/HotPointEtatJoueur.h"
#include "Data/HotPointLignesJeu.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HotPoint.h"
#include "Partie/Filieres/HotPointSortieJoueur.h"
#include "Partie/HotPointDepartsExtraction.h"
#include "Partie/HotPointExtractionPartie.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointPartieEtat.h"
#include "Partie/HotPointViesPartie.h"
#include "Piste/HotPointPiste.h"
#include "Player/HotPointActeur.h"
#include "Player/HotPointJoueurPack.h"
#include "Player/HotPointSiege.h"
#include "Police/Voiture/HotPointPoliceVoitures.h"
#include "Prison/HotPointArrestation.h"
#include "Sac/HotPointSac.h"
#include "Sac/HotPointSacAuSol.h"
#include "Signature/HotPointSignature.h"
#include "UI/HotPointTextes.h"
#include "Vehicles/Poursuite/HotPointVolantRoute.h"
#include "Vehicles/Saisie/HotPointSaisie.h"
#include "Vehicles/Voiture/HotPointSonVoiture.h"
#include "Vehicles/Voiture/HotPointVoiture.h"

namespace HotPointFilieresForme
{
	/** Une rue de départ : un essai par image, jusqu'à ce nombre */
	constexpr int32 EssaisDepart = 45;
	/** Il est au rendez-vous à moins de [cm], sous [km/h] */
	constexpr double ArriveCm = 1800.0;
	constexpr float ArriveKmh = 6.f;
	/** Perdu en route après [s] ; il disparaît, même regardé, après [s] */
	constexpr double RouteMaxS = 200.0;
	constexpr double LoinMaxS = 90.0;
	/** La fuite est finie à moins de cela de son but [cm] */
	constexpr double FuiteFinieCm = 3000.0;
	/** Une allure moyenne en ville, en part de l'allure voulue (carrefours, virages) */
	constexpr float PartAllure = 0.62f;
	const FName Appel(TEXT("APPEL_PASSEUR"));

	TOptional<bool>& Force()
	{
		static TOptional<bool> Valeur;
		return Valeur;
	}

	APlayerController* Controleur(const APlayerState* J) { return J ? Cast<APlayerController>(J->GetOwner()) : nullptr; }

	/** Le personnage d'un voleur, à pied, au volant ou passager */
	APawn* Corps(const APlayerState* J)
	{
		const APlayerController* PC = Controleur(J);
		APawn* P = J ? J->GetPawn() : nullptr;
		if (PC) { P = PC->GetPawn(); }
		if (const AHotPointSiege* S = Cast<AHotPointSiege>(P)) { return S->GetCorps(); }
		if (const AHotPointVoiture* V = Cast<AHotPointVoiture>(P)) { return HotPointActeur::Conducteur(V); }
		return P;
	}
}

// ============================================================================================================ les règles pures

float HotPointFilieres::Reglage(const TCHAR* Nom, float ParDefaut) { return HotPointPartieDonnees::ReglageExtraction(Nom, ParDefaut); }

int32 HotPointFilieres::CommissionPour(const AActor* Voleur, float HeureS)
{
	return FMath::Max(0, CommissionPct(HeureS) - FMath::RoundToInt(HotPointCompetences::Bonus(Voleur, TEXT("COMMISSION"))));
}

int32 HotPointFilieres::CommissionPct(float HeureS)
{
	if (HeureS < Reglage(TEXT("commission_borne_1_s"), 900.f)) { return FMath::RoundToInt(Reglage(TEXT("commission_1_pct"), 20.f)); }
	if (HeureS < Reglage(TEXT("commission_borne_2_s"), 1200.f)) { return FMath::RoundToInt(Reglage(TEXT("commission_2_pct"), 10.f)); }
	return FMath::RoundToInt(Reglage(TEXT("commission_3_pct"), 0.f));
}

float HotPointFilieres::ProchaineNavette(int32 Quai, float HeureS)
{
	const float Premiere = Reglage(TEXT("navette_premiere_s"), 240.f) + Quai * Reglage(TEXT("navette_decalage_s"), 180.f);
	const float Periode = FMath::Max(60.f, Reglage(TEXT("navette_periode_s"), 540.f));
	const float N = FMath::Max(0.f, FMath::CeilToFloat((HeureS - Premiere) / Periode - 0.0001f));
	const float Heure = Premiere + N * Periode;
	return Heure + Reglage(TEXT("navette_arret_s"), 30.f) <= Reglage(TEXT("fermeture_s"), 3540.f) ? Heure : -1.f;
}

TArray<HotPointFilieres::FLieu> HotPointFilieres::LireLieux(const TCHAR* Fichier)
{
	TArray<FLieu> Lieux;
	TArray<TMap<FString, FString>> Lignes;
	HotPointUI::LireCsv(FString(TEXT("Data/Partie/")) + Fichier, Lignes);
	for (const TMap<FString, FString>& L : Lignes)
	{
		Lieux.Add({ FName(*HotPointUI::Chaine(L, TEXT("Name"))), FVector(HotPointUI::Nombre(L, TEXT("x_m")), HotPointUI::Nombre(L, TEXT("y_m")), HotPointUI::Nombre(L, TEXT("z_m"))) * 100.0 });
	}
	return Lieux;
}

int32 HotPointFilieres::ChoisirLieu(const TArray<FLieu>& Lieux, const FVector& Ici, const TArray<FVector>& Forces, const TSet<int32>& Interdits, double LoinCm, double MaxCm)
{
	int32 Choix = INDEX_NONE, Proche = INDEX_NONE;
	double DChoix = TNumericLimits<double>::Max(), DProche = TNumericLimits<double>::Max();
	for (int32 I = 0; I < Lieux.Num(); ++I)
	{
		if (Interdits.Contains(I)) { continue; }
		const FVector& L = Lieux[I].Lieu;
		const double D = FVector::Dist2D(Ici, L);
		if (D < DProche) { DProche = D; Proche = I; }
		if (D <= MaxCm && D < DChoix && !Forces.ContainsByPredicate([&L, LoinCm](const FVector& F) { return FVector::Dist2D(F, L) <= LoinCm; }))
		{
			DChoix = D;
			Choix = I;
		}
	}
	return Choix != INDEX_NONE ? Choix : Proche;
}

// ============================================================================================================ le service

UHotPointFilieres* UHotPointFilieres::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointFilieres>() : nullptr;
}

void UHotPointFilieres::ForcerActives(TOptional<bool> Valeur) { HotPointFilieresForme::Force() = Valeur; }

bool UHotPointFilieres::EstActif()
{
	const TOptional<bool>& Force = HotPointFilieresForme::Force();
	return Force.IsSet() ? Force.GetValue()
		: HotPointPartieDonnees::ReglageExtractionTexte(TEXT("facon")).TrimStartAndEnd().Equals(TEXT("FILIERES"), ESearchCase::IgnoreCase);
}

bool UHotPointFilieres::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld() && HotPointPartieDonnees::ReglesActives();
}

void UHotPointFilieres::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Hasard.GenerateNewSeed();
	Aires = HotPointFilieres::LireLieux(TEXT("AiresRDV.csv"));
	Fuites = HotPointFilieres::LireLieux(TEXT("SortiesVille.csv"));
	if (UHotPointPartie* P = Collection.InitializeDependency<UHotPointPartie>())
	{
		HMoment = P->OnMoment.AddUObject(this, &UHotPointFilieres::SurMoment);
		HDepart = P->OnJoueurParti.AddUObject(this, &UHotPointFilieres::SurDepart);
	}
	if (UHotPointExtractionPartie* X = Collection.InitializeDependency<UHotPointExtractionPartie>())
	{
		// la commission du réseau, prise sur les dollars (jamais l'équipement), par quelque sortie que ce soit
		X->Prelevement = [](const APlayerState* J, int32 Dollars, float Heure) { return EstActif() ? Dollars * HotPointFilieres::CommissionPour(J, Heure) / 100 : 0; };
	}
}

void UHotPointFilieres::Deinitialize()
{
	if (UHotPointPartie* P = UHotPointPartie::Get(this))
	{
		P->OnMoment.Remove(HMoment);
		P->OnJoueurParti.Remove(HDepart);
	}
	if (UHotPointExtractionPartie* X = UHotPointExtractionPartie::Get(this))
	{
		X->Prelevement = nullptr;
	}
	Super::Deinitialize();
}

void UHotPointFilieres::OnWorldBeginPlay(UWorld& Monde)
{
	Super::OnWorldBeginPlay(Monde);
	if (!EstServeur() || !EstActif())
	{
		return;
	}
	// chaque lieu ramené sur la voie la plus proche : un petit changement du plan ne le met pas sur un trottoir
	const FHotPointCirculationReseau* R = HotPointVolantForme::Voies(&Monde);
	if (!R)
	{
		return;
	}
	for (TArray<HotPointFilieres::FLieu>* Liste : { &Aires, &Fuites })
	{
		Liste->RemoveAll([R](HotPointFilieres::FLieu& L)
		{
			FVector Voie;
			float D = 0.f;
			const bool bLa = HotPointRoutesPolice::PlusProche(*R, L.Lieu, Voie, D) && D < 6000.f;
			UE_CLOG(!bLa, LogHotPoint, Warning, TEXT("T79 : %s est loin de toute rue : relancer Tools/sortie/aires.py"), *L.Nom.ToString());
			L.Lieu = bLa ? Voie : L.Lieu;
			return !bLa;
		});
	}
	UE_LOG(LogHotPoint, Display, TEXT("T79 : %d lieux de rendez-vous, %d fuites"), Aires.Num(), Fuites.Num());
}

TStatId UHotPointFilieres::GetStatId() const { RETURN_QUICK_DECLARE_CYCLE_STAT(UHotPointFilieres, STATGROUP_Tickables); }

bool UHotPointFilieres::EstServeur() const
{
	const UWorld* Monde = GetWorld();
	return Monde && Monde->GetNetMode() != NM_Client;
}

double UHotPointFilieres::Temps() const { return RouteSimuleeS >= 0.f ? UHotPointPartie::Get(this)->GetHeurePartieS() : GetWorld()->GetTimeSeconds(); }

void UHotPointFilieres::DefinirLieux(TArray<HotPointFilieres::FLieu> NouvellesAires, TArray<HotPointFilieres::FLieu> NouvellesFuites)
{
	Aires = MoveTemp(NouvellesAires);
	Fuites = MoveTemp(NouvellesFuites);
}

const FHotPointVehiculePasseur* UHotPointFilieres::FourgonDe(int32 Groupe) const
{
	const TSharedPtr<FVehicule>* F = Vehicules.FindByPredicate([Groupe](const TSharedPtr<FVehicule>& X) { return X->Quai == INDEX_NONE && X->Groupe == Groupe && X->Phase != EHotPointPhaseFiliere::Loin; });
	return F ? F->Get() : nullptr;
}

void UHotPointFilieres::Changer(FVehicule& F, EHotPointPhaseFiliere Phase)
{
	const EHotPointPhaseFiliere Avant = F.Phase;
	F.Phase = Phase;
	F.Depuis = Temps();
	ProchainePublication = 0.f;
	OnPhase.Broadcast(F, Avant);
}

TArray<APlayerState*> UHotPointFilieres::MembresEnJeu(int32 Groupe) const
{
	TArray<APlayerState*> Membres;
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	const UHotPointViesPartie* V = UHotPointViesPartie::Get(this);
	const UHotPointExtractionPartie* X = UHotPointExtractionPartie::Get(this);
	for (APlayerState* J : P->GetJoueurs())
	{
		if (J && P->GetCamp(J) == EHotPointEquipe::Bandit && V->GetEtat(J) == EHotPointEtatVie::EnJeu && X->GroupeDe(J) == Groupe) { Membres.Add(J); }
	}
	return Membres;
}

TArray<FVector> UHotPointFilieres::PlacesDesForces() const
{
	TArray<FVector> Places;
	const UHotPointExtractionPartie* X = UHotPointExtractionPartie::Get(this);
	if (UHotPointExtractionPartie::Crochets().Forces)
	{
		for (const FHotPointForceExtraction& F : X->ForcesActuelles()) { Places.Add(F.Oeil); }
		return Places;
	}
	const AGameStateBase* GS = GetWorld()->GetGameState();
	for (const APlayerState* J : GS ? GS->PlayerArray : TArray<TObjectPtr<APlayerState>>())
	{
		const AHotPointEtatJoueur* E = Cast<AHotPointEtatJoueur>(J);
		if (E && E->GetEquipe() == EHotPointEquipe::Police && E->GetPawn()) { Places.Add(E->GetPawn()->GetActorLocation()); }
	}
	return Places;
}

bool UHotPointFilieres::ForceEnVue(const FVector& Lieu, const AActor* Vehicule) const
{
	const double Portee = HotPointFilieres::Reglage(TEXT("pause_forces_m"), 30.f) * 100.0;
	const auto& Crochets = UHotPointExtractionPartie::Crochets();
	if (Crochets.Forces)
	{
		return UHotPointExtractionPartie::Get(this)->ForcesActuelles().ContainsByPredicate([&](const FHotPointForceExtraction& F)
			{ return F.bDebout && FVector::Dist(F.Oeil, Lieu) <= Portee && (!Crochets.Vue || Crochets.Vue(F.Oeil, Lieu)); });
	}
	const AGameStateBase* GS = GetWorld()->GetGameState();
	for (const APlayerState* J : GS ? GS->PlayerArray : TArray<TObjectPtr<APlayerState>>())
	{
		const AHotPointEtatJoueur* E = Cast<AHotPointEtatJoueur>(J);
		const APawn* P = E && E->GetEquipe() == EHotPointEquipe::Police ? E->GetPawn() : nullptr;
		if (!P || FVector::Dist(P->GetActorLocation(), Lieu) > Portee || (P->IsA<ACharacter>() && (P->IsHidden() || HotPointActeur::Neutralise(P)))) { continue; }
		FCollisionQueryParams Q(SCENE_QUERY_STAT(HotPointFiliereVue), false, P);
		Q.AddIgnoredActor(Vehicule);
		if (!GetWorld()->LineTraceTestByChannel(P->GetPawnViewLocation(), Lieu + FVector(0.0, 0.0, 120.0), ECC_Visibility, Q)) { return true; }
	}
	return false;
}

bool UHotPointFilieres::UnJoueurRegarde(const FVector& Lieu) const
{
	const UHotPointViesPartie* V = UHotPointViesPartie::Get(this);
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		const APawn* P = PC ? PC->GetPawn() : nullptr;
		if (!P || (PC->PlayerState && V->GetEtat(PC->PlayerState) != EHotPointEtatVie::EnJeu)) { continue; } // (ceux qui viennent de sortir à bord)
		const double D = FVector::Dist(P->GetActorLocation(), Lieu);
		if (D < 6000.0) { return true; }
		FCollisionQueryParams Q(SCENE_QUERY_STAT(HotPointFiliereRegard), false, P);
		if (D < 20000.0 && !GetWorld()->LineTraceTestByChannel(P->GetActorLocation() + FVector(0.0, 0.0, P->IsA<ACharacter>() ? 70.0 : 250.0), Lieu + FVector(0.0, 0.0, 120.0), ECC_Visibility, Q)) { return true; }
	}
	return false;
}

// ============================================================================================================ l'appel

bool UHotPointFilieres::ChoisirAire(FVehicule& F, const FVector& Pres)
{
	TSet<int32> Prises;
	for (const TSharedPtr<FVehicule>& X : Vehicules)
	{
		if (X->Aire != INDEX_NONE && X->Phase != EHotPointPhaseFiliere::Loin && X->Phase != EHotPointPhaseFiliere::Fuite) { Prises.Add(X->Aire); }
	}
	const int32 Choix = HotPointFilieres::ChoisirLieu(Aires, Pres, PlacesDesForces(), Prises, HotPointFilieres::Reglage(TEXT("rdv_loin_forces_m"), 150.f) * 100.0, HotPointFilieres::Reglage(TEXT("rdv_max_m"), 600.f) * 100.0);
	if (Choix == INDEX_NONE) { return false; }
	F.Aire = Choix;
	F.Lieu = Aires[Choix].Lieu;
	return true;
}

bool UHotPointFilieres::ServeurAppeler(APlayerState* Voleur, FString* Raison)
{
	const auto Refuser = [&](const FString& Pourquoi)
	{
		if (Raison) { *Raison = Pourquoi; }
		UE_LOG(LogHotPoint, Display, TEXT("T80 : appel refusé (%s)"), *Pourquoi);
		return false;
	};
	UHotPointPartie* P = UHotPointPartie::Get(this);
	const UHotPointViesPartie* V = UHotPointViesPartie::Get(this);
	const UHotPointExtractionPartie* X = UHotPointExtractionPartie::Get(this);
	if (!EstServeur() || !EstActif() || !P || !V || !X || !Voleur) { return Refuser(TEXT("Le réseau ne répond pas")); }
	const float Heure = P->GetHeurePartieS();
	if (P->GetCamp(Voleur) != EHotPointEquipe::Bandit || V->GetEtat(Voleur) != EHotPointEtatVie::EnJeu || UHotPointExtractionPartie::EstNeutralise(Voleur)) { return Refuser(TEXT("Tu ne peux pas appeler")); }
	if (!P->EstJouee() || Heure > HotPointFilieres::Reglage(TEXT("dernier_appel_s"), 3180.f)) { return Refuser(TEXT("Trop tard : le passeur ne vient plus")); }
	const int32 Groupe = X->GroupeDe(Voleur);
	const TOptional<FVector> Ici = X->PositionDe(Voleur);
	if (!Ici.IsSet() || Aires.IsEmpty()) { return Refuser(TEXT("Aucun rendez-vous possible")); }
	for (const TSharedPtr<FVehicule>& Autre : Vehicules)
	{
		if (Autre->Passagers.ContainsByPredicate([Voleur](const FVehicule::FPassager& Q) { return Q.Joueur == Voleur; })) { return Refuser(TEXT("Tu es déjà à bord")); }
	}
	if (const float* Des = RappelDes.Find(Groupe); Des && Heure < *Des) { return Refuser(FString::Printf(TEXT("Le passeur ne répond pas : rappelle dans %d s"), FMath::CeilToInt(*Des - Heure))); }

	FVehicule* F = const_cast<FVehicule*>(FourgonDe(Groupe));
	const bool bChanger = F != nullptr;
	if (bChanger)
	{
		if (F->Phase != EHotPointPhaseFiliere::Route) { return Refuser(F->Phase == EHotPointPhaseFiliere::Attente ? TEXT("Le fourgon t'attend déjà") : TEXT("Le passeur est déjà prévenu")); }
		if (F->bChange) { return Refuser(TEXT("Il a déjà changé de coin une fois")); }
		if (F->Voiture.IsValid() && FVector::Dist2D(F->Voiture->GetActorLocation(), F->Lieu) < HotPointFilieres::Reglage(TEXT("change_min_m"), 100.f) * 100.0) { return Refuser(TEXT("Trop tard : il arrive")); }
		// (son ancien lieu lui est interdit : il est encore « pris » par lui)
		if (!ChoisirAire(*F, Ici.GetValue())) { return Refuser(TEXT("Aucun autre coin")); }
		F->bChange = true;
		F->bVibre = false;
		F->Depuis = Temps();
		if (F->Volant) { F->Volant->NouveauBut(); }
	}
	else
	{
		F = Vehicules.Add_GetRef(MakeShared<FVehicule>()).Get();
		F->Groupe = Groupe;
		F->Appelant = Voleur;
		F->Depuis = Temps();
	}
	ProchainePublication = 0.f;
	// l'appel s'entend sur les ondes, et la police apprend le quartier d'où il part : jamais le rendez-vous
	if (APawn* Corps = HotPointFilieresForme::Corps(Voleur)) { UHotPointSignature::ServeurEmettre(Corps, HotPointFilieresForme::Appel); }
	if (UHotPointPiste* Piste = UHotPointPiste::Get(this))
	{
		FHotPointSignalement S;
		S.Source = HotPointFilieresForme::Appel;
		S.Suspect = Voleur;
		S.Position = Ici.GetValue();
		Piste->ServeurSignaler(S);
	}
	P->ServeurAnnoncer(TEXT("APPEL_EXTRACTION"));
	UE_LOG(LogHotPoint, Display, TEXT("T80 : %s %s"), *Voleur->GetPlayerName(), bChanger ? *FString::Printf(TEXT("fait changer le fourgon de coin : %s"), *Aires[F->Aire].Nom.ToString()) : TEXT("appelle le passeur"));
	return true;
}

void UHotPointFilieres::AvancerAppel(FVehicule& F)
{
	APlayerState* J = F.Appelant.Get();
	const UHotPointViesPartie* V = UHotPointViesPartie::Get(this);
	if (!J || V->GetEtat(J) != EHotPointEtatVie::EnJeu || UHotPointExtractionPartie::EstNeutralise(J))
	{
		Perdre(F, TEXT("appel coupé"), false);
		return;
	}
	if (Temps() - F.Depuis < HotPointFilieres::Reglage(TEXT("appel_duree_s"), 10.f)) { return; }
	const TOptional<FVector> Ici = UHotPointExtractionPartie::Get(this)->PositionDe(J);
	if (!Ici.IsSet() || !ChoisirAire(F, Ici.GetValue()))
	{
		Perdre(F, TEXT("aucun rendez-vous libre"), false);
		return;
	}
	UHotPointPartie::Get(this)->ServeurAnnoncerA(TEXT("PASSEUR_EN_ROUTE"), MembresEnJeu(F.Groupe));
	UE_LOG(LogHotPoint, Display, TEXT("T80 : rendez-vous %s, à %.0f m de lui"), *Aires[F.Aire].Nom.ToString(), FVector::Dist2D(Ici.GetValue(), F.Lieu) / 100.0);
	Changer(F, EHotPointPhaseFiliere::Depart);
}

// ============================================================================================================ la route

void UHotPointFilieres::ChercherDepart(FVehicule& F)
{
	using namespace HotPointFilieresForme;
	if (RouteSimuleeS >= 0.f)
	{
		Changer(F, EHotPointPhaseFiliere::Route);
		return;
	}
	UHotPointPoliceVoitures* Rues = UHotPointPoliceVoitures::Get(this);
	const FHotPointCirculationReseau* R = HotPointVolantForme::Voies(this);
	if (!Rues || !R)
	{
		Perdre(F, TEXT("pas de rues ici"), false);
		return;
	}
	// une rue hors de vue, d'où il mettra entre MinS et MaxS ; plus vite pour une navette (il ne doit pas être en retard) et au dernier convoi
	const float Heure = UHotPointPartie::Get(this)->GetHeurePartieS();
	const bool bVite = F.Quai != INDEX_NONE || F.Reprises > 0 || Heure >= HotPointFilieres::Reglage(TEXT("bonus_convoi_s"), 1200.f);
	const float MinS = HotPointFilieres::Reglage(bVite ? TEXT("route_vite_min_s") : TEXT("route_min_s"), bVite ? 25.f : 45.f);
	const float MaxS = HotPointFilieres::Reglage(bVite ? TEXT("route_vite_max_s") : TEXT("route_max_s"), bVite ? 50.f : 90.f);
	const float MS = HotPointFilieres::Reglage(TEXT("route_kmh"), 55.f) / 3.6f * PartAllure;
	FHotPointLignePolice L;
	L.voiture_apparition_min_m = MinS * MS * 0.5f;
	L.voiture_apparition_max_m = MaxS * MS;
	L.voiture_loin_des_joueurs_m = 80.f;
	FVector Lieu;
	float Lacet = 0.f;
	FHotPointCheminRoute Chemin;
	if (Rues->ChoisirDepart(L, F.Lieu, Lieu, Lacet) && HotPointRoutesPolice::Chemin(*R, Lieu, FRotator(0.f, Lacet, 0.f).Vector(), F.Lieu, Chemin) && !Chemin.bDemiTour)
	{
		const float S = Chemin.LongueurCm / 100.f / MS;
		const float Ecart = S < MinS ? MinS - S : FMath::Max(0.f, S - MaxS);
		if (Ecart < F.DepartEcart)
		{
			F.DepartEcart = Ecart;
			F.DepartLieu = Lieu;
			F.DepartLacet = Lacet;
		}
	}
	++F.Essais;
	if (F.DepartEcart <= 0.f || (F.Essais >= EssaisDepart && F.DepartEcart < 60.f))
	{
		Partir(F);
		if (F.Quai == INDEX_NONE && F.Phase == EHotPointPhaseFiliere::Route)
		{
			F.OuvertureMin = F.Depuis + MinS;
		}
	}
	else if (F.Essais >= EssaisDepart * 4)
	{
		Perdre(F, TEXT("aucune rue libre et cachée"), false);
	}
}

void UHotPointFilieres::Partir(FVehicule& F)
{
	const FTransform Ou(FRotator(0.f, F.DepartLacet, 0.f), F.DepartLieu + FVector(0.0, 0.0, 60.0));
	AHotPointVoiture* V = GetWorld()->SpawnActorDeferred<AHotPointVoiture>(AHotPointVoiture::StaticClass(), Ou, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (V)
	{
		V->bGaree = false;
		V->bDuPasseur = true;
		V->bModeleDeRue = true;
		V->TypeVoiture = FName(*HotPointPartieDonnees::ReglageExtractionTexte(TEXT("fourgon_type")));
		V->PreparerModele(FName(*HotPointPartieDonnees::ReglageExtractionTexte(TEXT("fourgon_modele"))));
		V->FinishSpawning(Ou);
	}
	if (!IsValid(V) || !V->EstVoitureValide())
	{
		if (IsValid(V)) { V->Destroy(); }
		Perdre(F, TEXT("véhicule impossible"), false);
		return;
	}
	V->DefinirHabillage(static_cast<uint8>(HotPointFilieres::Reglage(F.Quai == INDEX_NONE ? TEXT("fourgon_couleur") : TEXT("navette_couleur"), 0.f)), false);
	F.Voiture = V;
	F.Volant = MakeShared<FHotPointVolantRoute>();
	F.Volant->Preparer(V, TEXT("PASSEUR"));
	F.Derniere = V->GetActorLocation();
	F.ImmobileS = 0.f;
	UE_LOG(LogHotPoint, Display, TEXT("T80 : %s part de (%.0f ; %.0f), à %.0f m du rendez-vous"), F.Quai == INDEX_NONE ? TEXT("le fourgon") : TEXT("la navette"), F.DepartLieu.X / 100.0, F.DepartLieu.Y / 100.0, FVector::Dist2D(F.DepartLieu, F.Lieu) / 100.0);
	Changer(F, EHotPointPhaseFiliere::Route);
}

void UHotPointFilieres::AvancerRoute(FVehicule& F, float Dt)
{
	using namespace HotPointFilieresForme;
	const double T = Temps();
	AHotPointVoiture* V = F.Voiture.Get();
	bool bLa = RouteSimuleeS >= 0.f && T - F.Depuis >= RouteSimuleeS;
	if (RouteSimuleeS < 0.f)
	{
		if (!V || V->EstMoteurCasse())
		{
			Perdre(F, TEXT("le fourgon est cassé"), true);
			return;
		}
		F.Volant->Aller(F.Lieu, 5.f, HotPointFilieres::Reglage(TEXT("route_kmh"), 55.f), T, Dt);
		bLa = FVector::Dist2D(V->GetActorLocation(), F.Lieu) < ArriveCm && V->GetVitesseSolKmh() < ArriveKmh;
		// Le choix de la rue repose sur une durée estimée. Si la route est
		// dégagée, attendre le créneau annoncé avant le klaxon et la montée.
		if (bLa && T < F.OuvertureMin)
		{
			F.Volant->Freiner();
			return;
		}
		// son téléphone vibre 20 s avant
		if (!F.bVibre && F.Quai == INDEX_NONE && F.Volant->Chemin.LongueurCm > 0.f
			&& F.Volant->Chemin.LongueurCm / 100.f < HotPointFilieres::Reglage(TEXT("vibre_s"), 20.f) * HotPointFilieres::Reglage(TEXT("route_kmh"), 55.f) / 3.6f * PartAllure)
		{
			F.bVibre = true;
			for (APlayerState* J : MembresEnJeu(F.Groupe)) { if (UHotPointSortieJoueur* S = UHotPointSortieJoueur::De(Corps(J))) { S->ClientVibre(); } }
		}
		if (!bLa && (F.Volant->Pilote.VeutEtreReposee() || T - F.Depuis > RouteMaxS))
		{
			UE_LOG(LogHotPoint, Display, TEXT("T80 : le véhicule est coincé en (%.0f ; %.0f)"), V->GetActorLocation().X / 100.0, V->GetActorLocation().Y / 100.0);
			F.Volant->Pilote.Reposee(static_cast<float>(T));
			if (++F.Reprises > 3)
			{
				Perdre(F, TEXT("il n'arrive pas à passer"), false);
			}
			else if (!UnJoueurRegarde(V->GetActorLocation()))
			{
				// personne ne le voit : un autre part de plus près
				V->Destroy();
				F.Volant.Reset();
				F.Essais = 0;
				F.DepartEcart = TNumericLimits<float>::Max();
				Changer(F, EHotPointPhaseFiliere::Depart);
			}
			return;
		}
	}
	if (!bLa) { return; }

	F.RepartA = T + HotPointFilieres::Reglage(F.Quai == INDEX_NONE ? TEXT("attente_max_s") : TEXT("navette_arret_s"), F.Quai == INDEX_NONE ? 60.f : 30.f);
	if (F.Quai != INDEX_NONE)
	{
		// en avance, elle attend son heure : elle ne repart jamais avant la fin des 30 s affichées
		F.RepartA += FMath::Max(0.f, NavettesLancees.FindRef(F.Quai) - UHotPointPartie::Get(this)->GetHeurePartieS());
	}
	F.Klaxon = T;
	UE_LOG(LogHotPoint, Display, TEXT("T80 : %s est là après %.0f s de route"), F.Quai == INDEX_NONE ? TEXT("le fourgon") : TEXT("la navette"), T - F.Depuis);
	Changer(F, EHotPointPhaseFiliere::Attente);
	if (F.Quai == INDEX_NONE)
	{
		UHotPointPartie* P = UHotPointPartie::Get(this);
		P->ServeurAnnoncer(TEXT("PASSEUR_ARRIVE"), nullptr, Quartier(F));
		P->ServeurAnnoncerA(TEXT("PASSEUR_LA"), MembresEnJeu(F.Groupe));
	}
}

// ============================================================================================================ à l'arrêt : monter, poser un sac

void UHotPointFilieres::AvancerAttente(FVehicule& F, float Dt)
{
	const double T = Temps();
	AHotPointVoiture* V = F.Voiture.Get();
	if (RouteSimuleeS < 0.f)
	{
		if (!V || V->EstMoteurCasse() || V->EstSaisie())
		{
			Vider(F, TEXT("arrêté avant de partir"));
			return;
		}
		F.Volant->Freiner();
		// deux coups de klaxon : on le trouve à l'oreille (la police aussi)
		const double K = T - F.Klaxon;
		V->GetSon()->DemanderSignaux(K < 0.35 || (K > 0.6 && K < 0.95), EHotPointSirene::Eteinte, false);
		PrendreSacs(F);
		MontrerRecherche(F);
	}
	// un passager à terre, arrêté ou parti ne compte plus
	const bool bPlein = F.Passagers.Num() >= FMath::RoundToInt(HotPointFilieres::Reglage(TEXT("places"), 4.f));
	bool bTous = false;
	if (F.Quai == INDEX_NONE && F.Passagers.Num() > 0)
	{
		const TArray<APlayerState*> Membres = MembresEnJeu(F.Groupe);
		bTous = Membres.Num() > 0 && !Membres.ContainsByPredicate([&F](const APlayerState* J) { return !F.Passagers.ContainsByPredicate([J](const FVehicule::FPassager& P) { return P.Joueur == J; }); });
	}
	F.CompletDepuis = (bTous || bPlein) && F.Quai == INDEX_NONE ? (F.CompletDepuis < 0.0 ? T : F.CompletDepuis) : -1.0;
	const bool bPart = T >= F.RepartA || (F.CompletDepuis >= 0.0 && T - F.CompletDepuis >= HotPointFilieres::Reglage(TEXT("complet_s"), 3.f));
	if (!bPart) { return; }

	const bool bCharge = F.Passagers.Num() > 0 || F.Sacs.Num() > 0;
	if (F.Quai != INDEX_NONE)
	{
		// la navette : partie, on ne l'arrête plus
		if (bCharge) { Reussir(F); } else { Changer(F, EHotPointPhaseFiliere::Loin); }
		return;
	}
	if (!bCharge)
	{
		RappelDes.Add(F.Groupe, UHotPointPartie::Get(this)->GetHeurePartieS() + HotPointFilieres::Reglage(TEXT("rappel_s"), 120.f));
		UHotPointPartie::Get(this)->ServeurAnnoncerA(TEXT("PASSEUR_REPARTI"), MembresEnJeu(F.Groupe));
		UE_LOG(LogHotPoint, Display, TEXT("T80 : le fourgon repart à vide"));
		Changer(F, EHotPointPhaseFiliere::Loin);
		return;
	}
	// la fuite : le but le plus loin de la police, sans demi-tour si possible
	const FVector Ici = V ? V->GetActorLocation() : F.Lieu;
	const TArray<FVector> Forces = PlacesDesForces();
	double Mieux = -TNumericLimits<double>::Max();
	F.Fuite = F.Lieu;
	for (const HotPointFilieres::FLieu& S : Fuites)
	{
		double Note = FMath::Min(FVector::Dist2D(Ici, S.Lieu), 60000.0) * 0.2;
		for (const FVector& P : Forces) { Note -= FMath::Max(0.0, 30000.0 - FMath::PointDistToSegment(FVector(P.X, P.Y, 0.0), FVector(Ici.X, Ici.Y, 0.0), FVector(S.Lieu.X, S.Lieu.Y, 0.0))); }
		FHotPointCheminRoute C;
		const FHotPointCirculationReseau* R = V ? HotPointVolantForme::Voies(this) : nullptr;
		if (R) { Note += HotPointRoutesPolice::Chemin(*R, Ici, V->GetActorForwardVector(), S.Lieu, C) ? (C.bDemiTour ? -20000.0 : 0.0) : -1e9; }
		if (Note > Mieux) { Mieux = Note; F.Fuite = S.Lieu; }
	}
	F.FaitCm = 0.f;
	F.ImmobileS = 0.f;
	F.Derniere = Ici;
	if (F.Volant) { F.Volant->NouveauBut(); }
	UE_LOG(LogHotPoint, Display, TEXT("T81 : le fourgon fuit avec %d passager(s) et %d sac(s)"), F.Passagers.Num(), F.Sacs.Num());
	Changer(F, EHotPointPhaseFiliere::Fuite);
}

void UHotPointFilieres::ServeurTenir(APlayerState* Voleur, AHotPointVoiture* V)
{
	if (!EstServeur() || !Voleur) { return; }
	if (!V || !V->bDuPasseur)
	{
		Tenues.Remove(Voleur);
		return;
	}
	FTenue& T = Tenues.FindOrAdd(Voleur);
	if (T.Voiture != V)
	{
		T = FTenue();
		T.Voiture = V;
	}
}

void UHotPointFilieres::AvancerTenues(float Dt)
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	const UHotPointViesPartie* Vies = UHotPointViesPartie::Get(this);
	const UHotPointExtractionPartie* X = UHotPointExtractionPartie::Get(this);
	for (auto It = Tenues.CreateIterator(); It; ++It)
	{
		APlayerState* J = It.Key().Get();
		AHotPointVoiture* V = It.Value().Voiture.Get();
		const TSharedPtr<FVehicule>* Trouve = V ? Vehicules.FindByPredicate([V](const TSharedPtr<FVehicule>& F) { return F->Voiture == V && F->Phase == EHotPointPhaseFiliere::Attente; }) : nullptr;
		APawn* Corps = HotPointFilieresForme::Corps(J);
		// (la distance avec une marge de réseau ; un joueur au volant ou déjà à bord n'est pas à pied)
		if (!Trouve || !Corps || P->GetCamp(J) != EHotPointEquipe::Bandit || Vies->GetEtat(J) != EHotPointEtatVie::EnJeu || UHotPointExtractionPartie::EstNeutralise(J)
			|| HotPointActeur::EnVoiture(Corps) || UHotPointSaisie::DistanceBord(V, Corps->GetActorLocation()) > (HotPointFilieres::Reglage(TEXT("montee_m"), 3.f) + 1.f) * 100.0)
		{
			It.RemoveCurrent();
			continue;
		}
		FVehicule& F = **Trouve;
		if (F.Passagers.Num() >= FMath::RoundToInt(HotPointFilieres::Reglage(TEXT("places"), 4.f)) && F.Quai == INDEX_NONE) { continue; }
		// les premières secondes sont au groupe qui a appelé
		if (F.Quai == INDEX_NONE && X->GroupeDe(J) != F.Groupe && Temps() - F.Depuis < HotPointFilieres::Reglage(TEXT("priorite_groupe_s"), 10.f)) { continue; }
		It.Value().bPause = ForceEnVue(V->GetActorLocation(), V);
		if (It.Value().bPause) { continue; }
		It.Value().FaitS += Dt;
		if (It.Value().FaitS >= HotPointFilieres::Reglage(TEXT("montee_s"), 2.f))
		{
			It.RemoveCurrent();
			Asseoir(F, J);
		}
	}
}

bool UHotPointFilieres::Asseoir(FVehicule& F, APlayerState* Voleur)
{
	APawn* Corps = HotPointFilieresForme::Corps(Voleur);
	if (RouteSimuleeS < 0.f)
	{
		UHotPointConduitePack* C = UHotPointConduitePack::De(Corps);
		if (!C || !C->MonterPassager(F.Voiture.Get())) { return false; }
	}
	F.Passagers.Add({ Voleur, Corps });
	ProchainePublication = 0.f;
	UE_LOG(LogHotPoint, Display, TEXT("T81 : %s monte à l'arrière (%d à bord)"), *Voleur->GetPlayerName(), F.Passagers.Num());
	return true;
}

bool UHotPointFilieres::AsseoirPourEssai(APlayerState* Voleur)
{
	const TSharedPtr<FVehicule>* F = Vehicules.FindByPredicate([](const TSharedPtr<FVehicule>& X) { return X->Phase == EHotPointPhaseFiliere::Attente; });
	return F && Asseoir(**F, Voleur);
}

void UHotPointFilieres::ArreterPourEssai(int32 Groupe)
{
	if (FVehicule* F = const_cast<FVehicule*>(FourgonDe(Groupe))) { Vider(*F, TEXT("essai")); }
}

void UHotPointFilieres::PoserPourEssai(AHotPointVoiture* V, int32 Groupe)
{
	FVehicule& F = *Vehicules.Add_GetRef(MakeShared<FVehicule>());
	F.Groupe = Groupe;
	F.Voiture = V;
	F.Lieu = V->GetActorLocation();
	F.Volant = MakeShared<FHotPointVolantRoute>();
	F.Volant->Preparer(V, TEXT("PASSEUR"));
	F.RepartA = Temps() + HotPointFilieres::Reglage(TEXT("attente_max_s"), 60.f);
	F.Klaxon = Temps();
	Changer(F, EHotPointPhaseFiliere::Attente);
}

void UHotPointFilieres::Retirer(FVehicule& F, int32 Passager, bool bSonne)
{
	const FVehicule::FPassager P = F.Passagers[Passager];
	F.Passagers.RemoveAt(Passager);
	// l'état du joueur revient à son personnage avant que son contrôleur le reprenne
	if (F.Voiture.IsValid() && F.Voiture->GetPlayerState() == P.Joueur.Get()) { F.Voiture->SetPlayerState(nullptr); }
	APawn* Corps = P.Corps.Get();
	if (UHotPointConduitePack* C = UHotPointConduitePack::De(Corps); C && C->EstPassager()) { C->Descendre(); }
	if (bSonne && Corps)
	{
		const float S = HotPointFilieres::Reglage(TEXT("ejection_sonne_s"), 3.f);
		if (UHotPointSortieJoueur* Sortie = UHotPointSortieJoueur::De(Corps)) { Sortie->ServeurSonner(S); }
		// sonné, il ne se défend pas : la police ne le plaque pas avant qu'il soit debout
		if (UHotPointArrestation* A = Corps->FindComponentByClass<UHotPointArrestation>()) { A->ServeurProteger(S + 1.f); }
	}
}

bool UHotPointFilieres::ServeurDescendre(APlayerState* Voleur)
{
	for (const TSharedPtr<FVehicule>& F : Vehicules)
	{
		const int32 I = F->Passagers.IndexOfByPredicate([Voleur](const FVehicule::FPassager& P) { return P.Joueur == Voleur; });
		if (I != INDEX_NONE && F->Phase == EHotPointPhaseFiliere::Attente)
		{
			Retirer(*F, I, false);
			ProchainePublication = 0.f;
			UE_LOG(LogHotPoint, Display, TEXT("T81 : %s redescend"), *Voleur->GetPlayerName());
			return true;
		}
	}
	return false;
}

void UHotPointFilieres::PrendreSacs(FVehicule& F)
{
	const AHotPointVoiture* V = F.Voiture.Get();
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	const double Portee = HotPointFilieres::Reglage(TEXT("sac_m"), 2.f) * 100.0;
	for (TActorIterator<AHotPointSacAuSol> It(GetWorld()); It; ++It)
	{
		// un sac posé ou lancé par un voleur (pas celui d'un mort, que personne n'a voulu envoyer), arrivé contre le véhicule
		APlayerState* J = It->GetPoseur();
		if (!J || It->GetFin() != 0 || It->EstEnVol() || It->GetOccupant() || P->GetCamp(J) != EHotPointEquipe::Bandit || !It->GetContenu().ContientButin()
			|| UHotPointSaisie::DistanceBord(V, It->GetActorLocation()) > Portee) { continue; }
		FHotPointContenuSac Contenu = It->GetContenu();
		It->Destroy(); // d'abord : jamais deux fois le même sac
		UE_LOG(LogHotPoint, Display, TEXT("T81 : le sac de %s part avec le véhicule (%d $)"), *J->GetPlayerName(), Contenu.ValeurButin());
		F.Sacs.Add({ J, MoveTemp(Contenu) });
	}
}

// ============================================================================================================ la fuite

void UHotPointFilieres::MontrerRecherche(FVehicule& F)
{
	AHotPointVoiture* V = F.Voiture.Get();
	if (!V) { return; }
	// comme au volant : l'état d'un recherché à bord est celui du véhicule ; la police le voit, le poursuit, le saisit avec ses règles à elle
	APlayerState* Voulu = nullptr;
	for (const FVehicule::FPassager& P : F.Passagers)
	{
		const AHotPointEtatJoueur* E = Cast<AHotPointEtatJoueur>(P.Joueur.Get());
		if (E && E->EstRecherche() && (!Voulu || V->GetPlayerState() == E)) { Voulu = P.Joueur.Get(); }
	}
	APlayerState* Avant = V->GetPlayerState();
	if (Avant == Voulu) { return; }
	V->SetPlayerState(Voulu);
	if (Avant)
	{
		// celui d'avant est toujours à bord : son état revient à son siège
		if (APawn* Siege = HotPointFilieresForme::Controleur(Avant) ? HotPointFilieresForme::Controleur(Avant)->GetPawn() : nullptr) { Siege->SetPlayerState(Avant); }
	}
	V->ForceNetUpdate();
}

void UHotPointFilieres::AvancerFuite(FVehicule& F, float Dt)
{
	using namespace HotPointFilieresForme;
	const double T = Temps();
	const float VoulueCm = HotPointFilieres::Reglage(TEXT("fuite_m"), 350.f) * 100.f;
	if (RouteSimuleeS >= 0.f)
	{
		F.FaitCm += HotPointFilieres::Reglage(TEXT("fuite_kmh"), 75.f) / 0.036f * Dt;
	}
	else
	{
		AHotPointVoiture* V = F.Voiture.Get();
		if (!V || V->EstMoteurCasse() || V->EstSaisie())
		{
			Vider(F, !V || V->EstMoteurCasse() ? TEXT("moteur cassé") : TEXT("saisi par la police"));
			return;
		}
		V->GetSon()->DemanderSignaux(false, EHotPointSirene::Eteinte, false);
		F.Volant->Aller(F.Fuite, 5.f, HotPointFilieres::Reglage(TEXT("fuite_kmh"), 75.f), T, Dt);
		MontrerRecherche(F);
		const FVector Ici = V->GetActorLocation();
		const double Pas = FVector::Dist2D(Ici, F.Derniere);
		F.Derniere = Ici;
		const bool bRoule = V->GetVitesseSolKmh() > 5.f;
		F.FaitCm += bRoule ? static_cast<float>(FMath::Min(Pas, 500.0)) : 0.f;
		F.ImmobileS = bRoule ? 0.f : F.ImmobileS + Dt;
		if (FVector::Dist2D(Ici, F.Fuite) < FuiteFinieCm) { F.FaitCm = VoulueCm; }
		if (F.Volant->Pilote.VeutEtreReposee()) { F.Volant->Pilote.Reposee(static_cast<float>(T)); }
		// coincé par la ville et non par la police : ce n'est pas la faute du voleur
		if (F.ImmobileS > HotPointFilieres::Reglage(TEXT("bloque_s"), 20.f))
		{
			const bool bPolice = PlacesDesForces().ContainsByPredicate([&Ici](const FVector& P) { return FVector::Dist2D(P, Ici) < 6000.0; });
			UE_LOG(LogHotPoint, Warning, TEXT("T81 : fourgon bloqué en (%.0f ; %.0f), police %s"), Ici.X / 100.0, Ici.Y / 100.0, bPolice ? TEXT("autour") : TEXT("loin"));
			if (bPolice) { Vider(F, TEXT("bloqué")); } else { Reussir(F); }
			return;
		}
	}
	// parti à temps, il passe : la fin de partie ne le reprend pas
	const bool bFin = UHotPointPartie::Get(this)->GetHeurePartieS() >= HotPointFilieres::Reglage(TEXT("fermeture_s"), 3540.f) - 1.f;
	if (F.FaitCm >= VoulueCm || bFin) { Reussir(F); }
}

void UHotPointFilieres::Vider(FVehicule& F, const TCHAR* Pourquoi)
{
	UHotPointPartie* P = UHotPointPartie::Get(this);
	const FVector Ici = F.Voiture.IsValid() ? F.Voiture->GetActorLocation() : F.Lieu;
	UE_LOG(LogHotPoint, Display, TEXT("T81 : véhicule du passeur arrêté (%s) : %d passager(s), %d sac(s) dehors"), Pourquoi, F.Passagers.Num(), F.Sacs.Num());
	const bool bFourgon = F.Quai == INDEX_NONE;
	if (bFourgon)
	{
		RappelDes.Add(F.Groupe, P->GetHeurePartieS() + HotPointFilieres::Reglage(TEXT("rappel_s"), 120.f));
		P->ServeurAnnoncer(TEXT("FOURGON_ARRETE"), nullptr, Quartier(F));
		TArray<APlayerState*> Qui = MembresEnJeu(F.Groupe);
		for (const FVehicule::FPassager& X : F.Passagers) { if (X.Joueur.IsValid()) { Qui.AddUnique(X.Joueur.Get()); } }
		P->ServeurAnnoncerA(TEXT("FOURGON_PERDU"), Qui);
	}
	while (F.Passagers.Num() > 0) { Retirer(F, F.Passagers.Num() - 1, true); }
	TArray<FVehicule::FSac> Sacs = MoveTemp(F.Sacs);
	F.Sacs.Reset();
	for (int32 I = 0; I < Sacs.Num(); ++I)
	{
		const FVector Cote = FRotator(0.f, 90.f + 55.f * I, 0.f).Vector() * 260.0;
		AHotPointSacAuSol::Poser(GetWorld(), Ici + Cote + FVector(0.0, 0.0, 60.0), 0.f, MoveTemp(Sacs[I].Contenu), false, nullptr);
	}
	Changer(F, EHotPointPhaseFiliere::Loin);
}

void UHotPointFilieres::Reussir(FVehicule& F)
{
	UHotPointExtractionPartie* X = UHotPointExtractionPartie::Get(this);
	const FName Ou = F.Quai == INDEX_NONE ? TEXT("FOURGON") : TEXT("NAVETTE");
	if (F.Voiture.IsValid() && F.Voiture->GetPlayerState()) { F.Voiture->SetPlayerState(nullptr); }
	// (vidés d'abord : quoi qu'il arrive ensuite, personne ni aucun sac n'est compté deux fois)
	const TArray<FVehicule::FPassager> Passagers = MoveTemp(F.Passagers);
	const TArray<FVehicule::FSac> Sacs = MoveTemp(F.Sacs);
	F.Passagers.Reset();
	F.Sacs.Reset();
	UE_LOG(LogHotPoint, Display, TEXT("T81 : %s est passé(e) avec %d voleur(s) et %d sac(s)"), *Ou.ToString(), Passagers.Num(), Sacs.Num());
	Changer(F, EHotPointPhaseFiliere::Loin);
	for (const FVehicule::FPassager& P : Passagers)
	{
		if (UHotPointConduitePack* C = UHotPointConduitePack::De(P.Corps.Get())) { C->FinirCache(); }
		X->ServeurSortir(P.Joueur.Get(), Passagers.Num(), Ou);
	}
	for (const FVehicule::FSac& S : Sacs) { X->ServeurSacPasse(S.Joueur.Get(), S.Contenu.ValeurButin(), Ou); }
	if (F.Quai == INDEX_NONE && Passagers.Num() > 0) { UHotPointPartie::Get(this)->ServeurAnnoncer(TEXT("FOURGON_PASSE")); }
}

void UHotPointFilieres::Perdre(FVehicule& F, const TCHAR* Pourquoi, bool bPenalite)
{
	UE_LOG(LogHotPoint, Display, TEXT("T80 : le véhicule ne viendra pas (%s)"), Pourquoi);
	if (F.Quai == INDEX_NONE)
	{
		UHotPointPartie* P = UHotPointPartie::Get(this);
		RappelDes.Add(F.Groupe, P->GetHeurePartieS() + (bPenalite ? HotPointFilieres::Reglage(TEXT("rappel_s"), 120.f) : 3.f));
		P->ServeurAnnoncerA(TEXT("PASSEUR_PERDU"), MembresEnJeu(F.Groupe));
	}
	Changer(F, EHotPointPhaseFiliere::Loin);
}

void UHotPointFilieres::AvancerLoin(FVehicule& F, float Dt)
{
	AHotPointVoiture* V = F.Voiture.Get();
	const double S = Temps() - F.Depuis;
	if (!V) { return; }
	if (!V->EstMoteurCasse() && !V->EstSaisie() && F.Volant)
	{
		if (Fuites.Num() > 0 && F.Fuite.IsZero()) { F.Fuite = Fuites[Hasard.RandHelper(Fuites.Num())].Lieu; F.Volant->NouveauBut(); }
		F.Volant->Aller(F.Fuite, 5.f, HotPointFilieres::Reglage(TEXT("route_kmh"), 55.f), Temps(), Dt);
		V->GetSon()->DemanderSignaux(false, EHotPointSirene::Eteinte, false);
	}
	// (dix secondes au moins : ceux qui viennent de sortir le regardent s'éloigner)
	if ((S > 10.0 && !UnJoueurRegarde(V->GetActorLocation())) || S > HotPointFilieresForme::LoinMaxS) { V->Destroy(); }
}

// ============================================================================================================ les navettes

void UHotPointFilieres::LancerNavettes(float Heure)
{
	const TArray<FHotPointPointExtraction>& Quais = UHotPointExtractionPartie::Get(this)->GetPoints();
	const FHotPointCirculationReseau* R = RouteSimuleeS < 0.f ? HotPointVolantForme::Voies(this) : nullptr;
	const float Avance = RouteSimuleeS >= 0.f ? RouteSimuleeS : HotPointFilieres::Reglage(TEXT("navette_avance_s"), 45.f);
	for (int32 I = 0; I < Quais.Num(); ++I)
	{
		const float H = HotPointFilieres::ProchaineNavette(I, NavettesLancees.Contains(I) ? NavettesLancees[I] + 1.f : 0.f);
		if (H < 0.f || Heure < H - Avance) { continue; }
		NavettesLancees.Add(I, H);
		if (Heure > H + 5.f) { continue; } // (l'horloge a sauté : essais)
		FVector Lieu = Quais[I].Centre;
		float D = 0.f;
		if (R && !HotPointRoutesPolice::PlusProche(*R, Quais[I].Centre, Lieu, D)) { continue; }
		FVehicule& F = *Vehicules.Add_GetRef(MakeShared<FVehicule>());
		F.Quai = I;
		F.Lieu = Lieu;
		Changer(F, EHotPointPhaseFiliere::Depart);
	}
}

// ============================================================================================================ chaque image

void UHotPointFilieres::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (RouteSimuleeS < 0.f) { Avancer(DeltaTime); }
}

void UHotPointFilieres::Avancer(float Dt)
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	if (!EstServeur() || !EstActif() || !P) { return; }
	if (P->EstJouee())
	{
		LancerNavettes(P->GetHeurePartieS());
		AvancerTenues(Dt);
	}
	for (int32 I = 0; I < Vehicules.Num(); ++I)
	{
		const TSharedPtr<FVehicule> F = Vehicules[I];
		AvancerVehicule(*F, Dt);
	}
	Vehicules.RemoveAll([](const TSharedPtr<FVehicule>& F) { return F->Phase == EHotPointPhaseFiliere::Loin && !F->Voiture.IsValid(); });
	ProchainePublication -= Dt;
	if (ProchainePublication <= 0.f)
	{
		ProchainePublication = 0.5f;
		Publier();
	}
}

void UHotPointFilieres::AvancerVehicule(FVehicule& F, float Dt)
{
	switch (F.Phase)
	{
	case EHotPointPhaseFiliere::Appel: AvancerAppel(F); break;
	case EHotPointPhaseFiliere::Depart: ChercherDepart(F); break;
	case EHotPointPhaseFiliere::Route: AvancerRoute(F, Dt); break;
	case EHotPointPhaseFiliere::Attente: AvancerAttente(F, Dt); break;
	case EHotPointPhaseFiliere::Fuite: AvancerFuite(F, Dt); break;
	default: AvancerLoin(F, Dt); break;
	}
}

void UHotPointFilieres::SurMoment(EHotPointMomentPartie Ancien, EHotPointMomentPartie Nouveau)
{
	if (!EstServeur() || (Nouveau != EHotPointMomentPartie::MiseEnPlace && Nouveau != EHotPointMomentPartie::Bilan)) { return; }
	for (const TSharedPtr<FVehicule>& F : Vehicules)
	{
		while (F->Passagers.Num() > 0) { Retirer(*F, F->Passagers.Num() - 1, false); }
		if (F->Voiture.IsValid()) { F->Voiture->Destroy(); }
	}
	Vehicules.Reset();
	Tenues.Reset();
	RappelDes.Reset();
	NavettesLancees.Reset();
	Publier();
}

void UHotPointFilieres::SurDepart(APlayerState* Joueur)
{
	// déconnecté à bord : sa place se libère ; ce qu'il devient est la règle des absents
	for (const TSharedPtr<FVehicule>& F : Vehicules)
	{
		if (F->Voiture.IsValid() && F->Voiture->GetPlayerState() == Joueur) { F->Voiture->SetPlayerState(nullptr); }
		F->Passagers.RemoveAll([Joueur](const FVehicule::FPassager& P) { return P.Joueur == Joueur || !P.Joueur.IsValid(); });
	}
	Tenues.Remove(Joueur);
}

// ============================================================================================================ ce que chacun sait

FString UHotPointFilieres::Quartier(const FVehicule& F) const
{
	static TMap<FName, FString> Noms;
	if (Noms.IsEmpty())
	{
		TArray<TMap<FString, FString>> Lignes;
		HotPointUI::LireCsv(TEXT("Data/Partie/AiresRDV.csv"), Lignes);
		for (const TMap<FString, FString>& L : Lignes) { Noms.Add(FName(*HotPointUI::Chaine(L, TEXT("Name"))), HotPointUI::Chaine(L, TEXT("quartier"))); }
	}
	const FString* N = Aires.IsValidIndex(F.Aire) ? Noms.Find(Aires[F.Aire].Nom) : nullptr;
	return N && !N->IsEmpty() ? *N : FString(TEXT("bord de la ville"));
}

void UHotPointFilieres::Publier()
{
	UHotPointPartie* P = UHotPointPartie::Get(this);
	const UHotPointViesPartie* Vies = UHotPointViesPartie::Get(this);
	const UHotPointExtractionPartie* X = UHotPointExtractionPartie::Get(this);
	const float Heure = P->GetHeurePartieS();
	const double T = Temps();
	const float MS = HotPointFilieres::Reglage(TEXT("route_kmh"), 55.f) / 3.6f * HotPointFilieresForme::PartAllure;
	const auto Arrivee = [&](const FVehicule& F)
	{
		const float Reste = RouteSimuleeS >= 0.f ? RouteSimuleeS - static_cast<float>(T - F.Depuis)
			: F.Volant && F.Volant->Chemin.LongueurCm > 0.f ? F.Volant->Chemin.LongueurCm / 100.f / MS : 60.f;
		const float DelaiMin = FMath::Max(0.f, static_cast<float>(F.OuvertureMin - T));
		const bool bSurPlace = F.Voiture.IsValid() && FVector::Dist2D(F.Voiture->GetActorLocation(), F.Lieu) < HotPointFilieresForme::ArriveCm;
		return Heure + FMath::Max3(1.f, DelaiMin, bSurPlace ? 0.f : Reste);
	};

	// les navettes : les heures sont publiques
	TArray<FHotPointPointOuvert> Publics;
	const TArray<FHotPointPointExtraction>& Quais = X->GetPoints();
	for (int32 I = 0; P->EstJouee() && I < Quais.Num(); ++I)
	{
		FHotPointPointOuvert O;
		O.Nom = Quais[I].Nom;
		O.Quartier = UHotPointDepartsExtraction::Quartier(O.Nom);
		O.Centre = Quais[I].Centre;
		O.Genre = EHotPointGenreSortie::NavetteAttendue;
		O.JusquAS = HotPointFilieres::ProchaineNavette(I, Heure);
		for (const TSharedPtr<FVehicule>& F : Vehicules)
		{
			// En fuite, elle ne prend plus personne. Conserver le prochain horaire éventuel.
			if (F->Quai != I || F->Phase == EHotPointPhaseFiliere::Loin || F->Phase == EHotPointPhaseFiliere::Fuite) { continue; }
			O.Centre = F->Lieu;
			const bool bLa = F->Phase == EHotPointPhaseFiliere::Attente;
			O.Genre = bLa ? EHotPointGenreSortie::NavetteLa : EHotPointGenreSortie::NavetteAttendue;
			O.JusquAS = bLa ? Heure + static_cast<float>(F->RepartA - T) : FMath::Max(Heure + 1.f, NavettesLancees.FindRef(I));
		}
		if (O.JusquAS >= 0.f) { Publics.Add(O); }
	}

	for (APlayerState* J : P->GetJoueurs())
	{
		AHotPointPartieJoueur* Canal = J ? P->GetCanal(J) : nullptr;
		if (!Canal) { continue; }
		const EHotPointEquipe Camp = P->GetCamp(J);
		const bool bVoleur = Camp == EHotPointEquipe::Bandit;
		TArray<FHotPointPointOuvert> Liste = Camp == EHotPointEquipe::Aucune ? TArray<FHotPointPointOuvert>() : Publics;
		FHotPointTelephone Tel;
		const int32 Groupe = bVoleur ? X->GroupeDe(J) : 0;
		if (const float* Des = bVoleur ? RappelDes.Find(Groupe) : nullptr) { Tel.RappelS = FMath::CeilToInt(*Des); }
		for (const TSharedPtr<FVehicule>& F : Vehicules)
		{
			const bool bABord = F->Passagers.ContainsByPredicate([J](const FVehicule::FPassager& Q) { return Q.Joueur == J; });
			const bool bSien = bVoleur && F->Quai == INDEX_NONE && F->Groupe == Groupe;
			const bool bAttend = F->Phase == EHotPointPhaseFiliere::Attente;
			const bool bRoute = F->Phase == EHotPointPhaseFiliere::Route || F->Phase == EHotPointPhaseFiliere::Depart;
			if (F->Phase == EHotPointPhaseFiliere::Loin) { continue; }
			// le rendez-vous : son groupe dès le départ, la police seulement quand il est là
			if (F->Quai == INDEX_NONE && (bAttend || bRoute) && (bSien || (bAttend && Camp == EHotPointEquipe::Police)))
			{
				FHotPointPointOuvert O;
				O.Nom = TEXT("FOURGON");
				O.Quartier = TEXT("Fourgon");
				O.Centre = F->Lieu;
				O.Genre = bAttend ? EHotPointGenreSortie::FourgonLa : EHotPointGenreSortie::FourgonEnRoute;
				O.JusquAS = bAttend ? Heure + static_cast<float>(F->RepartA - T) : Arrivee(*F);
				O.bEnCours = Camp == EHotPointEquipe::Police;
				Liste.Add(O);
			}
			if (bSien || bABord)
			{
				Tel.Lieu = F->Lieu;
				Tel.bChange = bSien && F->Phase == EHotPointPhaseFiliere::Route && !F->bChange;
				Tel.Etat = F->Phase == EHotPointPhaseFiliere::Appel ? 1 : bRoute ? 2 : bAttend ? (bABord ? 5 : 3) : 4;
				Tel.HeureS = FMath::RoundToInt(F->Phase == EHotPointPhaseFiliere::Appel ? Heure + HotPointFilieres::Reglage(TEXT("appel_duree_s"), 10.f) - static_cast<float>(T - F->Depuis)
					: bRoute ? Arrivee(*F) : Heure + static_cast<float>(F->RepartA - T));
				Tel.FaitPct = F->Phase == EHotPointPhaseFiliere::Fuite ? static_cast<uint8>(FMath::Clamp(F->FaitCm / HotPointFilieres::Reglage(TEXT("fuite_m"), 350.f), 0.f, 100.f)) : 0;
				if (bABord) { break; }
			}
		}
		if (const FTenue* Tenue = Tenues.Find(J)) { Tel.bPause = Tenue->bPause; }
		Canal->ServeurDefinirPointsOuverts(Liste);
		if (UHotPointSortieJoueur* S = UHotPointSortieJoueur::De(HotPointFilieresForme::Corps(J))) { S->ServeurDefinirTelephone(Tel); }
	}
}
