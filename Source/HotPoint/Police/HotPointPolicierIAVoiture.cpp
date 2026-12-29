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
	/** 27/12 : en deçà de cette distance [cm], il cherche d'abord à travers l'herbe et les places ; au-delà, les rues font l'approche */
	constexpr double ToutDroitCm = 9000.0;
	/** Jusque-là du milieu d'une voie, on est encore « dans la rue » [cm] */
	constexpr float BordCm = 700.f;
	/** Quitter la rue vaut la peine si l'on s'approche d'autant au moins [cm] */
	constexpr double GainCm = 500.0;
	/** De l'herbe, repasser par la rue n'est utile que si elle mène plus près d'autant au moins [cm] */
	constexpr double ViaRueCm = 2000.0;
	/** Descendu parce que la voiture ne passait plus : il cherche à pied au moins ce temps avant de la reprendre [s] */
	constexpr double APiedApresS = 30.0;
	/** Un chemin hors des rues, demandé du même endroit au même endroit, resert ce temps [s] */
	constexpr double MemeCheminS = 4.0;
	/** Au bout de ce qu'une voiture peut faire, devant un recherché en voiture qui ne roule presque plus : il continue à pied [km/h, s] */
	constexpr float LenteKmh = 20.f;
	constexpr double AuBoutS = 1.5;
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
	Plan.Chemin = [this](const FVector2D& Ici, const FVector2D& Nez, const FVector2D& Vers, TArray<FVector2D>& Out) { return CheminVoiture(Ici, Nez, Vers, Out); };
	Plan.LigneLibre = [this](const FVector2D& A, const FVector2D& B) { return LigneVoitureLibre(A * 100.0, B * 100.0); };
	Volant.Pilote.DefinirPlan(MoveTemp(Plan));
	UHotPointPoliceVoitures* Voitures = UHotPointPoliceVoitures::Get(this);
	Volant.Terrain = Voitures ? &Voitures->GetTerrain() : nullptr;
	Volant.Hasard.Initialize(GetUniqueID());
	Volant.bPret = true;
}

