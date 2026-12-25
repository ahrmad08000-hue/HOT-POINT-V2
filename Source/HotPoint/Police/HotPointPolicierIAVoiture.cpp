// 08.15 (fiche TASKS/T0815-police-voiture.md) : le policier IA au volant. Un vrai policier IA, assis : il voit, choisit, et appuie sur les
// mêmes touches qu'un joueur (FHotPointPiloteIA). Au volant il ne fait que cela : ni secours, ni combat, ni marche.
//
// Ce qu'il choisit, quatre fois par seconde, d'après ce qu'il a vu (jamais d'après ce que le serveur sait) :
//   voit un recherché au volant : il le poursuit ; à pied : il s'approche, s'arrête et descend ; perdu : il va où il allait, puis dans la
//   zone, puis la fouille lentement, sirène éteinte.
// Descendu, il reprend sa voiture si le recherché repart ou s'il l'a perdu.

#include "Police/HotPointPolicierIA.h"

#include "Circulation/HotPointCirculationSousSysteme.h"
#include "CollisionQueryParams.h"
#include "Core/HotPointEtatJoueur.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "HotPoint.h"
#include "Misc/ScopeExit.h"
#include "Navigation/PathFollowingComponent.h"
#include "Player/HotPointActeur.h"
#include "Player/HotPointPersonnage.h"
#include "Police/HotPointPolice.h"
#include "Police/Voiture/HotPointPoliceVoitures.h"
#include "Vehicles/Voiture/HotPointSonVoiture.h"
#include "Vehicles/Voiture/HotPointVoiture.h"

namespace HotPointVolantForme
{
	/** Une décision toutes les 0,25 s, un évitement toutes les 0,1 s */
	constexpr double DecisionS = 0.25;
	constexpr double EvitementS = 0.1;
	/** Il ne descend qu'en dessous [km/h] ; après cela sans place libre à côté, il descend quand même [s] */
	constexpr float ArretKmh = 5.f;
	constexpr double DescenteForceeS = 4.0;
	/** Le recherché est vraiment à pied : depuis ce temps, et à cette distance de sa voiture (sinon il remonte aussitôt) [s, cm] */
	constexpr double APiedS = 1.5;
	constexpr double APiedSurS = 4.0;
	constexpr double LoinDeSaVoitureCm = 500.0;
	/** La sphère qui cherche un obstacle [cm] : son rayon, sa hauteur au-dessus du centre de la voiture (55 cm du sol) : elle passe à 35 cm
	 *  au-dessus du sol (trottoirs, dos d'âne) */
	constexpr float SphereCm = 95.f;
	constexpr float SphereHautCm = 75.f;
	/** Un piéton à moins de cela de la trajectoire serait renversé [cm] (demi-voiture, son corps, un peu d'air) */
	constexpr double PietonCm = 150.0;
	/** Une surface plus couchée que cela est du sol, pas un obstacle */
	constexpr float SolZ = 0.6f;
	/** Les trajectoires essayées [m, à droite] et le prix d'un mètre d'écart, d'un changement d'avis, d'une trajectoire bouchée */
	constexpr float Decalages[] = { 0.f, -0.8f, 0.8f, -1.6f, 1.6f, -2.4f, 2.4f, -3.2f, 3.2f, -4.f, 4.f };
	/** Il regarde aussi loin qu'il lui faut pour s'arrêter, jusqu'à [m] ; en ce nombre de pas */
	constexpr float RegardMaxM = 90.f;
	constexpr float RegardPas = 9.f;
	constexpr float PrixEcart = 0.12f;
	/** Changer de trajectoire à cette vitesse, sur le côté [m/s] */
	constexpr float EcartMS = 3.5f;
	constexpr float PrixChange = 0.15f;
	constexpr float PrixBouche = 6.f;
	/** Devant l'obstacle : il s'arrêterait à cette distance [m] avec ce freinage [m/s²] ; jamais moins que cette vitesse (sinon il ne
	 *  saurait pas qu'il est coincé) [km/h] */
	constexpr float MargeObstacleM = 3.f;
	constexpr float FreinageObstacle = 7.f;
	constexpr float VitesseMinKmh = 8.f;
	/** Sur la chaussée : à cette distance au plus du milieu d'une voie [cm] */
	constexpr float ChausseeCm = 270.f;
	/** Fouiller la zone : au moins ce rayon [cm] ; un point au plus pendant ce temps [s] */
	constexpr float PatrouilleRayonCm = 6000.f;
	constexpr double PatrouilleS = 25.0;
	/** Reprendre sa voiture : après ce temps à pied sans voir personne [s] ; il y renonce après [s] ; il ouvre la portière à [cm] */
	constexpr double SansVoirS = 3.0;
	constexpr double RejoindreS = 12.0;
	constexpr float PortiereCm = 320.f;
	/** Le recherché repart : sa voiture dépasse cette vitesse [km/h] */
	constexpr float RepartKmh = 15.f;

