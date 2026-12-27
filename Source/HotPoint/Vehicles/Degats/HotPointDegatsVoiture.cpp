// La vie d'une voiture (08.5 à 08.8) : voir HotPointDegatsVoiture.h

#include "Vehicles/Degats/HotPointDegatsVoiture.h"
#include "Competences/HotPointCompetences.h"
#include "HotPoint.h"
#include "Circulation/HotPointVoitureCirculation.h"
#include "Core/HotPointEtatJoueur.h"
#include "Player/HotPointPersonnage.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "UI/HotPointTextes.h"
#include "Vehicles/Voiture/HotPointVoiture.h"

UHotPointDegatsVoiture::UHotPointDegatsVoiture()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.25f;
	SetIsReplicatedByDefault(false);
}

UHotPointDegatsVoiture* UHotPointDegatsVoiture::De(const AActor* Voiture)
{
	return Voiture ? Voiture->FindComponentByClass<UHotPointDegatsVoiture>() : nullptr;
}

const FHotPointLigneDegatsVoiture& UHotPointDegatsVoiture::Ligne()
{
	static FHotPointLigneDegatsVoiture L;
	static bool bLue = false;
	if (!bLue)
	{
		bLue = true;
		TArray<TMap<FString, FString>> Csv;
		HotPointUI::LireCsv(TEXT("Data/DegatsVoitures.csv"), Csv);
		for (const TMap<FString, FString>& C : Csv)
		{
			if (HotPointUI::Chaine(C, TEXT("Name")) != TEXT("VOITURES"))
			{
				continue;
			}
			L.Vie = HotPointUI::Nombre(C, TEXT("vie"), L.Vie);
			L.PoliceResistance = HotPointUI::Nombre(C, TEXT("police_resistance"), L.PoliceResistance);
			L.CirculationFacteur = HotPointUI::Nombre(C, TEXT("circulation_facteur"), L.CirculationFacteur);
			L.PercuterRecherche = HotPointUI::Nombre(C, TEXT("percuter_recherche"), L.PercuterRecherche);
			L.Courbe.Reset();
			L.Courbe.Add({ HotPointUI::Nombre(C, TEXT("choc_0_kmh"), 15.f), 0.f });
			for (int32 I = 1; I <= 4; ++I)
			{
				L.Courbe.Add({ HotPointUI::Nombre(C, *FString::Printf(TEXT("choc_%d_kmh"), I), 0.f), HotPointUI::Nombre(C, *FString::Printf(TEXT("choc_%d_pct"), I), 0.f) });
			}
			L.ZonePleinePct = HotPointUI::Nombre(C, TEXT("zone_pleine_pct"), L.ZonePleinePct);
			L.TurboCoupePct = HotPointUI::Nombre(C, TEXT("turbo_coupe_pct"), L.TurboCoupePct);
			L.EpaveS = HotPointUI::Nombre(C, TEXT("epave_s"), L.EpaveS);
			L.RetourPersonneM = HotPointUI::Nombre(C, TEXT("retour_personne_m"), L.RetourPersonneM);
			L.SaisieKmh = HotPointUI::Nombre(C, TEXT("saisie_kmh"), L.SaisieKmh);
			L.SaisieDistanceM = HotPointUI::Nombre(C, TEXT("saisie_distance_m"), L.SaisieDistanceM);
			L.SaisiePietonM = HotPointUI::Nombre(C, TEXT("saisie_pieton_m"), L.SaisiePietonM);
			L.SaisieS = HotPointUI::Nombre(C, TEXT("saisie_s"), L.SaisieS);
			L.SaisieEcartM = HotPointUI::Nombre(C, TEXT("saisie_ecart_m"), L.SaisieEcartM);
			L.SaisieDescenteS = HotPointUI::Nombre(C, TEXT("saisie_descente_s"), L.SaisieDescenteS);
			L.SaisieMemoireS = HotPointUI::Nombre(C, TEXT("saisie_memoire_s"), L.SaisieMemoireS);
			L.SaisieFermeeS = HotPointUI::Nombre(C, TEXT("saisie_fermee_s"), L.SaisieFermeeS);
			L.SaisieProtectionS = HotPointUI::Nombre(C, TEXT("saisie_protection_s"), L.SaisieProtectionS);
		}
		if (Csv.Num() == 0)
		{
			UE_LOG(LogHotPoint, Error, TEXT("DEGATS VOITURE : Data/DegatsVoitures.csv illisible : chiffres par defaut"));
		}
	}
	return L;
}

