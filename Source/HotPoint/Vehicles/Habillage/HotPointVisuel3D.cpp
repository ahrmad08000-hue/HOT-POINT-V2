// La voiture détaillée à l'écran (HotPointVisuel3D.h).

#include "Vehicles/Habillage/HotPointVisuel3D.h"
#include "HotPoint.h"
#include "Vehicles/Habillage/HotPointLivrees.h"
#include "Vehicles/Habillage/HotPointFinitions.h"
#include "Components/StaticMeshComponent.h"
#include "DVKEmergencyLights.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace HotPointVisuel3DPrive
{
	/** Les noms des coins de roue des morceaux (nettoyer.py) : avant gauche, avant droite, arrière gauche, arrière droite */
	static const TCHAR* const Coins[4] = { TEXT("AVG"), TEXT("AVD"), TEXT("ARG"), TEXT("ARD") };

	/** La matière des optiques de police (importer_voitures.py) */
	static bool EstOptique(UMaterialInterface* M)
	{
		return M && M->GetBaseMaterial() && M->GetBaseMaterial()->GetName() == TEXT("M_FeuPolice");
	}
}

UHotPointVisuel3D::UHotPointVisuel3D()
{
	// les gyrophares et la sirène avancent seuls (leur composant a son propre tick) ; ce composant n'a rien à faire à chaque image
	bAutoTickEmergencyLights = true;
	bCastShadows = true;
	for (int32 Coin = 0; Coin < 4; ++Coin)
	{
		ReposRoue[Coin] = FVector::ZeroVector;
	}
}

