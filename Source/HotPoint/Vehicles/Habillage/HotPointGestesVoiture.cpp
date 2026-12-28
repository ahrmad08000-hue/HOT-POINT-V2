#include "Vehicles/Habillage/HotPointGestesVoiture.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointEvenements.h"
#include "Core/HotPointTypes.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "HotPoint.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Net/UnrealNetwork.h"
#include "Personnages/HotPointAssemblage.h"
#include "Player/HotPointPersonnage.h"
#include "Vehicles/Habillage/HotPointVisuel3D.h"
#include "Vehicles/Voiture/HotPointVoiture.h"

namespace
{
	/** Les cellules d'une ligne CSV (guillemets permis, « "" » pour un guillemet) */
	TArray<FString> CellulesGestes(const FString& Ligne)
	{
		TArray<FString> Out;
		FString Courante;
		bool bGuillemets = false;
		for (int32 I = 0; I < Ligne.Len(); ++I)
		{
			const TCHAR C = Ligne[I];
			if (C == TEXT('"'))
			{
				if (bGuillemets && I + 1 < Ligne.Len() && Ligne[I + 1] == TEXT('"'))
				{
					Courante.AppendChar(C);
					++I;
				}
				else
				{
					bGuillemets = !bGuillemets;
				}
			}
			else if (C == TEXT(',') && !bGuillemets)
			{
				Out.Add(Courante.TrimStartAndEnd());
				Courante.Reset();
			}
			else
			{
				Courante.AppendChar(C);
			}
		}
		Out.Add(Courante.TrimStartAndEnd());
		return Out;
	}

	struct FTablesGestes
	{
		bool bLues = false;
		TMap<FName, FHotPointLigneGesteVoiture> Gestes;
		FHotPointReglagesGestesVoiture Reglages;
	};

	FTablesGestes& TablesGestes()
	{
		static FTablesGestes Tables;
		if (!Tables.bLues)
		{
			Tables.bLues = true;
			FString Texte, Erreur;
			if (!FFileHelper::LoadFileToString(Texte, *HotPointGestesVoiture::CheminGestes())
				|| !HotPointGestesVoiture::LireGestesTexte(Texte, Tables.Gestes, Erreur))
			{
				UE_LOG(LogHotPoint, Warning, TEXT("Gestes de voiture : %s illisible (%s) : aucun geste"), *HotPointGestesVoiture::CheminGestes(), *Erreur);
				Tables.Gestes.Reset();
			}
			Texte.Reset();
			if (!FFileHelper::LoadFileToString(Texte, *HotPointGestesVoiture::CheminReglages())
				|| !HotPointGestesVoiture::LireReglagesTexte(Texte, Tables.Reglages, Erreur))
			{
				UE_LOG(LogHotPoint, Warning, TEXT("Gestes de voiture : %s illisible (%s) : règles par défaut"), *HotPointGestesVoiture::CheminReglages(), *Erreur);
				Tables.Reglages = FHotPointReglagesGestesVoiture();
			}
		}
		return Tables;
	}

	/** L'équipe d'un personnage (joueur, ou assis dans une voiture : celle de son contrôleur) */
	EHotPointEquipe EquipeGeste(const AActor* Acteur)
	{
		const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(Acteur);
		return Etat ? Etat->GetEquipe() : EHotPointEquipe::Aucune;
	}
}

// ============================================================================================================
// Données
// ============================================================================================================

float FHotPointLigneGesteVoiture::DureeJouee(float Longueur) const
{
	if (bBoucle || Cadence <= 0.f)
	{
		return 0.f;
	}
	const float Fin = FinS > 0.f ? FMath::Min(FinS, Longueur) : Longueur;
	return FMath::Max(0.f, Fin - DebutS) / Cadence;
}

FString HotPointGestesVoiture::CheminGestes()
{
	return FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Data") / TEXT("GestesVoiture.csv"));
}

FString HotPointGestesVoiture::CheminReglages()
{
	return FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Data") / TEXT("GestesVoiture_Reglages.csv"));
}

FName HotPointGestesVoiture::NomDuGeste(EHotPointGesteVoiture Geste)
{
	switch (Geste)
	{
	case EHotPointGesteVoiture::Monter: return TEXT("MONTER");
	case EHotPointGesteVoiture::Descendre: return TEXT("DESCENDRE");
	case EHotPointGesteVoiture::Forcer: return TEXT("FORCER");
	case EHotPointGesteVoiture::OuvrirDeForce: return TEXT("OUVRIR_DE_FORCE");
	case EHotPointGesteVoiture::EtreSorti: return TEXT("ETRE_SORTI");
	default: return NAME_None;
	}
}