	const FHotPointCirculationReseau* Voies(const UObject* Contexte)
	{
		const UHotPointCirculationSousSysteme* C = UHotPointCirculationSousSysteme::Get(Contexte);
		return C && C->GetReseau().EstValide() ? &C->GetReseau() : nullptr;
	}

	/** La hauteur du chemin au point le plus proche de P [cm] */
	double Hauteur(const TArray<FVector>& Chemin, const FVector2D& P, double ParDefaut)
	{
		double Mieux = TNumericLimits<double>::Max();
		double Z = ParDefaut;
		for (const FVector& Q : Chemin)
		{
			const double D = FVector2D::DistSquared(FVector2D(Q), P);
			if (D < Mieux)
			{
				Mieux = D;
				Z = Q.Z;
			}
		}
		return Z;
	}
}

double FHotPointVolantPolice::CoutS = 0.0;
int64 FHotPointVolantPolice::CoutNb = 0;

const TCHAR* FHotPointVolantPolice::Nom(EHotPointConduitePolice C)
{
	switch (C)
	{
	case EHotPointConduitePolice::Patrouille: return TEXT("patrouille");
	case EHotPointConduitePolice::VersZone: return TEXT("vers la zone");
	case EHotPointConduitePolice::VersBruit: return TEXT("va voir");
	case EHotPointConduitePolice::Piste: return TEXT("suit la piste");
	case EHotPointConduitePolice::Poursuite: return TEXT("poursuit");
	case EHotPointConduitePolice::VersPieton: return TEXT("va vers le piéton");
	case EHotPointConduitePolice::Descente: return TEXT("descend");
	default: return TEXT("attend");
	}
}

// ============================================================================================================
// Monter, descendre
// ============================================================================================================

AHotPointVoiture* AHotPointPolicierIA::GetVoiture() const
{
	return Cast<AHotPointVoiture>(GetPawn());
}

void AHotPointPolicierIA::DefinirConducteur(int32 Palier, int32 Rang)
{
	const int32 P = FMath::Clamp(Palier, 2, 4);
	const int32 R = FMath::Clamp(Rang, 0, 2);
	if (Volant.Palier != P || Volant.Rang != R)
	{
		Volant.Palier = P;
		Volant.Rang = R;
		Volant.bPret = false; // le pilote est refait à la prochaine image
	}
}

void AHotPointPolicierIA::PreparerPilote()
{
	using namespace HotPointVolantForme;
	Volant.Pilote.Demarrer(FHotPointPiloteIA::EComportement::Poursuivre, *FString::Printf(TEXT("POLICE_PALIER_%d"), Volant.Palier), Volant.Rang);
	FHotPointPlanPilote Plan;
	Plan.Chemin = [this](const FVector2D& Ici, const FVector2D& Nez, const FVector2D& Vers, TArray<FVector2D>& Out)
	{
		const FHotPointCirculationReseau* R = Voies(this);
		const AHotPointVoiture* V = GetVoiture();
		if (!R || !V || !HotPointRoutesPolice::Chemin(*R, FVector(Ici * 100.0, V->GetActorLocation().Z), FVector(Nez, 0.0), FVector(Vers * 100.0, Volant.ButZ), Volant.Chemin))
		{
			return false;
		}
		Out.Reset(Volant.Chemin.Points.Num());
		for (const FVector& P : Volant.Chemin.Points)
		{
			Out.Add(FVector2D(P) / 100.0);
		}
		return true;
	};
	Plan.LigneLibre = [this](const FVector2D& A, const FVector2D& B) { return LigneVoitureLibre(A * 100.0, B * 100.0); };
	Volant.Pilote.DefinirPlan(MoveTemp(Plan));
	Volant.Hasard.Initialize(GetUniqueID());
	Volant.bPret = true;
}