bool UHotPointVisuel3D::Monter(UDVKCarVisualSet* NouvelEnsemble, const FHotPointEquipementPolice* Police)
{
	using namespace HotPointVisuel3DPrive;
	for (auto& L : Livrees)
		if (L.IsValid()) L->DestroyComponent();
	Livrees.Reset();
	Ensemble = NouvelEnsemble;
	Morceaux.Reset();
	Repos.Reset();
	Finition.Reset();
	PortesFermees.Reset();
	DerniersChocs = {};
	bChocsPoses = false;
	bEmissionSale = true;
	Optiques.Reset();
	if (!NouvelEnsemble || !BuildFromSet(NouvelEnsemble))
	{
		return false;
	}
	for (const FDVKVisualNode& Noeud : NouvelEnsemble->Nodes)
	{
		if (UStaticMeshComponent* M = Cast<UStaticMeshComponent>(GetNodeComponent(Noeud.Name)))
		{
			// Les quatre optiques de la Boucan sont importées à 21 cm du sol, sous
			// le tablier. Corriger le repos avant de calculer les poses endommagées.
			if (Ensemble->GetFName() == TEXT("DA_Garrick_Boucan") && Noeud.Name == TEXT("FEUX"))
				M->AddRelativeLocation(FVector(-14., 0., 31.));
			Morceaux.Add(Noeud.Name, M);
			Repos.Add(Noeud.Name, M->GetRelativeTransform());
			for (int32 Index = 0; Index < M->GetNumMaterials(); ++Index)
			{
				if (EstOptique(M->GetMaterial(Index)))
				{
					Optiques.AddUnique(M);
				}
			}
		}
	}
	// La largeur est appliquée une seule fois à la construction. Le lacet et la rotation
	// des roues remplacent ensuite position et rotation sans accumuler de mise à l'échelle.
	if (const auto* Serie = HotPointFinitions::Serie(Ensemble->GetFName()))
	{
		for (int32 I=0; I<4; ++I)
		{
			if (auto* R = GetMorceau(FName(*FString::Printf(TEXT("ROUE_%s"),Coins[I]))))
			{
				FVector Echelle = R->GetRelativeScale3D();
				Echelle.Y *= I<2 ? Serie->LargeurAV : Serie->LargeurAR;
				R->SetRelativeScale3D(Echelle);
			}
		}
	}
	if (HotPointFinitions::Serie(Ensemble->GetFName()) && GetOwner() && GetOwner()->GetNetMode() != NM_DedicatedServer)
	{
		// Les pare-chocs et les ailes importés sont parfois des feuilles ouvertes. Rendre
		// leurs deux faces sans doubler les triangles des roues, du moteur et de l'habitacle.
		auto* Laque = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicules/Materiaux/M_LaqueParc.M_LaqueParc"));
		auto* Matiere = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicules/Materiaux/M_GarnitureParc.M_GarnitureParc"));
		for (const auto& Paire : Morceaux)
		{
			const FString Nom = Paire.Key.ToString();
			if (Nom != TEXT("CAISSE") && Nom != TEXT("CAPOT") && Nom != TEXT("COFFRE") &&
				Nom != TEXT("PORTE_G") && Nom != TEXT("PORTE_D") && !Nom.Contains(TEXT("PARECHOC")) &&
				!Nom.Contains(TEXT("BAS_DE_CAISSE")) && !Nom.Contains(TEXT("AILERON"))) continue;
			auto* M = Paire.Value.Get();
			for (int32 I=0; M && I<M->GetNumMaterials(); ++I)
			{
				auto* Base = M->GetMaterial(I);
				if (!Base) continue;
				if (Laque && Base->GetFName() == TEXT("M_PeintureVoiture")) M->SetMaterial(I, Laque);
				if (Matiere && Base->GetFName() == TEXT("M_VoitureDetail")) M->SetMaterial(I, Matiere);
			}
		}
		if (Matiere)
		{
			for (const auto& P : HotPointLivrees::Panneaux(Ensemble->GetFName()))
			{
				UStaticMeshComponent* Tole = GetMorceau(P.Nom);
				if (!Tole) continue;
				auto* L = NewObject<UProceduralMeshComponent>(GetOwner(), NAME_None, RF_Transient);
				L->SetupAttachment(Tole);
				L->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				L->SetGenerateOverlapEvents(false);
				L->SetCanEverAffectNavigation(false);
				L->SetCastShadow(false);
				// Le retrait de service ne doit masquer que les graphismes de police.
				const bool bGraphisme = P.Nom == TEXT("CAPOT") || P.Nom == TEXT("COFFRE") ||
					P.Nom == TEXT("PORTE_G") || P.Nom == TEXT("PORTE_D");
				if (bGraphisme)
				{
					L->ComponentTags.Add(TEXT("GraphismeParc"));
					L->SetCullDistance(4800.f);
				}
				else if (P.Nom.ToString().StartsWith(TEXT("ROUE_")))
					L->SetCullDistance(2300.f);
				L->SetMaterial(0, Matiere);
				L->SetProcMeshSection(0, P.Section);
				L->RegisterComponent();
				Livrees.Add(L);
			}
		}
	}
	// phares et feux : une matière dynamique par matière glTF qui a une émission (EmissiveStrength)
	Lumieres.Reset();
	LumieresBase.Reset();
	LumieresArriere.Reset();
	static const FName ParamEmission(TEXT("EmissiveStrength"));
	for (const TPair<FName, TObjectPtr<UStaticMeshComponent>>& Paire : Morceaux)
	{
		const FString Nom = Paire.Key.ToString();
		const bool bArriere = Nom.StartsWith(TEXT("FEUX"));
		if (!Paire.Value || Nom.EndsWith(TEXT("_VITRE")) || !(bArriere || Nom.StartsWith(TEXT("PHARES"))))
		{
			continue;
		}
		for (int32 Index = 0; Index < Paire.Value->GetNumMaterials(); ++Index)
		{
			UMaterialInterface* M = Paire.Value->GetMaterial(Index);
			float Base = 0.f;
			if (M && M->GetScalarParameterValue(FHashedMaterialParameterInfo(ParamEmission), Base))
			{
				if (UMaterialInstanceDynamic* Mid = Paire.Value->CreateDynamicMaterialInstance(Index, M))
				{
					Lumieres.Add(Mid);
					LumieresBase.Add(FMath::Max(Base, 1.f));
					LumieresArriere.Add(bArriere);
				}
			}
		}
	}
	bPhares = true;
	bFeuxStop = true;
	DefinirPhares(false, false);
	RayonRoueCm = FMath::Max(10.0, (double)NouvelEnsemble->WheelRadiusCm);
	for (int32 Coin = 0; Coin < 4; ++Coin)
	{
		NomRoue[Coin] = FName(*FString::Printf(TEXT("ROUE_%s"), Coins[Coin]));
		NomEtrier[Coin] = FName(*FString::Printf(TEXT("ETRIER_%s"), Coins[Coin]));
		const USceneComponent* Roue = GetNodeComponent(NomRoue[Coin]);
		ReposRoue[Coin] = Roue ? Roue->GetRelativeLocation() : FVector::ZeroVector;
		AngleRoue[Coin] = 0.0;
	}
	// la police : cadence des optiques ; la sirène (état et son) est celle de la session des sons (S1, UHotPointSonVoiture) : celle du
	// plugin reste muette (son ensemble n'a pas de son)
	bMagnetique = Police && Police->GyrophareMagnetique();
	CadenceHz = Police ? Police->CadenceHz : 2.5f;
	if (UDVKEmergencyLightsComponent* Feux = GetEmergencyLightsComponent())
	{
		Feux->SetEmergencyLights(false);
		// barre rouge et bleue comme *ROB RUN* (12/11 soir) : la couleur de la balise du plugin est unique (bleue) ; les halos pairs (côté gauche)
		// passent au rouge, les impairs restent bleus, et des deux spots dos à dos de chaque gyrophare l'un est rouge, l'autre bleu
		const FColor Rouge(255, 20, 20), Bleu(10, 60, 255);
		for (int32 I = 0; I < Feux->GetFlareCount(); ++I)
		{
			if (UPointLightComponent* Halo = Feux->GetFlareLight(I))
			{
				Halo->SetLightColor(FLinearColor::FromSRGBColor(I % 2 == 0 ? Rouge : Bleu));
			}
		}
		for (int32 B = 0; B < Feux->GetBeaconCount(); ++B)
		{
			const TArray<USpotLightComponent*> Spots = Feux->GetBeaconSpotLights(B);
			for (int32 I = 0; I < Spots.Num(); ++I)
			{
				if (Spots[I])
				{
					Spots[I]->SetLightColor(FLinearColor::FromSRGBColor(I % 2 == 0 ? Rouge : Bleu));
				}
			}
		}
	}
	bGyrophares = false;
	bSirene = false;
	bFeuxPoses = false;
	DefinirFeux(false, false);
	DefinirVersion(false);
	return true;
}

