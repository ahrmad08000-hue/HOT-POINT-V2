// Les réglages des armes à feu : voir HotPointArmesDonnees.h

#include "Weapons/HotPointArmesDonnees.h"
#include "Data/HotPointTableCsv.h"
#include "Data/HotPointTablesJeu.h"
#include "HotPoint.h"
#include "AnimationRuntime.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"

namespace
{
	const FName EtiquettePiece(TEXT("HotPointPieceArme"));

	/** Les pièces « chemin@os » d'une colonne `pieces` */
	TArray<TPair<FString, FName>> LirePieces(const FString& Pieces)
	{
		TArray<TPair<FString, FName>> Resultat;
		TArray<FString> Morceaux;
		Pieces.ParseIntoArray(Morceaux, TEXT("|"), true);
		for (FString M : Morceaux)
		{
			M.TrimStartAndEndInline();
			FString Chemin, Os;
			if (M.Split(TEXT("@"), &Chemin, &Os))
			{
				Resultat.Add({ Chemin.TrimStartAndEnd(), FName(*Os.TrimStartAndEnd()) });
			}
		}
		return Resultat;
	}
}

float FHotPointMotifRecul::LireMotif(const FString& Motif, int32 Index, float Defaut)
{
	TArray<FString> Valeurs;
	Motif.ParseIntoArray(Valeurs, TEXT("|"), true);
	return Valeurs.Num() > 0 ? FCString::Atof(*Valeurs[FMath::Clamp(Index, 0, Valeurs.Num() - 1)].TrimStartAndEnd()) : Defaut;
}

int32 FHotPointMotifRecul::Rang(const FHotPointLigneArmeTir& T, float CadenceParS, double Maintenant) const
{
	// après le délai sans tirer, le motif recule au rythme de la cadence (comme la récupération du pack TPS)
	const double Ecart = Maintenant - DernierTirS;
	const float Reste = Ecart > T.recul_retour_delai_s
		? FMath::Max(0.f, TirsMotif - static_cast<float>((Ecart - T.recul_retour_delai_s) * FMath::Max(CadenceParS, 0.1f)))
		: TirsMotif;
	return FMath::FloorToInt(Reste);
}

FRotator FHotPointMotifRecul::Tirer(const FHotPointLigneArmeTir& T, float CadenceParS, double Maintenant, float AlphaVisee, int32 Graine)
{
	const int32 K = Rang(T, CadenceParS, Maintenant);
	const float Facteur = FMath::Lerp(1.f, T.recul_visee_pct / 100.f, FMath::Clamp(AlphaVisee, 0.f, 1.f));
	const float Hasard = FMath::Max(0.f, T.recul_aleatoire_pct) / 100.f;
	FRandomStream Flux(Graine);
	FRotator Coup = FRotator::ZeroRotator;
	Coup.Pitch = T.recul_vertical_deg * Facteur * LireMotif(T.recul_motif_v, K, 1.f) * (1.f + 0.15f * Hasard * Flux.FRandRange(-1.f, 1.f));
	Coup.Yaw = Facteur * (T.recul_vertical_deg * LireMotif(T.recul_motif_h, K, 0.f) + T.recul_horizontal_deg * Hasard * Flux.FRandRange(-1.f, 1.f));
	TirsMotif = static_cast<float>(K) + 1.f;
	DernierTirS = Maintenant;
	return Coup;
}

FHotPointTableCsv& HotPointArmesDonnees::TableTir()
{
	static FHotPointTableCsv Instance(TEXT("/Game/Armes/Donnees/DT_ArmesTir.DT_ArmesTir"), TEXT("Data/Armes_Tir.csv"), &FHotPointLigneArmeTir::StaticStruct);
	return Instance;
}

FHotPointTableCsv& HotPointArmesDonnees::TableVisuels()
{
	static FHotPointTableCsv Instance(TEXT("/Game/Armes/Donnees/DT_ArmesVisuels.DT_ArmesVisuels"), TEXT("Data/Armes_Visuels.csv"), &FHotPointLigneArmeVisuel::StaticStruct);
	return Instance;
}

FHotPointTableCsv& HotPointArmesDonnees::TableReglages()
{
	static FHotPointTableCsv Instance(TEXT("/Game/Armes/Donnees/DT_ArmesReglages.DT_ArmesReglages"), TEXT("Data/Armes_Reglages.csv"), &FHotPointLigneArmesReglages::StaticStruct);
	return Instance;
}

UScriptStruct* HotPointArmesDonnees::StructureTir()
{
	return FHotPointLigneArmeTir::StaticStruct();
}

UScriptStruct* HotPointArmesDonnees::StructureVisuels()
{
	return FHotPointLigneArmeVisuel::StaticStruct();
}

UScriptStruct* HotPointArmesDonnees::StructureReglages()
{
	return FHotPointLigneArmesReglages::StaticStruct();
}

bool HotPointArmesDonnees::TrouverTir(FName Arme, FHotPointLigneArmeTir& LigneOut)
{
	return !Arme.IsNone() && TableTir().TrouverLigne(Arme, &LigneOut);
}