// ============================================================================================================
// Les règles (pures)
// ============================================================================================================

float UHotPointDegatsVoiture::PctSelonVitesse(float VitesseKmh, const FHotPointLigneDegatsVoiture& L)
{
	if (L.Courbe.Num() == 0 || VitesseKmh <= L.Courbe[0].X)
	{
		return 0.f;
	}
	for (int32 I = 1; I < L.Courbe.Num(); ++I)
	{
		const FVector2f A = L.Courbe[I - 1];
		const FVector2f B = L.Courbe[I];
		if (VitesseKmh <= B.X)
		{
			return FMath::Lerp(A.Y, B.Y, (VitesseKmh - A.X) / FMath::Max(1e-3f, B.X - A.X));
		}
	}
	// au-delà du dernier point : la même pente que le dernier morceau
	const FVector2f A = L.Courbe[L.Courbe.Num() - 2];
	const FVector2f B = L.Courbe.Last();
	return B.Y + (VitesseKmh - B.X) * (B.Y - A.Y) / FMath::Max(1e-3f, B.X - A.X);
}

float UHotPointDegatsVoiture::PointsDuChoc(const FHotPointCasChocVoiture& Cas, const FHotPointLigneDegatsVoiture& L)
{
	float Pct = PctSelonVitesse(Cas.VitesseKmh, L);
	if (Cas.bAutrePoliceConduite && !Cas.bPolice)
	{
		// percuter (outil de la police, GD §8) : un recherché prend × 1,5, un non-recherché rien
		if (Cas.Conducteur == 2)
		{
			return 0.f;
		}
		if (Cas.Conducteur == 1)
		{
			Pct *= L.PercuterRecherche;
		}
	}
	if (Cas.bAutreCirculation)
	{
		Pct *= L.CirculationFacteur;
	}
	if (Cas.bPolice)
	{
		Pct *= L.PoliceResistance;
	}
	return Pct * L.Vie / 100.f;
}

float UHotPointDegatsVoiture::PointsDeLaBalle(float PctArme, bool bTireurPolice, int32 Conducteur, const FHotPointLigneDegatsVoiture& L)
{
	if (bTireurPolice && Conducteur == 2)
	{
		return 0.f;
	}
	return FMath::Max(0.f, PctArme) * L.Vie / 100.f;
}

int32 UHotPointDegatsVoiture::Cote(const FVector& NormaleLocale)
{
	// la normale du choc pointe de l'obstacle vers la voiture : un choc à l'avant a une normale vers l'arrière (X négatif)
	if (FMath::Abs(NormaleLocale.X) >= FMath::Abs(NormaleLocale.Y))
	{
		return NormaleLocale.X < 0.0 ? 0 : 1;
	}
	return NormaleLocale.Y > 0.0 ? 2 : 3;
}

int32 UHotPointDegatsVoiture::EtatConducteur(const AHotPointVoiture* V)
{
	if (!V)
	{
		return 0;
	}
	const AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(V);
	if (!E && V->GetConducteur())
	{
		E = AHotPointEtatJoueur::De(V->GetConducteur());
	}
	if (!E)
	{
		return 0;
	}
	return E->EstRecherche() ? 1 : 2;
}

// ============================================================================================================
// Serveur
// ============================================================================================================

void UHotPointDegatsVoiture::BeginPlay()
{
	Super::BeginPlay();
	AHotPointVoiture* V = Cast<AHotPointVoiture>(GetOwner());
	if (!V || !V->HasAuthority())
	{
		SetComponentTickEnabled(false);
		return;
	}
	Vie = Ligne().Vie;
	bGaree = V->bGaree;
	PlaceGaree = V->GetActorTransform();
	V->OnChoc.AddUObject(this, &UHotPointDegatsVoiture::SurChoc);
	Publier();
}

void UHotPointDegatsVoiture::SurChoc(AHotPointVoiture* Voiture, AActor* Autre, float VitesseKmh, FVector Point, FVector Normale)
{
	ServeurChoc(Autre, VitesseKmh, Normale);
}