bool AHotPointPolicierIA::MonterEnVoiture(AHotPointVoiture* Voiture)
{
	AHotPointPersonnage* Perso = Cast<AHotPointPersonnage>(GetPawn());
	if (!HasAuthority() || !Perso || !IsValid(Voiture) || !Voiture->EstPolice())
	{
		return false;
	}
	// ce qu'il faisait à pied s'arrête
	QuitterCombat();
	StopMovement();
	Victime.Reset();
	SecoursS = 0.f;
	if (!Perso->MonterDans(Voiture))
	{
		return false;
	}
	Voiture->bGaree = false;
	MaVoiture = Voiture;
	bRejoint = false;
	const int32 Palier = Volant.Palier;
	const int32 Rang = Volant.Rang;
	Volant = FHotPointVolantPolice();
	Volant.Palier = Palier;
	Volant.Rang = Rang;
	Voiture->DefinirEntrees(FHotPointEntreesVoiture());
	return true;
}

bool AHotPointPolicierIA::DescendreDeVoiture(bool bForcer)
{
	using namespace HotPointVolantForme;
	AHotPointVoiture* V = GetVoiture();
	AHotPointPersonnage* Perso = V ? V->GetConducteur() : nullptr;
	if (!HasAuthority() || !Perso)
	{
		return false;
	}
	FVector Place, Cote;
	if (!bForcer && (V->GetVitesseSolKmh() > ArretKmh || !Perso->TrouverPlaceDeSortie(V, Place, Cote)))
	{
		return false;
	}
	ReglerSirene(false, 0.0);
	Perso->QuitterVoiture();
	MaVoiture = V;
	bRejoint = false;
	DescenduLe = GetWorld()->GetTimeSeconds();
	bVitesseAppliquee = false;
	SuivreS = 0.f;
	PauseRestanteS = 0.f;
	if (UHotPointPoliceVoitures* Voitures = UHotPointPoliceVoitures::Get(this))
	{
		Voitures->Suivre(V);
	}
	UE_LOG(LogHotPoint, Display, TEXT("08.15 : %s descend de voiture"), *GetName());
	return true;
}

void AHotPointPolicierIA::SuivreSujet()
{
	// sa cible est montée en voiture, ou en est descendue, sous ses yeux : c'est la même personne (avant, il fixait la voiture vide)
	AHotPointEtatJoueur* E = CibleEtat.Get();
	APawn* P = E ? E->GetPawn() : nullptr;
	if (!P || Cible.IsExplicitlyNull() || P == Cible.Get() || FVector::Dist(P->GetActorLocation(), DernierLieu) > 3000.0)
	{
		return;
	}
	VoitureQuittee = Cast<AHotPointVoiture>(Cible.Get());
	Cible = P;
	CibleAPiedLe = P->IsA<AHotPointVoiture>() ? -1.0 : GetWorld()->GetTimeSeconds();
	if (Etat == EHotPointEtatPolicier::Reperage || Etat == EHotPointEtatPolicier::Vu)
	{
		SetFocus(P, EAIFocusPriority::Gameplay);
	}
}

// ============================================================================================================
// Au volant
// ============================================================================================================

void AHotPointPolicierIA::ReglerSirene(bool bAllumee, double T)
{
	AHotPointVoiture* V = GetVoiture();
	UHotPointSonVoiture* Son = V ? V->GetSon() : nullptr;
	if (!Son || (T > 0.0 && T < Volant.Sirene))
	{
		return;
	}
	Volant.Sirene = T + 0.5;
	const EHotPointSirene Voulue = bAllumee ? EHotPointSirene::DeuxTons : EHotPointSirene::Eteinte;
	if (Son->GetSirene() != Voulue)
	{
		Son->DemanderSignaux(false, Voulue);
	}
}