bool HotPointGestesVoiture::LireGestesTexte(const FString& Texte, TMap<FName, FHotPointLigneGesteVoiture>& Out, FString& Erreur)
{
	Out.Reset();
	Erreur.Reset();
	TArray<FString> Lignes;
	Texte.ParseIntoArrayLines(Lignes);
	if (Lignes.Num() < 2)
	{
		Erreur = TEXT("tableau vide");
		return false;
	}
	const TArray<FString> Entete = CellulesGestes(Lignes[0]);
	static const TCHAR* const Colonnes[] = { TEXT("Name"), TEXT("animation"), TEXT("cadence"), TEXT("debut_s"), TEXT("fin_s"), TEXT("boucle"),
		TEXT("fondu_s"), TEXT("doublure"), TEXT("bassin_debut_x"), TEXT("bassin_debut_y"), TEXT("bassin_debut_z"), TEXT("bassin_fin_x"),
		TEXT("bassin_fin_y"), TEXT("bassin_fin_z") };
	TMap<FString, int32> Index;
	for (const TCHAR* Colonne : Colonnes)
	{
		const int32 I = Entete.IndexOfByKey(FString(Colonne));
		if (I == INDEX_NONE)
		{
			Erreur = FString::Printf(TEXT("colonne %s absente"), Colonne);
			return false;
		}
		Index.Add(Colonne, I);
	}
	TSet<FName> Connus;
	for (const EHotPointGesteVoiture G : { EHotPointGesteVoiture::Monter, EHotPointGesteVoiture::Descendre, EHotPointGesteVoiture::Forcer,
		EHotPointGesteVoiture::OuvrirDeForce, EHotPointGesteVoiture::EtreSorti })
	{
		Connus.Add(NomDuGeste(G));
		Connus.Add(FName(*(NomDuGeste(G).ToString() + TEXT("_DROITE"))));
	}
	for (int32 L = 1; L < Lignes.Num(); ++L)
	{
		const TArray<FString> C = CellulesGestes(Lignes[L]);
		if (C.Num() < Entete.Num() || C[Index[TEXT("Name")]].IsEmpty())
		{
			continue;
		}
		auto Val = [&C, &Index](const TCHAR* Col) -> const FString& { return C[Index[Col]]; };
		auto Num = [&Val](const TCHAR* Col) { return FCString::Atof(*Val(Col)); };
		FHotPointLigneGesteVoiture Ligne;
		Ligne.Nom = FName(*Val(TEXT("Name")));
		if (!Connus.Contains(Ligne.Nom))
		{
			Erreur = FString::Printf(TEXT("geste inconnu « %s » (ligne %d)"), *Ligne.Nom.ToString(), L + 1);
			return false;
		}
		Ligne.Animation = FSoftObjectPath(Val(TEXT("animation")));
		Ligne.Cadence = FMath::Max(0.05f, Num(TEXT("cadence")));
		Ligne.DebutS = FMath::Max(0.f, Num(TEXT("debut_s")));
		Ligne.FinS = FMath::Max(0.f, Num(TEXT("fin_s")));
		Ligne.bBoucle = FCString::Atoi(*Val(TEXT("boucle"))) != 0;
		Ligne.FonduS = FMath::Clamp(Num(TEXT("fondu_s")), 0.f, 1.f);
		Ligne.bDoublure = FCString::Atoi(*Val(TEXT("doublure"))) != 0;
		Ligne.BassinDebut = FVector(Num(TEXT("bassin_debut_x")), Num(TEXT("bassin_debut_y")), Num(TEXT("bassin_debut_z")));
		Ligne.BassinFin = FVector(Num(TEXT("bassin_fin_x")), Num(TEXT("bassin_fin_y")), Num(TEXT("bassin_fin_z")));
		if (Ligne.Animation.IsNull())
		{
			Erreur = FString::Printf(TEXT("%s : animation vide"), *Ligne.Nom.ToString());
			return false;
		}
		Out.Add(Ligne.Nom, Ligne);
	}
	return Out.Num() > 0;
}

