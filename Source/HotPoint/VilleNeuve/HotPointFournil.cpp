#include "VilleNeuve/HotPointFournil.h"

#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/Light.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HotPoint.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace HotPointFournil
{
	// Cotes DA5 de Tools/ville_neuve/fournil.py en cm. U longe la rue et D entre dans la boutique.
	static FVector Monde(double X, double D)
	{
		return FVector(-15586 - .9760 * X - .2188 * D, 1877 + .2188 * X - .9760 * D, 14);
	}

	// Le repère de la salle (fournil.py, salle) : G vers la gauche, S vers le fond, vu depuis la porte du pan coupé.
	static FVector DansSalle(double G, double S, double Hauteur = 0)
	{
		return Monde(-142.25 + .84372 * G + .53678 * S, 90.5 - .53678 * G + .84372 * S) + FVector(0, 0, Hauteur);
	}

	struct FFacade
	{
		FVector Depart, Axe, Rue;
		double Largeur, Lacet;

		FFacade(FVector A, FVector B, int32 Nombre)
			: Depart(A), Axe((B - A).GetSafeNormal()), Rue(-Axe.Y, Axe.X, 0)
			, Largeur(FVector::Distance(A, B) / Nombre), Lacet(Axe.Rotation().Yaw)
		{}

		FVector Point(double X, double Avance, double Hauteur) const
		{
			return Depart + Axe * X + Rue * Avance + FVector(0, 0, Hauteur);
		}
	};

	enum class EFinition : uint8 { Kit, Petrole, Laiton, Fournil, Bois };

	struct FAtelier
	{
		AActor& Support;
		TMap<FString, UInstancedStaticMeshComponent*> Series;
		UMaterialInterface* Petrole;
		UMaterialInterface* Laiton;
		UMaterialInterface* Bois;
		int32 Nombre = 0;
		bool bErreur = false;

		explicit FAtelier(AActor& Acteur)
			: Support(Acteur)
			, Petrole(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/VilleNeuve/Materiaux/MI_VN_F_Petrole.MI_VN_F_Petrole")))
			, Laiton(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/VilleNeuve/Materiaux/MI_VN_F_Laiton.MI_VN_F_Laiton")))
			, Bois(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/VilleNeuve/Materiaux/MI_VN_F_ChenePoutre.MI_VN_F_ChenePoutre")))
		{
			bErreur = !Petrole || !Laiton || !Bois;
		}

		// Une série par couple pièce / matière. Les objets DA5 proviennent de VN_Fournil_Objets,
		// les pièces du kit de DirectoriesToAlwaysCook dans DefaultGame.ini.
		UInstancedStaticMeshComponent* Serie(const TCHAR* Nom, EFinition Finition)
		{
			if (bErreur) { return nullptr; }
			const FString Cle = FString::Printf(TEXT("%s_%d"), Nom, static_cast<int32>(Finition));
			if (auto** Deja = Series.Find(Cle)) { return *Deja; }
			const TCHAR* Prefixe = Finition == EFinition::Fournil ? TEXT("Objets/Fournil/SM_F_") : TEXT("Facades/Pieces/SM_FAC_");
			const TCHAR* Court = Finition == EFinition::Fournil ? TEXT("SM_F_") : TEXT("SM_FAC_");
			const FString Chemin = FString::Printf(TEXT("/Game/VilleNeuve/%s%s.%s%s"), Prefixe, Nom, Court, Nom);
			UStaticMesh* Modele = LoadObject<UStaticMesh>(nullptr, *Chemin);
			if (!Modele)
			{
				UE_LOG(LogHotPoint, Warning, TEXT("Fournil : pièce manquante %s"), *Chemin);
				bErreur = true;
				return nullptr;
			}
			auto* C = NewObject<UInstancedStaticMeshComponent>(&Support);
			C->SetupAttachment(Support.GetRootComponent());
			C->SetMobility(EComponentMobility::Static);
			C->SetStaticMesh(Modele);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetGenerateOverlapEvents(false);
			C->SetCanEverAffectNavigation(false);
			C->SetCastShadow(Finition != EFinition::Laiton);
			if (Finition == EFinition::Kit) { C->SetNumCustomDataFloats(8); }
			if (Finition == EFinition::Petrole || Finition == EFinition::Laiton)
			{
				C->SetMaterial(0, Finition == EFinition::Petrole ? Petrole : Laiton);
			}
			if (Finition == EFinition::Bois) { C->SetMaterial(0, Bois); }
			Series.Add(Cle, C);
			return C;
		}

		void Poser(const FFacade& F, const TCHAR* Nom, double X, double Avance, double Z,
			FVector Echelle = FVector::OneVector, EFinition Finition = EFinition::Kit, double Rotation = 0)
		{
			auto* C = Serie(Nom, Finition);
			if (!C) { return; }
			const int32 Id = C->AddInstance(FTransform(FRotator(0, F.Lacet + Rotation, 0), F.Point(X, Avance, Z), Echelle));
			if (Finition == EFinition::Kit)
			{
				// M_FAC_Stylise du kit peint : pierre crème, persiennes vert bouteille,
				// usure, puis le même tirage stable par fenêtre pour les rideaux et la nuit.
				const float Donnees[] = {.66f, .48f, .28f, .033f, .125f, .105f, .34f, ((Nombre * 43 + 17) % 101) / 101.f};
				C->SetCustomData(Id, MakeArrayView(Donnees));
			}
			++Nombre;
		}

		void Enseigne(const FFacade& F, const TCHAR* Inscription, double Centre, double Largeur)
		{
			auto* C = NewObject<UTextRenderComponent>(&Support);
			C->SetupAttachment(Support.GetRootComponent());
			C->SetMobility(EComponentMobility::Static);
			C->SetRelativeLocation(F.Point(Centre, 49, 393));
			C->SetRelativeRotation(F.Rue.Rotation());
			C->SetWorldSize(45);
			C->SetHorizontalAlignment(EHTA_Center);
			C->SetVerticalAlignment(EVRTA_TextCenter);
			C->SetText(FText::AsCultureInvariant(Inscription));
			C->SetTextRenderColor(FColor(214, 158, 66));	// l'or de l'image A
			C->SetHorizSpacingAdjust(2);
			const double Naturelle = C->GetTextLocalSize().Y;
			if (Naturelle > 0) { C->SetXScale(static_cast<float>(Largeur / Naturelle)); }
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetCanEverAffectNavigation(false);
			C->SetCastShadow(false);
			C->RegisterComponent();
		}

		// Même correction du pivot que objets_fournil._transformation. Le dessous du
		// modèle, même incliné, repose sur le support. Les dimensions sont en cm.
		double Objet(const FFacade& F, const TCHAR* Nom, double X, double Avance, double Z,
			FVector Echelle, double Rotation = 0, double Inclinaison = 0, bool bDimensions = false)
		{
			auto* C = Serie(Nom, EFinition::Fournil);
			if (!C) { return 0; }
			const FBox Boite = C->GetStaticMesh()->GetBoundingBox();
			if (bDimensions) { Echelle /= Boite.GetSize().ComponentMax(FVector(1)); }
			FTransform T(FRotator(Inclinaison, F.Lacet + Rotation, 0), FVector::ZeroVector, Echelle);
			const FBox B = Boite.TransformBy(T);
			T.SetTranslation(F.Point(X, Avance, Z) - FVector(B.GetCenter().X, B.GetCenter().Y, B.Min.Z));
			C->AddInstance(T);
			++Nombre;
			return Z + B.GetSize().Z;
		}

		void Devanture(const FFacade& F, int32 Debut, int32 Fin, int32 Porte, const TCHAR* Texte, double LargeurTexte)
		{
			const double L = F.Largeur;
			const double X = Debut * L, Longueur = (Fin - Debut) * L;
			// Le bandeau couronne la menuiserie, en retrait du nez de balcon.
			Poser(F, TEXT("Pierre_Corniche"), X - 11, 17, 337, FVector((Longueur + 22) / 300, 1.05, 3.9), EFinition::Petrole);
			for (double Z : {371., 427.})
			{
				Poser(F, TEXT("Bandeau"), X - 12, 38, Z, FVector((Longueur + 24) / 300, .30, .14), EFinition::Laiton);
			}
			Enseigne(F, Texte, X + Longueur / 2, LargeurTexte);
			for (int32 I = Debut; I < Fin; ++I)
			{
				const double A = I * L;
				// Les portes ouvertes d'origine et toutes les vitres cassables restent en place.
				if (I == Porte && Porte == 0 && Debut == 0)
				{
					// le pan coupé : la menuiserie de la porte vient de blender/fournil_dehors.py
				}
				else if (I == Porte)
				{
					for (double Montant : {A + .074 * L, A + .926 * L})
					{
						Poser(F, TEXT("RDC_Pilastre"), Montant, 19, 0, FVector(L / 355., 1, 1.11), EFinition::Petrole);
					}
				}
				else
				{
					Poser(F, TEXT("RDC_Vitrine"), A, 19, 0, FVector(L / 300., .87, 1.07), EFinition::Petrole);
				}
				Poser(F, TEXT("Store"), A + 5, 24, 359, FVector((L - 10) / 300., 1.32, 1.20));
			}
			for (double Bord : {X, X + Longueur})
			{
				Poser(F, TEXT("RDC_Pilastre"), Bord, 24, 0, FVector(1.12, 1.1, 1.105), EFinition::Petrole);
				Poser(F, TEXT("Lanterne_Mur"), Bord, 35, 241, FVector(.78));
			}
		}

		void Etages(const FFacade& F, int32 NombreTravees, int32 Cote)
		{
			const double L = F.Largeur;
			for (int32 I = 0; I < NombreTravees; ++I)
			{
				const double X = I * L;
				// Les deux travées du pan coupé forment un léger arc. Les retours
				// joignent les plans des façades latérales sans changer les portes.
				const double Depart = Cote == 1 && I == 1 ? 76 : 47;
				const double Fin = Cote == 1 && I == 0 ? 76 : 47;
				const FFacade Mur(F.Point(X, Depart, 0), F.Point(X + L, Fin, 0), 1);
				const double G = Mur.Largeur / 300.;
				Poser(Mur, TEXT("Bandeau"), -15, -12, 440, FVector(G + .1, 1.35, 1.18));
				for (int32 J = 0; J < 4; ++J)
				{
					const double H = 450 + J * 310;
					Poser(Mur, J == 0 ? TEXT("Etage_Noble_Volets") : TEXT("Pierre_Fenetre_Volets"),
						-.6, 0, H, FVector(G + .004, .89, 1));
					if (J > 0) { Poser(Mur, TEXT("Pierre_Corniche"), -2, 0, H - 11, FVector(G + .013, .92, .78)); }
					// Les balcons de DA2 font partie d'un même maillage de quartier.
					// Ferronneries calées sur leurs rives, sans doubler les dalles.
					const bool bBalcon = (Cote == 1 && (I + J) % 2 == 1) || (Cote == 2 && I > 0 && (I + J) % 2 == 1);
					if (bBalcon)
					{
						Poser(F, TEXT("Grille_Fer"), X + 6, 117, H, FVector((L - 12) / 300., 1, 1.02));
						Poser(F, TEXT("Pierre_Corniche"), X + 5, 81, H - 20, FVector((L - 10) / 300., .87, .81));
					}
					if (J > 0 && (I * 3 + J + Cote) % 4 == 1)
					{
						Poser(Mur, TEXT("Bac_Fenetre"), 150 * G, -6, H + 85, FVector(.91));
					}
				}
				Poser(Mur, TEXT("Couronnement"), -2, 0, 1690, FVector(G + .013, 1, 1));
			}
			// Chaine d'angle en pierre, du bandeau au toit.
			for (double X : {0., NombreTravees * L})
			{
				Poser(F, TEXT("M_Angle"), X, 27, 445, FVector(.85, 1.27, 13.45));
			}
		}

		// Réemploi de la corniche moulurée avec le chêne des poutres DA5. Le pivot du
		// kit varie selon la pièce, donc caler les deux extrémités d'après son emprise.
		void Moulure(FVector A, FVector B, double Profondeur, double Hauteur)
		{
			auto* C = Serie(TEXT("Pierre_Corniche"), EFinition::Bois);
			if (!C) return;
			const FBox Boite = C->GetStaticMesh()->GetBoundingBox();
			const FVector Echelle = FVector((B-A).Size(), Profondeur, Hauteur) / Boite.GetSize().ComponentMax(FVector(1));
			FTransform T((B-A).Rotation(), (A+B)*.5, Echelle);
			T.AddToTranslation(-T.TransformVector(Boite.GetCenter()));
			C->AddInstance(T);
			++Nombre;
		}

		// Mur de droite de fournil_blocs.py, de la crédence aux équerres à 216 cm.
		void Rayons()
		{
			const FFacade Mur(DansSalle(-470, 195), DansSalle(-440.18, 420), 1);
			for (double Z : {139., 185.})
			{
				Moulure(Mur.Point(1, -16, Z-4), Mur.Point(Mur.Largeur-1, -16, Z-4), 32, 8);
			}
			for (int32 I = 0; I < 5; ++I)
			{
				constexpr double Longueurs[] = {27, 24, 28, 25, 27};
				constexpr double Angles[] = {11, -7, -15, 3, 10};
				Objet(Mur, TEXT("Batard"), 23 + I*32, -16, 139,
					FVector(Longueurs[I], 14, 10 + I%3), Angles[I], 0, true);
			}
			for (int32 I = 0; I < 4; ++I)
			{
				Objet(Mur, I%2 ? TEXT("Confiture") : TEXT("Miel"), 171 + I*14, -16, 139,
					FVector(11, 11, I%2 ? 15 : 17), 0, 0, true);
				const double Diametre = 20 + (I*3)%5;
				Objet(Mur, TEXT("Miche"), 116 + I*30, -16, 185,
					FVector(Diametre, Diametre, Diametre*.67), I*37, 0, true);
			}
			for (int32 I = 0; I < 3; ++I)
			{
				Objet(Mur, I == 2 ? TEXT("Cafe") : TEXT("Farine"), 18 + I*23, -16, 185,
					FVector(17, 15, 23 - I*2), I*9, 0, true);
			}
			Objet(Mur, TEXT("Plante"), 87, -16, 185, FVector(22, 21, 28), 0, 0, true);
			// Tablette haute. Laisser de la place aux paniers à 344 et 450 cm.
			const FFacade Tablette(DansSalle(-255, 210), DansSalle(-220, 460), 1);
			constexpr double Centres[] = {290., 325., 362., 398., 431.5};
			for (int32 I = 0; I < UE_ARRAY_COUNT(Centres); ++I)
			{
				Objet(Tablette, I%2 ? TEXT("PainChocolat") : TEXT("Croissant"),
					(Centres[I] - 210) * Tablette.Largeur / 250, 7, 128.5, FVector(10, 9, 6), I%2 ? 6 : -6, 0, true);
			}
			Moulure(DansSalle(-242.76, 254.17, 124), DansSalle(-214.18, 458.32, 124), 3, 4);
			Moulure(DansSalle(-162.78, 572.54, 124), DansSalle(-133.53, 637.54, 124), 3, 4);
		}

		void Salle()
		{
			// Le plafond à caissons et les meubles sont dans les maillages DA5 ; ici, les moulures fines en plus.
			// La corniche du grand casier à pain et les rebords des meubles du mur de droite (derrière le vendeur).
			constexpr double RackSA = 653, RackSB = 902, RackA = -359, RackB = -326;
			constexpr double BasA = -432, BasB = -402;
			Moulure(DansSalle(RackA, RackSA, 262), DansSalle(RackB, RackSB, 262), 10, 12);
			Moulure(DansSalle(BasA, 192, 86), DansSalle(BasB, 423, 86), 6, 7);
			// La frise suit la face du comptoir, côté salle, sous le marbre et au-dessus de la plinthe.
			const FVector2D Face[] = { {-224, 206}, {-189, 451}, {-103, 644}, {5, 781} };	// fournil.py, comptoir_decale(0,315)
			for (double Z : {16., 90.})
			{
				for (int32 I = 0; I + 1 < UE_ARRAY_COUNT(Face); ++I)
				{
					Moulure(DansSalle(Face[I].X, Face[I].Y, Z), DansSalle(Face[I + 1].X, Face[I + 1].Y, Z), 5, 9);
				}
			}
		}

		// Le ciel commande le fondu au crépuscule. La vitrine éclaire le second gradin depuis le store.
		void Eclairer(const FVector& Position, const FVector& Direction, bool bVitrine)
		{
			auto* Source = NewObject<USpotLightComponent>(&Support);
			Source->SetupAttachment(Support.GetRootComponent());
			Source->SetMobility(EComponentMobility::Movable);
			// Le haut du faisceau doit finir au balcon, le bas touche le nez des étals.
			Source->SetRelativeLocation(Position);
			Source->SetRelativeRotation(Direction.Rotation());
			Source->ComponentTags.Add(TEXT("HP_Nuit"));
			Source->SetCastShadows(false);
			Source->SetIntensityUnits(ELightUnits::Candelas);
			Source->SetIntensity(bVitrine ? 16.f : 24.f);
			Source->SetLightColor(FLinearColor(1.f, .73f, .43f));
			Source->SetInnerConeAngle(bVitrine ? 28.f : 44.f);
			Source->SetOuterConeAngle(bVitrine ? 42.f : 50.f);
			Source->SetAttenuationRadius(bVitrine ? 340.f : 560.f);
			Source->SetSourceRadius(bVitrine ? 24.f : 16.f);
			Source->SetVolumetricScatteringIntensity(0.f);
			Source->MaxDrawDistance = bVitrine ? 3500.f : 4800.f;
			Source->MaxDistanceFadeRange = 1800.f;
			Source->RegisterComponent();
		}

		void Construire()
		{
			if (!FParse::Param(FCommandLine::Get(), TEXT("SansSalleFournil"))) Salle();
			const FVector Coin = Monde(0, 0), Pan = Monde(-569, 362);
			const FFacade Rue(Monde(1593, 0), Coin, 5);
			const FFacade Angle(Coin, Pan, 2);
			const FFacade Marche(Pan, Monde(-1089, 1471), 4);
			// CAGETTES de fournil.py, rang bas des trois caisses côté rue. Le nez
			// dépasse la bordure. Le socle va jusqu'au pavé, en retrait de 2 cm.
			for (double X : {75., 145., 215.})
			{
				Moulure(Monde(X - 29, -109) - FVector(0, 0, 7), Monde(X + 29, -109) - FVector(0, 0, 7), 36, 14);
			}
			if (!FParse::Param(FCommandLine::Get(), TEXT("SansAmbianceFournil")))
			{
				Eclairer(Angle.Point(Angle.Largeur, 390, 255), -Angle.Rue * 341 - FVector(0, 0, 58), false);
				Eclairer(Rue.Point(Rue.Largeur * 4.5, 94, 268), -Rue.Rue * 127 - FVector(0, 0, 162), true);
			}
			Etages(Rue, 5, 0);
			Etages(Angle, 2, 1);
			Etages(Marche, 4, 2);
			Devanture(Rue, 2, 5, 2, TEXT("LE FOURNIL DES HALLES"), 742);
			Devanture(Angle, 0, 2, 0, TEXT("LE FOURNIL DES HALLES"), 592);
			Devanture(Marche, 1, 4, 1, TEXT("PAINS  &  VIENNOISERIES"), 720);
			Poser(Rue, TEXT("Ardoise"), Rue.Largeur * 3.43, 72, 0, FVector(1), EFinition::Kit, -16);
			Poser(Marche, TEXT("Bac_Plantes"), Marche.Largeur * 2.5, 61, 0);
			Poser(Marche, TEXT("Bac_Plantes"), Marche.Largeur * 3.5, 61, 0);
			// Laisser libre le passage de 3,19 m vers la cour.
			Poser(Rue, TEXT("Bandeau"), Rue.Largeur, 0, 427, FVector(Rue.Largeur / 300., 1.28, 1.5));
			Poser(Rue, TEXT("Lanterne_Mur"), Rue.Largeur + 10, 12, 265);
			// Le kit est plus dense côté mur. Éviter les portes et le trottoir étroit de la petite rue.
			Poser(Angle, TEXT("Feuilles_Mortes"), 436, 127, -1.1, FVector(.66, .53, .86), EFinition::Kit, 5);
			Poser(Marche, TEXT("Feuilles_Mortes"), 660, 45, -1.0, FVector(.78, .69, .85), EFinition::Kit, -2);
			Poser(Marche, TEXT("Feuilles_Mortes"), 950, 52, -1.1, FVector(.52, .48, .82), EFinition::Kit, 8);
			// Après la façade, afin de conserver les tirages de ses rideaux.
			if (!FParse::Param(FCommandLine::Get(), TEXT("SansSalleFournil"))) Rayons();
		}
	};

	// Uniquement les pièces originales de la boutique. Réemploi des paramètres DA5,
	// sans altérer la matière des autres commerces ni les éléments de collision.
	static void Finitions(UWorld& Monde)
	{
		int32 Sols = 0, Bois = 0;
		for (TActorIterator<AStaticMeshActor> It(&Monde); It; ++It)
		{
			UStaticMeshComponent* C = It->GetStaticMeshComponent();
			const UStaticMesh* Maillage = C ? C->GetStaticMesh() : nullptr;
			if (!Maillage) continue;
			const FName Nom = Maillage->GetFName();
			const bool bSol = Nom == TEXT("SM_VN_Fournil_Sol");
			if (!bSol && Nom != TEXT("SM_VN_Fournil_Boiseries") && Nom != TEXT("SM_VN_Fournil_Blocs")
				&& Nom != TEXT("SM_VN_Fournil_Decor")) continue;
			for (int32 I = 0; I < C->GetNumMaterials(); ++I)
			{
				UMaterialInterface* Parent = C->GetMaterial(I);
				if (!Parent || Parent->GetFName() != (bSol ? TEXT("MI_VN_F_Tommettes") : TEXT("MI_VN_F_Chene"))) continue;
				UMaterialInstanceDynamic* M = C->CreateDynamicMaterialInstance(I, Parent);
				if (!M) continue;
				if (bSol)
				{
					// Variante argile. Conserver l'orientation des joints et de leurs normales.
					M->SetVectorParameterValue(TEXT("A"), FLinearColor::FromSRGBColor(FColor(145,104,84)));
					M->SetVectorParameterValue(TEXT("B_"), FLinearColor::FromSRGBColor(FColor(173,145,119)));
					M->SetVectorParameterValue(TEXT("J"), FLinearColor::FromSRGBColor(FColor(116,94,80)));
					M->SetScalarParameterValue(TEXT("Taille"), 41.f);
					M->SetScalarParameterValue(TEXT("Joint"), .78f);
					M->SetScalarParameterValue(TEXT("Variation"), .26f);
					M->SetScalarParameterValue(TEXT("Rugo"), .56f);
					M->SetScalarParameterValue(TEXT("Relief"), .63f);
					++Sols;
				}
				else
				{
					M->SetScalarParameterValue(TEXT("Variation"), .14f);
					M->SetScalarParameterValue(TEXT("Relief"), .65f);
					M->SetScalarParameterValue(TEXT("Rugo"), Nom == TEXT("SM_VN_Fournil_Boiseries") ? .43f : .57f);
					++Bois;
				}
			}
		}
		UE_LOG(LogHotPoint, Display, TEXT("DA7 finitions : %d sol, %d chênes"), Sols, Bois);
	}

	// La salle est un peu assombrie, comme sur l'image A, sans toucher à la rue : la teinte s'applique après l'exposition
	// automatique, et seulement quand la caméra est dans la boîte.
	static void Penombre(AActor& Site)
	{
		const FVector Axe = DansSalle(100, 0) - DansSalle(0, 0);                 // la largeur de la salle
		auto* Boite = NewObject<UBoxComponent>(&Site);
		Boite->SetBoxExtent(FVector(410, 480, 175), false);
		Boite->SetWorldLocationAndRotation(DansSalle(-80, 480, 170), FRotator(0., Axe.Rotation().Yaw, 0.));
		Boite->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Boite->SetCollisionResponseToAllChannels(ECR_Ignore);
		Boite->SetCanEverAffectNavigation(false);
		Boite->RegisterComponent();
		auto* Teinte = NewObject<UPostProcessComponent>(&Site);
		Teinte->SetupAttachment(Boite);
		Teinte->bUnbound = false;
		Teinte->BlendRadius = 60.f;
		Teinte->Priority = 10.f;
		Teinte->Settings.bOverride_SceneColorTint = true;
		Teinte->Settings.SceneColorTint = FLinearColor(0.74f, 0.72f, 0.70f);
		Teinte->Settings.bOverride_VignetteIntensity = true;
		Teinte->Settings.VignetteIntensity = 0.55f;
		Teinte->RegisterComponent();
	}

	// Les lampes de poser_fournil.py (mêmes places, mêmes forces) : ici on borne seulement leur portée d'affichage.
	static void Ambiance(UWorld& World)
	{
		struct FReglage { FVector Position; float Intensite, Rayon; };
		const FReglage Reglages[] = {
			{DansSalle(10, 540, 274), 12, 24},
			{DansSalle(-240, 280, 274), 5, 18},
			{DansSalle(175, 685, 130), 5, 12},
			{DansSalle(-160, 1100, 320), 6, 15},
			{Monde(640, 360) + FVector(0, 0, 320), 10, 18},
			{DansSalle(-290, 330, 290), 18, 22},
			{DansSalle(-250, 630, 290), 18, 22}
		};
		int32 Lampes = 0, Primeurs = 0;
		for (TActorIterator<ALight> It(&World); It; ++It)
		{
			auto* L = Cast<UPointLightComponent>(It->GetLightComponent());
			if (!L || L->Mobility != EComponentMobility::Movable) continue;
			// DA4, lampes Primeurs de part et d'autre de la nef. Conserver les porches.
			const FVector Position = L->GetComponentLocation();
			if (FMath::IsNearlyEqual(L->AttenuationRadius, 540.f, 1.f)
				&& (Position.Equals(FVector(-17933.51, 4852.99, 340), 2.)
					|| Position.Equals(FVector(-18826.49, 9447.01, 340), 2.)))
			{
				L->SetIntensity(8.f);
				++Primeurs;
				continue;
			}
			for (const auto& R : Reglages)
			{
				if (!L->GetComponentLocation().Equals(R.Position, 2.)) continue;
				L->SetIntensity(R.Intensite);
				L->SetSourceRadius(R.Rayon);
				L->MaxDrawDistance = 5500.f;
				L->MaxDistanceFadeRange = 2500.f;
				L->MarkRenderStateDirty();
				++Lampes;
				break;
			}
		}
		UE_LOG(LogHotPoint, Display, TEXT("Fournil DA7 : %d lampes ajustées"), Lampes);
		UE_LOG(LogHotPoint, Display, TEXT("Halles DA12 : %d lampes de primeurs ajustées"), Primeurs);
	}
}

void UHotPointFournil::OnWorldBeginPlay(UWorld& Monde)
{
	Super::OnWorldBeginPlay(Monde);
	if (!Monde.IsGameWorld() || Monde.GetNetMode() == NM_DedicatedServer || !FApp::CanEverRender()
		|| !Monde.GetMapName().EndsWith(TEXT("L_VilleNeuve")) || FParse::Param(FCommandLine::Get(), TEXT("SansFacadeFournil")))
	{
		return;
	}
	FActorSpawnParameters P;
	P.ObjectFlags |= RF_Transient;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AActor* Site = Monde.SpawnActor<AActor>(P);
	if (!Site) { return; }
	Site->SetActorEnableCollision(false);
	USceneComponent* Racine = NewObject<USceneComponent>(Site);
	Site->SetRootComponent(Racine);
	Racine->SetMobility(EComponentMobility::Static);
	Racine->RegisterComponent();
	HotPointFournil::FAtelier Atelier(*Site);
	Atelier.Construire();
	if (Atelier.bErreur)
	{
		Site->Destroy();
		UE_LOG(LogHotPoint, Warning, TEXT("Fournil DA7 : ressource absente, façade initiale conservée"));
		return;
	}
	for (const auto& Paire : Atelier.Series) { Paire.Value->RegisterComponent(); }
	if (!FParse::Param(FCommandLine::Get(), TEXT("SansSalleFournil"))) HotPointFournil::Finitions(Monde);
	if (!FParse::Param(FCommandLine::Get(), TEXT("SansAmbianceFournil")))
	{
		HotPointFournil::Ambiance(Monde);
		HotPointFournil::Penombre(*Site);
	}
	UE_LOG(LogHotPoint, Display, TEXT("Fournil DA7 : %d poses, %d séries sans collision"), Atelier.Nombre, Atelier.Series.Num());
}

#if WITH_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointDA7Fournil, "HotPoint.DA7.Fournil",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHotPointDA7Fournil::RunTest(const FString& Parameters)
{
	// Monde jetable. Aucun chargement de la carte partagée, aucune sauvegarde.
	UWorld* Essai = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("Monde en mémoire"), Essai)) { return false; }
	AActor* Site = Essai->SpawnActor<AActor>();
	if (TestNotNull(TEXT("Support"), Site))
	{
		auto* Racine = NewObject<USceneComponent>(Site);
		Site->SetRootComponent(Racine);
		Racine->SetMobility(EComponentMobility::Static);
		Racine->RegisterComponent();
		HotPointFournil::FAtelier Atelier(*Site);
		Atelier.Construire();
		TestFalse(TEXT("Toutes les ressources présentes"), Atelier.bErreur);
		TestTrue(TEXT("Pièces répétées en instances"), Atelier.Nombre > Atelier.Series.Num() * 4);
		TInlineComponentArray<UTextRenderComponent*> Textes(Site);
		TestEqual(TEXT("Enseignes des trois faces"), Textes.Num(), 3);
		TInlineComponentArray<USpotLightComponent*> Accents(Site);
		TestEqual(TEXT("Enseigne et vitrine"), Accents.Num(), 2);
		for (const auto* Accent : Accents)
		{
			TestTrue(TEXT("Piloté par le ciel, sans ombre"), Accent->ComponentHasTag(TEXT("HP_Nuit")) && !Accent->CastShadows);
			TestTrue(TEXT("Portée locale"), Accent->AttenuationRadius <= 560.f && Accent->MaxDrawDistance <= 4800.f);
		}
		int32 Produits = 0;
		for (const auto& Paire : Atelier.Series)
		{
			const auto* C = Paire.Value;
			TestTrue(*Paire.Key, C->GetCollisionEnabled() == ECollisionEnabled::NoCollision && !C->CanEverAffectNavigation());
			for (int32 I = 0; I < C->GetInstanceCount(); ++I)
			{
				FTransform T;
				if (!TestTrue(TEXT("Pose valide"), C->GetInstanceTransform(I, T) && T.IsValid())) { break; }
				if (C->GetStaticMesh()->GetName().StartsWith(TEXT("SM_F_")))
				{
					const FBox Volume = C->GetStaticMesh()->GetBoundingBox().TransformBy(T);
					const double Bas = Volume.Min.Z - 14.;
					TestTrue(TEXT("Objet sur le marbre ou une tablette"),
						FMath::IsNearlyEqual(Bas, 128.5, .1) || FMath::IsNearlyEqual(Bas, 139., .1)
						|| FMath::IsNearlyEqual(Bas, 185., .1));
					++Produits;
				}
				// À hauteur de joueur, les deux étals, pots et chevalet doivent rester
				// à plus d'un mètre de l'axe des trois accès et du passage.
				if (!Paire.Key.StartsWith(TEXT("Table_")) && !Paire.Key.StartsWith(TEXT("Ardoise_"))
					&& !Paire.Key.StartsWith(TEXT("Bac_Plantes_"))) { continue; }
				const FBox Emprise = C->GetStaticMesh()->GetBoundingBox().TransformBy(T);
				for (const FVector& Porte : {HotPointFournil::Monde(797, 0), HotPointFournil::Monde(-142, 90),
					HotPointFournil::Monde(-764, 778), HotPointFournil::Monde(1115, 0)})
				{
					TestTrue(TEXT("Accès dégagé"), Emprise.ComputeSquaredDistanceToPoint(Porte) > FMath::Square(100.));
				}
			}
		}
		TestEqual(TEXT("Garniture en hauteur et sur le comptoir"), Produits, 22);
	}
	Essai->DestroyWorld(false);
	return true;
}
#endif