void AHotPointPolicierIA::ChoisirConduite(double T)
{
	using namespace HotPointVolantForme;
	const AHotPointVoiture* V = GetVoiture();
	const FVector Ici = V->GetActorLocation();
	const APawn* C = Cast<APawn>(Cible.Get());
	const bool bSuit = C && (Etat == EHotPointEtatPolicier::Reperage || Etat == EHotPointEtatPolicier::Vu);
	EHotPointConduitePolice N = EHotPointConduitePolice::Attente;
	if (Volant.Conduite == EHotPointConduitePolice::Descente)
	{
		return; // décidé : il descend (AvancerAuVolant)
	}
	if (V->EstMoteurCasse())
	{
		N = EHotPointConduitePolice::Descente;
	}
	else if (bSuit && C->IsA<AHotPointVoiture>())
	{
		N = EHotPointConduitePolice::Poursuite;
	}
	else if (bSuit)
	{
		// à pied : assez près (ou au bout de la rue la plus proche de lui), et pas en train de remonter dans sa voiture : il descend
		const double APied = CibleAPiedLe >= 0.0 ? T - CibleAPiedLe : 0.0;
		const bool bLoinDeLaSienne = !VoitureQuittee.IsValid() || FVector::Dist2D(C->GetActorLocation(), VoitureQuittee->GetActorLocation()) > LoinDeSaVoitureCm;
		const bool bPres = FVector::Dist2D(Ici, C->GetActorLocation()) < Ligne.voiture_descente_m * 100.0;
		const bool bAuBout = Volant.Conduite == EHotPointConduitePolice::VersPieton && Volant.Pilote.GetEtat() == FHotPointPiloteIA::EEtat::Arret && V->GetVitesseSolKmh() < ArretKmh;
		N = APied >= APiedS && (bLoinDeLaSienne || APied > APiedSurS) && (bPres || bAuBout) ? EHotPointConduitePolice::Descente : EHotPointConduitePolice::VersPieton;
	}
	else if (T - VuLe < Ligne.voiture_memoire_s)
	{
		N = EHotPointConduitePolice::Piste;
	}
	else if (bCherche && T < BruitJusqua && FVector::Dist2D(Ici, BruitLieu) > Ligne.voiture_descente_m * 100.0)
	{
		N = EHotPointConduitePolice::VersBruit;
	}
	else if (bZoneConnue)
	{
		bCherche = false;
		// (une marge, pour ne pas hésiter au bord de la zone)
		const double Bord = FMath::Max(ZoneRayonCm, PatrouilleRayonCm) * (Volant.Conduite == EHotPointConduitePolice::Patrouille ? 1.3 : 0.8);
		N = FVector::Dist2D(Ici, ZoneCentre) > Bord ? EHotPointConduitePolice::VersZone : EHotPointConduitePolice::Patrouille;
	}
	if (N == EHotPointConduitePolice::Patrouille)
	{
		const FHotPointCirculationReseau* R = Voies(this);
		if (R && (!Volant.bBut || T > Volant.ButJusqua || FVector::Dist2D(Ici, Volant.But) < 1500.0))
		{
			FVector Sens;
			// un point qui ne demande pas de demi-tour : une patrouille qui se retourne sans cesse a l'air perdue
			for (int32 I = 0; I < 6; ++I)
			{
				FHotPointCheminRoute Essai;
				Volant.bBut = HotPointRoutesPolice::PointAuHasard(*R, ZoneCentre, 0.f, FMath::Max(ZoneRayonCm, PatrouilleRayonCm), Volant.Hasard, Volant.But, Sens);
				if (Volant.bBut && HotPointRoutesPolice::Chemin(*R, Ici, V->GetActorForwardVector(), Volant.But, Essai) && !Essai.bDemiTour && Essai.LongueurCm > 3000.f)
				{
					break;
				}
			}
			Volant.ButJusqua = T + PatrouilleS;
			Volant.Pilote.RefaireChemin();
		}
		N = Volant.bBut ? N : EHotPointConduitePolice::Attente;
	}
	if (N != Volant.Conduite)
	{
		UE_LOG(LogHotPoint, Verbose, TEXT("08.15 : %s %s"), *GetName(), FHotPointVolantPolice::Nom(N));
		Volant.Conduite = N;
		Volant.DescenteLe = T;
		Volant.Pilote.RefaireChemin();
	}
}

void AHotPointPolicierIA::DonnerVue(double T, FHotPointVueIA& Vue) const
{
	const APawn* C = Cast<APawn>(Cible.Get());
	// où il la croit : là où il l'a vue, plus loin d'autant qu'elle allait vite
	const double Depuis = T - VuLe;
	const FVector Crue = bCibleVisible && C ? C->GetActorLocation() : DernierLieu + DerniereVitesse * FMath::Min(Depuis, 1.5);
	Vue.bAller = true;
	Vue.ArretM = 8.f;
	switch (Volant.Conduite)
	{
	case EHotPointConduitePolice::Poursuite:
		Vue.bAller = false;
		Vue.CiblePos = Crue;
		Vue.CibleVitesse = DerniereVitesse;
		Vue.bCibleVisible = bCibleVisible;
		break;
	case EHotPointConduitePolice::VersPieton:
		Vue.CiblePos = Crue;
		Vue.ArretM = FMath::Max(Ligne.voiture_descente_m * 0.5f, 6.f);
		break;
	case EHotPointConduitePolice::Piste:
		Vue.CiblePos = DernierLieu + DerniereVitesse * 4.0;
		break;
	case EHotPointConduitePolice::VersBruit:
		Vue.CiblePos = BruitLieu;
		Vue.ArretM = 12.f;
		break;
	case EHotPointConduitePolice::VersZone:
		Vue.CiblePos = ZoneCentre;
		Vue.ArretM = 15.f;
		break;
	case EHotPointConduitePolice::Patrouille:
		Vue.CiblePos = Volant.But;
		Vue.VitesseMaxKmh = Ligne.voiture_patrouille_kmh;
		break;
	default:
		break;
	}
}

