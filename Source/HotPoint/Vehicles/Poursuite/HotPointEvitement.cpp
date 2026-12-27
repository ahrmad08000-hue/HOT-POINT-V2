#include "Vehicles/Poursuite/HotPointEvitement.h"

#include "Circulation/HotPointCirculationSousSysteme.h"
#include "CollisionQueryParams.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Player/HotPointPersonnage.h"
#include "Vehicles/Poursuite/HotPointPiloteIA.h"
#include "Vehicles/Poursuite/HotPointTerrainVoiture.h"
#include "Vehicles/Voiture/HotPointVoiture.h"

const FHotPointCirculationReseau* HotPointVolantForme::Voies(const UObject* Contexte)
{
	const UHotPointCirculationSousSysteme* C = UHotPointCirculationSousSysteme::Get(Contexte);
	return C && C->GetReseau().EstValide() ? &C->GetReseau() : nullptr;
}

double HotPointVolantForme::Hauteur(const TArray<FVector>& Chemin, const FVector2D& P, double ParDefaut)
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

bool HotPointVolantForme::SurChaussee(const FHotPointCirculationReseau& R, const FVector& Lieu)
{
	int32 Voie = INDEX_NONE;
	float S = 0.f, D = 0.f;
	return R.Projeter(Lieu, ChausseeCm, Voie, S, D);
}

float FHotPointEvitement::PlaceDemiTour(const AHotPointVoiture& Moi, float Cote)
{
	using namespace HotPointVolantForme;
	const AHotPointVoiture* V = &Moi;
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
		if (V->GetWorld()->OverlapBlockingTestByChannel(P, Tourne, ECC_Vehicle, Caisse, Q))
		{
			return static_cast<float>(Rayon * FMath::DegreesToRadians(12.0 * (I - 1)) / 100.0);
		}
	}
	return 1000.f;
}