UStaticMeshComponent* UHotPointVisuel3D::GetMorceau(FName Nom) const
{
	const TObjectPtr<UStaticMeshComponent>* M = Morceaux.Find(Nom);
	return M ? M->Get() : nullptr;
}

int32 UHotPointVisuel3D::NbMorceauxVisibles() const
{
	int32 Nb = 0;
	for (const TPair<FName, TObjectPtr<UStaticMeshComponent>>& Paire : Morceaux)
	{
		Nb += Paire.Value && Paire.Value->IsVisible() ? 1 : 0;
	}
	return Nb;
}

void UHotPointVisuel3D::Peindre(const FHotPointPeinture& Caisse, const FHotPointPeinture* Portes)
{
	CouleurCaisse = Caisse.Couleur;
	bChocsPoses = false;
	auto Poser = [](UStaticMeshComponent* M, const FHotPointPeinture& P)
	{
		M->SetCustomPrimitiveDataVector4(0, FVector4(P.Couleur.R, P.Couleur.G, P.Couleur.B, P.Metal));
		M->SetCustomPrimitiveDataFloat(4, P.Rugosite);
		M->SetCustomPrimitiveDataFloat(5, P.RugositeVernis);
		M->SetCustomPrimitiveDataFloat(6, P.Paillettes);
	};
	// Certaines jantes utilisent le même matériau teintable que la tôle. Sur ces pièces seulement,
	// contraster la laque par un alliage clair ou du graphite. Les autres matériaux gardent leur texture.
	FHotPointPeinture Jante;
	Jante.Couleur = FLinearColor::FromSRGBColor(Caisse.Couleur.GetLuminance() < 0.22f
		? FColor(177, 182, 188) : FColor(82, 88, 98));
	Jante.Metal = 0.86f;
	Jante.Rugosite = 0.32f;
	Jante.RugositeVernis = 0.13f;
	Jante.Paillettes = 0.f;
	const auto* Serie = Ensemble ? HotPointFinitions::Serie(Ensemble->GetFName()) : nullptr;
	FHotPointPeinture Laque = Caisse;
	FHotPointPeinture Accent;
	if (Serie)
	{
		Laque.Metal = Serie->Metal;
		Laque.Rugosite = Serie->Satin;
		Laque.RugositeVernis = Serie->Vernis;
		Laque.Paillettes = Serie->Grain;
		Jante.Couleur = FLinearColor::FromSRGBColor(Serie->Alliage);
		Accent = Laque;
		Accent.Couleur = FLinearColor::FromSRGBColor(Serie->Accent);
		Accent.Rugosite = .4f;
		Accent.RugositeVernis = .22f;
		Accent.Paillettes = .04f;
	}
	for (const TPair<FName, TObjectPtr<UStaticMeshComponent>>& Paire : Morceaux)
	{
		if (!Paire.Value)
		{
			continue;
		}
		const FString Nom = Paire.Key.ToString();
		const bool bPorte = Nom == TEXT("PORTE_G") || Nom == TEXT("PORTE_D");
		const bool bRoue = Nom.StartsWith(TEXT("ROUE_")) || Nom.StartsWith(TEXT("KIT_ROUE_"));
		// Réserver les panneaux de service aux véhicules marqués (pas sur une civile ou la banalisée).
		bool bAccent = false;
		if (Serie)
		{
			using enum HotPointFinitions::EContraste;
			const bool bCapot = Nom == TEXT("CAPOT");
			const bool bAero = Nom.Contains(TEXT("AILERON")) || Nom.Contains(TEXT("BAS_DE_CAISSE"));
			switch (Serie->Contraste)
			{
			case Capot: bAccent = bCapot || bAero; break;
			case Aero: bAccent = bAero; break;
			case Patrouille: bAccent = Portes && (bCapot || Nom == TEXT("COFFRE")); break;
			case Rapide: bAccent = Portes && (Nom == TEXT("PARECHOC_AV") || Nom == TEXT("PARECHOC_AR") || bAero); break;
			case Historique: bAccent = Portes && bCapot; break;
			default: break;
			}
		}
		// Sur certains imports, les sièges ou la planche de bord reprennent la peinture.
		const bool bHabitacle = Serie && (Nom == TEXT("INTERIEUR") || Nom == TEXT("VOLANT"));
		FHotPointPeinture Garniture;
		if (bHabitacle)
		{
			Garniture.Couleur = FLinearColor::FromSRGBColor(FColor(46,49,54));
			Garniture.Metal = .03f;
			Garniture.Rugosite = .68f;
			Garniture.RugositeVernis = .58f;
		}
		const auto& P = bHabitacle ? Garniture : bRoue ? Jante : bPorte && Portes ? *Portes : bAccent ? Accent : Laque;
		Poser(Paire.Value, P);
		Finition.Add(Paire.Key, FVector(P.Rugosite, P.RugositeVernis, P.Paillettes));
	}
}