void AHotPointPolicierIA::AvancerAuVolant(float DeltaS)
{
	using namespace HotPointVolantForme;
	AHotPointVoiture* V = GetVoiture();
	const double T = GetWorld()->GetTimeSeconds();
	const double DebutCout = FPlatformTime::Seconds();
	ON_SCOPE_EXIT
	{
		FHotPointVolantPolice::CoutS += FPlatformTime::Seconds() - DebutCout;
		++FHotPointVolantPolice::CoutNb;
	};
	if (!Volant.bPret)
	{
		PreparerPilote();
	}
	Voir(DeltaS);
	if (T >= Volant.Decision)
	{
		Volant.Decision = T + DecisionS;
		ChoisirConduite(T);
	}
	const EHotPointConduitePolice C = Volant.Conduite;
	ReglerSirene(C != EHotPointConduitePolice::Attente && C != EHotPointConduitePolice::Patrouille, T);

	if (C == EHotPointConduitePolice::Descente || C == EHotPointConduitePolice::Attente)
	{
		FHotPointEntreesVoiture Touches;
		const float Kmh = V->GetVitesseSolKmh();
		Touches.Frein = Kmh > 3.f ? 1.f : 0.f;
		Touches.bFreinMain = Kmh <= 3.f;
		V->DefinirEntrees(Touches);
		if (C == EHotPointConduitePolice::Descente)
		{
			// pas de place à côté (mur, voiture) : quelques secondes, puis il sort quand même ; moteur cassé : dès qu'elle roule au pas
			DescendreDeVoiture(Kmh < ArretKmh && T - Volant.DescenteLe > DescenteForceeS);
		}
		return;
	}

	if (T >= Volant.Evitement)
	{
		Volant.Evitement = T + EvitementS;
		EviterObstacles();
	}
	FHotPointVueIA Vue;
	DonnerVue(T, Vue);
	Volant.DecalageSuiviM = FMath::FInterpConstantTo(Volant.DecalageSuiviM, Volant.DecalageM, DeltaS, EcartMS);
	Vue.DecalageM = Volant.DecalageSuiviM;
	Vue.DemiTourLibreM = Volant.DemiTourLibreM;
	Vue.VitesseMaxKmh = FMath::Min(Vue.VitesseMaxKmh, Volant.VitesseObstacleKmh);
	Volant.ButZ = static_cast<float>(Vue.CiblePos.Z);
	V->DefinirEntrees(Volant.Pilote.Decider(*V, Vue, static_cast<float>(T)));

	// coincée pour de bon : jamais de téléportation ; hors de vue, elle est retirée (une autre viendra), sinon il continue à pied
	if (Volant.Pilote.VeutEtreReposee())
	{
		UHotPointPoliceVoitures* Voitures = UHotPointPoliceVoitures::Get(this);
		UE_LOG(LogHotPoint, Display, TEXT("08.15 : %s coincé en voiture (%s) en (%.0f ; %.0f)"), *GetName(), FHotPointVolantPolice::Nom(C), V->GetActorLocation().X / 100.0, V->GetActorLocation().Y / 100.0);
		if (Voitures && Voitures->RetirerSiPersonneNeVoit(this))
		{
			return; // cet agent n'existe plus
		}
		Volant.Pilote.Reposee(static_cast<float>(T));
		if (DescendreDeVoiture(true))
		{
			OublierVoiture();
		}
	}
}

// ============================================================================================================
// Ne rien percuter d'autre
// ============================================================================================================

