#include "Weapons/HotPointContact.h"
#include "Mecaniques/HotPointAnnonce.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Core/HotPointEtatJoueur.h"
#include "Data/HotPointTablesJeu.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/IConsoleManager.h"
#include "HotPoint.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "PNJ/HotPointCivil.h"
#include "Player/HotPointActeur.h"
#include "Player/HotPointJoueurFPS.h"
#include "Player/HotPointJoueurPack.h"
#include "Player/HotPointTouches.h"
#include "Police/HotPointPolicierIA.h"
#include "Police/HotPointProcedure.h"
#include "Prison/HotPointBlessure.h"
#include "Sac/HotPointSac.h"
#include "Sens/HotPointSens.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "UI/HotPointMenusPack.h"
#include "UI/HotPointOptionsTC4.h"
#include "UI/HotPointTextes.h"
#include "Ville/Commerces/HotPointVilleOutils.h"
#include "Weapons/HotPointArmes.h"
#include "Weapons/HotPointBrasMelee.h"
#include "Weapons/HotPointCibleBalle.h"
#include "Weapons/HotPointGrenades.h"
#include "Weapons/HotPointSante.h"

namespace HotPointContact
{
	/** Après un étourdissement ou un aveuglement, la victime en est protégée ce temps [s] : jamais bloquée à la chaîne */
	constexpr double ProtectionS = 6.0;
	/** Deux coups de la même série au plus à ce délai [s] */
	constexpr double SerieS = 4.0;

	const TArray<FLigne>& Lignes()
	{
		static TArray<FLigne> Liste;
		if (Liste.Num() > 0) { return Liste; }
		TArray<TMap<FString, FString>> Csv;
		HotPointUI::LireCsv(TEXT("Data/Contact.csv"), Csv);
		for (const TMap<FString, FString>& C : Csv)
		{
			const auto N = [&C](const TCHAR* Cle, float Defaut = 0.f) { return HotPointUI::Nombre(C, Cle, Defaut); };
			FLigne L;
			L.Nom = FName(*HotPointUI::Chaine(C, TEXT("Name")));
			L.bNonLetal = HotPointUI::Chaine(C, TEXT("genre")) == TEXT("NON_LETAL");
			L.PorteeCm = N(TEXT("portee_m")) * 100.f;
			L.AngleDeg = N(TEXT("angle_deg"));
			L.CadenceS = FMath::Max(0.1f, N(TEXT("cadence_s"), 1.f));
			L.Degats = N(TEXT("degats"));
			L.EtourdiS = N(TEXT("etourdi_s"));
			L.VitesseEtourdi = FMath::Clamp(N(TEXT("vitesse_etourdi_pct"), 100.f) / 100.f, 0.f, 1.f);
			L.CoupsPourEtourdir = FMath::Max(1, FMath::RoundToInt32(N(TEXT("coups_pour_etourdir"), 1.f)));
			L.ReculCmS = N(TEXT("recul_cm_s"));
			L.AveugleS = N(TEXT("aveugle_s"));
			L.Charges = FMath::Clamp(FMath::RoundToInt32(N(TEXT("charges"))), 0, 255);
			L.RechargeS = N(TEXT("recharge_s"));
			L.GesteS = FMath::Clamp(N(TEXT("geste_s"), 0.5f), 0.25f, 1.f);
			L.Bruit = FName(*HotPointUI::Chaine(C, TEXT("bruit")));
			L.Acte = FName(*HotPointUI::Chaine(C, TEXT("acte")));
			L.Affiche = HotPointUI::Chaine(C, TEXT("nom"));
			if (!L.Nom.IsNone()) { Liste.Add(L); }
		}
		return Liste;
	}

	const FLigne* Trouver(FName Nom)
	{
		return Lignes().FindByPredicate([Nom](const FLigne& L) { return L.Nom == Nom; });
	}

