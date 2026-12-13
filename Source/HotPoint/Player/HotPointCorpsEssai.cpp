#include "Player/HotPointCorpsEssai.h"

#include "Player/HotPointJoueurPack.h"
#include "UI/HotPointMenusPack.h"

#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "HotPoint.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Net/UnrealNetwork.h"
#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"

// 1 : en l'air, l'animation de saut est jouée à la cadence du réglage de saut (FHotPointCadenceSaut) ; 0 : cadence d'origine du pack.
// Première mise en œuvre annulée le 16/11 (elle changeait aussi la cadence des gestes : conflit avec AccorderRecharge) ; celle-ci est la
// seconde : en l'air seulement, neutre pendant un geste, aucune écriture sur les gestes (fiche TJ1).
// Le réglage de saut en service au départ (nom de Data/Corps.csv ; vide ou « origine » : celui du pack). « cible » depuis le 16/11 : décision du
// chef après la preuve (poses au contact, réception, recharge, réseau : fiche TJ1). Posé une fois par le serveur, répliqué ; F6 garde les autres.
static TAutoConsoleVariable<FString> CVarCorpsParDefaut(TEXT("HotPoint.JoueurPack.CorpsParDefaut"), TEXT("cible"),
	TEXT("Banc d'essai du corps : le réglage de saut au départ (nom de Data/Corps.csv) ; vide = celui du pack"));

static TAutoConsoleVariable<int32> CVarCadenceSaut(TEXT("HotPoint.JoueurPack.CadenceSaut"), 1,
	TEXT("Banc d'essai du corps : 1 = en l'air, l'animation de saut est jouée à la cadence du réglage de saut (elle suit la durée réelle du saut) ; 0 = cadence d'origine du pack"));

namespace
{
	const TCHAR* RoleDe(const AActor* Acteur)
	{
		if (!Acteur)
		{
			return TEXT("?");
		}
		if (Acteur->HasAuthority())
		{
			return TEXT("serveur");
		}
		return Acteur->GetLocalRole() == ROLE_AutonomousProxy ? TEXT("son joueur") : TEXT("un autre joueur");
	}

	// Contrôles sans fenêtre : choisit un réglage du banc pour le joueur local (comme F6), ou écrit seulement les valeurs
	FAutoConsoleCommandWithWorldAndArgs CommandeCorps(TEXT("HotPoint.JoueurPack.Corps"),
		TEXT("Banc d'essai du corps : sans argument, écrit au journal les valeurs du déplacement du joueur local ; avec un numéro (0 = d'origine), choisit ce réglage de Data/Corps.csv"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			const APlayerController* PC = Monde ? Monde->GetFirstPlayerController() : nullptr;
			UHotPointCorpsEssai* Corps = PC ? UHotPointCorpsEssai::De(PC->GetPawn()) : nullptr;
			if (!Corps)
			{
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 CORPS : REFUSE (le joueur local ne porte pas le banc d'essai du corps)"));
				return;
			}
			// Le choix est fait à l'image suivante, par le composant lui-même : une commande lancée par un script Python tourne sous la
			// garde « script d'éditeur » du moteur (PyUtil.cpp), et sous cette garde une fonction réseau s'exécute SUR PLACE au lieu de
			// partir vers le serveur (AActor::GetFunctionCallspace, GAllowActorScriptExecutionInEditor). Mesuré le 16/11 : le réglage
			// demandé par la sonde d'un client n'arrivait jamais au serveur. La touche F6 du jeu n'a pas ce défaut.
			if (Args.Num() > 0 && Args[0].IsNumeric())
			{
				Corps->Demander(FCString::Atoi(*Args[0]), Args.Num() > 1 ? FString::Join(Args, TEXT(" ")) : TEXT("choix"));
			}
			else
			{
				Corps->EcrireValeurs(TEXT("releve"));
			}
		}));
}

UHotPointCorpsEssai::UHotPointCorpsEssai()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	SetIsReplicatedByDefault(true);
}

