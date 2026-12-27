// Ce qu'une balle traverse : voir HotPointBalleVitres.h

#include "Weapons/HotPointBalleVitres.h"

#include "Circulation/HotPointVoitureCirculation.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "Materials/MaterialInterface.h"
#include "Player/HotPointJoueurPack.h"
#include "Police/HotPointPolice.h"
#include "Police/HotPointPolicierIA.h"
#include "Vehicles/Habillage/HotPointGestesVoiture.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "VilleNeuve/CasseVitres.h"
#include "Weapons/HotPointCibleBalle.h"
#include "Weapons/HotPointSante.h"

namespace HotPointBalleForme
{
	/** Vitres et voitures traversées au plus par une balle */
	constexpr int32 TraverseesMax = 8;
	/** Derrière une plaque de verre, la balle repart de là [cm] */
	constexpr double ApresVitreCm = 8.0;
	/** Plus épais que cela, ce n'est pas une vitre [cm] */
	constexpr double EpaisseurVitreCm = 25.0;
	/** Le haut du corps assis, au-dessus du siège [cm] ; jamais plus bas que la portière (au-dessus du sol) ; son rayon, celui de la tête */
	constexpr double PoitrineCm = 38.0;
	constexpr double TeteCm = 74.0;
	constexpr double PortiereCm = 88.0;
	constexpr double RayonCorps = 20.0;
	constexpr double RayonTete = 13.0;
	/** Une balle plus verticale que cela passe par le toit : il l'arrête */
	constexpr double ToitZ = 0.75;
	/** Le chauffeur d'une voiture de la circulation : devant le milieu, à gauche (parts de la demi-longueur et de la demi-largeur) */
	const FVector2D PlaceChauffeur(0.05, -0.4);

	/** Le sol, le milieu et la taille d'une voiture touchée dont la collision monte jusqu'au toit : la circulation, ou une voiture garée du décor */
	bool Boite(const FHitResult& H, FTransform& T, FBox& B, bool& bConduite)
	{
		bConduite = false;
		if (const AHotPointVoitureCirculation* C = Cast<AHotPointVoitureCirculation>(H.GetActor()))
		{
			T = FTransform(C->GetActorQuat(), C->GetActorLocation());
			B = FBox(-FVector(C->GetDemiCaisse()), FVector(C->GetDemiCaisse()));
			bConduite = true;
			return true;
		}
		const UStaticMeshComponent* M = Cast<UStaticMeshComponent>(H.GetComponent());
		if (!M || !M->GetStaticMesh() || !M->GetStaticMesh()->GetName().StartsWith(TEXT("SM_VN_Voiture_")))
		{
			return false;
		}
		T = M->GetComponentTransform();
		if (const UInstancedStaticMeshComponent* I = Cast<UInstancedStaticMeshComponent>(M))
		{
			if (!I->GetInstanceTransform(H.Item, T, true))
			{
				return false;
			}
		}
		B = M->GetStaticMesh()->GetBoundingBox();
		return true;
	}
}

bool FHotPointBalle::EstVitre(const FHitResult& Touche)
{
	if (Cast<AHotPointCasseVitres>(Touche.GetActor()))
	{
		return true;
	}
	const UStaticMeshComponent* M = Cast<UStaticMeshComponent>(Touche.GetComponent());
	const UMaterialInterface* Matiere = M ? M->GetMaterial(0) : nullptr;
	if (!Matiere || M->GetNumMaterials() > 1)
	{
		return false; // un morceau de façade avec du verre dedans n'est pas une vitre
	}
	// une plaque, jamais un volume (un immeuble peint en verre n'est pas une vitre)
	FVector Taille = M->GetStaticMesh() ? M->GetStaticMesh()->GetBoundingBox().GetSize() : FVector::OneVector * 1000.0;
	FTransform T = M->GetComponentTransform();
	if (const UInstancedStaticMeshComponent* I = Cast<UInstancedStaticMeshComponent>(M))
	{
		I->GetInstanceTransform(Touche.Item, T, true);
	}
	Taille *= T.GetScale3D().GetAbs();
	if (Taille.GetMin() > HotPointBalleForme::EpaisseurVitreCm)
	{
		return false;
	}
	const FString Nom = Matiere->GetName();
	return Nom.Contains(TEXT("Glass")) || Nom.Contains(TEXT("Vitre")) || Nom.Contains(TEXT("Verre"));
}

