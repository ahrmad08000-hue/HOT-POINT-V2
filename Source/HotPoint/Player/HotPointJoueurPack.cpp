#include "Player/HotPointJoueurPack.h"
#include "Competences/HotPointCompetences.h"
#include "Partie/Filieres/HotPointSortieJoueur.h"
#include "Player/HotPointSiege.h"
#include "Signature/HotPointSignature.h"
#include "Personnages/HotPointAssemblage.h"
#include "Player/HotPointJoueurFPS.h"
#include "Vehicles/Habillage/HotPointGestesVoiture.h"
#include "Player/HotPointMains.h"
#include "Police/HotPointProcedure.h"
#include "Weapons/HotPointContact.h"
#include "Sens/HotPointRadio.h"
#include "Sens/HotPointSens.h"
#include "Salon/HotPointSalon.h"
#include "Sac/HotPointSac.h"
#include "Sac/HotPointSacAuSol.h"

#include "Player/HotPointTouches.h"
#include "Player/HotPointCorpsEssai.h"
#include "ModeleArme/HotPointTirModele.h"
#include "ModeleArme/HotPointTireurPersonnage.h"
#include "Munitions/HotPointMunitionsJoueur.h"
#include "UI/HotPointTextes.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/Skeleton.h"
#include "AudioDevice.h"
#include "Sound/SoundSubmix.h"
#include "Engine/LocalPlayer.h"
#include "Engine/SkeletalMesh.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedPlayerInput.h"
#include "InputAction.h"
#include "InputKeyEventArgs.h"
#include "InputMappingContext.h"
#include "Camera/CameraActor.h"
#include "Components/CapsuleComponent.h"
#include "Engine/HitResult.h"
#include "EngineUtils.h"
#include "Engine/NetConnection.h"
#include "Engine/NetDriver.h"
#include "HAL/PlatformMemory.h"
#include "Misc/App.h"
#include "Police/HotPointPolice.h"
#include "Piste/HotPointPiste.h"
#include "Police/HotPointPolicierIA.h"
#include "Weapons/HotPointArmes.h"
#include "Weapons/HotPointArmesDonnees.h"
#include "Weapons/HotPointBalleVitres.h"
#include "Weapons/HotPointCibleBalle.h"
#include "Weapons/HotPointMods.h"
#include "Weapons/HotPointSante.h"
#include "Weapons/HotPointTete.h"
#include "Equipement/HotPointArmure.h"
#include "Equipement/HotPointPriseGilet.h"
#include "Prison/HotPointSoins.h"
#include "Prison/HotPointBlessure.h"
#include "Prison/HotPointTableArrestation.h"
#include "Player/HotPointATerrePack.h"
#include "Prison/HotPointArrestation.h"
#include "Vehicles/Degats/HotPointDegatsVoiture.h"
#include "Prison/HotPointPrison.h"
#include "TimerManager.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Vehicles/Voiture/HotPointCarrosserie.h"
#include "Circulation/HotPointCirculationSousSysteme.h"
#include "Circulation/HotPointVoitureCirculation.h"
#include "Sens/HotPointSens.h"
#include "Components/BoxComponent.h"
#include "Data/HotPointTableJoueur.h"
#include "GameplayTagContainer.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointEvenements.h"
#include "Core/HotPointTypes.h"
#include "Data/HotPointLignesJeu.h"
#include "Data/HotPointTablesJeu.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/GameModeBase.h"
#include "Partie/HotPointDepartsExtraction.h"
#include "Partie/HotPointExtractionPartie.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointViesPartie.h"
#include "Partie/HotPointReapparitionPartie.h"
#include "Partie/HotPointReanimation.h"
#include "Partie/HotPointCompteurPartie.h"
#include "HAL/IConsoleManager.h"
#include "HotPoint.h"
#include "Misc/ConfigCacheIni.h"
#include "Net/UnrealNetwork.h"
#include "Prison/HotPointTableArrestation.h"
#include "UI/HotPointInterfaceJeu.h"
#include "UI/HotPointMenusPack.h"
#if WITH_EDITOR
#include "Engine/Blueprint.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "UObject/CoreNetTypes.h"
#endif
#include "Reseau/HotPointCanalActeur.h"

namespace
{
	// La base court à 500 cm/s (allure normale) et à 700 avec MAJ (relevé du 14/11, Tools/joueur/controle_enquete.py) :
	// au-dessus de ce seuil, le serveur compte que le joueur court.
	TAutoConsoleVariable<float> CVarSeuilCourse(TEXT("HotPoint.JoueurPack.SeuilCourse"), 560.f,
		TEXT("Vitesse au sol [cm/s] au-dessus de laquelle le serveur compte que le joueur de la base court (endurance)"));

	const TCHAR* SectionReglages = TEXT("HotPoint.Reglages");
	float GChampDeVision = -1.f;
	int32 GVuePremiere = -1;
	float GSensibilite = -1.f;
	int32 GInverser = -1;
	float GVolumeGeneral = -1.f;
	int32 GFenetreChoisie = -1;
	float GMargeEcran = -1.f;
	float GTailleInterface = -1.f;

	// La visée dans le viseur : où est le centre de la fenêtre par rapport au centre de la pièce de visée, et où se tient l'œil
	TAutoConsoleVariable<float> CVarViseurReculFusil(TEXT("HotPoint.JoueurPack.ViseurReculFusil"), 13.f,
		TEXT("Visée dans le viseur, arme longue : distance de l'œil derrière le viseur [cm]"));
	TAutoConsoleVariable<float> CVarViseurHautFusil(TEXT("HotPoint.JoueurPack.ViseurHautFusil"), 0.94f,
		TEXT("Visée dans le viseur, arme longue : hauteur du centre de la fenêtre au-dessus du centre de la pièce [cm]"));
	TAutoConsoleVariable<float> CVarViseurReculPistolet(TEXT("HotPoint.JoueurPack.ViseurReculPistolet"), 33.f,
		TEXT("Visée dans le viseur, arme de poing : distance de l'œil derrière le viseur [cm]"));
	TAutoConsoleVariable<float> CVarViseurHautPistolet(TEXT("HotPoint.JoueurPack.ViseurHautPistolet"), 0.71f,
		TEXT("Visée dans le viseur, arme de poing : hauteur du centre de la fenêtre au-dessus du centre de la pièce [cm]"));
	TAutoConsoleVariable<float> CVarViseurDroiteFusil(TEXT("HotPoint.JoueurPack.ViseurDroiteFusil"), 0.012f,
		TEXT("Visee dans le viseur, arme longue : decalage vers la droite du reticule du viseur par rapport au centre de la piece [cm]"));
	TAutoConsoleVariable<float> CVarViseurDroitePistolet(TEXT("HotPoint.JoueurPack.ViseurDroitePistolet"), -0.21f,
		TEXT("Visee dans le viseur, arme de poing : decalage vers la droite du reticule du viseur par rapport au centre de la piece [cm]"));
	TAutoConsoleVariable<float> CVarMireHaut(TEXT("HotPoint.JoueurPack.MireHaut"), -0.15f,
		TEXT("Visée par la hausse et le guidon : hauteur de la ligne de mire par rapport au dessus de l'arme [cm]"));
	TAutoConsoleVariable<float> CVarMireRetrait(TEXT("HotPoint.JoueurPack.MireRetrait"), 1.0f,
		TEXT("Visée par la hausse et le guidon : place de la hausse depuis l'arrière de l'arme [cm]"));
	TAutoConsoleVariable<int32> CVarAlignerArme(TEXT("HotPoint.JoueurPack.AlignerArme"), 1,
		TEXT("1 : en visée, l'arme est redressée sur l'axe du regard (hausse et guidon alignés) ; 0 : pose de la base"));
	TAutoConsoleVariable<float> CVarAlignerVitesse(TEXT("HotPoint.JoueurPack.AlignerVitesse"), 10.f,
		TEXT("Redressement de l'arme hors visée (hanche, 1re personne) : vitesse du lissage [1/s] ; 0 : sans lissage"));
	TAutoConsoleVariable<float> CVarHancheHautFusil(TEXT("HotPoint.JoueurPack.HancheHautFusil"), 5.5f, TEXT("1re personne, à la hanche, fusil : l'œil au-dessus de la ligne de mire [cm]"));
	TAutoConsoleVariable<float> CVarHancheGaucheFusil(TEXT("HotPoint.JoueurPack.HancheGaucheFusil"), 6.5f, TEXT("1re personne, à la hanche, fusil : l'œil à gauche de la ligne de mire [cm]"));
	TAutoConsoleVariable<float> CVarHancheReculFusil(TEXT("HotPoint.JoueurPack.HancheReculFusil"), 5.f, TEXT("1re personne, à la hanche, fusil : l'œil plus en arrière qu'en visée [cm]"));
	TAutoConsoleVariable<float> CVarHancheHautPistolet(TEXT("HotPoint.JoueurPack.HancheHautPistolet"), 8.f, TEXT("1re personne, à la hanche, pistolet : l'œil au-dessus de la ligne de mire [cm]"));
	TAutoConsoleVariable<float> CVarHancheGauchePistolet(TEXT("HotPoint.JoueurPack.HancheGauchePistolet"), 9.f, TEXT("1re personne, à la hanche, pistolet : l'œil à gauche de la ligne de mire [cm]"));
	TAutoConsoleVariable<float> CVarHancheReculPistolet(TEXT("HotPoint.JoueurPack.HancheReculPistolet"), 2.f, TEXT("1re personne, à la hanche, pistolet : l'œil plus en arrière qu'en visée [cm]"));
	TAutoConsoleVariable<float> CVarCoupReculFusil(TEXT("HotPoint.JoueurPack.CoupReculFusil"), 1.6f, TEXT("Coup de recul visible, fusil, à la hanche : recul de l'arme vers l'œil par tir [cm]"));
	TAutoConsoleVariable<float> CVarCoupLeveFusil(TEXT("HotPoint.JoueurPack.CoupLeveFusil"), 1.1f, TEXT("Coup de recul visible, fusil, à la hanche : nez de l'arme levé par tir [degrés]"));
	TAutoConsoleVariable<float> CVarCoupReculPistolet(TEXT("HotPoint.JoueurPack.CoupReculPistolet"), 2.6f, TEXT("Coup de recul visible, pistolet, à la hanche : recul de l'arme vers l'œil par tir [cm]"));
	TAutoConsoleVariable<float> CVarCoupLevePistolet(TEXT("HotPoint.JoueurPack.CoupLevePistolet"), 3.2f, TEXT("Coup de recul visible, pistolet, à la hanche : nez de l'arme levé par tir [degrés]"));
	TAutoConsoleVariable<float> CVarCoupRoulis(TEXT("HotPoint.JoueurPack.CoupRoulis"), 0.5f, TEXT("Coup de recul visible : roulis de l'arme par tir, d'un côté puis de l'autre [degrés]"));
	TAutoConsoleVariable<float> CVarCoupPartVisee(TEXT("HotPoint.JoueurPack.CoupPartVisee"), 0.6f, TEXT("Coup de recul visible : part du coup en visée par rapport à la hanche"));
	TAutoConsoleVariable<float> CVarCoupRaideur(TEXT("HotPoint.JoueurPack.CoupRaideur"), 40.f, TEXT("Coup de recul visible : raideur du ressort de retour [1/s] (40 : revenu en 0,12 s environ)"));
	TAutoConsoleVariable<float> CVarHancheBiais(TEXT("HotPoint.JoueurPack.HancheBiais"), 6.f, TEXT("1re personne, à la hanche : canon tourné vers l'intérieur [degrés] (0 : droit devant)"));
	TAutoConsoleVariable<float> CVarHancheFermete(TEXT("HotPoint.JoueurPack.HancheFermete"), 0.5f, TEXT("1re personne, à la hanche : part du mouvement des mains retirée de l'arme à l'écran (0 : toute l'animation, 1 : arme fixe)"));
	TAutoConsoleVariable<float> CVarViseeFermeteMarche(TEXT("HotPoint.JoueurPack.ViseeFermeteMarche"), 0.99f, TEXT("En visée, en mouvement : part du mouvement des mains retirée (0,99 : la mire balance à 1 %) ; à l'arrêt la mire est tenue exactement"));
	TAutoConsoleVariable<float> CVarRepliBas(TEXT("HotPoint.JoueurPack.RepliBas"), 3.f, TEXT("Geste hors tenue (recharge), à la hanche : l'arme et les bras descendent [cm] pour que rien ne passe devant l'œil"));
	TAutoConsoleVariable<float> CVarRepliAvant(TEXT("HotPoint.JoueurPack.RepliAvant"), 6.f, TEXT("Geste hors tenue (recharge), à la hanche : l'arme et les bras s'éloignent de l'œil [cm]"));
	TAutoConsoleVariable<float> CVarRepliFermete(TEXT("HotPoint.JoueurPack.RepliFermete"), 0.45f, TEXT("Geste hors tenue (recharge), a la hanche : part du mouvement des mains retiree de l arme a l ecran (le geste reste visible, l arme reste dans l image)"));
	TAutoConsoleVariable<float> CVarPointRougeTaille(TEXT("HotPoint.JoueurPack.PointRougeTaille"), 1.f,
		TEXT("Point rouge de la vitre du collimateur : taille (1 = celle du réglage n° 17 ; 2 = deux fois plus grand)"));
	TAutoConsoleVariable<float> CVarPointRougeForce(TEXT("HotPoint.JoueurPack.PointRougeForce"), 12.f,
		TEXT("Point rouge de la vitre du collimateur : force lumineuse (plus haut : cœur plus chaud, qui tire sur le clair, et halo plus large)"));
	TAutoConsoleVariable<float> CVarPointRougeOpacite(TEXT("HotPoint.JoueurPack.PointRougeOpacite"), 1.f,
		TEXT("Point rouge de la vitre du collimateur : 1 = le cœur cache ce qui est derrière (il reste rouge sur un mur blanc au soleil) ; 0,4 = réglage de la base, à moitié transparent"));
	TAutoConsoleVariable<int32> CVarJournalReseau(TEXT("HotPoint.JoueurPack.JournalReseau"), 0,
		TEXT("Essais réseau : 1 = le serveur écrit chaque seconde ce qu'il voit de chaque joueur de la base (lignes « TJ1 RESEAU serveur ») et pose les deux premiers face à face à t+17 s"));
	TAutoConsoleVariable<float> CVarDoubleSautBlocage(TEXT("HotPoint.JoueurPack.DoubleSautBlocageS"), 0.30f,
		TEXT("Double saut : durée pendant laquelle le tir et la visée sont interdits, à partir de l'impulsion [s] ; ensuite ils sont permis, même en l'air"));
	TAutoConsoleVariable<float> CVarSouffle(TEXT("HotPoint.JoueurPack.Souffle"), 0.03f, TEXT("En visée : respiration, l'arme tourne très peu autour de la mire [degrés]"));
	TAutoConsoleVariable<float> CVarInclinaisonPas(TEXT("HotPoint.JoueurPack.InclinaisonPas"), 0.8f, TEXT("Pas de côté : inclinaison de l'arme à pleine vitesse [degrés]"));
	TAutoConsoleVariable<float> CVarFlouArme(TEXT("HotPoint.JoueurPack.FlouMouvement"), 0.f, TEXT("Arme devant l'œil (1re personne, visée) : flou de mouvement de l'image (0 : aucun, l'arme reste nette ; 1 : celui du jeu)"));
	TAutoConsoleVariable<int32> CVarTenueApprise(TEXT("HotPoint.JoueurPack.TenueApprise"), 1,
		TEXT("1re personne, à la hanche : 1 = la place de l'œil est tenue par le corps (recharge et pas visibles sur l'arme, caméra calme) ; 0 = l'œil suit l'arme"));
	TAutoConsoleVariable<float> CVarPivotAvant(TEXT("HotPoint.JoueurPack.PivotAvant"), 3.f, TEXT("1re personne, à la hanche : pivot du buste autour duquel l'arme suit le regard, en avant du centre du corps [cm]"));
	TAutoConsoleVariable<float> CVarPivotHaut(TEXT("HotPoint.JoueurPack.PivotHaut"), 34.f, TEXT("1re personne, à la hanche : pivot du buste, au-dessus du centre du corps [cm]"));
	TAutoConsoleVariable<float> CVarHancheSuivi(TEXT("HotPoint.JoueurPack.HancheSuivi"), 0.5f, TEXT("1re personne, à la hanche, en mouvement : vitesse à laquelle l'œil rejoint l'arme [1/s]"));
	TAutoConsoleVariable<float> CVarHancheSuiviRepos(TEXT("HotPoint.JoueurPack.HancheSuiviRepos"), 3.f, TEXT("1re personne, à la hanche, immobile : vitesse à laquelle l'œil rejoint l'arme [1/s]"));
	TAutoConsoleVariable<float> CVarOeilDebout(TEXT("HotPoint.JoueurPack.OeilDebout"), 166.f, TEXT("1re personne et visee : hauteur de l oeil au-dessus des pieds, debout [cm]"));
	TAutoConsoleVariable<float> CVarOeilAccroupi(TEXT("HotPoint.JoueurPack.OeilAccroupi"), 118.f, TEXT("1re personne et visee : hauteur de l oeil au-dessus des pieds, accroupi [cm]"));
	TAutoConsoleVariable<float> CVarOeilAvantFixe(TEXT("HotPoint.JoueurPack.OeilAvantFixe"), 9.f, TEXT("1re personne et visee : l oeil en avant de l axe du corps [cm]"));
	TAutoConsoleVariable<float> CVarOeilSuiviHaut(TEXT("HotPoint.JoueurPack.OeilSuiviHaut"), 0.2f,
		TEXT("1re personne hors visée : part du mouvement vertical de la tête (ou de l'arme) que l'œil suit ; 0 : hauteur fixe, 1 : comme la tête"));
	TAutoConsoleVariable<float> CVarOeilHaut(TEXT("HotPoint.JoueurPack.OeilHaut"), 9.f, TEXT("Vue à la 1re personne : hauteur de l'œil au-dessus de l'os de la tête [cm]"));
	TAutoConsoleVariable<float> CVarOeilAvant(TEXT("HotPoint.JoueurPack.OeilAvant"), 4.f, TEXT("Vue à la 1re personne : avancée de l'œil devant l'os de la tête [cm]"));
	TAutoConsoleVariable<float> CVarOeilLissage(TEXT("HotPoint.JoueurPack.OeilLissage"), 28.f, TEXT("Vue à la 1re personne et visée : vitesse de lissage de la place de l'œil (0 = aucun)"));

	FAutoConsoleCommand CommandeVue(TEXT("HotPoint.JoueurPack.Vue"), TEXT("Vue du joueur à pied : 1 (1re personne) ou 3 (3e personne), enregistrée"),
		FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args)
		{
			if (Args.Num() > 0)
			{
				HotPointReglages::SetVuePremierePersonne(FCString::Atoi(*Args[0]) == 1);
				HotPointReglages::Enregistrer();
			}
			UE_LOG(LogHotPoint, Display, TEXT("Vue du joueur : %s personne"), HotPointReglages::VuePremierePersonne() ? TEXT("1re") : TEXT("3e"));
		}));

	// Le réglage se fait dans le menu ÉCHAP ; cette commande sert aux contrôles sans fenêtre (Tools/joueur).
	FAutoConsoleCommand CommandeChamp(TEXT("HotPoint.Reglages.ChampDeVision"), TEXT("Champ de vision du joueur à pied [70 à 110 degrés]"),
		FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args)
		{
			if (Args.Num() > 0)
			{
				HotPointReglages::SetChampDeVision(FCString::Atof(*Args[0]));
			}
		}));

	// 07.3 : marge d'écran et taille de l'interface (la ligne du menu ÉCHAP attend la levée du quota de fichiers lourds : fiche 07, (n))
	FAutoConsoleCommand CommandeMarge(TEXT("HotPoint.Reglages.MargeEcran"), TEXT("Marge d'écran de l'interface [0 à 5 %], enregistrée"),
		FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args)
		{
			if (Args.Num() > 0)
			{
				HotPointReglages::SetMargeEcran(FCString::Atof(*Args[0]));
				HotPointReglages::Enregistrer();
			}
			UE_LOG(LogHotPoint, Display, TEXT("Marge d'écran : %.1f %%"), HotPointReglages::MargeEcran());
		}));
	FAutoConsoleCommand CommandeTaille(TEXT("HotPoint.Reglages.TailleInterface"), TEXT("Taille de l'interface [75 à 125 %], enregistrée"),
		FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args)
		{
			if (Args.Num() > 0)
			{
				HotPointReglages::SetTailleInterface(FCString::Atof(*Args[0]));
				HotPointReglages::Enregistrer();
			}
			UE_LOG(LogHotPoint, Display, TEXT("Taille de l'interface : %.0f %%"), HotPointReglages::TailleInterface());
		}));

	// Contrôles sans fenêtre seulement : une caméra posée devant le joueur, à sa droite, pour photographier ses gestes de côté
	// (changement d'arme : Tools/joueur/controle_armes.py). « 0 » rend la vue au joueur.
	FAutoConsoleCommandWithWorldAndArgs CommandeVueDeCote(TEXT("HotPoint.JoueurPack.VueDeCote"), TEXT("Développement : vue de côté du joueur (0 = vue normale)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			static TWeakObjectPtr<ACameraActor> Camera;
			APlayerController* PC = Monde ? Monde->GetFirstPlayerController() : nullptr;
			APawn* Pion = PC ? PC->GetPawn() : nullptr;
			if (!Pion)
			{
				return;
			}
			if (Camera.IsValid())
			{
				PC->SetViewTargetWithBlend(Pion, 0.f);
				Camera->Destroy();
				Camera.Reset();
			}
			if (Args.Num() > 0 && Args[0] == TEXT("0"))
			{
				return;
			}
			const FVector Place = Pion->GetActorLocation() + Pion->GetActorForwardVector() * 190.f + Pion->GetActorRightVector() * 170.f + FVector(0.f, 0.f, 25.f);
			ACameraActor* C = Monde->SpawnActor<ACameraActor>(Place, (Pion->GetActorLocation() - Place).Rotation());
			if (C)
			{
				C->GetCameraComponent()->SetFieldOfView(50.f);
				C->GetCameraComponent()->SetConstraintAspectRatio(false);
				Camera = C;
				PC->SetViewTargetWithBlend(C, 0.f);
			}
		}));

	// Controles sans fenetre : la mesure de la visee dans le viseur (ecart entre l'axe du regard et le centre du viseur)
	FAutoConsoleCommandWithWorldAndArgs CommandeMesureViseur(TEXT("HotPoint.JoueurPack.MesureViseur"), TEXT("Developpement : ecrit au journal la mesure de la visee dans le viseur"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			const APlayerController* PC = Monde ? Monde->GetFirstPlayerController() : nullptr;
			const UHotPointChampDeVision* C = (PC && PC->PlayerCameraManager) ? Cast<UHotPointChampDeVision>(PC->PlayerCameraManager->FindCameraModifierByClass(UHotPointChampDeVision::StaticClass())) : nullptr;
			if (C)
			{
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 MESURE VISEUR : %s | vue %s personne | viseur %.2f | %s | ecart axe-centre du viseur %.3f cm | guidon %.3f cm | canon a %.2f deg du regard | coup %.2f cm %.2f deg | champ %.1f"),
					Args.Num() > 0 ? *FString::Join(Args, TEXT(" ")) : TEXT(""), HotPointReglages::VuePremierePersonne() ? TEXT("1re") : TEXT("3e"), C->AlphaViseur,
					C->bViseurMecanique ? TEXT("hausse et guidon") : TEXT("viseur monte"), C->EcartViseur, C->EcartGuidon, C->AngleArme, C->CoupRecul(), C->CoupLeve(), PC->PlayerCameraManager->GetFOVAngle());
				const APawn* Pion = PC->GetPawn();
				const FVector OeilLocal = Pion ? Pion->GetActorTransform().InverseTransformPosition(PC->PlayerCameraManager->GetCameraLocation()) : FVector::ZeroVector;
				const ACharacter* Corps = Cast<ACharacter>(Pion);
				const float Demi = Corps && Corps->GetCapsuleComponent() ? Corps->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 0.f;
				// la hauteur de l oeil se donne au-dessus des pieds (le centre du corps change quand on s accroupit)
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 MESURE CADRE : %s | roulis %.2f deg | oeil avant %.1f cote %.1f haut %.1f cm | regard %.2f deg de hauteur | %s | corps demi-hauteur %.0f accroupi %d"), Args.Num() > 0 ? *FString::Join(Args, TEXT(" ")) : TEXT(""),
					C->RoulisArmeMesure, OeilLocal.X, OeilLocal.Y, OeilLocal.Z + Demi, FRotator::NormalizeAxis(PC->PlayerCameraManager->GetCameraRotation().Pitch), *C->DecrireCadre(PC), Demi, Corps ? Corps->bIsCrouched : 0);
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs CommandeChaleur(TEXT("HotPoint.JoueurPack.Chaleur"), TEXT("Developpement : ecrit au journal la chaleur du premier joueur (notre etat de joueur)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			const APlayerController* PC = Monde ? Monde->GetFirstPlayerController() : nullptr;
			const AHotPointEtatJoueur* Etat = PC ? AHotPointEtatJoueur::De(PC->GetPawn()) : nullptr;
			if (Etat)
			{
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 CHALEUR : %s | chaleur %.1f | palier %d | oubli %.2f | recherche %d"), Args.Num() > 0 ? *FString::Join(Args, TEXT(" ")) : TEXT(""),
					Etat->GetChaleur(), Etat->GetPalier(), Etat->GetOubli(), Etat->EstRecherche() ? 1 : 0);
			}
			else
			{
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 CHALEUR : %s | ce joueur n'a pas notre etat de joueur (etat : %s)"), Args.Num() > 0 ? *FString::Join(Args, TEXT(" ")) : TEXT(""),
					PC && PC->PlayerState ? *PC->PlayerState->GetClass()->GetName() : TEXT("aucun"));
			}
		}));

	// Changement d'arme : la commande sert aux contrôles sans fenêtre (0 ou 1 : case d'arme ; -1 : ranger ; « suivante » : un cran de molette)
	int32 GDemandeArme = -3;
	FAutoConsoleCommand CommandeArme(TEXT("HotPoint.JoueurPack.Arme"), TEXT("Change d'arme comme la molette ou les touches 1 et 2 : 0, 1, -1 (ranger) ou « suivante »"),
		FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args)
		{
			if (Args.Num() > 0)
			{
				GDemandeArme = Args[0] == TEXT("suivante") ? 9 : FCString::Atoi(*Args[0]);
			}
		}));
	// Contrôles sans fenêtre : pose devant le joueur un acteur d'une classe donnée (un objet à ramasser de la base, une porte…) pour
	// essayer la touche d'interaction là où la carte n'en a pas. Jeu seul ou serveur seulement.
	FAutoConsoleCommandWithWorldAndArgs CommandePoser(TEXT("HotPoint.JoueurPack.Poser"), TEXT("Développement : pose devant le joueur un acteur de la classe donnée (chemin de classe, distance en cm, hauteur en cm par rapport au joueur)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			APlayerController* PC = Monde ? Monde->GetFirstPlayerController() : nullptr;
			APawn* Pion = PC ? PC->GetPawn() : nullptr;
			UClass* Classe = Args.Num() > 0 ? LoadClass<AActor>(nullptr, *Args[0]) : nullptr;
			if (!Pion || !Pion->HasAuthority() || !Classe)
			{
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 POSER : REFUSE (%s)"), !Classe ? TEXT("classe introuvable") : TEXT("pas de joueur, ou pas chez le serveur"));
				return;
			}
			const float Distance = Args.Num() > 1 ? FCString::Atof(*Args[1]) : 120.f;
			const float Hauteur = Args.Num() > 2 ? FCString::Atof(*Args[2]) : -70.f;
			const float Lacet = PC->GetControlRotation().Yaw;
			FActorSpawnParameters Regles;
			Regles.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			const AActor* Pose = Monde->SpawnActor<AActor>(Classe, Pion->GetActorLocation() + FRotator(0.f, Lacet, 0.f).Vector() * Distance + FVector(0.0, 0.0, Hauteur),
				FRotator(0.f, Lacet + 180.f, 0.f), Regles);
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 POSER : %s"), Pose ? *FString::Printf(TEXT("%s pose a %.0f cm devant le joueur"), *Pose->GetName(), Distance) : TEXT("REFUSE (apparition impossible)"));
		}));
	// Contrôles sans fenêtre : une touche du clavier donnée au contrôleur du joueur comme si elle venait d'être pressée
	// (ex. « Ampersand » et « E_AccentAigu » : les touches 1 et 2 de la rangée du haut d'un clavier AZERTY).
	FAutoConsoleCommandWithWorldAndArgs CommandeTouche(TEXT("HotPoint.JoueurPack.Touche"), TEXT("Développement : presse une touche du clavier (nom Unreal : One, Ampersand, E_AccentAigu, MouseScrollUp...)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			APlayerController* PC = Monde ? Monde->GetFirstPlayerController() : nullptr;
			const FKey Touche(Args.Num() > 0 ? FName(*Args[0]) : NAME_None);
			if (PC && Touche.IsValid())
			{
				// « tenir » : la touche reste enfoncée ; « lacher » : elle est relâchée ; sans mot : un appui bref
				const FString Mot = Args.Num() > 1 ? Args[1] : FString();
				if (Mot != TEXT("lacher"))
				{
					PC->InputKey(FInputKeyEventArgs::CreateSimulated(Touche, IE_Pressed, 1.f));
				}
				if (Mot != TEXT("tenir"))
				{
					PC->InputKey(FInputKeyEventArgs::CreateSimulated(Touche, IE_Released, 0.f));
				}
			}
		}));
	// Changement d'arme court, façon Warzone (demande du créateur, 2e essai du 14/11) : un geste de rangement bref, puis la prise de
	// la base accélérée ; pistolet 0,35 à 0,5 s, fusil 0,5 à 0,7 s.
	TAutoConsoleVariable<float> CVarCadencePriseFusil(TEXT("HotPoint.JoueurPack.CadencePriseFusil"), 1.6f,
		TEXT("Vitesse de l'animation de prise de l'arme longue de la base (1 s à vitesse 1)"));
	TAutoConsoleVariable<float> CVarCadencePrisePistolet(TEXT("HotPoint.JoueurPack.CadencePrisePistolet"), 1.2f,
		TEXT("Vitesse de l'animation de prise de l'arme de poing de la base (0,5 s à vitesse 1)"));
	TAutoConsoleVariable<float> CVarDureeRangement(TEXT("HotPoint.JoueurPack.DureeRangement"), 0.18f,
		TEXT("Durée du geste de rangement d'une arme avant que la base ne la range [s]"));
	TAutoConsoleVariable<float> CVarDelaiFusil(TEXT("HotPoint.JoueurPack.DelaiPriseFusil"), 0.20f,
		TEXT("Temps pendant lequel l'arme longue reste sur le dos au début du geste de prise [s]"));
	TAutoConsoleVariable<float> CVarDelaiPistolet(TEXT("HotPoint.JoueurPack.DelaiPrisePistolet"), 0.13f,
		TEXT("Temps pendant lequel l'arme de poing reste à la cuisse au début du geste de prise [s]"));

	UObject* ComposantDeLaBase(const APawn* Pion)
	{
		if (const auto* FPS = Cast<AHotPointJoueurFPS>(Pion)) { return const_cast<AHotPointJoueurFPS*>(FPS); }
		for (UActorComponent* C : Pion->GetComponents())
		{
			if (C && C->GetClass()->GetName().StartsWith(TEXT("BP_MainComponent")))
			{
				return C;
			}
		}
		return nullptr;
	}

	int32 IndiceArme(const UObject* Base)
	{
		if (const auto* FPS = Cast<AHotPointJoueurFPS>(Base)) { return FPS->CaseFPS(); }
		const FNumericProperty* N = Base ? CastField<FNumericProperty>(Base->GetClass()->FindPropertyByName(TEXT("WeaponInHandsIndex"))) : nullptr;
		return N ? static_cast<int32>(N->GetSignedIntPropertyValue(N->ContainerPtrToValuePtr<void>(Base))) : -1;
	}

	int32 NombreArmes(const UObject* Base)
	{
		if (Cast<AHotPointJoueurFPS>(Base)) { return 2; }
		const FArrayProperty* A = Base ? CastField<FArrayProperty>(Base->GetClass()->FindPropertyByName(TEXT("Weapons"))) : nullptr;
		if (!A)
		{
			return 0;
		}
		FScriptArrayHelper Aide(A, A->ContainerPtrToValuePtr<void>(Base));
		return Aide.Num();
	}

	AActor* ArmeEnMain(const UObject* Base)
	{
		if (const auto* FPS = Cast<AHotPointJoueurFPS>(Base)) { return FPS->ObjetFPS(); }
		const FObjectPropertyBase* O = Base ? CastField<FObjectPropertyBase>(Base->GetClass()->FindPropertyByName(TEXT("WeaponInHandsActor_Ref"))) : nullptr;
		return O ? Cast<AActor>(O->GetObjectPropertyValue(O->ContainerPtrToValuePtr<void>(Base))) : nullptr;
	}

	/**
	 * Appelle une fonction de la base par son nom (Blueprint). `Remplir(Fonction, Memoire)` pose les paramètres voulus ; les autres
	 * gardent leur valeur par défaut. La mémoire couvre TOUTES les propriétés de la fonction, variables locales comprises :
	 * UStruct::InitializeStruct les prépare toutes (Engine/Source/Runtime/CoreUObject/Private/UObject/Class.cpp, ligne 1148), une
	 * mémoire de la seule taille des paramètres est écrasée au-delà de sa fin (faute du 15/11 : le serveur s'arrêtait net).
	 */
	template <typename TRemplir>
	bool AppelerFonctionDeLaBase(UObject* Objet, const TCHAR* Nom, TRemplir&& Remplir)
	{
		UFunction* F = Objet ? Objet->FindFunction(Nom) : nullptr;
		if (!F)
		{
			return false;
		}
		const int32 Taille = FMath::Max<int32>(F->GetStructureSize(), F->ParmsSize);
		uint8* Memoire = static_cast<uint8*>(FMemory::Malloc(FMath::Max(Taille, 1), FMath::Max<int32>(F->GetMinAlignment(), 16)));
		FMemory::Memzero(Memoire, Taille);
		F->InitializeStruct(Memoire);
		Remplir(F, Memoire);
		Objet->ProcessEvent(F, Memoire);
		F->DestroyStruct(Memoire);
		FMemory::Free(Memoire);
		return true;
	}

	// Controles sans fenetre : la forme de l'arme en main (maillages, dimensions, points d'accroche), pour placer l'oeil sur sa ligne de mire
	FAutoConsoleCommandWithWorld CommandeDecrireArme(TEXT("HotPoint.JoueurPack.DecrireArme"), TEXT("Developpement : ecrit au journal la forme de l'arme en main (maillages, dimensions, points d'accroche)"),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* Monde)
		{
			const APlayerController* PC = Monde ? Monde->GetFirstPlayerController() : nullptr;
			const APawn* Pion = PC ? PC->GetPawn() : nullptr;
			const AActor* Arme = Pion ? ArmeEnMain(ComposantDeLaBase(Pion)) : nullptr;
			if (!Arme)
			{
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 ARME : aucune arme en main"));
				return;
			}
			const FRotator Regard = PC->GetControlRotation();
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 ARME : %s tenue par %s ; regard %s"), *Arme->GetClass()->GetName(), *Arme->GetAttachParentSocketName().ToString(), *Regard.ToCompactString());
			// la chaîne d'accroche de l'arme jusqu'à la racine du joueur, et les corps du joueur (qui porte quoi)
			FString Chaine;
			for (const USceneComponent* P = Arme->GetRootComponent(); P; P = P->GetAttachParent())
			{
				Chaine += FString::Printf(TEXT("%s%s.%s[%s]"), Chaine.IsEmpty() ? TEXT("") : TEXT(" <- "), P->GetOwner() ? *P->GetOwner()->GetClass()->GetName() : TEXT("?"), *P->GetName(), *P->GetAttachSocketName().ToString());
			}
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 ARME : accroche : %s"), *Chaine);
			TInlineComponentArray<USkeletalMeshComponent*> CorpsDuJoueur(Pion);
			for (const USkeletalMeshComponent* K : CorpsDuJoueur)
			{
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 ARME : corps %s (%s) visible %d, parent %s, place relative %s, rotation relative %s"), *K->GetName(), K->GetSkeletalMeshAsset() ? *K->GetSkeletalMeshAsset()->GetName() : TEXT("?"),
					K->IsVisible(), K->GetAttachParent() ? *K->GetAttachParent()->GetName() : TEXT("-"), *K->GetRelativeLocation().ToCompactString(), *K->GetRelativeRotation().ToCompactString());
			}
			TInlineComponentArray<UMeshComponent*> Maillages(Arme);
			for (const UMeshComponent* C : Maillages)
			{
				const UStaticMeshComponent* S = Cast<UStaticMeshComponent>(C);
				const USkeletalMeshComponent* K = Cast<USkeletalMeshComponent>(C);
				const FString Nom = S && S->GetStaticMesh() ? S->GetStaticMesh()->GetName() : (K && K->GetSkeletalMeshAsset() ? K->GetSkeletalMeshAsset()->GetName() : TEXT("?"));
				const FBoxSphereBounds Local = C->CalcBounds(FTransform::Identity);
				const FTransform T = C->GetComponentTransform();
				// les axes du maillage vus par le regard : lequel pointe devant, lequel pointe en haut
				const FRotationMatrix R(Regard);
				auto Axe = [&](EAxis::Type A) { const FVector V = T.GetUnitAxis(A); return FString::Printf(TEXT("(devant %.2f, droite %.2f, haut %.2f)"), FVector::DotProduct(V, R.GetUnitAxis(EAxis::X)), FVector::DotProduct(V, R.GetUnitAxis(EAxis::Y)), FVector::DotProduct(V, R.GetUnitAxis(EAxis::Z))); };
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 ARME :   %s (%s) visible %d | boite locale centre %s demi-taille %s | axe X %s, axe Y %s, axe Z %s"), *C->GetName(), *Nom, C->IsVisible(),
					*Local.Origin.ToCompactString(), *Local.BoxExtent.ToCompactString(), *Axe(EAxis::X), *Axe(EAxis::Y), *Axe(EAxis::Z));
				for (const FName& Prise : C->GetAllSocketNames())
				{
					UE_LOG(LogHotPoint, Warning, TEXT("TJ1 ARME :     accroche %s en %s (repere du maillage)"), *Prise.ToString(),
						*C->GetSocketTransform(Prise, RTS_Component).GetLocation().ToCompactString());
				}
			}
		}));

	bool NomContient(const FString& Nom, std::initializer_list<const TCHAR*> Mots)
	{
		for (const TCHAR* Mot : Mots)
		{
			if (Nom.Contains(Mot, ESearchCase::IgnoreCase))
			{
				return true;
			}
		}
		return false;
	}
}

// ============================================================================================================
// Les réglages du joueur
// ============================================================================================================

float HotPointReglages::ChampDeVision()
{
	if (GChampDeVision < 0.f)
	{
		GChampDeVision = ChampDefaut;
		if (GConfig)
		{
			GConfig->GetFloat(SectionReglages, TEXT("ChampDeVision"), GChampDeVision, GGameUserSettingsIni);
		}
		GChampDeVision = FMath::Clamp(GChampDeVision, ChampMin, ChampMax);
	}
	return GChampDeVision;
}

void HotPointReglages::SetChampDeVision(float Degres)
{
	GChampDeVision = FMath::Clamp(FMath::RoundToFloat(Degres), ChampMin, ChampMax);
}

float HotPointReglages::MargeEcran()
{
	if (GMargeEcran < 0.f)
	{
		GMargeEcran = 0.f;
		if (GConfig)
		{
			GConfig->GetFloat(SectionReglages, TEXT("MargeEcran"), GMargeEcran, GGameUserSettingsIni);
		}
		GMargeEcran = FMath::Clamp(GMargeEcran, 0.f, MargeMax);
	}
	return GMargeEcran;
}

void HotPointReglages::SetMargeEcran(float Pourcent)
{
	GMargeEcran = FMath::Clamp(FMath::RoundToFloat(Pourcent * 2.f) / 2.f, 0.f, MargeMax);   // par demi pour cent
}

float HotPointReglages::TailleInterface()
{
	if (GTailleInterface < 0.f)
	{
		GTailleInterface = 100.f;
		if (GConfig)
		{
			GConfig->GetFloat(SectionReglages, TEXT("TailleInterface"), GTailleInterface, GGameUserSettingsIni);
		}
		GTailleInterface = FMath::Clamp(GTailleInterface, TailleMin, TailleMax);
	}
	return GTailleInterface;
}

void HotPointReglages::SetTailleInterface(float Pourcent)
{
	GTailleInterface = FMath::Clamp(FMath::RoundToFloat(Pourcent / 5.f) * 5.f, TailleMin, TailleMax);   // par crans de 5 %
}

bool HotPointReglages::VuePremierePersonne()
{
	if (GVuePremiere < 0)
	{
		bool bPremiere = false;
		if (GConfig)
		{
			GConfig->GetBool(SectionReglages, TEXT("VuePremierePersonne"), bPremiere, GGameUserSettingsIni);
		}
		GVuePremiere = bPremiere ? 1 : 0;
	}
	return GVuePremiere == 1;
}

void HotPointReglages::SetVuePremierePersonne(bool bPremiere)
{
	GVuePremiere = bPremiere ? 1 : 0;
}

float HotPointReglages::Sensibilite()
{
	if (GSensibilite < 0.f)
	{
		GSensibilite = 1.f;
		if (GConfig)
		{
			GConfig->GetFloat(SectionReglages, TEXT("Sensibilite"), GSensibilite, GGameUserSettingsIni);
		}
		GSensibilite = FMath::Clamp(GSensibilite, SensibiliteMin, SensibiliteMax);
	}
	return GSensibilite;
}

void HotPointReglages::SetSensibilite(float Valeur)
{
	GSensibilite = FMath::Clamp(Valeur, SensibiliteMin, SensibiliteMax);
}

bool HotPointReglages::InverserVertical()
{
	if (GInverser < 0)
	{
		bool bInverser = false;
		if (GConfig)
		{
			GConfig->GetBool(SectionReglages, TEXT("InverserVertical"), bInverser, GGameUserSettingsIni);
		}
		GInverser = bInverser ? 1 : 0;
	}
	return GInverser == 1;
}

void HotPointReglages::SetInverserVertical(bool bInverser)
{
	GInverser = bInverser ? 1 : 0;
}

bool HotPointReglages::FenetreChoisie()
{
	if (GFenetreChoisie < 0)
	{
		bool bChoisie = false;
		if (GConfig)
		{
			GConfig->GetBool(SectionReglages, TEXT("FenetreChoisie"), bChoisie, GGameUserSettingsIni);
		}
		GFenetreChoisie = bChoisie ? 1 : 0;
	}
	return GFenetreChoisie == 1;
}

void HotPointReglages::SetFenetreChoisie(bool bChoisie)
{
	GFenetreChoisie = bChoisie ? 1 : 0;
}

float HotPointReglages::VolumeGeneral()
{
	if (GVolumeGeneral < 0.f)
	{
		GVolumeGeneral = 1.f;
		if (GConfig)
		{
			GConfig->GetFloat(SectionReglages, TEXT("VolumeGeneral"), GVolumeGeneral, GGameUserSettingsIni);
		}
		GVolumeGeneral = FMath::Clamp(GVolumeGeneral, 0.f, 1.f);
	}
	return GVolumeGeneral;
}

void HotPointReglages::SetVolumeGeneral(float Valeur)
{
	GVolumeGeneral = FMath::Clamp(Valeur, 0.f, 1.f);
}

void HotPointReglages::AppliquerVolume(const UWorld* Monde)
{
	// Un seul gain, le volume principal de l'appareil audio (Engine/Public/AudioDevice.h : SetTransientPrimaryVolume) : il multiplie le
	// volume de chaque son, donc tous suivent, et l'effet se mesure sur un enregistrement de la sortie (controle_volume.py). Le gain du
	// groupe de sortie (SetSubmixOutputVolume) a été essayé d'abord : l'enregistrement de contrôle est pris avant lui, rien à mesurer.
	if (Monde && Monde->GetNetMode() != NM_DedicatedServer)
	{
		if (FAudioDeviceHandle Appareil = Monde->GetAudioDevice())
		{
			Appareil->SetTransientPrimaryVolume(VolumeGeneral());
		}
	}
}

void HotPointReglages::Enregistrer()
{
	if (GConfig)
	{
		GConfig->SetFloat(SectionReglages, TEXT("VolumeGeneral"), VolumeGeneral(), GGameUserSettingsIni);
		GConfig->SetBool(SectionReglages, TEXT("FenetreChoisie"), FenetreChoisie(), GGameUserSettingsIni);
		GConfig->SetFloat(SectionReglages, TEXT("Sensibilite"), Sensibilite(), GGameUserSettingsIni);
		GConfig->SetBool(SectionReglages, TEXT("InverserVertical"), InverserVertical(), GGameUserSettingsIni);
		GConfig->SetBool(SectionReglages, TEXT("VuePremierePersonne"), VuePremierePersonne(), GGameUserSettingsIni);
		GConfig->SetFloat(SectionReglages, TEXT("ChampDeVision"), ChampDeVision(), GGameUserSettingsIni);
		GConfig->SetFloat(SectionReglages, TEXT("MargeEcran"), MargeEcran(), GGameUserSettingsIni);
		GConfig->SetFloat(SectionReglages, TEXT("TailleInterface"), TailleInterface(), GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
}

// ============================================================================================================
// L'endurance
// ============================================================================================================

UHotPointEnduranceJoueur::UHotPointEnduranceJoueur()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	SetIsReplicatedByDefault(true);
}

UHotPointEnduranceJoueur* UHotPointEnduranceJoueur::De(const AActor* Acteur)
{
	return Acteur ? Acteur->FindComponentByClass<UHotPointEnduranceJoueur>() : nullptr;
}

void UHotPointEnduranceJoueur::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(UHotPointEnduranceJoueur, Endurance, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointEnduranceJoueur, Reserve, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointEnduranceJoueur, bEpuise, COND_OwnerOnly);
}

void UHotPointEnduranceJoueur::ServeurPayerFranchissement()
{
	if (GetOwner()->HasAuthority() && bLigneLue)
	{
		HotPointEndurance::Depenser(Etat, Ligne.endurance_grimper, Reserve);
	}
}

void UHotPointEnduranceJoueur::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	ACharacter* Perso = Cast<ACharacter>(GetOwner());
	if (!Perso)
	{
		return;
	}
	if (!Perso->HasAuthority())
	{
		return;     // seul le serveur calcule ; le joueur reçoit Endurance et bEpuise
	}
	if (!bLigneLue)
	{
		bLigneLue = HotPointTableArrestation::Trouver(HotPointTableArrestation::VersionParDefaut(), Ligne);
	}
	Reserve = HotPointCompetences::Augmenter(Perso, TEXT("ENDURANCE"), Ligne.Reserve(false)); // T13
	const UCharacterMovementComponent* Mvt = Perso->GetCharacterMovement();
	const FVector Vitesse = Perso->GetVelocity();
	const bool bAuSol = Mvt && Mvt->IsMovingOnGround();

	// Le geste en cours : la base joue ses gestes d'esquive par un montage d'animation, chez le serveur aussi (inventaire du 14/11 :
	// AM_Dash_*, AM_JumpDash_*, AM_Roll_* : élan et écart ; AM_DoubleJump : double saut ; AM_*_Traversal_* : grimper et franchir).
	const UAnimMontage* Montage = nullptr;
	TInlineComponentArray<USkeletalMeshComponent*> Corps(Perso);
	for (const USkeletalMeshComponent* C : Corps)
	{
		const UAnimInstance* Anim = C ? C->GetAnimInstance() : nullptr;
		if (const UAnimMontage* M = Anim ? Anim->GetCurrentActiveMontage() : nullptr)
		{
			Montage = M;
			break;
		}
	}
	const FString NomMontage = Montage ? Montage->GetName() : FString();
	const bool bEsquive = NomContient(NomMontage, { TEXT("Dash"), TEXT("Roll"), TEXT("Dodge") });
	// courir : au sol, plus vite que la course normale ; un élan (1 900 cm/s) n'est pas une course, il a son propre coût
	const bool bCourt = bAuSol && !bEsquive && Vitesse.Size2D() > CVarSeuilCourse.GetValueOnGameThread();

	// un saut simple : le personnage quitte le sol en montant (il reste permis même essoufflé, il coûte ce qu'il reste)
	const bool bTombe = Mvt && Mvt->IsFalling();
	if (bTombe && !bEnLAir && Vitesse.Z > 150.f)
	{
		HotPointEndurance::Sauter(Etat, Ligne, Reserve);
	}
	bEnLAir = bTombe;

	if (Montage != DernierMontage.Get())
	{
		DernierMontage = Montage;
		if (Montage)
		{
			if (NomMontage.Contains(TEXT("DoubleJump")))
			{
				HotPointEndurance::Depenser(Etat, Ligne.endurance_double_saut, Reserve);
			}
			else if (bEsquive)
			{
				HotPointEndurance::Depenser(Etat, Ligne.endurance_esquive, Reserve);
			}
			else if (NomContient(NomMontage, { TEXT("Travers"), TEXT("Mantle"), TEXT("Vault"), TEXT("Hurdle"), TEXT("Climb") }))
			{
				HotPointEndurance::Depenser(Etat, Ligne.endurance_grimper, Reserve);
			}
			UE_LOG(LogHotPoint, Verbose, TEXT("Endurance : montage %s"), *NomMontage);
		}
	}

	HotPointEndurance::Avancer(Etat, Ligne, Reserve, DeltaTime, bCourt);
	Endurance = Etat.Endurance < 0.f ? Reserve : Etat.Endurance;
	bEpuise = Etat.bEpuise;
}

// ============================================================================================================
// Ce que la base demande
// ============================================================================================================

bool UHotPointPackJoueur::PeutCourir(const AActor* Joueur)
{
	// 05.5 : sac très lourd : ni course (Sac.csv, B3)
	if (const UHotPointSac* Sac = UHotPointSac::De(Joueur); Sac && !Sac->PermetCourse())
	{
		return false;
	}
	const UHotPointEnduranceJoueur* E = UHotPointEnduranceJoueur::De(Joueur);
	return !E || E->PeutCourir();
}

FString UHotPointPackJoueur::InviteVoitureDe(const AActor* Acteur)
{
	const UHotPointConduitePack* C = UHotPointConduitePack::De(Acteur);
	return C ? C->Invite : FString();
}

FString UHotPointPackJoueur::EcartVoitureDe(const AActor* Acteur)
{
	const AHotPointVoiture* V = Cast<AHotPointVoiture>(Acteur);
	if (!V)
	{
		const UHotPointConduitePack* C = UHotPointConduitePack::De(Acteur);
		V = C ? C->GetVoiture() : nullptr;
	}
	if (!V)
	{
		return TEXT("aucune");
	}
	const FHotPointMesuresRecalage M = V->GetMesuresRecalage();
	return FString::Printf(TEXT("recus %d appliques %d place_max %.1f cm angle_max %.2f deg place_moy %.1f cm"), M.Recus, M.Appliques, M.PlaceMaxCm, M.AngleMaxDeg,
		M.Trouves > 0 ? M.SommePlaceCm / M.Trouves : 0.0);
}

FString UHotPointPackJoueur::SacVuDe(const AActor* Acteur)
{
	const UHotPointSac* Sac = UHotPointSac::De(Acteur);
	if (!Sac)
	{
		return TEXT("aucun");
	}
	return FString::Printf(TEXT("palier %d taille %d argent %d pansements %d crochets %d butin %d"), Sac->GetPalier(), static_cast<int32>(Sac->GetTailleButin()),
		Sac->GetArgent(), Sac->GetContenu().Combien(TEXT("PANSEMENT")), Sac->GetContenu().Combien(TEXT("CROCHETS_1")), Sac->GetValeurButin());
}

float UHotPointPackJoueur::SeuilCourse()
{
	return CVarSeuilCourse.GetValueOnAnyThread();
}

bool UHotPointPackJoueur::EstEpuise(const AActor* Joueur)
{
	// 02.16 : pendant un soin (prévu par le joueur ou décidé par le serveur), l'allure du pack devient la marche, sans course ni
	// écart, comme essoufflé (GAME_DESIGN §6 « Soins » : on marche, sans courir) ; la trousse, elle, immobilise (Prison/HotPointSoins)
	if (const UHotPointSoins* Soins = Joueur ? Joueur->FindComponentByClass<UHotPointSoins>() : nullptr; Soins && !Soins->GetSoinEffectif().IsNone())
	{
		return true;
	}
	const UHotPointEnduranceJoueur* E = UHotPointEnduranceJoueur::De(Joueur);
	return E && E->EstEpuise();
}

bool UHotPointPackJoueur::PeutAgir(const AActor* Joueur)
{
	return !EstEpuise(Joueur);
}

bool UHotPointPackJoueur::EstPionDeLaBase(const APawn* Pion)
{
	if (Cast<AHotPointJoueurFPS>(Pion)) { return true; }
	for (const UClass* C = Pion ? Pion->GetClass() : nullptr; C; C = C->GetSuperClass())
	{
		if (C->GetName().StartsWith(TEXT("BP_RPG_Character")))
		{
			return true;
		}
	}
	return false;
}

// ============================================================================================================
// Le champ de vision
// ============================================================================================================

namespace
{
	/** Le corps que le joueur voit : le premier maillage animé visible qui a une tête */
	USkeletalMeshComponent* CorpsVisible(ACharacter* Perso)
	{
		TInlineComponentArray<USkeletalMeshComponent*> Corps(Perso);
		for (USkeletalMeshComponent* C : Corps)
		{
			if (C && C->IsVisible() && C->GetBoneIndex(TEXT("head")) != INDEX_NONE)
			{
				return C;
			}
		}
		return Perso->GetMesh();
	}

	/** La pièce de visée montée sur l'arme (point rouge, lunette) ; sinon nullptr */
	const UStaticMeshComponent* PieceDeVisee(const AActor* Arme, int32 Profondeur = 0)
	{
		if (!Arme || Profondeur > 3)
		{
			return nullptr;
		}
		TInlineComponentArray<UStaticMeshComponent*> Pieces(Arme);
		for (const UStaticMeshComponent* C : Pieces)
		{
			if (C && C->IsVisible() && C->GetStaticMesh() && NomContient(C->GetStaticMesh()->GetName(), { TEXT("Collim"), TEXT("Scope") }))
			{
				return C;
			}
		}
		TArray<AActor*> Attaches;
		Arme->GetAttachedActors(Attaches);
		for (const AActor* A : Attaches)
		{
			if (const UStaticMeshComponent* C = PieceDeVisee(A, Profondeur + 1))
			{
				return C;
			}
		}
		return nullptr;
	}
}

void UHotPointChampDeVision::ReglerPointRouge(const UStaticMeshComponent* Piece)
{
	UStaticMeshComponent* P = const_cast<UStaticMeshComponent*>(Piece);
	const int32 Rang = P ? P->GetMaterialIndex(TEXT("Reticle")) : INDEX_NONE;
	if (Rang == INDEX_NONE)
	{
		return;
	}
	UMaterialInstanceDynamic* Matiere = Cast<UMaterialInstanceDynamic>(P->GetMaterial(Rang));
	if (!Matiere)
	{
		// la matière du réglage n° 17 (MI_Collim_1), rendue réglable pour cette pièce
		Matiere = P->CreateDynamicMaterialInstance(Rang);
		TaillePointPosee = ForcePointPosee = -1.f;
	}
	if (!Matiere)
	{
		return;
	}
	if (MatierePoint.Get() != Matiere)
	{
		MatierePoint = Matiere;
		EchellePointDeBase = Matiere->K2_GetScalarParameterValue(TEXT("Texture Scale"));
		TaillePointPosee = ForcePointPosee = -1.f;
	}
	const float Taille = FMath::Clamp(CVarPointRougeTaille.GetValueOnGameThread(), 0.25f, 4.f);
	const float Force = FMath::Max(CVarPointRougeForce.GetValueOnGameThread(), 0.f) + 1000.f * FMath::Clamp(CVarPointRougeOpacite.GetValueOnGameThread(), 0.f, 1.f);
	if (Taille != TaillePointPosee || Force != ForcePointPosee)
	{
		// La matière de la base rend son dessin à moitié transparent (opacité entre « MinimalOpacity » et 0,75, selon un bruit animé) :
		// sur un fond clair le point se lave. On fixe l'opacité (bruit borné à 0,75, puis échelle) : à 1 le cœur est opaque.
		const float Opacite = FMath::Clamp(CVarPointRougeOpacite.GetValueOnGameThread(), 0.f, 1.f);
		Matiere->SetScalarParameterValue(TEXT("MinimalOpacity"), 0.75f);
		Matiere->SetScalarParameterValue(TEXT("OpacityScale"), Opacite / 0.75f);
		// le point se dessine après la flamme et la fumée du canon : il reste visible pendant la rafale
		P->SetTranslucentSortPriority(100);
		// la matière de la base agrandit le dessin quand son échelle augmente (mesuré le 15/11 sur l'image)
		Matiere->SetScalarParameterValue(TEXT("Texture Scale"), EchellePointDeBase * Taille);
		Matiere->SetScalarParameterValue(TEXT("Power"), FMath::Max(CVarPointRougeForce.GetValueOnGameThread(), 0.f));
		TaillePointPosee = Taille;
		ForcePointPosee = Force;
	}
}

void UHotPointChampDeVision::RendreLeCorps()
{
	if (USceneComponent* Corps = CorpsPlace.Get())
	{
		// si la base a changé la place du corps entre-temps, sa nouvelle place est la bonne : on n'y touche pas
		if (Corps->GetRelativeTransform().Equals(PoseCorps, 0.01f))
		{
			Corps->SetRelativeTransform(BaseCorps);
		}
	}
	CorpsPlace.Reset();
	ArmeCadree.Reset();
	bEcartLisse = false;
	bPlaceHanche = false;
	Fermete = 0.f;
	Repli = 0.f;
}

void UHotPointChampDeVision::CoupDArme(bool bArmeDePoing)
{
	// en visée le coup est plus faible qu'à la hanche ; il s'ajoute à ce qui reste du coup d'avant (rafale), avec un plafond
	const float Part = FMath::Lerp(1.f, CVarCoupPartVisee.GetValueOnGameThread(), FMath::Clamp(AlphaViseur, 0.f, 1.f));
	ReculArme = FMath::Min(ReculArme + (bArmeDePoing ? CVarCoupReculPistolet : CVarCoupReculFusil).GetValueOnGameThread() * Part, 6.f);
	LeveArme = FMath::Min(LeveArme + (bArmeDePoing ? CVarCoupLevePistolet : CVarCoupLeveFusil).GetValueOnGameThread() * Part, 8.f);
	// le roulis part d'un côté puis de l'autre : motif fixe, pas de hasard
	RoulisArme = FMath::Clamp(RoulisArme + ((++NumeroCoup % 2) ? 1.f : -1.f) * CVarCoupRoulis.GetValueOnGameThread() * Part, -2.f, 2.f);
}

FString UHotPointChampDeVision::DecrireCadre(const APlayerController* PC) const
{
	const AActor* Arme = ArmeCadree.Get();
	int32 Large = 0, Haut = 0;
	if (!PC || !Arme)
	{
		return TEXT("arme pas devant l'oeil");
	}
	PC->GetViewportSize(Large, Haut);
	FVector2D Centre, Milieu, Dessus, Dessous;
	FString Texte = FString::Printf(TEXT("ecran %d x %d"), Large, Haut);
	if (Large > 0 && PC->ProjectWorldLocationToScreen(CentreFinal, Centre))
	{
		Texte += FString::Printf(TEXT(" | centre de la mire a %.1f px du centre (%.1f a droite, %.1f en bas)"), FVector2D(Centre.X - Large * 0.5, Centre.Y - Haut * 0.5).Size(), Centre.X - Large * 0.5, Centre.Y - Haut * 0.5);
	}
	if (const USkeletalMeshComponent* Maille = Arme->FindComponentByClass<USkeletalMeshComponent>())
	{
		// le point rouge d'un collimateur marque l'axe du canon : on le suit comme un point très loin sur cet axe
		FVector2D Point;
		const FVector Oeil = PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : CentreFinal;
		if (Large > 0 && PC->ProjectWorldLocationToScreen(Oeil + Maille->GetComponentTransform().GetUnitAxis(EAxis::Y) * 100000.0, Point))
		{
			Texte += FString::Printf(TEXT(" | point rouge a %.2f px du centre"), FVector2D(Point.X - Large * 0.5, Point.Y - Haut * 0.5).Size());
		}
		if (Large > 0 && PC->ProjectWorldLocationToScreen(Maille->Bounds.Origin, Milieu))
		{
			Texte += FString::Printf(TEXT(" | milieu de l'arme a %.1f %% de la largeur du centre"), (Milieu.X - Large * 0.5) * 100.0 / Large);
		}
	}
	if (const UStaticMeshComponent* Piece = PieceDeVisee(const_cast<AActor*>(Arme)))
	{
		const FBoxSphereBounds Boite = Piece->CalcBounds(FTransform::Identity);
		const FTransform Monde = Piece->GetComponentTransform();
		if (Haut > 0 && PC->ProjectWorldLocationToScreen(Monde.TransformPosition(FVector(Boite.Origin.X, Boite.Origin.Y, Boite.Origin.Z + Boite.BoxExtent.Z)), Dessus)
			&& PC->ProjectWorldLocationToScreen(Monde.TransformPosition(FVector(Boite.Origin.X, Boite.Origin.Y, Boite.Origin.Z - Boite.BoxExtent.Z)), Dessous))
		{
			Texte += FString::Printf(TEXT(" | hauteur du viseur (boitier) %.1f %% de la hauteur d'ecran"), FMath::Abs(Dessous.Y - Dessus.Y) * 100.0 / Haut);
		}
	}
	return Texte;
}

void UHotPointChampDeVision::CacherLaTete(APawn* Pion, bool bCacher)
{
	APawn* Ancien = PionTete.Get();
	if (bTeteCachee && Ancien && (Ancien != Pion || !bCacher))
	{
		TInlineComponentArray<UPrimitiveComponent*> Tout(Ancien);
		for (UPrimitiveComponent* C : Tout)
		{
			if (USkeletalMeshComponent* S = Cast<USkeletalMeshComponent>(C))
			{
				if (S->GetBoneIndex(TEXT("head")) != INDEX_NONE)
				{
					S->UnHideBoneByName(TEXT("head"));
				}
			}
			else if (C && C->ComponentHasTag(TEXT("HotPointTete")))
			{
				C->SetOwnerNoSee(false);
				C->ComponentTags.Remove(TEXT("HotPointTete"));
			}
		}
		if (AHotPointJoueurFPS* FPS = Cast<AHotPointJoueurFPS>(Ancien)) { HotPointAssemblage::VueDesYeux(FPS, false); }
		bTeteCachee = false;
	}
	if (bCacher && Pion && !bTeteCachee)
	{
		// la tête (et ce qui y est accroché : cheveux, casque, lunettes) n'est cachée que sur cette machine : les autres joueurs la voient
		TInlineComponentArray<UPrimitiveComponent*> Tout(Pion);
		for (UPrimitiveComponent* C : Tout)
		{
			if (USkeletalMeshComponent* S = Cast<USkeletalMeshComponent>(C))
			{
				if (S->GetBoneIndex(TEXT("head")) != INDEX_NONE)
				{
					S->HideBoneByName(TEXT("head"), PBO_None);
				}
			}
			else if (const USkinnedMeshComponent* Parent = C ? Cast<USkinnedMeshComponent>(C->GetAttachParent()) : nullptr)
			{
				const FName Os = Parent->GetSocketBoneName(C->GetAttachSocketName());
				if (Os == TEXT("head") || (!Os.IsNone() && Parent->BoneIsChildOf(Os, TEXT("head"))))
				{
					C->SetOwnerNoSee(true);
					C->ComponentTags.AddUnique(TEXT("HotPointTete"));
				}
			}
		}
		if (AHotPointJoueurFPS* FPS = Cast<AHotPointJoueurFPS>(Pion)) { HotPointAssemblage::VueDesYeux(FPS, true); }
		bTeteCachee = true;
		PionTete = Pion;
	}
}

bool UHotPointChampDeVision::ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV)
{
	Super::ModifyCamera(DeltaTime, InOutPOV);
	const APlayerController* PC = CameraOwner ? CameraOwner->GetOwningPlayerController() : nullptr;
	ACharacter* Perso = PC ? Cast<ACharacter>(PC->GetPawn()) : nullptr;
	const auto* FPS = Cast<AHotPointJoueurFPS>(Perso);
	EcartViseur = -1.f;
	AngleArme = -1.f;
	EcartGuidon = -1.f;
	RoulisArmeMesure = 0.f;
	bViseurMecanique = false;
	if (!Perso)
	{
		RendreLeCorps();
		CacherLaTete(nullptr, false);
		AlphaViseur = AlphaPremiere = 0.f;
		return false;
	}
	// la base vise à 90° à la hanche : le réglage du joueur remplace ce 90°, et le zoom de visée de l'arme garde sa proportion
	if (!FPS) { InOutPOV.FOV = FMath::Clamp(InOutPOV.FOV * HotPointReglages::ChampDeVision() / HotPointReglages::ChampDefaut, 20.f, 150.f); }

	// une caméra de contrôle posée dans le monde (vue de côté) : on n'y touche pas
	const AActor* Cible = CameraOwner->GetViewTarget();
	const bool bCameraLibre = Cible && Cible->IsA<ACameraActor>() && !Cible->GetParentActor() && !Cible->GetAttachParentActor();
	const UObject* Base = UHotPointPackJoueur::EstPionDeLaBase(Perso) ? ComposantDeLaBase(Perso) : nullptr;
	if (!Base || bCameraLibre || (FPS && (Cible != FPS || !FPS->PeutUtiliserFPS())))
	{
		RendreLeCorps();
		CacherLaTete(nullptr, false);
		AlphaViseur = AlphaPremiere = 0.f;
		bOeilLisse = false;
		return false;
	}
	// la visée suit l'avance de la base (sa mise en joue dure 0,27 s : le champ de vision se serre en même temps)
	const FNumericProperty* PAvance = CastField<FNumericProperty>(Base->GetClass()->FindPropertyByName(TEXT("Aim Timeline Position")));
	const double Avance = PAvance ? PAvance->GetFloatingPointPropertyValue(PAvance->ContainerPtrToValuePtr<void>(Base)) : 0.0;
	AActor* Arme = IndiceArme(Base) >= 0 ? ArmeEnMain(Base) : nullptr;
	const float CibleViseur = FPS ? (FPS->ViseFPS() ? 1.f : 0.f)
		: Arme ? FMath::Clamp(static_cast<float>(Avance / 0.26), 0.f, 1.f) : 0.f;
	// le joueur FPS : l'arme vient à l'œil au même rythme que le champ de vision se serre (visee_duree_s de l'arme ; fiche 02 (m))
	AlphaViseur = FPS ? FPS->ZoomVueFPS() : FMath::FInterpConstantTo(AlphaViseur, CibleViseur, DeltaTime, 9.f);
	const auto* GestesAuto = FPS ? UHotPointGestesVoiture::De(FPS) : nullptr;
	const bool bPortiere = GestesAuto && GestesAuto->GetGesteAffiche() != EHotPointGesteVoiture::Aucun;
	AlphaPremiere = FMath::FInterpConstantTo(AlphaPremiere, HotPointReglages::VuePremierePersonne() && !bPortiere ? 1.f : 0.f, DeltaTime, 5.f);
	const float A = FMath::Max(AlphaViseur, AlphaPremiere);
	CacherLaTete(Perso, A > 0.45f);
	const FRotationMatrix Repere(InOutPOV.Rotation);
	const FVector Avant = Repere.GetUnitAxis(EAxis::X);
	const FVector Droite = Repere.GetUnitAxis(EAxis::Y);
	const FVector Haut = Repere.GetUnitAxis(EAxis::Z);
	const FQuat Vue = InOutPOV.Rotation.Quaternion();
	// L'arme est tenue DEVANT L'ŒIL dans deux cas : en visée (toutes les vues) et à la hanche à la 1re personne.
	const float PartVisee = FMath::SmoothStep(0.f, 1.f, AlphaViseur);
	const float PartHanche = Arme ? FMath::SmoothStep(0.f, 1.f, AlphaPremiere) : 0.f;
	const float PartArme = Arme ? FMath::Max(PartVisee, PartHanche) : 0.f;
	USceneComponent* CorpsArme = (Arme && Arme->GetRootComponent()) ? Arme->GetRootComponent()->GetAttachParent() : nullptr;
	if (PartArme <= 0.f || !CorpsArme || (FPS && (CorpsArme != FPS->GetMesh() || FPS->RechargeFPS())) ||
		CVarAlignerArme.GetValueOnGameThread() == 0)
	{
		RendreLeCorps();
		CorpsArme = nullptr;
	}
	else
	{
		if (CorpsPlace.Get() != CorpsArme)
		{
			RendreLeCorps();
			CorpsPlace = CorpsArme;
			BaseCorps = CorpsArme->GetRelativeTransform();
		}
		else if (!CorpsArme->GetRelativeTransform().Equals(PoseCorps, 0.01f))
		{
			// la base a déplacé le corps elle-même : sa place est la nouvelle origine
			BaseCorps = CorpsArme->GetRelativeTransform();
		}
		// la tenue de la base d'abord (sans notre placement de l'image d'avant) : tout ce qui suit se mesure sur elle
		CorpsArme->SetRelativeTransform(BaseCorps);
		PoseCorps = BaseCorps;
	}
	ArmeCadree = CorpsArme ? Arme : nullptr;
	// le coup de recul : ressort amorti, solution exacte (la même à toutes les cadences d'image), retour à zéro
	{
		const float W = FMath::Max(CVarCoupRaideur.GetValueOnGameThread(), 1.f);
		const float E = FMath::Exp(-W * DeltaTime);
		auto Ressort = [&](float& X, float& V)
		{
			const float B = V + W * X;
			const float NX = (X + B * DeltaTime) * E;
			V = (V - B * W * DeltaTime) * E;
			X = NX;
		};
		Ressort(ReculArme, VitesseRecul);
		Ressort(LeveArme, VitesseLeve);
		Ressort(RoulisArme, VitesseRoulis);
	}
	if (A <= 0.f)
	{
		bOeilLisse = false;
		return false;
	}
	// ---- L'ŒIL : à la place de repos de la tête, tenue par le corps (voir TeteRepos)
	const USkeletalMeshComponent* Corps = CorpsVisible(Perso);
	const FVector Tete = Corps ? Corps->GetSocketLocation(TEXT("head")) : Perso->GetActorLocation() + FVector(0.f, 0.f, 60.f);
	const FTransform Joueur = Perso->GetActorTransform();
	const FQuat Lacet = FRotator(0.f, InOutPOV.Rotation.Yaw, 0.f).Quaternion();
	const float Tangage = FRotator::NormalizeAxis(InOutPOV.Rotation.Pitch);
	const UCharacterMovementComponent* Pas = Perso->GetCharacterMovement();
	const bool bImmobile = Perso->GetVelocity().SizeSquared() < 4.f && Pas && Pas->IsMovingOnGround();
	ReposDepuis = bImmobile ? ReposDepuis + DeltaTime : 0.f;
	const float Demi = Perso->GetCapsuleComponent() ? FMath::Max(Perso->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(), 1.f) : 88.f;
	const int32 Posture = Perso->bIsCrouched ? 1 : 0;
	const FVector TeteLocale = Joueur.InverseTransformPosition(Tete);
	// la place de repos se relève immobile, le regard à peu près à l'horizontale, hors visée (la tête bouge un peu avec le regard)
	if (ReposDepuis > 0.5f && FMath::Abs(Tangage) < 15.f && AlphaViseur <= 0.f && (bPoseHabituelle || !CorpsArme))
	{
		const FVector Vue3(TeteLocale.X, TeteLocale.Y, TeteLocale.Z / Demi);
		TeteRepos[Posture] = bTeteRepos[Posture] ? FMath::Lerp(TeteRepos[Posture], Vue3, 1.0 - FMath::Exp(-6.0 * DeltaTime)) : Vue3;
		bTeteRepos[Posture] = true;
	}
	// ce que la tête fait en plus ou en moins de sa hauteur de repos : le corps entier le fait, l'arme aussi
	const double PlongeonTete = bTeteRepos[Posture] ? (TeteLocale.Z - TeteRepos[Posture].Z * Demi) * (1.0 - FMath::Clamp(CVarOeilSuiviHaut.GetValueOnGameThread(), 0.f, 1.f)) : 0.0;
	// L OEIL : un point fixe du corps, a hauteur de tete au-dessus des pieds (regle des jeux de tir a la premiere personne) ; il ne depend
	// ni de l arme, ni de la pose, ni de l animation ; il descend seulement quand on s accroupit.
	float HauteurVoulue = (Posture ? CVarOeilAccroupi : CVarOeilDebout).GetValueOnGameThread();
	// 02.6 : à terre (ou mort), l'œil est au ras du sol (blesse_yeux_cm d'Arrestation.csv)
	if (UHotPointPackJoueur::EtatSanteDe(Perso) > 0)
	{
		FHotPointLigneArrestation LA;
		HauteurVoulue = HotPointTableArrestation::Trouver(HotPointTableArrestation::VersionParDefaut(), LA) ? LA.blesse_yeux_cm : 30.f;
	}
	HauteurOeil = HauteurOeil > 0.f ? FMath::Lerp(HauteurOeil, HauteurVoulue, 1.f - FMath::Exp(-9.f * DeltaTime)) : HauteurVoulue;
	const FVector Oeil = Joueur.GetLocation() + FVector(0.0, 0.0, HauteurOeil - Demi) + Lacet.RotateVector(FVector(CVarOeilAvantFixe.GetValueOnGameThread(), 0.0, 0.0));
	// lissage exponentiel, dans le repère du joueur : le même à 30 et à 144 images/s (1 - exp(-vitesse x temps), paquet « camera-systems »)
	InOutPOV.Location = FMath::Lerp(InOutPOV.Location, Oeil, FMath::SmoothStep(0.f, 1.f, A));
	// l'arme devant l'œil reste nette (les jeux de tir ne floutent pas l'arme tenue)
	if (PartArme > 0.f)
	{
		InOutPOV.PostProcessSettings.bOverride_MotionBlurAmount = true;
		InOutPOV.PostProcessSettings.MotionBlurAmount = FMath::Lerp(InOutPOV.PostProcessSettings.MotionBlurAmount, InOutPOV.PostProcessSettings.MotionBlurAmount * FMath::Clamp(CVarFlouArme.GetValueOnGameThread(), 0.f, 1.f), PartArme);
		InOutPOV.PostProcessBlendWeight = FMath::Max(InOutPOV.PostProcessBlendWeight, PartArme);
	}
	if (!CorpsArme)
	{
		return false;
	}
	// ---- L'ARME : où la base tient la mire, et où elle doit être devant l'œil
	const bool bPoing = FPS ? FPS->PoingFPS() : Arme->GetAttachParentSocketName().ToString().Contains(TEXT("Pistol"));
	const float Recul = (bPoing ? CVarViseurReculPistolet : CVarViseurReculFusil).GetValueOnGameThread();
	const USkeletalMeshComponent* Maille = Arme->FindComponentByClass<USkeletalMeshComponent>();
	FVector Centre = FVector::ZeroVector;
	FVector Guidon = FVector::ZeroVector;
	bool bMire = false;
	FQuat RepereFPS = FQuat::Identity;
	if (FPS && Maille)
	{
		// Les deux objets du pack ne partagent pas les axes de leur maillage.
		// Calculer le repère à partir des deux éléments graphiques visibles.
		const UStaticMeshComponent* AvantFPS = nullptr;
		const UStaticMeshComponent* ArriereFPS = nullptr;
		for (const auto* Piece : TInlineComponentArray<UStaticMeshComponent*>(Arme))
		{
			if (Piece->GetFName() == TEXT("FrontSight")) { AvantFPS = Piece; }
			if (Piece->GetFName() == TEXT("RearSight")) { ArriereFPS = Piece; }
		}
		// T11 : une arme habillée (Data/Armes_Mains.csv) porte sa ligne de mire en deux repères
		const USceneComponent* Hausse = Arme->FindComponentByTag<USceneComponent>(TEXT("HP_Hausse"));
		const USceneComponent* Bout = Arme->FindComponentByTag<USceneComponent>(TEXT("HP_Guidon"));
		const bool bReperes = Hausse && Bout;
		if (!bReperes && (!AvantFPS || !ArriereFPS)) { return false; }
		const FVector DeArriere = bReperes ? Hausse->GetComponentLocation() : ArriereFPS->Bounds.Origin;
		const FVector DeAvant = bReperes ? Bout->GetComponentLocation() : AvantFPS->Bounds.Origin;
		const FVector Axe = (DeAvant - DeArriere).GetSafeNormal();
		const FVector VersHaut = DeArriere - Maille->GetComponentLocation();
		if (Axe.IsNearlyZero() || FVector::CrossProduct(Axe, VersHaut).IsNearlyZero()) { return false; }
		RepereFPS = FRotationMatrix::MakeFromYZ(Axe, VersHaut).ToQuat();
		const FVector Bord = bReperes ? FVector::ZeroVector : RepereFPS.GetAxisZ() * AvantFPS->CalcBounds(FTransform::Identity).BoxExtent.GetMax();
		Centre = DeArriere + Bord;
		Guidon = DeAvant + Bord;
		bViseurMecanique = PartVisee > 0.f;
		bMire = true;
	}
	else if (const UStaticMeshComponent* Piece = PieceDeVisee(Arme))
	{
		ReglerPointRouge(Piece);
		// le point rouge que le viseur porte sur sa vitre, exprimé dans les axes de l'arme
		const FTransform MondeArme = Maille ? Maille->GetComponentTransform() : Piece->GetComponentTransform();
		Centre = Piece->GetComponentTransform().TransformPosition(Piece->CalcBounds(FTransform::Identity).Origin) + MondeArme.GetUnitAxis(EAxis::Z) * (bPoing ? CVarViseurHautPistolet : CVarViseurHautFusil).GetValueOnGameThread()
			- MondeArme.GetUnitAxis(EAxis::X) * (bPoing ? CVarViseurDroitePistolet : CVarViseurDroiteFusil).GetValueOnGameThread();
		bMire = true;
	}
	else if (Maille)
	{
		// Pas de viseur monté : la hausse et le guidon. La ligne de mire longe le dessus de l'arme, dans son plan de symétrie :
		// la hausse à l'arrière, le guidon à l'avant, à la même hauteur.
		const FBoxSphereBounds Boite = Maille->CalcBounds(FTransform::Identity);
		const float Dessus = Boite.Origin.Z + Boite.BoxExtent.Z + CVarMireHaut.GetValueOnGameThread();
		const FTransform Monde = Maille->GetComponentTransform();
		Centre = Monde.TransformPosition(FVector(0.0, Boite.Origin.Y - Boite.BoxExtent.Y + CVarMireRetrait.GetValueOnGameThread(), Dessus));
		Guidon = Monde.TransformPosition(FVector(0.0, Boite.Origin.Y + Boite.BoxExtent.Y - 1.0, Dessus));
		bViseurMecanique = PartVisee > 0.f;
		bMire = true;
	}
	if (!bMire)
	{
		return false;
	}
	const USceneComponent* Canon = Maille ? static_cast<const USceneComponent*>(Maille) : Arme->GetRootComponent();
	// part de la pose de hanche dans le placement (0 en visée, 1 à la hanche à la 1re personne)
	const float VersHanche = PartHanche * (1.f - PartVisee) / FMath::Max(PartArme, KINDA_SMALL_NUMBER);
	// où la mire doit être : en visée sur l'axe du regard ; à la hanche plus bas, à droite et plus loin (arme en bas à droite de l'image)
	const FVector OeilVrai = InOutPOV.Location;
	const FVector CibleVisee = OeilVrai + Avant * Recul;
	const FVector MouvementMains = FPS ? Vue.RotateVector(FPS->DeplacementMainsFPS()) : FVector::ZeroVector;
	const FVector CibleHanche = CibleVisee + MouvementMains + Avant * (bPoing ? CVarHancheReculPistolet : CVarHancheReculFusil).GetValueOnGameThread()
		- Haut * (bPoing ? CVarHancheHautPistolet : CVarHancheHautFusil).GetValueOnGameThread()
		+ Droite * (bPoing ? CVarHancheGauchePistolet : CVarHancheGaucheFusil).GetValueOnGameThread();
	// la rotation voulue : canon sur l'axe du regard, sans inclinaison ; à la hanche à peine tourné vers l'intérieur
	// (maillages d'armes de la base : Y = le canon, Z = le haut, X = la gauche, relevé HotPoint.JoueurPack.DecrireArme)
	const FQuat VueArme = Vue * FRotator(0.f, -CVarHancheBiais.GetValueOnGameThread() * VersHanche, 0.f).Quaternion();
	const FQuat Voulue = FRotationMatrix::MakeFromYZ(VueArme.GetForwardVector(), VueArme.GetUpVector()).ToQuat();
	const FQuat Orientation = FPS ? RepereFPS : Canon->GetComponentQuat();
	FQuat Ecart = Vue.Inverse() * (Voulue * Orientation.Inverse()) * Vue;
	Ecart.Normalize();
	AngleBrut = FMath::RadiansToDegrees(2.f * FMath::Acos(FMath::Clamp(FMath::Abs(static_cast<float>(Ecart.W)), 0.f, 1.f)));
	// ---- la tenue habituelle : place de la mire dans le repère du regard qui tourne autour d'un pivot du buste, suivie lentement
	const FQuat Monte = FRotator(Tangage, 0.f, 0.f).Quaternion();
	const FVector Pivot(CVarPivotAvant.GetValueOnGameThread(), 0.f, CVarPivotHaut.GetValueOnGameThread());
	const FVector Plongeon(0.0, 0.0, PlongeonTete);
	const FVector Place = Monte.UnrotateVector(Lacet.UnrotateVector(Centre - Joueur.GetLocation()) - Plongeon - Pivot);
	const FName Cle(*FString::Printf(TEXT("%s%s"), Maille && Maille->GetSkeletalMeshAsset() ? *Maille->GetSkeletalMeshAsset()->GetName() : *Arme->GetClass()->GetName(), Posture ? TEXT("_accroupi") : TEXT("")));
	if (!bPlaceHanche || Cle != CleHanche)
	{
		// autre arme, autre posture, ou arme qui vient devant l'œil : on prend la place du moment et on la suit vite un court instant
		if (!bPlaceHanche)
		{
			PlaceHanche = Place;
		}
		bPlaceHanche = true;
		CleHanche = Cle;
		AngleMoyen = AngleBrut;
		SuiviVite = 0.7f;
	}
	SuiviVite = FMath::Max(0.f, SuiviVite - DeltaTime);
	bPoseHabituelle = FMath::Abs(AngleBrut - AngleMoyen) < 5.f;
	AngleMoyen = FMath::Lerp(AngleMoyen, AngleBrut, 1.f - FMath::Exp(-0.5f * DeltaTime));
	const float Suivi = SuiviVite > 0.f ? 8.f : (!bPoseHabituelle ? 0.f : (ReposDepuis > 0.15f ? CVarHancheSuiviRepos : CVarHancheSuivi).GetValueOnGameThread());
	PlaceHanche = FMath::Lerp(PlaceHanche, Place, 1.0 - FMath::Exp(-Suivi * DeltaTime));
	const FVector CentreHabituel = Joueur.GetLocation() + Lacet.RotateVector(Pivot + Plongeon + Monte.RotateVector(PlaceHanche));
	// ---- la fermeté : en visée la mire est tenue exactement à l'arrêt, et balance un peu en marche ; à la hanche l'arme vit davantage ;
	// pendant un geste hors tenue (recharge) tout le geste se voit, et l'arme s'écarte de l'œil pour que le bras ne passe pas devant
	const bool bTenue = CVarTenueApprise.GetValueOnGameThread() != 0;
	const float FermeteVisee = ReposDepuis > 0.15f ? 1.f : CVarViseeFermeteMarche.GetValueOnGameThread();
	const float FermeteHanche = bPoseHabituelle ? CVarHancheFermete.GetValueOnGameThread() : CVarRepliFermete.GetValueOnGameThread();
	const float FermeteVoulue = bTenue ? FMath::Lerp(FermeteVisee, FermeteHanche, VersHanche) : 1.f;
	Fermete = FMath::Lerp(Fermete, FermeteVoulue, 1.f - FMath::Exp(-(FermeteVoulue > Fermete ? 14.f : 8.f) * DeltaTime));
	Repli = FMath::Lerp(Repli, (!bPoseHabituelle && bTenue) ? VersHanche : 0.f, 1.f - FMath::Exp(-7.f * DeltaTime));
	// La rotation : lissée à la hanche (les gestes vifs de l'animation restent visibles), exacte pour la part de visée. On passe de l'une
	// à l'autre avec la mise en joue, sans seuil : un seuil faisait sauter l'arme à la dernière image de l'entrée en visée depuis la
	// 3e personne (36 px, mesuré le 15/11).
	const float VitesseEcart = CVarAlignerVitesse.GetValueOnGameThread();
	EcartLisse = (!bEcartLisse || VitesseEcart <= 0.f) ? Ecart : FQuat::Slerp(EcartLisse, Ecart, 1.0 - FMath::Exp(-VitesseEcart * DeltaTime));
	bEcartLisse = true;
	const FQuat EcartVoulu = FQuat::Slerp(Ecart, EcartLisse, VersHanche);
	const FQuat Tourne = FQuat::Slerp(FQuat::Identity, Vue * EcartVoulu * Vue.Inverse(), PartArme);
	// la translation : la mire va de sa place (habituelle ou exacte, selon la fermeté) à sa cible
	const FVector But = FMath::Lerp(CibleVisee, CibleHanche, VersHanche) + (Avant * CVarRepliAvant.GetValueOnGameThread() - Haut * CVarRepliBas.GetValueOnGameThread()) * Repli;
	const FVector Depart = FPS && AlphaViseur >= 1.f ? Centre : FMath::Lerp(CentreHabituel, Centre, Fermete);
	const FVector Glisse = (But - Depart) * PartArme;
	// ---- on déplace le corps visible d'un bloc : rotation autour de la mire, puis translation ; puis le coup, la respiration, le pas de côté
	auto TournerAutour = [CorpsArme](const FQuat& Q, const FVector& Autour)
	{
		CorpsArme->SetWorldLocationAndRotation(Autour + Q.RotateVector(CorpsArme->GetComponentLocation() - Autour), Q * CorpsArme->GetComponentQuat());
	};
	TournerAutour(Tourne, Centre);
	CorpsArme->AddWorldOffset(Glisse);
	CentreFinal = Centre + Glisse;
	FVector GuidonFinal = CentreFinal + Tourne.RotateVector(Guidon - Centre);
	// les mesures se prennent ici, avant le coup et la respiration (qui tournent autour de la mire ou de la poignée et y reviennent)
	if (AlphaViseur >= 1.f || (PartHanche >= 1.f && AlphaViseur <= 0.f))
	{
		const FVector Vers = CentreFinal - InOutPOV.Location;
		EcartViseur = static_cast<float>((Vers - Avant * FVector::DotProduct(Vers, Avant)).Size());
		if (bViseurMecanique)
		{
			const FVector VersGuidon = GuidonFinal - InOutPOV.Location;
			EcartGuidon = static_cast<float>((VersGuidon - Avant * FVector::DotProduct(VersGuidon, Avant)).Size());
		}
		const FTransform MondeCanon = FPS ? FTransform(Tourne * RepereFPS) : Canon->GetComponentTransform();
		AngleArme = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(static_cast<float>(FVector::DotProduct(MondeCanon.GetUnitAxis(EAxis::Y), Avant)), -1.f, 1.f)));
		const FVector HautArme = MondeCanon.GetUnitAxis(EAxis::Z);
		RoulisArmeMesure = FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(FVector::DotProduct(HautArme, Droite)), static_cast<float>(FVector::DotProduct(HautArme, Haut))));
	}
	// le coup de recul : le nez se lève autour de la poignée, l'arme roule un peu et recule vers l'œil (repère : Call of Duty, Battlefield)
	if (FMath::Abs(ReculArme) > 0.005f || FMath::Abs(LeveArme) > 0.005f || FMath::Abs(RoulisArme) > 0.005f)
	{
		TournerAutour(Vue * FRotator(LeveArme, 0.f, RoulisArme).Quaternion() * Vue.Inverse(), Arme->GetRootComponent()->GetComponentLocation());
		CorpsArme->AddWorldOffset(Avant * -ReculArme + Haut * (ReculArme * 0.12f));
	}
	// la respiration (en visée) et l'inclinaison en pas de côté : autour de la mire, qui reste donc au centre
	TempsSouffle += DeltaTime;
	const float VitesseCote = static_cast<float>(FVector::DotProduct(Perso->GetVelocity(), Droite));
	Inclinaison = FMath::Lerp(Inclinaison, FMath::Clamp(VitesseCote / 500.f, -1.f, 1.f) * CVarInclinaisonPas.GetValueOnGameThread(), 1.f - FMath::Exp(-6.f * DeltaTime));
	const float Souffle = CVarSouffle.GetValueOnGameThread() * PartVisee;
	const FRotator Vie(Souffle * FMath::Sin(TempsSouffle * 1.4f), Souffle * 0.6f * FMath::Sin(TempsSouffle * 1.05f + 1.3f), -Inclinaison * PartArme);
	if (!Vie.IsNearlyZero(0.001f))
	{
		TournerAutour(Vue * Vie.Quaternion() * Vue.Inverse(), CentreFinal);
	}
	PoseCorps = CorpsArme->GetRelativeTransform();
	return false;
}

// ============================================================================================================
// Le regard à la souris
// ============================================================================================================

FInputActionValue UHotPointRegardModifier::ModifyRaw_Implementation(const UEnhancedPlayerInput* PlayerInput, FInputActionValue CurrentValue, float DeltaTime)
{
	FVector V = CurrentValue.Get<FVector>();
	float Echelle = HotPointReglages::Sensibilite();
	// en visée, le champ de la caméra est plus serré que le réglage du joueur : la sensibilité suit le zoom
	const APlayerController* PC = PlayerInput ? PlayerInput->GetOuterAPlayerController() : nullptr;
	if (PC && PC->PlayerCameraManager)
	{
		const float Regle = FMath::DegreesToRadians(HotPointReglages::ChampDeVision()) * 0.5f;
		const float EnCours = FMath::DegreesToRadians(FMath::Clamp(PC->PlayerCameraManager->GetFOVAngle(), 5.f, 170.f)) * 0.5f;
		Echelle *= FMath::Clamp(FMath::Tan(EnCours) / FMath::Tan(Regle), 0.05f, 1.f);
	}
	V.X *= Echelle;
	V.Y *= Echelle * (HotPointReglages::InverserVertical() ? -1.f : 1.f);
	return FInputActionValue(CurrentValue.GetValueType(), V);
}

// ============================================================================================================
// Le système
// ============================================================================================================

// ============================================================================================================
// Le journal réseau du serveur (essais à plusieurs joueurs)
// ============================================================================================================

void UHotPointJoueurPackSysteme::JournalReseau(float DeltaTime)
{
	UWorld* Monde = GetWorld();
	if (CVarJournalReseau.GetValueOnGameThread() == 0 || !Monde || Monde->GetNetMode() == NM_Client || Monde->GetNetMode() == NM_Standalone)
	{
		return;
	}
	TArray<APawn*> Joueurs;
	for (FConstPlayerControllerIterator It = Monde->GetPlayerControllerIterator(); It; ++It)
	{
		APawn* Pion = It->Get() ? It->Get()->GetPawn() : nullptr;
		// au volant, le pion du contrôleur est la voiture : le joueur est celui que son composant de conduite y rattache
		if (const AHotPointVoiture* Conduite = Cast<AHotPointVoiture>(Pion))
		{
			Pion = nullptr;
			for (TActorIterator<ACharacter> Perso(Monde); Perso; ++Perso)
			{
				const UHotPointConduitePack* C = UHotPointConduitePack::De(*Perso);
				if (C && C->GetVoiture() == Conduite)
				{
					Pion = *Perso;
					break;
				}
			}
		}
		if (Pion && UHotPointPackJoueur::EstPionDeLaBase(Pion))
		{
			Joueurs.Add(Pion);
		}
	}
	// 1 : le déroulé du tir (face à face, civil, mort) ; 2 : le déroulé de la voiture (le 1er joueur posé à côté d'une voiture garée)
	const int32 Deroule = CVarJournalReseau.GetValueOnGameThread();
	auto Vie = [](const APawn* Pion)
	{
		if (const float Notre = UHotPointPackJoueur::SanteDe(Pion); Notre >= 0.f)
		{
			return static_cast<double>(Notre);
		}
		const UObject* Base = ComposantDeLaBase(Pion);
		const FNumericProperty* P = Base ? CastField<FNumericProperty>(Base->GetClass()->FindPropertyByName(TEXT("Health"))) : nullptr;
		return P ? P->GetFloatingPointPropertyValue(P->ContainerPtrToValuePtr<void>(Base)) : -1.0;
	};
	// toute variation de vie est écrite tout de suite, avec l'instant
	for (const APawn* Pion : Joueurs)
	{
		const double V = Vie(Pion);
		double& Avant = JournalVies.FindOrAdd(Pion, V);
		if (FMath::Abs(V - Avant) >= 0.5)
		{
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : VIE de %s : %.1f -> %.1f (t+%.1f)"), *Pion->GetName(), Avant, V, JournalDepuis < 0.0 ? 0.0 : Monde->GetTimeSeconds() - JournalDepuis);
			Avant = V;
		}
		// le gilet (il encaisse avant notre santé)
		const double G = UHotPointPackJoueur::GiletDe(Pion);
		double& GiletAvant = JournalGilets.FindOrAdd(Pion, G);
		if (FMath::Abs(G - GiletAvant) >= 0.5)
		{
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : GILET de %s : %.1f -> %.1f (t+%.1f)"), *Pion->GetName(), GiletAvant, G, JournalDepuis < 0.0 ? 0.0 : Monde->GetTimeSeconds() - JournalDepuis);
			GiletAvant = G;
		}
		// et la vie de la base, qui doit suivre la nôtre (une seule vie)
		const UObject* BaseLue = ComposantDeLaBase(Pion);
		const FNumericProperty* PVie = BaseLue ? CastField<FNumericProperty>(BaseLue->GetClass()->FindPropertyByName(TEXT("Health"))) : nullptr;
		const double VB = PVie ? PVie->GetFloatingPointPropertyValue(PVie->ContainerPtrToValuePtr<void>(BaseLue)) : -1.0;
		double& AvantBase = JournalViesBase.FindOrAdd(Pion, VB);
		if (FMath::Abs(VB - AvantBase) >= 0.5)
		{
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : VIE DE LA BASE de %s : %.1f -> %.1f (t+%.1f)"), *Pion->GetName(), AvantBase, VB, JournalDepuis < 0.0 ? 0.0 : Monde->GetTimeSeconds() - JournalDepuis);
			AvantBase = VB;
		}
	}
	if (Joueurs.Num() >= 2 && JournalDepuis < 0.0)
	{
		// le chronometre commun aux trois machines part 12 s plus tard (le temps que les clients finissent de charger) : les clients
		// lisent cette ligne dans le journal du serveur et comptent sur l'heure du serveur (repliquee par l'etat de la partie)
		JournalDepuis = Monde->GetTimeSeconds() + 12.0;
		// T01 étape 4 (01.12) : la mise en place part maintenant à l'arrivée du premier joueur ; les déroulés la sautent (elle gèle les pas
		// et refuse les tirs), sauf celui de l'extraction (56) qui l'essaie à t+0
		if (UHotPointPartie* Partie = UHotPointPartie::Get(this); Partie && Deroule != 56 && Partie->GetMoment() == EHotPointMomentPartie::MiseEnPlace)
		{
			Partie->ServeurAllerA(0.f);
		}
		UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : DEPART : deux joueurs de la base presents (mode reseau %d : 1 = serveur dedie, 2 = serveur en ecoute) ; t+0 a l'heure du serveur %.2f"),
			static_cast<int32>(Monde->GetNetMode()), JournalDepuis);
	}
	const double T = JournalDepuis < 0.0 ? -99.0 : Monde->GetTimeSeconds() - JournalDepuis;
	// déroulé du tir, à t+15 : le serveur met un gilet civil de niveau 1 (30 points, Data/Armure.csv) au 2e joueur, celui que le pistolet
	// vise à t+20 : le gilet doit encaisser les premières balles, puis la santé prendre le reste
	if (Deroule == 1 && T >= 15.0 && !bJournalGilet && Joueurs.Num() >= 2)
	{
		bJournalGilet = true;
		UHotPointArmure* Armure = Joueurs[1]->FindComponentByClass<UHotPointArmure>();
		const bool bMis = Armure && Armure->ServeurEquiperGilet(TEXT("GILET_CIVIL_1"));
		UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : %s (t+%.1f)"), bMis ? *FString::Printf(TEXT("le serveur a mis un gilet civil 1 (%.0f points) a %s"), Armure->GetArmure(), *Joueurs[1]->GetName())
			: TEXT("gilet IMPOSSIBLE a mettre au 2e joueur (composant absent ou ligne manquante)"), T);
	}
	if (Deroule == 1 && T >= 17.0 && !bJournalFaceAFace && Joueurs.Num() >= 2)
	{
		bJournalFaceAFace = true;
		const FVector Devant = Joueurs[0]->GetActorForwardVector();
		Joueurs[1]->SetActorLocation(Joueurs[0]->GetActorLocation() + Devant * 250.0 + FVector(0.0, 0.0, 20.0), false, nullptr, ETeleportType::TeleportPhysics);
		UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : le serveur a pose %s a 2,5 m devant %s (t+%.1f)"), *Joueurs[1]->GetName(), *Joueurs[0]->GetName(), T);
	}
	// à t+41 : le 2e joueur est posé à 4 m du civil le plus proche qu'il peut voir (essai : le trait de la base sur un civil)
	if (Deroule == 1 && T >= 41.0 && !bJournalPresCivil && Joueurs.Num() >= 2)
	{
		bJournalPresCivil = true;
		const ACharacter* Proche = nullptr;
		FVector Place = FVector::ZeroVector;
		double Mieux = TNumericLimits<double>::Max();
		for (TActorIterator<ACharacter> It(Monde); It; ++It)
		{
			if (!It->GetClass()->GetName().Contains(TEXT("Civil")) || It->IsHidden())
			{
				continue;
			}
			const double D = FVector::Dist(It->GetActorLocation(), Joueurs[1]->GetActorLocation());
			if (D >= Mieux)
			{
				continue;
			}
			for (const float Angle : { 0.f, 90.f, 180.f, 270.f })
			{
				const FVector Essai = It->GetActorLocation() + FRotator(0.f, It->GetActorRotation().Yaw + Angle, 0.f).Vector() * 400.0 + FVector(0.0, 0.0, 30.0);
				FHitResult Mur;
				FCollisionQueryParams Requete(SCENE_QUERY_STAT(JournalCivil), false, *It);
				Requete.AddIgnoredActor(Joueurs[1]);
				if (!Monde->LineTraceSingleByChannel(Mur, Essai + FVector(0.0, 0.0, 40.0), It->GetActorLocation() + FVector(0.0, 0.0, 40.0), ECC_Visibility, Requete))
				{
					Proche = *It;
					Place = Essai;
					Mieux = D;
					break;
				}
			}
		}
		if (Proche)
		{
			Joueurs[1]->SetActorLocation(Place, false, nullptr, ETeleportType::TeleportPhysics);
		}
		UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : %s (t+%.1f)"), Proche ? *FString::Printf(TEXT("le serveur a pose %s a 4 m du civil %s"), *Joueurs[1]->GetName(), *Proche->GetName())
			: TEXT("aucun civil visible ou poser le 2e joueur"), T);
	}
	// à t+49 : le serveur retire à NOTRE santé du 1er joueur tout ce qui lui reste (essai : la mort de la base, puis sa réapparition, en réseau)
	// déroulé de la voiture, à t+10 : le 1er joueur est posé à 1,2 m d'une voiture garée dont la voie est libre sur 40 m, le 2e à 5 m pour regarder
	// 02.5, déroulé du gilet (4) : à t+5 le 2e joueur devient policier (gilet de service) ; à t+14 le serveur met le 1er (voleur) à
	// terre (le policier essaie de lui prendre un gilet : refusé) ; à t+24 il le remet debout. Placement : comme le 3, 6 m entre eux.
	if (Deroule == 4 && T >= 5.0 && !bJournalGilet && Joueurs.Num() >= 2)
	{
		bJournalGilet = true;
		if (AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(Joueurs[1]))
		{
			E->ServeurDefinirEquipe(EHotPointEquipe::Police);
		}
		if (AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(Joueurs[0]))
		{
			E->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
		}
		UHotPointArmure* A = Joueurs[1]->FindComponentByClass<UHotPointArmure>();
		const bool bMis = A && A->ServeurEquiperGilet(TEXT("GILET_SERVICE"));
		UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : GILET deroule : %s POLICIER (gilet de service %s), %s VOLEUR (t+%.1f)"), *Joueurs[1]->GetName(), bMis ? TEXT("mis") : TEXT("ABSENT"), *Joueurs[0]->GetName(), T);
	}
	if (Deroule == 4 && T >= 14.0 && !bJournalFaceAFace && Joueurs.Num() >= 2)
	{
		bJournalFaceAFace = true;
		if (UHotPointSante* S = Joueurs[0]->FindComponentByClass<UHotPointSante>())
		{
			S->RecevoirDegats(S->GetSante() + 1.f, nullptr, true);
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : GILET deroule : le serveur met le voleur %s A TERRE (%s) (t+%.1f)"), *Joueurs[0]->GetName(), S->EstATerre() ? TEXT("a terre") : TEXT("PAS a terre"), T);
		}
	}
	if (Deroule == 4 && T >= 24.0 && !bJournalMort && Joueurs.Num() >= 2)
	{
		bJournalMort = true;
		if (UHotPointSante* S = Joueurs[0]->FindComponentByClass<UHotPointSante>())
		{
			S->ServeurRemettreDebout(S->GetSanteMax(), nullptr, false);
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : GILET deroule : le serveur remet le voleur %s DEBOUT, sante %.0f (t+%.1f)"), *Joueurs[0]->GetName(), S->GetSante(), T);
		}
	}
	// 02.6 à 02.9, déroulé « à terre » (7) : t+5 les deux joueurs voleurs ; t+10 posés à 6 m sur la chaussée ; t+14 le 1er à terre (il
	// rampe, son tir est refusé, l'allié le relève) ; t+40 le 2e devient policier, le 1er de nouveau à terre (relève par l'ennemi refusée,
	// abandon refusé près du policier) ; t+66 le policier est posé à 20 m : l'abandon est permis, mort, corps, retour (5 s hors partie)
	if (Deroule == 7 && Joueurs.Num() >= 2)
	{
		if (T >= 5.0 && !bJournalGilet)
		{
			bJournalGilet = true;
			for (APawn* J : Joueurs)
			{
				if (AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(J))
				{
					E->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
				}
			}
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : ATERRE deroule : %s VICTIME et %s SAUVETEUR, voleurs tous les deux (t+%.1f)"), *Joueurs[0]->GetName(), *Joueurs[1]->GetName(), T);
		}
		const auto ATerre = [&](const TCHAR* Quand)
		{
			if (UHotPointSante* S = Joueurs[0]->FindComponentByClass<UHotPointSante>())
			{
				S->RecevoirDegats(S->GetSante() + 1.f, nullptr, true);
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : ATERRE deroule : %s : le serveur met %s A TERRE (%s, agonie %.0f s) (t+%.1f)"), Quand, *Joueurs[0]->GetName(),
					S->EstATerre() ? TEXT("a terre") : TEXT("PAS a terre"), S->GetDelaiAgonie(), T);
			}
		};
		if (T >= 14.0 && !bJournalFaceAFace)
		{
			bJournalFaceAFace = true;
			ATerre(TEXT("1re fois"));
		}
		if (T >= 40.0 && !bJournalMort)
		{
			bJournalMort = true;
			if (AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(Joueurs[1]))
			{
				E->ServeurDefinirEquipe(EHotPointEquipe::Police);
			}
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : ATERRE deroule : %s devient POLICIER, a %.0f cm de la victime (t+%.1f)"), *Joueurs[1]->GetName(),
				FVector::Dist(Joueurs[0]->GetActorLocation(), Joueurs[1]->GetActorLocation()), T);
			ATerre(TEXT("2e fois"));
		}
		if (T >= 66.0 && !bJournalATerreLoin)
		{
			bJournalATerreLoin = true;
			const FVector Loin = Joueurs[0]->GetActorLocation() + (Joueurs[1]->GetActorLocation() - Joueurs[0]->GetActorLocation()).GetSafeNormal2D() * 2000.0 + FVector(0.0, 0.0, 30.0);
			Joueurs[1]->SetActorLocation(Loin, false, nullptr, ETeleportType::TeleportPhysics);
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : ATERRE deroule : le policier %s est pose a %.0f cm de la victime (t+%.1f)"), *Joueurs[1]->GetName(),
				FVector::Dist(Joueurs[0]->GetActorLocation(), Joueurs[1]->GetActorLocation()), T);
		}
		// Sonde 7 uniquement. Le retour peut se faire à plus d'un kilomètre.
		// Rapprocher le témoin après la réapparition pour observer le vrai corps
		// répliqué. Garder la position et la santé attribuées par le jeu.
		if (T >= 80.0 && !EtapesDeroule.Contains(70) && UHotPointPackJoueur::EtatSanteDe(Joueurs[0]) == 0 &&
			UHotPointPackJoueur::SanteDe(Joueurs[0]) > 0 && !Joueurs[0]->IsHidden())
		{
			EtapesDeroule.Add(70);
			const FVector Retour = Joueurs[0]->GetActorLocation();
			Joueurs[1]->SetActorLocation(Retour + FVector(0, 400, 60), false, nullptr, ETeleportType::TeleportPhysics);
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : ATERRE temoin rapproche apres le retour (t+%.1f)"), T);
		}
		JournalATerreProchain -= DeltaTime;
		if (T >= 12.0 && JournalATerreProchain <= 0.f)
		{
			JournalATerreProchain = 0.5f;
			const APawn* Vic = Joueurs[0];
			const UHotPointSante* S = Vic->FindComponentByClass<UHotPointSante>();
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : ATERRE t+%.1f | victime %s : place (%.0f ; %.0f), vitesse %.0f cm/s, borne %.0f, etat %d, sante %.0f, cache %d"),
				T, *Vic->GetName(), Vic->GetActorLocation().X, Vic->GetActorLocation().Y, Vic->GetVelocity().Size2D(), UHotPointATerrePack::BorneDe(Vic),
				UHotPointPackJoueur::EtatSanteDe(Vic), S ? S->GetSante() : -1.f, Vic->IsHidden() ? 1 : 0);
		}
	}
	// 02.12 à 02.14, déroulé « menottes » (8) : t+5 le 1er voleur recherché, le 2e policier ; t+10 posés à 6 m ; t+14 le voleur à terre
	// (le policier le menotte, 8 s) ; t+38 le policier devient voleur (il délivre, 5 s) ; t+50 il redevient policier, le voleur de nouveau à
	// terre (menotté, puis il se rend après 30 s : arrestation confirmée, vie perdue, retour). Le serveur écrit l'état de la victime.
	if (Deroule == 8 && Joueurs.Num() >= 2)
	{
		auto Une = [this](int32 N) { bool bDeja = false; EtapesDeroule.Add(N, &bDeja); return !bDeja; };
		AHotPointEtatJoueur* EV = AHotPointEtatJoueur::De(Joueurs[0]);
		AHotPointEtatJoueur* EP = AHotPointEtatJoueur::De(Joueurs[1]);
		const auto ATerre = [&](const TCHAR* Quand)
		{
			if (UHotPointSante* S = Joueurs[0]->FindComponentByClass<UHotPointSante>())
			{
				S->RecevoirDegats(S->GetSante() + 1.f, nullptr, true);
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : MENOTTES deroule : %s : %s A TERRE (%s) (t+%.1f)"), Quand, *Joueurs[0]->GetName(), S->EstATerre() ? TEXT("a terre") : TEXT("PAS a terre"), T);
			}
		};
		if (T >= 5.0 && EV && EP && Une(1))
		{
			EV->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
			EV->ServeurDefinirRecherche(true);
			EP->ServeurDefinirEquipe(EHotPointEquipe::Police);
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : MENOTTES deroule : %s VOLEUR RECHERCHE, %s POLICIER (t+%.1f)"), *Joueurs[0]->GetName(), *Joueurs[1]->GetName(), T);
		}
		if (T >= 14.0 && Une(2))
		{
			ATerre(TEXT("1re fois"));
		}
		if (T >= 38.0 && EP && Une(3))
		{
			EP->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : MENOTTES deroule : %s devient VOLEUR (pour delivrer) (t+%.1f)"), *Joueurs[1]->GetName(), T);
		}
		if (T >= 50.0 && EP && Une(4))
		{
			EP->ServeurDefinirEquipe(EHotPointEquipe::Police);
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : MENOTTES deroule : %s redevient POLICIER (t+%.1f)"), *Joueurs[1]->GetName(), T);
			ATerre(TEXT("2e fois"));
		}
		JournalATerreProchain -= DeltaTime;
		if (T >= 12.0 && JournalATerreProchain <= 0.f)
		{
			JournalATerreProchain = 0.5f;
			const APawn* Vic = Joueurs[0];
			const UHotPointSante* S = Vic->FindComponentByClass<UHotPointSante>();
			const UHotPointArrestation* Arr = Vic->FindComponentByClass<UHotPointArrestation>();
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : MENOTTES t+%.1f | victime %s : arrestation %d, sante %.0f, a terre %d, cache %d, vitesse %.0f, retours %d, arrestations %d"),
				T, *Vic->GetName(), Arr ? static_cast<int32>(Arr->GetEtat()) : -1, S ? S->GetSante() : -1.f, UHotPointPackJoueur::EtatSanteDe(Vic),
				Vic->IsHidden() ? 1 : 0, Vic->GetVelocity().Size2D(), NbRetours, NbArrestations);
		}
	}
	// 02.11, déroulé « plaquage » (11) : t+5 le 1er VOLEUR RECHERCHÉ, le 2e POLICIER ; t+10 posés à 6 m ; les clients plaquent, trichent,
	// menottent (sonde controle_dedie_plaquage.py). Le serveur écrit l'état de la victime et les comptes du policier chaque demi-seconde.
	if (Deroule == 11 && Joueurs.Num() >= 2)
	{
		auto Une = [this](int32 N) { bool bDeja = false; EtapesDeroule.Add(N, &bDeja); return !bDeja; };
		AHotPointEtatJoueur* EV = AHotPointEtatJoueur::De(Joueurs[0]);
		AHotPointEtatJoueur* EP = AHotPointEtatJoueur::De(Joueurs[1]);
		if (T >= 5.0 && EV && EP && Une(1))
		{
			EV->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
			EV->ServeurDefinirRecherche(true);
			EP->ServeurDefinirEquipe(EHotPointEquipe::Police);
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : PLAQUAGE deroule : %s VOLEUR RECHERCHE, %s POLICIER (t+%.1f)"), *Joueurs[0]->GetName(), *Joueurs[1]->GetName(), T);
		}
		JournalATerreProchain -= DeltaTime;
		if (T >= 12.0 && JournalATerreProchain <= 0.f)
		{
			JournalATerreProchain = 0.5f;
			const APawn* Vic = Joueurs[0];
			const UHotPointArrestation* Arr = Vic->FindComponentByClass<UHotPointArrestation>();
			const UHotPointATerrePack* Pol = UHotPointATerrePack::De(Joueurs[1]);
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : PLAQUAGE t+%.1f | victime %s : arrestation %d, protege %d, vitesse %.0f, distance %.0f ; policier : plaquages %d reussis %d refuses"),
				T, *Vic->GetName(), Arr ? static_cast<int32>(Arr->GetEtat()) : -1, (Arr && Arr->EstProtege()) ? 1 : 0, Vic->GetVelocity().Size2D(),
				FVector::Dist(Vic->GetActorLocation(), Joueurs[1]->GetActorLocation()), Pol ? Pol->NbPlaquagesReussis : -1, Pol ? Pol->NbPlaquagesRefuses : -1);
		}
	}
	// 02.30 (GD §9 bis), déroulé « réanimation » (54) : t+5 les deux joueurs VOLEURS, le 1er porte 1 000 $ ; t+14 le 2e à terre,
	// t+15 il meurt (abandon) : sa seule vie, il attend une réanimation ; t+18 un médecin est posé sous le 1er (les 8 lieux de la Ville
	// Neuve sont loin du départ) ; le client du 1er tient E (sonde) ; t+27 le serveur lui retire 10 de santé : coupure ; il relâche puis
	// reprend E : 15 s plus tard, réanimé. Le serveur écrit chaque seconde l'état des vies, l'argent, la santé et la chaleur.
	if (Deroule == 54 && Joueurs.Num() >= 2)
	{
		auto Une = [this](int32 N) { bool bDeja = false; EtapesDeroule.Add(N, &bDeja); return !bDeja; };
		APawn* Payeur = Joueurs[0];
		APawn* Mort = Joueurs[1];
		AHotPointEtatJoueur* EPa = AHotPointEtatJoueur::De(Payeur);
		AHotPointEtatJoueur* EMo = AHotPointEtatJoueur::De(Mort);
		if (T >= 5.0 && EPa && EMo && Une(1))
		{
			EPa->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
			EMo->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
			EMo->ServeurDefinirRecherche(true);
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : REANIMATION deroule : %s PAYEUR, %s MORT, deux VOLEURS (t+%.1f)"), *Payeur->GetName(), *Mort->GetName(), T);
		}
		if (T >= 6.0 && Une(2))
		{
			if (UHotPointSac* S = UHotPointSac::De(Payeur))
			{
				S->AjouterArgent(1000, false);
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : REANIMATION deroule : le payeur porte %d $ (t+%.1f)"), S->GetArgent(), T);
			}
		}
		if (UHotPointSante* SM = Mort->FindComponentByClass<UHotPointSante>())
		{
			if (T >= 14.0 && Une(3)) { SM->RecevoirDegats(SM->GetSante() + 1.f, nullptr, true); }
			if (T >= 15.0 && Une(4))
			{
				SM->ServeurAbandonner();
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : REANIMATION deroule : %s MEURT (t+%.1f)"), *Mort->GetName(), T);
			}
		}
		if (T >= 18.0 && Une(5))
		{
			if (UHotPointReanimation* R = UHotPointReanimation::Get(this))
			{
				R->ServeurPlacerMedecin(0, Payeur->GetActorLocation());
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : REANIMATION deroule : medecin pose sous le payeur (t+%.1f)"), T);
			}
		}
		if (T >= 27.0 && Une(6))
		{
			if (UHotPointSante* SP = Payeur->FindComponentByClass<UHotPointSante>())
			{
				SP->RecevoirDegats(10.f, nullptr, true);
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : REANIMATION deroule : le payeur perd 10 de sante (t+%.1f)"), T);
			}
		}
		JournalATerreProchain -= DeltaTime;
		if (T >= 7.0 && JournalATerreProchain <= 0.f)
		{
			JournalATerreProchain = 1.f;
			const UHotPointViesPartie* Vi = UHotPointViesPartie::Get(this);
			const UHotPointReanimation* R = UHotPointReanimation::Get(this);
			const UHotPointSac* SacP = UHotPointSac::De(Payeur);
			const UHotPointSante* SantM = Mort->FindComponentByClass<UHotPointSante>();
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : REANIMATION t+%.1f | payeur etat %d argent %d en_cours %d | mort etat %d vies %d sante %.0f agonie %d chaleur %.0f prix %d | distance %.0f"),
				T, (Vi && EPa) ? static_cast<int32>(Vi->GetEtat(EPa)) : -1, SacP ? SacP->GetArgent() : -1, (R && EPa && R->EstEnCours(EPa)) ? 1 : 0,
				(Vi && EMo) ? static_cast<int32>(Vi->GetEtat(EMo)) : -1, (Vi && EMo) ? Vi->GetVies(EMo) : -1, SantM ? SantM->GetSante() : -1.f,
				(SantM && SantM->EstEnModeAgonie()) ? 1 : 0, EMo ? EMo->GetChaleur() : -1.f, (R && EMo) ? R->GetPrix(EMo) : -1,
				FVector::Dist(Payeur->GetActorLocation(), Mort->GetActorLocation()));
		}
	}
	// 02.22, déroulé « perte » (12) : t+5 le 1er VOLEUR RECHERCHÉ, le 2e POLICIER ; t+6 le voleur porte un kit chargé, une poche sûre
	// (CARTE_BANCAIRE), 800 $, un lingot et un gilet ; t+15 il meurt (abandon) ; t+26 de nouveau 500 $ et un gilet ; t+31 menotté, t+32 arrestation
	// confirmée ; t+44 le policier meurt. Le serveur écrit chaque seconde ce que chacun porte et les sacs au sol.
	if (Deroule == 12 && Joueurs.Num() >= 2)
	{
		auto Une = [this](int32 N) { bool bDeja = false; EtapesDeroule.Add(N, &bDeja); return !bDeja; };
		APawn* Vo = Joueurs[0];
		APawn* Po = Joueurs[1];
		AHotPointEtatJoueur* EV = AHotPointEtatJoueur::De(Vo);
		AHotPointEtatJoueur* EP = AHotPointEtatJoueur::De(Po);
		UHotPointSac* SacV = UHotPointSac::De(Vo);
		UHotPointArmure* ArmV = Vo->FindComponentByClass<UHotPointArmure>();
		auto Tomber = [&](APawn* Qui, bool bMourir)
		{
			if (UHotPointSante* S = Qui->FindComponentByClass<UHotPointSante>())
			{
				if (!bMourir)
				{
					S->RecevoirDegats(S->GetSante() + 1.f, nullptr, true);
				}
				else
				{
					S->ServeurAbandonner();
				}
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : PERTE deroule : %s %s (t+%.1f)"), *Qui->GetName(), bMourir ? TEXT("MEURT (abandon)") : TEXT("A TERRE"), T);
			}
		};
		if (T >= 5.0 && EV && EP && Une(1))
		{
			EV->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
			EV->ServeurDefinirRecherche(true);
			EP->ServeurDefinirEquipe(EHotPointEquipe::Police);
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : PERTE deroule : %s VOLEUR RECHERCHE, %s POLICIER (t+%.1f)"), *Vo->GetName(), *Po->GetName(), T);
		}
		if (T >= 6.0 && SacV && ArmV && Une(2))
		{
			SacV->ServeurChargerEquipement({ TEXT("CROCHETS_1"), TEXT("PANSEMENT"), TEXT("PANSEMENT"), TEXT("PANSEMENT") }, TEXT("CARTE_BANCAIRE"));
			SacV->AjouterArgent(800, true);
			SacV->RecevoirObjet(TEXT("LINGOT"), 1, 500);
			ArmV->ServeurEquiperGilet(TEXT("GILET_CIVIL_2"));
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : PERTE deroule : le voleur porte 800 $, un lingot, une poche sure et un gilet (t+%.1f)"), T);
		}
		if (T >= 14.0 && Une(3)) { Tomber(Vo, false); }
		if (T >= 15.0 && Une(4)) { Tomber(Vo, true); }
		if (T >= 40.0 && SacV && ArmV && Une(5))   // en partie, le retour prend 20 s
		{
			SacV->AjouterArgent(500, true);
			ArmV->ServeurEquiperGilet(TEXT("GILET_CIVIL_2"));
			if (EV)
			{
				EV->ServeurDefinirRecherche(true);  // la mort a remis sa chaleur à 0 : de nouveau recherché pour être menotté
			}
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : PERTE deroule : le voleur porte de nouveau 500 $ et un gilet (t+%.1f)"), T);
		}
		if (T >= 44.0 && Une(6)) { Tomber(Vo, false); }
		if (T >= 45.0 && Une(7))
		{
			if (UHotPointArrestation* Arr = Vo->FindComponentByClass<UHotPointArrestation>())
			{
				const bool bOk = Arr->ServeurMenotter(Po);
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : PERTE deroule : voleur menotte %s (t+%.1f)"), bOk ? TEXT("oui") : TEXT("NON"), T);
			}
		}
		if (T >= 46.0 && Une(8))
		{
			if (UHotPointArrestation* Arr = Vo->FindComponentByClass<UHotPointArrestation>())
			{
				Arr->ServeurSuccomber();
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : PERTE deroule : arrestation confirmee (t+%.1f)"), T);
			}
		}
		if (T >= 70.0 && Une(9)) { Tomber(Po, false); }
		if (T >= 71.0 && Une(10)) { Tomber(Po, true); }
		JournalATerreProchain -= DeltaTime;
		if (T >= 7.0 && JournalATerreProchain <= 0.f)
		{
			JournalATerreProchain = 1.f;
			auto Porte = [](APawn* Qui)
			{
				int32 Balles = 0;
				if (const UHotPointMunitionsJoueur* Mu = UHotPointMunitionsJoueur::De(Qui))
				{
					for (const TPair<FName, int32>& B : Mu->GetRegistre().Reserve) { Balles += B.Value; }
					for (const TPair<FName, int32>& B : Mu->GetRegistre().Chargeurs) { Balles += B.Value; }
				}
				const UHotPointArmure* A = Qui->FindComponentByClass<UHotPointArmure>();
				const UHotPointSac* S = UHotPointSac::De(Qui);
				const UHotPointSante* Sa = Qui->FindComponentByClass<UHotPointSante>();
				return FString::Printf(TEXT("%s ; balles %d ; gilet %s ; poche %s ; mort %d"), *UHotPointPackJoueur::SacVuDe(Qui), Balles,
					A ? *A->GetGilet().ToString() : TEXT("?"), S ? *S->GetContenu().PocheSure.Objet.ToString() : TEXT("?"), (Sa && Sa->EstMort()) ? 1 : 0);
			};
			int32 NbSols = 0;
			int32 ArgentSols = 0;
			for (TActorIterator<AHotPointSacAuSol> It(Monde); It; ++It)
			{
				++NbSols;
				ArgentSols += It->GetContenu().Argent;
			}
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : PERTE t+%.1f | voleur %s | policier %s | sacs au sol %d (%d $)"), T, *Porte(Vo), *Porte(Po), NbSols, ArgentSols);
		}
	}
	// 08.10 et 08.35, déroulé « vol » (13) : t+5 le 1er POLICIER, le 2e VOLEUR ; t+10 le policier posé à 1,2 m d'une voiture garée, le
	// voleur à 5 m (sonde controle_dedie_vol.py : le policier essaie, triche ; le voleur triche sans tenir, puis tient E). Le serveur écrit
	// l'état de la voiture et les refus chaque demi-seconde.
	if (Deroule == 13 && Joueurs.Num() >= 2)
	{
		auto Une = [this](int32 N) { bool bDeja = false; EtapesDeroule.Add(N, &bDeja); return !bDeja; };
		AHotPointEtatJoueur* EP = AHotPointEtatJoueur::De(Joueurs[0]);
		AHotPointEtatJoueur* EV = AHotPointEtatJoueur::De(Joueurs[1]);
		if (T >= 5.0 && EV && EP && Une(1))
		{
			EP->ServeurDefinirEquipe(EHotPointEquipe::Police);
			EV->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : VOL deroule : %s POLICIER, %s VOLEUR (t+%.1f)"), *Joueurs[0]->GetName(), *Joueurs[1]->GetName(), T);
		}
		JournalATerreProchain -= DeltaTime;
		if (T >= 11.0 && JournalATerreProchain <= 0.f)
		{
			JournalATerreProchain = 0.5f;
			const AHotPointVoiture* V = VoitureDeroule.Get();
			const UHotPointConduitePack* CP = UHotPointConduitePack::De(Joueurs[0]);
			const UHotPointConduitePack* CV = UHotPointConduitePack::De(Joueurs[1]);
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : VOL t+%.1f | voiture %s : garee %d, police %d, au volant %s ; policier : au volant %d, refus vol %d ; voleur : au volant %d, refus vol %d, distance %.0f ; voiture : assiette %.1f / roulis %.1f deg, vitesse %.0f km/h, z %.0f ; policier a %.0f cm"),
				T, V ? *V->GetName() : TEXT("aucune"), (V && V->bGaree) ? 1 : 0, (V && V->EstPolice()) ? 1 : 0,
				V && V->GetController() ? *V->GetController()->GetName() : TEXT("personne"), (CP && CP->GetVoiture()) ? 1 : 0, CP ? CP->NbVolsRefuses : -1,
				(CV && CV->GetVoiture()) ? 1 : 0, CV ? CV->NbVolsRefuses : -1, V ? FVector::Dist(V->GetActorLocation(), Joueurs[1]->GetActorLocation()) : -1.0,
				V ? V->GetActorRotation().Pitch : 0.0, V ? V->GetActorRotation().Roll : 0.0, V ? V->GetVelocity().Size() * 0.036 : 0.0, V ? V->GetActorLocation().Z : 0.0,
				V ? FVector::Dist(V->GetActorLocation(), Joueurs[0]->GetActorLocation()) : -1.0);
		}
	}
	// 08.19, déroulé « banc » (14), fiche 08 (n) : les camps alternent à l'arrivée (pairs policiers, impairs voleurs recherchés) ; à t+20,
	// 7 policiers IA posés par le central près des voleurs ; chaque seconde, une ligne BANC : le calcul du serveur (image moins attente),
	// la mémoire, et pour chaque joueur les octets par seconde, le retard et les pertes.
	if (Deroule == 14)
	{
		const double Calcul = FMath::Max(0.0, FApp::GetDeltaTime() - FApp::GetIdleTime()) * 1000.0;
		BancCalculSomme += Calcul;
		BancCalculMax = FMath::Max(BancCalculMax, Calcul);
		++BancImages;
		for (APawn* J : Joueurs)
		{
			if (BancCamps.Contains(J))
			{
				continue;
			}
			if (AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(J))
			{
				const bool bPolicier = (BancNbCamps % 2) == 0;
				E->ServeurDefinirEquipe(bPolicier ? EHotPointEquipe::Police : EHotPointEquipe::Bandit);
				E->ServeurDefinirRecherche(!bPolicier);
				BancCamps.Add(J);
				++BancNbCamps;
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : BANC camp : %s %s (joueur n %d)"), *J->GetName(), bPolicier ? TEXT("POLICIER") : TEXT("VOLEUR RECHERCHE"), BancNbCamps);
			}
		}
		auto Une = [this](int32 N) { bool bDeja = false; EtapesDeroule.Add(N, &bDeja); return !bDeja; };
		// la ville pleine (fiche 08 (o)) : 96 voitures. Chaque voiture garée est copiée (même modèle, mêmes réglages : Template), posée
		// derrière ou devant elle à 6,5 m, 13 m..., seulement si la place est libre. Aucun chiffre de conduite touché.
		if (Une(2))
		{
			TArray<AHotPointVoiture*> Garees;
			for (TActorIterator<AHotPointVoiture> It(Monde); It; ++It)
			{
				Garees.Add(*It);
			}
			int32 Total = Garees.Num();
			BancPoseS = Monde->GetTimeSeconds();
			for (AHotPointVoiture* G : Garees)
			{
				FBancVoiture& R = BancVoitures.AddDefaulted_GetRef();
				FHitResult H;
				FCollisionQueryParams SaufElle(TEXT("BancSol"), false, G);
				Monde->LineTraceSingleByObjectType(H, G->GetActorLocation() + FVector(0.0, 0.0, 200.0), G->GetActorLocation() - FVector(0.0, 0.0, 600.0), FCollisionObjectQueryParams(ECC_WorldStatic), SaufElle);
				R.Voiture = G; R.Nom = G->GetName(); R.Depart = G->GetActorLocation(); R.SolZ = H.bBlockingHit ? H.ImpactPoint.Z : -1e6; R.Derniere = R.Depart;
			}
			// une place n'est prise que si le sol y est au même niveau que sous la voiture copiée (à 40 cm près) et si la boîte de la
			// voiture n'y touche rien (mur, poteau, autre voiture) : une copie posée dans un mur ou sur une voiture est éjectée et perdue.
			FCollisionObjectQueryParams Objets;
			Objets.AddObjectTypesToQuery(ECC_WorldStatic);
			Objets.AddObjectTypesToQuery(ECC_WorldDynamic);
			Objets.AddObjectTypesToQuery(ECC_PhysicsBody);
			Objets.AddObjectTypesToQuery(ECC_Vehicle);
			int32 SansSol = 0, MarcheOuTrou = 0, PlacePrise = 0;
			auto Sol = [Monde](const FVector& Ou, const FCollisionQueryParams& Sauf, FVector& Impact)
			{
				// seulement le décor fixe (ni voitures ni joueurs), la voiture copiée ignorée
				FHitResult H;
				const bool bTouche = Monde->LineTraceSingleByObjectType(H, Ou + FVector(0.0, 0.0, 200.0), Ou - FVector(0.0, 0.0, 600.0),
					FCollisionObjectQueryParams(ECC_WorldStatic), Sauf);
				Impact = H.ImpactPoint;
				return bTouche;
			};
			for (int32 Rang = 1; Rang <= 10 && Total < 96; ++Rang)
			{
				for (AHotPointVoiture* Modele : Garees)
				{
					if (Total >= 96)
					{
						break;
					}
					FCollisionQueryParams Ignorer(TEXT("BancRemplir"), false, Modele);
					FVector SolModele, SolPlace;
					if (!Sol(Modele->GetActorLocation(), Ignorer, SolModele))
					{
						++SansSol;
						continue;
					}
					const float Sens = (Rang % 2 == 1) ? -1.f : 1.f;
					const FVector Pied = Modele->GetActorLocation() + Modele->GetActorForwardVector() * Sens * 650.f * ((Rang + 1) / 2);
					if (!Sol(Pied, Ignorer, SolPlace) || FMath::Abs(SolPlace.Z - SolModele.Z) > 40.0)
					{
						++MarcheOuTrou;
						continue;
					}
					const FVector Place(Pied.X, Pied.Y, SolPlace.Z + (Modele->GetActorLocation().Z - SolModele.Z) + 10.0);
					// boîte de la voiture dans son propre repère (Actor.h:3592), tournée comme elle
					const FBox Locale = Modele->CalculateComponentsBoundingBoxInLocalSpace(false);
					const FVector Demi = Locale.GetExtent();
					const FVector Decalage = Modele->GetActorQuat().RotateVector(Locale.GetCenter());
					const FCollisionShape Boite = FCollisionShape::MakeBox(FVector(Demi.X, Demi.Y, FMath::Max(Demi.Z - 30.0, 20.0)));
					if (Monde->OverlapAnyTestByObjectType(Place + Decalage + FVector(0.0, 0.0, 30.0), Modele->GetActorQuat(), Objets, Boite, Ignorer))
					{
						++PlacePrise;
						continue;
					}
					// une voiture NEUVE réglée comme la garée (comme les voitures rares, HotPointVoituresRares.cpp) : pas de copie par
					// « Template », qui recopie aussi la place absolue de la carrosserie physique de l'originale (mesuré le 06/12 :
					// copies jetées à 450-750 m de leur place, tombées sous la ville)
					const FTransform Ou(Modele->GetActorQuat(), Place);
					AHotPointVoiture* Copie = Monde->SpawnActorDeferred<AHotPointVoiture>(Modele->GetClass(), Ou, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
					if (Copie)
					{
						Copie->bGaree = true;
						Copie->TypeVoiture = Modele->TypeVoiture;
						Copie->FinishSpawning(Ou);
						if (!Modele->GetNomVoiture().IsEmpty() && Modele->GetNomVoiture() != Copie->GetNomVoiture())
						{
							Copie->ChoisirVoiture(Modele->GetNomVoiture());
						}
						Copie->DefinirHabillage(Modele->GetHabillage().Couleur, Modele->GetHabillage().EstPreparee());
					}
					if (Copie)
					{
						++Total;
						FBancVoiture& R = BancVoitures.AddDefaulted_GetRef();
						R.Voiture = Copie; R.Nom = Copie->GetName(); R.bCopie = true; R.Depart = Place; R.SolZ = SolPlace.Z; R.Derniere = Place;
					}
				}
			}
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : BANC : ville remplie, %d voitures (%d garees au depart, copiees derriere et devant ; places refusees : %d sans sol sous la voiture, %d sol a un autre niveau, %d place prise)"), Total, Garees.Num(), SansSol, MarcheOuTrou, PlacePrise);
		}
		if (T >= 20.0 && Une(1))
		{
			TArray<APawn*> Voleurs;
			for (APawn* J : Joueurs)
			{
				const AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(J);
				if (E && E->GetEquipe() == EHotPointEquipe::Bandit)
				{
					Voleurs.Add(J);
				}
			}
			int32 Poses = 0;
			UHotPointPolice* Central = UHotPointPolice::Get(Monde);
			for (int32 K = 0; Central && Voleurs.Num() > 0 && K < 7; ++K)
			{
				const APawn* V = Voleurs[K % Voleurs.Num()];
				const float Angle = K * 51.4f;
				const FVector Pieds = V->GetActorLocation() + FRotator(0.f, Angle, 0.f).Vector() * 1500.f - FVector(0.0, 0.0, 90.0);
				Poses += Central->PoserPolicier(Pieds, Angle + 180.f) ? 1 : 0;
			}
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : BANC : %d policiers IA poses pres de %d voleurs (t+%.1f)"), Poses, Voleurs.Num(), T);
		}
		const double Maintenant = Monde->GetTimeSeconds();
		if (BancProchain < 0.0)
		{
			BancProchain = Maintenant + 1.0;
		}
		if (Maintenant >= BancProchain)
		{
			BancProchain = Maintenant + 1.0;
			// relevé des voitures : la dernière place vue ; une voiture disparue (ou tombée de plus de 2 m) est écrite une fois
			for (FBancVoiture& R : BancVoitures)
			{
				if (R.bNotee)
				{
					continue;
				}
				const AActor* V = R.Voiture.Get();
				const bool bTombee = V && V->GetActorLocation().Z < R.Depart.Z - 200.0;
				if (V && !bTombee)
				{
					R.Derniere = V->GetActorLocation();
					R.Vitesse = V->GetVelocity().Size() * 0.036;
					continue;
				}
				R.bNotee = true;
				const FVector Ici = V ? V->GetActorLocation() : R.Derniere;
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : BANC VOITURE %s %s (%s) %.1f s apres la pose : posee en (%.0f %.0f %.0f), sol dessous z %.0f (voiture %.0f cm au-dessus), derniere place vue (%.0f %.0f %.0f) a %.0f km/h, deplacee de %.0f cm"),
					*R.Nom, V ? TEXT("TOMBEE") : TEXT("DISPARUE"), R.bCopie ? TEXT("copie") : TEXT("garee d'origine"), Maintenant - BancPoseS, R.Depart.X, R.Depart.Y, R.Depart.Z, R.SolZ, R.Depart.Z - R.SolZ,
					Ici.X, Ici.Y, Ici.Z, R.Vitesse, FVector::Dist(Ici, R.Depart));
			}
			if (BancPoseS >= 0.0 && !EtapesDeroule.Contains(3) && Maintenant - BancPoseS >= 10.0)
			{
				// 10 s après la pose : où en sont les voitures (combien ont bougé de plus de 50 cm)
				EtapesDeroule.Add(3);
				int32 Bougees = 0, Presentes = 0;
				double Max = 0.0;
				for (const FBancVoiture& R : BancVoitures)
				{
					if (const AActor* V = R.Voiture.Get())
					{
						++Presentes;
						const double D = FVector::Dist(V->GetActorLocation(), R.Depart);
						Bougees += D > 50.0 ? 1 : 0;
						Max = FMath::Max(Max, D);
					}
				}
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : BANC VOITURES %.0f s apres la pose : %d presentes sur %d, %d ont bouge de plus de 50 cm depuis leur pose (au plus %.0f cm)"), Maintenant - BancPoseS, Presentes, BancVoitures.Num(), Bougees, Max);
			}
			// (p) budget réseau (06/12) : à pleine charge (150 s après la pose), ce que le serveur réplique, par classe : nombre, endormis,
			// fréquence et portée ; plus le relevé du moteur (net.ActorReport, NetConnection.cpp:6536)
			if (BancPoseS >= 0.0 && !EtapesDeroule.Contains(40) && Maintenant - BancPoseS >= 150.0)
			{
				EtapesDeroule.Add(40);
				struct FParClasse { int32 Nb = 0; int32 Endormis = 0; float Frequence = 0.f; float PorteeM = 0.f; };
				TMap<FString, FParClasse> Classes;
				for (TActorIterator<AActor> It(Monde); It; ++It)
				{
					if (!It->GetIsReplicated())
					{
						continue;
					}
					FParClasse& C = Classes.FindOrAdd(It->GetClass()->GetName());
					++C.Nb;
					C.Endormis += It->NetDormancy > DORM_Awake ? 1 : 0;
					C.Frequence = It->GetNetUpdateFrequency();
					C.PorteeM = It->bAlwaysRelevant ? -1.f : FMath::Sqrt(It->GetNetCullDistanceSquared()) / 100.f;
				}
				Classes.ValueSort([](const FParClasse& A, const FParClasse& B) { return A.Nb > B.Nb; });
				// (p) 06/12 20 h : voitures endormies pour le réseau dont le corps dort vraiment (sinon leur place change et elles envoient)
				{
					int32 Dormantes = 0, CorpsEndormis = 0, VitesseNulle = 0;
					for (TActorIterator<AHotPointVoiture> It(Monde); It; ++It)
					{
						UPrimitiveComponent* Racine = Cast<UPrimitiveComponent>(It->GetRootComponent());
						if (It->NetDormancy > DORM_Awake && Racine)
						{
							++Dormantes;
							CorpsEndormis += Racine->RigidBodyIsAwake() ? 0 : 1;
							VitesseNulle += Racine->GetPhysicsLinearVelocity().IsNearlyZero(0.01) ? 1 : 0;
						}
					}
					UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : BANC SOMMEIL voitures endormies pour le reseau %d, corps endormi %d, vitesse nulle %d"), Dormantes, CorpsEndormis, VitesseNulle);
				}
				for (const TPair<FString, FParClasse>& P : Classes)
				{
					UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : BANC REPLIQUES %s : %d (endormis %d), %.0f par s, portee %.0f m"), *P.Key, P.Value.Nb, P.Value.Endormis, P.Value.Frequence, P.Value.PorteeM);
				}
				GEngine->Exec(Monde, TEXT("net.ActorReport"));
				// (p) calcul du serveur : temps moyen par système sur 300 images (10 s), écrit dans le journal (StatsCommand.cpp:1955)
				GEngine->Exec(Monde, TEXT("stat dumpave -num=300 -ms=0.2"));
				// octets réellement envoyés par classe depuis 90 s après la pose (serveur lancé avec -HotPointCanaux)
				const UNetDriver* Pilote = Monde->GetNetDriver();
				const int32 NbJoueurs = Pilote ? FMath::Max(1, Pilote->ClientConnections.Num()) : 1;
				const double Duree = FMath::Max(1.0, Maintenant - BancRemiseCanauxS);
				TMap<FName, int64> Octets = UHotPointCanalActeur::Octets();
				Octets.ValueSort(TGreater<int64>());
				int64 Total = 0;
				for (const TPair<FName, int64>& P : Octets)
				{
					Total += P.Value;
				}
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : BANC OCTETS sur %.0f s, %d joueurs : %.1f ko/s par joueur en tout (acteurs)"), Duree, NbJoueurs, Total / Duree / NbJoueurs / 1024.0);
				for (const TPair<FName, int64>& P : Octets)
				{
					UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : BANC OCTETS %s : %.2f ko/s par joueur (%.0f %%)"), *P.Key.ToString(), P.Value / Duree / NbJoueurs / 1024.0, Total > 0 ? 100.0 * P.Value / Total : 0.0);
				}
			}
			else if (BancPoseS >= 0.0 && !EtapesDeroule.Contains(39) && Maintenant - BancPoseS >= 90.0)
			{
				EtapesDeroule.Add(39);
				UHotPointCanalActeur::RemettreAZero();
				BancRemiseCanauxS = Maintenant;
			}
			int32 NbIA = 0;
			if (const UHotPointPolice* Central = UHotPointPolice::Get(Monde))
			{
				NbIA = Central->GetPoliciers().Num();
			}
			int32 NbVoitures = 0;
			int32 NbRoulent = 0;
			FString Conduites;
			for (TActorIterator<AHotPointVoiture> It(Monde); It; ++It)
			{
				++NbVoitures;
				NbRoulent += It->GetVelocity().Size() > 140.0 ? 1 : 0;
				if (Cast<APlayerController>(It->GetController()))
				{
					const FVector P = It->GetActorLocation();
					Conduites += FString::Printf(TEXT(" {%s par %s en (%.0f %.0f %.0f) a %.0f km/h, hors bornes %d}"), *It->GetName(), *It->GetController()->GetName(),
						P.X, P.Y, P.Z, It->GetVelocity().Size() * 0.036, It->GetNbEntreesHorsBornes());
				}
			}
			FString Reseau;
			int32 NbCo = 0;
			double SortieSomme = 0.0;
			double SortieMax = 0.0;
			if (const UNetDriver* Pilote = Monde->GetNetDriver())
			{
				for (const UNetConnection* Co : Pilote->ClientConnections)
				{
					if (!Co)
					{
						continue;
					}
					++NbCo;
					SortieSomme += Co->OutBytesPerSecond;
					SortieMax = FMath::Max(SortieMax, static_cast<double>(Co->OutBytesPerSecond));
					Reseau += FString::Printf(TEXT(" [%s sortie %d entree %d retard %.0f pertes %d/%d]"), Co->PlayerController ? *Co->PlayerController->GetName() : TEXT("?"),
						Co->OutBytesPerSecond, Co->InBytesPerSecond, Co->AvgLag * 1000.f, Co->InPacketsLost, Co->OutPacketsLost);
				}
			}
			const FPlatformMemoryStats Mem = FPlatformMemory::GetStats();
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : BANC t+%.1f | joueurs %d, connexions %d, IA %d, voitures %d (roulent %d) | serveur : calcul moy %.2f ms, pire %.2f ms, %d images, memoire %.0f Mo | sortie par joueur moy %.0f o/s, max %.0f o/s |%s | conduites%s"),
				T, Joueurs.Num(), NbCo, NbIA, NbVoitures, NbRoulent, BancImages > 0 ? BancCalculSomme / BancImages : 0.0, BancCalculMax, BancImages,
				Mem.UsedPhysical / (1024.0 * 1024.0), NbCo > 0 ? SortieSomme / NbCo : 0.0, SortieMax, *Reseau, *Conduites);
			BancCalculSomme = 0.0;
			BancCalculMax = 0.0;
			BancImages = 0;
		}
	}
	// 05.3 et 05.5, déroulé « sac » (10) : t+5 le 1er voleur, le 2e policier ; t+10 posés à 13 m ; t+12 le voleur reçoit 300 $ (sac visible) ;
	// t+22 3 000 $ et 2 lingots (lourd) ; t+34 2 lingots de plus (très lourd) ; le client du voleur marche tout du long, pose à t+46 puis
	// triche ; le policier essaie de poser à t+20 (refusé). Le serveur écrit le sac et la vitesse de chacun.
	if (Deroule == 10 && Joueurs.Num() >= 2)
	{
		auto Une = [this](int32 N) { bool bDeja = false; EtapesDeroule.Add(N, &bDeja); return !bDeja; };
		AHotPointEtatJoueur* EV = AHotPointEtatJoueur::De(Joueurs[0]);
		AHotPointEtatJoueur* EP = AHotPointEtatJoueur::De(Joueurs[1]);
		UHotPointSac* SacV = UHotPointSac::De(Joueurs[0]);
		if (T >= 5.0 && EV && EP && Une(1))
		{
			EV->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
			EP->ServeurDefinirEquipe(EHotPointEquipe::Police);
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : SAC deroule : %s VOLEUR, %s POLICIER (t+%.1f)"), *Joueurs[0]->GetName(), *Joueurs[1]->GetName(), T);
		}
		if (T >= 12.0 && SacV && Une(2))
		{
			SacV->AjouterArgent(300, true);
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : SAC deroule : le voleur recoit 300 $ (t+%.1f)"), T);
		}
		if (T >= 22.0 && SacV && Une(3))
		{
			SacV->AjouterArgent(3000, true);
			SacV->RecevoirObjet(TEXT("LINGOT"), 2, 500);
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : SAC deroule : le voleur recoit 3 000 $ et 2 lingots (t+%.1f)"), T);
		}
		if (T >= 34.0 && SacV && Une(4))
		{
			SacV->RecevoirObjet(TEXT("LINGOT"), 2, 500);
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : SAC deroule : le voleur recoit 2 lingots de plus (t+%.1f)"), T);
		}
		JournalATerreProchain -= DeltaTime;
		if (T >= 10.0 && JournalATerreProchain <= 0.f)
		{
			JournalATerreProchain = 0.5f;
			for (int32 I = 0; I < 2; ++I)
			{
				const UHotPointSac* S = UHotPointSac::De(Joueurs[I]);
				const AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(Joueurs[I]);
				const UCharacterMovementComponent* M = Cast<ACharacter>(Joueurs[I]) ? Cast<ACharacter>(Joueurs[I])->GetCharacterMovement() : nullptr;
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : SAC t+%.1f | %s (%s) : %s ; recherche %d ; vitesse %.0f cm/s ; peut courir %d ; saut %d ; pas bornes %d"),
					T, *Joueurs[I]->GetName(), I == 0 ? TEXT("voleur") : TEXT("policier"), *UHotPointPackJoueur::SacVuDe(Joueurs[I]), E && E->EstRecherche() ? 1 : 0,
					Joueurs[I]->GetVelocity().Size2D(), UHotPointPackJoueur::PeutCourir(Joueurs[I]) ? 1 : 0, M && M->IsJumpAllowed() ? 1 : 0, S ? S->GetPasBornes() : -1);
			}
		}
	}
	// 08.5 à 08.8, déroulé « dégâts » (9) : t+5 le 1er voleur recherché, le 2e policier ; t+10 le voleur à côté d'une voiture garée ; il
	// y monte ; t+22 à t+24 trois chocs (40, 70, 110 km/h) par l'entrée des chocs du serveur (la mesure du choc physique : T02p.Choc) ;
	// le policier tire sur la voiture ; t+38 un choc à 110 : moteur cassé ; le serveur écrit la vie, l'état visible et la vitesse.
	if (Deroule == 9 && Joueurs.Num() >= 2)
	{
		auto Une = [this](int32 N) { bool bDeja = false; EtapesDeroule.Add(N, &bDeja); return !bDeja; };
		AHotPointEtatJoueur* EV = AHotPointEtatJoueur::De(Joueurs[0]);
		AHotPointEtatJoueur* EP = AHotPointEtatJoueur::De(Joueurs[1]);
		if (T >= 5.0 && EV && EP && Une(1))
		{
			EV->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
			EV->ServeurDefinirRecherche(true);
			EP->ServeurDefinirEquipe(EHotPointEquipe::Police);
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : DEGATS deroule : %s VOLEUR RECHERCHE, %s POLICIER (t+%.1f)"), *Joueurs[0]->GetName(), *Joueurs[1]->GetName(), T);
		}
		AHotPointVoiture* V = VoitureDeroule.Get();
		UHotPointDegatsVoiture* D = UHotPointDegatsVoiture::De(V);
		if (D)
		{
			const FVector DeFace = -V->GetActorForwardVector();
			const float Chocs[] = { 40.f, 70.f, 110.f };
			for (int32 I = 0; I < 3; ++I)
			{
				if (T >= 22.0 + I && Une(10 + I))
				{
					D->ServeurChoc(nullptr, Chocs[I], DeFace);
					UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : DEGATS deroule : choc a %.0f km/h, vie %.0f (t+%.1f)"), Chocs[I], D->GetVie(), T);
				}
			}
			if (T >= 38.0 && Une(20))
			{
				D->ServeurChoc(nullptr, 110.f, DeFace);
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : DEGATS deroule : choc a 110 km/h, vie %.0f, moteur %s (t+%.1f)"), D->GetVie(), V->EstMoteurCasse() ? TEXT("CASSE") : TEXT("bon"), T);
			}
			JournalATerreProchain -= DeltaTime;
			if (T >= 12.0 && JournalATerreProchain <= 0.f)
			{
				JournalATerreProchain = 0.5f;
				const FHotPointDegatsVisibles& DV = V->GetDegatsVisibles();
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : DEGATS t+%.1f | %s : vie %.0f, visibles %d %d %d %d vie %d etat %d, turbo coupe %d, moteur casse %d, vitesse %.1f km/h, conducteur %s"),
					T, *V->GetName(), D->GetVie(), DV.Avant, DV.Arriere, DV.Gauche, DV.Droite, DV.Vie, DV.Etat, V->EstTurboCoupe() ? 1 : 0, V->EstMoteurCasse() ? 1 : 0,
					V->GetVelocity().Size() * 0.036, V->GetController() ? *V->GetController()->GetName() : TEXT("aucun"));
			}
		}
	}
	// 02.17, déroulé de la tête (6) : à t+5 un gilet de service aux deux joueurs (200 points : la cible reste debout pendant les 16 balles)
	if (Deroule == 6 && T >= 5.0 && !bJournalGilet && Joueurs.Num() >= 2)
	{
		bJournalGilet = true;
		for (APawn* J : Joueurs)
		{
			if (UHotPointArmure* A = J->FindComponentByClass<UHotPointArmure>())
			{
				A->ServeurEquiperGilet(TEXT("GILET_SERVICE"));
			}
		}
		UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : TETE deroule : gilet de service aux deux joueurs (t+%.1f)"), T);
	}
	// 02.16, déroulé des soins (5) : le serveur retire 50 de santé aux deux joueurs à t+12, puis 30 à t+26 (sans gilet)
	if (Deroule == 5 && Joueurs.Num() >= 2 && ((T >= 12.0 && !bJournalFaceAFace) || (T >= 26.0 && !bJournalMort)))
	{
		const bool bPremier = !bJournalFaceAFace;
		(bPremier ? bJournalFaceAFace : bJournalMort) = true;
		for (APawn* J : Joueurs)
		{
			if (UHotPointSante* S = J->FindComponentByClass<UHotPointSante>())
			{
				S->RecevoirDegats(bPremier ? 50.f : 30.f, nullptr, true);
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : SOINS deroule : %s perd %d de sante : %.0f (t+%.1f)"), *J->GetName(), bPremier ? 50 : 30, S->GetSante(), T);
			}
		}
	}
	if ((Deroule == 2 || Deroule == 3 || Deroule == 4 || Deroule == 5 || Deroule == 6 || Deroule == 7 || Deroule == 8 || Deroule == 9 || Deroule == 10 || Deroule == 11 || Deroule == 12 || Deroule == 13) && T >= 10.0 && !bJournalVoiture && Joueurs.Num() >= 2)
	{
		bJournalVoiture = true;
		AHotPointVoiture* Choisie = nullptr;
		double Mieux = TNumericLimits<double>::Max();
		for (TActorIterator<AHotPointVoiture> It(Monde); It; ++It)
		{
			const double D = FVector::Dist(It->GetActorLocation(), Joueurs[0]->GetActorLocation());
			if (It->GetController() || It->GetConducteur() || !It->bGaree || D >= Mieux)
			{
				continue;
			}
			FCollisionQueryParams Requete(SCENE_QUERY_STAT(JournalVoiture), false, *It);
			bool bLibre = true;
			for (double Devant = 400.0; Devant <= 4000.0 && bLibre; Devant += 200.0)
			{
				bLibre = !Monde->OverlapAnyTestByObjectType(It->GetActorLocation() + It->GetActorForwardVector() * Devant + FVector(0.0, 0.0, 130.0), FQuat::Identity,
					FCollisionObjectQueryParams(FCollisionObjectQueryParams::AllObjects), FCollisionShape::MakeSphere(110.f), Requete);
			}
			if (bLibre)
			{
				Choisie = *It;
				Mieux = D;
			}
		}
		if (Choisie && (Deroule == 3 || Deroule == 4 || Deroule == 5 || Deroule == 6 || Deroule == 7 || Deroule == 8 || Deroule == 10 || Deroule == 11 || Deroule == 12))
		{
			// déroulé du corps (banc d'essai du saut) : les deux joueurs sur la chaussée libre, l'un 7 m devant la voiture, l'autre 18 m plus
			// loin. L'ordre d'arrivée des deux clients varie : le sauteur peut être l'un ou l'autre, et chacun a 11 m libres devant lui.
			const FVector Devant = Choisie->GetActorForwardVector();
			Joueurs[0]->SetActorLocation(Choisie->GetActorLocation() + Devant * 700.0 + FVector(0.0, 0.0, 60.0), false, nullptr, ETeleportType::TeleportPhysics);
			Joueurs[1]->SetActorLocation(Choisie->GetActorLocation() + Devant * (Deroule == 6 ? 1200.0 : (Deroule == 4 || Deroule == 5 || Deroule == 7 || Deroule == 8 || Deroule == 10 || Deroule == 11 || Deroule == 12 ? 1300.0 : 2500.0)) + FVector(0.0, 0.0, 60.0), false, nullptr, ETeleportType::TeleportPhysics);
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : le serveur a pose %s sur la chaussee, 7 m devant %s (voie libre sur 40 m, cap %.0f) et %s 18 m plus loin (t+%.1f)"),
				*Joueurs[0]->GetName(), *Choisie->GetName(), Choisie->GetActorRotation().Yaw, *Joueurs[1]->GetName(), T);
		}
		else if (Choisie)
		{
			const FVector Gauche = -Choisie->GetActorRightVector();
			const FVector Cote = Choisie->GetActorLocation() + Gauche * (Choisie->DemiBoiteCm.Y + 120.0) + FVector(0.0, 0.0, 110.0);
			Joueurs[0]->SetActorLocation(Cote, false, nullptr, ETeleportType::TeleportPhysics);
			Joueurs[1]->SetActorLocation(Cote + Gauche * 400.0 - Choisie->GetActorForwardVector() * 300.0, false, nullptr, ETeleportType::TeleportPhysics);
			VoitureDeroule = Choisie;
		}
		if (Deroule == 2)
		{
		UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : %s (t+%.1f)"), Choisie ? *FString::Printf(TEXT("le serveur a pose %s a 1,2 m de la voiture garee %s (voie libre sur 40 m) et %s a 5 m"),
			*Joueurs[0]->GetName(), *Choisie->GetName(), *Joueurs[1]->GetName()) : TEXT("aucune voiture garee a la voie libre"), T);
		}
		else if (!Choisie)
		{
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : aucune chaussee libre pour le banc du saut (t+%.1f)"), T);
		}
	}
	// 01.4 (07/12) : déroulé 51 = le 1 avec un POLICIER : à t+5 le 1er joueur devient policier ; abattu à t+49, il doit revenir au
	// commissariat après 10 s (règles de partie, points de Data/VilleNeuve/PointsApparition.csv)
	if (Deroule == 51 && T >= 5.0 && !bJournalGilet && Joueurs.Num() >= 2)
	{
		bJournalGilet = true;
		if (AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(Joueurs[0]))
		{
			E->ServeurDefinirEquipe(EHotPointEquipe::Police);
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : %s devient POLICIER (t+%.1f)"), *Joueurs[0]->GetName(), T);
		}
	}
	// 05.7 bis (09/12) : déroulé 52 = le 1 avec une réserve : à t+5 le serveur donne au 1er joueur (voleur) argent et niveau 6 et lui
	// achète un gilet, 2 lots de munitions légères et un pansement ; abattu à t+49, son choix de l'écran de retour doit lui être donné
	// 07.6 / 07.7 (10/12) : déroulé 53 : à t+20 le serveur compte une extraction de 1200 $ au 1er joueur (balance) et met la partie
	// à 19:54 : « SWAT dans 1 min » n'est plus à venir, « SWAT en ville » tombe à 20:00, 6 s plus tard, chez les deux clients
	// 03.4 / 03.5 (17/12) : déroulé 54 : à t+5 le 1er joueur devient policier ; à t+10 le 2e commet 13 tirs (vrais délits : chaleur 26,
	// palier 2, « armé », décidés par la chaleur et la police du serveur) et l'alarme d'un lieu part à sa place ; de t+10 à t+26, le
	// serveur lui écrit un repérage de 0,6 venu de 6 m sur sa droite (la flèche autour du viseur) : les écrans des deux camps
	if (Deroule == 54 && T >= 5.0 && !bJournalGilet && Joueurs.Num() >= 2)
	{
		bJournalGilet = true;
		if (AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(Joueurs[0]))
		{
			E->ServeurDefinirEquipe(EHotPointEquipe::Police);
		}
		UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : ECRANS %s devient POLICIER (t+%.1f)"), *Joueurs[0]->GetName(), T);
	}
	if (Deroule == 54 && T >= 10.0 && !bJournalFaceAFace && Joueurs.Num() >= 2)
	{
		bJournalFaceAFace = true;
		AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(Joueurs[1]);
		if (UHotPointEvenements* Canal = UHotPointEvenements::Get(Monde))
		{
			for (int32 I = 0; I < 13; ++I)
			{
				FHotPointCrime Crime;
				Crime.Type = EHotPointTypeCrime::Tir;
				Crime.Auteur = Joueurs[1];
				Crime.Lieu = Joueurs[1]->GetActorLocation();
				Crime.Acte = TEXT("TIR_PISTOLET");
				Canal->DiffuserCrime(Crime);
			}
		}
		if (UHotPointPiste* Piste = UHotPointPiste::Get(Monde))
		{
			FHotPointSignalement S;
			S.Source = TEXT("ALARME_LIEU");
			S.Suspect = E;
			S.Position = Joueurs[1]->GetActorLocation();
			S.Lieu = TEXT("BIJOUTERIE_1");
			Piste->ServeurSignaler(S);
		}
		UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : ECRANS %s : 13 tirs, chaleur %.0f, palier %d, recherche %d, alarme BIJOUTERIE_1 (t+%.1f)"),
			*Joueurs[1]->GetName(), E ? E->GetChaleur() : -1.f, E ? E->GetPalier() : -1, E ? (int32)E->EstRecherche() : -1, T);
	}
	if (Deroule == 54 && T >= 10.0 && T <= 26.0 && Joueurs.Num() >= 2)
	{
		if (AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(Joueurs[1]))
		{
			E->ServeurDefinirReperage(0.6f, Joueurs[1]->GetActorLocation() + Joueurs[1]->GetActorRightVector() * 600.f);
		}
	}
	// 01.9 / 01.10 (18/12) : déroulé 55 : à t+10 le 1er joueur devient policier et la partie est mise à 26:55 : bouclage (27:00) puis
	// fin (30:00) vus par les deux clients (le 2e est voleur, libre)
	if (Deroule == 55 && T >= 10.0 && !bJournalGilet && Joueurs.Num() >= 2)
	{
		bJournalGilet = true;
		if (AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(Joueurs[0]))
		{
			E->ServeurDefinirEquipe(EHotPointEquipe::Police);
		}
		if (UHotPointPartie* Partie = UHotPointPartie::Get(this))
		{
			Partie->ServeurAllerA(26.f * 60.f + 55.f);
		}
		UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : FIN %s devient POLICIER, partie mise a 26:55 (t+%.1f)"), *Joueurs[0]->GetName(), T);
	}
	// ---------------------------------------------------------------- 01.7 à 01.16 (T01, Claude chef, 18/12)
	// Déroulé 56 : le départ d'extraction de 10:00 dans le vrai jeu. t+10 : le 1er joueur devient policier, le voleur porte 1 500 $,
	// la partie passe à 9:56 ; t+16 : le voleur est posé sur le premier point ouvert (le serveur l'a tiré à 10:00) ; t+30 : le policier
	// arrive à 20 m, en vue (pause) ; t+42 : il repart (le compteur reprend) ; le butin est déposé à la fin des 30 s.
	// Étape 4 (01.12), même déroulé : t+0, la partie est remise à 8 s du départ (mise en place) ; t+3 : le serveur vérifie que personne
	// ne peut avancer (vitesse bornée à 0) et refuse un tir ; la sonde photographie l'écran de départ à t+2.
	if (Deroule == 56 && Joueurs.Num() >= 2 && EtapeMiseEnPlace < 2)
	{
		UHotPointPartie* Partie = UHotPointPartie::Get(this);
		if (T >= 0.0 && EtapeMiseEnPlace == 0 && Partie)
		{
			EtapeMiseEnPlace = 1;
			Partie->ServeurAllerA(-8.f);
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : MISE EN PLACE remise a -0:08 (t+%.1f)"), T);
		}
		if (T >= 3.0 && EtapeMiseEnPlace == 1 && Partie)
		{
			EtapeMiseEnPlace = 2;
			const ACharacter* P0 = Cast<ACharacter>(Joueurs[0]);
			const float Vitesse = P0 && P0->GetCharacterMovement() ? P0->GetCharacterMovement()->MaxWalkSpeed : -1.f;
			UHotPointTirPack* Tir = UHotPointTirPack::De(Joueurs[1]);
			const bool bTir = Tir && Tir->ServeurTirer(Joueurs[1]->GetActorLocation() + FVector(0.0, 0.0, 60.0), Joueurs[1]->GetActorForwardVector());
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : MISE EN PLACE moment %s, vitesse max %.0f cm/s, tir %s (t+%.1f)"),
				*HotPointPartie::NomMoment(Partie->GetMoment()).ToString(), Vitesse, bTir ? TEXT("ACCEPTE") : TEXT("refuse"), T);
		}
	}
	if (Deroule == 56 && Joueurs.Num() >= 2)
	{
		APawn* Voleur = Joueurs[1];
		APawn* Flic = Joueurs[0];
		const UHotPointDepartsExtraction* Departs = UHotPointDepartsExtraction::Get(this);
		const UHotPointExtractionPartie* Extr = UHotPointExtractionPartie::Get(this);
		const FHotPointPointExtraction* Cible = (Departs && Extr && Departs->GetOuverts().Num() > 0 && Extr->GetPoints().IsValidIndex(Departs->GetOuverts()[0].Point))
			? &Extr->GetPoints()[Departs->GetOuverts()[0].Point] : nullptr;
		if (T >= 10.0 && EtapeExtraction == 0)
		{
			EtapeExtraction = 1;
			if (AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(Flic))
			{
				E->ServeurDefinirEquipe(EHotPointEquipe::Police);
			}
			if (UHotPointSac* Sac = UHotPointSac::De(Voleur))
			{
				FHotPointContenuSac C = Sac->GetContenu();
				C.Argent = 1500;
				Sac->ServeurDefinirContenu(C);
			}
			if (UHotPointPartie* Partie = UHotPointPartie::Get(this))
			{
				Partie->ServeurAllerA(9.f * 60.f + 56.f);
			}
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : EXTRACTION %s policier, %s porte 1500 $, partie a 9:56 (t+%.1f)"), *Flic->GetName(), *Voleur->GetName(), T);
		}
		if (T >= 16.0 && EtapeExtraction == 1 && Cible)
		{
			EtapeExtraction = 2;
			Voleur->TeleportTo(Cible->Centre + FVector(150.0, 0.0, 120.0), Voleur->GetActorRotation());
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : EXTRACTION %s pose au point %s (t+%.1f)"), *Voleur->GetName(), *Cible->Nom.ToString(), T);
		}
		if (T >= 30.0 && EtapeExtraction == 2 && Cible)
		{
			EtapeExtraction = 3;
			const FVector Ici = Cible->Centre + FVector(-2000.0, 0.0, 120.0);
			Flic->TeleportTo(Ici, (Cible->Centre - Ici).Rotation());
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : EXTRACTION policier a 20 m du point (t+%.1f)"), T);
		}
		if (T >= 42.0 && EtapeExtraction == 3 && Cible)
		{
			EtapeExtraction = 4;
			Flic->TeleportTo(Cible->Centre + FVector(20000.0, 0.0, 300.0), Flic->GetActorRotation()); // vers la ville (à l'ouest du port : la mer)
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : EXTRACTION policier reparti a 200 m (t+%.1f)"), T);
		}
	}
	if (Deroule == 56 && Joueurs.Num() >= 1)
	{
		// t+52 : la partie passe à 29:52 : fin à 30:00 (le butin de 1 500 $ fait gagner les voleurs), bilan, XP et profil écrits
		if (T >= 52.0 && EtapeExtraction == 4)
		{
			EtapeExtraction = 5;
			if (UHotPointPartie* Partie = UHotPointPartie::Get(this))
			{
				Partie->ServeurAllerA(29.f * 60.f + 52.f);
			}
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : EXTRACTION partie mise a 29:52 : fin et bilan (t+%.1f)"), T);
		}
		// t+64 : la partie passe à 30:56 : fermeture à 31:00, puis la carte est rechargée pour une nouvelle partie (01.16)
		if (T >= 64.0 && EtapeExtraction == 5)
		{
			EtapeExtraction = 6;
			if (UHotPointPartie* Partie = UHotPointPartie::Get(this))
			{
				Partie->ServeurAllerA(30.f * 60.f + 56.f);
			}
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : EXTRACTION partie mise a 30:56 : fermeture et nouvelle partie (t+%.1f)"), T);
		}
	}
	if (Deroule == 53 && T >= 20.0 && !bJournalGilet && Joueurs.Num() >= 2)
	{
		bJournalGilet = true;
		UHotPointCompteurPartie* Compteur = UHotPointCompteurPartie::Get(this);
		const bool bExtrait = Compteur && Compteur->ServeurAjouterExtraction(Joueurs[0]->GetPlayerState(), 1200);
		if (UHotPointPartie* Partie = UHotPointPartie::Get(this))
		{
			Partie->ServeurAllerA(19.f * 60.f + 54.f);
		}
		UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : FLASH deroule : extraction 1200 $ %s, partie mise a 19:54 (t+%.1f)"), bExtrait ? TEXT("comptee") : TEXT("REFUSEE"), T);
	}
	if (Deroule == 52 && T >= 5.0 && !bJournalGilet && Joueurs.Num() >= 2)
	{
		bJournalGilet = true;
		UHotPointSalons* Salons = UHotPointSalons::Get(this);
		if (UHotPointSalon* Salon = Salons ? Salons->Assurer(Joueurs[0]->GetPlayerState()) : nullptr)
		{
			Salon->ServeurProfilNeuf();
			Salon->ServeurDonnerArgent(5000, 5000);
			Salon->ServeurDefinirNiveau(false, 6);
			const bool b1 = Salon->ServeurAcheter(TEXT("GILET_CIVIL_1"));
			const bool b2 = Salon->ServeurAcheter(TEXT("MUN_LEGER_V")) && Salon->ServeurAcheter(TEXT("MUN_LEGER_V"));
			const bool b3 = Salon->ServeurAcheter(TEXT("SOIN_PANSEMENT"));
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : reserve de %s : gilet %d, munitions %d, pansement %d (t+%.1f)"), *Joueurs[0]->GetName(), b1, b2, b3, T);
		}
	}
	if ((Deroule == 1 || Deroule == 51 || Deroule == 52) && T >= 49.0 && !bJournalMort && Joueurs.Num() >= 2)
	{
		bJournalMort = true;
		if (UHotPointSante* S = Joueurs[0]->FindComponentByClass<UHotPointSante>())
		{
			const float Reste = S->GetSante();
			S->RecevoirDegats(Reste + 1.f, nullptr, true);
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : le serveur a retire a notre sante de %s les %.0f points qui lui restaient (t+%.1f)"), *Joueurs[0]->GetName(), Reste, T);
		}
	}
	JournalProchain -= DeltaTime;
	if (JournalProchain > 0.f)
	{
		return;
	}
	JournalProchain = 1.f;
	if (Joueurs.Num() == 0)
	{
		UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : attente : aucun joueur de la base (%d controleur(s))"), Monde->GetNumPlayerControllers());
		return;
	}
	for (const APawn* Pion : Joueurs)
	{
		const UObject* Base = ComposantDeLaBase(Pion);
		const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(Pion);
		FString Etats;
		const FStructProperty* PE = Base ? CastField<FStructProperty>(Base->GetClass()->FindPropertyByName(TEXT("GameplayTagsContainer"))) : nullptr;
		if (PE && PE->Struct == FGameplayTagContainer::StaticStruct())
		{
			for (const FGameplayTag& Tag : *PE->ContainerPtrToValuePtr<FGameplayTagContainer>(Base))
			{
				const FString Nom = Tag.ToString().Replace(TEXT("CharacterStates."), TEXT(""));
				if (!Nom.StartsWith(TEXT("Effects.")))
				{
					Etats += (Etats.IsEmpty() ? TEXT("") : TEXT(",")) + Nom;
				}
			}
		}
		const AActor* Arme = ArmeEnMain(Base);
		const FVector Ou = Pion->GetActorLocation();
		const UHotPointConduitePack* ConduiteDuJoueur = UHotPointConduitePack::De(Pion);
		if (const AHotPointVoiture* V = ConduiteDuJoueur ? ConduiteDuJoueur->GetVoiture() : nullptr)
		{
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : t+%.0f | %s : AU VOLANT de %s, %.0f km/h, voiture en (%.0f ; %.0f ; %.0f), personnage %s, chaleur %.1f"), T, *Pion->GetName(), *V->GetName(),
				V->GetVitesseSolKmh(), V->GetActorLocation().X, V->GetActorLocation().Y, V->GetActorLocation().Z, Pion->IsHidden() ? TEXT("cache") : TEXT("VISIBLE"), Etat ? Etat->GetChaleur() : -1.f);
			continue;
		}
		UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : t+%.0f | %s : place (%.0f ; %.0f ; %.0f), vitesse %.0f cm/s, vie %.1f, arme en main %s (indice %d, %d arme(s) portee(s)), chaleur %.1f, recherche %d, etats [%s]"),
			T, *Pion->GetName(), Ou.X, Ou.Y, Ou.Z, Pion->GetVelocity().Size(), Vie(Pion), Arme ? *Arme->GetName() : TEXT("aucune"), IndiceArme(Base), NombreArmes(Base),
			Etat ? Etat->GetChaleur() : -1.f, Etat && Etat->EstRecherche() ? 1 : 0, *Etats);
	}
}

// ============================================================================================================
// Le double saut : le tir n'est bloqué que pendant l'impulsion
// ============================================================================================================

void UHotPointJoueurPackSysteme::SuivreDoubleSaut(APawn* Pion)
{
	UObject* Base = const_cast<UObject*>(ComposantDeLaBase(Pion));
	const FStructProperty* P = Base ? CastField<FStructProperty>(Base->GetClass()->FindPropertyByName(TEXT("GameplayTagsContainer"))) : nullptr;
	if (!P || P->Struct != FGameplayTagContainer::StaticStruct())
	{
		return;
	}
	static const FGameplayTag DoubleSaut = FGameplayTag::RequestGameplayTag(TEXT("CharacterStates.UnusualSkills.DoubleJump"), false);
	static const FGameplayTag Impulsion = FGameplayTag::RequestGameplayTag(TEXT("CharacterStates.HotPoint.ImpulsionDoubleSaut"), false);
	if (!DoubleSaut.IsValid() || !Impulsion.IsValid())
	{
		return;
	}
	FGameplayTagContainer* Etats = P->ContainerPtrToValuePtr<FGameplayTagContainer>(Base);
	FHotPointBlocageDoubleSaut& Blocage = BlocagesDoubleSaut.FindOrAdd(Pion);
	// 02.6 : à terre ou mort, le tir de la base est bloqué par la même étiquette (le serveur le refuse de toute façon)
	const bool bBloque = Blocage.Avancer(Etats->HasTagExact(DoubleSaut), GetWorld()->GetTimeSeconds(), CVarDoubleSautBlocage.GetValueOnGameThread())
		|| UHotPointATerrePack::EstNeutralise(Pion);
	if (bBloque != Etats->HasTagExact(Impulsion))
	{
		if (bBloque)
		{
			Etats->AddTag(Impulsion);
		}
		else
		{
			Etats->RemoveTag(Impulsion);
		}
	}
	// « Il peut tirer dès que le double saut est fini » (créateur, 15/11) : si la touche de tir est restée enfoncée, une arme AUTOMATIQUE
	// repart toute seule à la fin du blocage (la base, elle, attend un nouvel appui) ; une arme au coup par coup demande un nouvel appui.
	const APlayerController* PC = Cast<APlayerController>(Pion->GetController());
	if (Blocage.bVientDeFinir && PC && PC->IsLocalController() && PC->IsInputKeyDown(HotPointTouches::Touche(TEXT("Tirer"))))
	{
		// le mode de tir de l'arme en main : la base range « coup par coup » en premier (valeur 0), lu dans sa touche de tir le 15/11
		const FProperty* PMode = Base->GetClass()->FindPropertyByName(TEXT("ActualFireMode"));
		uint8 Mode = 0;
		if (const FEnumProperty* E = CastField<FEnumProperty>(PMode))
		{
			Mode = static_cast<uint8>(E->GetUnderlyingProperty()->GetUnsignedIntPropertyValue(E->ContainerPtrToValuePtr<void>(Base)));
		}
		else if (const FByteProperty* B = CastField<FByteProperty>(PMode))
		{
			Mode = B->GetPropertyValue_InContainer(Base);
		}
		if (Mode != 0)
		{
			// le même appel que la touche de tir de la base, état « appuyé » (première valeur de son énumération : la valeur par défaut)
			AppelerFonctionDeLaBase(Base, TEXT("IA Left Mouse Button"), [](UFunction*, uint8*) {});
		}
	}
}

// ============================================================================================================
// Le tir de la base, décidé par le serveur (le joueur annonce, le serveur vérifie et applique les dégâts)
// ============================================================================================================

namespace
{
	TAutoConsoleVariable<float> CVarTirMargeCadence(TEXT("HotPoint.JoueurPack.TirMargeCadence"), 0.05f,
		TEXT("Tir de la base décidé par le serveur : tolérance de réseau sur la cadence de l'arme (0,05 = cadence de Data/Armes.csv + 5 %, pour les écarts d'horloge)"));
	TAutoConsoleVariable<float> CVarTirToleranceRecharge(TEXT("HotPoint.JoueurPack.TirToleranceRecharge"), 0.15f,
		TEXT("Tir de la base décidé par le serveur : part du temps de recharge de Data/Armes.csv tolérée (0,15 = une recharge vue 15 % plus courte passe encore)"));
	TAutoConsoleVariable<float> CVarRechargeAvantFin(TEXT("HotPoint.JoueurPack.RechargeAvantFin"), 0.5f,
		TEXT("Recharge de la base : temps avant la fin du geste où la base rend la main [s] (mesuré sur le fusil : 0,5)"));
	TAutoConsoleVariable<int32> CVarTirRembobinage(TEXT("HotPoint.JoueurPack.TirRembobinage"), 1,
		TEXT("Tir de la base décidé par le serveur : 1 = les cibles sont remontées à l'endroit où le tireur les voyait (retard aller-retour, plafond de Data/Tir.csv) ; 0 = positions du moment (essais)"));
	TAutoConsoleVariable<float> CVarEchoArmesOubli(TEXT("HotPoint.JoueurPack.EchoArmesOubliS"), 3.f,
		TEXT("Liste d'armes de la base : temps après lequel un écho jamais revenu du serveur est oublié [s]"));
	TAutoConsoleVariable<float> CVarTirGroupe(TEXT("HotPoint.JoueurPack.TirGroupe"), 3.f,
		TEXT("Tir de la base décidé par le serveur : nombre de tirs qui peuvent arriver groupés (le réseau regroupe les envois)"));
	TAutoConsoleVariable<float> CVarTirGroupeS(TEXT("HotPoint.JoueurPack.TirGroupeS"), 0.5f,
		TEXT("Tir de la base décidé par le serveur : durée de réseau pardonnée [s] : le seau de la cadence contient au moins cette durée de tir de l'arme (0 = le contrôle d'avant : TirGroupe tirs)"));
	TAutoConsoleVariable<float> CVarTirAngleMax(TEXT("HotPoint.JoueurPack.TirAngleMaxDeg"), 30.f,
		TEXT("Tir de la base décidé par le serveur : écart maximal entre la direction annoncée et le regard connu du serveur [deg]"));

	/** L'état de la base (une étiquette de son composant principal) est-il actif ? */
	bool EtatDeLaBase(const UObject* Base, const TCHAR* Etiquette)
	{
		if (const auto* FPS = Cast<AHotPointJoueurFPS>(Base))
		{
			return FCString::Strcmp(Etiquette, TEXT("CharacterStates.Weapons.Aim")) == 0 && FPS->ViseFPS();
		}
		const FStructProperty* PE = Base ? CastField<FStructProperty>(Base->GetClass()->FindPropertyByName(TEXT("GameplayTagsContainer"))) : nullptr;
		if (!PE || PE->Struct != FGameplayTagContainer::StaticStruct())
		{
			return false;
		}
		const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(FName(Etiquette), false);
		return Tag.IsValid() && PE->ContainerPtrToValuePtr<FGameplayTagContainer>(Base)->HasTagExact(Tag);
	}

	/** L'arme en main de la base et sa ligne de règles (Data/Armes.csv) : la base dit où l'arme est tenue (prise de main) */
	FName LigneArmeDeLaBase(const UObject* Base)
	{
		if (const auto* FPS = Cast<AHotPointJoueurFPS>(Base)) { return FPS->LigneFPS(); }
		const AActor* Arme = ArmeEnMain(Base);
		const FString Prise = (Arme && Arme->GetRootComponent()) ? Arme->GetRootComponent()->GetAttachSocketName().ToString() : FString();
		return Prise.Contains(TEXT("Pistol")) ? FName(TEXT("PISTOLET")) : (Prise.Contains(TEXT("Sniper")) ? FName(TEXT("FUSIL_PRECISION")) : (Prise.Contains(TEXT("Rifle")) ? FName(TEXT("FUSIL_ASSAUT")) : NAME_None));
	}

	// 1 : le tir du joueur de la base passe par le modèle d'arme (dispersion tirée avec la même graine chez le joueur et chez le serveur,
	// réticule du modèle ; le recul reste celui d'avant) ; 0 : le chemin d'avant, tel quel. Lu chez le joueur qui tire : le serveur traite le chemin par lequel
	// le tir lui arrive. C'est l'interrupteur demandé par le chef (16/11). À 1 par défaut depuis la preuve en réseau du 16/11 (150 tirs à 100 ms : 0 refus, 0 trait corrigé) ; F7 le bascule en jeu.
	TAutoConsoleVariable<int32> CVarTirModele(TEXT("HotPoint.JoueurPack.TirModele"), 1,
		TEXT("Tir de la base : 1 = par le modèle d'arme (ModeleArme : dispersion, recul, réticule) ; 0 = l'ancien chemin (direction de la base annoncée au serveur)"));

	// Intégration de l'atelier B (29/11, fiche TJ1 « Intégration de l'atelier B ») : trois interrupteurs lus par le SERVEUR à la naissance
	// du joueur (un joueur déjà né garde ce qu'il a reçu). À 1 depuis les preuves du 29/11 (100 ms, 1 % de pertes : chargeur 144/144,
	// rafales 150/150, dispersion 150/150, fiche TJ1) ; 0 rend le chemin d'avant.
	TAutoConsoleVariable<int32> CVarMunitions(TEXT("HotPoint.JoueurPack.Munitions"), 1,
		TEXT("1 = chargeurs et réserve tenus par le registre du serveur (UHotPointMunitionsJoueur, atelier B chose 16) ; 0 = l'ancien compte du chargeur (FHotPointChargeurTirPack)"));
	TAutoConsoleVariable<int32> CVarFileTirs(TEXT("HotPoint.JoueurPack.FileTirs"), 1,
		TEXT("1 = un tir du modèle en trop attend son tour au lieu d'être refusé (file de tirs, atelier B chose 17) ; 0 = le seau de cadence d'avant"));
	TAutoConsoleVariable<int32> CVarOeilBorne(TEXT("HotPoint.JoueurPack.OeilBorne"), 1,
		TEXT("1 = l'œil annoncé d'un tir du modèle est borné autour de la tête vue par le serveur (Data/ModeleArmeOeil.csv, atelier B livraison 4) ; 0 = l'œil d'avant"));

	/** Le kit de départ du pack, en balles du registre (Data/Munitions/KitPack.csv : réserve par calibre, armes et leur chargeur) */
	void DonnerKitDuPack(UHotPointMunitionsJoueur& Mu)
	{
		TArray<TMap<FString, FString>> Lignes;
		if (!HotPointUI::LireCsv(TEXT("Data/Munitions/KitPack.csv"), Lignes))
		{
			UE_LOG(LogHotPoint, Error, TEXT("TJ1 MUNITIONS : Data/Munitions/KitPack.csv illisible : registre vide"));
			return;
		}
		for (const TMap<FString, FString>& L : Lignes)
		{
			const FString* Nom = L.Find(TEXT("Name"));
			const FString* Genre = L.Find(TEXT("genre"));
			const FString* Nombre = L.Find(TEXT("nombre"));
			if (!Nom || !Genre || !Nombre)
			{
				continue;
			}
			if (*Genre == TEXT("reserve"))
			{
				Mu.ServeurDonner(FName(**Nom), FCString::Atoi(**Nombre));
			}
			else if (*Genre == TEXT("arme"))
			{
				Mu.ServeurDonnerArme(FName(**Nom), FCString::Atoi(**Nombre));
			}
		}
	}

	/** Les crochets du tireur « personnage » pour le joueur de la base : son arme en main et sa visée (posés une fois par machine) */
	void AssurerCrochetsDuTireur()
	{
		static bool bPoses = false;
		if (bPoses)
		{
			return;
		}
		bPoses = true;
		UHotPointTireurPersonnage::FFournisseurs& F = UHotPointTireurPersonnage::Fournisseurs();
		F.Arme = [](const APawn* P) { return LigneArmeDeLaBase(ComposantDeLaBase(P)); };
		// la visée : l'état de la base, lu de la même façon par le joueur et par le serveur (comme l'état de recharge)
		F.Visee = [](const APawn* P) { return EtatDeLaBase(ComposantDeLaBase(P), TEXT("CharacterStates.Weapons.Aim")); };
		// T132 : le joueur FPS dit quand il court (GDD maître §9 : on ne tire pas en pleine course). La glissade reste non branchée (16/11)
		F.Sprint = [](const APawn* P) { const AHotPointJoueurFPS* J = Cast<AHotPointJoueurFPS>(P); return J && J->CourtFPS(); };
	}

	/**
	 * Pour le journal : ce que CETTE machine voit des munitions de l'arme en main de la base (les compteurs de sa ligne « Weapons »)
	 * et la variable « MaxNumberOfBullets » du composant principal (rôle exact non établi : peut-être la réserve). Sert à comparer le joueur et le serveur (piste du créateur,
	 * 16/11 : la recharge du pack demande des munitions du bon type dans le sac).
	 */
	FString MunitionsDeLaBase(const UObject* Base)
	{
		const FArrayProperty* PA = Base ? CastField<FArrayProperty>(Base->GetClass()->FindPropertyByName(TEXT("Weapons"))) : nullptr;
		const FNumericProperty* PIndice = Base ? CastField<FNumericProperty>(Base->GetClass()->FindPropertyByName(TEXT("WeaponInHandsIndex"))) : nullptr;
		if (!PA || !PIndice)
		{
			return TEXT("illisible");
		}
		FString Sortie;
		FScriptArrayHelper Armes(PA, PA->ContainerPtrToValuePtr<void>(Base));
		const int32 Indice = static_cast<int32>(PIndice->GetSignedIntPropertyValue(PIndice->ContainerPtrToValuePtr<void>(Base)));
		if (Armes.IsValidIndex(Indice))
		{
			FString Texte;
			PA->Inner->ExportTextItem_Direct(Texte, Armes.GetRawPtr(Indice), nullptr, nullptr, PPF_None);
			TArray<FString> Champs;
			Texte.ParseIntoArray(Champs, TEXT(","), true);
			for (const FString& Champ : Champs)
			{
				FString Nom, Valeur;
				// (les champs sont imbriqués : « Parent=(Champ_3_GUID=30 » : on coupe au DERNIER « = » et on garde le nom après la dernière parenthèse)
				if (Champ.Split(TEXT("="), &Nom, &Valeur, ESearchCase::CaseSensitive, ESearchDir::FromEnd) && (Valeur.ReplaceInline(TEXT(")"), TEXT("")), Valeur.IsNumeric())
					&& (Nom.Contains(TEXT("Ammo")) || Nom.Contains(TEXT("Quantity")) || Nom.Contains(TEXT("Clip"))))
				{
					int32 Parenthese = INDEX_NONE;
					if (Nom.FindLastChar(TEXT('('), Parenthese))
					{
						Nom.RightChopInline(Parenthese + 1);
					}
					int32 Souligne = INDEX_NONE;
					Sortie += FString::Printf(TEXT("%s=%s "), Nom.FindChar(TEXT('_'), Souligne) ? *Nom.Left(Souligne) : *Nom, *Valeur);
				}
			}
		}
		else
		{
			Sortie = TEXT("pas d'arme en main ");
		}
		if (const FNumericProperty* PM = CastField<FNumericProperty>(Base->GetClass()->FindPropertyByName(TEXT("MaxNumberOfBullets"))))
		{
			Sortie += FString::Printf(TEXT("MaxNumberOfBullets=%s"), *PM->GetNumericPropertyValueToString(PM->ContainerPtrToValuePtr<void>(Base)));
		}
		return Sortie.TrimEnd();
	}

	/** La vie de la base (son composant principal) ; -1 si elle n'en a pas */
	double VieDeLaBase(const UObject* Base)
	{
		const FNumericProperty* P = Base ? CastField<FNumericProperty>(Base->GetClass()->FindPropertyByName(TEXT("Health"))) : nullptr;
		return P ? P->GetFloatingPointPropertyValue(P->ContainerPtrToValuePtr<void>(Base)) : -1.0;
	}

	/**
	 * Les dégâts donnés par la fonction de la base elle-même, chez le serveur : « Apply Damage Shot » du composant principal du TIREUR
	 * (lue le 15/11 : cible vivante ?, armure de la cible, vie, réaction au coup, mort, marqueur de touche chez le tireur). Le montant
	 * vient de NOTRE serveur. Rend faux si la fonction n'existe pas.
	 */
	bool DegatsParLaBase(UObject* BaseTireur, float Degats, const FHitResult& Coup)
	{
		return AppelerFonctionDeLaBase(BaseTireur, TEXT("Apply Damage Shot"), [Degats, &Coup](UFunction* F, uint8* Parametres)
		{
			for (TFieldIterator<FProperty> It(F); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
			{
				if (const FNumericProperty* N = CastField<FNumericProperty>(*It); N && N->IsFloatingPoint())
				{
					N->SetFloatingPointPropertyValue(N->ContainerPtrToValuePtr<void>(Parametres), Degats);
				}
				else if (const FStructProperty* S = CastField<FStructProperty>(*It); S && S->Struct == FHitResult::StaticStruct())
				{
					*S->ContainerPtrToValuePtr<FHitResult>(Parametres) = Coup;
				}
			}
		});
	}
}

namespace
{
	/** Des dégâts donnés à un joueur de la base par SA fonction « dégâts reçus » (réaction au coup, mort de la base) : serveur */
	bool BlesserParLaBase(UObject* Base, float Degats)
	{
		return AppelerFonctionDeLaBase(Base, TEXT("BPI Receive Damage Shot"), [Degats](UFunction* F, uint8* Parametres)
		{
			for (TFieldIterator<FProperty> It(F); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
			{
				const FNumericProperty* N = CastField<FNumericProperty>(*It);
				if (N && N->IsFloatingPoint() && It->GetName().StartsWith(TEXT("Damage")) && !It->HasAnyPropertyFlags(CPF_OutParm))
				{
					N->SetFloatingPointPropertyValue(N->ContainerPtrToValuePtr<void>(Parametres), Degats);
				}
			}
		});
	}

	TAutoConsoleVariable<int32> CVarGarderEquipement(TEXT("HotPoint.JoueurPack.GarderEquipementALaMort"), 1,
		TEXT("Mort de la base : 1 = le joueur revient avec ses armes et son équipement (l'état « SafeInventory » de la base, tenu par le serveur) ; "
			 "0 = la mort d'origine de la base (tout tombe au sol). Provisoire : les règles de la mort attendent le QG"));

	/** Active un état de la base par SA fonction « Activate State » (serveur) */
	bool ActiverEtatDeLaBase(UObject* Base, const TCHAR* Etiquette)
	{
		const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(FName(Etiquette), false);
		return Tag.IsValid() && AppelerFonctionDeLaBase(Base, TEXT("Activate State"), [Tag](UFunction* F, uint8* Parametres)
		{
			for (TFieldIterator<FProperty> It(F); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
			{
				if (const FStructProperty* S = CastField<FStructProperty>(*It); S && S->Struct == FGameplayTag::StaticStruct() && !It->HasAnyPropertyFlags(CPF_OutParm))
				{
					*S->ContainerPtrToValuePtr<FGameplayTag>(Parametres) = Tag;
				}
			}
		});
	}

	/** Pose la vie de la base par SA fonction « Health Changed » (elle écrit sa variable et prévient son joueur) : serveur */
	bool EcrireVieDeLaBase(UObject* Base, float Vie)
	{
		return AppelerFonctionDeLaBase(Base, TEXT("Health Changed"), [Vie](UFunction* F, uint8* Parametres)
		{
			for (TFieldIterator<FProperty> It(F); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
			{
				if (const FNumericProperty* N = CastField<FNumericProperty>(*It); N && N->IsFloatingPoint())
				{
					N->SetFloatingPointPropertyValue(N->ContainerPtrToValuePtr<void>(Parametres), Vie);
				}
				else if (const FBoolProperty* B = CastField<FBoolProperty>(*It))
				{
					B->SetPropertyValue_InContainer(Parametres, true);
				}
			}
		});
	}

	/**
	 * La régénération de la base, coupée à la source (aucune règle du jeu ne la prévoit) : son minuteur part après « Health
	 * Regeneration Starts After N Seconds » (lu le 15/11 : « Start Health Regeneration », côté serveur) ; ce délai devient si long
	 * qu'il ne part jamais. Aucun fichier de la base n'est modifié. Rend faux si le réglage n'existe plus.
	 */
	bool CouperRegenerationDeLaBase(UObject* Base)
	{
		const FNumericProperty* P = Base ? CastField<FNumericProperty>(Base->GetClass()->FindPropertyByName(TEXT("Health Regeneration Starts After N Seconds"))) : nullptr;
		if (!P || !P->IsFloatingPoint())
		{
			return false;
		}
		P->SetFloatingPointPropertyValue(P->ContainerPtrToValuePtr<void>(Base), 1.0e9);
		return true;
	}
}

// ============================================================================================================
// Le joueur de la base au volant d'une de nos voitures (point e2)
// ============================================================================================================

namespace
{
	TAutoConsoleVariable<float> CVarVoitureMargeReseau(TEXT("HotPoint.JoueurPack.VoitureMargeReseauCm"), 150.f,
		TEXT("Monter en voiture : distance en plus de `distance_interaction_cm` (Data/Joueur.csv) que le serveur tolère, pour le retard du réseau [cm]"));

	FHotPointLigneJoueur LigneDuJoueur()
	{
		FHotPointLigneJoueur L;
		HotPointTableJoueur::Trouver(L);
		return L;
	}

	/** La distance du joueur à la carrosserie (la boîte de la voiture), en centimètres */
	float DistanceALaVoiture(const AActor* Joueur, const AHotPointVoiture* V)
	{
		const UBoxComponent* Corps = V ? V->GetCorps() : nullptr;
		if (!Joueur || !Corps)
		{
			return TNumericLimits<float>::Max();
		}
		const FVector Local = Corps->GetComponentTransform().InverseTransformPosition(Joueur->GetActorLocation());
		const FBox Boite(-Corps->GetUnscaledBoxExtent(), Corps->GetUnscaledBoxExtent());
		// à plat : la hauteur du joueur ne compte pas
		const FVector Proche(FMath::Clamp(Local.X, Boite.Min.X, Boite.Max.X), FMath::Clamp(Local.Y, Boite.Min.Y, Boite.Max.Y), Local.Z);
		return static_cast<float>(FVector::Dist(Local, Proche));
	}
}

namespace
{
	FAutoConsoleCommandWithWorld CommandeTricheMonter(TEXT("HotPoint.Voiture.TricheMonter"), TEXT("Essai : demande au serveur de monter dans la voiture la plus proche, sans vérifier (tricheur)"),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* Monde)
		{
			APlayerController* PC = Monde ? Monde->GetFirstPlayerController() : nullptr;
			APawn* Moi = PC ? PC->GetPawn() : nullptr;
			UHotPointConduitePack* C = UHotPointConduitePack::De(Moi);
			AHotPointVoiture* Proche = nullptr;
			double Mieux = TNumericLimits<double>::Max();
			for (TActorIterator<AHotPointVoiture> It(Monde); Moi && It; ++It)
			{
				// une épave d'abord (moteur cassé), sinon la plus proche
				const double D = FVector::Dist(It->GetActorLocation(), Moi->GetActorLocation()) - (It->EstMoteurCasse() ? 1e7 : 0.0);
				if (D < Mieux)
				{
					Mieux = D;
					Proche = *It;
				}
			}
			Mieux = Proche ? FVector::Dist(Proche->GetActorLocation(), Moi->GetActorLocation()) : -1.0;
			if (C && Proche)
			{
				C->MonterTriche = Proche;
			}
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 VOITURE TRICHE : montee demandee dans %s a %.0f cm"), *GetNameSafe(Proche), Proche ? Mieux : -1.0);
		}));

	// 08.21 : le client tricheur des voitures (fiche 08 (n)) ; trois triches de plus, chacune notée dans le journal du client
	FAutoConsoleCommandWithWorld CommandeTricheMonterLoin(TEXT("HotPoint.Voiture.TricheMonterLoin"), TEXT("Essai : demande au serveur de monter dans la voiture la plus proche au-delà de 30 m (tricheur)"),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* Monde)
		{
			APlayerController* PC = Monde ? Monde->GetFirstPlayerController() : nullptr;
			APawn* Moi = PC ? PC->GetPawn() : nullptr;
			UHotPointConduitePack* C = UHotPointConduitePack::De(Moi);
			AHotPointVoiture* Loin = nullptr;
			double Mieux = TNumericLimits<double>::Max();
			for (TActorIterator<AHotPointVoiture> It(Monde); Moi && It; ++It)
			{
				const double D = FVector::Dist(It->GetActorLocation(), Moi->GetActorLocation());
				if (D >= 3000.0 && D < Mieux)
				{
					Mieux = D;
					Loin = *It;
				}
			}
			if (C && Loin)
			{
				C->MonterTriche = Loin;
			}
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 VOITURE TRICHE : montee demandee dans %s a %.0f cm (loin)"), *GetNameSafe(Loin), Loin ? Mieux : -1.0);
		}));

	FAutoConsoleCommandWithWorld CommandeTricheEntrees(TEXT("HotPoint.Voiture.TricheEntrees"), TEXT("Essai : envoie au serveur gaz 5 et volant 9 pour la voiture conduite (tricheur)"),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* Monde)
		{
			APlayerController* PC = Monde ? Monde->GetFirstPlayerController() : nullptr;
			if (AHotPointVoiture* V = PC ? Cast<AHotPointVoiture>(PC->GetPawn()) : nullptr)
			{
				V->EssaiTricheEntrees(5.f, 9.f);
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 VOITURE TRICHE : touches gaz 5 volant 9 envoyees pour %s"), *V->GetName());
			}
		}));

	FAutoConsoleCommandWithWorld CommandeTricheTeleporter(TEXT("HotPoint.Voiture.TricheTeleporter"), TEXT("Essai : avance la voiture conduite de 50 m sur cette machine seulement (tricheur)"),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* Monde)
		{
			APlayerController* PC = Monde ? Monde->GetFirstPlayerController() : nullptr;
			if (AHotPointVoiture* V = PC ? Cast<AHotPointVoiture>(PC->GetPawn()) : nullptr)
			{
				const FVector Avant = V->GetActorLocation();
				V->SetActorLocation(Avant + V->GetActorForwardVector() * 5000.0 + FVector(0.0, 0.0, 50.0), false, nullptr, ETeleportType::TeleportPhysics);
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 VOITURE TRICHE : %s teleportee ici de (%.0f %.0f %.0f) a (%.0f %.0f %.0f)"), *V->GetName(), Avant.X, Avant.Y, Avant.Z,
					V->GetActorLocation().X, V->GetActorLocation().Y, V->GetActorLocation().Z);
			}
		}));
}

UHotPointConduitePack::UHotPointConduitePack()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	SetIsReplicatedByDefault(true);
}

UHotPointConduitePack* UHotPointConduitePack::De(const AActor* Acteur)
{
	return Acteur ? Acteur->FindComponentByClass<UHotPointConduitePack>() : nullptr;
}

void UHotPointConduitePack::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UHotPointConduitePack, Voiture);
	DOREPLIFETIME(UHotPointConduitePack, bPassager);
}

bool UHotPointConduitePack::PeutMonter(const AHotPointVoiture* V, float MargeCm, FString* Raison) const
{
	auto Refus = [Raison](const TCHAR* Pourquoi)
	{
		if (Raison)
		{
			*Raison = Pourquoi;
		}
		return false;
	};
	const APawn* Perso = Cast<APawn>(GetOwner());
	if (!Perso || !IsValid(V))
	{
		return Refus(TEXT("pas de joueur ou pas de voiture"));
	}
	if (Voiture)
	{
		return Refus(TEXT("deja au volant"));
	}
	const UHotPointSante* Sante = Perso->FindComponentByClass<UHotPointSante>();
	if ((Sante && Sante->EstATerre()) || UHotPointATerrePack::EstNeutralise(Perso) || EtatDeLaBase(ComposantDeLaBase(Perso), TEXT("CharacterStates.Global.Dead")))
	{
		return Refus(TEXT("le joueur est a terre ou menotte"));
	}
	// 08.35 (N4) : un policier ne prend que des voitures de police
	if (const AHotPointEtatJoueur* EtatCamp = AHotPointEtatJoueur::De(Perso))
	{
		const FString RefusCamp = VerifierCamp(EtatCamp->GetEquipe(), V->EstPolice());
		if (!RefusCamp.IsEmpty())
		{
			if (Raison)
			{
				*Raison = RefusCamp;
			}
			return false;
		}
	}
	// 08.7 : moteur cassé : personne n'y monte
	if (V->EstMoteurCasse())
	{
		return Refus(TEXT("moteur casse"));
	}
	// 08.15 : saisie par la police : fermée (sauf à la police, qui reprend la sienne)
	if (V->EstFermeeA(Perso))
	{
		return Refus(TEXT("voiture saisie"));
	}
	// une voiture conduite (par un joueur, par la circulation) est fermée : comme AHotPointVoiture::DonnerInfoInteraction
	// (06/12, mesure du conducteur du banc) chez un joueur, le contrôleur d'une voiture conduite par un AUTRE joueur du pack n'existe pas
	// (non répliqué) : son conducteur se lit par son composant de conduite (répliqué), sinon l'invite « Voler » s'affichait et le serveur refusait
	// (08.15 : conduite par un policier IA, son corps caché n'est pas envoyé ; l'état de joueur de la voiture, si)
	if (V->GetConducteur() || V->GetController() || V->GetPlayerState() || UHotPointPackJoueur::JoueurAuVolant(V))
	{
		return Refus(TEXT("la voiture a deja un conducteur"));
	}
	const float D = DistanceALaVoiture(Perso, V);
	if (D > LigneDuJoueur().distance_interaction_cm + MargeCm)
	{
		return Refus(TEXT("trop loin de la voiture"));
	}
	return true;
}

FString UHotPointConduitePack::VerifierCamp(EHotPointEquipe Camp, bool bVoitureDePolice)
{
	return (Camp == EHotPointEquipe::Police && !bVoitureDePolice) ? FString(TEXT("un policier ne prend que des voitures de police")) : FString();
}

FString UHotPointConduitePack::VerifierVolTenu(bool bMemeVoiture, double TenuS, float DureeS, float ToleranceS)
{
	if (!bMemeVoiture)
	{
		return TEXT("vol sans maintien commence sur cette voiture");
	}
	if (TenuS < DureeS - ToleranceS)
	{
		return FString::Printf(TEXT("maintien trop court (%.2f s, il faut %.2f s)"), TenuS, DureeS);
	}
	return FString();
}

float UHotPointConduitePack::DureeDuVol(bool bEnForce)
{
	return bEnForce ? HotPointCarrosserie::ReglageRue(TEXT("casser_s"), 1.2f) : HotPointCarrosserie::ReglageRue(TEXT("crocheter_s"), 4.f);
}

bool UHotPointConduitePack::PeutSortirConducteur(const AHotPointVoitureCirculation* V, float MargeCm) const
{
	const APawn* Perso = Cast<APawn>(GetOwner());
	if (!Perso || !IsValid(V) || Voiture || V->EstEnPhysique())
	{
		return false;
	}
	const UHotPointSante* Sante = Perso->FindComponentByClass<UHotPointSante>();
	const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(Perso);
	if ((Sante && Sante->EstATerre()) || UHotPointATerrePack::EstNeutralise(Perso) || (Etat && !VerifierCamp(Etat->GetEquipe(), false).IsEmpty()))
	{
		return false;
	}
	if (FMath::Abs(V->GetEtat().V) * 0.036f > HotPointCarrosserie::ReglageRue(TEXT("sortir_vitesse_kmh"), 15.f))
	{
		return false;
	}
	const FVector Local = V->GetActorTransform().InverseTransformPosition(Perso->GetActorLocation());
	const FVector Demi = V->GetDemiCaisse();
	const double D = FVector2D(FMath::Max(FMath::Abs(Local.X) - Demi.X, 0.0), FMath::Max(FMath::Abs(Local.Y) - Demi.Y, 0.0)).Size();
	return D <= LigneDuJoueur().distance_interaction_cm + MargeCm && FMath::Abs(Local.Z) < 250.0;
}

void UHotPointConduitePack::ServeurSortirConducteur_Implementation(AHotPointVoitureCirculation* V, bool bFin)
{
	const double T = GetWorld()->GetTimeSeconds();
	const float Marge = CVarVoitureMargeReseau.GetValueOnGameThread() + 100.f; // (elle freine encore)
	UHotPointCirculationSousSysteme* SS = UHotPointCirculationSousSysteme::Get(this);
	const float Duree = HotPointCarrosserie::ReglageRue(TEXT("sortir_s"), 1.2f);
	if (!SS || !PeutSortirConducteur(V, Marge))
	{
		SortieCible.Reset();
		return;
	}
	if (!bFin)
	{
		SortieCible = V;
		SortieDebutS = T;
		SS->Retenir(V->GetAgent(), Duree + 1.f);
		return;
	}
	const FString Raison = VerifierVolTenu(SortieCible.Get() == V && SortieDebutS >= 0.0, T - SortieDebutS, Duree, FMath::Min(ToleranceVolS, Duree * 0.15f));
	SortieCible.Reset();
	SortieDebutS = -1.0;
	if (!Raison.IsEmpty())
	{
		++NbVolsRefuses;
		UE_LOG(LogHotPoint, Log, TEXT("TJ1 VOITURE : %s ne sort pas le conducteur : %s"), *GetNameSafe(GetOwner()), *Raison);
		return;
	}
	AHotPointVoiture* Vraie = SS->ServeurVider(V, GetOwner());
	FString Refus;
	if (Vraie && Monter(Vraie, &Refus))
	{
		if (UHotPointEvenements* Evenements = UHotPointEvenements::Get(this))
		{
			Evenements->DiffuserVoitureVolee(Vraie, GetOwner());
		}
	}
	else if (Vraie)
	{
		UE_LOG(LogHotPoint, Log, TEXT("TJ1 VOITURE : conducteur sorti, mais %s ne monte pas : %s"), *GetNameSafe(GetOwner()), *Refus);
	}
}

void UHotPointConduitePack::ServeurDebutVol_Implementation(AHotPointVoiture* V, bool bEnForce)
{
	if (auto* G = UHotPointGestesVoiture::De(GetOwner())) G->ServeurArreter(EHotPointGesteVoiture::Forcer);
	VolCible.Reset();
	VolDebutS = -1.0;
	if (V && PeutMonter(V, CVarVoitureMargeReseau.GetValueOnGameThread()))
	{
		VolCible = V;
		if (ACharacter* P = Cast<ACharacter>(GetOwner()); P && V->DoitForcer(P))
		{
			if (auto* G = UHotPointGestesVoiture::Pour(P)) G->ServeurJouer(EHotPointGesteVoiture::Forcer, V);
		}
		VolDebutS = GetWorld()->GetTimeSeconds();
		bVolEnForce = bEnForce;
	}
}

void UHotPointConduitePack::ServeurMonter_Implementation(AHotPointVoiture* V)
{
	if (auto* G = UHotPointGestesVoiture::De(GetOwner())) G->ServeurArreter(EHotPointGesteVoiture::Forcer);
	FString Raison;
	// d'abord ce qui ne dépend pas du temps (camp, portée, état), pour que le refus dise la vraie raison
	if (!PeutMonter(V, CVarVoitureMargeReseau.GetValueOnGameThread(), &Raison))
	{
		// mesure (06/12, conducteur du banc : « trop loin » chez le serveur, 2 m chez le joueur) : les deux places vues par le serveur
		const AActor* Moi = GetOwner();
		UE_LOG(LogHotPoint, Log, TEXT("TJ1 VOITURE : %s ne monte pas dans %s : %s (serveur : joueur en %s, voiture en %s, distance au bord %.0f cm)"),
			*GetNameSafe(Moi), *GetNameSafe(V), *Raison, Moi ? *Moi->GetActorLocation().ToCompactString() : TEXT("?"),
			V ? *V->GetActorLocation().ToCompactString() : TEXT("?"), DistanceALaVoiture(Moi, V));
		return;
	}
	// 08.10 : une voiture garée se vole en tenant E : le serveur a compté le temps depuis ServeurDebutVol (le client ne dit pas « fini »)
	const float Duree = V->DureeMontee(Cast<APawn>(GetOwner()), DureeDuVol(bVolEnForce));
	if (Duree > 0.f)
	{
		const double Tenu = (VolCible.Get() == V && VolDebutS >= 0.0 && GetWorld()) ? GetWorld()->GetTimeSeconds() - VolDebutS : 0.0;
		Raison = VerifierVolTenu(VolCible.Get() == V && VolDebutS >= 0.0, Tenu, Duree, FMath::Min(ToleranceVolS, Duree * 0.1f));
		VolCible.Reset();
		VolDebutS = -1.0;
		if (!Raison.IsEmpty())
		{
			++NbVolsRefuses;
			UE_LOG(LogHotPoint, Log, TEXT("TJ1 VOITURE : %s ne monte pas dans %s : %s"), *GetNameSafe(GetOwner()), *GetNameSafe(V), *Raison);
			return;
		}
	}
	if (!Monter(V, &Raison))
	{
		// mesure (06/12, conducteur du banc : « trop loin » chez le serveur, 2 m chez le joueur) : les deux places vues par le serveur
		const AActor* Moi = GetOwner();
		UE_LOG(LogHotPoint, Log, TEXT("TJ1 VOITURE : %s ne monte pas dans %s : %s (serveur : joueur en %s, voiture en %s, distance au bord %.0f cm)"),
			*GetNameSafe(Moi), *GetNameSafe(V), *Raison, Moi ? *Moi->GetActorLocation().ToCompactString() : TEXT("?"),
			V ? *V->GetActorLocation().ToCompactString() : TEXT("?"), DistanceALaVoiture(Moi, V));
	}
}

void UHotPointConduitePack::ServeurDescendre_Implementation()
{
	Descendre();
}

bool UHotPointConduitePack::Monter(AHotPointVoiture* V, FString* Raison)
{
	ACharacter* Perso = Cast<ACharacter>(GetOwner());
	APlayerController* PC = Perso ? Cast<APlayerController>(Perso->GetController()) : nullptr;
	if (!Perso || !Perso->HasAuthority() || !PC)
	{
		if (Raison)
		{
			*Raison = TEXT("pas chez le serveur, ou joueur sans controleur");
		}
		return false;
	}
	if (!PeutMonter(V, CVarVoitureMargeReseau.GetValueOnGameThread(), Raison))
	{
		return false;
	}
	const bool bEtaitGaree = V->DoitForcer(Perso);
	if (bEtaitGaree)
	{
		// 27/12 : crochetée, l'antivol se tait ; vitre cassée (ou montée sans passer par E : essais), il sonne, et le bris s'entend
		V->bVolDiscret = !bVolEnForce;
		if (bVolEnForce)
		{
			if (UHotPointOuie* Ouie = UHotPointOuie::Get(this)) { Ouie->ServeurBruit(TEXT("VITRE"), V->GetActorLocation(), Perso); }
		}
		bVolEnForce = true;
	}
	// une voiture conduite n'est plus « garée » : quand le joueur la quitte, elle est libre pour tous (comme DefinirConducteur)
	V->ServeurOuvrir();

	// le joueur disparaît, la voiture est à lui (même méthode que notre personnage)
	EntrerDans(V, PC);
	PC->Possess(V);
	// son personnage reste À LUI : nos appels réseau (descendre) passent encore par lui
	Perso->SetOwner(PC);

	if (UHotPointEvenements* Evenements = UHotPointEvenements::Get(this))
	{
		Evenements->DiffuserMonte(Perso, V);
		if (bEtaitGaree)
		{
			Evenements->DiffuserVoitureVolee(V, Perso);
		}
	}
	UE_LOG(LogHotPoint, Log, TEXT("TJ1 VOITURE : %s est au volant de %s (%s)"), *Perso->GetName(), *V->GetName(), bEtaitGaree ? TEXT("voiture garee : volee") : TEXT("voiture libre"));
	return true;
}

void UHotPointConduitePack::EntrerDans(AHotPointVoiture* V, APlayerController* PC)
{
	ACharacter* Perso = CastChecked<ACharacter>(GetOwner());
	Voiture = V;
	Controleur = PC;
	VueAvant = PC->GetViewTarget() != Perso ? PC->GetViewTarget() : nullptr;
	bToujoursVuAvant = Perso->bAlwaysRelevant;
	Perso->bAlwaysRelevant = true;      // caché et sans collision, il ne serait plus envoyé aux autres joueurs : il le reste, avec son état
	Perso->SetActorHiddenInGame(true);
	Perso->SetActorEnableCollision(false);
	Perso->GetCharacterMovement()->StopMovementImmediately();
	Perso->GetCharacterMovement()->DisableMovement();
	Perso->AttachToActor(V, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	CacherCeQuIlPorte(true);
}

bool UHotPointConduitePack::MonterPassager(AHotPointVoiture* V)
{
	ACharacter* Perso = Cast<ACharacter>(GetOwner());
	APlayerController* PC = Perso ? Cast<APlayerController>(Perso->GetController()) : nullptr;
	if (!Perso || !Perso->HasAuthority() || !PC || !IsValid(V) || Voiture)
	{
		return false;
	}
	FActorSpawnParameters P;
	P.Owner = PC;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AHotPointSiege* S = GetWorld()->SpawnActor<AHotPointSiege>(V->GetActorLocation(), V->GetActorRotation(), P);
	if (!S)
	{
		return false;
	}
	S->Installer(V, Perso);
	bPassager = true;
	Siege = S;
	EntrerDans(V, PC);
	PC->Possess(S);
	PC->SetControlRotation(FRotator(-12.0, V->GetActorRotation().Yaw, 0.0));
	// son personnage reste À LUI : ses demandes au serveur passent encore par lui
	Perso->SetOwner(PC);
	UE_LOG(LogHotPoint, Log, TEXT("T81 : %s est à l'arrière de %s"), *Perso->GetName(), *V->GetName());
	return true;
}

void UHotPointConduitePack::FinirCache()
{
	ACharacter* Perso = Cast<ACharacter>(GetOwner());
	APlayerController* PC = Controleur.Get();
	if (!Perso || !Perso->HasAuthority() || !bPassager || !PC)
	{
		return;
	}
	bFini = true;
	PC->Possess(Perso);
	Perso->GetCharacterMovement()->DisableMovement();
	// il regarde encore le véhicule s'éloigner, de la même place (le siège s'en va avec lui)
	if (Siege)
	{
		Siege->SetOwner(PC);
		PC->SetViewTarget(Siege);
		Siege = nullptr;
	}
}

void UHotPointConduitePack::PlaceDeSortie(const AHotPointVoiture* V, FVector& Position, FVector& Cote) const
{
	const ACharacter* Perso = Cast<ACharacter>(GetOwner());
	const FHotPointLigneJoueur L = LigneDuJoueur();
	const FVector Centre = V->GetActorLocation();
	const FVector Droite = V->GetActorRightVector();
	const FVector Avant = V->GetActorForwardVector();
	const FVector Demi = V->DemiBoiteCm;
	const float Rayon = Perso->GetCapsuleComponent()->GetScaledCapsuleRadius();
	const float DemiHauteur = Perso->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();

	FCollisionQueryParams Requete(SCENE_QUERY_STAT(SortieVoiturePack), false, V);
	Requete.AddIgnoredActor(Perso);
	FCollisionObjectQueryParams Sols;
	Sols.AddObjectTypesToQuery(ECC_WorldStatic);
	Sols.AddObjectTypesToQuery(ECC_WorldDynamic);
	auto SurLeSol = [&](FVector Pos)
	{
		FHitResult Touche;
		if (GetWorld()->LineTraceSingleByObjectType(Touche, Pos + FVector(0.0, 0.0, 200.0), Pos - FVector(0.0, 0.0, 400.0), Sols, Requete))
		{
			Pos.Z = Touche.ImpactPoint.Z + DemiHauteur + 2.0;
		}
		return Pos;
	};
	auto EstLibre = [&](const FVector& Pos)
	{
		return !GetWorld()->OverlapBlockingTestByChannel(Pos, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(Rayon, DemiHauteur), Requete);
	};
	// côté conducteur (à gauche), puis l'autre côté, puis derrière, puis au-dessus : le joueur ne reste jamais coincé
	for (const FVector& C : { -Droite, Droite })
	{
		const FVector Pos = SurLeSol(Centre + C * (Demi.Y + L.distance_sortie_cm));
		if (EstLibre(Pos))
		{
			Position = Pos;
			Cote = C;
			return;
		}
	}
	const FVector Derriere = SurLeSol(Centre - Avant * (Demi.X + Rayon + 60.0));
	if (EstLibre(Derriere))
	{
		Position = Derriere;
		Cote = -Avant;
		return;
	}
	Position = Centre + FVector(0.0, 0.0, Demi.Z + DemiHauteur + 30.0);
	Cote = -Droite;
}

void UHotPointConduitePack::Descendre()
{
	ACharacter* Perso = Cast<ACharacter>(GetOwner());
	AHotPointVoiture* V = Voiture;
	if (!Perso || !Perso->HasAuthority() || !V)
	{
		return;
	}
	const FHotPointLigneJoueur L = LigneDuJoueur();
	APlayerController* PC = Controleur.Get();
	const bool bVoitureLa = IsValid(V);
	FVector Position = Perso->GetActorLocation() + FVector(0.0, 0.0, 120.0);
	FVector Cote = FVector::RightVector;
	FVector VitesseVoiture = FVector::ZeroVector;
	float Kmh = 0.f;
	float Lacet = Perso->GetActorRotation().Yaw;
	if (bVoitureLa)
	{
		PlaceDeSortie(V, Position, Cote);
		VitesseVoiture = V->GetCorps()->GetPhysicsLinearVelocity();
		Kmh = V->GetVitesseSolKmh();
		Lacet = V->GetActorRotation().Yaw;
	}

	// le joueur quitte la voiture, qui reste où elle est
	Perso->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	Perso->SetActorLocationAndRotation(Position, FRotator(0.0, Lacet, 0.0), false, nullptr, ETeleportType::TeleportPhysics);
	Perso->SetActorHiddenInGame(false);
	Perso->SetActorEnableCollision(true);
	Perso->bAlwaysRelevant = bToujoursVuAvant;
	Perso->GetCharacterMovement()->Velocity = FVector::ZeroVector;
	Perso->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	Voiture = nullptr;
	const bool bEtaitPassager = bPassager;
	bPassager = false;
	CacherCeQuIlPorte(false);

	// le contrôleur reprend son personnage ; la voiture, laissée sans conducteur, coupe son moteur (AHotPointVoiture::UnPossessed)
	if (PC)
	{
		PC->Possess(Perso);
		PC->SetControlRotation(FRotator(0.0, Lacet, 0.0));
		if (VueAvant.IsValid())
		{
			// la base regarde par sa propre caméra (un acteur attaché au joueur), pas par le personnage
			PC->SetViewTarget(VueAvant.Get());
		}
	}
	if (Siege)
	{
		Siege->Destroy();
		Siege = nullptr;
	}
	const bool bSaut = bVoitureLa && !bEtaitPassager && Kmh >= L.vitesse_sortie_normale_kmh;
	if (bSaut)
	{
		// au-dessus de la vitesse de la table : il saute, et perd de la santé ; la voiture continue sur sa lancée
		const FVector Lancer = FVector(VitesseVoiture.X, VitesseVoiture.Y, 0.0) * (L.saut_voiture_part_vitesse_pct / 100.0)
			+ Cote * L.saut_voiture_lateral_cm_s + FVector(0.0, 0.0, L.saut_voiture_vertical_cm_s);
		Perso->LaunchCharacter(Lancer, true, true);
		if (UHotPointSante* Sante = Perso->FindComponentByClass<UHotPointSante>())
		{
			Sante->RecevoirDegats(FMath::Max(0.f, L.sante_perdue_saut - HotPointCompetences::Bonus(Perso, TEXT("SAUT_VOITURE"))), nullptr);
		}
	}
	if (UHotPointEvenements* Evenements = UHotPointEvenements::Get(this))
	{
		Evenements->DiffuserDescendu(Perso, bVoitureLa ? V : nullptr, bSaut);
	}
	UE_LOG(LogHotPoint, Log, TEXT("TJ1 VOITURE : %s est descendu de %s a %.0f km/h%s"), *Perso->GetName(), *GetNameSafe(V), Kmh, bSaut ? TEXT(" (saut)") : TEXT(""));
	Controleur.Reset();
	VueAvant.Reset();
}

void UHotPointConduitePack::OnRep_Voiture()
{
	if (AActor* Perso = GetOwner(); Perso && !Perso->HasAuthority())
	{
		Perso->SetActorEnableCollision(Voiture == nullptr);
	}
}

void UHotPointConduitePack::CacherCeQuIlPorte(bool bCacher)
{
	AActor* Perso = GetOwner();
	if (!Perso)
	{
		return;
	}
	if (bCacher)
	{
		TArray<AActor*> Portes;
		Perso->GetAttachedActors(Portes, true, true);
		for (AActor* A : Portes)
		{
			if (A && !A->IsHidden() && !A->IsA<ACameraActor>())
			{
				A->SetActorHiddenInGame(true);
				Caches.AddUnique(A);
			}
			// ce qu'il porte garde sa propre collision : à l'intérieur de la voiture, elle la retenait sur place (mesuré le 15/11 : moteur à
			// 3 950 tr/min, 0 km/h) ; elle est coupée le temps de la conduite, puis rendue
			if (A && A->GetActorEnableCollision())
			{
				A->SetActorEnableCollision(false);
				SansCollision.AddUnique(A);
			}
		}
		return;
	}
	for (const TWeakObjectPtr<AActor>& A : Caches)
	{
		if (A.IsValid())
		{
			A->SetActorHiddenInGame(false);
		}
	}
	Caches.Reset();
	for (const TWeakObjectPtr<AActor>& A : SansCollision)
	{
		if (A.IsValid())
		{
			A->SetActorEnableCollision(true);
		}
	}
	SansCollision.Reset();
}

void UHotPointConduitePack::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	APawn* Perso = Cast<APawn>(GetOwner());
	UWorld* Monde = GetWorld();
	if (!Perso || !Monde)
	{
		return;
	}
	// essai du tricheur (HotPoint.Voiture.TricheMonter) : la demande part telle quelle, à l'image suivante (hors de la console)
	if (MonterTriche.IsValid() && Perso->IsLocallyControlled())
	{
		UE_LOG(LogHotPoint, Warning, TEXT("TJ1 VOITURE TRICHE : %s demande au serveur de monter dans %s sans verifier"), *Perso->GetName(), *MonterTriche->GetName());
		ServeurMonter(MonterTriche.Get());
		MonterTriche.Reset();
	}
	// chaque machine : ce que le joueur porte (armes attachées) est caché tant qu'il est au volant, remontré ensuite
	const bool bAuVolant = Voiture != nullptr;
	ProchainCache -= DeltaTime;
	if (bAuVolant != bAuVolantVu || (bAuVolant && ProchainCache <= 0.f))
	{
		bAuVolantVu = bAuVolant;
		ProchainCache = 0.5f;
		CacherCeQuIlPorte(bAuVolant);
	}
	Invite.Reset();
	InviteAvancee = -1.f;

	if (Perso->HasAuthority() && Voiture)
	{
		// le serveur ne laisse personne coincé : voiture détruite, joueur parti, voiture reprise par un autre contrôleur, joueur à terre
		const UHotPointSante* Sante = Perso->FindComponentByClass<UHotPointSante>();
		if (!Controleur.IsValid())
		{
			UE_LOG(LogHotPoint, Log, TEXT("TJ1 VOITURE : le joueur de %s est parti : son personnage au volant est retire"), *Perso->GetName());
			Voiture = nullptr;
			Perso->Destroy();
			return;
		}
		if (bFini)
		{
			return;
		}
		const APawn* Tenu = bPassager ? static_cast<const APawn*>(Siege) : Voiture;
		if (!IsValid(Voiture) || !IsValid(Tenu) || Tenu->GetController() != Controleur.Get() || (Sante && Sante->EstATerre()) || UHotPointATerrePack::EstNeutralise(Perso))
		{
			Descendre();
			return;
		}
	}

	// Le maintien n'est valide que tant que cette portière reste accessible.
	if (Perso->HasAuthority() && VolDebutS >= 0. && (!VolCible.IsValid() ||
		!PeutMonter(VolCible.Get(), CVarVoitureMargeReseau.GetValueOnGameThread())))
	{
		if (auto* G = UHotPointGestesVoiture::De(Perso)) G->ServeurArreter(EHotPointGesteVoiture::Forcer);
		VolCible.Reset();
		VolDebutS = -1.0;
	}
	const bool bMenu = UHotPointMenusPack::EstOuvert(Monde);
	if (Voiture)
	{
		// au volant : E fait descendre (la voiture lit E pour NOTRE personnage ; pour ce joueur c'est ce composant qui demande)
		const APlayerController* PC = Cast<APlayerController>(Voiture->GetController());
		if (PC && PC->IsLocalController())
		{
			// un appui bref peut commencer et finir dans la même image : « vient d'être pressée » compte aussi
			const bool bE = PC->IsInputKeyDown(HotPointTouches::Touche(TEXT("Agir"))) || HotPointTouches::JustePressee(PC, TEXT("Agir"));
			if (!bE)
			{
				bAttendRelache = false;
			}
			else if (!bAttendRelache && !bMenu)
			{
				bAttendRelache = true;
				ServeurDescendre();
			}
		}
		Maintien = FHotPointMaintienTouche();
		DepuisDescente = 0.f;
		return;
	}

	// à pied : le joueur local vise une voiture, l'invite s'affiche, E (tenue pour une voiture garée) demande au serveur
	APlayerController* PC = Cast<APlayerController>(Perso->GetController());
	if (!PC || !PC->IsLocalController())
	{
		return;
	}
	// La base regarde par SA caméra (un acteur attaché au joueur), pas par le personnage. Quand le contrôleur reprend le personnage
	// à la descente, le moteur remet la vue sur le personnage chez le joueur (mesuré à deux clients le 15/11) : on retient la caméra
	// de la base tant qu'il est à pied, et on la lui rend dans les 3 s qui suivent une descente.
	AActor* Vue = PC->GetViewTarget();
	DepuisDescente += DeltaTime;
	if (Vue && Vue != Perso && Vue->IsA<ACameraActor>() && Vue->IsAttachedTo(Perso))
	{
		VueLocale = Vue;
	}
	else if (Vue == Perso && VueLocale.IsValid() && DepuisDescente < 3.f)
	{
		PC->SetViewTarget(VueLocale.Get());
	}
	// 02.5 : un policier à terre est visé : E sert à prendre son gilet (UHotPointPriseGilet), pas à la voiture ; 02.7 : de même pour
	// relever un allié (UHotPointATerrePack)
	const UHotPointATerrePack* ATerre = UHotPointATerrePack::De(Perso);
	const UHotPointPriseGilet* Prise = UHotPointPriseGilet::De(Perso);
	const UHotPointMains* Mains = UHotPointMains::De(Perso);
	if ((Mains && Mains->AUneCible()) || (Prise && (Prise->AUneCible() || Prise->GetCibleEnCours())) || (ATerre && (ATerre->AUneCible() || ATerre->GetCibleReleve())))
	{
		if (bDebutVolEnvoye) ServeurDebutVol(nullptr);
		bDebutVolEnvoye = false;
		Maintien = FHotPointMaintienTouche();
		Invite.Reset();
		InviteAvancee = -1.f;
		bAttendRelache = true;
		return;
	}
	const FHotPointLigneJoueur L = LigneDuJoueur();
	ProchaineRecherche -= DeltaTime;
	if (ProchaineRecherche <= 0.f)
	{
		ProchaineRecherche = 0.1f;
		const AHotPointVoiture* Avant = Cible.Get();
		Cible.Reset();
		FVector Oeil;
		FRotator Regard;
		PC->GetPlayerViewPoint(Oeil, Regard);
		const double CosinusCone = FMath::Cos(FMath::DegreesToRadians(static_cast<double>(L.cone_interaction_deg)));
		float Mieux = TNumericLimits<float>::Max();
		for (TActorIterator<AHotPointVoiture> It(Monde); It; ++It)
		{
			if (!PeutMonter(*It, 0.f))
			{
				continue;
			}
			// devant le regard (à plat), la plus proche
			const FVector Vers = (It->GetActorLocation() - Perso->GetActorLocation()).GetSafeNormal2D();
			if (FVector::DotProduct(Vers, Regard.Vector().GetSafeNormal2D()) < CosinusCone)
			{
				continue;
			}
			const float D = DistanceALaVoiture(Perso, *It);
			if (D < Mieux)
			{
				Mieux = D;
				Cible = *It;
			}
		}
		// 27/12 : sinon, une voiture de la circulation arrêtée ou lente : on sort son conducteur
		const AHotPointVoitureCirculation* RouleAvant = CibleRoule.Get();
		CibleRoule.Reset();
		if (!Cible.IsValid())
		{
			double Pres = FMath::Square(600.0);
			for (TActorIterator<AHotPointVoitureCirculation> It(Monde); It; ++It)
			{
				const double D2 = FVector::DistSquared(It->GetActorLocation(), Perso->GetActorLocation());
				const FVector Vers = (It->GetActorLocation() - Perso->GetActorLocation()).GetSafeNormal2D();
				if (D2 < Pres && FVector::DotProduct(Vers, Regard.Vector().GetSafeNormal2D()) >= CosinusCone && PeutSortirConducteur(*It, RouleAvant == *It ? 100.f : 0.f))
				{
					Pres = D2;
					CibleRoule = *It;
				}
			}
		}
		if (RouleAvant != CibleRoule.Get())
		{
			Maintien = FHotPointMaintienTouche();
		}
		if (Avant != Cible.Get())
		{
			Maintien = FHotPointMaintienTouche();
			if (bDebutVolEnvoye) ServeurDebutVol(nullptr);
			bDebutVolEnvoye = false;
		}
	}
	const AHotPointVoiture* V = Cible.Get();
	const bool bForcer = V && V->DoitForcer(Perso);
	const bool bMaj = PC->IsInputKeyDown(HotPointTouches::Touche(TEXT("Courir")));
	// (le choix est pris à l'appui de E : Maj relâchée ensuite ne change rien)
	const bool bEnForce = bDebutVolEnvoye ? bForceLocale : bMaj;
	const float Duree = V ? V->DureeMontee(Perso, DureeDuVol(bEnForce)) : 0.f;
	// pour une voiture libre un appui suffit, même bref (commencé et fini dans la même image)
	bool bE = (PC->IsInputKeyDown(HotPointTouches::Touche(TEXT("Agir"))) || (Duree <= 0.f && HotPointTouches::JustePressee(PC, TEXT("Agir")))) && !bMenu;
	if (bAttendRelache)
	{
		bAttendRelache = bE;
		bE = false;
	}
	if (AHotPointVoitureCirculation* Roule = V ? nullptr : CibleRoule.Get())
	{
		// 27/12 : une voiture qui roule au pas ou attend au feu : le serveur la retient dès l'appui, compte le temps, puis on prend le volant
		Invite = TEXT("E (maintenir) — Sortir le conducteur");
		const float DureeSortie = HotPointCarrosserie::ReglageRue(TEXT("sortir_s"), 1.2f);
		if (bE && Maintien.Avancee(DureeSortie) <= 0.f)
		{
			ServeurSortirConducteur(Roule, false);
		}
		if (Maintien.Avancer(bE, DeltaTime, DureeSortie))
		{
			bAttendRelache = true;
			ServeurSortirConducteur(Roule, true);
		}
		InviteAvancee = bE ? Maintien.Avancee(DureeSortie) : -1.f;
		return;
	}
	if (!V)
	{
		if (bDebutVolEnvoye) ServeurDebutVol(nullptr);
		bDebutVolEnvoye = false;
		Maintien = FHotPointMaintienTouche();
		return;
	}
	Invite = bForcer ? (bEnForce ? TEXT("E (maintenir) — Casser la vitre (l'alarme sonne)") : TEXT("E (maintenir) — Crocheter la voiture\nMaj + E — Casser la vitre (vite, l'alarme sonne)"))
		: V->ALesCles(Perso) ? TEXT("E (maintenir) — Déverrouiller et monter") : TEXT("E — Monter");
	// 08.10 : le serveur compte le vol depuis l'appui (une demande par appui)
	if (!bE)
	{
		if (bDebutVolEnvoye) ServeurDebutVol(nullptr);
		bDebutVolEnvoye = false;
	}
	else if (Duree > 0.f && !bDebutVolEnvoye)
	{
		bDebutVolEnvoye = true;
		bForceLocale = bEnForce;
		ServeurDebutVol(Cible.Get(), bEnForce);
	}
	if (Maintien.Avancer(bE, DeltaTime, Duree))
	{
		bAttendRelache = true;
		bDebutVolEnvoye = false;
		ServeurMonter(Cible.Get());
	}
	InviteAvancee = (bE && Duree > 0.f) ? Maintien.Avancee(Duree) : -1.f;
}

APawn* UHotPointPackJoueur::JoueurAuVolant(const APawn* Voiture)
{
	if (!Voiture || !Voiture->IsA<AHotPointVoiture>())
	{
		return nullptr;
	}
	// au volant, son corps est attaché à la voiture sur chaque machine (UHotPointConduitePack::Monter)
	APawn* Trouve = nullptr;
	Voiture->ForEachAttachedActors([&](AActor* A)
	{
		const UHotPointConduitePack* C = UHotPointConduitePack::De(A);
		if (C && C->GetVoiture() == Voiture && !C->EstPassager()) { Trouve = Cast<APawn>(A); }
		return Trouve == nullptr;
	});
	return Trouve;
}

AActor* UHotPointPackJoueur::VoitureDe(const AActor* Acteur)
{
	const UHotPointConduitePack* C = UHotPointConduitePack::De(Acteur);
	return C ? C->GetVoiture() : nullptr;
}

float UHotPointPackJoueur::GiletDe(const AActor* Acteur)
{
	const UHotPointArmure* Armure = Acteur ? Acteur->FindComponentByClass<UHotPointArmure>() : nullptr;
	return Armure ? Armure->GetArmure() : -1.f;
}

float UHotPointPackJoueur::SanteDe(const AActor* Acteur)
{
	const UHotPointSante* Sante = Acteur ? Acteur->FindComponentByClass<UHotPointSante>() : nullptr;
	return Sante ? Sante->GetSante() : -1.f;
}

int32 UHotPointPackJoueur::EtatSanteDe(const AActor* Acteur)
{
	const UHotPointSante* Sante = Acteur ? Acteur->FindComponentByClass<UHotPointSante>() : nullptr;
	return !Sante ? -1 : (Sante->EstMort() ? 2 : (Sante->EstATerre() ? 1 : 0));
}

namespace
{
	TAutoConsoleVariable<int32> CVarFranchirVolontaire(TEXT("HotPoint.JoueurPack.FranchirVolontaire"), 0,
		TEXT("Banc d'essai : 1 = ESPACE saute toujours, et il faut la tenir (HotPoint.JoueurPack.FranchirMaintienS) pour franchir un obstacle ; 0 = franchissement automatique de la base"));
	TAutoConsoleVariable<float> CVarFranchirMaintien(TEXT("HotPoint.JoueurPack.FranchirMaintienS"), 0.2f,
		TEXT("Banc d'essai : temps pendant lequel ESPACE doit être tenue pour franchir [s]"));
}

void UHotPointJoueurPackSysteme::SuivreFranchissement(APawn* Pion, float DeltaTime)
{
	UObject* Base = const_cast<UObject*>(ComposantDeLaBase(Pion));
	const FStructProperty* P = Base ? CastField<FStructProperty>(Base->GetClass()->FindPropertyByName(TEXT("GameplayTagsContainer"))) : nullptr;
	static const FGameplayTag Interdit = FGameplayTag::RequestGameplayTag(TEXT("CharacterStates.HotPoint.FranchirInterdit"), false);
	const APlayerController* PC = Cast<APlayerController>(Pion->GetController());
	if (!P || P->Struct != FGameplayTagContainer::StaticStruct() || !Interdit.IsValid() || !PC || !PC->IsLocalController())
	{
		return;      // la base décide du franchissement chez le joueur lui-même : c'est chez lui que l'étiquette compte
	}
	FGameplayTagContainer* Etats = P->ContainerPtrToValuePtr<FGameplayTagContainer>(Base);
	float& Tenu = SautTenuS.FindOrAdd(Pion);
	const float Seuil = CVarFranchirMaintien.GetValueOnGameThread();
	const float Avant = Tenu;
	Tenu = PC->IsInputKeyDown(EKeys::SpaceBar) ? Tenu + DeltaTime : 0.f;
	const bool bVolontaire = CVarFranchirVolontaire.GetValueOnGameThread() != 0;
	const bool bInterdire = bVolontaire && Tenu < Seuil;
	if (bInterdire != Etats->HasTagExact(Interdit))
	{
		if (bInterdire)
		{
			Etats->AddTag(Interdit);
		}
		else
		{
			Etats->RemoveTag(Interdit);
		}
	}
	// la touche vient d'être tenue assez longtemps : le franchissement est demandé à la base (elle vérifie elle-même qu'il y a un obstacle)
	if (bVolontaire && Avant < Seuil && Tenu >= Seuil)
	{
		const bool bDemande = ActiverEtatDeLaBase(Base, TEXT("CharacterStates.Movement.Parkour"));
		UE_LOG(LogHotPoint, Log, TEXT("TJ1 FRANCHIR : touche tenue %.2f s : franchissement %s ; etat de la base apres : %s"), Tenu, bDemande ? TEXT("demande") : TEXT("IMPOSSIBLE a demander"),
			EtatDeLaBase(Base, TEXT("CharacterStates.Movement.Parkour")) ? TEXT("franchit") : TEXT("ne franchit pas"));
	}
}

void UHotPointJoueurPackSysteme::AccorderVie(APawn* Pion)
{
	UHotPointSante* Sante = Pion ? Pion->FindComponentByClass<UHotPointSante>() : nullptr;
	UObject* Base = Pion ? ComposantDeLaBase(Pion) : nullptr;
	if (!Sante || !Base || !Pion->HasAuthority() || VieDeLaBase(Base) < 0.0)
	{
		return;
	}
	FVieDuJoueur& V = Vies.FindOrAdd(Pion);
	if (EtatDeLaBase(Base, TEXT("CharacterStates.Global.Dead")))
	{
		// 02.2 : nous ne tuons plus la base ; si elle meurt par ses propres moyens (cas jamais vu), notre santé tombe avec elle, et c'est écrit
		if (!V.bMortVue)
		{
			UE_LOG(LogHotPoint, Error, TEXT("TJ1 VIE : MORT DE LA BASE par ses propres moyens sur %s (02.2 : ne devrait plus arriver)"), *Pion->GetName());
		}
		V.bMortVue = true;
		if (!Sante->EstATerre())
		{
			Sante->ServeurDefinirIntouchable(false, TEXT("REAPPARITION"));
			Sante->RecevoirDegats(Sante->GetSante() + 1.f, nullptr, true);
		}
		return;
	}
	if (V.bMortVue)
	{
		// la base est revenue à la vie (son bouton de réapparition) : notre santé repart au maximum, et la sienne avec
		V.bMortVue = false;
		V.bBaseAuPlusBas = false;
		Sante->ServeurRemettreDebout(Sante->GetSanteMax(), nullptr, false);
		EcrireVieDeLaBase(Base, Sante->GetSante());
		V.Regle.DernierAccord = Sante->GetSante();
		if (UHotPointArmure* Armure = Pion->FindComponentByClass<UHotPointArmure>())
		{
			// le gilet de service de la police est « remis à chaque (ré)apparition » (Equipement/HotPointArmure) : la boucle du serveur le redonne
			Armure->bDejaEquipeParServeur = false;
		}
		UE_LOG(LogHotPoint, Log, TEXT("TJ1 VIE : %s est revenu : notre sante %.0f"), *Pion->GetName(), Sante->GetSante());
		return;
	}
	if (Sante->EstATerre())
	{
		// 02.2 « une seule vie » : notre santé est à zéro, le joueur est À TERRE (agonie, UHotPointSante) ; la mort de la base (son écran,
		// son bouton « RESPAWN ») est coupée : sa vie est posée au plus bas, vivante (1), une seule fois ; notre barre affiche la nôtre (0)
		if (!V.bBaseAuPlusBas)
		{
			V.bBaseAuPlusBas = true;
			if (VieDeLaBase(Base) > 1.05)
			{
				EcrireVieDeLaBase(Base, 1.f);
			}
			UE_LOG(LogHotPoint, Log, TEXT("TJ1 VIE : notre sante de %s est a zero : A TERRE (agonie %.0f s) ; vie de la base %.1f, mort de la base coupee"),
				*Pion->GetName(), Sante->GetDelaiAgonie(), VieDeLaBase(Base));
		}
		return;
	}
	V.bBaseAuPlusBas = false;
	const float Notre = Sante->GetSante();
	const FHotPointVieCommune::FAccord A = V.Regle.Accorder(Notre, static_cast<float>(VieDeLaBase(Base)));
	if (A.DegatsANous > 0.f)
	{
		Sante->RecevoirDegats(A.DegatsANous, nullptr);
	}
	if (A.DegatsALaBase > 0.f && A.Vie > 0.f)
	{
		BlesserParLaBase(Base, FHotPointVieCommune::DegatsSansTuer(A.DegatsALaBase, static_cast<float>(VieDeLaBase(Base))));
	}
	// la vie de la base est posée sur la nôtre dès qu'elle en diffère (son armure a encaissé, elle s'est régénérée, nous avons été soignés)
	if (A.Vie > 0.f && FMath::Abs(static_cast<float>(VieDeLaBase(Base)) - A.Vie) > 0.05f)
	{
		EcrireVieDeLaBase(Base, A.Vie);
	}
}

void UHotPointJoueurPackSysteme::SurMortDuJoueur(UHotPointSante* Sante, AActor* Auteur)
{
	APawn* Pion = Sante ? Cast<APawn>(Sante->GetOwner()) : nullptr;
	if (!Pion || !Pion->HasAuthority())
	{
		return;
	}
	++NbMorts;
	// 02.9 : le corps meurt à la vue de tous (corps séparé sur chaque écran, le joueur caché jusqu'à son retour)
	if (UHotPointBlessure* Blessure = Pion->FindComponentByClass<UHotPointBlessure>())
	{
		Blessure->ServeurMourir();
	}
	PerdreUneVie(Pion, Sante->EstMortParAbandon() ? EHotPointCauseVie::Abandon : EHotPointCauseVie::Agonie, Auteur);
}

void UHotPointJoueurPackSysteme::SurArrestationConfirmee(AActor* Bandit, const TArray<AActor*>& Policiers, int32 ValeurSaisie)
{
	APawn* Pion = Cast<APawn>(Bandit);
	if (!Pion || !Pion->HasAuthority() || !UHotPointPackJoueur::EstPionDeLaBase(Pion))
	{
		return;
	}
	// 02.14 : l'arrestation confirmée (90 s menotté, ou « se rendre ») : le corps est déjà emmené (ServeurSuccomber) ; une vie perdue,
	// puis le même retour que la mort (02.9). Ce qu'il porte (02.22) attend le sac du lot 05.
	UHotPointATerrePack* ATerre = UHotPointATerrePack::De(Pion);
	const bool bRendu = ATerre && ATerre->bDernierRendu;
	if (ATerre)
	{
		ATerre->bDernierRendu = false;
	}
	++NbArrestations;
	UE_LOG(LogHotPoint, Log, TEXT("TJ1 VIE : %s ARRESTATION CONFIRMEE (%s, %d policier(s), saisie %d)"), *Pion->GetName(), bRendu ? TEXT("s'est rendu") : TEXT("90 s menotte"), Policiers.Num(), ValeurSaisie);
	PerdreUneVie(Pion, bRendu ? EHotPointCauseVie::SeRendre : EHotPointCauseVie::ArrestationConfirmee, Policiers.Num() > 0 ? Policiers[0] : nullptr, Policiers);
}

void UHotPointJoueurPackSysteme::PerdreUneVie(APawn* Pion, EHotPointCauseVie Cause, AActor* Auteur, const TArray<AActor*>& Forces)
{
	// 02.22 (04/12, règle du créateur du 15/11, 19 h 49, B4 / M1) : un VOLEUR qui perd une vie (mort, abandon, arrestation confirmée)
	// perd tout ce qu'il porte, sauf la poche sûre : munitions et chargeurs, gilet et plaques ; le sac est déjà tombé (mort : au sol 4 min)
	// ou saisi (arrestation : 100 %). Au retour (RemettreSurPied) : le kit de base. Un policier ne perd rien (son armoire, au retour).
	if (const AHotPointEtatJoueur* EtatPerte = AHotPointEtatJoueur::De(Pion); EtatPerte && EtatPerte->GetEquipe() == EHotPointEquipe::Bandit)
	{
		int32 Balles = 0;
		if (UHotPointMunitionsJoueur* Mu = UHotPointMunitionsJoueur::De(Pion))
		{
			const FHotPointMunitionsPortees Perdues = Mu->ServeurPerdre();
			for (const TPair<FName, int32>& B : Perdues.Reserve) { Balles += B.Value; }
			for (const TPair<FName, int32>& B : Perdues.Chargeurs) { Balles += B.Value; }
		}
		FName Gilet = NAME_None;
		if (UHotPointArmure* Armure = Pion->FindComponentByClass<UHotPointArmure>())
		{
			Gilet = Armure->GetGilet();
			Armure->ServeurRetirerGilet();
		}
		UE_LOG(LogHotPoint, Log, TEXT("TJ1 VIE : %s PERD CE QU'IL PORTE : %d balles, gilet %s, sac %s"), *Pion->GetName(), Balles, *Gilet.ToString(),
			*UHotPointPackJoueur::SacVuDe(Pion));
	}
	// T133 : arrêté et enfermé : la cellule le garde, les règles de vies sont prévenues par la prison (elles ne retirent pas de vie)
	if (const UHotPointArrestation* Arr = Pion->FindComponentByClass<UHotPointArrestation>(); Arr && Arr->EstEnCellule())
	{
		UE_LOG(LogHotPoint, Log, TEXT("TJ1 VIE : %s EN CELLULE (arrêté)"), *Pion->GetName());
		return;
	}
	const TCHAR* NomCause = Cause == EHotPointCauseVie::Abandon ? TEXT("abandon") : (Cause == EHotPointCauseVie::Agonie ? TEXT("agonie")
		: (Cause == EHotPointCauseVie::SeRendre ? TEXT("se rendre") : TEXT("arrestation")));
	APlayerState* PS = Pion->GetPlayerState();
	UHotPointViesPartie* ViesPartie = UHotPointViesPartie::Get(this);
	const UHotPointPartie* Partie = UHotPointPartie::Get(this);
	if (UHotPointReapparitionPartie* Reap = UHotPointReapparitionPartie::Get(this); Reap && !HReapparition.IsValid())
	{
		HReapparition = Reap->OnReapparition.AddUObject(this, &UHotPointJoueurPackSysteme::SurReapparitionPartie);
	}
	// une arrestation n'est pas une « mort » pour les règles de partie (elles la refusent) : elle leur est annoncée comme telle, avec sa
	// cause (« se rendre » ou menottes) et ses policiers. Elles écoutent aussi la prison (SurPrisonConfirmee) : si elles ont déjà compté la
	// vie, il attend son retour, et c'est compté
	const bool bArrestation = HotPointPartie::EstArrestation(Cause);
	const bool bViePerdue = PS && ViesPartie && (bArrestation
		? ViesPartie->ServeurSignalerArrestationConfirmee(PS, Forces, Cause) || ViesPartie->GetEtat(PS) == EHotPointEtatVie::AttenteRetour
		: ViesPartie->ServeurSignalerMort(PS, Cause, Auteur));
	if (bViePerdue)
	{
		// vie perdue : la réapparition est celle des règles de partie (écran de retour, point de son camp) ; OnReapparition le remet debout
		UE_LOG(LogHotPoint, Log, TEXT("TJ1 VIE : %s MORT (%s) : vie perdue (%d restantes), reapparition par les regles de partie"),
			*Pion->GetName(), NomCause, ViesPartie->GetVies(PS));
		return;
	}
	if (Partie && Partie->EstJouee())
	{
		// partie jouée, vie refusée (éliminé, hors partie) : il reste mort ; spectateur et écrans : lots 01 et 07
		UE_LOG(LogHotPoint, Log, TEXT("TJ1 VIE : %s MORT (%s) : vie refusee par les regles de partie (elimine ou hors partie), il reste a terre"), *Pion->GetName(), NomCause);
		return;
	}
	// hors partie (le lanceur d'essai) : réapparition au départ, santé pleine, après un court délai (02.9 : tous voient le corps tomber)
	const float Delai = UHotPointATerrePack::Ligne().RetourHorsPartieS;
	UE_LOG(LogHotPoint, Log, TEXT("TJ1 VIE : %s MORT (%s) : hors partie, reapparition au depart dans %.1f s"), *Pion->GetName(), NomCause, Delai);
	RetoursHorsPartie.Add(Pion, FMath::Max(0.f, Delai));
}

void UHotPointJoueurPackSysteme::SurSortieDeCellule(APawn* Detenu, bool bEvasion)
{
	if (Detenu && Detenu->HasAuthority() && UHotPointPackJoueur::EstPionDeLaBase(Detenu))
	{
		UE_LOG(LogHotPoint, Log, TEXT("TJ1 VIE : %s SORT DE CELLULE (%s)"), *Detenu->GetName(), bEvasion ? TEXT("évasion") : TEXT("peine finie"));
		RemettreSurPied(Detenu, false);
	}
}

void UHotPointJoueurPackSysteme::AvancerRetours(float DeltaTime)
{
	const UHotPointReapparitionPartie* Reap = Proteges.Num() > 0 ? UHotPointReapparitionPartie::Get(this) : nullptr;
	Proteges.RemoveAll([Reap](const TWeakObjectPtr<APawn>& P)
	{
		if (P.IsValid() && Reap && Reap->EstProtege(P->GetPlayerState())) { return false; }
		if (UHotPointSante* Sante = P.IsValid() ? P->FindComponentByClass<UHotPointSante>() : nullptr) { Sante->ServeurDefinirIntouchable(false, TEXT("REAPPARITION")); }
		return true;
	});
	TArray<TWeakObjectPtr<APawn>> Prets;
	for (TPair<TWeakObjectPtr<APawn>, float>& R : RetoursHorsPartie)
	{
		R.Value -= DeltaTime;
		if (R.Value <= 0.f || !R.Key.IsValid())
		{
			Prets.Add(R.Key);
		}
	}
	for (const TWeakObjectPtr<APawn>& P : Prets)
	{
		RetoursHorsPartie.Remove(P);
		if (P.IsValid())
		{
			RemettreSurPied(P.Get(), true);
		}
	}
}

void UHotPointJoueurPackSysteme::SurReapparitionPartie(APlayerState* Joueur, const FTransform& Point, float ProtectionS)
{
	APawn* Pion = Joueur ? Joueur->GetPawn() : nullptr;
	const UHotPointSante* Sante = Pion ? Pion->FindComponentByClass<UHotPointSante>() : nullptr;
	if (!Pion || !Pion->HasAuthority() || !Sante || !Sante->EstEnModeAgonie())
	{
		return;
	}
	// sans point de son camp sur la carte, les règles ne l'ont pas déplacé : il part du départ du mode de jeu
	RemettreSurPied(Pion, Point.Equals(FTransform::Identity));
	if (ProtectionS > 0.f)
	{
		Pion->FindComponentByClass<UHotPointSante>()->ServeurDefinirIntouchable(true, TEXT("REAPPARITION"));
		Proteges.AddUnique(Pion);
	}
}

void UHotPointJoueurPackSysteme::RemettreSurPied(APawn* Pion, bool bAuDepart)
{
	UHotPointSante* Sante = Pion ? Pion->FindComponentByClass<UHotPointSante>() : nullptr;
	if (!Sante || !Pion->HasAuthority())
	{
		return;
	}
	// 02.14 : une arrestation confirmée est finie au retour : libre, touchable, déplacement rendu
	if (UHotPointArrestation* Arr = Pion->FindComponentByClass<UHotPointArrestation>(); Arr && Arr->GetEtat() != EHotPointEtatArrestation::Libre)
	{
		Arr->ServeurLiberer();
	}
	// 02.9 : visible de nouveau, capsule rendue (le corps laissé reste sur les écrans jusqu'à la fin de son délai)
	if (UHotPointBlessure* Blessure = Pion->FindComponentByClass<UHotPointBlessure>())
	{
		Blessure->ServeurRessusciter();
	}
	if (bAuDepart)
	{
		AGameModeBase* Mode = GetWorld() ? GetWorld()->GetAuthGameMode() : nullptr;
		AController* Controleur = Pion->GetController();
		if (const AActor* Depart = (Mode && Controleur) ? Mode->FindPlayerStart(Controleur) : nullptr)
		{
			Pion->TeleportTo(Depart->GetActorLocation(), Depart->GetActorRotation(), false, true);
		}
	}
	// GD §9 bis : un voleur réanimé chez le médecin revient à 50 (Data/Reanimation.csv), les autres retours à la santé pleine
	float SanteRetour = Sante->GetSanteMax();
	if (UHotPointReanimation* Reanimation = UHotPointReanimation::Get(Pion))
	{
		if (const float S = Reanimation->ServeurPrendreSanteRetour(Pion->GetPlayerState()); S > 0.f)
		{
			SanteRetour = FMath::Min(S, SanteRetour);
		}
	}
	Sante->ServeurRemettreDebout(SanteRetour, nullptr, false);
	FVieDuJoueur& V = Vies.FindOrAdd(Pion);
	V.bBaseAuPlusBas = false;
	V.Regle.DernierAccord = Sante->GetSante();
	if (UObject* Base = ComposantDeLaBase(Pion); Base && !Cast<AHotPointJoueurFPS>(Pion))
	{
		EcrireVieDeLaBase(Base, Sante->GetSante());
	}
	if (UHotPointArmure* Armure = Pion->FindComponentByClass<UHotPointArmure>())
	{
		// le gilet de service de la police est « remis à chaque (ré)apparition » (Equipement/HotPointArmure) ; le kit et les soins du
		// sac aussi (même drapeau, boucle du serveur)
		Armure->bDejaEquipeParServeur = false;
	}
	// 02.22 : le kit de base des munitions (KitPack.csv), plein : le voleur l'a perdu, le policier retrouve son armoire complète
	if (UHotPointMunitionsJoueur* Mu = UHotPointMunitionsJoueur::De(Pion))
	{
		Mu->ServeurPerdre();
		DonnerKitDuPack(*Mu);
	}
	++NbRetours;
	UE_LOG(LogHotPoint, Log, TEXT("TJ1 VIE : %s REVIENT %s : notre sante %.0f, place (%.0f %.0f %.0f)"), *Pion->GetName(), bAuDepart ? TEXT("au depart") : TEXT("au point des regles de partie"),
		Sante->GetSante(), Pion->GetActorLocation().X, Pion->GetActorLocation().Y, Pion->GetActorLocation().Z);
}

namespace
{
	// Contrôles sans fenêtre : blesse le joueur local par la fonction de dégâts de la base (jeu seul ou serveur), pour voir ce qui
	// suit sa mort ; et décrit son état (pion, vie, états, spectateur).
	FAutoConsoleCommandWithWorldAndArgs CommandeBlesser(TEXT("HotPoint.JoueurPack.Blesser"), TEXT("Développement : retire des points de vie au joueur local par la fonction de dégâts de la base (défaut : 200)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			APlayerController* PC = Monde ? Monde->GetFirstPlayerController() : nullptr;
			ACharacter* Perso = PC ? Cast<ACharacter>(PC->GetPawn()) : nullptr;
			UObject* Base = (Perso && Perso->HasAuthority()) ? ComposantDeLaBase(Perso) : nullptr;
			if (!Base)
			{
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 BLESSER : REFUSE (pas de joueur de la base, ou pas chez le serveur)"));
				return;
			}
			const float Degats = Args.Num() > 0 ? FCString::Atof(*Args[0]) : 200.f;
			// la fonction « dégâts reçus » de la base, sur son propre composant (un tir sur soi-même par « Apply Damage Shot » est ignoré)
			const double Avant = VieDeLaBase(Base);
			const bool bAppel = AppelerFonctionDeLaBase(Base, TEXT("BPI Receive Damage Shot"), [Degats](UFunction* F, uint8* Parametres)
			{
				for (TFieldIterator<FProperty> It(F); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
				{
					const FNumericProperty* N = CastField<FNumericProperty>(*It);
					if (N && N->IsFloatingPoint() && It->GetName().StartsWith(TEXT("Damage")) && !It->HasAnyPropertyFlags(CPF_OutParm))
					{
						N->SetFloatingPointPropertyValue(N->ContainerPtrToValuePtr<void>(Parametres), Degats);
					}
				}
			});
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 BLESSER : %.0f points (%s) ; vie %.1f -> %.1f"), Degats, bAppel ? TEXT("fonction de la base appelee") : TEXT("FONCTION INTROUVABLE"), Avant, VieDeLaBase(Base));
		}));
	// Contrôles sans fenêtre : met un gilet de Data/Armure.csv au joueur local de la base (la commande HotPoint.Armure.Gilet ne connaît
	// que notre personnage) ; AUCUN pour l'enlever
	FAutoConsoleCommandWithWorldAndArgs CommandeGiletDuPack(TEXT("HotPoint.JoueurPack.Gilet"), TEXT("Développement : met un gilet (ligne de Data/Armure.csv) au joueur local de la base : GILET_CIVIL_2 [plaques] ; AUCUN pour l'enlever"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			APlayerController* PC = Monde ? Monde->GetFirstPlayerController() : nullptr;
			APawn* Pion = PC ? PC->GetPawn() : nullptr;
			UHotPointArmure* Armure = (Pion && Pion->HasAuthority()) ? Pion->FindComponentByClass<UHotPointArmure>() : nullptr;
			const FName Nom = Args.Num() > 0 ? FName(*Args[0]) : FName(TEXT("GILET_CIVIL_1"));
			bool bFait = false;
			if (Armure && Nom == FName(TEXT("AUCUN")))
			{
				Armure->ServeurRetirerGilet();
				bFait = true;
			}
			else if (Armure)
			{
				bFait = Armure->ServeurEquiperGilet(Nom, Args.Num() > 1 ? FCString::Atoi(*Args[1]) : 0);
			}
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 GILET : %s : %s ; gilet %.0f sur %.0f"), *Nom.ToString(), bFait ? TEXT("fait") : TEXT("REFUSE (pas de joueur de la base chez le serveur, ou ligne absente)"),
				Armure ? Armure->GetArmure() : -1.f, Armure ? Armure->GetArmureMax() : -1.f);
		}));
	// Contrôles sans fenêtre : retire des points à NOTRE santé du joueur local (comme le ferait une de nos armes), chez le serveur
	FAutoConsoleCommandWithWorldAndArgs CommandeBlesserSante(TEXT("HotPoint.JoueurPack.BlesserSante"), TEXT("Développement : retire des points à notre santé (UHotPointSante) du joueur local (défaut : 10)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			APlayerController* PC = Monde ? Monde->GetFirstPlayerController() : nullptr;
			APawn* Pion = PC ? PC->GetPawn() : nullptr;
			UHotPointSante* Sante = (Pion && Pion->HasAuthority()) ? Pion->FindComponentByClass<UHotPointSante>() : nullptr;
			if (!Sante)
			{
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 BLESSER SANTE : REFUSE (le joueur local ne porte pas notre sante, ou pas chez le serveur)"));
				return;
			}
			const float Avant = Sante->GetSante();
			Sante->RecevoirDegats(Args.Num() > 0 ? FCString::Atof(*Args[0]) : 10.f, nullptr);
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 BLESSER SANTE : notre sante %.1f -> %.1f"), Avant, Sante->GetSante());
		}));
	// Contrôles sans fenêtre : ce que touche le tracé de balle DE LA BASE depuis la caméra du joueur local, droit devant (même canal
	// « Projectile », tracé multiple comme le sien) : c'est ce que la base lui MONTRE (trait, impact), à comparer à ce que le serveur décide.
	FAutoConsoleCommandWithWorldAndArgs CommandeTraceDuPack(TEXT("HotPoint.JoueurPack.TraceDuPack"), TEXT("Développement : écrit au journal ce que touche le tracé de balle de la base depuis la caméra du joueur local"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			const APlayerController* PC = Monde ? Monde->GetFirstPlayerController() : nullptr;
			const APawn* Pion = PC ? PC->GetPawn() : nullptr;
			if (!Pion)
			{
				return;
			}
			FVector Oeil;
			FRotator Regard;
			PC->GetPlayerViewPoint(Oeil, Regard);
			FCollisionQueryParams Requete(SCENE_QUERY_STAT(TraceDuPack), false, Pion);
			TArray<AActor*> Portes;
			Pion->GetAttachedActors(Portes, true, true);
			Requete.AddIgnoredActors(Portes);
			TArray<FHitResult> Touches;
			Monde->LineTraceMultiByChannel(Touches, Oeil, Oeil + Regard.Vector() * 6000.0, ECC_GameTraceChannel4, Requete);
			FString Liste;
			for (const FHitResult& Touche : Touches)
			{
				Liste += FString::Printf(TEXT("%s%s (%s, %s) a %.1f m"), Liste.IsEmpty() ? TEXT("") : TEXT(" ; "), Touche.GetActor() ? *Touche.GetActor()->GetName() : TEXT("?"),
					Touche.GetComponent() ? *Touche.GetComponent()->GetName() : TEXT("?"), Touche.bBlockingHit ? TEXT("arrete") : TEXT("traverse en signalant"), Touche.Distance / 100.f);
			}
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 TRACE DU PACK : %s : %s"), *FString::Join(Args, TEXT(" ")), Liste.IsEmpty() ? TEXT("rien") : *Liste);
		}));
	FAutoConsoleCommandWithWorldAndArgs CommandeEtatJoueur(TEXT("HotPoint.JoueurPack.EtatJoueur"), TEXT("Développement : écrit au journal l'état du joueur local (pion, vie, états de la base, spectateur)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			APlayerController* PC = Monde ? Monde->GetFirstPlayerController() : nullptr;
			const APawn* Pion = PC ? PC->GetPawn() : nullptr;
			// au volant, le pion du contrôleur est la voiture : le joueur de la base est celui que son composant de conduite y rattache
			if (const AHotPointVoiture* V = Cast<AHotPointVoiture>(Pion))
			{
				for (TActorIterator<ACharacter> It(Monde); It; ++It)
				{
					const UHotPointConduitePack* C = UHotPointConduitePack::De(*It);
					if (C && C->GetVoiture() == V)
					{
						UE_LOG(LogHotPoint, Warning, TEXT("TJ1 ETAT VOITURE : %s | %s au volant de %s | %.0f km/h | moteur %s | personnage %s | %d objet(s) porte(s) visibles"), *FString::Join(Args, TEXT(" ")),
							*It->GetName(), *V->GetName(), V->GetVitesseSolKmh(), V->EstMoteurCasse() ? TEXT("casse") : TEXT("bon"), It->IsHidden() ? TEXT("cache") : TEXT("VISIBLE"),
							[&It]() { TArray<AActor*> P; It->GetAttachedActors(P, true, true); int32 N = 0; for (const AActor* A : P) { N += (A && !A->IsHidden() && !A->IsA<ACameraActor>()) ? 1 : 0; } return N; }());
						Pion = *It;
						break;
					}
				}
			}
			const UObject* Base = Pion ? ComposantDeLaBase(Pion) : nullptr;
			const AActor* Vue = PC ? PC->GetViewTarget() : nullptr;
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 ETAT JOUEUR : %s | pion %s (%s) | gilet %.1f | notre sante %.1f | vie de la base %.1f | mort %d | vue sur %s | etat du controleur %s | entrees %s | souris %s"), *FString::Join(Args, TEXT(" ")),
				Pion ? *Pion->GetName() : TEXT("AUCUN"), Pion ? *Pion->GetClass()->GetName() : TEXT("-"), UHotPointPackJoueur::GiletDe(Pion), UHotPointPackJoueur::SanteDe(Pion), VieDeLaBase(Base), EtatDeLaBase(Base, TEXT("CharacterStates.Global.Dead")) ? 1 : 0,
				Vue ? *Vue->GetName() : TEXT("rien"), PC ? *PC->GetStateName().ToString() : TEXT("-"), (PC && Pion && Pion->InputEnabled()) ? TEXT("actives") : TEXT("coupees"), (PC && PC->bShowMouseCursor) ? TEXT("visible") : TEXT("cachee"));
		}));
}

#if WITH_EDITOR
namespace
{
	// Outil d'éditeur (scripts de Tools/joueur) : la CONDITION de réplication d'une variable d'un Blueprint (« à qui le serveur l'envoie »),
	// que les outils Python de l'éditeur ne savent pas régler. Sans troisième argument : lit seulement. Le script enregistre ensuite.
	FAutoConsoleCommand CommandeConditionReplication(TEXT("HotPoint.Atelier.ConditionReplication"),
		TEXT("Éditeur : condition de réplication d'une variable de Blueprint (chemin du Blueprint, variable, condition : COND_None, COND_SkipOwner, COND_OwnerOnly…)"),
		FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args)
		{
			UBlueprint* Plan = Args.Num() >= 2 ? LoadObject<UBlueprint>(nullptr, *Args[0]) : nullptr;
			const UEnum* Conditions = StaticEnum<ELifetimeCondition>();
			if (!Plan || !Conditions)
			{
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 CONDITION : Blueprint introuvable"));
				return;
			}
			for (FBPVariableDescription& Variable : Plan->NewVariables)
			{
				if (Variable.VarName != FName(*Args[1]))
				{
					continue;
				}
				const FString Avant = Conditions->GetNameStringByValue(Variable.ReplicationCondition);
				if (Args.Num() >= 3)
				{
					const int64 Voulue = Conditions->GetValueByNameString(Args[2]);
					if (Voulue == INDEX_NONE)
					{
						UE_LOG(LogHotPoint, Warning, TEXT("TJ1 CONDITION : condition inconnue : %s"), *Args[2]);
						return;
					}
					if (Variable.ReplicationCondition != static_cast<ELifetimeCondition>(Voulue))
					{
						Variable.ReplicationCondition = static_cast<ELifetimeCondition>(Voulue);
						FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Plan);
					}
				}
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 CONDITION : %s . %s : %s -> %s"), *Plan->GetName(), *Args[1], *Avant, *Conditions->GetNameStringByValue(Variable.ReplicationCondition));
				return;
			}
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 CONDITION : variable %s introuvable dans %s"), *Args[1], *Plan->GetName());
		}));
}
#endif

UHotPointTirPack::UHotPointTirPack()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	SetIsReplicatedByDefault(true);
}

FVector UHotPointTirPack::PositionA(double TempsS) const
{
	const AActor* Proprietaire = GetOwner();
	return Historique.PositionA(TempsS, Proprietaire ? Proprietaire->GetActorLocation() : FVector::ZeroVector);
}

void UHotPointTirPack::BeginPlay()
{
	Super::BeginPlay();
	// seul le serveur suit les recharges
	SetComponentTickEnabled(GetOwner() && GetOwner()->HasAuthority());
}

void UHotPointTirPack::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const APawn* Tireur = Cast<APawn>(GetOwner());
	const UWorld* Monde = GetWorld();
	if (!Tireur || !Monde || !Tireur->HasAuthority())
	{
		return;
	}
	// où est ce joueur à chaque image du serveur (pour remonter la cible d'un tir à l'instant vu par le tireur)
	FHotPointLigneTir ReglesTir;
	Historique.Noter(Monde->GetTimeSeconds(), Tireur->GetActorLocation(), HotPointTablesJeu::TrouverTir(ReglesTir) ? ReglesTir.historique_s : 1.0);

	// avec le registre du serveur (atelier B), la recharge n'est plus « vue » : elle est demandée et exécutée par le registre
	if (UHotPointMunitionsJoueur::De(Tireur))
	{
		return;
	}
	// la recharge de la base, telle que le serveur la VOIT : l'état « Weapons.Reload » de son composant principal
	const UObject* Base = ComposantDeLaBase(Tireur);
	const bool bRecharge = EtatDeLaBase(Base, TEXT("CharacterStates.Weapons.Reload"));
	const double Maintenant = Monde->GetTimeSeconds();
	const bool bJournal = CVarJournalReseau.GetValueOnGameThread() != 0;
	if (bRecharge && ArmeEnRecharge.IsNone())
	{
		ArmeEnRecharge = LigneArmeDeLaBase(Base);
		if (!ArmeEnRecharge.IsNone())
		{
			Chargeurs.FindOrAdd(ArmeEnRecharge).CommencerRecharge(Maintenant);
			UE_CLOG(bJournal, LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : DEBUT DE RECHARGE de %s (%s) : munitions vues par le serveur : %s"), *Tireur->GetName(), *ArmeEnRecharge.ToString(), *MunitionsDeLaBase(Base));
		}
	}
	else if (!bRecharge && !ArmeEnRecharge.IsNone())
	{
		FHotPointLigneArme L;
		FHotPointChargeurTirPack& C = Chargeurs.FindOrAdd(ArmeEnRecharge);
		if (C.bEnRecharge && HotPointTablesJeu::TrouverArme(ArmeEnRecharge, L))
		{
			const double Duree = Maintenant - C.DebutRecharge;
			const int32 Avant = C.Balles;
			// même arme encore en main et état retombé trop tôt : la recharge reste en cours, jugée au prochain tir (EtatDeRechargeRetombe)
			const bool bMemeArme = LigneArmeDeLaBase(Base) == ArmeEnRecharge;
			const bool bPlein = C.EtatDeRechargeRetombe(Maintenant, L.rechargement_s, CVarTirToleranceRecharge.GetValueOnGameThread(), L.chargeur, bMemeArme);
			UE_CLOG(bJournal, LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : RECHARGE de %s (%s) vue pendant %.2f s (table %.2f s) : %s, chargeur du serveur %d -> %d"), *Tireur->GetName(),
				*ArmeEnRecharge.ToString(), Duree, L.rechargement_s, bPlein ? TEXT("ACCEPTEE") : (C.bEnRecharge ? TEXT("ETAT RETOMBE TROP TOT avec la meme arme en main, recharge gardee en cours et jugee au prochain tir") : TEXT("TROP COURTE, chargeur non rempli")), Avant, C.Balles);
			UE_CLOG(bJournal, LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : FIN DE L'ETAT DE RECHARGE de %s : munitions vues par le serveur : %s"), *Tireur->GetName(), *MunitionsDeLaBase(Base));
		}
		ArmeEnRecharge = NAME_None;
	}
}

UHotPointTirPack* UHotPointTirPack::De(const AActor* Acteur)
{
	return Acteur ? Acteur->FindComponentByClass<UHotPointTirPack>() : nullptr;
}

float UHotPointTirPack::DegatsSelonDistance(const FHotPointLigneArme& Ligne, double DistanceM)
{
	// la même règle que nos armes (Weapons/HotPointArmes.cpp, ServeurTirer)
	float Degats = Ligne.degats;
	if (Ligne.degats_baisse_apres_m > 0.f && DistanceM > Ligne.degats_baisse_apres_m && Ligne.portee_m > Ligne.degats_baisse_apres_m)
	{
		const double Part = FMath::Clamp((DistanceM - Ligne.degats_baisse_apres_m) / (Ligne.portee_m - Ligne.degats_baisse_apres_m), 0.0, 1.0);
		Degats *= 1.f - static_cast<float>(Part) * FMath::Clamp(Ligne.degats_baisse_pct, 0.f, 100.f) / 100.f;
	}
	return Degats;
}

void UHotPointTirPack::AnnoncerRecharge(FName Arme)
{
	const AActor* Proprietaire = GetOwner();
	if (!Proprietaire)
	{
		return;
	}
	if (Proprietaire->HasAuthority())
	{
		ServeurRechargeAnnoncee_Implementation(Arme);
	}
	else
	{
		ServeurRechargeAnnoncee(Arme);
	}
}

void UHotPointTirPack::ServeurRechargeAnnoncee_Implementation(FName Arme)
{
	if (Cast<AHotPointJoueurFPS>(GetOwner())) { return; }
	const APawn* Tireur = Cast<APawn>(GetOwner());
	const UWorld* Monde = GetWorld();
	FHotPointLigneArme L;
	// l'arme annoncée doit être celle que le serveur voit en main : on ne recharge pas une arme rangée
	if (!Tireur || !Monde || !Tireur->HasAuthority() || Arme.IsNone() || LigneArmeDeLaBase(ComposantDeLaBase(Tireur)) != Arme || !HotPointTablesJeu::TrouverArme(Arme, L) || L.chargeur <= 0)
	{
		return;
	}
	FHotPointChargeurTirPack& C = Chargeurs.FindOrAdd(Arme);
	const double Maintenant = Monde->GetTimeSeconds();
	const bool bDejaEnCours = C.bEnRecharge && Maintenant - C.DebutRecharge < L.rechargement_s;
	if (!bDejaEnCours)
	{
		C.CommencerRecharge(Maintenant);
	}
	UE_CLOG(CVarJournalReseau.GetValueOnGameThread() != 0, LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : RECHARGE ANNONCEE par %s (%s) : %s, chargeur du serveur %d ; munitions vues par le serveur : %s"),
		*Tireur->GetName(), *Arme.ToString(), bDejaEnCours ? TEXT("deja en cours") : TEXT("elle commence"), C.Balles, *MunitionsDeLaBase(ComposantDeLaBase(Tireur)));
}

void UHotPointTirPack::Annoncer(const FVector& Depart, const FVector& Direction)
{
	const AActor* Proprietaire = GetOwner();
	const UWorld* Monde = GetWorld();
	if (!Proprietaire || !Monde)
	{
		return;
	}
	++NbAnnonces;
	if (Proprietaire->HasAuthority())
	{
		ServeurTirer(Depart, Direction);
	}
	else
	{
		ServeurAnnoncerTir(Depart, Direction);
	}
}

void UHotPointTirPack::ServeurAnnoncerTir_Implementation(FVector_NetQuantize Depart, FVector_NetQuantizeNormal Direction)
{
	if (Cast<AHotPointJoueurFPS>(GetOwner())) { return; }
	ServeurTirer(Depart, Direction);
}

bool UHotPointTirPack::ServeurTirer(const FVector& DepartAnnonce, const FVector& DirectionAnnoncee, bool bDuModele, bool bPlombSuivant, double AttenteFileS, FName ArmeValidee)
{
	if (const auto* Agent = AHotPointEtatJoueur::De(GetOwner()); Agent && Agent->EstCivil()) { return false; }
	APawn* Tireur = Cast<APawn>(GetOwner());
	UWorld* Monde = GetWorld();
	if (!Tireur || !Monde || !Tireur->HasAuthority())
	{
		return false;
	}
	const bool bJournal = CVarJournalReseau.GetValueOnGameThread() != 0;
	const auto Refuser = [this, Tireur, bJournal](const FString& Raison)
	{
		++NbRefus;
		UE_CLOG(bJournal, LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : TIR de %s REFUSE : %s"), *Tireur->GetName(), *Raison);
		UE_CLOG(!bJournal, LogHotPoint, Verbose, TEXT("Tir de la base de %s refusé : %s"), *Tireur->GetName(), *Raison);
		return false;
	};
	// T01 étape 4 (01.12) : pendant la mise en place, personne ne tire (le serveur refuse ; fiche 01 « Mise en place »)
	if (const UHotPointPartie* Partie = UHotPointPartie::Get(this); Partie && Partie->GetMoment() == EHotPointMomentPartie::MiseEnPlace)
	{
		return Refuser(TEXT("mise en place (partie pas encore commencée)"));
	}

	// le tireur : vivant, une arme à feu en main CHEZ LE SERVEUR
	AHotPointJoueurFPS* FPS = Cast<AHotPointJoueurFPS>(Tireur);
	if (FPS && (!bDuModele || !FPS->PeutUtiliserFPS() || !UHotPointMunitionsJoueur::De(FPS)))
	{
		return Refuser(TEXT("action FPS indisponible"));
	}
	UObject* Base = ComposantDeLaBase(Tireur);
	if (!Base || EtatDeLaBase(Base, TEXT("CharacterStates.Global.Dead")))
	{
		return Refuser(TEXT("tireur mort, ou sans le composant de la base"));
	}
	// 02.2 : à terre (agonie) ou mort, notre santé ne tire pas (arbre B3 : « ni tir, ni soin, ni objet »)
	if (UHotPointATerrePack::EstNeutralise(Tireur))
	{
		return Refuser(TEXT("tireur a terre ou menotte"));
	}
	const FName NomArme = bDuModele ? ArmeValidee : LigneArmeDeLaBase(Base);
	FHotPointLigneArme L;
	if (NomArme.IsNone() || !HotPointTablesJeu::TrouverArme(NomArme, L) || L.chargeur <= 0)
	{
		return Refuser(TEXT("pas d'arme a feu en main chez le serveur"));
	}
	const FVector Visee = DirectionAnnoncee.GetSafeNormal();
	if (Visee.IsNearlyZero())
	{
		return Refuser(TEXT("direction nulle"));
	}

	// la direction annoncée doit rester proche du regard que le serveur connaît de ce joueur
	const double Ecart = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Visee, Tireur->GetBaseAimRotation().Vector()), -1.0, 1.0)));
	// (un tir du modèle d'arme : il a déjà borné la visée à 5°, et la dispersion d'une course peut dépasser 30°)
	if (!bDuModele && Ecart > CVarTirAngleMax.GetValueOnGameThread())
	{
		return Refuser(FString::Printf(TEXT("direction a %.0f deg du regard connu du serveur"), Ecart));
	}

	// la cadence de l'arme, à l'heure du serveur (l'instant que le joueur estimerait n'est pas fiable : mesuré à plus de 0,5 s d'écart)
	FHotPointLigneTir Tir;
	const bool bTir = HotPointTablesJeu::TrouverTir(Tir);
	const double Maintenant = Monde->GetTimeSeconds();
	if (NomArme != DerniereArme)
	{
		Cadence = FHotPointCadenceTirPack();
		DerniereArme = NomArme;
	}
	const double Intervalle = Maintenant - Cadence.Dernier;
	// (un tir du modèle sorti de la file de tirs : la file l'a déjà mis à son tour, à la cadence de l'arme ; le seau ne le juge plus)
	const UHotPointTirModele* ModeleDuTireur = bDuModele ? UHotPointTirModele::De(Tireur) : nullptr;
	const bool bParLaFile = ModeleDuTireur && ModeleDuTireur->GetFileDeTirs();
	// (les plombs suivants d'un même tir du modèle ne recomptent ni la cadence ni une balle)
	if (!bPlombSuivant && !bParLaFile && !Cadence.Accepter(Maintenant, L.cadence_par_s, CVarTirMargeCadence.GetValueOnGameThread(),
		FHotPointCadenceTirPack::Capacite(CVarTirGroupe.GetValueOnGameThread(), CVarTirGroupeS.GetValueOnGameThread(), L.cadence_par_s)))
	{
		return Refuser(FString::Printf(TEXT("cadence : %.3f s apres le tir precedent, %s en permet %.1f par seconde"), Intervalle, *NomArme.ToString(), L.cadence_par_s));
	}

	// les munitions, selon le registre du serveur (atelier B) : une balle de moins, refusé chargeur vide ou recharge pas finie
	FHotPointChargeurTirPack& Chargeur = Chargeurs.FindOrAdd(NomArme);
	if (UHotPointMunitionsJoueur* Mu = UHotPointMunitionsJoueur::De(Tireur))
	{
		EHotPointRefusMunitions RaisonMu = EHotPointRefusMunitions::Aucun;
		if (!bPlombSuivant && !Mu->ServeurTirer(NomArme, &RaisonMu))
		{
			return Refuser(FString::Printf(TEXT("munitions refusees par le registre du serveur (%s, raison %d : %s), chargeur %d, reserve %d"), *NomArme.ToString(), static_cast<int32>(RaisonMu),
				RaisonMu == EHotPointRefusMunitions::ChargeurVide ? TEXT("chargeur vide") : (RaisonMu == EHotPointRefusMunitions::EnRecharge ? TEXT("recharge en cours") : TEXT("autre")),
				Mu->GetRegistre().GetChargeur(NomArme), Mu->GetRegistre().GetReserve(L.calibre)));
		}
	}
	// les munitions, selon le compte du SERVEUR : pas de tir pendant une recharge qu'il n'a pas vue durer assez, ni chargeur vide
	else if (!bPlombSuivant && Chargeur.bEnRecharge && !Chargeur.TerminerSiAssezLongue(Maintenant, L.rechargement_s, CVarTirToleranceRecharge.GetValueOnGameThread(), L.chargeur)
		// (recharge gardée en cours après un état retombé, et il reste des balles d'avant : le joueur l'a abandonnée, son tir est jugé)
		&& !(ArmeEnRecharge.IsNone() && Chargeur.AbandonnerRechargeSiBalles()))
	{
		return Refuser(FString::Printf(TEXT("recharge en cours chez le serveur : %.2f s sur %.2f (%s)"), Maintenant - Chargeur.DebutRecharge, L.rechargement_s, *NomArme.ToString()));
	}
	else if (!bPlombSuivant && !Chargeur.Tirer(L.chargeur))
	{
		return Refuser(FString::Printf(TEXT("chargeur vide chez le serveur (%s, %d balles) : il faut recharger"), *NomArme.ToString(), L.chargeur));
	}

	// l'œil : celui du joueur s'il est près de la tête connue du serveur, sinon la tête (jamais un refus)
	const FVector Tete = UHotPointArmes::PointDeTir(Tireur);
	const FVector Oeil = FVector::Dist(DepartAnnonce, Tete) <= (bTir ? Tir.oeil_tolerance_cm : 300.f) ? FVector(DepartAnnonce) : Tete;
	const double Portee = L.portee_m * 100.0;
	const double RayonBalle = bTir ? Tir.balle_rayon_cm : 5.0;
	const double MargeMur = HotPointArmesDonnees::Reglages().tir_mur_marge_cm;

	// le retard : le tireur voyait les autres là où ils étaient il y a « son retard aller-retour » (mesuré par le moteur chez le
	// serveur : rien ne vient du joueur), plus le délai d'affichage de la table ; plafonné (Data/Tir.csv, rembobinage_max_s)
	const APlayerState* EtatTireur = Tireur->GetPlayerState();
	const double RetardS = EtatTireur ? EtatTireur->GetPingInMilliseconds() / 1000.0 : 0.0;
	// (un tir sorti de la file de tirs : son attente en file, mesurée par le serveur, s'ajoute ; même plafond)
	const double Recul = CVarTirRembobinage.GetValueOnGameThread() != 0
		? FHotPointHistoriquePositions::Recul(RetardS + FMath::Max(0.0, AttenteFileS), bTir ? Tir.vue_delai_s : 0.0, bTir ? Tir.rembobinage_max_s : 0.5) : 0.0;
	const double InstantVu = Maintenant - Recul;

	// les personnages sont traités à part (capsules) : on les retire du tracé du monde, avec ce qu'ils portent (armes de la base)
	FCollisionQueryParams Requete(SCENE_QUERY_STAT(TirDeLaBase), false, Tireur);
	Requete.bReturnPhysicalMaterial = true;
	TArray<ACharacter*> Cibles;
	TArray<AActor*> Portes;
	for (TActorIterator<ACharacter> It(Monde); It; ++It)
	{
		ACharacter* Cible = *It;
		Requete.AddIgnoredActor(Cible);
		Cible->GetAttachedActors(Portes, true, true);
		Requete.AddIgnoredActors(Portes);
		if (Cible == Tireur || Cible->IsHidden() || Cible->GetAttachParentActor() || !Cible->GetCapsuleComponent())
		{
			continue;
		}
		// un personnage à terre (notre santé) ou mort (la base) ne reçoit plus de balles
		const UHotPointSante* SanteCible = Cible->FindComponentByClass<UHotPointSante>();
		if ((SanteCible && SanteCible->EstATerre()) || EtatDeLaBase(ComposantDeLaBase(Cible), TEXT("CharacterStates.Global.Dead")))
		{
			continue;
		}
		Cibles.Add(Cible);
	}

	// 27/12 : ceux qui sont assis dans une voiture, touchés par ses vitres
	TArray<FHotPointBalle::FAssis> Assis;
	FHotPointBalle::ListerAssis(*Monde, Tireur, Assis);

	struct FObstacle
	{
		ACharacter* Victime = nullptr;
		bool bMonde = false;
		/** 02.17 : la balle passe par la sphère de tête de la victime (Weapons/HotPointTete) */
		bool bTete = false;
		FHitResult Monde;
		FVector Point = FVector::ZeroVector;
		double Distance = 0.0;
	};
	// le premier obstacle du segment A → B : le monde (un mur arrête la balle) ou une capsule ; le plus proche l'emporte
	const auto PremierObstacle = [&](const FVector& A, const FVector& B)
	{
		FObstacle R;
		const FVector Dir = (B - A).GetSafeNormal();
		R.Point = B;
		R.Distance = FVector::Dist(A, B);
		FHitResult ToucheMonde;
		if (FHotPointBalle::Trace(*Monde, A, B, Requete, ToucheMonde))
		{
			R.bMonde = true;
			R.Monde = ToucheMonde;
			R.Point = ToucheMonde.ImpactPoint;
			R.Distance = ToucheMonde.Distance;
		}
		for (ACharacter* Cible : Cibles)
		{
			const UCapsuleComponent* Capsule = Cible->GetCapsuleComponent();
			// la cible là où le tireur la voyait : un joueur de la base (notre historique), un de nos personnages (le sien), sinon ici
			const UHotPointTirPack* TirCible = UHotPointTirPack::De(Cible);
			const UHotPointArmes* ArmesCible = TirCible ? nullptr : UHotPointArmes::De(Cible);
			const FVector Centre = Recul <= 0.0 ? Cible->GetActorLocation() : (TirCible ? TirCible->PositionA(InstantVu) : (ArmesCible ? ArmesCible->PositionA(InstantVu) : Cible->GetActorLocation()));
			const double Rayon = Capsule->GetScaledCapsuleRadius();
			const double DemiAxe = FMath::Max(0.0, Capsule->GetScaledCapsuleHalfHeight() - Rayon);
			FVector SurBalle, SurAxe;
			FMath::SegmentDistToSegmentSafe(A, B, Centre - FVector(0.0, 0.0, DemiAxe), Centre + FVector(0.0, 0.0, DemiAxe), SurBalle, SurAxe);
			if (FVector::Dist(SurBalle, SurAxe) > Rayon + RayonBalle)
			{
				continue;
			}
			const double Distance = FVector::DotProduct(SurBalle - A, Dir);
			if (Distance >= 0.0 && Distance < R.Distance)
			{
				R.Victime = Cible;
				R.bMonde = false;
				R.Point = SurBalle;
				R.Distance = Distance;
				R.bTete = FHotPointTete::Touche(A, B, Centre, Capsule->GetScaledCapsuleHalfHeight(), RayonBalle);
			}
		}
		for (const FHotPointBalle::FAssis& Qui : Assis)
		{
			// leur voiture là où le tireur la voyait (la place d'un assis est celle de sa voiture, dans le même historique)
			const UHotPointTirPack* TirCible = UHotPointTirPack::De(Qui.Perso);
			const UHotPointArmes* ArmesCible = TirCible ? nullptr : UHotPointArmes::De(Qui.Perso);
			const FVector Avant = Recul <= 0.0 ? FVector::ZeroVector
				: (TirCible ? TirCible->PositionA(InstantVu) : (ArmesCible ? ArmesCible->PositionA(InstantVu) : Qui.Perso->GetActorLocation())) - Qui.Perso->GetActorLocation();
			double Distance = 0.0;
			FVector Point;
			bool bTete = false;
			if (FHotPointBalle::ToucheAssis(Qui, Avant, A, B, RayonBalle, Distance, Point, bTete) && Distance < R.Distance)
			{
				R.Victime = Qui.Perso;
				R.bMonde = false;
				R.Point = Point;
				R.Distance = Distance;
				R.bTete = bTete;
			}
		}
		return R;
	};

	// (1) la caméra : ce que montre la mire, compté à partir du plan de la tête ; (2) l'arme : un mur entre la tête et ce point arrête la balle
	const FVector Debut = UHotPointArmes::DebutRayon(Oeil, Visee, Tete);
	FObstacle Impact = PremierObstacle(Debut, Debut + Visee * Portee);
	if (FVector::DistSquared(Debut, Tete) > FMath::Square(5.0))
	{
		const FObstacle DepuisTete = PremierObstacle(Tete, Impact.Point);
		const bool bAutre = DepuisTete.bMonde || (DepuisTete.Victime && DepuisTete.Victime != Impact.Victime);
		if (bAutre && DepuisTete.Distance < FVector::Dist(Tete, Impact.Point) - MargeMur)
		{
			Impact = DepuisTete;
		}
	}

	// 27/12 : les vitres que la balle a traversées cassent ; la victime assise : sa voiture et la police le savent
	{
		FHotPointBalle::FVitres Vitres;
		FHitResult Bout;
		FHotPointBalle::Trace(*Monde, Tete, Impact.Point, Requete, Bout, &Vitres);
		FHotPointBalle::CasserVitres(Vitres, Tete, Impact.Point, Tireur, L.degats_vehicule_pct);
		FHotPointBalle::SignalerAssisTouche(Impact.Victime, Tireur);
	}

	++NbTirs;
	DernierImpact = Impact.Point;
	float Degats = 0.f;
	bool bMisATerre = false;
	FString Resultat = TEXT("rien touche");
	// T31 : la force a ses règles : un coup injustifié part quand même, mais il coûte (jamais un tir refusé)
	if (Impact.Victime)
	{
		if (UHotPointProcedure* Procedure = UHotPointProcedure::De(Tireur)) { Procedure->ServeurJugerTir(Impact.Victime); }
	}
	// 03.21 (R13) : la balle d'un policier ne blesse ni un civil ni un voleur non recherché : touché, mais aucun dégât ni marque
	if (Impact.Victime && UHotPointArmes::BalleDePoliceSansEffet(Tireur, Impact.Victime))
	{
		Resultat = FString::Printf(TEXT("balle de police sans effet sur %s (non recherche ou civil)"), *Impact.Victime->GetName());
	}
	else if (Impact.Victime)
	{
		const double DistanceM = FVector::Dist(Tete, Impact.Point) / 100.0;
		Degats = DegatsSelonDistance(L, DistanceM) * HotPointMods::DuPersonnage(Tireur, NomArme).Degats;
		// 02.17 : la tête (×1,25, précision ×1,5, pompe ×1 : Data/TirTete.csv), jugée par le serveur seul sur la capsule rembobinée
		const float MultTete = Impact.bTete ? FHotPointTete::Multiplicateur(NomArme) : 1.f;
		Degats *= MultTete;
		if (UHotPointBlessure* Blessure = Impact.Victime->FindComponentByClass<UHotPointBlessure>())
			Blessure->ServeurImpact(Visee, Degats * 2.f, Impact.bTete);
		++NbTouches;
		FHitResult Coup(Impact.Victime, Impact.Victime->GetCapsuleComponent(), Impact.Point, -Visee);
		Coup.bBlockingHit = true;
		Coup.TraceStart = Tete;
		Coup.TraceEnd = Impact.Point;
		Coup.Distance = static_cast<float>(DistanceM * 100.0);
		UObject* BaseVictime = ComposantDeLaBase(Impact.Victime);
		const double VieAvant = VieDeLaBase(BaseVictime);
		if (UHotPointSante* Sante = Impact.Victime->FindComponentByClass<UHotPointSante>())
		{
			const float SanteAvant = Sante->GetSante();
			const bool bDejaATerre = Sante->EstATerre() || SanteAvant <= 0.f;
			Sante->RecevoirDegats(Degats, Tireur);
			bMisATerre = !bDejaATerre && (Sante->EstATerre() || Sante->GetSante() <= 0.f);
			const float Perdu = SanteAvant - Sante->GetSante();
			Resultat = FString::Printf(TEXT("touche %s a %.1f m, %.1f de degats a notre sante (%.1f -> %.1f)"), *Impact.Victime->GetName(), DistanceM, Degats, SanteAvant, Sante->GetSante());
			// un joueur de la base : sa propre fonction de dégâts joue la réaction au coup réel (point d'impact, marqueur de touche chez le
			// tireur, mort) avec les points que NOTRE santé vient de perdre ; la règle « une seule vie » ne les compte pas deux fois
			// 02.2 : jamais de quoi tuer la base (sa mort est coupée : la balle qui nous met à terre lui laisse 1 point)
			const float PourLaBase = FHotPointVieCommune::DegatsSansTuer(Perdu, static_cast<float>(VieAvant));
			if (BaseVictime && !Cast<AHotPointJoueurFPS>(BaseVictime) && PourLaBase > 0.f)
			{
				DegatsParLaBase(Base, PourLaBase, Coup);
			}
		}
		else if (BaseVictime && DegatsParLaBase(Base, Degats, Coup))
		{
			Resultat = FString::Printf(TEXT("touche %s a %.1f m, %.1f de degats ; vie de la base %.1f -> %.1f"), *Impact.Victime->GetName(), DistanceM, Degats, VieAvant, VieDeLaBase(BaseVictime));
		}
		else if (Impact.Victime->GetClass()->ImplementsInterface(UHotPointCibleBalle::StaticClass()))
		{
			Cast<IHotPointCibleBalle>(Impact.Victime)->RecevoirBalle(Degats, Tireur, Coup);
			Resultat = FString::Printf(TEXT("touche %s a %.1f m (personnage sans sante), %.1f"), *Impact.Victime->GetName(), DistanceM, Degats);
		}
	}
	else if (AHotPointVoitureCirculation* Roule = Impact.bMonde && Impact.Monde.Item == FHotPointBalle::Chauffeur ? Cast<AHotPointVoitureCirculation>(Impact.Monde.GetActor()) : nullptr)
	{
		// 27/12 : le conducteur d'une voiture de la circulation, par la vitre
		const double DistanceM = FVector::Dist(Tete, Impact.Point) / 100.0;
		UHotPointCirculationSousSysteme* Circulation = UHotPointCirculationSousSysteme::Get(this);
		if (Circulation && !UHotPointArmes::BalleDePoliceSansEffet(Tireur, Roule))
		{
			Degats = DegatsSelonDistance(L, DistanceM) * HotPointMods::DuPersonnage(Tireur, NomArme).Degats;
			++NbTouches;
			Circulation->ServeurVider(Roule, Tireur, Degats);
		}
		Resultat = FString::Printf(TEXT("touche le conducteur d'une voiture a %.1f m, %.1f"), DistanceM, Degats);
	}
	else if (Impact.bMonde)
	{
		AActor* Acteur = Impact.Monde.GetActor();
		const bool bCible = Acteur && Acteur->GetClass()->ImplementsInterface(UHotPointCibleBalle::StaticClass()) && L.degats_vehicule_pct > 0.f;
		if (bCible)
		{
			Cast<IHotPointCibleBalle>(Acteur)->RecevoirBalle(L.degats_vehicule_pct, Tireur, Impact.Monde);
		}
		Resultat = FString::Printf(TEXT("le decor arrete la balle a %.1f m (%s%s)"), FVector::Dist(Tete, Impact.Monde.ImpactPoint) / 100.0, Acteur ? *Acteur->GetName() : TEXT("?"),
			bCible ? TEXT(", qui recoit la balle") : TEXT(""));
	}
	if (Impact.Victime && Impact.bTete)
	{
		Resultat += FString::Printf(TEXT(" ; TETE x%.2f"), FHotPointTete::Multiplicateur(NomArme));
	}
	// 02/12 : la marque de touche du tireur vient du serveur (blanche au corps, rouge à la tête) : jamais une marque pour un tir refusé
	if (FPS && !bPlombSuivant) { FPS->ConfirmerCoupFPS(NomArme); }
	if (Degats > 0.f)
	{
		ClientMarqueTouche(Impact.bTete, bMisATerre);
		// fiche 02 (m) : le joueur touché apprend d'où vient la balle (arc rouge, sursaut) ; jamais pour un PNJ (aucun écran)
		const APawn* PionTouche = Cast<APawn>(Impact.Victime);
		if (UHotPointTirPack* TirTouche = PionTouche && PionTouche->IsPlayerControlled() ? UHotPointTirPack::De(PionTouche) : nullptr)
		{
			TirTouche->ClientTouchePar(Tete, uint8(FMath::Clamp(FMath::RoundToInt(Degats), 1, 255)));
		}
	}
	UE_CLOG(bJournal, LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : TIR de %s (%s) ACCEPTE : %s ; regard a %.1f deg, oeil annonce a %.0f cm de la tete, retard %.0f ms, cibles remontees de %.0f ms, chargeur du serveur %d"),
		*Tireur->GetName(), *NomArme.ToString(), *Resultat, Ecart, FVector::Dist(DepartAnnonce, Tete), RetardS * 1000.0, Recul * 1000.0,
		UHotPointMunitionsJoueur::De(Tireur) ? UHotPointMunitionsJoueur::De(Tireur)->GetRegistre().GetChargeur(NomArme) : Chargeur.Balles);
	UE_CLOG(!bJournal, LogHotPoint, Verbose, TEXT("Tir de la base de %s (%s) : %s"), *Tireur->GetName(), *NomArme.ToString(), *Resultat);
	return true;
}

void UHotPointTirPack::ClientMarqueTouche_Implementation(bool bTete, bool bATerre)
{
	++NbMarques;
	bDerniereMarqueTete = bTete;
	bDerniereMarqueATerre = bATerre;
	UE_LOG(LogHotPoint, Log, TEXT("TJ1 MARQUE de touche recue du serveur : %s%s (n %d)"), bTete ? TEXT("TETE") : TEXT("corps"), bATerre ? TEXT(", A TERRE") : TEXT(""), NbMarques);
}

void UHotPointTirPack::ClientTouchePar_Implementation(FVector_NetQuantize Origine, uint8 ForceCoup)
{
	++NbCoupsRecus;
	OrigineDernierCoup = Origine;
	if (AHotPointJoueurFPS* FPS = Cast<AHotPointJoueurFPS>(GetOwner()))
	{
		FPS->SursautFPS(Origine, float(ForceCoup));
	}
	UE_LOG(LogHotPoint, Log, TEXT("TJ1 TOUCHE PAR une balle venant de %s (n %d)"), *Origine.ToCompactString(), NbCoupsRecus);
}

bool UHotPointPackJoueur::TirParLeModele(const APawn* Pion)
{
	const UHotPointTirModele* Modele = Pion ? UHotPointTirModele::De(Pion) : nullptr;
	if (Modele)
	{
		AssurerCrochetsDuTireur();      // posés seulement quand un joueur de la base porte le modèle (jamais dans un monde d'essai sans lui)
	}
	return Modele && (Cast<AHotPointJoueurFPS>(Pion) || CVarTirModele.GetValueOnGameThread() != 0) && Modele->GetSel() != 0 && Modele->Tireur() != nullptr;
}

void UHotPointPackJoueur::BasculerTirModele()
{
	const int32 Nouveau = CVarTirModele.GetValueOnGameThread() != 0 ? 0 : 1;
	CVarTirModele.AsVariable()->Set(Nouveau, ECVF_SetByConsole);
	UE_LOG(LogHotPoint, Warning, TEXT("TJ1 TIR : interrupteur du modele d'arme a %d (%s)"), Nouveau, Nouveau ? TEXT("nouveau tir, avec dispersion") : TEXT("ancien tir"));
}

FString UHotPointPackJoueur::TexteTirModele(const APawn* Pion)
{
	if (!Pion || Cast<AHotPointJoueurFPS>(Pion) || !UHotPointTirModele::De(Pion))
	{
		return FString();
	}
	return CVarTirModele.GetValueOnGameThread() != 0 ? TEXT("NOUVEAU, AVEC DISPERSION") : TEXT("ANCIEN");
}

bool UHotPointPackJoueur::ReticuleDuModele(const APawn* Pion, float& Deg)
{
	if (!TirParLeModele(Pion))
	{
		return false;
	}
	AssurerCrochetsDuTireur();
	Deg = UHotPointTirModele::De(Pion)->ReticuleDeg();
	return true;
}

void UHotPointPackJoueur::JournaliserTir(APawn* Pion, const FHotPointResultatTir& Resultat, const FVector& DirectionInitiale)
{
	if (!Pion || CVarJournalReseau.GetValueOnGameThread() == 0) { return; }
	UHotPointTireurPersonnage* Tireur = Pion->FindComponentByClass<UHotPointTireurPersonnage>();
	UHotPointTirModele* Modele = UHotPointTirModele::De(Pion);
	const FName Arme = LigneArmeDeLaBase(ComposantDeLaBase(Pion));
	if (Tireur && Modele && Resultat.Directions.Num() > 0)
	{
		const FVector Trait = FVector(Resultat.Directions[0]).GetSafeNormal();
		const APlayerController* PC = Cast<APlayerController>(Pion->GetController());
		const FVector Regard = Tireur->DonnerVisee().GetSafeNormal();
		const FVector Camera = (PC && PC->PlayerCameraManager) ? PC->PlayerCameraManager->GetCameraRotation().Vector() : Regard;
		const auto Angle = [](const FVector& A, const FVector& B) { return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(A, B), -1.0, 1.0))); };
		const FHotPointEtatTireur Etat = Tireur->DonnerEtatTireur();
		UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU joueur : TIR MODELE n %u de %s (%s) : allure %d, visee %d, dispersion %.3f deg, trait a %.3f deg du regard, direction (%.6f %.6f %.6f), ")
			TEXT("camera a %.3f deg du regard, entree a %.3f deg du regard, recul (%.3f %.3f), heure %.3f"),
			Resultat.Numero, *Pion->GetName(), *Arme.ToString(), static_cast<int32>(Etat.Allure), Etat.bVisee ? 1 : 0, Resultat.DispersionDeg, Angle(Trait, Regard), Trait.X, Trait.Y, Trait.Z,
			Angle(Camera, Regard), Angle(DirectionInitiale.GetSafeNormal(), Regard), Resultat.Recul.Pitch, Resultat.Recul.Yaw, Modele->HeureCommune());
	}
}

void UHotPointPackJoueur::TirerDuPack(const UActorComponent* Composant, FVector Depart, FVector Fin, FVector& FinCorrigee)
{
	FinCorrigee = Fin;
	APawn* Pion = Composant ? Cast<APawn>(Composant->GetOwner()) : nullptr;
	// seul le joueur qui tient ce personnage tire (la base trace ses balles chez lui) ; ni une IA, ni la copie vue par les autres
	if (!Pion || !Pion->IsPlayerControlled() || !Pion->IsLocallyControlled() || !EstPionDeLaBase(Pion))
	{
		return;
	}
	const bool bJournal = CVarJournalReseau.GetValueOnGameThread() != 0;
	UHotPointTirModele* Modele = TirParLeModele(Pion) ? UHotPointTirModele::De(Pion) : nullptr;
	if (Modele)
	{
		AssurerCrochetsDuTireur();
		UHotPointTireurPersonnage* Tireur = Pion->FindComponentByClass<UHotPointTireurPersonnage>();
		if (Tireur)
		{
			Tireur->Suivre();      // l'allure et la visée de CET instant
		}
		FHotPointResultatTir Resultat;
		EHotPointRefusTir Raison = EHotPointRefusTir::Aucun;
		if (Modele->TirerLocal(Resultat, &Raison) && Resultat.Directions.Num() > 0)
		{
			// la base trace et dessine dans la direction du modèle : même départ, même longueur, sa propre précision remplacée
			const FVector Trait = FVector(Resultat.Directions[0]).GetSafeNormal();
			FinCorrigee = Depart + Trait * FVector::Dist(Depart, Fin);
			JournaliserTir(Pion, Resultat, Fin - Depart);
			return;
		}
		// le modèle ne tire pas (sel pas encore reçu, cadence au-delà de sa marge...) : jamais de balle sans jugement du serveur,
		// ce tir part donc par l'ancienne annonce, avec la direction de la base
		UE_CLOG(bJournal, LogHotPoint, Warning, TEXT("TJ1 RESEAU joueur : TIR MODELE REFUSE CHEZ LE JOUEUR (raison %d) : ce tir part par l'ancienne annonce"), static_cast<int32>(Raison));
	}
	AnnoncerTirDuPack(Composant, Depart, Fin);
}

void UHotPointTirPack::ServeurTirerDuModele(const FVector& Oeil, const FHotPointResultatTir& Resultat)
{
	const UHotPointTirModele* Modele = UHotPointTirModele::De(GetOwner());
	for (int32 I = 0; I < Resultat.Directions.Num(); ++I)
	{
		// les plombs suivants ne recomptent ni la cadence ni une balle
		const bool bAccepte = ServeurTirer(Oeil, FVector(Resultat.Directions[I]), true, I > 0, Resultat.AttenteFileS, Resultat.ArmeValidee);
		NbTirsDuModele += (I == 0 && bAccepte) ? 1 : 0;
		const FVector D = FVector(Resultat.Directions[I]).GetSafeNormal();
		UE_CLOG(CVarJournalReseau.GetValueOnGameThread() != 0, LogHotPoint, Warning,
			TEXT("TJ1 RESEAU serveur : TIR MODELE n %u de %s : %s, dispersion %.3f deg, direction (%.6f %.6f %.6f), impact (%.1f %.1f %.1f) a %.1f cm de l'oeil ; modele : %d acceptes, %d refus, %d traits corriges, %d etats corriges, %d heures corrigees, %d oeils corriges ; attente en file %.3f s"),
			Resultat.Numero, *GetNameSafe(GetOwner()), bAccepte ? TEXT("JUGE") : TEXT("REFUSE par le tir de la base"), Resultat.DispersionDeg, D.X, D.Y, D.Z,
			DernierImpact.X, DernierImpact.Y, DernierImpact.Z, FVector::Dist(Oeil, DernierImpact),
			Modele ? Modele->GetNbAcceptes() : -1, Modele ? Modele->GetNbRefus() : -1, Modele ? Modele->GetNbTraitsCorriges() : -1, Modele ? Modele->GetNbEtatsCorriges() : -1, Modele ? Modele->GetNbHeuresCorrigees() : -1, Modele ? Modele->GetNbOeilsCorriges() : -1, Resultat.AttenteFileS);
	}
}

void UHotPointPackJoueur::EchoArmesEnvoye(const UActorComponent* Composant)
{
	const APawn* Pion = Composant ? Cast<APawn>(Composant->GetOwner()) : nullptr;
	UWorld* Monde = Pion ? Pion->GetWorld() : nullptr;
	UHotPointJoueurPackSysteme* Systeme = Monde ? Monde->GetSubsystem<UHotPointJoueurPackSysteme>() : nullptr;
	if (Systeme && Pion->IsLocallyControlled() && !Pion->HasAuthority())
	{
		Systeme->EchosArmes.FindOrAdd(Composant).Envoyer(Monde->GetRealTimeSeconds());
	}
}

void UHotPointPackJoueur::EchoArmesRecu(const UActorComponent* Composant, EHotPointEchoArmes& Suite)
{
	Suite = EHotPointEchoArmes::Appliquer;
	const APawn* Pion = Composant ? Cast<APawn>(Composant->GetOwner()) : nullptr;
	UWorld* Monde = Pion ? Pion->GetWorld() : nullptr;
	UHotPointJoueurPackSysteme* Systeme = Monde ? Monde->GetSubsystem<UHotPointJoueurPackSysteme>() : nullptr;
	// seul le joueur qui tient ce personnage (hors serveur) attend des échos ; chez les autres la liste diffusée est toujours appliquée
	if (!Systeme || !Pion->IsLocallyControlled() || Pion->HasAuthority())
	{
		return;
	}
	FHotPointEchosArmes* Echos = Systeme->EchosArmes.Find(Composant);
	if (Echos && Echos->EstMonEcho(Monde->GetRealTimeSeconds(), CVarEchoArmesOubli.GetValueOnGameThread()))
	{
		Suite = EHotPointEchoArmes::Ignorer;
		++Systeme->NbEchosIgnores;
	}
}

void UHotPointPackJoueur::AnnoncerTirDuPack(const UActorComponent* Composant, FVector Depart, FVector Fin)
{
	APawn* Pion = Composant ? Cast<APawn>(Composant->GetOwner()) : nullptr;
	// seul le joueur qui tient ce personnage annonce (la base trace ses balles chez lui) ; ni une IA, ni la copie vue par les autres
	if (!Pion || !Pion->IsPlayerControlled() || !Pion->IsLocallyControlled() || !EstPionDeLaBase(Pion))
	{
		return;
	}
	if (UHotPointTirPack* Tir = UHotPointTirPack::De(Pion))
	{
		Tir->Annoncer(Depart, (Fin - Depart).GetSafeNormal());
	}
	else
	{
		UE_LOG(LogHotPoint, Warning, TEXT("Tir de la base de %s : le composant de tir du serveur n'est pas (encore) arrive chez ce joueur, tir non annonce"), *Pion->GetName());
	}
}

// ============================================================================================================
// Le tir de la base, déclaré à notre jeu par le serveur (chaleur)
// ============================================================================================================

FName UHotPointPackJoueur::DeclarerTir(AActor* Auteur, FName LigneArme, double InstantS)
{
	UWorld* Monde = Auteur ? Auteur->GetWorld() : nullptr;
	UHotPointJoueurPackSysteme* Systeme = Monde ? Monde->GetSubsystem<UHotPointJoueurPackSysteme>() : nullptr;
	UHotPointSignature::ServeurTir(Auteur, LigneArme); // T65 : ce tir se lit (bruit, vue, mouvement, chaleur)
	return Systeme ? DeclarerTirSur(UHotPointEvenements::Get(Auteur), Systeme->DernierTirDuPack, Auteur, LigneArme, InstantS) : NAME_None;
}

FName UHotPointPackJoueur::DeclarerTirSur(UHotPointEvenements* Canal, TMap<TWeakObjectPtr<const AActor>, double>& DerniersTirs, AActor* Auteur, FName LigneArme, double InstantS)
{
	FHotPointLigneArme Ligne;
	if (!Auteur || !Canal || LigneArme.IsNone() || !HotPointTablesJeu::TrouverArme(LigneArme, Ligne))
	{
		return NAME_None;
	}
	// une rafale (tirs séparés de moins de rafale_pause_s) ne compte son acte qu'une fois : même règle que nos armes
	const double* Precedent = DerniersTirs.Find(Auteur);
	const bool bNouvelleRafale = Ligne.rafale_pause_s <= 0.f || !Precedent || InstantS - *Precedent > Ligne.rafale_pause_s;
	DerniersTirs.Add(Auteur, InstantS);
	FHotPointCrime Crime;
	Crime.Type = EHotPointTypeCrime::Tir;
	Crime.Auteur = Auteur;
	Crime.Lieu = Auteur->GetActorLocation();
	Crime.Acte = bNouvelleRafale ? Ligne.acte_chaleur : NAME_None;
	Canal->DiffuserCrime(Crime);
	return Crime.Acte;
}

void UHotPointPackJoueur::TirDuPack(const UActorComponent* Composant)
{
	APawn* Pion = Composant ? Cast<APawn>(Composant->GetOwner()) : nullptr;
	// la diffusion du tir arrive chez tout le monde : seul le serveur décide de la chaleur
	if (!Pion || !Pion->HasAuthority() || !EstPionDeLaBase(Pion))
	{
		return;
	}
	// l'arme en main et sa ligne de règles : la base dit où l'arme est tenue (prise de main), comme pour l'interface
	const FName Ligne = LigneArmeDeLaBase(ComposantDeLaBase(Pion));
	const FName Acte = DeclarerTir(Pion, Ligne, Pion->GetWorld()->GetTimeSeconds());
	const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(Pion);
	UE_LOG(LogHotPoint, Verbose, TEXT("TJ1 CHALEUR : tir de %s (%s), acte %s, chaleur %.1f%s"), *Pion->GetName(), *Ligne.ToString(), *Acte.ToString(), Etat ? Etat->GetChaleur() : -1.f,
		Etat ? TEXT("") : TEXT(" (ce joueur n'a pas notre état de joueur : rien ne monte)"));
}

void UHotPointJoueurPackSysteme::AccorderRecharge(APawn* Pion)
{
	const UObject* Base = ComposantDeLaBase(Pion);
	if (!EtatDeLaBase(Base, TEXT("CharacterStates.Weapons.Reload")))
	{
		RechargesAccordees.Remove(Pion);
		RechargesAnnoncees.Remove(Pion);
		return;
	}
	const ACharacter* Perso = Cast<ACharacter>(Pion);
	UAnimInstance* Anim = (Perso && Perso->GetMesh()) ? Perso->GetMesh()->GetAnimInstance() : nullptr;
	UAnimMontage* Geste = Anim ? Anim->GetCurrentActiveMontage() : nullptr;
	FHotPointLigneArme L;
	const FName Arme = LigneArmeDeLaBase(Base);
	// Le joueur qui tient ce personnage dit lui-même à notre serveur que sa recharge commence (appel fiable), dès que SON état de
	// recharge s'allume, geste joué ou non : le chargeur du serveur ne dépend plus de ce que le serveur voit de la base. Mesuré le
	// 16/11 : quand le sac n'a plus de quoi remplir un chargeur, la base traite la demande deux fois chez le serveur (son état y
	// retombe après 0,03 s), ou pas du tout (aucun geste nulle part, alors que le joueur reçoit ses balles).
	if (Pion->IsLocallyControlled() && !Arme.IsNone() && !RechargesAnnoncees.Contains(Pion))
	{
		if (UHotPointMunitionsJoueur* Mu = UHotPointMunitionsJoueur::De(Pion))
		{
			// registre du serveur (atelier B) : la recharge est un ordre qu'il exécute (sans réserve : refusée sans effet)
			RechargesAnnoncees.Add(Pion);
			Mu->ServerRecharger(Arme);
		}
		else if (UHotPointTirPack* Tir = UHotPointTirPack::De(Pion))
		{
			RechargesAnnoncees.Add(Pion);
			Tir->AnnoncerRecharge(Arme);
		}
	}
	if (!Geste || !Geste->GetName().Contains(TEXT("Reload")) || Arme.IsNone() || !HotPointTablesJeu::TrouverArme(Arme, L) || L.rechargement_s <= 0.f)
	{
		return;
	}
	// la base rend la main un peu avant la fin du geste : la recharge dure (longueur - avance) / vitesse
	FRechargeAccordee& Accordee = RechargesAccordees.FindOrAdd(Pion);
	const bool bNouvelle = Accordee.Geste.Get() != Geste;
	if (bNouvelle)
	{
		Accordee.Geste = Geste;
		Accordee.VitesseDeLaBase = FMath::Max(0.05f, Anim->Montage_GetPlayRate(Geste));
	}
	const float Fin = FMath::Max(0.1f, Geste->GetPlayLength() - CVarRechargeAvantFin.GetValueOnGameThread());
	// JAMAIS plus vite que la base : un geste déjà aussi long que la table n'est pas touché du tout (le pistolet, noté par le créateur)
	const float Voulu = Fin / L.rechargement_s;
	if (Voulu < Accordee.VitesseDeLaBase - 0.01f)
	{
		if (!FMath::IsNearlyEqual(Anim->Montage_GetPlayRate(Geste), Voulu, 0.01f))
		{
			Anim->Montage_SetPlayRate(Geste, Voulu);
		}
	}
	UE_CLOG(bNouvelle, LogHotPoint, Display, TEXT("Joueur de la base : recharge de %s : geste %s de %.2f s a la vitesse %.2f de la base, table %.2f s : %s"), *Arme.ToString(), *Geste->GetName(),
		Geste->GetPlayLength(), Accordee.VitesseDeLaBase, L.rechargement_s,
		Voulu < Accordee.VitesseDeLaBase - 0.01f ? *FString::Printf(TEXT("ralenti a %.2f"), Voulu) : TEXT("pas touche"));
}

void UHotPointJoueurPackSysteme::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UWorld* Monde = GetWorld();
	if (!Monde)
	{
		return;
	}
	if (!bDelitsSuivis)
	{
		if (UHotPointEvenements* Canal = UHotPointEvenements::Get(Monde))
		{
			bDelitsSuivis = true;
			Canal->OnCrime.AddWeakLambda(this, [this](const FHotPointCrime& Crime)
			{
				const UEnum* Types = StaticEnum<EHotPointTypeCrime>();
				UE_LOG(LogHotPoint, Log, TEXT("TJ1 DELIT (%s) : %s, auteur %s, victime %s, acte %s"), GetWorld() ? *GetWorld()->GetName() : TEXT("?"),
					Types ? *Types->GetNameStringByValue(static_cast<int64>(Crime.Type)) : TEXT("?"), Crime.Auteur ? *Crime.Auteur->GetName() : TEXT("aucun"),
					Crime.Victime ? *Crime.Victime->GetName() : TEXT("aucune"), *Crime.Acte.ToString());
			});
		}
	}
	JournalReseau(DeltaTime);
	AvancerRetours(DeltaTime);
	// à chaque image : le blocage du tir pendant l'impulsion du double saut (le serveur pour tous, chaque client pour son joueur)
	for (FConstPlayerControllerIterator It = Monde->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		APawn* Pion = PC ? PC->GetPawn() : nullptr;
		if (Pion && (Pion->HasAuthority() || PC->IsLocalController()) && UHotPointPackJoueur::EstPionDeLaBase(Pion))
		{
			if (Cast<AHotPointJoueurFPS>(Pion))
			{
				if (Pion->HasAuthority())
				{
					if (const auto* Sante = Pion->FindComponentByClass<UHotPointSante>())
					{
						FVieDuJoueur& V = Vies.FindOrAdd(Pion);
						if (Sante->EstATerre() && !V.bBaseAuPlusBas)
						{
							UE_LOG(LogHotPoint, Log, TEXT("TJ1 VIE : notre sante de %s est a zero : A TERRE (agonie %.0f s) ; sante unique FPS"),
								*Pion->GetName(), Sante->GetDelaiAgonie());
						}
						V.bBaseAuPlusBas = Sante->EstATerre();
					}
				}
				continue;
			}
			SuivreDoubleSaut(Pion);
			SuivreFranchissement(Pion, DeltaTime);
			AccorderRecharge(Pion);
			AccorderVie(Pion);
		}
	}
	ProchainTour -= DeltaTime;
	if (ProchainTour <= 0.f)
	{
		ProchainTour = 0.5f;
		for (FConstPlayerControllerIterator It = Monde->GetPlayerControllerIterator(); It; ++It)
		{
			APlayerController* PC = It->Get();
			APawn* Pion = PC ? PC->GetPawn() : nullptr;
			// le serveur donne son endurance au joueur de la base
			if (Pion && Pion->HasAuthority() && UHotPointPackJoueur::EstPionDeLaBase(Pion) && !UHotPointEnduranceJoueur::De(Pion))
			{
				UHotPointEnduranceJoueur* E = NewObject<UHotPointEnduranceJoueur>(Pion, TEXT("HotPointEndurance"));
				Pion->AddInstanceComponent(E);
				E->RegisterComponent();
			}
			// notre santé : UNE seule vie, décidée par le serveur (la police IA et nos armes la blessent ; la barre de vie l'affiche) ;
			// à zéro la mort reste celle de la base : il ne se relève pas seul ; la régénération de la base est coupée
			if (Pion && Pion->HasAuthority() && UHotPointPackJoueur::EstPionDeLaBase(Pion) && !Pion->FindComponentByClass<UHotPointSante>())
			{
				UHotPointSante* S = NewObject<UHotPointSante>(Pion, TEXT("HotPointSante"));
				Pion->AddInstanceComponent(S);
				S->RegisterComponent();
				S->ServeurDefinirAgonie(true);
				S->OnMort.AddUObject(this, &UHotPointJoueurPackSysteme::SurMortDuJoueur);
				// 02.6 : les gestes du blessé (chute, à terre, ramper, relever) et le corps laissé à la mort (02.9) ; le ramper, la relève et
				// l'abandon (02.6 à 02.8)
				UHotPointBlessure* Blessure = NewObject<UHotPointBlessure>(Pion, TEXT("HotPointBlessure"));
				Blessure->SetIsReplicated(true);
				Pion->AddInstanceComponent(Blessure);
				Blessure->RegisterComponent();
				Blessure->ServeurDefinirCorpsSepare(true);
				UHotPointATerrePack* ATerre = NewObject<UHotPointATerrePack>(Pion, TEXT("HotPointATerre"));
				ATerre->SetIsReplicated(true);
				Pion->AddInstanceComponent(ATerre);
				ATerre->RegisterComponent();
				// 02.12 à 02.14 : l'état menotté (Prison/HotPointArrestation : menotté sur place, délivrance, confirmation)
				if (!Pion->FindComponentByClass<UHotPointArrestation>())
				{
					UHotPointArrestation* Arr = NewObject<UHotPointArrestation>(Pion, TEXT("HotPointArrestation"));
					Arr->SetIsReplicated(true);
					Pion->AddInstanceComponent(Arr);
					Arr->RegisterComponent();
				}
				if (UHotPointPrison* Prison = UHotPointPrison::Get(this); Prison && !HConfirmation.IsValid())
				{
					HConfirmation = Prison->OnArrestationConfirmee.AddUObject(this, &UHotPointJoueurPackSysteme::SurArrestationConfirmee);
					HSortieDeCellule = Prison->OnSortieDeCellule.AddUObject(this, &UHotPointJoueurPackSysteme::SurSortieDeCellule);
				}
				if (!Cast<AHotPointJoueurFPS>(Pion) && !CouperRegenerationDeLaBase(ComposantDeLaBase(Pion)))
				{
					UE_LOG(LogHotPoint, Error, TEXT("TJ1 VIE : reglage de regeneration de la base introuvable sur %s : sa vie sera remise sur la notre a chaque image"), *Pion->GetName());
				}
			}
			// Mort de la base : par défaut elle fait tomber armes et équipement au sol, et le joueur revient les mains vides (la touche E de
			// la base ne les ramasse pas encore : point e4). Depuis que la police IA blesse ce joueur, il meurt vraiment : en attendant les
			// règles de la mort (QG), le serveur tient l'état de la base « garde son inventaire à la mort » (lu le 15/11 : « Control Death
			// State Solver », étiquette SkillTree.Health.SafeInventory). Réglable : HotPoint.JoueurPack.GarderEquipementALaMort.
			if (Pion && !Cast<AHotPointJoueurFPS>(Pion) && Pion->HasAuthority() && UHotPointPackJoueur::EstPionDeLaBase(Pion) && CVarGarderEquipement.GetValueOnGameThread() != 0)
			{
				UObject* BaseDuPion = ComposantDeLaBase(Pion);
				if (BaseDuPion && !EtatDeLaBase(BaseDuPion, TEXT("CharacterStates.Global.Dead")) && !EtatDeLaBase(BaseDuPion, TEXT("CharacterStates.SkillTree.Health.SafeInventory")))
				{
					const bool bFait = ActiverEtatDeLaBase(BaseDuPion, TEXT("CharacterStates.SkillTree.Health.SafeInventory"));
					UE_LOG(LogHotPoint, Log, TEXT("TJ1 VIE : %s garde son equipement a la mort : etat de la base %s"), *Pion->GetName(),
						(bFait && EtatDeLaBase(BaseDuPion, TEXT("CharacterStates.SkillTree.Health.SafeInventory"))) ? TEXT("active") : TEXT("NON ACTIVE"));
				}
			}
			// le gilet (point e3) : la barre à part de notre jeu (Equipement/HotPointArmure, Data/Armure.csv), qui encaisse avant notre santé.
			// Le système des gilets ne pose le sien que sur notre personnage : le serveur le pose ici sur le joueur de la base, et lui donne
			// le gilet de service s'il est policier, à chaque (ré)apparition, comme le fait UHotPointArmures pour notre personnage.
			if (Pion && Pion->HasAuthority() && UHotPointPackJoueur::EstPionDeLaBase(Pion))
			{
				UHotPointArmure* Armure = Pion->FindComponentByClass<UHotPointArmure>();
				if (!Armure)
				{
					Armure = NewObject<UHotPointArmure>(Pion, TEXT("ArmureHotPoint"));
					Armure->SetIsReplicated(true);
					Pion->AddInstanceComponent(Armure);
					Armure->RegisterComponent();
				}
				// 02.5 : la prise du gilet de police (un voleur, E maintenu sur un policier à terre ; le serveur décide)
				if (!UHotPointPriseGilet::De(Pion))
				{
					UHotPointPriseGilet* Prise = NewObject<UHotPointPriseGilet>(Pion, TEXT("HotPointPriseGilet"));
					Prise->SetIsReplicated(true);
					Pion->AddInstanceComponent(Prise);
					Prise->RegisterComponent();
				}
				// 20/12 : E sur les lieux, les commerces, la banque, les distributeurs… (UHotPointMains)
				if (Pion->IsA<AHotPointJoueurFPS>() && !UHotPointMains::De(Pion))
				{
					UHotPointMains* Mains = NewObject<UHotPointMains>(Pion, TEXT("HotPointMains"));
					Mains->SetIsReplicated(true);
					Pion->AddInstanceComponent(Mains);
					Mains->RegisterComponent();
				}
				// T27 : l'ouïe et la vue
				if (Pion->IsA<AHotPointJoueurFPS>() && !UHotPointSens::De(Pion))
				{
					UHotPointSens* Sens = NewObject<UHotPointSens>(Pion, TEXT("HotPointSens"));
					Sens->SetIsReplicated(true);
					Pion->AddInstanceComponent(Sens);
					Sens->RegisterComponent();
					UHotPointRadio* Radio = NewObject<UHotPointRadio>(Pion, TEXT("HotPointRadio")); // T30
					Radio->SetIsReplicated(true);
					Pion->AddInstanceComponent(Radio);
					Radio->RegisterComponent();
					UHotPointSortieJoueur* Sortie = NewObject<UHotPointSortieJoueur>(Pion, TEXT("HotPointSortieJoueur")); // T80
					Sortie->SetIsReplicated(true);
					Pion->AddInstanceComponent(Sortie);
					Sortie->RegisterComponent();
					UHotPointProcedure* Procedure = NewObject<UHotPointProcedure>(Pion, TEXT("HotPointProcedure")); // T31
					Procedure->SetIsReplicated(true);
					Pion->AddInstanceComponent(Procedure);
					Procedure->RegisterComponent();
					UHotPointContact* Contact = NewObject<UHotPointContact>(Pion, TEXT("HotPointContact")); // T38
					Contact->SetIsReplicated(true);
					Pion->AddInstanceComponent(Contact);
					Contact->RegisterComponent();
				}
				// 05.3 (04/12) : notre sac (soins, outils, butin, billets, poche sûre ; les armes restent dans l'inventaire de la base),
				// posé par le serveur, répliqué (contenu au propriétaire seul) ; fiche 05 (m)
				UHotPointSac* Sac = UHotPointSac::De(Pion);
				if (!Sac)
				{
					Sac = NewObject<UHotPointSac>(Pion, TEXT("HotPointSac"));
					Sac->SetIsReplicated(true);
					Pion->AddInstanceComponent(Sac);
					Sac->RegisterComponent();
				}
				// 02.16 : les soins (H ; la réserve tenue par le serveur, remplie à chaque apparition, plus bas)
				UHotPointSoins* Soins = Pion->FindComponentByClass<UHotPointSoins>();
				if (!Soins)
				{
					Soins = NewObject<UHotPointSoins>(Pion, TEXT("HotPointSoins"));
					Soins->SetIsReplicated(true);
					Pion->AddInstanceComponent(Soins);
					Soins->RegisterComponent();
				}
				const AHotPointEtatJoueur* EtatDuJoueur = AHotPointEtatJoueur::De(Pion);
				if (EtatDuJoueur && !Armure->bDejaEquipeParServeur && !EtatDeLaBase(ComposantDeLaBase(Pion), TEXT("CharacterStates.Global.Dead")))
				{
					Armure->bDejaEquipeParServeur = true;
					// 05.5 : à chaque (ré)apparition, le kit du camp complété dans le sac, puis les soins de départ (dans le sac)
					Sac->ServeurRedonnerKit();
					Soins->ServeurRemplirReserve(EtatDuJoueur->GetEquipe());
					if (EtatDuJoueur->GetEquipe() == EHotPointEquipe::Police)
					{
						Armure->ServeurEquiperGilet(TEXT("GILET_SERVICE"));
					}
				}
			}
			// le banc d'essai du corps (réglages de saut de Data/Corps.csv, touche F6, mesure de chaque saut) : outil d'essai
			if (Pion && Pion->HasAuthority() && UHotPointPackJoueur::EstPionDeLaBase(Pion) && !UHotPointCorpsEssai::De(Pion))
			{
				UHotPointCorpsEssai* Corps = NewObject<UHotPointCorpsEssai>(Pion, TEXT("HotPointCorpsEssai"));
				Pion->AddInstanceComponent(Corps);
				Corps->RegisterComponent();
			}
			// le composant par lequel ce joueur monte dans nos voitures et en descend (point e2) : il demande, le serveur décide
			if (Pion && Pion->HasAuthority() && UHotPointPackJoueur::EstPionDeLaBase(Pion) && !UHotPointConduitePack::De(Pion))
			{
				UHotPointConduitePack* C = NewObject<UHotPointConduitePack>(Pion, TEXT("HotPointConduitePack"));
				Pion->AddInstanceComponent(C);
				C->RegisterComponent();
			}
			// et le composant par lequel ce joueur annonce ses tirs : c'est le serveur qui décide des dégâts
			if (Pion && Pion->HasAuthority() && UHotPointPackJoueur::EstPionDeLaBase(Pion) && !UHotPointTirPack::De(Pion))
			{
				UHotPointTirPack* T = NewObject<UHotPointTirPack>(Pion, TEXT("HotPointTirPack"));
				Pion->AddInstanceComponent(T);
				T->RegisterComponent();
			}
			// le modèle d'arme (atelier B) : le tireur « personnage » et le chemin du tir ; le serveur trace ce que le modèle rend
			if (Pion && Pion->HasAuthority() && UHotPointPackJoueur::EstPionDeLaBase(Pion) && !UHotPointTirModele::De(Pion))
			{
				AssurerCrochetsDuTireur();
				UHotPointTireurPersonnage* Tireur = NewObject<UHotPointTireurPersonnage>(Pion, TEXT("HotPointTireurPersonnage"));
				Pion->AddInstanceComponent(Tireur);
				Tireur->RegisterComponent();
				UHotPointTirModele* Modele = NewObject<UHotPointTirModele>(Pion, TEXT("HotPointTirModele"));
				Pion->AddInstanceComponent(Modele);
				Modele->RegisterComponent();
				if (UHotPointTirPack* Tir = UHotPointTirPack::De(Pion))
				{
					Modele->OnTirServeur.AddUObject(Tir, &UHotPointTirPack::ServeurTirerDuModele);
				}
				// interrupteurs de l'atelier B (29/11) : la file de tirs et l'œil borné, lus à la naissance du joueur
				Modele->SetFileDeTirs(CVarFileTirs.GetValueOnGameThread() != 0);
				Modele->SetBornerOeil(CVarOeilBorne.GetValueOnGameThread() != 0);
			}
			// la réserve de munitions tenue par le serveur (atelier B, chose 16) : remplace le compte du chargeur de UHotPointTirPack
			if (Pion && Pion->HasAuthority() && UHotPointPackJoueur::EstPionDeLaBase(Pion) && CVarMunitions.GetValueOnGameThread() != 0 && !UHotPointMunitionsJoueur::De(Pion))
			{
				UHotPointMunitionsJoueur* Mu = NewObject<UHotPointMunitionsJoueur>(Pion, TEXT("HotPointMunitions"));
				Pion->AddInstanceComponent(Mu);
				Mu->RegisterComponent();
				DonnerKitDuPack(*Mu);
				// le journal de l'essai réseau : chaque état publié (recharge commencée, finie, balles) et chaque refus du registre
				Mu->OnEtatMunitions.AddWeakLambda(Mu, [Mu](const FHotPointEtatMunitions& E)
				{
					if (CVarJournalReseau.GetValueOnGameThread() == 0)
					{
						return;
					}
					FString Texte;
					for (const FHotPointBallesMunitions& B : E.Chargeurs) { Texte += FString::Printf(TEXT("%s=%d "), *B.Nom.ToString(), B.Balles); }
					Texte += TEXT("; reserve ");
					for (const FHotPointBallesMunitions& B : E.Reserve) { Texte += FString::Printf(TEXT("%s=%d "), *B.Nom.ToString(), B.Balles); }
					UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : REGISTRE de %s version %u : chargeurs %s; recharge %s"), *GetNameSafe(Mu->GetOwner()), E.Version, *Texte,
						E.ArmeEnRecharge.IsNone() ? TEXT("aucune") : *E.ArmeEnRecharge.ToString());
				});
				Mu->OnRefus.AddWeakLambda(Mu, [Mu](FName Arme, EHotPointRefusMunitions Raison)
				{
					UE_CLOG(CVarJournalReseau.GetValueOnGameThread() != 0, LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : REGISTRE de %s : demande REFUSEE pour %s, raison %d"), *GetNameSafe(Mu->GetOwner()), *Arme.ToString(), static_cast<int32>(Raison));
				});
				UE_CLOG(CVarJournalReseau.GetValueOnGameThread() != 0, LogHotPoint, Warning, TEXT("TJ1 RESEAU serveur : REGISTRE DE MUNITIONS pose sur %s : fusil %d, pistolet %d, reserve LEGER %d, LOURD %d"), *Pion->GetName(),
					Mu->GetRegistre().GetChargeur(TEXT("FUSIL_ASSAUT")), Mu->GetRegistre().GetChargeur(TEXT("PISTOLET")), Mu->GetRegistre().GetReserve(TEXT("LEGER")), Mu->GetRegistre().GetReserve(TEXT("LOURD")));
			}
			// chaque joueur local reçoit son champ de vision
			if (PC && PC->IsLocalController() && PC->PlayerCameraManager
				&& !PC->PlayerCameraManager->FindCameraModifierByClass(UHotPointChampDeVision::StaticClass()))
			{
				PC->PlayerCameraManager->AddNewCameraModifier(UHotPointChampDeVision::StaticClass());
			}
		}
		// Le trait et l'impact que la base MONTRE s'arrêtent sur les personnages là où le serveur les touche : la base trace ses balles
		// sur son canal « Projectile » (ECC_GameTraceChannel4), que les capsules ignoraient (mesuré le 15/11 : le tracé traversait un
		// civil à 4 m ; sur un joueur qui court il ne voyait que son corps animé, plus mince que la capsule jugée par le serveur). Toutes
		// les capsules de personnages « signalent sans arrêter » ce canal : le tireur et le serveur jugent sur la MÊME forme. Canal de
		// tracé seulement : ni le déplacement ni le plaquage ne le lisent ; le tracé de la base ignore le personnage du tireur lui-même.
		for (TActorIterator<ACharacter> It(Monde); It; ++It)
		{
			UCapsuleComponent* Capsule = It->GetCapsuleComponent();
			if (Capsule && Capsule->GetCollisionResponseToChannel(ECC_GameTraceChannel4) != ECR_Overlap)
			{
				Capsule->SetCollisionResponseToChannel(ECC_GameTraceChannel4, ECR_Overlap);
			}
		}
		// le volume général du joueur, reposé de temps en temps (un changement de carte recrée la sortie du son)
		HotPointReglages::AppliquerVolume(Monde);
		// le pack de menus du créateur prépare son widget maître (menu ÉCHAP)
		if (Monde->GetNetMode() != NM_DedicatedServer)
		{
			UHotPointMenusPack::Preparer(Monde);
		}
	}
	// le changement d'arme du joueur local, à chaque image (il lit la molette et les touches 1 et 2)
	if (APlayerController* PC = Monde->GetFirstPlayerController())
	{
		APawn* Pion = PC->GetPawn();
		if (PC->IsLocalController() && Pion && UHotPointPackJoueur::EstPionDeLaBase(Pion))
		{
			AHotPointJoueurFPS* FPS = Cast<AHotPointJoueurFPS>(Pion);
			if (!FPS) { TenirArmeLevee(Pion); }
			// C (« caméra ») : 3e personne / 1re personne, choix enregistré. La base n'a aucune vue à la 1re personne à pied ; sa touche
			// TAB ouvrait son panneau de développement en anglais (retirée par Tools/joueur/regler_pack_10_touches_hors_jeu.py)
			if (HotPointTouches::JustePressee(PC, TEXT("Vue")))
			{
				HotPointReglages::SetVuePremierePersonne(!HotPointReglages::VuePremierePersonne());
				HotPointReglages::Enregistrer();
			}
			if (!FPS) { GestesArmes(PC, Pion, DeltaTime); }
			else if (GDemandeArme != -3)
			{
				FPS->DemanderCaseFPS(GDemandeArme == 9 ? (FPS->CaseFPS() == 1 ? -1 : FPS->ArmePrincipale().IsNone() ? 1 : FPS->CaseFPS()+1) : GDemandeArme);
				GDemandeArme = -3;
			}
		}
	}
	if (Monde->GetNetMode() != NM_DedicatedServer)
	{
		UHotPointMenusPack::Suivre(Monde, DeltaTime);
		if (UHotPointInterfaceJeu* Interface = UHotPointInterfaceJeu::De(Monde))
		{
			Interface->MettreAJour(DeltaTime);
		}
	}
}

// ============================================================================================================
// L'arme levée à la 1re personne
// ============================================================================================================

void UHotPointJoueurPackSysteme::TenirArmeLevee(APawn* Pion)
{
	const UObject* Base = ComposantDeLaBase(Pion);
	const bool bVoulu = HotPointReglages::VuePremierePersonne() && Base && IndiceArme(Base) >= 0 && ArmeEnMain(Base) != nullptr;
	if (!bVoulu && !bArmeLevee)
	{
		return;
	}
	const FStructProperty* Etat = CastField<FStructProperty>(Pion->GetClass()->FindPropertyByName(TEXT("CharacterInputState")));
	const FBoolProperty* VeutViser = nullptr;
	for (TFieldIterator<FBoolProperty> It(Etat ? Etat->Struct : nullptr); It; ++It)
	{
		if (It->GetName().StartsWith(TEXT("WantsToAim")))
		{
			VeutViser = *It;
			break;
		}
	}
	if (!VeutViser)
	{
		return;
	}
	void* Valeurs = Etat->ContainerPtrToValuePtr<void>(Pion);
	if (bVoulu)
	{
		// la base ne réécrit cette valeur qu'au clic droit (appui, relâchement) : on la tient vraie tant que la vue et l'arme sont là
		VeutViser->SetPropertyValue_InContainer(Valeurs, true);
		bArmeLevee = true;
		return;
	}
	// on rend la valeur à la base : vraie seulement si le joueur vise pour de bon (sa mise en joue est en cours)
	const FNumericProperty* PAvance = Base ? CastField<FNumericProperty>(Base->GetClass()->FindPropertyByName(TEXT("Aim Timeline Position"))) : nullptr;
	const double Avance = PAvance ? PAvance->GetFloatingPointPropertyValue(PAvance->ContainerPtrToValuePtr<void>(Base)) : 0.0;
	VeutViser->SetPropertyValue_InContainer(Valeurs, Avance > 0.02);
	bArmeLevee = false;
}

// ============================================================================================================
// Le changement d'arme
// ============================================================================================================

void UHotPointJoueurPackSysteme::GestesArmes(APlayerController* PC, APawn* Pion, float DeltaTime)
{
	UEnhancedInputLocalPlayerSubsystem* Entrees = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer());
	ACharacter* Perso = Cast<ACharacter>(Pion);
	const UObject* Base = ComposantDeLaBase(Pion);
	if (!Entrees || !Perso || !Base)
	{
		return;
	}
	if (!bEntreesPretes)
	{
		bEntreesPretes = true;
		// La molette de la base est retirée de ses touches (en mémoire seulement) : c'est notre code qui la lit, pour jouer le geste
		// de rangement AVANT que la base ne change d'arme ; il lui « tourne la molette » ensuite (InjectInputForAction).
		if (UInputMappingContext* Contexte = LoadObject<UInputMappingContext>(nullptr, TEXT("/Game/RPG_Engine/Inputs/IMC_RPG_Engine.IMC_RPG_Engine")))
		{
			for (const FEnhancedActionKeyMapping& M : Contexte->GetMappings())
			{
				if (M.Action && M.Action->GetFName() == TEXT("IA_Round_MouseWheel"))
				{
					ActionMolette = M.Action;
				}
				// le regard : notre sensibilité, notre inversion et l'échelle de visée, posées sur l'action de la base (en mémoire)
				if (M.Action && M.Action->GetFName() == TEXT("IA_Look"))
				{
					UInputAction* Regard = const_cast<UInputAction*>(M.Action.Get());
					if (!Regard->Modifiers.ContainsByPredicate([](const UInputModifier* Mod) { return Mod && Mod->IsA<UHotPointRegardModifier>(); }))
					{
						Regard->Modifiers.Add(NewObject<UHotPointRegardModifier>(Regard));
						Entrees->RequestRebuildControlMappings();
					}
				}
			}
			if (ActionMolette)
			{
				Contexte->UnmapAllKeysFromAction(ActionMolette);
				Entrees->RequestRebuildControlMappings();
			}
		}
		// Les touches choisies par le joueur (Player/HotPointTouches.h), appliquées aux entrées du pack après le retrait de la molette
		HotPointTouches::AppliquerAuJoueur(GetWorld());
		// Le geste de rangement : une animation déjà reciblée sur notre squelette (relevé de la fiche TS16 §12) ; le squelette de la
		// base lui est déclaré compatible (mêmes os).
		AnimRanger = LoadObject<UAnimSequenceBase>(nullptr, TEXT("/Game/Animations/Reciblees/TPSFPS/AS_TP_SWITCHFIREARM_DOWN.AS_TP_SWITCHFIREARM_DOWN"));
		USkeletalMesh* Maille = Perso->GetMesh() ? Perso->GetMesh()->GetSkeletalMeshAsset() : nullptr;
		if (Maille && Maille->GetSkeleton() && AnimRanger && AnimRanger->GetSkeleton())
		{
			Maille->GetSkeleton()->AddCompatibleSkeleton(AnimRanger->GetSkeleton());
		}
		UE_LOG(LogHotPoint, Display, TEXT("Joueur de la base : molette %s, geste de rangement %s"), ActionMolette ? TEXT("prise") : TEXT("ABSENTE"), AnimRanger ? TEXT("chargé") : TEXT("ABSENT"));
	}
	if (!ActionMolette)
	{
		return;
	}
	const int32 Indice = IndiceArme(Base);
	const int32 Nombre = NombreArmes(Base);
	UAnimInstance* Anim = Perso->GetMesh() ? Perso->GetMesh()->GetAnimInstance() : nullptr;

	// Ce que le joueur demande. Molette : arme suivante ou précédente (un cran = un changement). Touches 1 et 2 de la rangée du haut :
	// sur un clavier AZERTY elles arrivent sous les noms « & » et « é » (InputCoreTypes.h : EKeys::Ampersand, EKeys::E_AccentAigu),
	// sur un clavier QWERTY sous One et Two : les deux jeux sont lus. La demande n'est jamais perdue : elle attend dans DemandeEnAttente.
	const int32 Courant = PhaseArme == 0 ? Indice : CibleArme;      // les crans de molette partent de l'arme demandée, pas de celle encore en main
	if (PC->WasInputKeyJustPressed(EKeys::MouseScrollUp)) { DemandeEnAttente = Courant + 1 >= Nombre ? -1 : Courant + 1; }
	else if (PC->WasInputKeyJustPressed(EKeys::MouseScrollDown)) { DemandeEnAttente = Courant - 1 < -1 ? Nombre - 1 : Courant - 1; }
	else if (HotPointTouches::JustePressee(PC, TEXT("Arme1"))) { DemandeEnAttente = 0; }
	else if (HotPointTouches::JustePressee(PC, TEXT("Arme2"))) { DemandeEnAttente = 1; }
	if (GDemandeArme != -3)
	{
		DemandeEnAttente = GDemandeArme == 9 ? (Courant + 1 >= Nombre ? -1 : Courant + 1) : GDemandeArme;
		GDemandeArme = -3;
	}
	if (DemandeEnAttente >= Nombre || DemandeEnAttente < -3 || DemandeEnAttente == -2)
	{
		DemandeEnAttente = -3;
	}
	// 02.6 : à terre (ou mort), l'arme est rangée (comme PUBG) et aucune n'est prise ; debout de nouveau, celle d'avant revient
	// 02.12 : menotté de même
	if (UHotPointATerrePack::EstNeutralise(Pion))
	{
		if (!bArmeRangeeATerre)
		{
			bArmeRangeeATerre = true;
			ArmeAvantATerre = Courant;
		}
		DemandeEnAttente = (Indice >= 0 && PhaseArme == 0) ? -1 : -3;
	}
	else if (bArmeRangeeATerre)
	{
		bArmeRangeeATerre = false;
		if (ArmeAvantATerre >= 0 && ArmeAvantATerre < Nombre && Indice < 0 && DemandeEnAttente == -3)
		{
			DemandeEnAttente = ArmeAvantATerre;
		}
	}

	auto RendreALaMain = [this]()
	{
		USceneComponent* Racine = ArmeTenue.IsValid() ? ArmeTenue->GetRootComponent() : nullptr;
		if (Racine && ParentMain.IsValid())
		{
			Racine->AttachToComponent(ParentMain.Get(), FAttachmentTransformRules::KeepRelativeTransform, PriseMain);
			Racine->SetRelativeTransform(RelatifMain);
		}
		ArmeTenue.Reset();
	};
	auto Demarrer = [&]()
	{
		CibleArme = DemandeEnAttente;
		DemandeEnAttente = -3;
		DernierIndice = Indice;
		ArmeAvant = ArmeEnMain(Base);
		// une prise de la base encore en cours est finie tout de suite (ses repères d'animation passent, elle rend la main)
		if (UAnimMontage* EnCours = Anim ? Anim->GetCurrentActiveMontage() : nullptr)
		{
			if (EnCours->GetName().Contains(TEXT("Equip")))
			{
				Anim->Montage_SetPlayRate(EnCours, 8.f);
			}
		}
		const float Duree = FMath::Max(CVarDureeRangement.GetValueOnGameThread(), 0.03f);
		if (Indice >= 0 && AnimRanger && Anim)
		{
			// Le geste de rangement, sur le bras droit de la base (sa piste « Arm R »). Il dure un peu plus que l'attente : la base
			// range l'arme pendant que le bras est encore en bas.
			if (UAnimMontage* M = UAnimMontage::CreateSlotAnimationAsDynamicMontage(AnimRanger, TEXT("Arm R"), 0.05f, 0.15f, 1.f))
			{
				Anim->Montage_Play(M, AnimRanger->GetPlayLength() / (Duree + 0.22f));
			}
			PhaseArme = 1;
			TempsArme = Duree;
		}
		else
		{
			PhaseArme = 2;
			TempsArme = 2.f;
			ImagesMolette = 2;
			ProchaineMolette = 0.15f;
		}
	};

	if (PhaseArme == 0)
	{
		// règle du créateur (14/11) : pas de changement d'arme pendant une esquive, un double saut ou un franchissement ; la demande
		// attend la dernière image du geste
		const UAnimMontage* Geste = Anim ? Anim->GetCurrentActiveMontage() : nullptr;
		const bool bGesteInterdit = Geste && NomContient(Geste->GetName(), { TEXT("Dash"), TEXT("Roll"), TEXT("Dodge"), TEXT("DoubleJump"), TEXT("Travers") });
		if (DemandeEnAttente != -3 && DemandeEnAttente != Indice)
		{
			if (!bGesteInterdit)
			{
				Demarrer();
			}
		}
		else
		{
			DemandeEnAttente = -3;
		}
		return;
	}
	// pendant un changement, une nouvelle demande change simplement la cible : le geste en cours sert la dernière demande
	if (DemandeEnAttente != -3 && PhaseArme != 3)
	{
		CibleArme = DemandeEnAttente;
		DemandeEnAttente = -3;
	}
	if (PhaseArme == 1)
	{
		TempsArme -= DeltaTime;
		if (CibleArme == Indice)
		{
			PhaseArme = 0;      // le joueur est revenu à l'arme qu'il tient : rien à changer
			return;
		}
		if (TempsArme <= 0.f)
		{
			PhaseArme = 2;
			TempsArme = 2.f;
			ImagesMolette = 2;
			ProchaineMolette = 0.15f;
		}
		return;
	}
	if (PhaseArme == 2)
	{
		TempsArme -= DeltaTime;
		ProchaineMolette -= DeltaTime;
		if (Indice != DernierIndice)
		{
			DernierIndice = Indice;
			if (Indice != CibleArme)
			{
				ImagesMolette = 2;          // la base ne sait qu'avancer d'un cran : encore un, tout de suite
				ProchaineMolette = 0.15f;
				// l'arme de passage n'est pas celle demandée : sa prise est finie tout de suite, pour que la base accepte le cran suivant
				if (UAnimMontage* Passage = Anim ? Anim->GetCurrentActiveMontage() : nullptr)
				{
					if (Passage->GetName().Contains(TEXT("Equip")))
					{
						Anim->Montage_SetPlayRate(Passage, 8.f);
					}
				}
			}
		}
		else if (Indice != CibleArme && ProchaineMolette <= 0.f && ImagesMolette == 0)
		{
			ImagesMolette = 2;              // la base n'a pas encore bougé (elle finissait un geste) : on insiste pour le joueur
			ProchaineMolette = 0.12f;
		}
		if (ImagesMolette > 0 && Indice != CibleArme)
		{
			Entrees->InjectInputForAction(ActionMolette, FInputActionValue(1.f), {}, {});
			--ImagesMolette;
		}
		if (Indice == CibleArme)
		{
			if (Indice < 0)
			{
				PhaseArme = 0;
				return;
			}
			// l'arme sortie : accélérer la prise de la base, et tenir l'arme à sa place de port jusqu'à l'instant du geste
			AActor* Arme = ArmeEnMain(Base);
			USceneComponent* Racine = Arme ? Arme->GetRootComponent() : nullptr;
			USceneComponent* Parent = Racine ? Racine->GetAttachParent() : nullptr;
			if (Arme && Arme != ArmeAvant.Get() && Parent)
			{
				PriseMain = Racine->GetAttachSocketName();
				const FString Nom = PriseMain.ToString();
				const bool bLongue = Nom.Contains(TEXT("Rifle")) || Nom.Contains(TEXT("Sniper"));
				const FName Port = Nom.Contains(TEXT("Rifle")) ? FName(TEXT("W_Back_R_Rifle")) : (Nom.Contains(TEXT("Sniper")) ? FName(TEXT("W_Back_R_Sniper_1"))
					: (Nom.Contains(TEXT("Pistol")) ? FName(TEXT("W_Back_Pistol_1")) : FName(NAME_None)));
				const float Cadence = FMath::Max(bLongue ? CVarCadencePriseFusil.GetValueOnGameThread() : CVarCadencePrisePistolet.GetValueOnGameThread(), 0.2f);
				const float Delai = (bLongue ? CVarDelaiFusil.GetValueOnGameThread() : CVarDelaiPistolet.GetValueOnGameThread());
				if (UAnimMontage* Prise = Anim ? Anim->GetCurrentActiveMontage() : nullptr)
				{
					if (Prise->GetName().Contains(TEXT("Equip")))
					{
						Anim->Montage_SetPlayRate(Prise, Cadence);
					}
				}
				USceneComponent* Porteur = nullptr;
				TInlineComponentArray<USkeletalMeshComponent*> Corps(Pion);
				for (USkeletalMeshComponent* C : Corps)
				{
					if (C && !Port.IsNone() && C->DoesSocketExist(Port))
					{
						Porteur = C;
						break;
					}
				}
				UE_LOG(LogHotPoint, Display, TEXT("Joueur de la base : arme %d sortie, prise de main %s, place de port %s (%s), délai %.2f s, cadence %.1f"),
					Indice, *Nom, *Port.ToString(), Porteur ? TEXT("trouvée") : TEXT("ABSENTE"), Delai, Cadence);
				if (Porteur && Delai > 0.f)
				{
					ArmeTenue = Arme;
					ParentMain = Parent;
					RelatifMain = Racine->GetRelativeTransform();
					Racine->AttachToComponent(Porteur, FAttachmentTransformRules::SnapToTargetNotIncludingScale, Port);
					PhaseArme = 3;
					TempsArme = Delai;
					return;
				}
				PhaseArme = 0;
				return;
			}
		}
		if (TempsArme <= 0.f)
		{
			UE_LOG(LogHotPoint, Warning, TEXT("Joueur de la base : changement d'arme abandonné (arme %d, demandée %d)"), Indice, CibleArme);
			PhaseArme = 0;
		}
		return;
	}
	if (PhaseArme == 3)
	{
		TempsArme -= DeltaTime;
		// une nouvelle demande coupe le geste : l'arme passe tout de suite dans la main, et le changement suivant part à l'image d'après
		if (TempsArme <= 0.f || DemandeEnAttente != -3)
		{
			RendreALaMain();
			PhaseArme = 0;
		}
	}
}