UHotPointCorpsEssai* UHotPointCorpsEssai::De(const AActor* Acteur)
{
	return Acteur ? Acteur->FindComponentByClass<UHotPointCorpsEssai>() : nullptr;
}

void UHotPointCorpsEssai::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UHotPointCorpsEssai, Reglage);
}

const TArray<FHotPointReglageCorps>& UHotPointCorpsEssai::Reglages()
{
	static TArray<FHotPointReglageCorps> Lus;
	static bool bLu = false;
	if (bLu)
	{
		return Lus;
	}
	bLu = true;
	// le premier réglage est toujours celui du pack, même si la table manque
	FHotPointReglageCorps DOrigine;
	DOrigine.Nom = TEXT("d'origine");
	Lus.Add(DOrigine);
	TArray<FString> Lignes;
	const FString Chemin = FPaths::Combine(FPaths::ProjectDir(), TEXT("Data"), TEXT("Corps.csv"));
	if (!FFileHelper::LoadFileToStringArray(Lignes, *Chemin))
	{
		UE_LOG(LogHotPoint, Warning, TEXT("TJ1 CORPS : Data/Corps.csv introuvable : seul le réglage d'origine existe"));
		return Lus;
	}
	for (int32 I = 1; I < Lignes.Num(); ++I)
	{
		TArray<FString> C;
		Lignes[I].ParseIntoArray(C, TEXT(","), false);
		if (C.Num() < 8 || C[0].TrimStartAndEnd().IsEmpty() || C[0] == TEXT("ORIGINE"))
		{
			continue;
		}
		FHotPointReglageCorps R;
		R.Nom = C[1].TrimStartAndEnd();
		R.SautCmS = FCString::Atof(*C[2]);
		R.Gravite = FCString::Atof(*C[3]);
		R.GraviteDescente = FMath::Max(0.1f, FCString::Atof(*C[4]));
		R.ControleEnLAir = FCString::Atof(*C[5]);
		R.FreinageChuteCmS2 = FCString::Atof(*C[6]);
		R.BoostControle = FCString::Atof(*C[7]);
		Lus.Add(R);
	}
	return Lus;
}

FString UHotPointCorpsEssai::NomDuReglage() const
{
	const TArray<FHotPointReglageCorps>& Tous = Reglages();
	return (Tous.Num() > 1 && Tous.IsValidIndex(Reglage)) ? Tous[Reglage].Nom : FString();
}

void UHotPointCorpsEssai::Choisir(int32 Numero)
{
	const int32 Nombre = Reglages().Num();
	const uint8 Voulu = static_cast<uint8>(((Numero % Nombre) + Nombre) % Nombre);
	// chez le joueur tout de suite (sa prédiction part avec les nouvelles valeurs), et chez le serveur
	Reglage = Voulu;
	Appliquer();
	if (GetOwner() && !GetOwner()->HasAuthority())
	{
		ServeurChoisir(Voulu);
	}
}

void UHotPointCorpsEssai::ServeurChoisir_Implementation(uint8 Numero)
{
	if (Reglages().IsValidIndex(Numero))
	{
		Reglage = Numero;
		Appliquer();
	}
}

void UHotPointCorpsEssai::OnRep_Reglage()
{
	Appliquer();
}