void UHotPointVisuel3D::DefinirVersion(bool bNouvelle)
{
	bPreparee = bNouvelle;
	// Les pare-chocs arrière ajourés laissaient voir le vide à travers le passage
	// de roue. Ne remplacer que les panneaux complets sur ces carrosseries.
	const FName Modele = Ensemble ? Ensemble->GetFName() : NAME_None;
	auto KitAjuste = [Modele](const FString& Piece)
	{
		if (Piece == TEXT("PARECHOC_AR") && (Modele == TEXT("DA_Volute_Vrille") ||
			Modele == TEXT("DA_Volute_Rebond") || Modele == TEXT("DA_Volute_Boucle") ||
			Modele == TEXT("DA_Embrun_Frisson"))) return false;
		if (Piece == TEXT("BAS_DE_CAISSE") && (Modele == TEXT("DA_Volute_Boucle") ||
			Modele == TEXT("DA_Volute_Vrille"))) return false;
		if (Piece == TEXT("AILERON") && (Modele == TEXT("DA_Volute_Rebond") ||
			Modele == TEXT("DA_Kestrane_Alibi"))) return false;
		return true;
	};
	// les morceaux remplacés par une pièce : X et X_VITRE quand KIT_X existe
	TSet<FString> Remplaces;
	for (const TPair<FName, TObjectPtr<UStaticMeshComponent>>& Paire : Morceaux)
	{
		const FString Nom = Paire.Key.ToString();
		if (Nom.StartsWith(TEXT("KIT_")) && !Nom.EndsWith(TEXT("_VITRE")))
		{
			if (KitAjuste(Nom.Mid(4))) Remplaces.Add(Nom.Mid(4));
		}
	}
	for (const TPair<FName, TObjectPtr<UStaticMeshComponent>>& Paire : Morceaux)
	{
		if (!Paire.Value)
		{
			continue;
		}
		FString Nom = Paire.Key.ToString();
		const bool bKit = Nom.StartsWith(TEXT("KIT_"));
		FString Base = bKit ? Nom.Mid(4) : Nom;
		Base.RemoveFromEnd(TEXT("_VITRE"));
		bool bMontre = bKit ? bPreparee && Remplaces.Contains(Base) : !(bPreparee && Remplaces.Contains(Base));
		if (Nom == TEXT("GYROPHARE") && bMagnetique)
		{
			bMontre = bGyrophares;   // la banalisée : le gyrophare n'est sur le toit que feux allumés
		}
		if (!bEnService && (Nom.StartsWith(TEXT("RAMPE")) || Nom.StartsWith(TEXT("INSCRIPTION")) || Nom == TEXT("GYROPHARE")))
		{
			bMontre = false;   // ni rampe ni « POLICE » sur une voiture qui n'est pas de police en service
		}
		Paire.Value->SetVisibility(bMontre && !bCache);
	}
	const auto* Serie = HotPointFinitions::Serie(Modele);
	const bool bMarquee = Serie && (Serie->Contraste == HotPointFinitions::EContraste::Patrouille ||
		Serie->Contraste == HotPointFinitions::EContraste::Rapide || Serie->Contraste == HotPointFinitions::EContraste::Historique);
	for (const auto& L : Livrees)
	{
		if (L.IsValid())
		{
			const auto* Tole = L->GetAttachParent();
			L->SetVisibility(Tole && Tole->IsVisible() && (!bMarquee || bEnService || !L->ComponentHasTag(TEXT("GraphismeParc"))));
		}
	}
}

