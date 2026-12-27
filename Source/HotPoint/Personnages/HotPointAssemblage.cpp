// Personnalisation des joueurs (TP1) : construire les pièces d'un personnage chez un client. Voir HotPointAssemblage.h

#include "Personnages/HotPointAssemblage.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "HotPoint.h"
#include "UI/HotPointTextes.h"

/**
 * Data/Personnages/MatieresCopies.csv (Tools/personnages/matieres_morph.py) : la copie, à nous, d'une matière de pack qui n'accepte pas la
 * corpulence. Sans elle, le moteur met son gris par défaut sur la tenue de tout joueur mince ou fort. Rien si la matière convient.
 */
static UMaterialInterface* CopieDeforme(const UMaterialInterface* Matiere)
{
	static TMap<FString, FString> Copies;
	static bool bLu = false;
	if (!bLu)
	{
		bLu = true;
		TArray<TMap<FString, FString>> Lignes;
		HotPointUI::LireCsv(TEXT("Data/Personnages/MatieresCopies.csv"), Lignes);
		for (const TMap<FString, FString>& L : Lignes) { Copies.Add(HotPointUI::Chaine(L, TEXT("Name")), HotPointUI::Chaine(L, TEXT("copie"))); }
	}
	const FString* Copie = Matiere ? Copies.Find(Matiere->GetOutermost()->GetName()) : nullptr;
	return Copie ? LoadObject<UMaterialInterface>(nullptr, *(*Copie + TEXT(".") + FPaths::GetBaseFilename(*Copie))) : nullptr;
}

FName HotPointAssemblage::EtiquettePiece()
{
	return TEXT("HotPoint.Piece");
}

FName HotPointAssemblage::EtiquettePeau()
{
	return TEXT("HotPoint.Peau");
}

FName HotPointAssemblage::EtiquettePoils()
{
	return TEXT("HotPoint.Poils");
}

FLinearColor HotPointAssemblage::ValeursCheveux(uint8 Couleur)
{
	const TArray<FHotPointLigneCouleurCheveux> Couleurs = HotPointPersonnages::ToutesLesCouleursCheveux();
	if (!Couleurs.IsValidIndex(Couleur))
	{
		return FLinearColor(0.02f, 0.018f, 0.016f, 1.f);
	}
	return FLinearColor(Couleurs[Couleur].r, Couleurs[Couleur].g, Couleurs[Couleur].b, 1.f);
}

FVector4f HotPointAssemblage::ValeursPeau(uint8 Peau)
{
	const TArray<FHotPointLignePeau> Peaux = HotPointPersonnages::ToutesLesPeaux();
	if (!Peaux.IsValidIndex(Peau))
	{
		return FVector4f(1.f, 1.f, 1.f, 0.f);
	}
	const FHotPointLignePeau& Ligne = Peaux[Peau];
	return FVector4f(Ligne.r, Ligne.g, Ligne.b, Ligne.melange);
}

TArray<USkeletalMeshComponent*> HotPointAssemblage::Pieces(const AActor* Acteur)
{
	TArray<USkeletalMeshComponent*> Resultat;
	if (!Acteur)
	{
		return Resultat;
	}
	TArray<USkeletalMeshComponent*> Tous;
	Acteur->GetComponents<USkeletalMeshComponent>(Tous);
	for (USkeletalMeshComponent* Composant : Tous)
	{
		if (Composant && Composant->ComponentHasTag(EtiquettePiece()))
		{
			Resultat.Add(Composant);
		}
	}
	return Resultat;
}

void HotPointAssemblage::PreparerMeneur(USkeletalMeshComponent* Meneur)
{
	if (!Meneur)
	{
		return;
	}
	static const TCHAR* CheminManny = TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple");
	USkeletalMesh* Manny = LoadObject<USkeletalMesh>(nullptr, CheminManny);
	if (Manny && Meneur->GetSkeletalMeshAsset() != Manny)
	{
		// même squelette (SK_Mannequin) : l'animation du personnage continue telle quelle
		Meneur->SetSkeletalMeshAsset(Manny);
	}
}

void HotPointAssemblage::PreparerMeneur(ACharacter* Personnage)
{
	PreparerMeneur(Personnage ? Personnage->GetMesh() : nullptr);
}