bool AHotPointPolicierIA::LigneVoitureLibre(const FVector2D& A, const FVector2D& B)
{
	using namespace HotPointVolantForme;
	const double T = GetWorld()->GetTimeSeconds();
	if (T - Volant.LigneLe < EvitementS && T >= Volant.LigneLe)
	{
		return Volant.bLigneLibre;
	}
	Volant.LigneLe = T;
	Volant.bLigneLibre = false;
	const AHotPointVoiture* V = GetVoiture();
	const AActor* C = Cible.Get();
	if (!V)
	{
		return false;
	}
	const double ZA = V->GetActorLocation().Z;
	const double ZB = C ? C->GetActorLocation().Z : ZA;
	const double Long = FVector2D::Distance(A, B);
	// toujours sur la chaussée : sinon il couperait par les trottoirs et les places
	if (const FHotPointCirculationReseau* R = Voies(this))
	{
		for (double S = 400.0; S < Long - 300.0; S += 400.0)
		{
			int32 Voie = INDEX_NONE;
			float SV = 0.f, D = 0.f;
			const FVector2D P = FMath::Lerp(A, B, S / Long);
			if (!R->Projeter(FVector(P, FMath::Lerp(ZA, ZB, S / Long)), ChausseeCm, Voie, SV, D))
			{
				return false;
			}
		}
	}
	FCollisionQueryParams Q(SCENE_QUERY_STAT(PoliceVoitureLigne), false, V);
	Q.AddIgnoredActor(V->GetConducteur());
	Q.AddIgnoredActor(C);
	FHitResult H;
	const bool bTouche = GetWorld()->SweepSingleByChannel(H, FVector(A, ZA + SphereHautCm), FVector(B, ZB + SphereHautCm), FQuat::Identity, ECC_Vehicle, FCollisionShape::MakeSphere(SphereCm), Q);
	Volant.bLigneLibre = !bTouche || H.ImpactNormal.Z > SolZ;
	return Volant.bLigneLibre;
}

float AHotPointPolicierIA::PlaceDemiTour(float Cote) const
{
	using namespace HotPointVolantForme;
	const AHotPointVoiture* V = GetVoiture();
	if (!V)
	{
		return 1000.f;
	}
	// la caisse, posée de 12° en 12° sur le plus petit cercle, volant à fond
	const FHotPointLigneConduitePoursuite& C = V->GetConduitePoursuite().GetReglages();
	const double Rayon = 2.0 * C.demi_empattement_cm / FMath::Max(FMath::Tan(FMath::DegreesToRadians(C.braquage_lent_deg)), 0.05f);
	const FVector Avant = V->GetActorForwardVector();
	const FVector Droite = V->GetActorRightVector() * Cote;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(PoliceVoitureDemiTour), false, V);
	Q.AddIgnoredActor(V->GetConducteur());
	const FCollisionShape Caisse = FCollisionShape::MakeBox(FVector(V->DemiBoiteCm.X, V->DemiBoiteCm.Y + 10.f, 25.f));
	for (int32 I = 1; I <= 10; ++I)
	{
		const double A = FMath::DegreesToRadians(12.0 * I);
		const FVector P = V->GetActorLocation() + Avant * (Rayon * FMath::Sin(A)) + Droite * (Rayon * (1.0 - FMath::Cos(A))) + FVector(0.0, 0.0, 40.0);
		const FQuat Tourne = FQuat(V->GetActorUpVector(), A * Cote) * V->GetActorQuat();
		if (GetWorld()->OverlapBlockingTestByChannel(P, Tourne, ECC_Vehicle, Caisse, Q))
		{
			return static_cast<float>(Rayon * FMath::DegreesToRadians(12.0 * (I - 1)) / 100.0);
		}
	}
	return 1000.f;
}