bool HotPointArmesDonnees::TrouverVisuel(FName Arme, FHotPointLigneArmeVisuel& LigneOut)
{
	return !Arme.IsNone() && TableVisuels().TrouverLigne(Arme, &LigneOut);
}

const FHotPointLigneArmesReglages& HotPointArmesDonnees::Reglages()
{
	// relue au plus une fois par seconde (le CSV peut changer dans l'éditeur ; la lecture est appelée à chaque image par l'affichage)
	static FHotPointLigneArmesReglages Cache;
	static double LuA = -1.0e9;
	static bool bSignale = false;
	const double Maintenant = FPlatformTime::Seconds();
	if (Maintenant - LuA > 1.0)
	{
		LuA = Maintenant;
		FHotPointLigneArmesReglages Lue;
		if (TableReglages().TrouverLigne(TEXT("REGLAGES"), &Lue))
		{
			Cache = Lue;
		}
		else if (!bSignale)
		{
			bSignale = true;
			UE_LOG(LogHotPoint, Warning, TEXT("Armes : ligne REGLAGES introuvable (Data/Armes_Reglages.csv) : valeurs par défaut"));
		}
	}
	return Cache;
}

FText HotPointArmesDonnees::NomAffiche(FName Arme)
{
	FHotPointLigneArmeVisuel V;
	if (TrouverVisuel(Arme, V) && !V.nom_affiche.IsEmpty())
	{
		return FText::FromString(V.nom_affiche);
	}
	return FText::FromName(Arme);
}

FString HotPointArmesDonnees::UnChemin(const FString& Chemins, int32 Graine)
{
	TArray<FString> Morceaux;
	Chemins.ParseIntoArray(Morceaux, TEXT("|"), true);
	for (FString& M : Morceaux)
	{
		M.TrimStartAndEndInline();
	}
	Morceaux.RemoveAll([](const FString& M) { return M.IsEmpty(); });
	if (Morceaux.Num() == 0)
	{
		return FString();
	}
	return Morceaux[static_cast<uint32>(Graine) % static_cast<uint32>(Morceaux.Num())];
}

void HotPointArmesDonnees::MonterPieces(USkeletalMeshComponent* Carcasse, const FString& Pieces, TFunctionRef<void(UPrimitiveComponent*)> Preparer)
{
	if (!Carcasse || Pieces.IsEmpty())
	{
		return;
	}
	for (const TPair<FString, FName>& Piece : LirePieces(Pieces))
	{
		UStaticMesh* Maillage = LoadObject<UStaticMesh>(nullptr, *Piece.Key, nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Maillage)
		{
			UE_LOG(LogHotPoint, Warning, TEXT("Armes : pièce introuvable '%s' (Data/Armes_Visuels.csv, colonne pieces)"), *Piece.Key);
			continue;
		}
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Carcasse->GetOwner());
		C->SetStaticMesh(Maillage);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCanEverAffectNavigation(false);
		C->SetGenerateOverlapEvents(false);
		C->ComponentTags.Add(EtiquettePiece);
		C->SetupAttachment(Carcasse, Piece.Value);
		Preparer(C);
		C->RegisterComponent();
	}
}

void HotPointArmesDonnees::PourArmeEtPieces(USceneComponent* Arme, TFunctionRef<void(UPrimitiveComponent*)> Faire)
{
	if (!Arme)
	{
		return;
	}
	if (UPrimitiveComponent* Prim = Cast<UPrimitiveComponent>(Arme))
	{
		Faire(Prim);
	}
	for (USceneComponent* Enfant : Arme->GetAttachChildren())
	{
		UPrimitiveComponent* Prim = Cast<UPrimitiveComponent>(Enfant);
		if (Prim && Prim->ComponentTags.Contains(EtiquettePiece))
		{
			Faire(Prim);
		}
	}
}

void HotPointArmesDonnees::DemonterPieces(USceneComponent* Arme)
{
	if (!Arme)
	{
		return;
	}
	TArray<USceneComponent*> Enfants = Arme->GetAttachChildren();
	for (USceneComponent* Enfant : Enfants)
	{
		if (Enfant && Enfant->ComponentTags.Contains(EtiquettePiece))
		{
			Enfant->DestroyComponent();
		}
	}
}

FBox HotPointArmesDonnees::BoiteArme(const USkeletalMesh* Carcasse, const FString& Pieces)
{
	if (!Carcasse)
	{
		return FBox(ForceInit);
	}
	FBox Boite = Carcasse->GetBounds().GetBox();
	const FReferenceSkeleton& Ref = Carcasse->GetRefSkeleton();
	for (const TPair<FString, FName>& Piece : LirePieces(Pieces))
	{
		const UStaticMesh* Maillage = LoadObject<UStaticMesh>(nullptr, *Piece.Key, nullptr, LOAD_NoWarn | LOAD_Quiet);
		const int32 Os = Ref.FindBoneIndex(Piece.Value);
		if (Maillage && Os != INDEX_NONE)
		{
			Boite += Maillage->GetBoundingBox().TransformBy(FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref, Os));
		}
	}
	return Boite;
}