void UHotPointVisuel3D::DefinirService(bool bNouveauEnService)
{
	if (bNouveauEnService == bEnService)
	{
		return;
	}
	bEnService = bNouveauEnService;
	DefinirVersion(bPreparee);
}

void UHotPointVisuel3D::DefinirFeux(bool bNouveauxGyrophares, bool bNouvelleSirene)
{
	if (bFeuxPoses && bNouveauxGyrophares == bGyrophares && bNouvelleSirene == bSirene)
	{
		return;
	}
	bFeuxPoses = true;
	bGyrophares = bNouveauxGyrophares;
	bSirene = bNouvelleSirene;
	SetEmergencyLights(bGyrophares);
	SetSiren(false);   // son de sirène : S1
	for (UStaticMeshComponent* M : Optiques)
	{
		if (M)
		{
			M->SetCustomPrimitiveDataFloat(8, bGyrophares ? 1.f : 0.f);
			M->SetCustomPrimitiveDataFloat(9, CadenceHz);
		}
	}
	if (bMagnetique)
	{
		DefinirVersion(bPreparee);
	}
}

void UHotPointVisuel3D::PoserRoues(const FVector CentresParent[4], double BraquageDeg, double VitesseCmS, float Delta)
{
	const FTransform Propre = GetRelativeTransform();
	const double Echelle = FMath::Max(0.01, Propre.GetScale3D().X);
	for (int32 Coin = 0; Coin < 4; ++Coin)
	{
		// le centre voulu, dans le repère de ce composant ; la roue tourne de la distance parcourue sur son rayon (vers l'avant : haut
		// de la roue vers l'avant, tangage négatif)
		const FVector Centre = Propre.InverseTransformPosition(CentresParent[Coin]);
		AngleRoue[Coin] = FMath::Fmod(AngleRoue[Coin] - FMath::RadiansToDegrees(VitesseCmS * Delta / (RayonRoueCm * Echelle)), 360.0);
		const double Braquage = Coin < 2 ? BraquageDeg : 0.0;
		const FQuat Braque(FRotator(0.0, Braquage, 0.0));
		if (USceneComponent* Roue = GetNodeComponent(NomRoue[Coin]))
		{
			Roue->SetRelativeLocationAndRotation(Centre, Braque * FQuat(FRotator(AngleRoue[Coin], 0.0, 0.0)));
		}
		if (USceneComponent* Etrier = GetNodeComponent(NomEtrier[Coin]))
		{
			Etrier->SetRelativeLocationAndRotation(Centre, Braque);
		}
	}
}

void UHotPointVisuel3D::OuvrirPorte(bool Droite, float Part)
{
	// Le panneau et sa vitre ont la même charnière dans les ensembles détaillés.
	for (const auto& Paire : PortesFermees)
	{
		if (Paire.Key.ToString().Contains(TEXT("PORTE_D")) != Droite) continue;
		if (auto* M = GetMorceau(Paire.Key))
		{
			const FQuat Lacet(FRotator(0, (Droite ? -61.f : 61.f) * Part, 0));
			M->SetRelativeRotation(Lacet * Paire.Value.GetRotation());
		}
	}
}

