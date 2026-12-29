// L'allure des forces IA : voir HotPointAllure.h

#include "Police/HotPointAllure.h"
#include "Personnages/HotPointAssemblage.h"
#include "Weapons/HotPointArmesVisuel.h"
#include "Personnages/HotPointPersonnagesDonnees.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Character.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "HotPoint.h"
#include "Misc/PackageName.h"

FString FHotPointAllure::Decrire() const
{
	return FString::Printf(TEXT("%s %s tête=%s visage=%s yeux=%s peau=%d coupe=%s barbe=%s"), *HotPointForcesDonnees::NomForce(Force).ToString(),
		*Tenue.ToString(), *Tete.ToString(), *Visage.ToString(), *Yeux.ToString(), Peau, *Cheveux.ToString(), *Barbe.ToString());
}

// ============================================================================================================
// Le tirage (serveur)
// ============================================================================================================

namespace
{
	FName AllureUnParmi(const TArray<FName>& Choix, FRandomStream& Hasard)
	{
		return Choix.Num() > 0 ? Choix[Hasard.RandRange(0, Choix.Num() - 1)] : NAME_None;
	}

	/** Les tenues de la force, dans l'ordre de sa ligne (colonne tenues), sinon toutes celles de PoliceTenues.csv qui la nomment */
	TArray<FHotPointLigneTenueForce> AllureTenuesDe(EHotPointForce Force)
	{
		TArray<FHotPointLigneTenueForce> Tenues;
		FHotPointLigneForce Ligne;
		if (HotPointForcesDonnees::TrouverForce(Force, Ligne))
		{
			for (const FName Nom : HotPointForcesDonnees::Liste(Ligne.tenues))
			{
				FHotPointLigneTenueForce Tenue;
				if (!Nom.IsNone() && HotPointForcesDonnees::TrouverTenue(Nom, Tenue))
				{
					Tenues.Add(Tenue);
				}
			}
		}
		if (Tenues.Num() == 0)
		{
			Tenues = HotPointForcesDonnees::TenuesDe(Force);
		}
		return Tenues;
	}
}

FHotPointAllure HotPointAllure::Tirer(EHotPointForce Force, FRandomStream& Hasard)
{
	FHotPointAllure Allure;
	Allure.Force = Force;
	const TArray<FHotPointLigneTenueForce> Tenues = AllureTenuesDe(Force);
	if (Tenues.Num() == 0)
	{
		return Allure;
	}

	// la tenue, selon son poids (un poids nul ou négatif ne sort jamais, sauf si toutes sont nulles)
	int32 Total = 0;
	for (const FHotPointLigneTenueForce& Tenue : Tenues)
	{
		Total += FMath::Max(0, Tenue.poids);
	}
	const FHotPointLigneTenueForce* Choisie = &Tenues[0];
	if (Total > 0)
	{
		int32 Tirage = Hasard.RandRange(0, Total - 1);
		for (const FHotPointLigneTenueForce& Tenue : Tenues)
		{
			Tirage -= FMath::Max(0, Tenue.poids);
			if (Tirage < 0)
			{
				Choisie = &Tenue;
				break;
			}
		}
	}
	else
	{
		Choisie = &Tenues[Hasard.RandRange(0, Tenues.Num() - 1)];
	}

	Allure.Tenue = Choisie->Nom;
	Allure.Tete = AllureUnParmi(HotPointForcesDonnees::Liste(Choisie->tetes), Hasard);
	Allure.Visage = AllureUnParmi(HotPointForcesDonnees::Liste(Choisie->visages), Hasard);
	Allure.Yeux = AllureUnParmi(HotPointForcesDonnees::Liste(Choisie->yeux), Hasard);

	// la peau et les poils : la palette commune des joueurs et des civils (GAME_DESIGN §13 : aucune teinte liée à un camp)
	const int32 NbPeaux = HotPointPersonnages::ToutesLesPeaux().Num();
	Allure.Peau = static_cast<uint8>(NbPeaux > 0 ? Hasard.RandRange(0, NbPeaux - 1) : 0);
	const int32 NbCouleurs = HotPointPersonnages::ToutesLesCouleursCheveux().Num();
	Allure.CouleurCheveux = static_cast<uint8>(NbCouleurs > 0 ? Hasard.RandRange(0, NbCouleurs - 1) : 0);
	Allure.Cheveux = AllureUnParmi(HotPointForcesDonnees::Liste(Choisie->coupes), Hasard);
	const TArray<FName> Barbes = HotPointForcesDonnees::Liste(Choisie->barbes);
	Allure.Barbe = (Barbes.Num() > 0 && Hasard.FRand() < Choisie->barbe) ? AllureUnParmi(Barbes, Hasard) : NAME_None;
	return Allure;
}