void UHotPointDegatsVoiture::ServeurChoc(AActor* Autre, float VitesseKmh, const FVector& Normale)
{
	AHotPointVoiture* V = Cast<AHotPointVoiture>(GetOwner());
	if (!V || !V->HasAuthority())
	{
		return;
	}
	// une retombée sur le sol (normale presque verticale) n'est pas un choc de B7 (relevé le 03/12 : une voiture posée qui touche le sol
	// à 18 km/h perdait 4 points)
	if (FMath::Abs(Normale.GetSafeNormal().Z) > 0.7)
	{
		return;
	}
	const AHotPointVoiture* AutreVoiture = Cast<AHotPointVoiture>(Autre);
	FHotPointCasChocVoiture Cas;
	Cas.VitesseKmh = VitesseKmh;
	Cas.bPolice = V->EstPolice();
	Cas.bAutreCirculation = Autre && Autre->IsA<AHotPointVoitureCirculation>();
	// (08.15 : un policier au volant ; une voiture de police volée percute comme une autre)
	const AHotPointEtatJoueur* AuVolant = AutreVoiture && AutreVoiture->EstPolice() ? AHotPointEtatJoueur::De(AutreVoiture->GetConducteur() ? static_cast<const AActor*>(AutreVoiture->GetConducteur()) : AutreVoiture) : nullptr;
	Cas.bAutrePoliceConduite = AutreVoiture && AutreVoiture->EstPolice() && (AutreVoiture->GetController() || AutreVoiture->GetConducteur())
		&& (!AuVolant || AuVolant->GetEquipe() != EHotPointEquipe::Bandit);
	Cas.Conducteur = EtatConducteur(V);
	float Points = PointsDuChoc(Cas, Ligne());
	// T13 : un policier qui sait poursuivre abîme moins sa voiture (la conduite, elle, ne change pas)
	if (Cas.bPolice) { Points = HotPointCompetences::Reduire(V, TEXT("CHOC"), Points); }
	if (Points <= 0.f)
	{
		return;
	}
	++NbChocs;
	UE_LOG(LogHotPoint, Warning, TEXT("DEGATS VOITURE : %s CHOC a %.0f km/h contre %s : %.0f points%s%s%s"), *V->GetName(), VitesseKmh, Autre ? *Autre->GetName() : TEXT("?"), Points,
		Cas.bPolice ? TEXT(" (police x0,6)") : TEXT(""), Cas.bAutreCirculation ? TEXT(" (circulation x0,5)") : TEXT(""),
		(Cas.bAutrePoliceConduite && Cas.Conducteur == 1) ? TEXT(" (percute par la police, recherche x1,5)") : TEXT(""));
	ServeurDegats(Points, Normale, TEXT("choc"));
}

void UHotPointDegatsVoiture::ServeurBalle(float PctArme, AActor* Tireur, const FVector& Normale)
{
	AHotPointVoiture* V = Cast<AHotPointVoiture>(GetOwner());
	if (!V || !V->HasAuthority())
	{
		return;
	}
	const AHotPointEtatJoueur* ET = AHotPointEtatJoueur::De(Tireur);
	const bool bTireurPolice = ET && ET->GetEquipe() == EHotPointEquipe::Police;
	const float Points = PointsDeLaBalle(PctArme, bTireurPolice, EtatConducteur(V), Ligne());
	if (Points <= 0.f)
	{
		++NbBallesIgnorees;
		UE_LOG(LogHotPoint, Warning, TEXT("DEGATS VOITURE : %s BALLE de %s IGNOREE (policier sur la voiture d'un non-recherche, ou arme sans degats)"), *V->GetName(), *GetNameSafe(Tireur));
		return;
	}
	++NbBalles;
	UE_LOG(LogHotPoint, Warning, TEXT("DEGATS VOITURE : %s BALLE de %s : %.0f points"), *V->GetName(), *GetNameSafe(Tireur), Points);
	ServeurDegats(Points, Normale, TEXT("balle"));
}

void UHotPointDegatsVoiture::ServeurDegats(float Points, const FVector& NormaleMonde, const TCHAR* Cause)
{
	AHotPointVoiture* V = Cast<AHotPointVoiture>(GetOwner());
	if (!V || !V->HasAuthority() || Points <= 0.f)
	{
		return;
	}
	const FHotPointLigneDegatsVoiture& L = Ligne();
	const float Avant = Vie;
	Vie = FMath::Max(0.f, Vie - Points);
	const int32 C = Cote(V->GetActorTransform().InverseTransformVectorNoScale(NormaleMonde));
	ParCote[C] += Points;
	UE_LOG(LogHotPoint, Warning, TEXT("DEGATS VOITURE : %s vie %.0f -> %.0f (%s, cote %d)"), *V->GetName(), Avant, Vie, Cause, C);
	if (Vie <= 0.f && Avant > 0.f)
	{
		// 08.7 : moteur cassé (plus de gaz ni de turbo ; volant et freins gardés ; elle roule sur sa lancée) ; épave
		V->DefinirMoteurCasse(true);
		bEpave = true;
		EpaveDepuis = 0.f;
		UE_LOG(LogHotPoint, Warning, TEXT("DEGATS VOITURE : %s MOTEUR CASSE (%s)"), *V->GetName(), Cause);
	}
	Publier();
}