bool AHotPointPolicierIA::CheminVoiture(const FVector2D& Ici, const FVector2D& Nez, const FVector2D& Vers, TArray<FVector2D>& Out)
{
	using namespace HotPointVolantForme;
	const FHotPointCirculationReseau* R = Voies(this);
	const AHotPointVoiture* V = GetVoiture();
	const UWorld* W = GetWorld();
	if (!V || !W)
	{
		return false;
	}
	const FVector A(Ici * 100.0, V->GetActorLocation().Z);
	const FVector B(Vers * 100.0, Volant.ButZ);
	// (au bord de la rue, sur le trottoir ou une place : la rue suffit ; il ne coupe pas la ville à travers les passants)
	const auto AuBord = [R](const FVector& P)
	{
		int32 Voie = INDEX_NONE;
		float S = 0.f, D = 0.f;
		return R && R->Projeter(P, BordCm, Voie, S, D);
	};
	const bool bMoiRue = AuBord(A);
	const bool bButRue = AuBord(B);
	FHotPointCheminRoute& C = Volant.Chemin;
	const auto Rendre = [&Out, &C]
	{
		Out.Reset(C.Points.Num());
		for (const FVector& P : C.Points)
		{
			Out.Add(FVector2D(P) / 100.0);
		}
		return Out.Num() > 1;
	};
	if (!Volant.Terrain || (bMoiRue && bButRue))
	{
		return R && HotPointRoutesPolice::Chemin(*R, A, FVector(Nez, 0.0), B, C) && Rendre();
	}

	// la même question du même endroit : la même réponse pendant quelques secondes (chercher sans fin un passage qui n'existe pas coûtait
	// plus d'une milliseconde par image)
	const double T = W->GetTimeSeconds();
	if (T < Volant.MemeCheminJusqua && FVector::Dist2D(A, Volant.CheminDe) < 200.0 && FVector::Dist2D(B, Volant.CheminVers) < 300.0 && C.Points.Num() > 1)
	{
		return Rendre();
	}
	Volant.CheminDe = A;
	Volant.CheminVers = B;
	Volant.MemeCheminJusqua = T + MemeCheminS;

	// ---- tout près : à travers ce qui les sépare, si une voiture passe jusqu'au bout ----
	TArray<FVector> Droit;
	float Reste = 0.f;
	const bool bPres = FVector::Dist2D(A, B) < ToutDroitCm;
	const bool bDroit = bPres && Volant.Terrain->Chemin(*W, A, B, Droit, Reste);
	if (bDroit && Droit.Num() > 1)
	{
		C.Vider();
		C.Points = MoveTemp(Droit);
		return Rendre();
	}

	// ---- sinon : rejoindre la rue la plus proche, la suivre, et la quitter au plus près de lui ----
	TArray<FVector> Points;
	FVector Depart = A;
	FVector Cap(Nez, 0.0);
	if (R && !bMoiRue)
	{
		FVector Rue;
		float Loin = 0.f, Manque = 0.f;
		TArray<FVector> Sortie;
		if (HotPointRoutesPolice::PlusProche(*R, A, Rue, Loin) && Volant.Terrain->Chemin(*W, A, Rue, Sortie, Manque) && Sortie.Num() > 1)
		{
			Points = MoveTemp(Sortie);
			Cap = (Points.Last() - Points[Points.Num() - 2]).GetSafeNormal2D();
			Depart = Rue;
		}
	}
	FHotPointCheminRoute Route;
	const bool bRoute = R && HotPointRoutesPolice::Chemin(*R, Depart, Cap, B, Route) && Route.Points.Num() > 1;
	if (bRoute)
	{
		Points.Append(Route.Points);
	}
	double ResteRue = Points.Num() > 1 ? FVector::Dist2D(Points.Last(), B) : TNumericLimits<double>::Max();
	if (!bButRue && bRoute)
	{
		TArray<FVector> Fin;
		float Manque = 0.f;
		Volant.Terrain->Chemin(*W, Points.Last(), B, Fin, Manque);
		if (Fin.Num() > 1 && Manque < ResteRue - GainCm)
		{
			Points.Append(&Fin[1], Fin.Num() - 1);
			ResteRue = Manque;
		}
	}
	// déjà dans l'herbe, tout près de lui, sans passage (forêt) : aussi près que possible d'ici, sauf si la rue mène bien plus près. Sans cela
	// il retournait à la rue, revenait par le même endroit, et tournait en rond (27/12, colline)
	if (bPres && !bMoiRue && ResteRue > Reste - ViaRueCm)
	{
		Points = MoveTemp(Droit);
		if (Points.Num() < 2)
		{
			Points = { A, A + FVector(Nez, 0.0) * 100.0 }; // il y est : il s'arrête
		}
	}
	else if (Points.Num() < 2)
	{
		Points = MoveTemp(Droit); // aucune rue : aussi près que le terrain le permet
	}
	C.Vider();
	C.Points = MoveTemp(Points);
	return Rendre();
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
	if (!P || Cible.IsExplicitlyNull() || P == Cible.Get())
	{
		return;
	}
	float Distance = 0.f;
	if (!EstUneCible(P) || !FHotPointVolantPolice::ReconnaitChangement(PeutVoir(P, Distance), FVector::Dist(P->GetActorLocation(), DernierLieu))) { return; }
	VoitureQuittee = Cast<AHotPointVoiture>(Cible.Get());
	Cible = P;
	CibleAPiedLe = P->IsA<AHotPointVoiture>() ? -1.0 : GetWorld()->GetTimeSeconds();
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
	const bool bSuit = C && (bCibleVisible || FHotPointVolantPolice::GardePiste(T - VuLe, Ligne.voiture_memoire_s)) && (Etat == EHotPointEtatPolicier::Reperage || Etat == EHotPointEtatPolicier::Vu);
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
		// 27/12 : arrêté là où sa voiture ne passe plus, et lui presque à l'arrêt plus loin : il y va à pied, au lieu de tourner autour
		const bool bAuBout = Volant.Conduite == EHotPointConduitePolice::Poursuite && Volant.Pilote.GetEtat() == FHotPointPiloteIA::EEtat::Arret
			&& V->GetVitesseSolKmh() < ArretKmh && DerniereVitesse.Size2D() * 0.036 < LenteKmh;
		Volant.AuBoutLe = bAuBout ? (Volant.AuBoutLe < 0.0 ? T : Volant.AuBoutLe) : -1.0;
		N = bAuBout && T - Volant.AuBoutLe > AuBoutS ? EHotPointConduitePolice::Descente : EHotPointConduitePolice::Poursuite;
	}
	else if (bSuit)
	{
		// à pied : assez près (ou au bout de la rue la plus proche de lui), et pas en train de remonter dans sa voiture : il descend
		const double APied = CibleAPiedLe >= 0.0 ? T - CibleAPiedLe : 0.0;
		const bool bLoinDeLaSienne = !VoitureQuittee.IsValid() || (bCibleVisible && FVector::Dist2D(DernierLieu, VoitureQuittee->GetActorLocation()) > LoinDeSaVoitureCm);
		const bool bPres = FVector::Dist2D(Ici, DernierLieu) < Ligne.voiture_descente_m * 100.0;
		const bool bAuBout = Volant.Conduite == EHotPointConduitePolice::VersPieton && Volant.Pilote.GetEtat() == FHotPointPiloteIA::EEtat::Arret && V->GetVitesseSolKmh() < ArretKmh;
		N = APied >= APiedS && (bLoinDeLaSienne || APied > APiedSurS) && (bPres || bAuBout) ? EHotPointConduitePolice::Descente : EHotPointConduitePolice::VersPieton;
	}
	else if (FHotPointVolantPolice::GardePiste(T - VuLe, Ligne.voiture_memoire_s))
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
			// 27/12 : une zone dans un parc se fouille aussi dans le parc (avant : il en faisait le tour par les rues, sans fin)
			bool bParc = false;
			if (Volant.Terrain && !SurChaussee(*R, ZoneCentre) && Volant.Hasard.FRand() < 0.6f)
			{
				for (int32 I = 0; I < 8 && !bParc; ++I)
				{
					const float Angle = Volant.Hasard.FRand() * UE_TWO_PI;
					const FVector P = ZoneCentre + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0) * (FMath::Sqrt(Volant.Hasard.FRand()) * FMath::Max(ZoneRayonCm, 2000.f));
					float Sol = 0.f;
					if (FVector::Dist2D(P, Ici) > 2500.0 && !SurChaussee(*R, P) && Volant.Terrain->Libre(*GetWorld(), P, &Sol))
					{
						bParc = true;
						Volant.bBut = true;
						Volant.But = FVector(P.X, P.Y, Sol);
					}
				}
			}
			for (int32 I = 0; I < 6 && !bParc; ++I)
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
	// 27/12 : il va quelque part (zone, bruit, piste) et sa voiture ne passe plus : il descend et continue à pied
	// (en patrouille : d'abord un autre endroit de la zone ; au troisième inaccessible, à pied)
	if (N == EHotPointConduitePolice::Patrouille && Volant.Conduite == N && Volant.Pilote.GetEtat() == FHotPointPiloteIA::EEtat::Arret && V->GetVitesseSolKmh() < ArretKmh
		&& FVector::Dist2D(Ici, Volant.But) > 1500.0)
	{
		Volant.AuBoutLe = Volant.AuBoutLe < 0.0 ? T : Volant.AuBoutLe;
		if (T - Volant.AuBoutLe > AuBoutS)
		{
			Volant.AuBoutLe = -1.0;
			Volant.bBut = false;
			if (++Volant.ButsRates >= 3)
			{
				Volant.ButsRates = 0;
				N = EHotPointConduitePolice::Descente;
				APiedJusqua = T + APiedApresS;
			}
		}
	}
	else if (N == EHotPointConduitePolice::Patrouille)
	{
		Volant.AuBoutLe = -1.0;
		Volant.ButsRates = V->GetVitesseSolKmh() > 25.f ? 0 : Volant.ButsRates;
	}
	else if (N == Volant.Conduite && (N == EHotPointConduitePolice::VersZone || N == EHotPointConduitePolice::VersBruit || N == EHotPointConduitePolice::Piste))
	{
		const FVector Vers = N == EHotPointConduitePolice::VersZone ? ZoneCentre : N == EHotPointConduitePolice::VersBruit ? BruitLieu : DernierLieu;
		const bool bAuBout = Volant.Pilote.GetEtat() == FHotPointPiloteIA::EEtat::Arret && V->GetVitesseSolKmh() < ArretKmh && FVector::Dist2D(Ici, Vers) > Ligne.voiture_descente_m * 100.0;
		Volant.AuBoutLe = bAuBout ? (Volant.AuBoutLe < 0.0 ? T : Volant.AuBoutLe) : -1.0;
		if (bAuBout && T - Volant.AuBoutLe > AuBoutS)
		{
			N = EHotPointConduitePolice::Descente;
			APiedJusqua = T + APiedApresS;
		}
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
	// 27/12 : touché au volant (une balle par la vitre) et à terre : il ne conduit plus, son corps est dehors
	if (HotPointActeur::Neutralise(V->GetConducteur()))
	{
		DescendreDeVoiture(true);
		OublierVoiture();
		return;
	}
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
	if (Volant.bHorsRoute)
	{
		Vue.VitesseMaxKmh = FMath::Min(Vue.VitesseMaxKmh, Ligne.voiture_terrain_kmh);
	}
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
	const double ZB = C ? (bCibleVisible ? C->GetActorLocation().Z : DernierLieu.Z) : ZA;
	const double Long = FVector2D::Distance(A, B);
	// d'une rue à l'autre : toujours sur la chaussée, sinon il couperait par les trottoirs ; l'un des deux hors des rues (27/12) : là où une
	// voiture passe
	const FHotPointCirculationReseau* R = Voies(this);
	if (R && Volant.Terrain && (!SurChaussee(*R, FVector(A, ZA)) || !SurChaussee(*R, FVector(B, ZB))))
	{
		if (!Volant.Terrain->LigneLibre(*GetWorld(), FVector(A, ZA), FVector(B, ZB)))
		{
			return false;
		}
	}
	else if (R)
	{
		for (double S = 400.0; S < Long - 300.0; S += 400.0)
		{
			const FVector2D P = FMath::Lerp(A, B, S / Long);
			if (!SurChaussee(*R, FVector(P, FMath::Lerp(ZA, ZB, S / Long))))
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
	const AHotPointVoiture* VC = bCibleVisible ? Cast<AHotPointVoiture>(C) : nullptr;
	const bool bRepart = bSuit ? (VC && VC->GetVitesseSolKmh() > RepartKmh) : (T - FMath::Max(VuLe, DescenduLe) > SansVoirS && !bCherche && T > APiedJusqua);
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