bool HotPointGestesVoiture::LireReglagesTexte(const FString& Texte, FHotPointReglagesGestesVoiture& Out, FString& Erreur)
{
	Out = FHotPointReglagesGestesVoiture();
	Erreur.Reset();
	TArray<FString> Lignes;
	Texte.ParseIntoArrayLines(Lignes);
	if (Lignes.Num() < 2)
	{
		Erreur = TEXT("tableau vide");
		return false;
	}
	const TArray<FString> Entete = CellulesGestes(Lignes[0]);
	const int32 ICle = Entete.IndexOfByKey(TEXT("Name"));
	const int32 IValeur = Entete.IndexOfByKey(TEXT("valeur"));
	if (ICle == INDEX_NONE || IValeur == INDEX_NONE)
	{
		Erreur = TEXT("colonnes Name et valeur attendues");
		return false;
	}
	TMap<FString, float*> Champs;
	Champs.Add(TEXT("duree_sortir_s"), &Out.DureeSortirS);
	Champs.Add(TEXT("vitesse_arret_cm_s"), &Out.VitesseArretCmS);
	Champs.Add(TEXT("vitesse_effacer_doublure_cm_s"), &Out.VitesseEffacerDoublureCmS);
	Champs.Add(TEXT("vitesse_arret_geste_cm_s"), &Out.VitesseArretGesteCmS);
	Champs.Add(TEXT("siege_recul_cm"), &Out.SiegeReculCm);
	Champs.Add(TEXT("siege_sous_volant_cm"), &Out.SiegeSousVolantCm);
	for (int32 L = 1; L < Lignes.Num(); ++L)
	{
		const TArray<FString> C = CellulesGestes(Lignes[L]);
		if (!C.IsValidIndex(FMath::Max(ICle, IValeur)) || C[ICle].IsEmpty())
		{
			continue;
		}
		float** Champ = Champs.Find(C[ICle]);
		if (!Champ)
		{
			Erreur = FString::Printf(TEXT("clé inconnue « %s » (ligne %d)"), *C[ICle], L + 1);
			return false;
		}
		**Champ = FCString::Atof(*C[IValeur]);
	}
	return true;
}

const TMap<FName, FHotPointLigneGesteVoiture>& HotPointGestesVoiture::Gestes()
{
	return TablesGestes().Gestes;
}

const FHotPointReglagesGestesVoiture& HotPointGestesVoiture::Reglages()
{
	return TablesGestes().Reglages;
}

void HotPointGestesVoiture::Recharger()
{
	TablesGestes().bLues = false;
	TablesGestes();
}

const FHotPointLigneGesteVoiture* HotPointGestesVoiture::Ligne(EHotPointGesteVoiture Geste, bool bDroite)
{
	const FName Base = NomDuGeste(Geste);
	if (Base.IsNone())
	{
		return nullptr;
	}
	if (bDroite)
	{
		if (const FHotPointLigneGesteVoiture* Droite = Gestes().Find(FName(*(Base.ToString() + TEXT("_DROITE")))))
		{
			return Droite;
		}
	}
	return Gestes().Find(Base);
}

// ============================================================================================================
// Règles (serveur)
// ============================================================================================================

bool HotPointGestesVoiture::PeutSortirConducteur(const AHotPointVoiture* Voiture, const AHotPointPersonnage* Acteur, FString* Raison)
{
	auto Non = [Raison](const TCHAR* Pourquoi)
	{
		if (Raison)
		{
			*Raison = Pourquoi;
		}
		return false;
	};
	const AHotPointPersonnage* Conducteur = Voiture ? Voiture->GetConducteur() : nullptr;
	if (!Conducteur || !Acteur || Conducteur == Acteur)
	{
		return Non(TEXT("personne au volant"));
	}
	if (Acteur->EstEnVoiture() || Acteur->EstNeutralise())
	{
		return Non(TEXT("l'acteur est en voiture ou neutralisé"));
	}
	if (Voiture->GetVelocity().Size() > Reglages().VitesseArretCmS)
	{
		return Non(TEXT("la voiture roule"));
	}
	const EHotPointEquipe A = EquipeGeste(Acteur);
	const EHotPointEquipe C = EquipeGeste(Conducteur);
	if (A == EHotPointEquipe::Aucune || C == EHotPointEquipe::Aucune || A == C)
	{
		return Non(TEXT("pas un adversaire"));
	}
	return true;
}

