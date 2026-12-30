// Habillage local du commissariat de Ville-Neuve. Repère de la cour en centimètres.
// La géométrie jouable, les accès et les dix places restent ceux de la carte.
#pragma once

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Light.h"
#include "Engine/Level.h"
#include "Engine/Scene.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace HotPointPoste
{
	// Les néons du niveau sont parfois chargés après le début du jeu par World Partition.
	// Les versions antérieures ont conservé les coordonnées du plan avant rotation du poste.
	inline bool NeonDansLePoste(ALight* Lumiere, const FTransform& Mur)
	{
		if (!Lumiere || !Lumiere->ActorHasTag(TEXT("HP_Commissariat_Neon"))) return false;
		const FVector P = Mur.InverseTransformPosition(Lumiere->GetActorLocation());
		if (P.X > -3000. && P.X < 0. && P.Y > -1400. && P.Y < 600. && P.Z > 0. && P.Z < 320.)
			return true;
		// Visibilité locale uniquement. Aucun changement de carte, de météo ou de lampadaire.
		if (auto* L = Lumiere->GetLightComponent()) L->SetVisibility(false);
		return false;
	}

	inline void HabillerBorne(AActor* Site)
	{
		auto* Cube = LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
		auto* Base = LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
		if (!Base || !Cube) return;
		auto* Racine = Site->GetRootComponent();
		auto Finition = [&](FColor Teinte)
		{
			auto* C = NewObject<UInstancedStaticMeshComponent>(Site);
			C->SetupAttachment(Racine);
			C->SetStaticMesh(Cube);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetCanEverAffectNavigation(false);
			C->SetCastShadow(false);
			auto* M = UMaterialInstanceDynamic::Create(Base,C);
			M->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(Teinte));
			C->SetMaterial(0,M);
			C->SetCullDistances(4200,4800);
			C->RegisterComponent();
			return C;
		};
		auto* Nuit=Finition(FColor(16,35,62));
		auto* Metal=Finition(FColor(115,141,161));
		auto* Lait=Finition(FColor(226,234,232));
		auto* Signal=Finition(FColor(40,222,193));
		auto Face=[](UInstancedStaticMeshComponent* M,double X,double Y,double Z,double D,double L,double H)
		{
			M->AddInstance(FTransform(FQuat::Identity,FVector(X,Y,Z),FVector(D,L,H)*.01));
		};
		Face(Nuit,0,0,-89,46,86,10);
		Face(Metal,-7,0,-46,25,54,76);
		Face(Nuit,6,0,-44,4,43,73);
		Face(Nuit,-1,0,40,36,82,103);
		Face(Metal,2,0,92,42,86,4);
		Face(Metal,18,0,34,3,72,61);
		Face(Nuit,20,0,34,2,68,57);
		Face(Signal,21.5,0,14,1,55,11);
		Face(Metal,11,0,-9,24,82,5);
		Face(Signal,18,0,69,2,72,2);
		// Pictogramme de véhicule vu de face et deux feux.
		Face(Lait,22,0,39,2,38,10);
		Face(Lait,22,0,47,2,26,8);
		Face(Nuit,23.2,0,47,1,21,5);
		for (double S : {-1.,1.})
		{
			Face(Lait,22,S*14,32,2,5,5);
			Face(Signal,23.2,S*14,40,1,6,3);
		}
		auto Texte=[&](const TCHAR* T,double Z,float Taille,FColor Couleur)
		{
			auto* C = NewObject<UTextRenderComponent>(Site);
			C->SetupAttachment(Racine);
			C->SetRelativeLocation(FVector(24,0,Z));
			C->SetWorldSize(Taille);
			C->SetHorizontalAlignment(EHTA_Center);
			C->SetVerticalAlignment(EVRTA_TextCenter);
			C->SetText(FText::FromString(T));
			C->SetTextRenderColor(Couleur);
			C->SetCastShadow(false);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetCullDistance(4200.f);
			C->RegisterComponent();
		};
		Texte(TEXT("PARC AUTO"),80,12,FColor::White);
		Texte(TEXT("VÉHICULE DE SERVICE"),58,5,FColor::White);
		Texte(TEXT("DEMANDER"),14,7,FColor(8,28,40));
	}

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

		// Le socle en métal et les lames verticales cadrent l'entrée à hauteur de rue.
		auto* Chene = Finition(FColor(183,125,77));
		auto* Ombre = Finition(FColor(34,45,58));
		for (double S : {-1.,1.})
		{
			const double X = -1500+S*1220;
			Piece(Bleu,FVector(X,616,158),FVector(464,25,314),0);
			for (int32 I=0; I<15; ++I)
				Piece(Acier,FVector(X-210+30*I,638,158),FVector(8,28,297),0);
			Piece(Acier,FVector(-1500+S*825,609,34),FVector(1260,18,65),0);
			Piece(Bleu,FVector(-1500+S*825,614,292),FVector(1260,23,70),0);
			Piece(Blanc,FVector(-1500+S*825,628,262),FVector(1260,4,5),0);
		}
		Lettre(TEXT("VILLE-NEUVE"),FVector(-2210,631,294),90,34);
		Lettre(TEXT("PARC AUTO  >"),FVector(-770,631,294),90,34);
		Piece(Bleu,FVector(-1500,607,970),FVector(2980,34,46),0);
		for (int32 Etage=0;Etage<2;++Etage)
		{
			Piece(Acier,FVector(-1500,623,343+330*Etage),FVector(2980,55,14),0);
			for (int32 N=0;N<10;++N)
			{
				const double X=-150-300*N;
				Piece(Acier,FVector(X,619,610+330*Etage),FVector(239,39,9),0);
				Piece(Acier,FVector(X,612,417+330*Etage),FVector(239,26,6),0);
			}
		}
		// Le parc est numéroté depuis la sortie du vestiaire, au fond de chaque place.
		Piece(Bleu,FVector(16,438,296),FVector(29,224,69),0);
		Lettre(TEXT("PARC AUTO"),FVector(32,438,297),0,29);
		for (int32 N=0;N<10;N++)
		{
			const double X=330+260*N;
			Piece(Blanc,FVector(X-129,-325,1),FVector(5,512,0.5),0);
			auto* Numero = NewObject<UTextRenderComponent>(Site);
			Numero->SetupAttachment(Racine);
			Numero->SetRelativeLocationAndRotation(FVector(X,-22,4), FRotator(90,90,0));
			Numero->SetWorldSize(48);
			Numero->SetHorizontalAlignment(EHTA_Center);
			Numero->SetVerticalAlignment(EVRTA_TextCenter);
			Numero->SetText(FText::FromString(FString::Printf(TEXT("%02d"),N+1)));
			Numero->SetCastShadow(false);
			Numero->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Numero->SetCullDistance(3800);
			Numero->RegisterComponent();
			Piece(Bleu,FVector(X,-62,3),FVector(108,20,6),0);
			Piece(Blanc,FVector(X,-62,6),FVector(50,21,2),0);
		}
		Piece(Blanc,FVector(2809,-325,1),FVector(5,512,0.5),0);

		// Reprise de la façade du comptoir côté agents.
		Piece(Ombre,FVector(-1500,118,55),FVector(1200,5,109),0);
		for (int32 N=0;N<12;++N)
			Piece(Acier,FVector(-2050+100*N,114,55),FVector(96,4,91),0);
		// Comptoir existant. Parement à claire-voie et plateau minéral, deux guichets.
		Piece(Ombre,FVector(-1500,202,54),FVector(1200,5,109),0);
		for (int32 N=0;N<74;++N)
			Piece(Chene,FVector(-2084+16*N,207,55),FVector(11,7,99),0);
		Piece(Blanc,FVector(-1500,162,111),FVector(1210,105,4),0);
		Piece(Acier,FVector(-1500,211,106),FVector(1200,4,7),0);
		for (int32 S : {-1,1})
		{
			const double X=-1500+300*S;
			Piece(Bleu,FVector(X,213,60),FVector(145,6,77),0);
			Lettre(S<0 ? TEXT("01") : TEXT("02"),FVector(X,217,60),90,53);
			Piece(Bleu,FVector(-1500+S*880,-124,165),FVector(395,11,81),0);
			Lettre(S<0 ? TEXT("DÉPÔT DE PLAINTE") : TEXT("RENSEIGNEMENTS"),FVector(-1500+S*880,-117,166),90,28);
			for (int32 N=0;N<10;++N)
				Piece(Chene,FVector(-1500+S*(300+21*N),-121,144),FVector(12,9,277),0);
		}
		Piece(Bleu,FVector(-1500,213,55),FVector(324,8,90),0);
		Lettre(TEXT("VILLE-NEUVE"),FVector(-1500,219,57),90,34);
		for (double X : {-2450.,-1800.,-1200.,-550.})
		{
			Piece(Acier,FVector(X,220,286),FVector(320,55,12),0);
			Piece(Blanc,FVector(X,220,279),FVector(308,47,3),0);
		}
		// Le mur des bureaux longe la salle sans couper le passage central de deux mètres.
		for (double X : {-2290.,-755.})
		{
			Piece(Bleu,FVector(X,-1027,234),FVector(1250,9,65),0);
			Piece(Rouge,FVector(X,-1021,201),FVector(1250,3,3),0);
			Piece(Acier,FVector(X,-1025,26),FVector(1250,7,48),0);
			Lettre(X < -1500. ? TEXT("UNITÉ DE PATROUILLE") : TEXT("BRIGADE DE VILLE-NEUVE"),
				FVector(X,-1019,235),90,33);
		}
		for (double X : {-2320., -1130.})
		{
			Piece(Bleu,FVector(X,-151,237),FVector(457,10,57),0);
			Lettre(X < -1500. ? TEXT("BUREAUX") : TEXT("SALLE DE BRIEFING"),FVector(X,-159,239),-90,32);
			for (int32 N=0; N<12; ++N)
				Piece(Chene,FVector(X-110+20*N,-153,106),FVector(11,10,200),0);
		}
		for (double X : {-2580.,-1780.,-990.,-380.})
		{
			Piece(Acier,FVector(X,-614,282),FVector(360,38,9),0);
			Piece(Blanc,FVector(X,-614,276),FVector(346,33,4),0);
		}
		// Dos du tableau de briefing, côté réunion. Plan des secteurs et légende.
		Piece(Bleu,FVector(-1448,-330,147),FVector(3,180,102),0);
		Lettre(TEXT("SECTEURS    /    VILLE-NEUVE"),FVector(-1450,-330,185),180,11);
		Piece(Rouge,FVector(-1450,-330,175),FVector(1,165,1.8),0);
		for (int32 N=0;N<6;N++)
		{
			Piece(Acier,FVector(-1451,-400+14*N,137),FVector(1,1.5,59),0);
			Piece(Acier,FVector(-1451,-365,110+10*N),FVector(1,80,1.3),0);
		}
		for (int32 N=0;N<3;N++)
		{
			Piece(N==1 ? Rouge : Blanc,FVector(-1452,-390+21*N,121+15*N),FVector(2,7,7),0);
			Lettre(N==0 ? TEXT("01   PORT") : N==1 ? TEXT("02   HALLES") : TEXT("03   CENTRE"),FVector(-1452,-285,153-16*N),180,9);
		}
		// En cas de retour dans le quartier le niveau peut être recréé. Un rappel lié au
		// décor nettoie uniquement le niveau entrant, sans minuterie ni parcours par image.
		FWorldDelegates::LevelAddedToWorld.AddWeakLambda(Site,[Site,Mur](ULevel* Niveau,UWorld* W)
		{
			if (!Niveau || W != Site->GetWorld()) return;
			for (AActor* A : Niveau->Actors) NeonDansLePoste(Cast<ALight>(A),Mur);
		});
		bool bNeonsEnPlace = false;
		for (TActorIterator<ALight> It(&Monde); It; ++It)
			bNeonsEnPlace |= NeonDansLePoste(*It,Mur);
		if (bNeonsEnPlace) return;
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