	bool Devant(const FVector& Oeil, const FVector& Regard, const FVector& Centre, float Rayon, float DemiHauteur, float PorteeCm, float AngleDeg, double* Ecart)
	{
		// le point de son axe à hauteur du regard : on vise un corps debout, pas son nombril
		const double Droit = FMath::Max(0.0, static_cast<double>(DemiHauteur) - Rayon);
		FVector Point = Centre;
		Point.Z = FMath::Clamp(Oeil.Z + Regard.Z * FVector::Dist2D(Oeil, Centre), Centre.Z - Droit, Centre.Z + Droit);
		const FVector Vers = Point - Oeil;
		const double D = Vers.Size();
		if (D - Rayon > PorteeCm) { return false; }
		const double Angle = D > 1.0 ? FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Vers / D, Regard.GetSafeNormal()), -1.0, 1.0))) : 0.0;
		const double Largeur = FMath::RadiansToDegrees(FMath::Atan2(static_cast<double>(Rayon), FMath::Max(1.0, D)));
		if (Ecart) { *Ecart = Angle; }
		return Angle <= AngleDeg + Largeur;
	}

	static bool EstPolicier(const AActor* A)
	{
		const APawn* P = Cast<APawn>(A);
		if (P && Cast<AHotPointPolicierIA>(P->GetController())) { return true; }
		const AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(A);
		return E && E->GetEquipe() == EHotPointEquipe::Police;
	}

	static USoundBase* Son(const TCHAR* Chemin) { return LoadObject<USoundBase>(nullptr, Chemin); }

#if !UE_BUILD_SHIPPING
	/** HotPoint.Contact.Frapper [1 = non létal] : le joueur local frappe comme à la touche ; écrit au journal ce qui l'en empêche */
	static FAutoConsoleCommandWithWorldAndArgs CmdFrapper(TEXT("HotPoint.Contact.Frapper"), TEXT("Essais : le joueur local frappe (0) ou se sert de son objet non létal (1), et dit au journal son état"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* W)
		{
			const APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
			APawn* P = PC ? PC->GetPawn() : nullptr;
			UHotPointContact* C = P ? UHotPointContact::De(P) : nullptr;
			const AHotPointJoueurFPS* FPS = Cast<AHotPointJoueurFPS>(P);
			const bool bNonLetal = Args.Num() > 0 && Args[0] == TEXT("1");
			const FLigne* L = C ? C->Porte(bNonLetal) : nullptr;
			UE_LOG(LogHotPoint, Display, TEXT("T38 essai : pion %s, composant %d, objet %s, peut agir %d, souris affichée %d, menu %d, case %d"), P ? *P->GetName() : TEXT("aucun"), C != nullptr,
				L ? *L->Nom.ToString() : TEXT("aucun"), FPS && FPS->PeutUtiliserFPS(), PC && PC->bShowMouseCursor, W && UHotPointMenusPack::EstOuvert(W), FPS ? FPS->CaseFPS() : -9);
			if (C) { C->Demander(bNonLetal); }
		}));
	/** HotPoint.Contact.Geste OBJET : ne montre que son geste (photos et essais : aucun coup, rien dans le sac n'est demandé) */
	static FAutoConsoleCommandWithWorldAndArgs CmdGeste(TEXT("HotPoint.Contact.Geste"), TEXT("Essais : montre le geste de cet objet (MATRAQUE, BATTE, TASER...)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* W)
		{
			const APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
			UHotPointContact* C = PC && PC->GetPawn() ? UHotPointContact::De(PC->GetPawn()) : nullptr;
			if (C && Args.Num() > 0) { C->EssayerGeste(FName(*Args[0])); }
		}));
	/** HotPoint.Contact.Subir OBJET : le joueur local subit ce que fait cet objet (étourdi, aveuglé), pour regarder son écran */
	static FAutoConsoleCommandWithWorldAndArgs CmdSubir(TEXT("HotPoint.Contact.Subir"), TEXT("Essais (partie seul) : subir l'effet de cet objet (TASER, SPRAY_POIVRE...)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* W)
		{
			const APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
			const FLigne* L = Args.Num() > 0 ? HotPointContact::Trouver(FName(*Args[0])) : nullptr;
			if (PC && PC->GetPawn() && L) { UHotPointContact::ServeurNeutraliser(PC->GetPawn(), L->EtourdiS, L->VitesseEtourdi, L->AveugleS); }
		}));
#endif
}

UHotPointContact::UHotPointContact()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UHotPointContact::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UHotPointContact, bEtourdi);
	DOREPLIFETIME(UHotPointContact, Vitesse);
	DOREPLIFETIME_CONDITION(UHotPointContact, bAveugle, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointContact, Reserve, COND_OwnerOnly);
}

void UHotPointContact::EndPlay(const EEndPlayReason::Type Raison)
{
	ReprendreGeste();
	const APawn* P = Cast<APawn>(GetOwner());
	APlayerController* PC = P ? Cast<APlayerController>(P->GetController()) : nullptr;
	if (Noir > 0.f && PC && PC->IsLocalController() && PC->PlayerCameraManager) { PC->PlayerCameraManager->StopCameraFade(); }
	Super::EndPlay(Raison);
}