bool HotPointGestesVoiture::ServeurSortirConducteur(AHotPointVoiture* Voiture, AHotPointPersonnage* Acteur)
{
	if (!Voiture || !Voiture->HasAuthority() || !PeutSortirConducteur(Voiture, Acteur))
	{
		return false;
	}
	AHotPointPersonnage* Victime = Voiture->GetConducteur();
	Victime->QuitterVoiture();   // OnDescendu : « descendre », remplacé tout de suite par « être sorti »
	if (Victime->EstEnVoiture())
	{
		return false;
	}
	if (UHotPointGestesVoiture* Gestes = UHotPointGestesVoiture::Pour(Victime))
	{
		Gestes->ServeurJouer(EHotPointGesteVoiture::EtreSorti, Voiture);
	}
	UE_LOG(LogHotPoint, Log, TEXT("Gestes de voiture : %s sort %s de %s"), *Acteur->GetName(), *Victime->GetName(), *Voiture->GetName());
	// un bandit prend le volant (vol de voiture : alarme, recherché) ; un policier laisse le suspect dehors, à arrêter
	if (EquipeGeste(Acteur) == EHotPointEquipe::Bandit && Acteur->MonterDans(Voiture))
	{
		Voiture->OnVolee.Broadcast(Voiture, Acteur);
		if (UHotPointEvenements* Evenements = UHotPointEvenements::Get(Voiture))
		{
			Evenements->DiffuserVoitureVolee(Voiture, Acteur);
		}
	}
	return true;
}

void HotPointGestesVoiture::ServeurDebutMaintien(AHotPointVoiture* Voiture, AHotPointPersonnage* Acteur)
{
	if (!Voiture || !Acteur || !Voiture->HasAuthority())
	{
		return;
	}
	if (Voiture->GetConducteur())
	{
		if (PeutSortirConducteur(Voiture, Acteur))
		{
			UHotPointGestesVoiture::Pour(Acteur)->ServeurJouer(EHotPointGesteVoiture::OuvrirDeForce, Voiture);
		}
	}
	else if (Voiture->DoitForcer(Acteur))
	{
		UHotPointGestesVoiture::Pour(Acteur)->ServeurJouer(EHotPointGesteVoiture::Forcer, Voiture);
	}
}

void HotPointGestesVoiture::ServeurFinMaintien(AHotPointVoiture* Voiture, AHotPointPersonnage* Acteur, bool bTermine)
{
	UHotPointGestesVoiture* Gestes = UHotPointGestesVoiture::De(Acteur);
	if (!Gestes || Gestes->GetEtat().Voiture != Voiture)
	{
		return;
	}
	// réussi : Interagir est passé avant (monter, sortir le conducteur) et a déjà mis le geste suivant
	const EHotPointGesteVoiture G = Gestes->GetEtat().Geste;
	if (G == EHotPointGesteVoiture::Forcer || G == EHotPointGesteVoiture::OuvrirDeForce)
	{
		Gestes->ServeurArreter();
	}
}

FVector HotPointGestesVoiture::SiegeConducteur(const AHotPointVoiture* Voiture, FVector& VersInterieur, float& SolZ, bool& bVolantADroite)
{
	bVolantADroite = false;
	if (!Voiture)
	{
		VersInterieur = FVector::YAxisVector;
		SolZ = 0.f;
		return FVector::ZeroVector;
	}
	const FHotPointReglagesGestesVoiture& R = Reglages();
	// la voiture détaillée : repère du maillage (avant +X, droite +Y, sol z = 0), le volant à son nœud
	const UHotPointVisuel3D* Visuel = Voiture->GetVisuel3D();
	const UDVKCarVisualSet* Ensemble = Visuel ? Visuel->GetEnsemble() : nullptr;
	const FDVKVisualNode* Volant = Ensemble ? Ensemble->Nodes.FindByPredicate([](const FDVKVisualNode& N) { return N.Name == TEXT("VOLANT"); }) : nullptr;
	if (Volant)
	{
		const FTransform T = Visuel->GetComponentTransform();
		const FVector Local = Volant->PivotCm + FVector(-R.SiegeReculCm, 0.0, -R.SiegeSousVolantCm);
		bVolantADroite = Volant->PivotCm.Y > 0.0;
		VersInterieur = T.TransformVectorNoScale(FVector(0.0, bVolantADroite ? -1.0 : 1.0, 0.0)).GetSafeNormal2D();
		SolZ = T.TransformPosition(FVector(Local.X, Local.Y, 0.0)).Z;
		return T.TransformPosition(Local);
	}
	// la boîte : volant à gauche, un peu en arrière du milieu
	const FTransform T = Voiture->GetActorTransform();
	const FVector Demi = Voiture->DemiBoiteCm;
	VersInterieur = T.TransformVectorNoScale(FVector::YAxisVector).GetSafeNormal2D();
	SolZ = T.TransformPosition(Voiture->GetSolSousCentreLocal()).Z;
	return T.TransformPosition(FVector(-0.1 * Demi.X, -0.4 * Demi.Y, 0.0));
}

