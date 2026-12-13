// La voiture détaillée à l'écran (HotPointVisuel3D.h).

#include "Vehicles/Habillage/HotPointVisuel3D.h"
#include "HotPoint.h"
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
	Ensemble = NouvelEnsemble;
	Morceaux.Reset();
	Optiques.Reset();
	if (!NouvelEnsemble || !BuildFromSet(NouvelEnsemble))
	{
		return false;
	}
	for (const FDVKVisualNode& Noeud : NouvelEnsemble->Nodes)
	{
		if (UStaticMeshComponent* M = Cast<UStaticMeshComponent>(GetNodeComponent(Noeud.Name)))
		{
			Morceaux.Add(Noeud.Name, M);
			for (int32 Index = 0; Index < M->GetNumMaterials(); ++Index)
			{
				if (EstOptique(M->GetMaterial(Index)))
				{
					Optiques.AddUnique(M);
				}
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
	auto Poser = [](UStaticMeshComponent* M, const FHotPointPeinture& P)
	{
		M->SetCustomPrimitiveDataVector4(0, FVector4(P.Couleur.R, P.Couleur.G, P.Couleur.B, P.Metal));
		M->SetCustomPrimitiveDataFloat(4, P.Rugosite);
		M->SetCustomPrimitiveDataFloat(5, P.RugositeVernis);
		M->SetCustomPrimitiveDataFloat(6, P.Paillettes);
	};
	for (const TPair<FName, TObjectPtr<UStaticMeshComponent>>& Paire : Morceaux)
	{
		if (!Paire.Value)
		{
			continue;
		}
		const FString Nom = Paire.Key.ToString();
		const bool bPorte = Nom == TEXT("PORTE_G") || Nom == TEXT("PORTE_D");
		Poser(Paire.Value, bPorte && Portes ? *Portes : Caisse);
	}
}

void UHotPointVisuel3D::DefinirVersion(bool bNouvelle)
{
	bPreparee = bNouvelle;
	// les morceaux remplacés par une pièce : X et X_VITRE quand KIT_X existe
	TSet<FString> Remplaces;
	for (const TPair<FName, TObjectPtr<UStaticMeshComponent>>& Paire : Morceaux)
	{
		const FString Nom = Paire.Key.ToString();
		if (Nom.StartsWith(TEXT("KIT_")) && !Nom.EndsWith(TEXT("_VITRE")))
		{
			Remplaces.Add(Nom.Mid(4));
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
		bool bMontre = bKit ? bPreparee : !(bPreparee && Remplaces.Contains(Base));
		if (Nom == TEXT("GYROPHARE") && bMagnetique)
		{
			bMontre = bGyrophares;   // la banalisée : le gyrophare n'est sur le toit que feux allumés
		}
		if (!bEnService && (Nom.StartsWith(TEXT("RAMPE")) || Nom.StartsWith(TEXT("INSCRIPTION"))))
		{
			bMontre = false;   // ni rampe ni « POLICE » sur une voiture qui n'est pas de police en service
		}
		Paire.Value->SetVisibility(bMontre && !bCache);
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

void UHotPointVisuel3D::DefinirPhares(bool bNuit, bool bFrein)
{
	if (bNuit == bPhares && bFrein == bFeuxStop)
	{
		return;
	}
	bPhares = bNuit;
	bFeuxStop = bFrein;
	// de jour, éteints ; la nuit, phares pleins et feux arrière en veilleuse (60 %) ; au freinage, feux arrière à 160 % (comme les feux
	// de GTA V et de Forza : la veilleuse et le stop se distinguent de loin)
	static const FName ParamEmission(TEXT("EmissiveStrength"));
	for (int32 Index = 0; Index < Lumieres.Num(); ++Index)
	{
		if (UMaterialInstanceDynamic* Mid = Lumieres[Index])
		{
			const float Facteur = LumieresArriere[Index] ? (bFeuxStop ? 1.6f : (bPhares ? 0.6f : 0.f)) : (bPhares ? 1.f : 0.f);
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