const HotPointContact::FLigne* UHotPointContact::Porte(bool bNonLetal) const
{
	const UHotPointSac* Sac = UHotPointSac::De(GetOwner());
	if (!Sac) { return nullptr; }
	for (const HotPointContact::FLigne& L : HotPointContact::Lignes())
	{
		if (L.bNonLetal == bNonLetal && Sac->GetContenu().Combien(L.Nom) > 0) { return &L; }
	}
	return nullptr;
}

int32 UHotPointContact::Charges(FName Objet) const
{
	const HotPointContact::FLigne* L = HotPointContact::Trouver(Objet);
	const FHotPointChargeContact* C = Reserve.FindByPredicate([Objet](const FHotPointChargeContact& E) { return E.Objet == Objet; });
	return C ? C->Reste : (L ? L->Charges : 0);
}

FHotPointChargeContact& UHotPointContact::Charge(const HotPointContact::FLigne& L)
{
	if (FHotPointChargeContact* C = Reserve.FindByPredicate([&L](const FHotPointChargeContact& E) { return E.Objet == L.Nom; })) { return *C; }
	FHotPointChargeContact Neuf;
	Neuf.Objet = L.Nom;
	Neuf.Reste = static_cast<uint8>(L.Charges);
	return Reserve[Reserve.Add(Neuf)];
}

void UHotPointContact::Demander(bool bNonLetal)
{
	const HotPointContact::FLigne* L = Porte(bNonLetal);
	const double T = GetWorld()->GetTimeSeconds();
	if (!L)
	{
		Dire(bNonLetal ? TEXT("Aucun objet non létal dans ton sac") : TEXT("Aucune arme de mêlée dans ton sac"), 1.5f);
		return;
	}
	if (T < ProchainGeste || UHotPointAnnonceAttaque::Phase(GetOwner()) != EHotPointPhaseAttaque::Libre) { return; }
	if (L->Charges > 0 && Charges(L->Nom) <= 0)
	{
		Dire(L->Affiche + TEXT(" : vide, il se recharge"), 1.5f);
		return;
	}
	// Un appui pendant le repos ne repousse pas le prochain coup possible.
	ProchainGeste = T + L->CadenceS;
	ServeurDemande(bNonLetal);
}

void UHotPointContact::ServeurDemande_Implementation(bool bNonLetal)
{
	const HotPointContact::FLigne* L = Porte(bNonLetal);
	if (!L || bEtourdi
		|| (L->Charges > 0 && Charges(L->Nom) <= 0)) return;
	const FName Geste = UHotPointAnnonceAttaque::Regle(L->Nom) ? L->Nom : FName(TEXT("MELEE"));
	const auto* Temps = UHotPointAnnonceAttaque::Regle(Geste);
	if (!Temps || GetWorld()->GetTimeSeconds() + Temps->PreparationMs / 1000. < ProchainCoup) return;
	UHotPointAnnonceAttaque::Preparer(GetOwner(), Geste,
		[Contact = MakeWeakObjectPtr(this), Objet = L->Nom, bNonLetal]()
		{
			if (!Contact.IsValid()) return;
			const auto* PorteMaintenant = Contact->Porte(bNonLetal);
			if (PorteMaintenant && PorteMaintenant->Nom == Objet) Contact->ServeurUtiliser(bNonLetal);
		});
}