bool HotPointGestesVoiture::CoteDroit(const AHotPointVoiture* Voiture, const AActor* Personnage)
{
	return Voiture && Personnage
		&& FVector::DotProduct(Personnage->GetActorLocation() - Voiture->GetActorLocation(), Voiture->GetActorRightVector()) > 0.0;
}

// ============================================================================================================
// La doublure
// ============================================================================================================

AHotPointDoublureGeste::AHotPointDoublureGeste()
{
	PrimaryActorTick.bCanEverTick = false;
	SetReplicates(false);
	SetCanBeDamaged(false);
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Racine"));
	Meneur = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Meneur"));
	Meneur->SetupAttachment(RootComponent);
	// le maillage de Manny regarde +Y : tourné comme celui du personnage
	Meneur->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	Meneur->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Meneur->SetGenerateOverlapEvents(false);
}

int32 AHotPointDoublureGeste::Copier(const ACharacter* Personnage)
{
	const USkeletalMeshComponent* Source = Personnage ? Personnage->GetMesh() : nullptr;
	if (!Source)
	{
		return 0;
	}
	auto Recopier = [](const USkeletalMeshComponent* De, USkeletalMeshComponent* Vers)
	{
		Vers->SetSkeletalMeshAsset(De->GetSkeletalMeshAsset());
		for (int32 I = 0; I < De->GetNumMaterials(); ++I)
		{
			Vers->SetMaterial(I, De->GetMaterial(I));
		}
		const TArray<float>& Donnees = De->GetCustomPrimitiveData().Data;
		if (Donnees.Num() > 0)
		{
			Vers->SetCustomPrimitiveDataFloatArray(0, Donnees);
		}
		Vers->SetCastShadow(De->CastShadow);
	};
	Recopier(Source, Meneur);
	Meneur->SetVisibility(Source->IsVisible());
	Meneur->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	Meneur->SetRelativeScale3D(Source->GetRelativeScale3D());
	for (const TPair<FName, float>& Morph : Source->GetMorphTargetCurves())
	{
		Meneur->SetMorphTarget(Morph.Key, Morph.Value);
	}
	int32 Nombre = 0;
	for (USkeletalMeshComponent* Piece : HotPointAssemblage::Pieces(Personnage))
	{
		if (!Piece || !Piece->GetSkeletalMeshAsset())
		{
			continue;
		}
		USkeletalMeshComponent* Copie = NewObject<USkeletalMeshComponent>(this);
		Copie->SetupAttachment(Meneur);
		Copie->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Copie->RegisterComponent();
		Recopier(Piece, Copie);
		Copie->SetVisibility(Piece->IsVisible());
		Copie->SetLeaderPoseComponent(Meneur);
		AddInstanceComponent(Copie);
		++Nombre;
	}
	if (Nombre > 0) Meneur->SetVisibility(false, false);
	return Nombre;
}

// ============================================================================================================
// Le composant
// ============================================================================================================

UHotPointGestesVoiture::UHotPointGestesVoiture()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	SetIsReplicatedByDefault(true);
}

UHotPointGestesVoiture* UHotPointGestesVoiture::De(const AActor* Personnage)
{
	return Personnage ? Personnage->FindComponentByClass<UHotPointGestesVoiture>() : nullptr;
}

UHotPointGestesVoiture* UHotPointGestesVoiture::Pour(ACharacter* Personnage)
{
	if (!Personnage)
	{
		return nullptr;
	}
	if (UHotPointGestesVoiture* Existant = De(Personnage))
	{
		return Existant;
	}
	if (!Personnage->HasAuthority())
	{
		return nullptr;
	}
	// ajouté par le serveur et répliqué comme tout composant : le personnage n'a pas besoin de le connaître
	UHotPointGestesVoiture* Nouveau = NewObject<UHotPointGestesVoiture>(Personnage, TEXT("GestesVoiture"));
	Nouveau->SetIsReplicated(true);
	Nouveau->RegisterComponent();
	Personnage->AddInstanceComponent(Nouveau);
	return Nouveau;
}