void FHotPointEvitement::Chercher(const AHotPointVoiture& Moi, const FHotPointPiloteIA& Pilote, const TArray<FVector>& Chemin, const AActor* Suivi, bool bTraverserSuivi)
{
	using namespace HotPointVolantForme;
	VitesseObstacleKmh = 500.f;
	DemiTourLibreM = 1000.f;
	const AHotPointVoiture* V = &Moi;
	float Cote = 1.f;
	if (Pilote.EnDemiTour(Cote))
	{
		DemiTourLibreM = PlaceDemiTour(Moi, Cote);
		DecalageM = 0.f;
		return;
	}
	const FHotPointCirculationReseau* R = Voies(V);
	{
		// le sol sous la voiture (son centre est à une demi-hauteur du sol) et celui qui vient
		const FVector Pieds = V->GetActorLocation();
		FVector2D Bientot;
		bHorsRoute = Terrain && R && (!SurChaussee(*R, Pieds) || (Pilote.PointDevant(20.f, Bientot) && !SurChaussee(*R, FVector(Bientot * 100.0, Hauteur(Chemin, Bientot * 100.0, Pieds.Z)))));
	}
	if (Pilote.GetEtat() != FHotPointPiloteIA::EEtat::Chemin)
	{
		DecalageM = 0.f; // droit sur elle : la ligne est déjà vérifiée
		return;
	}
	const FVector Ici = V->GetActorLocation();
	const float VitesseMS = FMath::Max(V->GetVitesseAvantCmS() / 100.f, 0.f);
	const float LongM = FMath::Clamp(FMath::Square(VitesseMS) / (2.f * FreinageObstacle) + VitesseMS * 0.5f + 10.f, 14.f, RegardMaxM);
	const float DebutM = FMath::Max(5.f, VitesseMS * 0.5f);
	const float PasM = FMath::Max(4.f, (LongM - DebutM) / RegardPas);

	// le chemin devant la voiture, une fois pour toutes les trajectoires : ses points, sa droite, sa hauteur
	struct FPas { FVector P; FVector2D Droite; float SM; bool bRue; };
	TArray<FPas, TInlineAllocator<12>> Pas;
	const double EcartZ = Ici.Z - Hauteur(Chemin, FVector2D(Ici), Ici.Z);
	for (float S = DebutM; S <= LongM + 0.1f; S += PasM)
	{
		FVector2D P, Apres;
		if (!Pilote.PointDevant(S, P) || !Pilote.PointDevant(S + 2.f, Apres))
		{
			break;
		}
		const FVector2D Long = (Apres - P).GetSafeNormal();
		if (Long.IsNearlyZero())
		{
			break; // le bout du chemin
		}
		P *= 100.0;
		const FVector Ou(P, Hauteur(Chemin, P, Ici.Z) + EcartZ + SphereHautCm);
		Pas.Add({ Ou, FVector2D(-Long.Y, Long.X), S, !Terrain || !R || SurChaussee(*R, Ou - FVector(0.0, 0.0, SphereHautCm)) });
	}
	if (Pas.Num() == 0)
	{
		DecalageM = 0.f;
		return;
	}

	FCollisionQueryParams Q(SCENE_QUERY_STAT(PoliceVoitureObstacle), false, V);
	Q.AddIgnoredActor(V->GetConducteur());
	if (bTraverserSuivi)
	{
		Q.AddIgnoredActor(Suivi);
	}
	// les gens (collègues, passants, joueurs) : leurs corps ne sont pas des obstacles pour une voiture, il faut les chercher
	TArray<FVector2D, TInlineAllocator<16>> Gens;
	{
		TArray<FOverlapResult> Corps;
		const FVector Milieu = Ici + V->GetActorForwardVector() * (LongM * 50.0);
		V->GetWorld()->OverlapMultiByObjectType(Corps, Milieu, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(LongM * 50.f + 500.f), Q);
		for (const FOverlapResult& O : Corps)
		{
			const ACharacter* P = Cast<ACharacter>(O.GetActor());
			if (P && P != Suivi && !P->IsHidden() && !P->GetAttachParentActor() && FMath::Abs(P->GetActorLocation().Z - Ici.Z) < 300.0)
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
			// en ville : jamais sur le trottoir ; hors des rues : là où une voiture tient
			if (D != 0.f && R && !SurChaussee(*R, P - FVector(0.0, 0.0, SphereHautCm)) && (K.bRue || !Terrain->Libre(*V->GetWorld(), P)))
			{
				bRoute = false;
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
			if (V->GetWorld()->SweepSingleByChannel(H, Avant, P, FQuat::Identity, ECC_Vehicle, Sphere, Q) && H.ImpactNormal.Z <= SolZ)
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
		if (FMath::Abs(D - DecalageSuiviM) < EcartActuel)
		{
			EcartActuel = FMath::Abs(D - DecalageSuiviM);
			LibreActuel = Place;
		}
		const float Prix = FMath::Abs(D) * PrixEcart + FMath::Abs(D - DecalageM) * PrixChange + (1.f - Place / Bout) * PrixBouche;
		if (Prix < MeilleurPrix)
		{
			MeilleurPrix = Prix;
			Choisi = D;
			Libre = Place;
		}
		if (D == 0.f && DecalageM == 0.f && FMath::Abs(DecalageSuiviM) < 0.3f && Place >= Bout)
		{
			break; // rien devant : inutile d'essayer les autres
		}
	}
	if (Libre >= Bout - 0.5f || Libre > Pas[0].SM)
	{
		// les premiers mètres avec toute sa caisse, de travers comme elle est : loin de son chemin, son aile accrochait la voiture garée que
		// la sphère, partie de son milieu, évitait
		const FVector But = Pas[0].P + FVector(Pas[0].Droite * (Choisi * 100.0), 0.0);
		const FVector Demi(V->DemiBoiteCm.X, V->DemiBoiteCm.Y + 5.f, 25.f);
		FHitResult H;
		if (V->GetWorld()->SweepSingleByChannel(H, Nez, But, V->GetActorQuat(), ECC_Vehicle, FCollisionShape::MakeBox(Demi), Q) && H.ImpactNormal.Z <= SolZ)
		{
			Libre = FMath::Min(Libre, V->GetDemiLongueurCm() / 100.f + Pas[0].SM * H.Time);
		}
	}
	DecalageM = Choisi;
	LibreM = Libre;
	if (Libre < Bout - 0.5f)
	{
		VitesseObstacleKmh = FMath::Max(VitesseMinKmh, FMath::Sqrt(2.f * FreinageObstacle * FMath::Max(Libre - V->GetDemiLongueurCm() / 100.f - MargeObstacleM, 0.f)) * 3.6f);
	}
	if (LibreActuel < Bout - 0.5f && FMath::Abs(Choisi - DecalageSuiviM) > 0.3f)
	{
		// il change de trajectoire : pas plus vite que ce qui lui laisse le temps d'avoir fini avant l'obstacle
		const float TempsS = FMath::Abs(Choisi - DecalageSuiviM) / EcartMS + 0.4f;
		VitesseObstacleKmh = FMath::Clamp((LibreActuel - V->GetDemiLongueurCm() / 100.f) / TempsS * 3.6f, 15.f, VitesseObstacleKmh);
	}
	if (FMath::Abs(Choisi) > 0.3f || FMath::Abs(DecalageSuiviM) > 0.3f || Libre < Bout - 0.5f)
	{
		float Tourne = 0.f;
		for (int32 I = 1; I < Pas.Num() && Pas[I].SM <= VirageM; ++I)
		{
			Tourne += FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(static_cast<float>(FVector2D::DotProduct(Pas[I - 1].Droite, Pas[I].Droite)), -1.f, 1.f)));
		}
		if (Tourne > VirageDeg)
		{
			VitesseObstacleKmh = FMath::Min(VitesseObstacleKmh, VirageKmh);
		}
	}
}