bool FHotPointBalle::Trace(const UWorld& Monde, const FVector& A, const FVector& B, const FCollisionQueryParams& Requete, FHitResult& Arret, FVitres* Vitres)
{
	using namespace HotPointBalleForme;
	const FVector Dir = (B - A).GetSafeNormal();
	const double Long = FVector::Dist(A, B);
	FCollisionQueryParams Q(Requete);
	double Parti = 0.0;
	for (int32 I = 0; I <= TraverseesMax && Parti < Long; ++I)
	{
		FHitResult H;
		if (!Monde.LineTraceSingleByChannel(H, A + Dir * Parti, B, ECC_Visibility, Q))
		{
			return false;
		}
		// les distances se comptent depuis A
		H.Distance += static_cast<float>(Parti);
		H.TraceStart = A;
		H.Time = Long > 0.0 ? static_cast<float>(H.Distance / Long) : 0.f;
		Arret = H;
		if (I == TraverseesMax)
		{
			return true;
		}
		if (EstVitre(H))
		{
			if (Vitres && !H.bStartPenetrating)
			{
				Vitres->Add(H);
			}
			if (Cast<UInstancedStaticMeshComponent>(H.GetComponent()))
			{
				Parti = H.Distance + ApresVitreCm; // toutes les vitres de la ville sont dans le même composant
			}
			else
			{
				Q.AddIgnoredComponent(H.GetComponent());
				Parti = H.Distance;
			}
			continue;
		}
		FTransform T;
		FBox Caisse;
		bool bConduite = false;
		if (!Boite(H, T, Caisse, bConduite) || FMath::Abs(Dir.Z) > ToitZ)
		{
			return true;
		}
		const double Ceinture = FMath::Lerp(Caisse.Min.Z, Caisse.Max.Z, PartCeinture);
		const FVector Entree = T.InverseTransformPosition(H.ImpactPoint);
		if (Entree.Z < Ceinture || H.bStartPenetrating)
		{
			return true; // la tôle
		}
		// dans l'habitacle : jusqu'où, avant de ressortir par une vitre ou de finir dans la tôle, un siège ou le plancher
		const FVector DirL = T.InverseTransformVectorNoScale(Dir);
		double Sortie = Long - H.Distance;
		for (int32 Axe = 0; Axe < 3; ++Axe)
		{
			if (FMath::Abs(DirL[Axe]) > UE_KINDA_SMALL_NUMBER)
			{
				const double Bord = DirL[Axe] > 0.0 ? Caisse.Max[Axe] : (Axe == 2 ? Ceinture : Caisse.Min[Axe]);
				Sortie = FMath::Min(Sortie, FMath::Max(0.0, (Bord - Entree[Axe]) / DirL[Axe]));
			}
		}
		if (bConduite)
		{
			// le chauffeur : la tête et les épaules, au-dessus de la ceinture ; la balle s'arrête sur lui (AHotPointVoitureCirculation::RecevoirBalle)
			const FVector Demi = Caisse.GetExtent();
			const FVector Bas(PlaceChauffeur.X * Demi.X, PlaceChauffeur.Y * Demi.Y, Ceinture);
			const FVector Haut(Bas.X, Bas.Y, Caisse.Max.Z - 22.0);
			FVector SurBalle, SurCorps;
			FMath::SegmentDistToSegmentSafe(Entree, Entree + DirL * Sortie, Bas, Haut, SurBalle, SurCorps);
			if (FVector::Dist(SurBalle, SurCorps) < RayonCorps)
			{
				Arret.ImpactPoint = Arret.Location = T.TransformPosition(SurBalle);
				Arret.Distance += static_cast<float>(FVector::Dist(Entree, SurBalle));
				Arret.Item = Chauffeur;
				return true;
			}
		}
		const FVector Fin = Entree + DirL * Sortie;
		if (Fin.Z <= Ceinture + 0.5 || Fin.Z >= Caisse.Max.Z - 0.5)
		{
			Arret.ImpactPoint = Arret.Location = T.TransformPosition(Fin);
			Arret.Distance += static_cast<float>(Sortie);
			return true;
		}
		Parti = H.Distance + Sortie + 1.0;
	}
	return false;
}