void UHotPointGestesVoiture::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UHotPointGestesVoiture, Etat);
}

ACharacter* UHotPointGestesVoiture::GetPersonnage() const
{
	return Cast<ACharacter>(GetOwner());
}

double UHotPointGestesVoiture::HeureServeur() const
{
	const UWorld* Monde = GetWorld();
	const AGameStateBase* Etat_ = Monde ? Monde->GetGameState() : nullptr;
	return Etat_ ? Etat_->GetServerWorldTimeSeconds() : (Monde ? Monde->GetTimeSeconds() : 0.0);
}

void UHotPointGestesVoiture::ServeurJouer(EHotPointGesteVoiture Geste, AHotPointVoiture* Voiture)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}
	Etat.Geste = Geste;
	Etat.Voiture = Voiture;
	Etat.Debut = HeureServeur();
	++Etat.Numero;
	GetOwner()->ForceNetUpdate();
	Afficher();
}

void UHotPointGestesVoiture::ServeurArreter(EHotPointGesteVoiture SeulementSi)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || Etat.Geste == EHotPointGesteVoiture::Aucun
		|| (SeulementSi != EHotPointGesteVoiture::Aucun && Etat.Geste != SeulementSi))
	{
		return;
	}
	Etat.Geste = EHotPointGesteVoiture::Aucun;
	Etat.Voiture = nullptr;
	Etat.Debut = HeureServeur();
	++Etat.Numero;
	GetOwner()->ForceNetUpdate();
	Afficher();
}

void UHotPointGestesVoiture::OnRep_Etat()
{
	Afficher();
}

bool UHotPointGestesVoiture::JoueUnMontage() const
{
	const ACharacter* P = GetPersonnage();
	const UAnimInstance* Instance = P && P->GetMesh() ? P->GetMesh()->GetAnimInstance() : nullptr;
	return Instance && MontageJoue.IsValid() && Instance->Montage_IsPlaying(MontageJoue.Get());
}

void UHotPointGestesVoiture::Effacer(float Fondu)
{
	if (UAnimMontage* Montage = MontageJoue.Get())
	{
		const ACharacter* P = GetPersonnage();
		if (UAnimInstance* Instance = P && P->GetMesh() ? P->GetMesh()->GetAnimInstance() : nullptr)
		{
			if (Instance->Montage_IsPlaying(Montage))
			{
				Instance->Montage_Stop(Fondu, Montage);
			}
		}
	}
	MontageJoue.Reset();
	if (AActor* D = Doublure.Get())
	{
		D->Destroy();
	}
	Doublure.Reset();
	if (AutoPorte.IsValid())
	{
		if (auto* V = AutoPorte->GetVisuel3D()) V->OuvrirPorte(bPorteDroite, 0.f);
		AutoPorte.Reset();
	}
	Affiche = EHotPointGesteVoiture::Aucun;
	FinAffichage = 0.0;
}