FHotPointAllure HotPointAllure::TirerDifferente(EHotPointForce Force, FRandomStream& Hasard, const TArray<FHotPointAllure>& Deja)
{
	FHotPointAllure Allure;
	for (int32 Essai = 0; Essai < 8; ++Essai)
	{
		Allure = Tirer(Force, Hasard);
		const bool bClone = Deja.ContainsByPredicate([&Allure](const FHotPointAllure& Autre) { return Autre.Ressemble(Allure); });
		if (!bClone)
		{
			break;
		}
	}
	return Allure;
}

// ============================================================================================================
// Les pièces
// ============================================================================================================

TArray<HotPointAllure::FPiece> HotPointAllure::PiecesDe(const FHotPointAllure& Allure)
{
	TArray<FPiece> Resultat;
	FHotPointLigneTenueForce Tenue;
	if (!HotPointForcesDonnees::TrouverTenue(Allure.Tenue, Tenue))
	{
		return Resultat;
	}

	// la tenue, puis le couvre-chef, le visage et les lunettes tirés au sort ; la première pièce d'un emplacement gagne
	TArray<FName> Noms = HotPointForcesDonnees::Liste(Tenue.pieces);
	Noms.Add(Allure.Tete);
	Noms.Add(Allure.Visage);
	Noms.Add(Allure.Yeux);
	TSet<FName> Emplacements;
	TSet<FName> Caches;
	for (const FName Nom : Noms)
	{
		FHotPointLignePieceForce Ligne;
		if (Nom.IsNone() || !HotPointForcesDonnees::TrouverPiece(Nom, Ligne) || Emplacements.Contains(Ligne.emplacement))
		{
			continue;
		}
		Emplacements.Add(Ligne.emplacement);
		Caches.Append(HotPointForcesDonnees::Liste(Ligne.cache));
		FPiece& Piece = Resultat.AddDefaulted_GetRef();
		Piece.Nom = Nom;
		Piece.Emplacement = Ligne.emplacement;
		Piece.Maillage = Ligne.maillage;
		Piece.Matiere = Ligne.matiere;
		Piece.Teinte = Ligne.teinte;
	}

	// la coupe et la barbe (TP1), sauf sous ce qui les cache (casque, cagoule)
	for (const FName Choisie : { Allure.Cheveux, Allure.Barbe })
	{
		FHotPointLignePiece Ligne;
		if (!Choisie.IsNone() && HotPointPersonnages::TrouverPiece(Choisie, Ligne) && !Caches.Contains(Ligne.emplacement) && !Emplacements.Contains(Ligne.emplacement))
		{
			Emplacements.Add(Ligne.emplacement);
			FPiece& Piece = Resultat.AddDefaulted_GetRef();
			Piece.Nom = Choisie;
			Piece.Emplacement = Ligne.emplacement;
			Piece.Maillage = Ligne.maillage;
			Piece.Matiere = Ligne.matiere;
			Piece.bPoils = true;
		}
	}

	// le corps nu de TP1 que les vêtements ne cachent pas ; une pièce du corps visible peut en cacher d'autres (les bras entiers
	// cachent les mains seules, qui ne servent que sous une manche longue : même règle que HotPointPersonnages::PiecesDe)
	TArray<FHotPointLignePiece> Corps;
	for (const FHotPointLignePiece& Ligne : HotPointPersonnages::ToutesLesPieces())
	{
		if (Ligne.emplacement.ToString().StartsWith(TEXT("Corps_")) && !Caches.Contains(Ligne.emplacement))
		{
			Corps.Add(Ligne);
		}
	}
	TSet<FName> CachesParLeCorps;
	for (const FHotPointLignePiece& Ligne : Corps)
	{
		CachesParLeCorps.Append(HotPointPersonnages::Liste(Ligne.cache));
	}
	for (const FHotPointLignePiece& Ligne : Corps)
	{
		if (CachesParLeCorps.Contains(Ligne.emplacement) || Emplacements.Contains(Ligne.emplacement))
		{
			continue;
		}
		Emplacements.Add(Ligne.emplacement);
		FPiece& Piece = Resultat.AddDefaulted_GetRef();
		Piece.Nom = Ligne.Nom;
		Piece.Emplacement = Ligne.emplacement;
		Piece.Maillage = Ligne.maillage;
		Piece.Matiere = Ligne.matiere;
		Piece.bPeau = Ligne.peau == 1;
	}
	return Resultat;
}

