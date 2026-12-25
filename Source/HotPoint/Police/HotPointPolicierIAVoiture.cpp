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
	/** Une décision toutes les 0,25 s */
	constexpr double DecisionS = 0.25;
	/** Il ne descend qu'en dessous [km/h] ; après cela sans place libre à côté, il descend quand même [s] */
	constexpr float ArretKmh = 5.f;
	constexpr double DescenteForceeS = 4.0;
	/** Le recherché est vraiment à pied : depuis ce temps, et à cette distance de sa voiture (sinon il remonte aussitôt) [s, cm] */
	constexpr double APiedS = 1.5;
	constexpr double APiedSurS = 4.0;
	constexpr double LoinDeSaVoitureCm = 500.0;
	/** Fouiller la zone : au moins ce rayon [cm] ; un point au plus pendant ce temps [s] */
	constexpr float PatrouilleRayonCm = 6000.f;
	constexpr double PatrouilleS = 25.0;
	/** Reprendre sa voiture : après ce temps à pied sans voir personne [s] ; il y renonce après [s] ; il ouvre la portière à [cm] */
	constexpr double SansVoirS = 3.0;
	constexpr double RejoindreS = 12.0;
	constexpr float PortiereCm = 320.f;
	/** Le recherché repart : sa voiture dépasse cette vitesse [km/h] */
	constexpr float RepartKmh = 15.f;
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
		Volant.Evitement = T + FHotPointEvitement::PasS;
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
	if (T - Volant.LigneLe < FHotPointEvitement::PasS && T >= Volant.LigneLe)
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

void AHotPointPolicierIA::EviterObstacles()
{
	const AHotPointVoiture* V = GetVoiture();
	if (V)
	{
		// (le recherché qu'il poursuit n'est pas un obstacle)
		Volant.Chercher(*V, Volant.Pilote, Volant.Chemin.Points, Cible.Get(), Volant.Conduite == EHotPointConduitePolice::Poursuite);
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