void UHotPointGestesVoiture::Afficher()
{
	UWorld* Monde = GetWorld();
	if (!Monde || GetNetMode() == NM_DedicatedServer || NumeroAffiche == Etat.Numero)
	{
		return;
	}
	ACharacter* Perso = GetPersonnage();
	AHotPointVoiture* Voiture = Etat.Voiture;
	if (Etat.Geste != EHotPointGesteVoiture::Aucun && (!Perso || !Voiture))
	{
		return;   // la voiture n'est pas encore arrivée chez cet invité : OnRep_Etat reviendra quand elle sera là
	}
	NumeroAffiche = Etat.Numero;
	Effacer(0.2f);
	if (Etat.Geste == EHotPointGesteVoiture::Aucun)
	{
		return;
	}

	// le côté : le volant (monter) ou là où est le personnage (le reste)
	FVector VersInterieur;
	float SolZ = 0.f;
	bool bVolantADroite = false;
	const FVector Siege = HotPointGestesVoiture::SiegeConducteur(Voiture, VersInterieur, SolZ, bVolantADroite);
	const bool bDroite = Etat.Geste == EHotPointGesteVoiture::Monter ? bVolantADroite : HotPointGestesVoiture::CoteDroit(Voiture, Perso);
	const FHotPointLigneGesteVoiture* Ligne = HotPointGestesVoiture::Ligne(Etat.Geste, bDroite);
	UAnimSequenceBase* Anim = Ligne ? Cast<UAnimSequenceBase>(Ligne->Animation.TryLoad()) : nullptr;
	if (!Anim)
	{
		UE_LOG(LogHotPoint, Warning, TEXT("Gestes de voiture : %s sans animation (Data/GestesVoiture.csv)"), *HotPointGestesVoiture::NomDuGeste(Etat.Geste).ToString());
		return;
	}
	const float Longueur = Anim->GetPlayLength();
	const float Fin = Ligne->FinS > 0.f ? FMath::Min(Ligne->FinS, Longueur) : Longueur;
	const float Ecoule = static_cast<float>(FMath::Max(0.0, HeureServeur() - Etat.Debut)) * Ligne->Cadence;
	float Position = Ligne->DebutS + Ecoule;
	if (Ligne->bBoucle)
	{
		Position = Ligne->DebutS + FMath::Fmod(Ecoule, FMath::Max(0.05f, Fin - Ligne->DebutS));
	}
	else if (Position >= Fin)
	{
		return;   // déjà fini (un joueur arrivé après) : rien à montrer
	}
	FinAffichage = Ligne->bBoucle ? 0.0 : Monde->GetTimeSeconds() + (Fin - Position) / Ligne->Cadence;
	Affiche = Etat.Geste;
	if (Affiche == EHotPointGesteVoiture::Monter || Affiche == EHotPointGesteVoiture::Descendre ||
		Affiche == EHotPointGesteVoiture::EtreSorti)
	{
		AutoPorte = Voiture;
		bPorteDroite = bDroite;
		DureePorte = FMath::Max(0.1f, (Fin - Ligne->DebutS) / Ligne->Cadence);
	}

	if (Ligne->bDoublure)
	{
		// la doublure : posée pour que le bassin de la fin de l'animation tombe sur le siège, l'entrée dans le sens de la portière,
		// les pieds sur le sol ; attachée à la voiture (elle la suit si elle bouge)
		const FVector A = Ligne->BassinFin - Ligne->BassinDebut;
		const FVector ARacine(A.Y, -A.X, 0.0);   // le maillage de Manny est tourné de -90° sous la racine
		const double Lacet = FMath::RadiansToDegrees(FMath::Atan2(VersInterieur.Y, VersInterieur.X) - FMath::Atan2(ARacine.Y, ARacine.X));
		const FRotator Rot(0.0, Lacet, 0.0);
		const FVector BassinFinRacine = Rot.RotateVector(FVector(Ligne->BassinFin.Y, -Ligne->BassinFin.X, 0.0));
		const FVector Lieu(Siege.X - BassinFinRacine.X, Siege.Y - BassinFinRacine.Y, SolZ);
		FActorSpawnParameters Parametres;
		Parametres.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Parametres.ObjectFlags |= RF_Transient;
		AHotPointDoublureGeste* D = Monde->SpawnActor<AHotPointDoublureGeste>(AHotPointDoublureGeste::StaticClass(), FTransform(Rot, Lieu), Parametres);
		if (!D)
		{
			Affiche = EHotPointGesteVoiture::Aucun;
			return;
		}
		D->AttachToActor(Voiture, FAttachmentTransformRules::KeepWorldTransform);
		D->Copier(Perso);
		USkeletalMeshComponent* M = D->GetMeneur();
		M->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		M->PlayAnimation(Anim, false);
		M->SetPlayRate(Ligne->Cadence);
		M->SetPosition(Position, false);
		Doublure = D;
		return;
	}

	// le personnage lui-même (il est dehors) : montage dynamique, sans mouvement racine (le serveur seul le déplace)
	UAnimInstance* Instance = Perso->GetMesh() ? Perso->GetMesh()->GetAnimInstance() : nullptr;
	if (!Instance)
	{
		Affiche = EHotPointGesteVoiture::Aucun;
		return;
	}
	Instance->SetRootMotionMode(ERootMotionMode::IgnoreRootMotion);
	MontageJoue = Instance->PlaySlotAnimationAsDynamicMontage(Anim, TEXT("DefaultSlot"), Ligne->FonduS, Ligne->FonduS, Ligne->Cadence,
		Ligne->bBoucle ? 1000 : 1, -1.f, Position);
	UE_LOG(LogHotPoint, Log, TEXT("Gestes de voiture : %s sur %s : montage %s (instance %s, creneau DefaultSlot, position %.2f s, cadence %.2f)"),
		*HotPointGestesVoiture::NomDuGeste(Etat.Geste).ToString(), *Perso->GetName(), MontageJoue.IsValid() ? TEXT("créé") : TEXT("refusé"),
		*Instance->GetClass()->GetName(), Position, Ligne->Cadence);
	if (!MontageJoue.IsValid())
	{
		Affiche = EHotPointGesteVoiture::Aucun;
	}
}

