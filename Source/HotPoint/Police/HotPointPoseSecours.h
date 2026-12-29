// Secours de rue. Calcul local après le montage de relevage, dans le repère de Manny (+Y devant).
// Même construction que Tools/arrestation/pose_menotte.py. Aucun accès aux acteurs sur le fil d'animation.
#pragma once

#include "CoreMinimal.h"
#include "BonePose.h"

namespace HotPointPoseSecours
{
	// Position du coude sur le cercle d'intersection des deux segments. Aucune mise à l'échelle.
	inline FVector Coude(FVector Epaule, FVector Main, double Bras, double AvantBras, FVector Pole)
	{
		const FVector Axe = (Main - Epaule).GetSafeNormal();
		const double D = FMath::Clamp((Main - Epaule).Size(), FMath::Abs(Bras - AvantBras) + .1, Bras + AvantBras - .1);
		const double X = (Bras * Bras + D * D - AvantBras * AvantBras) / (2. * D);
		const FVector Plis = (Pole - Axe * FVector::DotProduct(Axe, Pole)).GetSafeNormal();
		return Epaule + Axe * X + Plis * FMath::Sqrt(FMath::Max(0., Bras * Bras - X * X));
	}

	inline void Appliquer(FCompactPose& Pose, const FVector& Contact, float Poids, float Temps)
	{
		using I = FCompactPoseBoneIndex;
		const FBoneContainer& Os = Pose.GetBoneContainer();
		const FReferenceSkeleton& Ref = Os.GetReferenceSkeleton();
		auto Index = [&](FName Nom)
		{
			const int32 N = Ref.FindBoneIndex(Nom);
			return N == INDEX_NONE ? I(INDEX_NONE) : Os.MakeCompactPoseIndex(FMeshPoseBoneIndex(N));
		};
		const I Bassin = Index(TEXT("pelvis")), Dos = Index(TEXT("spine_01")), Cou = Index(TEXT("neck_01"));
		struct FCote { I Cuisse, Genou, Pied, Pointe, Bras, Coude, Main, Doigt; };
		const FCote Cotes[] = {
			{Index(TEXT("thigh_l")),Index(TEXT("calf_l")),Index(TEXT("foot_l")),Index(TEXT("ball_l")),Index(TEXT("upperarm_l")),Index(TEXT("lowerarm_l")),Index(TEXT("hand_l")),Index(TEXT("middle_01_l"))},
			{Index(TEXT("thigh_r")),Index(TEXT("calf_r")),Index(TEXT("foot_r")),Index(TEXT("ball_r")),Index(TEXT("upperarm_r")),Index(TEXT("lowerarm_r")),Index(TEXT("hand_r")),Index(TEXT("middle_01_r"))}
		};
		// Si le niveau de détail ne conserve pas les membres, garder le montage de base.
		if (!Bassin.IsValid() || !Dos.IsValid() || !Cou.IsValid()) { return; }
		for (const FCote& C : Cotes)
		{
			if (!C.Cuisse.IsValid() || !C.Genou.IsValid() || !C.Pied.IsValid() || !C.Bras.IsValid() || !C.Coude.IsValid() || !C.Main.IsValid()) { return; }
		}

		FCompactPose But;
		But.SetBoneContainer(&Os);
		But.ResetToRefPose();
		auto Monde = [&](I N)
		{
			FTransform T = But[N];
			for (I Parent = Os.GetParentBoneIndex(N); Parent.IsValid(); Parent = Os.GetParentBoneIndex(Parent)) { T *= But[Parent]; }
			return T;
		};
		auto Point = [&](I N) { return Monde(N).GetLocation(); };
		auto Tourner = [&](I N, const FQuat& Q)
		{
			const FQuat Repere = Monde(Os.GetParentBoneIndex(N)).GetRotation();
			But[N].SetRotation((Repere.Inverse() * Q * Repere * But[N].GetRotation()).GetNormalized());
		};
		auto Orienter = [&](I N, I Enfant, const FVector& Direction)
		{
			Tourner(N, FQuat::FindBetweenNormals((Point(Enfant) - Point(N)).GetSafeNormal(), Direction.GetSafeNormal()));
		};
		auto Fondre = [&](I N) { Pose[N].BlendWith(But[N], Poids); };

		const double Souffle = FMath::Sin(Temps * 3.6f);
		const double Avance = FMath::Clamp(Contact.Y - 62., -3., 25.);
		const double HancheZ = 9. + (Point(Cotes[0].Genou) - Point(Cotes[0].Cuisse)).Size() * .96;
		But[Bassin].SetTranslation(FVector(0., Avance, HancheZ + Point(Bassin).Z - Point(Cotes[0].Cuisse).Z));
		Tourner(Dos, FQuat(FVector::ForwardVector, FMath::DegreesToRadians(-62. + 1.5 * Souffle)));
		Tourner(Cou, FQuat(FVector::ForwardVector, FMath::DegreesToRadians(-12.)));
		Fondre(Bassin);
		Fondre(Dos);
		Fondre(Cou);
		for (FName Nom : { FName(TEXT("spine_02")), FName(TEXT("spine_03")), FName(TEXT("spine_04")), FName(TEXT("spine_05")), FName(TEXT("clavicle_l")), FName(TEXT("clavicle_r")) })
		{
			const I N = Index(Nom);
			if (N.IsValid()) { Fondre(N); }
		}
		for (int32 K = 0; K < 2; ++K)
		{
			const FCote& C = Cotes[K];
			const double S = K == 0 ? 1. : -1.;
			Orienter(C.Cuisse, C.Genou, FVector(S * 7., 10., -40.));
			Orienter(C.Genou, C.Pied, FVector(S * 3., -42., -1.));
			if (C.Pointe.IsValid()) { Orienter(C.Pied, C.Pointe, FVector(0., -1., -.34)); }
			const FVector Epaule = Point(C.Bras);
			const FVector Main = Contact + FVector(10. * S, -3. + S * 1.6 * Souffle, 1. + S * Souffle);
			const FVector Pli = Coude(Epaule, Main, (Point(C.Coude) - Epaule).Size(), (Point(C.Main) - Point(C.Coude)).Size(), FVector(S, -.9, .1));
			Orienter(C.Bras, C.Coude, Pli - Epaule);
			Orienter(C.Coude, C.Main, Main - Point(C.Coude));
			if (C.Doigt.IsValid()) { Orienter(C.Main, C.Doigt, FVector(-S * .56, .9, -.36)); }
			Fondre(C.Cuisse); Fondre(C.Genou); Fondre(C.Pied);
			Fondre(C.Bras); Fondre(C.Coude); Fondre(C.Main);
		}
	}
}

