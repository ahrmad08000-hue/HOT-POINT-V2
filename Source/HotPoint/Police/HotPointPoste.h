// Habillage local du commissariat de Ville-Neuve. Repère de la cour en centimètres.
// La géométrie jouable, les accès et les dix places restent ceux de la carte.
#pragma once

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Light.h"
#include "Engine/Scene.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace HotPointPoste
{
	inline void Habiller(UWorld& Monde, const FTransform& Mur)
	{
		UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
		if (!Cube || !Base) { return; }
		FActorSpawnParameters Options;
		Options.ObjectFlags |= RF_Transient;
		AActor* Site = Monde.SpawnActor<AActor>(Options);
		if (!Site) { return; }
		Site->SetActorTickEnabled(false);
		USceneComponent* Racine = NewObject<USceneComponent>(Site);
		Site->SetRootComponent(Racine);
		Racine->SetWorldTransform(Mur);
		Racine->RegisterComponent();

		// Un lot par finition. Pas de collision, d’ombre dynamique ni d’obstacle de navigation.
		auto Finition = [&](FColor Teinte)
		{
			auto* C = NewObject<UInstancedStaticMeshComponent>(Site);
			C->SetupAttachment(Racine);
			C->SetStaticMesh(Cube);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetCanEverAffectNavigation(false);
			C->SetCastShadow(false);
			auto* M = UMaterialInstanceDynamic::Create(Base, C);
			M->SetVectorParameterValue(TEXT("Color"), FLinearColor::FromSRGBColor(Teinte));
			C->SetMaterial(0, M);
			C->SetCullDistances(7500, 9000);
			C->RegisterComponent();
			return C;
		};
		auto* Bleu = Finition(FColor(21, 44, 83));
		auto* Acier = Finition(FColor(66, 87, 108));
		auto* Blanc = Finition(FColor(234, 237, 236));
		auto* Rouge = Finition(FColor(201, 49, 56));
		auto Piece = [](UInstancedStaticMeshComponent* Lot, FVector P, FVector Taille, float Lacet)
		{
			Lot->AddInstance(FTransform(FRotator(0.f, Lacet, 0.f), P, Taille * .01));
		};
		auto Lettre = [&](const TCHAR* Libelle, FVector P, float Lacet, float Hauteur)
		{
			auto* C = NewObject<UTextRenderComponent>(Site);
			C->SetupAttachment(Racine);
			C->SetRelativeLocationAndRotation(P, FRotator(0.f, Lacet, 0.f));
			C->SetHorizontalAlignment(EHTA_Center);
			C->SetVerticalAlignment(EVRTA_TextCenter);
			C->SetWorldSize(Hauteur);
			C->SetTextRenderColor(FColor::White);
			C->SetText(FText::FromString(Libelle));
			C->SetCastShadow(false);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetCullDistance(8500.f);
			C->RegisterComponent();
		};
		// Le linteau reste au-dessus de l’ouverture de 2,40 m. Le retour indique l’accès de service.
		auto Entree = [&](FVector Centre, float Lacet, float Largeur, const TCHAR* Nom)
		{
			const FRotator R(0, Lacet, 0);
			auto P = [&](float X, float Y, float Z) { return Centre + R.RotateVector(FVector(X,Y,Z)); };
			Piece(Bleu, P(12,0,292), FVector(24,Largeur,88), Lacet);
			Piece(Acier, P(61,0,249), FVector(122,Largeur+28,9), Lacet);
			Piece(Blanc, P(122,0,248), FVector(3,Largeur+28,3), Lacet);
			for (float Cote : {-1.f,1.f})
			{
				Piece(Bleu, P(7, Cote*117,122), FVector(14,32,244), Lacet);
				Piece(Acier, P(15, Cote*104,122), FVector(3,5,244), Lacet);
			}
			Piece(Blanc, P(25,0,262), FVector(3,Largeur,5), Lacet);
			Piece(Rouge, P(26,Largeur*.36,262), FVector(4,Largeur*.28,5), Lacet);
			Lettre(Nom, P(26,0,299), Lacet, 50.f);
		};
		Entree(FVector(-1500,600,0), 90.f, 900, TEXT("POLICE NATIONALE"));
		Entree(FVector(0,100,0), 0.f, 575, TEXT("POLICE"));
		// Cadre des baies centrales et montants de la façade. Les modules suivent le pas de 3,30 m.
		for (double X : {-2920., -1980., -1020., -80.})
		{
			Piece(Acier, FVector(X,606,482), FVector(18,12,956), 90.f);
		}
		for (double X : {-1980., -1020.})
		{
			Piece(Bleu, FVector(X,617,492), FVector(15,35,942), 90.f);
		}
		Piece(Acier, FVector(-1500,606,968), FVector(12,1010,18), 90.f);
		// Signalétique intérieure sur la cloison du hall, face au public.
		Piece(Bleu, FVector(-1500,-120,202), FVector(530,9,67), 0.f);
		Lettre(TEXT("ACCUEIL"), FVector(-1500,-113,202), 90.f, 40.f);
		Piece(Rouge, FVector(-1500,-113,171), FVector(530,3,4), 0.f);

		// Ne pas doubler une installation de néons déjà chargée par le niveau.
		for (TActorIterator<ALight> It(&Monde); It; ++It)
		{
			if (It->ActorHasTag(TEXT("HP_Commissariat_Neon"))) { return; }
		}
		// Appoints fixes et doux. Le rayon reste court pour ne pas illuminer la chaussée.
		auto Plafonnier = [&](double X, double Y, float Rayon)
		{
			auto* L = NewObject<UPointLightComponent>(Site);
			L->SetupAttachment(Racine);
			L->SetRelativeLocation(FVector(X,Y,219));
			L->SetMobility(EComponentMobility::Movable);
			L->SetCastShadows(false);
			L->SetIntensityUnits(ELightUnits::Lumens);
			L->SetIntensity(480.f);
			L->SetAttenuationRadius(Rayon);
			L->SetSourceRadius(55.f);
			L->SetLightColor(FLinearColor(1.f,.94f,.87f));
			L->SetIndirectLightingIntensity(0.f);
			L->SetVolumetricScatteringIntensity(0.f);
			L->SetSpecularScale(.22f);
			L->MaxDrawDistance = 4000.f;
			L->MaxDistanceFadeRange = 800.f;
			L->RegisterComponent();
		};
		for (double X : {-450.,-1150.,-1850.,-2550.})
		{
			Plafonnier(X, 215., 380.f);
			Plafonnier(X, -620., 430.f);
		}
	}
}
