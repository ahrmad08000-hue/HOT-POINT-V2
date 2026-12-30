// Livrées de Ville-Neuve. Les panneaux découpés hors jeu restent solidaires de leur tôle.
#pragma once
#include "ProceduralMeshComponent.h"
#include "Misc/FileHelper.h"
#include "Serialization/MemoryReader.h"

namespace HotPointLivrees
{
	// Format VNL1, petits entiers en ordre faible d'abord, voir Tools/voitures_3d/livrees.py.
	// Lecture sur le fil de jeu uniquement. Un fichier par voiture, chargé au premier montage.
	struct FPanneau
	{
		FName Nom;
		FProcMeshSection Section;
	};
	inline bool Lire(FName Modele, TArray<FPanneau>& Sortie)
	{
		TArray<uint8> Octets;
		if (!FFileHelper::LoadFileToArray(Octets, *(FPaths::ProjectDir() / TEXT("Data/Livrees") / (Modele.ToString()+TEXT(".vnl")))))
			return false;
		FMemoryReader Flux(Octets);
		uint32 Version = 0;
		uint8 Nombre = 0;
		Flux << Version << Nombre;
		if (Version != 0x314C4E56 || Nombre < 1 || Nombre > 12) return false;
		for (int32 I=0; I<Nombre; ++I)
		{
			ANSICHAR Nom[16]{};
			uint16 Sommets = 0;
			uint32 Indices = 0;
			Flux.Serialize(Nom, 15);
			Flux << Sommets << Indices;
			if (Flux.IsError() || Sommets < 3 || Indices < 3 || Indices%3 || Indices > 150000 ||
				Flux.TotalSize()-Flux.Tell() < 12*Sommets+2*Indices) return false;
			auto& P = Sortie.AddDefaulted_GetRef();
			P.Nom = FName(ANSI_TO_TCHAR(Nom));
			auto& S = P.Section;
			S.bEnableCollision = false;
			S.ProcVertexBuffer.SetNum(Sommets);
			for (FProcMeshVertex& V : S.ProcVertexBuffer)
			{
				int16 X,Y,Z;
				int8 NX,NY,NZ;
				uint8 R,G,B;
				Flux << X << Y << Z << NX << NY << NZ << R << G << B;
				V.Position = FVector(X,Y,Z) / 100.;
				V.Normal = FVector(NX,NY,NZ).GetSafeNormal();
				const FVector Axe = FMath::Abs(V.Normal.X) < .95 ? FVector::ForwardVector : FVector::RightVector;
				V.Tangent = FProcMeshTangent((Axe - V.Normal * (V.Normal | Axe)).GetSafeNormal(), false);
				V.Color = FColor(R,G,B);
				S.SectionLocalBox += V.Position;
			}
			S.ProcIndexBuffer.Reserve(Indices);
			for (uint32 J=0; J<Indices; ++J)
			{
				uint16 Index;
				Flux << Index;
				if (Index >= Sommets) return false;
				S.ProcIndexBuffer.Add(Index);
			}
		}
		return !Flux.IsError() && Flux.AtEnd();
	}

	inline const TArray<FPanneau>& Panneaux(FName Modele)
	{
		check(IsInGameThread());
		static TMap<FName,TArray<FPanneau>> Cache;
		if (const auto* Trouve = Cache.Find(Modele)) return *Trouve;
		auto& Ajout = Cache.Add(Modele);
		if (!Lire(Modele, Ajout))
		{
			Ajout.Reset();
			UE_LOG(LogTemp, Warning, TEXT("Livrée absente ou invalide pour %s"), *Modele.ToString());
		}
		return Ajout;
	}
}