void UHotPointCorpsEssai::Appliquer()
{
	const ACharacter* Perso = Cast<ACharacter>(GetOwner());
	UCharacterMovementComponent* M = Perso ? Perso->GetCharacterMovement() : nullptr;
	if (!M)
	{
		return;
	}
	if (!bOrigineRelevee)
	{
		bOrigineRelevee = true;
		Origine.Nom = TEXT("d'origine");
		Origine.SautCmS = M->JumpZVelocity;
		Origine.Gravite = M->GravityScale;
		Origine.GraviteDescente = 1.f;
		Origine.ControleEnLAir = M->AirControl;
		Origine.FreinageChuteCmS2 = M->BrakingDecelerationFalling;
		Origine.BoostControle = M->AirControlBoostMultiplier;
	}
	const TArray<FHotPointReglageCorps>& Tous = Reglages();
	const FHotPointReglageCorps& R = Tous.IsValidIndex(Reglage) ? Tous[Reglage] : Tous[0];
	auto Valeur = [](float Voulue, float DuPack) { return Voulue >= 0.f ? Voulue : DuPack; };
	M->JumpZVelocity = Valeur(R.SautCmS, Origine.SautCmS);
	GraviteMontee = Valeur(R.Gravite, Origine.Gravite);
	MultipleDescente = R.GraviteDescente;
	M->GravityScale = GraviteMontee;
	M->AirControl = Valeur(R.ControleEnLAir, Origine.ControleEnLAir);
	M->BrakingDecelerationFalling = Valeur(R.FreinageChuteCmS2, Origine.FreinageChuteCmS2);
	M->AirControlBoostMultiplier = Valeur(R.BoostControle, Origine.BoostControle);
	// l'animation de saut du pack est une horloge faite pour le saut d'origine : sa cadence en l'air suit le réglage (1 en « d'origine »)
	CadenceMontee = Reglage == 0 ? 1.f : FHotPointCadenceSaut::Montee(Origine.SautCmS, Origine.Gravite, M->JumpZVelocity, GraviteMontee);
	CadenceDescente = Reglage == 0 ? 1.f : FHotPointCadenceSaut::Descente(Origine.SautCmS, Origine.Gravite, M->JumpZVelocity, GraviteMontee, MultipleDescente);
	UE_LOG(LogHotPoint, Log, TEXT("TJ1 CORPS (%s) : %s : reglage %d « %s » : saut %.0f cm/s, gravite %.2f (descente x%.2f), controle en l'air %.2f, freinage en chute %.0f, cadence de l'animation en l'air %.2f puis %.2f"),
		RoleDe(GetOwner()), *GetNameSafe(GetOwner()), Reglage, *R.Nom, M->JumpZVelocity, GraviteMontee, MultipleDescente, M->AirControl, M->BrakingDecelerationFalling, CadenceMontee, CadenceDescente);
}

void UHotPointCorpsEssai::SurPasDeDeplacement(float DeltaSeconds, FVector AnciennePlace, FVector AncienneVitesse)
{
	// seulement pour un réglage qui demande une descente plus rapide : hors de là, la gravité reste celle que le pack pose lui-même
	if (Reglage == 0 || FMath::IsNearlyEqual(MultipleDescente, 1.f))
	{
		return;
	}
	const ACharacter* Perso = Cast<ACharacter>(GetOwner());
	UCharacterMovementComponent* M = Perso ? Perso->GetCharacterMovement() : nullptr;
	if (M)
	{
		M->GravityScale = (M->IsFalling() && M->Velocity.Z < 0.0) ? GraviteMontee * MultipleDescente : GraviteMontee;
	}
}

bool UHotPointCorpsEssai::GesteEnCours(const ACharacter* Perso)
{
	TInlineComponentArray<USkeletalMeshComponent*> Maillages(Perso);
	for (const USkeletalMeshComponent* Maillage : Maillages)
	{
		const UAnimInstance* Anim = Maillage ? Maillage->GetAnimInstance() : nullptr;
		if (Anim && Anim->IsAnyMontagePlaying())      // AnimInstance.h l. 749
		{
			return true;
		}
	}
	return false;
}