FString HotPointAllure::MatiereSoeur(const FString& NomMatiere, FName Teinte)
{
	const TCHAR* Couleur = nullptr;
	const TCHAR* Dossier = nullptr;
	if (Teinte == TEXT("NOIR"))
	{
		Couleur = TEXT("Black");
		Dossier = TEXT("Skin_01_Black");
	}
	else if (Teinte == TEXT("SABLE"))
	{
		Couleur = TEXT("Yellow");
		Dossier = TEXT("Skin_02_Yellow");
	}
	else if (Teinte == TEXT("VERT"))
	{
		Couleur = TEXT("Green");
		Dossier = TEXT("Skin_03_Green");
	}
	if (!Couleur || NomMatiere.IsEmpty())
	{
		return FString();
	}
	// la famille : MI_Armor_Green → MI_Armor ; une matière mère du pack (MM_Armor) → MI_Armor
	FString Base = NomMatiere;
	if (Base.StartsWith(TEXT("MM_")))
	{
		Base = TEXT("MI_") + Base.Mid(3);
	}
	for (const TCHAR* Suffixe : { TEXT("_Black"), TEXT("_Yellow"), TEXT("_Green") })
	{
		if (Base.EndsWith(Suffixe))
		{
			Base.LeftChopInline(FCString::Strlen(Suffixe));
			break;
		}
	}
	const FString Nom = Base + TEXT("_") + Couleur;
	return FString::Printf(TEXT("/Game/Soldier_03/Materials/%s/%s.%s"), Dossier, *Nom, *Nom);
}

namespace
{
	/** La sœur d'une matière dans une teinte, cherchée une seule fois par partie (nulle : aucune sœur, on garde la matière) */
	UMaterialInterface* AllureSoeurRetenue(const FString& NomMatiere, FName Teinte)
	{
		static TMap<FString, TWeakObjectPtr<UMaterialInterface>> Trouvees;
		static TSet<FString> Absentes;
		const FString Cle = NomMatiere + TEXT("|") + Teinte.ToString();
		if (Absentes.Contains(Cle))
		{
			return nullptr;
		}
		if (const TWeakObjectPtr<UMaterialInterface>* Deja = Trouvees.Find(Cle))
		{
			if (UMaterialInterface* Matiere = Deja->Get())
			{
				return Matiere;
			}
		}
		const FString Chemin = HotPointAllure::MatiereSoeur(NomMatiere, Teinte);
		if (Chemin.IsEmpty())
		{
			Absentes.Add(Cle);
			return nullptr;
		}
		// sans avertissement au journal : une famille sans sœur dans cette teinte (le verre du casque) garde sa matière
		UMaterialInterface* Soeur = LoadObject<UMaterialInterface>(nullptr, *Chemin, nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Soeur)
		{
			// une famille sans suffixe de couleur dans ce dossier (MI_Pants_Holster du dossier noir)
			const FString Dossier = FPackageName::GetLongPackagePath(FPackageName::ObjectPathToPackageName(Chemin));
			FString Base = FPackageName::ObjectPathToObjectName(Chemin);
			const int32 Tiret = Base.Find(TEXT("_"), ESearchCase::CaseSensitive, ESearchDir::FromEnd);
			if (Tiret > 0)
			{
				Base.LeftInline(Tiret);
				Soeur = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("%s/%s.%s"), *Dossier, *Base, *Base), nullptr, LOAD_NoWarn | LOAD_Quiet);
			}
		}
		if (Soeur)
		{
			Trouvees.Add(Cle, Soeur);
		}
		else
		{
			Absentes.Add(Cle);
		}
		return Soeur;
	}
}

