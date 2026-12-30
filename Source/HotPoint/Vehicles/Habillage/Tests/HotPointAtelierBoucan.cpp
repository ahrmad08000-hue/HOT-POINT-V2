#include "CoreMinimal.h"
#if WITH_EDITOR
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "MeshDescription.h"
#include "HAL/IConsoleManager.h"

namespace HotPointAtelier
{
	static void CorrigerBoucan()
	{
		auto* Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Vehicules/Modeles3D/Garrick_Boucan/Garrick_Boucan_UE/StaticMeshes/CAISSE.CAISSE"));
		if (!Mesh || Mesh->GetStaticMaterials().Num()!=2 ||
			Mesh->GetStaticMaterials()[1].MaterialInterface->GetName()!=TEXT("M_VoitureDetail")) return;
		FMeshDescription* D = Mesh->GetMeshDescription(0);
		if (!D) return;
		TSet<FVertexID> Selection;
		const auto Cible = [](FVector3f P)
		{
			return P.X>-180.2f && P.X<-177.8f && FMath::Abs(P.Y)>34.f && FMath::Abs(P.Y)<53.f && P.Z>16.4f && P.Z<27.3f;
		};
		for (FTriangleID T : D->Triangles().GetElementIDs())
			if (D->GetTrianglePolygonGroup(T).GetValue()==1)
				for (FVertexID V : D->GetTriangleVertices(T))
					if (Cible(D->GetVertexPosition(V))) Selection.Add(V);
		// Séparer les îlots par voisinage. La traverse du châssis touche le même
		// volume de sélection mais ses sommets s'étendent jusqu'à l'essieu.
		TMap<FVertexID,TArray<FVertexID>> Voisins;
		for (FTriangleID T : D->Triangles().GetElementIDs())
			for (FVertexID U : D->GetTriangleVertices(T))
				for (FVertexID V : D->GetTriangleVertices(T))
					if (U!=V) Voisins.FindOrAdd(U).Add(V);
		TSet<FVertexID> Visites, Supports;
		for (FVertexID Graine : Selection)
		{
			if (Visites.Contains(Graine)) continue;
			TArray<FVertexID> Ilot{Graine};
			Visites.Add(Graine);
			bool bDansLogement=true;
			for (int32 I=0; I<Ilot.Num(); ++I)
			{
				const FVector3f P = D->GetVertexPosition(Ilot[I]);
				if (P.X < -187 || P.X > -171 || FMath::Abs(P.Y)<30 || FMath::Abs(P.Y)>60 || P.Z<11 || P.Z>33)
					bDansLogement=false;
				for (FVertexID V : Voisins.FindChecked(Ilot[I]))
				{
					if (Visites.Contains(V)) continue;
					Ilot.Add(V);
					Visites.Add(V);
				}
			}
			if (bDansLogement) Supports.Append(Ilot);
		}
		Selection=MoveTemp(Supports);
		UE_LOG(LogTemp,Warning,TEXT("TC1 BOUCAN Selection=%d"),Selection.Num());
		if (Selection.Num()<100 || Selection.Num()>2400) return;
		for (FTriangleID T : D->Triangles().GetElementIDs())
		{
			int32 N = 0;
			for (FVertexID V : D->GetTriangleVertices(T)) N+=Selection.Contains(V)?1:0;
			if (N>0 && (N!=3 || D->GetTrianglePolygonGroup(T).GetValue()!=1))
			{
				UE_LOG(LogTemp,Error,TEXT("TC1 BOUCAN triangle partagé"));
				return;
			}
		}
		Mesh->Modify();
		auto Positions = D->GetVertexPositions();
		for (FVertexID V : Selection) Positions[V] += FVector3f(-14.f,0.f,31.f);
		Mesh->CommitMeshDescription(0);
		Mesh->Build(false);
		Mesh->MarkPackageDirty();
		UE_LOG(LogTemp,Warning,TEXT("TC1 BOUCAN prêt à enregistrer"));
	}
	static FAutoConsoleCommand Outil(TEXT("HotPoint.Atelier.RecalerBoucan"),TEXT("Recaler les anciens supports des feux de la Boucan après réimport, en mémoire."),FConsoleCommandDelegate::CreateStatic(&CorrigerBoucan));
}
#endif