ACharacter* UHotPointContact::ServeurUtiliser(bool bNonLetal)
{
	ACharacter* Moi = Cast<ACharacter>(GetOwner());
	UWorld* W = GetWorld();
	const HotPointContact::FLigne* L = Porte(bNonLetal);
	if (!Moi || !W || !Moi->HasAuthority() || !L || HotPointActeur::Neutralise(Moi) || HotPointActeur::EnVoiture(Moi) || bEtourdi) { return nullptr; }
	if (const AHotPointJoueurFPS* FPS = Cast<AHotPointJoueurFPS>(Moi); FPS && !FPS->PeutUtiliserFPS()) { return nullptr; }
	const double T = W->GetTimeSeconds();
	// 60 ms de marge : deux demandes espacées juste comme il faut peuvent arriver un peu serrées
	if (T < ProchainCoup - 0.06) { return nullptr; }
	if (L->Charges > 0)
	{
		FHotPointChargeContact& C = Charge(*L);
		if (C.Reste == 0) { return nullptr; }
		--C.Reste;
		C.Le = T;
		if (C.Reste == 0 && L->RechargeS <= 0.f)
		{
			// usé : l'objet part ; un autre dans le sac est plein
			if (UHotPointSac* Sac = UHotPointSac::De(Moi)) { Sac->ServeurRetirer(L->Nom, 1); }
			C.Reste = static_cast<uint8>(L->Charges);
			ClientDire(L->Affiche + TEXT(" : vide"), 2.f);
		}
	}
	ProchainCoup = FMath::Max(T, ProchainCoup) + L->CadenceS;

	const bool bPolicier = HotPointContact::EstPolicier(Moi);
	const FVector Oeil = Moi->GetPawnViewLocation();
	const FVector Regard = Moi->GetViewRotation().Vector();
	FHotPointLigneTir Tir;
	const bool bTir = HotPointTablesJeu::TrouverTir(Tir);
	const APlayerState* Etat = Moi->GetPlayerState();
	const double Instant = T - FHotPointHistoriquePositions::Recul(Etat ? Etat->GetPingInMilliseconds() / 1000.0 : 0.0, bTir ? Tir.vue_delai_s : 0.0, bTir ? Tir.rembobinage_max_s : 0.3);
	ACharacter* Cible = nullptr;
	double Mieux = 360.0;
	for (TActorIterator<ACharacter> It(W); It; ++It)
	{
		ACharacter* Lui = *It;
		const UCapsuleComponent* Corps = Lui->GetCapsuleComponent();
		if (Lui == Moi || !Corps || Lui->IsHidden() || Lui->GetAttachParentActor() || FVector::DistSquared(Lui->GetActorLocation(), Oeil) > FMath::Square(L->PorteeCm + 500.0)) { continue; }
		const UHotPointSante* S = Lui->FindComponentByClass<UHotPointSante>();
		const AHotPointCivil* Civil = Cast<AHotPointCivil>(Lui);
		if ((!S && !Civil) || (S && (S->EstATerre() || S->EstMort() || S->EstIntouchable())) || (Civil && Civil->EstMort())) { continue; }
		if (!Civil && HotPointContact::EstPolicier(Lui) == bPolicier) { continue; } // jamais son propre camp
		// Une esquive déjà arrivée au serveur prime sur la compensation du retard.
		if (!HotPointContact::Devant(Oeil, Regard, Lui->GetActorLocation(), Corps->GetScaledCapsuleRadius(),
			Corps->GetScaledCapsuleHalfHeight(), L->PorteeCm, L->AngleDeg)) { continue; }
		const UHotPointTirPack* Passe = UHotPointTirPack::De(Lui);
		double Ecart = 0.0;
		if (!HotPointContact::Devant(Oeil, Regard, Passe ? Passe->PositionA(Instant) : Lui->GetActorLocation(), Corps->GetScaledCapsuleRadius(), Corps->GetScaledCapsuleHalfHeight(), L->PorteeCm, L->AngleDeg, &Ecart)
			|| Ecart >= Mieux || !HotPointActeur::Voit(Moi, Lui, false)) { continue; }
		Mieux = Ecart;
		Cible = Lui;
	}

	if (UHotPointOuie* O = UHotPointOuie::Get(this)) { O->ServeurBruit(L->Bruit, Moi->GetActorLocation(), Moi); }
	if (!Cible) { VoirCoup(false, L->Nom); return nullptr; }
	++NbTouches;
	if (UHotPointProcedure* P = UHotPointProcedure::De(Moi)) { P->ServeurJugerTir(Cible, L->Degats <= 0.f); }
	if (UHotPointArmes::BalleDePoliceSansEffet(Moi, Cible)) { VoirCoup(false, L->Nom); return Cible; }
	VoirCoup(true, L->Nom);

	bool bSonner = L->EtourdiS > 0.f || L->AveugleS > 0.f;
	if (bSonner && L->CoupsPourEtourdir > 1)
	{
		Serie = SerieSur == Cible && T - SerieLe < HotPointContact::SerieS ? Serie + 1 : 1;
		SerieSur = Cible;
		SerieLe = T;
		bSonner = Serie >= L->CoupsPourEtourdir;
		if (bSonner) { Serie = 0; }
	}
	if (bSonner && !ServeurNeutraliser(Cible, L->EtourdiS, L->VitesseEtourdi, L->AveugleS)) { ClientDire(TEXT("Il tient encore debout"), 1.5f); }
	if (L->Degats > 0.f || Cast<AHotPointCivil>(Cible))
	{
		if (UHotPointBlessure* Blessure = Cible->FindComponentByClass<UHotPointBlessure>())
			Blessure->ServeurImpact(Regard, FMath::Max(L->ReculCmS, L->Degats * 2.f), false);
		if (UHotPointSante* S = Cible->FindComponentByClass<UHotPointSante>()) { S->RecevoirDegats(L->Degats, Moi); }
		else if (IHotPointCibleBalle* B = Cast<IHotPointCibleBalle>(Cible))
		{
			FHitResult H(Cible, Cible->GetCapsuleComponent(), Cible->GetActorLocation(), -Regard);
			B->RecevoirBalle(FMath::Max(1.f, L->Degats), Moi, H);	// un civil touché, même sans blessure, prend peur et le dit
		}
	}
	if (L->ReculCmS > 0.f && !HotPointActeur::Neutralise(Cible))
	{
		Cible->LaunchCharacter(FVector(Regard.X, Regard.Y, 0.0).GetSafeNormal() * L->ReculCmS + FVector(0.0, 0.0, 120.0), true, false);
	}
	if (!bPolicier) { HotPointVille::DiffuserCrime(this, EHotPointTypeCrime::Coup, Moi, Cible, Moi->GetActorLocation(), L->Acte); }
	UE_LOG(LogHotPoint, Verbose, TEXT("T38 : %s touche %s avec %s"), *Moi->GetName(), *Cible->GetName(), *L->Nom.ToString());
	return Cible;
}