int32 HotPointAllure::Teindre(USkeletalMeshComponent* Piece, FName Teinte)
{
	if (!Piece || Teinte.IsNone())
	{
		return 0;
	}
	int32 Remplacees = 0;
	for (int32 Index = 0; Index < Piece->GetNumMaterials(); ++Index)
	{
		const UMaterialInterface* Actuelle = Piece->GetMaterial(Index);
		if (!Actuelle)
		{
			continue;
		}
		UMaterialInterface* Soeur = AllureSoeurRetenue(Actuelle->GetName(), Teinte);
		if (Soeur && Soeur != Actuelle)
		{
			Piece->SetMaterial(Index, Soeur);
			++Remplacees;
		}
	}
	return Remplacees;
}

int32 HotPointAllure::Habiller(USkeletalMeshComponent* Meneur, const FHotPointAllure& Allure)
{
	AActor* Proprietaire = Meneur ? Meneur->GetOwner() : nullptr;
	if (!Proprietaire || Proprietaire->GetNetMode() == NM_DedicatedServer)
	{
		return 0;
	}

	HotPointAssemblage::Retirer(Meneur);
	int32 Nombre = 0;
	for (const FPiece& Ligne : PiecesDe(Allure))
	{
		// chargement immédiat, comme TP1 : une douzaine de pièces à l'apparition d'une IA, déjà en mémoire après la première
		USkeletalMesh* Maillage = LoadObject<USkeletalMesh>(nullptr, *Ligne.Maillage);
		if (!Maillage)
		{
			UE_LOG(LogHotPoint, Warning, TEXT("Forces : maillage introuvable pour la pièce %s : %s"), *Ligne.Nom.ToString(), *Ligne.Maillage);
			continue;
		}
		const FName Nom = MakeUniqueObjectName(Proprietaire, USkeletalMeshComponent::StaticClass(), FName(*FString::Printf(TEXT("Piece_%s"), *Ligne.Emplacement.ToString())));
		USkeletalMeshComponent* Piece = NewObject<USkeletalMeshComponent>(Proprietaire, Nom, RF_Transient);
		Piece->ComponentTags.Add(HotPointAssemblage::EtiquettePiece());
		Piece->SetSkeletalMeshAsset(Maillage);
		Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Piece->SetGenerateOverlapEvents(false);
		Piece->bUseBoundsFromLeaderPoseComponent = true;
		Piece->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::WorldSpaceRepresentation);
		const TArray<FSkeletalMaterial>& Emplacements = Maillage->GetMaterials();
		if (!Ligne.Matiere.IsEmpty())
		{
			if (UMaterialInterface* Matiere = LoadObject<UMaterialInterface>(nullptr, *Ligne.Matiere))
			{
				for (int32 Index = 0; Index < Emplacements.Num(); ++Index)
				{
					Piece->SetMaterial(Index, Matiere);
				}
			}
			else
			{
				UE_LOG(LogHotPoint, Warning, TEXT("Forces : matière introuvable pour la pièce %s : %s"), *Ligne.Nom.ToString(), *Ligne.Matiere);
			}
		}
		else if (!Ligne.Teinte.IsNone())
		{
			Teindre(Piece, Ligne.Teinte);
		}
		if (Ligne.bPeau)
		{
			Piece->ComponentTags.Add(HotPointAssemblage::EtiquettePeau());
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
		if (Ligne.bPoils)
		{
			Piece->ComponentTags.Add(HotPointAssemblage::EtiquettePoils());
		}
		Piece->SetupAttachment(Meneur);
		Piece->RegisterComponent();
		Proprietaire->AddInstanceComponent(Piece);
		Piece->SetLeaderPoseComponent(Meneur, true);
		++Nombre;
	}

	// teinte de peau, couleur des poils (TP1) ; corpulence au milieu : les pièces des packs n'ont pas les morphs de corpulence
	FHotPointApparence Teintes;
	Teintes.Peau = Allure.Peau;
	Teintes.CouleurCheveux = Allure.CouleurCheveux;
	Teintes.Corpulence = 128;
	HotPointAssemblage::Ajuster(Meneur, Teintes);
	// un policier IA est Gardien : sans barrette, on le reconnaîtrait d'un joueur
	HotPointAssemblage::PoserBarrettes(Meneur, 1);
	if (UHotPointArmesVisuel* Armes = Proprietaire->FindComponentByClass<UHotPointArmesVisuel>())
	{
		Armes->ActualiserEtuis();
	}

	if (Nombre > 0)
	{
		Meneur->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		Meneur->SetVisibility(false, false);
	}
	return Nombre;
}