void UHotPointCorpsEssai::PoserCadence(ACharacter* Perso, float Voulue)
{
	// L'animation suit le saut (méthode de la fiche TJ1, seconde tentative du 16/11) : en l'air, le temps du graphe d'animation de ce corps
	// est multiplié par « durée attendue par l'animation / durée réelle » (USkeletalMeshComponent::GlobalAnimRateScale : SkeletalMeshComponent.h
	// l. 677, appliquée dans SkeletalMeshComponent.cpp l. 1765-1784). Au sol, ou pendant un geste joué par-dessus, l'appelant demande 1.
	// Ce code n'écrit jamais la cadence d'un geste : AccorderRecharge reste le seul à le faire.
	if (FMath::IsNearlyEqual(Voulue, CadencePosee))
	{
		return;
	}
	CadencePosee = Voulue;
	TInlineComponentArray<USkeletalMeshComponent*> Maillages(Perso);
	for (USkeletalMeshComponent* Maillage : Maillages)
	{
		if (Maillage && Maillage->GetAnimInstance())
		{
			Maillage->GlobalAnimRateScale = Voulue;
		}
	}
}

void UHotPointCorpsEssai::EcrireValeurs(const FString& Titre) const
{
	const ACharacter* Perso = Cast<ACharacter>(GetOwner());
	const UCharacterMovementComponent* M = Perso ? Perso->GetCharacterMovement() : nullptr;
	if (!M)
	{
		return;
	}
	UE_LOG(LogHotPoint, Warning, TEXT("TJ1 CORPS VALEURS (%s) : %s | reglage %d « %s » | saut %.0f cm/s | gravite %.2f | controle en l'air %.2f (x%.1f sous %.0f cm/s) | freinage en chute %.0f | frottement en chute %.2f | ")
		TEXT("sauts permis %d | appui long %.2f s | vitesse max %.0f | acceleration %.0f | freinage a pied %.0f | frottement au sol %.1f (facteur %.1f) | pente franchie %.0f deg | marche montee %.0f cm | classe du deplacement %s"),
		RoleDe(GetOwner()), *Titre, Reglage, *NomDuReglage(), M->JumpZVelocity, M->GravityScale, M->AirControl, M->AirControlBoostMultiplier, M->AirControlBoostVelocityThreshold,
		M->BrakingDecelerationFalling, M->FallingLateralFriction, Perso->JumpMaxCount, Perso->JumpMaxHoldTime, M->GetMaxSpeed(), M->GetMaxAcceleration(), M->BrakingDecelerationWalking,
		M->GroundFriction, M->BrakingFrictionFactor, M->GetWalkableFloorAngle(), M->MaxStepHeight, *M->GetClass()->GetName());
}