void FHotPointBalle::ListerAssis(const UWorld& Monde, const AActor* Tireur, TArray<FAssis>& Out)
{
	using namespace HotPointBalleForme;
	for (TActorIterator<ACharacter> It(&Monde); It; ++It)
	{
		AHotPointVoiture* V = Cast<AHotPointVoiture>(It->GetAttachParentActor());
		if (!V || *It == Tireur || (Tireur && Tireur->GetAttachParentActor() == V))
		{
			continue;
		}
		const UHotPointSante* Sante = It->FindComponentByClass<UHotPointSante>();
		if (Sante && (Sante->EstATerre() || Sante->EstMort()))
		{
			continue;
		}
		FVector VersInterieur;
		float SolZ = 0.f;
		bool bDroite = false;
		FVector Siege = HotPointGestesVoiture::SiegeConducteur(V, VersInterieur, SolZ, bDroite);
		if (const UHotPointConduitePack* C = UHotPointConduitePack::De(*It); C && C->EstPassager())
		{
			Siege -= V->GetActorForwardVector() * 85.0; // à l'arrière
		}
		const FVector Haut = V->GetActorUpVector();
		// (la hauteur au-dessus du sol, selon le haut de la voiture : sur une pente, SolZ n'est vrai qu'à son milieu)
		const FVector Sol = V->GetActorTransform().TransformPosition(V->GetSolSousCentreLocal());
		const double Assise = FVector::DotProduct(Siege - Sol, Haut);
		const double Bas = FMath::Max(Assise + PoitrineCm, PortiereCm);
		FAssis A;
		A.Perso = *It;
		A.Voiture = V;
		A.Poitrine = Siege + Haut * (Bas - Assise);
		A.Tete = Siege + Haut * FMath::Max(Bas - Assise + 12.0, TeteCm);
		Out.Add(A);
	}
}

bool FHotPointBalle::ToucheAssis(const FAssis& Qui, const FVector& Recul, const FVector& A, const FVector& B, double RayonBalle, double& Distance, FVector& Point, bool& bTete)
{
	using namespace HotPointBalleForme;
	const FVector Dir = (B - A).GetSafeNormal();
	if (FMath::Abs(Dir.Z) > ToitZ)
	{
		return false;
	}
	FVector SurBalle, SurCorps;
	FMath::SegmentDistToSegmentSafe(A, B, Qui.Poitrine + Recul, Qui.Tete + Recul, SurBalle, SurCorps);
	if (FVector::Dist(SurBalle, SurCorps) > RayonCorps + RayonBalle)
	{
		return false;
	}
	Distance = FVector::DotProduct(SurBalle - A, Dir);
	Point = SurBalle;
	bTete = FMath::PointDistToSegment(Qui.Tete + Recul, A, B) <= RayonTete + RayonBalle;
	return Distance >= 0.0;
}

void FHotPointBalle::CasserVitres(const FVitres& Vitres, const FVector& A, const FVector& Fin, AActor* Tireur, float PartDeViePct)
{
	const double Long = FVector::Dist(A, Fin) + 1.0;
	for (const FHitResult& H : Vitres)
	{
		if (H.Distance <= Long && Cast<AHotPointCasseVitres>(H.GetActor()))
		{
			Cast<IHotPointCibleBalle>(H.GetActor())->RecevoirBalle(PartDeViePct, Tireur, H);
		}
	}
}

void FHotPointBalle::SignalerAssisTouche(const ACharacter* Victime, AActor* Tireur)
{
	const AHotPointVoiture* V = Victime ? Cast<AHotPointVoiture>(Victime->GetAttachParentActor()) : nullptr;
	AHotPointPolicierIA* Agent = V ? Cast<AHotPointPolicierIA>(V->GetController()) : nullptr;
	if (UHotPointPolice* Police = Agent ? UHotPointPolice::Get(V) : nullptr)
	{
		Police->SurAgentTouche(Agent, Tireur);
	}
}