void HotPointAssemblage::Ajuster(USkeletalMeshComponent* Meneur, const FHotPointApparence& Apparence)
{
	if (!Meneur)
	{
		return;
	}
	const FVector4f Peau = ValeursPeau(Apparence.Peau);
	for (USkeletalMeshComponent* Piece : Pieces(Meneur->GetOwner()))
	{
		if (Piece->ComponentHasTag(EtiquettePeau()))
		{
			Piece->SetCustomPrimitiveDataVector4(0, FVector4(Peau));
		}
	}
	// cheveux et barbe : la matière du pack (M_Hair_Master) a deux couleurs réglables, la racine et la pointe ; une matière
	// dynamique par pièce (2 au plus par joueur), la racine un peu plus sombre
	const FLinearColor Pointe = ValeursCheveux(Apparence.CouleurCheveux);
	const FLinearColor Racine = Pointe * 0.6f;
	for (USkeletalMeshComponent* Piece : Pieces(Meneur->GetOwner()))
	{
		if (!Piece->ComponentHasTag(EtiquettePoils()))
		{
			continue;
		}
		for (int32 Index = 0; Index < Piece->GetNumMaterials(); ++Index)
		{
			UMaterialInstanceDynamic* Dynamique = Cast<UMaterialInstanceDynamic>(Piece->GetMaterial(Index));
			if (!Dynamique && Piece->GetMaterial(Index))
			{
				Dynamique = Piece->CreateDynamicMaterialInstance(Index);
			}
			if (Dynamique)
			{
				Dynamique->SetVectorParameterValue(TEXT("RootColor"), Racine);
				Dynamique->SetVectorParameterValue(TEXT("TipColor"), Pointe);
			}
		}
	}

	// corpulence : posée sur le meneur, recopiée sur chaque pièce qui a ces morphs (jamais pendant la construction de l'acteur)
	float Mince = 0.f;
	float Fort = 0.f;
	HotPointPersonnages::PoidsMorphs(Apparence.Corpulence, Mince, Fort);
	Meneur->SetMorphTarget(HotPointPersonnages::NomMorphMince(), Mince);
	Meneur->SetMorphTarget(HotPointPersonnages::NomMorphFort(), Fort);
}

void HotPointAssemblage::Ajuster(ACharacter* Personnage, const FHotPointApparence& Apparence)
{
	Ajuster(Personnage ? Personnage->GetMesh() : nullptr, Apparence);
}

int32 HotPointAssemblage::PoserBarrettes(USkeletalMeshComponent* Meneur, int32 Grade)
{
	AActor* Proprietaire = Meneur ? Meneur->GetOwner() : nullptr;
	if (!Proprietaire || Proprietaire->GetNetMode() == NM_DedicatedServer) { return 0; }
	// cousues sur cette chemise-là (Tools/personnages_coudre_barrettes.py : ses os, ses poids) : elles ne vont sur aucun autre haut
	static const FName Chemise(TEXT("SKM_Police_Shirt_Blue"));
	static const FName Etiquette(TEXT("HotPoint.Barrettes"));
	const USkeletalMeshComponent* Haut = nullptr;
	USkeletalMeshComponent* Barrettes = nullptr;
	for (USkeletalMeshComponent* Piece : Pieces(Proprietaire))
	{
		if (Piece->ComponentHasTag(Etiquette)) { Barrettes = Piece; }
		else if (Piece->GetSkeletalMeshAsset() && Piece->GetSkeletalMeshAsset()->GetFName() == Chemise) { Haut = Piece; }
	}
	USkeletalMesh* Maillage = Haut && Grade >= 1 && Grade <= 7
		? LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("/Game/Personnages/Grades/SKM_Barrettes_%d.SKM_Barrettes_%d"), Grade, Grade)) : nullptr;
	if (!Maillage)
	{
		if (Barrettes)
		{
			Proprietaire->RemoveInstanceComponent(Barrettes);
			Barrettes->DestroyComponent();
		}
		return 0;
	}
	if (Barrettes)
	{
		if (Barrettes->GetSkeletalMeshAsset() != Maillage) { Barrettes->SetSkeletalMeshAsset(Maillage); }
		return 1;
	}
	// une pièce de la tenue comme les autres : retirée, cachée et montrée avec elles
	Barrettes = NewObject<USkeletalMeshComponent>(Proprietaire, NAME_None, RF_Transient);
	Barrettes->ComponentTags.Add(EtiquettePiece());
	Barrettes->ComponentTags.Add(Etiquette);
	Barrettes->SetSkeletalMeshAsset(Maillage);
	Barrettes->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Barrettes->SetGenerateOverlapEvents(false);
	Barrettes->bUseBoundsFromLeaderPoseComponent = true;
	Barrettes->SetCastShadow(false);
	Barrettes->SetCullDistance(7000.f); // illisible au-delà ; les jumelles reconnaissent un grade à 60 m (GDD 11)
	Barrettes->SetFirstPersonPrimitiveType(Haut->FirstPersonPrimitiveType);
	Barrettes->SetOwnerNoSee(Haut->bOwnerNoSee);
	Barrettes->SetupAttachment(Meneur);
	Barrettes->RegisterComponent();
	Proprietaire->AddInstanceComponent(Barrettes);
	Barrettes->SetLeaderPoseComponent(Meneur, true);
	return 1;
}