bool UHotPointContact::ServeurNeutraliser(AActor* Victime, float EtourdiS, float Part, float AveugleS)
{
	if (!Victime || !Victime->HasAuthority()) { return false; }
	if (UHotPointContact* C = De(Victime))
	{
		const double T = C->GetWorld()->GetTimeSeconds();
		if (T < C->ProtegeJusqua) { return false; }
		if (EtourdiS > 0.f)
		{
			C->bEtourdi = true;
			C->Vitesse = Part;
			C->FinEtourdi = T + EtourdiS;
			HotPointActeur::CouperMaintien(Cast<APawn>(Victime));
			C->ClientDire(TEXT("ÉTOURDI"), EtourdiS);
		}
		if (AveugleS > 0.f)
		{
			C->bAveugle = true;
			C->FinAveugle = T + AveugleS;
			C->ClientDire(TEXT("TU NE VOIS PLUS RIEN"), AveugleS);
		}
		C->ProtegeJusqua = FMath::Max(C->FinEtourdi, C->FinAveugle) + HotPointContact::ProtectionS;
		return true;
	}
	// un policier IA : l'étourdissement des grenades de choc ; aveuglé, il ne sait plus tirer non plus
	if (UHotPointGrenades* G = UHotPointGrenades::De(Victime))
	{
		if (G->EstEtourdi()) { return false; }
		G->ServeurEtourdir(FMath::Max(EtourdiS, AveugleS), EtourdiS > 0.f ? Part * 100.f : 40.f);
	}
	return true;
}

void UHotPointContact::SuivreAnnonce(FName Geste, UAnimSequenceBase* Sequence, UAnimMontage* Montage, float Age, float Duree)
{
	AHotPointJoueurFPS* P = Cast<AHotPointJoueurFPS>(GetOwner());
	if (!P || !P->IsLocallyControlled()) return;
	ReprendreGeste();
	ObjetContact = Geste;
	InstanceContact = P->GetMesh()->GetAnimInstance();
	MontageContact = Montage;
	if (P->CaseFPS() >= 0 || !HotPointReglages::VuePremierePersonne()) return;
	if (!Bras)
	{
		Bras = NewObject<UHotPointBrasMelee>(P, TEXT("T38_BrasMelee"));
		Bras->RegisterComponent();
	}
	Bras->Habiller(P->GetMesh());
	const FString Cle = Sequence->GetName() + TEXT("_FP");
	const FString Paquet = FPaths::GetPath(Sequence->GetOutermost()->GetName()) / Cle;
	UAnimSequenceBase* Vue = LoadObject<UAnimSequenceBase>(nullptr, *(Paquet + TEXT(".") + Cle));
	Bras->JouerSequence(Vue ? Vue : Sequence, Age, Duree);
	MontageContact.Reset();
}