// ============================================================================================================
// Le composant
// ============================================================================================================

UHotPointAllureForce::UHotPointAllureForce()
{
	SetIsReplicatedByDefault(true);
	PrimaryComponentTick.bCanEverTick = false;
}

UHotPointAllureForce* UHotPointAllureForce::De(const AActor* Acteur)
{
	return Acteur ? Acteur->FindComponentByClass<UHotPointAllureForce>() : nullptr;
}

UHotPointAllureForce* UHotPointAllureForce::Poser(ACharacter* Personnage, const FHotPointAllure& Allure)
{
	if (!Personnage || !Personnage->HasAuthority())
	{
		return nullptr;
	}
	UHotPointAllureForce* Composant = De(Personnage);
	if (!Composant)
	{
		Composant = NewObject<UHotPointAllureForce>(Personnage, TEXT("AllureForce"));
		Composant->SetIsReplicated(true);
		Personnage->AddInstanceComponent(Composant);
		Composant->RegisterComponent();
	}
	Composant->ServeurDefinir(Allure);
	return Composant;
}

bool UHotPointAllureForce::ServeurDefinir(const FHotPointAllure& Nouvelle)
{
	AActor* Proprietaire = GetOwner();
	if (!Proprietaire || !Proprietaire->HasAuthority())
	{
		return false;
	}
	Allure = Nouvelle;
	Reconstruire();
	Proprietaire->ForceNetUpdate();
	return true;
}

void UHotPointAllureForce::BeginPlay()
{
	Super::BeginPlay();
	Reconstruire();
}

void UHotPointAllureForce::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UHotPointAllureForce, Allure);
}

void UHotPointAllureForce::OnRep_Allure()
{
	Reconstruire();
}

void UHotPointAllureForce::Reconstruire()
{
	ACharacter* Personnage = Cast<ACharacter>(GetOwner());
	if (!Personnage || Allure.EstVide() || !HasBegunPlay())
	{
		return;
	}
	if (Construite == Allure && (NbPieces > 0 || Personnage->GetNetMode() == NM_DedicatedServer))
	{
		return;
	}
	// le mannequin homme (Manny) sur toutes les machines, serveur dédié compris : même zone de tir partout (TP1, vérification 1)
	HotPointAssemblage::PreparerMeneur(Personnage);
	Construite = Allure;
	NbPieces = HotPointAllure::Habiller(Personnage->GetMesh(), Allure);
}