void AHotPointPolicierIA::EviterObstacles()
{
	using namespace HotPointVolantForme;
	Volant.VitesseObstacleKmh = 500.f;
	Volant.DemiTourLibreM = 1000.f;
	const AHotPointVoiture* V = GetVoiture();
	float Cote = 1.f;
	if (V && Volant.Pilote.EnDemiTour(Cote))
	{
		Volant.DemiTourLibreM = PlaceDemiTour(Cote);
		Volant.DecalageM = 0.f;
		return;
	}
	const FHotPointCirculationReseau* R = Voies(this);
	if (!V || Volant.Pilote.GetEtat() != FHotPointPiloteIA::EEtat::Chemin)
	{
		Volant.DecalageM = 0.f; // droit sur elle : la ligne est déjà vérifiée
		return;
	}
	const FVector Ici = V->GetActorLocation();
	const float VitesseMS = FMath::Max(V->GetVitesseAvantCmS() / 100.f, 0.f);
	const float LongM = FMath::Clamp(FMath::Square(VitesseMS) / (2.f * FreinageObstacle) + VitesseMS * 0.5f + 10.f, 14.f, RegardMaxM);
	const float DebutM = FMath::Max(5.f, VitesseMS * 0.5f);
	const float PasM = FMath::Max(4.f, (LongM - DebutM) / RegardPas);

	// le chemin devant la voiture, une fois pour toutes les trajectoires : ses points, sa droite, sa hauteur
	struct FPas { FVector P; FVector2D Droite; float SM; };
	TArray<FPas, TInlineAllocator<12>> Pas;
	const double EcartZ = Ici.Z - Hauteur(Volant.Chemin.Points, FVector2D(Ici), Ici.Z);
	for (float S = DebutM; S <= LongM + 0.1f; S += PasM)
	{
		FVector2D P, Apres;
		if (!Volant.Pilote.PointDevant(S, P) || !Volant.Pilote.PointDevant(S + 2.f, Apres))
		{
			break;
		}
		const FVector2D Long = (Apres - P).GetSafeNormal();
		if (Long.IsNearlyZero())
		{
			break; // le bout du chemin
		}
		P *= 100.0;
		Pas.Add({ FVector(P, Hauteur(Volant.Chemin.Points, P, Ici.Z) + EcartZ + SphereHautCm), FVector2D(-Long.Y, Long.X), S });
	}
	if (Pas.Num() == 0)
	{
		Volant.DecalageM = 0.f;
		return;
	}

	FCollisionQueryParams Q(SCENE_QUERY_STAT(PoliceVoitureObstacle), false, V);
	Q.AddIgnoredActor(V->GetConducteur());
	if (Volant.Conduite == EHotPointConduitePolice::Poursuite)
	{
		Q.AddIgnoredActor(Cible.Get());
	}
	// les gens (collègues, passants, joueurs) : leurs corps ne sont pas des obstacles pour une voiture, il faut les chercher
	TArray<FVector2D, TInlineAllocator<16>> Gens;
	{
		TArray<FOverlapResult> Corps;
		const FVector Milieu = Ici + V->GetActorForwardVector() * (LongM * 50.0);
		GetWorld()->OverlapMultiByObjectType(Corps, Milieu, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(LongM * 50.f + 500.f), Q);
		for (const FOverlapResult& O : Corps)
		{
			const ACharacter* P = Cast<ACharacter>(O.GetActor());
			if (P && P != Cible.Get() && !P->IsHidden() && !P->GetAttachParentActor() && FMath::Abs(P->GetActorLocation().Z - Ici.Z) < 300.0)
			{
				Gens.AddUnique(FVector2D(P->GetActorLocation()));
			}
		}
	}
	const FCollisionShape Sphere = FCollisionShape::MakeSphere(SphereCm);
	const FVector Nez = Ici + FVector(0.0, 0.0, SphereHautCm);
	const float Bout = Pas.Last().SM;
	float MeilleurPrix = TNumericLimits<float>::Max();
	float Choisi = 0.f;
	float Libre = Bout;
	float LibreActuel = Bout; // sur la trajectoire que suit la voiture en ce moment
	float EcartActuel = TNumericLimits<float>::Max();
	for (const float D : Decalages)
	{
		float Place = Bout;
		bool bRoute = true;
		FVector Avant = Nez;
		float SAvant = 0.f;
		for (const FPas& K : Pas)
		{
			const FVector P = K.P + FVector(K.Droite * (D * 100.0), 0.0);
			int32 Voie = INDEX_NONE;
			float SV = 0.f, DV = 0.f;
			if (D != 0.f && R && !R->Projeter(P - FVector(0.0, 0.0, SphereHautCm), ChausseeCm, Voie, SV, DV))
			{
				bRoute = false; // sur le trottoir
				break;
			}
			bool bQuelquun = false;
			for (const FVector2D& G : Gens)
			{
				bQuelquun |= FMath::PointDistToSegmentSquared(FVector(G, 0.0), FVector(FVector2D(Avant), 0.0), FVector(FVector2D(P), 0.0)) < FMath::Square(PietonCm);
			}
			if (bQuelquun)
			{
				Place = SAvant;
				break;
			}
			FHitResult H;
			if (GetWorld()->SweepSingleByChannel(H, Avant, P, FQuat::Identity, ECC_Vehicle, Sphere, Q) && H.ImpactNormal.Z <= SolZ)
			{
				Place = FMath::Lerp(SAvant, K.SM, H.Time);
				// une voiture qui avance devant lui n'est pas un mur
				if (const AActor* A = H.GetActor())
				{
					Place += static_cast<float>(FMath::Max(0.0, FVector::DotProduct(A->GetVelocity(), (P - Avant).GetSafeNormal()))) / 100.f * 1.5f;
				}
				Place = FMath::Min(Place, Bout);
				break;
			}
			Avant = P;
			SAvant = K.SM;
		}
		if (!bRoute)
		{
			continue;
		}
		if (FMath::Abs(D - Volant.DecalageSuiviM) < EcartActuel)
		{
			EcartActuel = FMath::Abs(D - Volant.DecalageSuiviM);
			LibreActuel = Place;
		}
		const float Prix = FMath::Abs(D) * PrixEcart + FMath::Abs(D - Volant.DecalageM) * PrixChange + (1.f - Place / Bout) * PrixBouche;
		if (Prix < MeilleurPrix)
		{
			MeilleurPrix = Prix;
			Choisi = D;
			Libre = Place;
		}
		if (D == 0.f && Volant.DecalageM == 0.f && FMath::Abs(Volant.DecalageSuiviM) < 0.3f && Place >= Bout)
		{
			break; // rien devant : inutile d'essayer les autres
		}
	}
	Volant.DecalageM = Choisi;
	Volant.LibreM = Libre;
	if (Libre < Bout - 0.5f)
	{
		Volant.VitesseObstacleKmh = FMath::Max(VitesseMinKmh, FMath::Sqrt(2.f * FreinageObstacle * FMath::Max(Libre - V->GetDemiLongueurCm() / 100.f - MargeObstacleM, 0.f)) * 3.6f);
	}
	if (LibreActuel < Bout - 0.5f && FMath::Abs(Choisi - Volant.DecalageSuiviM) > 0.3f)
	{
		// il change de trajectoire : pas plus vite que ce qui lui laisse le temps d'avoir fini avant l'obstacle
		const float TempsS = FMath::Abs(Choisi - Volant.DecalageSuiviM) / EcartMS + 0.4f;
		Volant.VitesseObstacleKmh = FMath::Clamp((LibreActuel - V->GetDemiLongueurCm() / 100.f) / TempsS * 3.6f, 15.f, Volant.VitesseObstacleKmh);
	}
}