void UHotPointContact::VoirCoup_Implementation(bool bTouche, FName Objet)
{
	const APawn* P = Cast<APawn>(GetOwner());
	if (GetNetMode() == NM_DedicatedServer || !P) { return; }
	// Le mouvement qui a commencé à l'annonce traverse déjà le contact. Ne pas le redémarrer.
	const FName Geste = UHotPointAnnonceAttaque::Regle(Objet) ? Objet : FName(TEXT("MELEE"));
	const HotPointContact::FLigne* L = HotPointContact::Trouver(Objet);
	if (bTouche && L && Objet != TEXT("SPRAY_POIVRE") && Objet != TEXT("TASER"))
	{
		const float Force = FMath::Clamp(FMath::Max(L->Degats / 40.f, L->ReculCmS / 550.f), 0.15f, 1.f);
		// Stopper seulement le geste de mêlée confirmé. Ni horloge serveur, ni déplacement, ni visée.
		const float Pause = HotPointOptionsTC4::ArretImpact() * FMath::Lerp(0.018f, 0.052f, Force);
		if (P->IsLocallyControlled() && ObjetContact == Geste && MontageContact.IsValid())
			PauseVoulue = Pause;
		else if (P->IsLocallyControlled() && ObjetContact == Geste && Bras)
			Bras->FigerAImpact(Pause);
		static const TCHAR* Coup = TEXT("/Game/MultiplayerFPSKIT/Audio/Character/HitEffects/SoundCue_Punch.SoundCue_Punch");
		UGameplayStatics::PlaySoundAtLocation(this, HotPointContact::Son(Coup), P->GetPawnViewLocation(), 0.5f + 0.5f * Force, FMath::FRandRange(0.96f, 1.04f) - 0.06f * Force, 0.f,
			LoadObject<USoundAttenuation>(nullptr, TEXT("/Game/MultiplayerFPSKIT/Demo/Lyra_Content/Audio/AttenuationPresets/ATT_Foley.ATT_Foley")));
	}
}

void UHotPointContact::ReprendreGeste()
{
	if (FinPause > 0. && InstanceContact.IsValid() && MontageContact.IsValid() &&
		!InstanceContact->Montage_GetIsStopped(MontageContact.Get()))
		InstanceContact->Montage_Resume(MontageContact.Get());
	FinPause = 0.;
	PauseVoulue = 0.f;
}

namespace
{
	// T38 (31/12) : les gestes, choisis sur mesures et images en jeu. Spray et taser : on tend un bras et on vise ; batte et hache :
	// grand revers à deux mains ; poing américain : directs droite, gauche ; le reste (matraque, machette, bâton) : revers d'une main.

	/** Ce que voient les autres : le corps joue cette fenêtre [s] de cette animation */
	struct FGesteCorps { const TCHAR* Anim; float Debut, Fin; };

	FGesteCorps GesteCorps(FName Objet)
	{
		static const TCHAR* const PoseVisee = TEXT("/Game/Characters/Mannequins/Anims/Pistol/MF_Pistol_Idle_ADS.MF_Pistol_Idle_ADS");
		static const TCHAR* const CoupLarge = TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_02.MM_Attack_02");
		static const TCHAR* const CoupCourt = TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_01.MM_Attack_01");
		if (Objet == TEXT("TASER") || Objet == TEXT("SPRAY_POIVRE")) { return { PoseVisee, 0.f, 0.f }; }
		if (Objet == TEXT("BATTE") || Objet == TEXT("HACHE_POMPIER")) { return { CoupLarge, 0.36f, 0.9f }; }
		if (Objet == TEXT("POING_AMERICAIN")) { return { CoupCourt, 0.09f, 0.45f }; }
		return { CoupCourt, 0.45f, 0.82f };
	}

	/** Ce que voit celui qui frappe : angles (tangage, lacet, roulis) autour des épaules et pas (avant, droite, haut) */
	FHotPointGesteBras GesteBras(FName Objet, bool bGauche)
	{
		if (Objet == TEXT("TASER") || Objet == TEXT("SPRAY_POIVRE"))
		{
			return { TEXT("clavicle_l"), { FRotator::ZeroRotator, FRotator::ZeroRotator, FRotator::ZeroRotator },
				{ FVector(0, 0, -3), FVector(4, 0, 0), FVector(4, 0, 0) } };
		}
		if (Objet == TEXT("BATTE") || Objet == TEXT("HACHE_POMPIER"))
		{
			return { NAME_None, { FRotator(10, 22, 15), FRotator(2, 0, 0), FRotator(-8, -20, -15) },
				{ FVector(-4, 3, 3), FVector(6, 0, 0), FVector(3, -3, -2) } };
		}
		if (Objet == TEXT("POING_AMERICAIN"))
		{
			const float C = bGauche ? -1.f : 1.f;
			return { bGauche ? TEXT("clavicle_r") : TEXT("clavicle_l"), { FRotator(0, 8 * C, 0), FRotator(2, -6 * C, 0), FRotator(0, -2 * C, 0) },
				{ FVector(-6, 4 * C, -4), FVector(10, -3 * C, 0), FVector(3, 0, -1) } };
		}
		return { TEXT("clavicle_l"), { FRotator(10, 22, 12), FRotator(2, 0, 0), FRotator(-8, -22, -14) },
			{ FVector(0, 2, 3), FVector(8, 0, 1), FVector(3, -3, -1) } };
	}
}