void HotPointAssemblage::Retirer(USkeletalMeshComponent* Meneur)
{
	AActor* Proprietaire = Meneur ? Meneur->GetOwner() : nullptr;
	if (!Proprietaire)
	{
		return;
	}
	for (USkeletalMeshComponent* Piece : Pieces(Proprietaire))
	{
		Proprietaire->RemoveInstanceComponent(Piece);
		Piece->DestroyComponent();
	}
	Meneur->SetVisibility(true, false);
}

void HotPointAssemblage::Retirer(ACharacter* Personnage)
{
	Retirer(Personnage ? Personnage->GetMesh() : nullptr);
}

int32 HotPointAssemblage::Habiller(USkeletalMeshComponent* Meneur, const FHotPointApparence& Apparence, bool bVueDuCorps)
{
	AActor* Proprietaire = Meneur ? Meneur->GetOwner() : nullptr;
	if (!Proprietaire || Proprietaire->GetNetMode() == NM_DedicatedServer)
	{
		return 0;
	}

	Retirer(Meneur);
	int32 Nombre = 0;
	for (const FHotPointLignePiece& Ligne : HotPointPersonnages::PiecesDe(Apparence))
	{
		// chargement immédiat : quelques pièces à l'arrivée d'un joueur (à passer en chargement en tâche de fond si l'à-coup se voit)
		USkeletalMesh* Maillage = LoadObject<USkeletalMesh>(nullptr, *Ligne.maillage);
		if (!Maillage)
		{
			UE_LOG(LogHotPoint, Warning, TEXT("TP1 : maillage introuvable pour la pièce %s : %s"), *Ligne.Nom.ToString(), *Ligne.maillage);
			continue;
		}

		const FName Nom = MakeUniqueObjectName(Proprietaire, USkeletalMeshComponent::StaticClass(), FName(*FString::Printf(TEXT("Piece_%s"), *Ligne.emplacement.ToString())));
		USkeletalMeshComponent* Piece = NewObject<USkeletalMeshComponent>(Proprietaire, Nom, RF_Transient);
		Piece->ComponentTags.Add(EtiquettePiece());
		Piece->SetSkeletalMeshAsset(Maillage);
		Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Piece->SetGenerateOverlapEvents(false);
		Piece->bUseBoundsFromLeaderPoseComponent = true;
		// vue par les autres (et son ombre) ; invisible pour son propriétaire, comme le mannequin : PrimitiveComponent.h:153-161
		if (!bVueDuCorps)
		{
			Piece->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::WorldSpaceRepresentation);
		}
		else
		{
			Piece->bCastHiddenShadow = true;       // cachée à son joueur quand il vise (VueDesYeux), son ombre reste
		}
		const TArray<FSkeletalMaterial>& Emplacements = Maillage->GetMaterials();
		if (!Ligne.matiere.IsEmpty())
		{
			if (UMaterialInterface* Matiere = LoadObject<UMaterialInterface>(nullptr, *Ligne.matiere))
			{
				for (int32 Index = 0; Index < Emplacements.Num(); ++Index)
				{
					Piece->SetMaterial(Index, Matiere);
				}
			}
			else
			{
				UE_LOG(LogHotPoint, Warning, TEXT("TP1 : matière introuvable pour la pièce %s : %s"), *Ligne.Nom.ToString(), *Ligne.matiere);
			}
		}
		if (Ligne.peau == 1)
		{
			Piece->ComponentTags.Add(EtiquettePeau());
			// la matière de peau, seulement dans les emplacements de peau (MatieresPeau.csv) : yeux, dents, sourcils gardent la leur
			for (int32 Index = 0; Index < Emplacements.Num(); ++Index)
			{
				FHotPointLigneMatierePeau MatierePeau;
				if (HotPointPersonnages::TrouverMatierePeau(Emplacements[Index].MaterialSlotName, MatierePeau))
				{
					if (UMaterialInterface* Matiere = LoadObject<UMaterialInterface>(nullptr, *MatierePeau.matiere))
					{
						Piece->SetMaterial(Index, Matiere);
					}
				}
			}
		}
		// un joueur mince ou fort déforme sa tenue : les matières des packs qui ne l'acceptent pas devenaient grises en jeu (27/12)
		for (int32 Index = 0; Index < Piece->GetNumMaterials(); ++Index)
		{
			if (UMaterialInterface* Copie = CopieDeforme(Piece->GetMaterial(Index)))
			{
				Piece->SetMaterial(Index, Copie);
			}
		}
		if (Ligne.emplacement == HotPointPersonnages::EmplacementCheveux() || Ligne.emplacement == HotPointPersonnages::EmplacementBarbe())
		{
			Piece->ComponentTags.Add(EtiquettePoils());
		}
		Piece->SetupAttachment(Meneur);
		Piece->RegisterComponent();
		Proprietaire->AddInstanceComponent(Piece);
		Piece->SetLeaderPoseComponent(Meneur, true);
		++Nombre;
	}
	Ajuster(Meneur, Apparence);

	if (Nombre > 0)
	{
		// le meneur n'est plus dessiné, mais ses os bougent toujours (sinon les pièces se figeraient)
		Meneur->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		if (bVueDuCorps)
		{
			// le mannequin ne sert qu'à la vue par les yeux (VueDesYeux) : tissu sombre et gants ; l'ombre est celle de la tenue
			Meneur->SetOnlyOwnerSee(true);
			Meneur->SetCastShadow(false);
			const TCHAR* Matieres[] = { TEXT("/Game/HotPoint/Style/Joueur/MI_HP_BrasTenue_2.MI_HP_BrasTenue_2"), TEXT("/Game/HotPoint/Style/Joueur/MI_HP_BrasTenue_1.MI_HP_BrasTenue_1") };
			for (int32 Index = 0; Index < FMath::Min<int32>(Meneur->GetNumMaterials(), UE_ARRAY_COUNT(Matieres)); ++Index)
			{
				if (UMaterialInterface* Matiere = LoadObject<UMaterialInterface>(nullptr, Matieres[Index]))
				{
					Meneur->SetMaterial(Index, Matiere);
				}
			}
		}
		Meneur->SetVisibility(false, false);
	}
	return Nombre;
}