void UHotPointVisuel3D::AppliquerChocs(const FHotPointDegatsVisibles& Chocs)
{
	if (bChocsPoses && DerniersChocs == Chocs) return;
	bChocsPoses = true;
	DerniersChocs = Chocs;
	bEmissionSale = true;
	for (const auto& Paire : Repos)
	{
		const FName Cle = Paire.Key;
		auto* M = GetMorceau(Cle);
		if (!M) continue;
		const FString N = Cle.ToString();
		const bool PorteG = N.Contains(TEXT("PORTE_G"));
		const bool PorteD = N.Contains(TEXT("PORTE_D"));
		const bool Capot = N.Contains(TEXT("CAPOT"));
		const bool Coffre = N.Contains(TEXT("COFFRE"));
		const bool Avant = N.Contains(TEXT("PARECHOC_AV")) || N.StartsWith(TEXT("PHARES"));
		const bool Arriere = N.Contains(TEXT("PARECHOC_AR")) || N.StartsWith(TEXT("FEUX"));
		const bool Caisse = N == TEXT("CAISSE");
		if (!(Avant || Arriere || Capot || Coffre || PorteG || PorteD || Caisse)) continue;
		const float Force = (PorteG ? Chocs.Gauche : PorteD ? Chocs.Droite : (Avant || Capot) ? Chocs.Avant :
			Caisse ? (255 - Chocs.Vie) : Chocs.Arriere) / 255.f;
		const float Usure = Chocs.Etat >= 2 ? 1.f : Force;
		if (const auto* F = Finition.Find(Cle))
		{
			M->SetCustomPrimitiveDataFloat(4, FMath::Lerp(float(F->X), 0.81f, Usure));
			M->SetCustomPrimitiveDataFloat(5, FMath::Lerp(float(F->Y), 0.62f, Usure));
			M->SetCustomPrimitiveDataFloat(6, float(F->Z) * (1.f - Usure));
		}
		if (Caisse) continue;
		FTransform Pose = Paire.Value;
		if (PorteG || PorteD)
		{
			Pose.AddToTranslation(FVector(0, (PorteG ? 3.2f : -3.2f) * Force, -1.6f * Force));
			PortesFermees.Add(Cle, Pose);
		}
		else if (Capot || Coffre)
		{
			Pose.SetRotation(FRotator((Capot ? 5.2f : -4.1f) * Force, 0, Force * 1.4f).Quaternion() * Pose.GetRotation());
		}
		else Pose.AddToTranslation(FVector((Avant ? -7.f : 7.f) * Force, 0, -3.5f * Force));
		M->SetRelativeTransform(Pose);
	}
}

void UHotPointVisuel3D::DefinirPhares(bool bNuit, bool bFrein, bool bJour)
{
	if (!bEmissionSale && bNuit == bPhares && bFrein == bFeuxStop && bJour == bDiurnes)
	{
		return;
	}
	bEmissionSale = false;
	bDiurnes = bJour;
	bPhares = bNuit;
	bFeuxStop = bFrein;
	// de jour, éteints ; la nuit, phares pleins et feux arrière en veilleuse (60 %) ; au freinage, feux arrière à 160 % (comme les feux
	// de GTA V et de Forza : la veilleuse et le stop se distinguent de loin)
	static const FName ParamEmission(TEXT("EmissiveStrength"));
	for (int32 Index = 0; Index < Lumieres.Num(); ++Index)
	{
		if (UMaterialInstanceDynamic* Mid = Lumieres[Index])
		{
			const float Etat = (LumieresArriere[Index] ? DerniersChocs.Arriere : DerniersChocs.Avant) / 255.f;
			const float Intensite = LumieresArriere[Index] ? (bFeuxStop ? 3.2f : bPhares ? 0.78f : bDiurnes ? 0.24f : 0.f)
				: (bPhares ? 1.75f : bDiurnes ? 0.42f : 0.f);
			const float Facteur = DerniersChocs.Etat ? 0.f : Intensite * (1.f - 0.92f * Etat * Etat);
			Mid->SetScalarParameterValue(ParamEmission, LumieresBase[Index] * Facteur);
		}
	}
}

void UHotPointVisuel3D::Cacher(bool bCacher)
{
	if (bCacher == bCache)
	{
		return;
	}
	bCache = bCacher;
	DefinirVersion(bPreparee);
}