void UHotPointContact::JouerGeste(FName Objet)
{
	ReprendreGeste();
	MontageContact.Reset();
	ObjetContact = Objet;
	AHotPointJoueurFPS* P = Cast<AHotPointJoueurFPS>(GetOwner());
	UAnimInstance* Corps = P && GetNetMode() != NM_DedicatedServer ? P->GetMesh()->GetAnimInstance() : nullptr;
	if (!Corps) { return; }
	const HotPointContact::FLigne* L = HotPointContact::Trouver(Objet);
	const bool bProjete = Objet == TEXT("SPRAY_POIVRE") || Objet == TEXT("TASER");
	const bool bMains = P->CaseFPS() < 0;
	// à mains nues et à la première personne, le corps garde les mains hors de sa vue : des bras à lui devant l'œil.
	// Sinon le corps joue le geste (arme en main : la crosse du fusil, le poing du pistolet ; les autres joueurs : toujours le corps)
	if (bMains && P->IsLocallyControlled() && HotPointReglages::VuePremierePersonne())
	{
		if (L) { MontrerBras(*P, *L); }
	}
	else
	{
		// à mains nues le schéma « libre » joue dans « DefaultSlot » ; accroupi, le schéma du pack (ABP_Manny) repose le haut du
		// corps après elle : sa couche « UpperBody ». Arme en main, les armes à feu jouent leurs gestes dans « DefaultSlot ».
		const FName Couche = !bMains || P->CorpsLibreFPS() ? TEXT("DefaultSlot") : TEXT("UpperBody");
		const FGesteCorps G = GesteCorps(Objet);
		const TCHAR* Arme = bProjete ? TEXT("Pistol/Anim_Arms_Pistol_Fire") :
			P->PoingFPS() ? TEXT("Pistol/Anim_Arms_Pistol_Melee") : TEXT("Rifle/Anim_Arms_AmericanRifle_Melee");
		const FString Dossier = TEXT("/Game/MultiplayerFPSKIT/Character/Animations/WeaponAnims/");
		const FString Chemin = bMains ? FString(G.Anim) : Dossier + Arme + TEXT(".") + FPaths::GetCleanFilename(Arme);
		if (UAnimSequenceBase* A = LoadObject<UAnimSequenceBase>(nullptr, *Chemin))
		{
			P->RelierGestesFPS(!bMains);
			const float Duree = L ? L->GesteS : 0.5f;
			UAnimMontage* Montage = nullptr;
			if (bMains)
			{
				// la même fenêtre qu'aux yeux, dans le même temps ; la pose de visée est immobile : on la tient ce temps-là
				const float Fin = G.Fin > G.Debut ? G.Fin : Duree;
				const float Allure = (Fin - G.Debut) / Duree;
				Montage = Corps->PlaySlotAnimationAsDynamicMontage(A, Couche, 0.08f, 0.14f, Allure, 1, A->GetPlayLength() - Fin, G.Debut);
				// ces animations font avancer le corps : un geste ne doit jamais déplacer personne (le serveur décide de la place)
				if (FAnimMontageInstance* Coup = Corps->GetActiveInstanceForMontage(Montage)) { Coup->PushDisableRootMotion(); }
			}
			else
			{
				Montage = Corps->PlaySlotAnimationAsDynamicMontage(A, Couche, 0.04f, 0.1f, Objet == TEXT("SPRAY_POIVRE") ? 0.6f : 1.f);
			}
			InstanceContact = Corps;
			MontageContact = Montage;
			UE_LOG(LogHotPoint, Verbose, TEXT("T38 geste : %s (%.2f s) %s"), *A->GetName(), A->GetPlayLength(), Montage ? TEXT("joué") : TEXT("REFUSÉ par le squelette"));
		}
	}
	if (bProjete) return;
	const int32 N = 1 + static_cast<int32>(GFrameCounter % 3);
	const FString Air = FString::Printf(TEXT("/Game/MultiplayerFPSKIT/Demo/Lyra_Content/Audio/Sounds/SFX/Lyra_MeleeWhoosh_0%d.Lyra_MeleeWhoosh_0%d"), N, N);
	UGameplayStatics::PlaySoundAtLocation(this, HotPointContact::Son(*Air), P->GetPawnViewLocation(), 0.7f, 1.f, 0.f,
		LoadObject<USoundAttenuation>(nullptr, TEXT("/Game/MultiplayerFPSKIT/Demo/Lyra_Content/Audio/AttenuationPresets/ATT_Foley.ATT_Foley")));
}