bool HotPointAssemblage::AccrocherArme(ACharacter* Personnage, USceneComponent* Arme, FName Point)
{
	USkeletalMeshComponent* Meneur = Personnage ? Personnage->GetMesh() : nullptr;
	FHotPointLignePointArme Ligne;
	if (!Meneur || !Arme || !HotPointPersonnages::TrouverPointArme(Point, Ligne) || Meneur->GetBoneIndex(Ligne.os) == INDEX_NONE)
	{
		return false;
	}
	// l'os du mannequin (aucun point ajouté au squelette partagé SK_Mannequin), puis le décalage du tableau
	Arme->AttachToComponent(Meneur, FAttachmentTransformRules::SnapToTargetNotIncludingScale, Ligne.os);
	Arme->SetRelativeLocationAndRotation(FVector(Ligne.x, Ligne.y, Ligne.z), FRotator(Ligne.tangage, Ligne.lacet, Ligne.roulis));
	return true;
}

int32 HotPointAssemblage::Construire(ACharacter* Personnage, const FHotPointApparence& Apparence)
{
	return Habiller(Personnage ? Personnage->GetMesh() : nullptr, Apparence);
}

int32 HotPointAssemblage::ConstruireVueDuCorps(ACharacter* Personnage, const FHotPointApparence& Apparence)
{
	// Affiner la taille de l'avatar FPS autour du réglage neutre sans modifier
	// le profil sauvegardé, la capsule ou les deux extrêmes du curseur.
	FHotPointApparence Vue = Apparence;
	const float Valeur = HotPointPersonnages::Curseur(Apparence.Corpulence);
	Vue.Corpulence = HotPointPersonnages::Octet(Valeur - 0.32f * (1.f - Valeur * Valeur));
	return Habiller(Personnage ? Personnage->GetMesh() : nullptr, Vue, true);
}

void HotPointAssemblage::VueDesYeux(ACharacter* Personnage, bool bYeux)
{
	const TArray<USkeletalMeshComponent*> Tenue = Pieces(Personnage);
	if (Tenue.Num() == 0)
	{
		return;
	}
	for (USkeletalMeshComponent* Piece : Tenue)
	{
		Piece->SetOwnerNoSee(bYeux);
	}
	USkeletalMeshComponent* Meneur = Personnage->GetMesh();
	// Par les yeux, la tête est cachée : la tenue des bras du pack en vient (coude bas), mais le moteur garde la tête dans le calcul
	// avec AlwaysTickPoseAndRefreshBones (SkeletalMeshComponent.cpp, ExcludeHiddenBones) et le coude monte devant l'œil. Le mannequin
	// est alors dessiné, donc ses os bougent sans cette option ; caché, il lui faut cette option pour que la tenue suive.
	Meneur->VisibilityBasedAnimTickOption = bYeux ? EVisibilityBasedAnimTickOption::AlwaysTickPose : EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	Meneur->SetVisibility(bYeux, false);
}