float UHotPointDegatsVoiture::GetPartVie() const { return Vie / FMath::Max(1.f, Ligne().Vie); }

void UHotPointDegatsVoiture::Publier()
{
	AHotPointVoiture* V = Cast<AHotPointVoiture>(GetOwner());
	if (!V)
	{
		return;
	}
	const FHotPointLigneDegatsVoiture& L = Ligne();
	FHotPointDegatsVisibles D;
	const float Plein = FMath::Max(1.f, L.Vie * L.ZonePleinePct / 100.f);
	auto Octet = [](float X) { return static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(X * 255.f), 0, 255)); };
	D.Avant = Octet(ParCote[0] / Plein);
	D.Arriere = Octet(ParCote[1] / Plein);
	D.Gauche = Octet(ParCote[2] / Plein);
	D.Droite = Octet(ParCote[3] / Plein);
	D.Vie = Octet(Vie / FMath::Max(1.f, L.Vie));
	// la vie arrondie ne tombe jamais à 0 tant que le moteur tourne (0 = moteur cassé)
	if (Vie > 0.f && D.Vie == 0)
	{
		D.Vie = 1;
	}
	D.Etat = bEpave ? 1 : 0;
	V->ServeurEcrireDegatsVisibles(D);
}

void UHotPointDegatsVoiture::ServeurReparer()
{
	AHotPointVoiture* V = Cast<AHotPointVoiture>(GetOwner());
	if (!V || !V->HasAuthority())
	{
		return;
	}
	Vie = Ligne().Vie;
	for (float& P : ParCote)
	{
		P = 0.f;
	}
	bEpave = false;
	EpaveDepuis = 0.f;
	V->DefinirMoteurCasse(false);
	Publier();
}

void UHotPointDegatsVoiture::ServeurAvancer(float Dt)
{
	AHotPointVoiture* V = Cast<AHotPointVoiture>(GetOwner());
	if (!V || !V->HasAuthority() || !bEpave)
	{
		return;
	}
	const FHotPointLigneDegatsVoiture& L = Ligne();
	EpaveDepuis += Dt;
	if (EpaveDepuis < L.EpaveS || V->GetController() || V->GetConducteur())
	{
		return;
	}
	if (!bGaree)
	{
		UE_LOG(LogHotPoint, Warning, TEXT("DEGATS VOITURE : %s epave depuis %.0f s : retiree"), *V->GetName(), EpaveDepuis);
		V->Destroy();
		return;
	}
	// une voiture garée revient à sa place, réparée, quand aucun joueur n'est à moins de 100 m de l'épave ni de sa place
	const double Loin = L.RetourPersonneM * 100.0;
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		if (*It != V && It->IsPlayerControlled() && (FVector::Dist(It->GetActorLocation(), V->GetActorLocation()) < Loin
			|| FVector::Dist(It->GetActorLocation(), PlaceGaree.GetLocation()) < Loin))
		{
			return;
		}
	}
	V->Teleporter(PlaceGaree);
	V->bGaree = true;
	++NbRetours;
	ServeurReparer();
	UE_LOG(LogHotPoint, Warning, TEXT("DEGATS VOITURE : %s epave revenue a sa place, reparee"), *V->GetName());
}

FString UHotPointDegatsVoiture::VisiblesDe(const AActor* Voiture)
{
	const AHotPointVoiture* V = Cast<AHotPointVoiture>(Voiture);
	if (!V)
	{
		return FString();
	}
	const FHotPointDegatsVisibles& D = V->GetDegatsVisibles();
	return FString::Printf(TEXT("%d %d %d %d %d %d %d %d"), D.Avant, D.Arriere, D.Gauche, D.Droite, D.Vie, D.Etat, V->EstMoteurCasse() ? 1 : 0, V->EstTurboCoupe() ? 1 : 0);
}

void UHotPointDegatsVoiture::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	ServeurAvancer(DeltaTime);
}