void UHotPointContact::MontrerBras(AHotPointJoueurFPS& P, const HotPointContact::FLigne& L)
{
	if (!Bras)
	{
		Bras = NewObject<UHotPointBrasMelee>(&P, TEXT("T38_BrasMelee"));
		Bras->RegisterComponent();
	}
	Bras->Habiller(P.GetMesh());
	Bras->Jouer(GesteBras(L.Nom, bGaucheAuProchain), L.GesteS);
	if (L.Nom == TEXT("POING_AMERICAIN")) { bGaucheAuProchain = !bGaucheAuProchain; }
}

void UHotPointContact::Dire(const FString& Texte, float DureeS)
{
	Invite = Texte;
	InviteFin = GetWorld()->GetTimeSeconds() + DureeS;
}

void UHotPointContact::ClientDire_Implementation(const FString& Texte, float DureeS) { Dire(Texte, DureeS); }

void UHotPointContact::TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Fonction)
{
	Super::TickComponent(Delta, Type, Fonction);
	const double T = GetWorld()->GetTimeSeconds();
	APawn* P = Cast<APawn>(GetOwner());
	if (FinPause > 0.)
	{
		if (T >= FinPause || !P || !P->IsLocallyControlled() || HotPointOptionsTC4::ArretImpact() <= 0.f)
			ReprendreGeste();
	}
	else if (PauseVoulue > 0.f)
	{
		UAnimMontage* Montage = MontageContact.Get();
		UAnimInstance* Anim = InstanceContact.Get();
		if (!Montage || !Anim || !P || !P->IsLocallyControlled() || !Anim->Montage_IsPlaying(Montage)
			|| Montage->HasRootMotion() || HotPointOptionsTC4::ArretImpact() <= 0.f)
			PauseVoulue = 0.f;
		else
		{
			// Une réponse tardive ne doit pas geler la fin du geste.
			const float Part = Anim->Montage_GetPosition(Montage) / FMath::Max(Montage->GetPlayLength(), 0.001f);
			if (Part > 0.65f) PauseVoulue = 0.f;
			else if (Part >= 0.28f)
			{
				Anim->Montage_Pause(Montage);
				FinPause = T + PauseVoulue;
				PauseVoulue = 0.f;
			}
		}
	}
	if (!P) { return; }
	if (P->HasAuthority())
	{
		// à terre ou menotté : les règles de l'agonie et de l'arrestation prennent la suite
		if (bEtourdi && (T >= FinEtourdi || HotPointActeur::Neutralise(P))) { bEtourdi = false; Vitesse = 1.f; }
		if (bAveugle && T >= FinAveugle) { bAveugle = false; }
		for (FHotPointChargeContact& C : Reserve)
		{
			const HotPointContact::FLigne* L = HotPointContact::Trouver(C.Objet);
			if (L && L->RechargeS > 0.f && C.Reste < L->Charges && T - C.Le >= L->RechargeS)
			{
				C.Reste = static_cast<uint8>(L->Charges);
				ClientDire(L->Affiche + TEXT(" rechargé"), 1.5f);
			}
		}
	}
	APlayerController* PC = Cast<APlayerController>(P->GetController());
	if (!PC || !PC->IsLocalController()) { return; }
	if (!Invite.IsEmpty() && T >= InviteFin) { Invite.Reset(); }
	// aveuglé : presque noir tout de suite, puis la vue revient en une demi-seconde
	const float But = bAveugle ? 0.995f : 0.f;	// à 0,97 on reconnaissait encore rues et silhouettes (photos du 31/12)
	if (Noir != But)
	{
		Noir = bAveugle ? But : FMath::Max(0.f, Noir - 2.f * Delta);
		if (PC->PlayerCameraManager)
		{
			if (Noir > 0.f) { PC->PlayerCameraManager->SetManualCameraFade(Noir, FLinearColor::Black, false); }
			else { PC->PlayerCameraManager->StopCameraFade(); }
		}
	}
	const bool bA = PC->IsInputKeyDown(HotPointTouches::Touche(TEXT("Frapper")));
	const bool bW = PC->IsInputKeyDown(HotPointTouches::Touche(TEXT("NonLetal")));
	const AHotPointJoueurFPS* FPS = Cast<AHotPointJoueurFPS>(P);
	const bool bLibre = FPS && FPS->PeutUtiliserFPS() && !PC->bShowMouseCursor && !UHotPointMenusPack::EstOuvert(GetWorld());
	if (bLibre && bA && !bTenueMelee) { Demander(false); }
	else if (bLibre && bW && !bTenueNonLetal) { Demander(true); }
	bTenueMelee = bA;
	bTenueNonLetal = bW;
}