// ============================================================================================================
// Descendu : reprendre sa voiture
// ============================================================================================================

bool AHotPointPolicierIA::RejoindreVoiture(float DeltaS)
{
	using namespace HotPointVolantForme;
	AHotPointVoiture* V = MaVoiture.Get();
	APawn* Moi = GetPawn();
	const auto Laisser = [this]
	{
		if (bRejoint)
		{
			bRejoint = false;
			StopMovement();
			DefinirCourse(false);
			PauseRestanteS = 0.f;
		}
		return false;
	};
	if (!V || !Moi)
	{
		return Laisser();
	}
	const double T = GetWorld()->GetTimeSeconds();
	const double D = FVector::Dist2D(V->GetActorLocation(), Moi->GetActorLocation());
	if (V->GetController() || V->EstMoteurCasse() || V->EstFermeeA(Moi) || HotPointActeur::Neutralise(Moi))
	{
		MaVoiture.Reset(); // prise, cassée, saisie : elle n'est plus à lui
		return Laisser();
	}
	if (D > Ligne.voiture_remonter_m * 100.0)
	{
		return Laisser();
	}
	const APawn* C = Cast<APawn>(Cible.Get());
	const bool bSuit = C && (Etat == EHotPointEtatPolicier::Reperage || Etat == EHotPointEtatPolicier::Vu);
	const AHotPointVoiture* VC = Cast<AHotPointVoiture>(C);
	const bool bRepart = bSuit ? (VC && VC->GetVitesseSolKmh() > RepartKmh) : (T - FMath::Max(VuLe, DescenduLe) > SansVoirS && !bCherche);
	if (!bRepart && !(bRejoint && VC))
	{
		return Laisser();
	}
	if (!bRejoint)
	{
		bRejoint = true;
		RejointLe = T;
		SuivreS = 0.f;
		StopMovement();
	}
	if (D < PortiereCm)
	{
		if (!MonterEnVoiture(V))
		{
			MaVoiture.Reset();
			return Laisser();
		}
		UE_LOG(LogHotPoint, Display, TEXT("08.15 : %s reprend sa voiture"), *GetName());
		return true;
	}
	if (T - RejointLe > RejoindreS)
	{
		MaVoiture.Reset(); // pas de chemin à pied jusqu'à elle
		return Laisser();
	}
	DefinirCourse(true);
	SuivreS -= DeltaS;
	SuivreA(V, 60.f);
	return true;
}