void UHotPointCorpsEssai::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	ACharacter* Perso = Cast<ACharacter>(GetOwner());
	UCharacterMovementComponent* M = Perso ? Perso->GetCharacterMovement() : nullptr;
	const UWorld* Monde = GetWorld();
	if (!M || !Monde)
	{
		return;
	}
	if (!bOrigineRelevee)
	{
		Appliquer();      // relève les valeurs du pack, et pose le réglage reçu du serveur
	}
	// le réglage par défaut : posé une fois par le serveur (il se réplique comme un choix fait par F6)
	if (!bDefautPose && Perso->HasAuthority())
	{
		bDefautPose = true;
		const FString Defaut = CVarCorpsParDefaut.GetValueOnGameThread().TrimStartAndEnd();
		const TArray<FHotPointReglageCorps>& Tous = Reglages();
		for (int32 I = 1; Reglage == 0 && !Defaut.IsEmpty() && I < Tous.Num(); ++I)
		{
			if (Tous[I].Nom.Equals(Defaut, ESearchCase::IgnoreCase))
			{
				Reglage = static_cast<uint8>(I);
				Appliquer();
			}
		}
	}
	const bool bSimule = Perso->HasAuthority() || Perso->GetLocalRole() == ROLE_AutonomousProxy;
	const bool bEnLAir = M->IsFalling();
	const float Vz = static_cast<float>(Perso->GetVelocity().Z);

	// la gravité plus forte à la descente : posée à la fin de chaque pas de déplacement, sur les machines qui simulent ce joueur
	if (bSimule && !bPasSuivi)
	{
		bPasSuivi = true;
		Perso->OnCharacterMovementUpdated.AddDynamic(this, &UHotPointCorpsEssai::SurPasDeDeplacement);
	}

	// l'animation suit le saut : en l'air et sans geste joué par-dessus, la cadence du réglage (montée puis descente) ; sinon 1
	{
		float Voulue = 1.f;
		if (bEnLAir)
		{
			const bool bGeste = GesteEnCours(Perso);
			if (!bGeste && Reglage != 0 && CVarCadenceSaut.GetValueOnGameThread() != 0)
			{
				Voulue = Vz > 0.f ? CadenceMontee : CadenceDescente;
			}
			SautCadenceS += FMath::IsNearlyEqual(Voulue, 1.f) ? 0.f : DeltaTime;
			SautGesteS += bGeste ? DeltaTime : 0.f;
		}
		PoserCadence(Perso, Voulue);
	}

	// une demande faite par la commande de développement (voir son commentaire) : appliquée ici, hors de tout script
	if (DemandeEnAttente >= 0)
	{
		const int32 Voulu = DemandeEnAttente;
		DemandeEnAttente = -1;
		Choisir(Voulu);
		EcrireValeurs(TitreDemande);
	}

	// F6, chez le joueur local à pied : réglage suivant
	const APlayerController* PC = Cast<APlayerController>(Perso->GetController());
	if (PC && PC->IsLocalController())
	{
		const bool bF6 = PC->IsInputKeyDown(EKeys::F6) || PC->WasInputKeyJustPressed(EKeys::F6);
		if (bF6 && !bF6Vue && !UHotPointMenusPack::EstOuvert(Monde))
		{
			Choisir(Reglage + 1);
		}
		bF6Vue = bF6;
		// F7 : l'ancien tir ou le nouveau (modèle d'arme, avec dispersion), pour comparer en jeu
		const bool bF7 = PC->IsInputKeyDown(EKeys::F7) || PC->WasInputKeyJustPressed(EKeys::F7);
		if (bF7 && !bF7Vue && !UHotPointMenusPack::EstOuvert(Monde))
		{
			UHotPointPackJoueur::BasculerTirModele();
		}
		bF7Vue = bF7;
	}

	// la mesure de chaque saut, telle que CETTE machine le voit
	const double Maintenant = Monde->GetTimeSeconds();
	const FVector Place = Perso->GetActorLocation();
	if (!bEnLAir)
	{
		PlaceAuSol = Place;
		TempsAuSol = Maintenant;
	}
	if (bEnLAir && !bEnLAirVu)
	{
		Mesure.Commencer(TempsAuSol > 0.0 ? TempsAuSol : Maintenant, TempsAuSol > 0.0 ? PlaceAuSol : Place, Vz);
		SautCadenceS = FMath::IsNearlyEqual(CadencePosee, 1.f) ? 0.f : DeltaTime;
		SautGesteS = (bEnLAir && GesteEnCours(Perso)) ? DeltaTime : 0.f;
		Mesure.Suivre(Maintenant, Place);
	}
	else if (bEnLAir)
	{
		Mesure.Suivre(Maintenant, Place);
	}
	else if (bEnLAirVu && Mesure.bEnCours)
	{
		Mesure.bEnCours = false;
		UE_LOG(LogHotPoint, Warning, TEXT("TJ1 CORPS (%s) : %s de %s | reglage %d « %s » | depart %.0f cm/s | hauteur %.0f cm | montee %.2f s | en l'air %.2f s | distance %.0f cm | denivele %.0f cm | cadence du saut pendant %.2f s | geste pendant %.2f s"),
			RoleDe(Perso), Mesure.VitesseDepart > 100.f ? TEXT("SAUT") : TEXT("CHUTE"), *Perso->GetName(), Reglage, *NomDuReglage(), Mesure.VitesseDepart, Mesure.HauteurCm(),
			Mesure.MonteeS(), Mesure.EnLAirS(Maintenant), Mesure.DistanceCm(Place), Place.Z - Mesure.Z0, SautCadenceS, SautGesteS);
	}
	bEnLAirVu = bEnLAir;
}