void UHotPointGestesVoiture::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (Affiche == EHotPointGesteVoiture::Aucun)
	{
		return;
	}
	const UWorld* Monde = GetWorld();
	const FHotPointReglagesGestesVoiture& R = HotPointGestesVoiture::Reglages();
	const ACharacter* Perso = GetPersonnage();
	const AHotPointVoiture* Voiture = Etat.Voiture;
	if (!Monde || !Perso || !Voiture || (FinAffichage > 0.0 && Monde->GetTimeSeconds() >= FinAffichage))
	{
		Effacer(0.2f);
		return;
	}
	if (AutoPorte.IsValid())
	{
		if (auto* V = AutoPorte->GetVisuel3D())
		{
			const float T = 1.f - float(FinAffichage - Monde->GetTimeSeconds()) / DureePorte;
			const float Ouverture = Affiche == EHotPointGesteVoiture::Monter ? FMath::SmoothStep(0.f, 0.26f, T) : 1.f;
			V->OuvrirPorte(bPorteDroite, Ouverture * (1.f - FMath::SmoothStep(0.59f, 0.97f, T)));
		}
	}
	if (Doublure.IsValid())
	{
		// La doublure attachée termine son geste pendant le départ.
		if (Affiche != EHotPointGesteVoiture::Monter && Voiture->GetVelocity().Size() > R.VitesseEffacerDoublureCmS)
		{
			Effacer(0.f);
		}
		return;
	}
	// le personnage court, ou est remonté en voiture : le geste s'arrête
	if (Perso->GetVelocity().Size2D() > R.VitesseArretGesteCmS || Perso->IsHidden())
	{
		UE_LOG(LogHotPoint, Log, TEXT("Gestes de voiture : geste arrêté sur %s (vitesse %.0f, caché %d)"), *Perso->GetName(), Perso->GetVelocity().Size2D(), Perso->IsHidden() ? 1 : 0);
		Effacer(0.15f);
	}
}

void UHotPointGestesVoiture::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Effacer(0.f);
	Super::EndPlay(EndPlayReason);
}

// ============================================================================================================
// Les branchements du serveur
// ============================================================================================================

bool UHotPointGestesVoitureSysteme::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld();
}

void UHotPointGestesVoitureSysteme::OnWorldBeginPlay(UWorld& Monde)
{
	Super::OnWorldBeginPlay(Monde);
	if (Monde.GetNetMode() == NM_Client)
	{
		return;
	}
	if (UHotPointEvenements* Evenements = UHotPointEvenements::Get(&Monde))
	{
		Evenements->OnMonte.AddUObject(this, &UHotPointGestesVoitureSysteme::SurMonte);
		Evenements->OnDescendu.AddUObject(this, &UHotPointGestesVoitureSysteme::SurDescendu);
	}
}

void UHotPointGestesVoitureSysteme::SurMonte(AActor* Joueur, AActor* Voiture)
{
	if (AHotPointVoiture* V = Cast<AHotPointVoiture>(Voiture)) V->DebutInstallationTC4();
	if (UHotPointGestesVoiture* Gestes = UHotPointGestesVoiture::Pour(Cast<ACharacter>(Joueur)))
	{
		Gestes->ServeurJouer(EHotPointGesteVoiture::Monter, Cast<AHotPointVoiture>(Voiture));
	}
}

void UHotPointGestesVoitureSysteme::SurDescendu(AActor* Joueur, AActor* Voiture, bool bSaut)
{
	UHotPointGestesVoiture* Gestes = UHotPointGestesVoiture::Pour(Cast<ACharacter>(Joueur));
	if (!Gestes)
	{
		return;
	}
	if (bSaut)
	{
		Gestes->ServeurArreter();   // saut en marche : la chute de S5, pas de geste de portière
		return;
	}
	Gestes->ServeurJouer(EHotPointGesteVoiture::Descendre, Cast<AHotPointVoiture>(Voiture));
}
