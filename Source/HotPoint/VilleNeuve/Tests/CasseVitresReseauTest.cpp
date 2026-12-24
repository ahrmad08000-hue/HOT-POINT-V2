// Essai réseau des vitres cassables (fiche TASKS/TM3e-casse.md, « Vitres cassables », 07/11) : HotPoint.TM3.Vitres.Reseau.
//
// Deux joueurs simulés dans le même éditeur (l'hôte, serveur d'écoute, et un invité ; 50 ms par sens et 1 % de pertes chez l'invité),
// sur un sol plat avec un mur ; 4 vitres sur sa face (vitres de l'essai, à la place de Data/VilleNeuve/Vitres.csv) :
//   W0 vitrine : une balle de l'hôte, à pied, à 6 m (comme UHotPointArmes::ServeurTirer : trace ECC_Visibility, puis RecevoirBalle) ;
//   W1 rez-de-chaussée : une balle de l'hôte à 6 m ;  W3 vitrine : une balle de l'hôte à 30 m (balle perdue) ;
//   W2 vitrine : l'invité, à pied devant elle, la casse au coude (sa cible de E, AHotPointVitreProche, posée par le serveur).
// Vérifié : même catalogue sur les deux machines ; la balle s'arrête sur la vitre, la suivante passe (elle touche le mur) ; l'invité
// voit les 4 vitres cassées (plaques de verre brisé) ; sa cible de E n'existe que chez lui et vise W2 ; un appel de l'invité seul ne
// casse rien ; crimes « vitre brisée » : 2 (W0 et W2), aucun pour W1 (pas une vitrine) ni W3 (de loin) ; les vitres reviennent (retour
// forcé à 3 s, joueurs éloignés) et la balle s'y arrête de nouveau. Solides à pied (08/11) : l'invité marche vers un lampadaire et
// s'arrête devant (chez lui et sur le serveur) ; le serveur le casse, la boîte s'en va, l'invité passe. Bilan : Saved/Claude/TM3/casse/vitres_reseau.txt.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "Editor.h"
#include "Components/CapsuleComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Core/HotPointEvenements.h"
#include "Core/HotPointTypes.h"
#include "Player/HotPointJeuGameMode.h"
#include "Player/HotPointPersonnage.h"
#include "VilleNeuve/CasseMonde.h"
#include "VilleNeuve/CasseVitres.h"
#include "Weapons/HotPointCibleBalle.h"

namespace HotPointCasseVitresEssai
{
	constexpr double MurY = 3000.0;
	constexpr double RetardParSensMs = 50.0, PertesPct = 1.0;
	constexpr double PreteDelaiS = 120.0, EssaiDelaiS = 60.0;
	constexpr float RetourS = 3.f;
	/** Solides à pied : un lampadaire seul (rayon de la ligne LAMPADAIRE de Cassables.csv : 15 cm, échelle 1) */
	constexpr double PoteauX = -2000.0, PoteauY = 1000.0, RayonPoteau = 15.0;

	TArray<FHotPointVitre> VitresDeLEssai()
	{
		auto Vitre = [](const TCHAR* Nom, const TCHAR* Type, double X, float Largeur, float Hauteur)
		{
			FHotPointVitre V;
			V.Nom = FName(Nom);
			V.Type = FName(Type);
			V.Centre = FVector(X, MurY - 2.0, 200.0);
			V.Normale = FVector(0.0, -1.0, 0.0);
			V.LargeurCm = Largeur;
			V.HauteurCm = Hauteur;
			return V;
		};
		return { Vitre(TEXT("W0"), TEXT("VITRE_VITRINE"), 0.0, 300.f, 250.f), Vitre(TEXT("W1"), TEXT("VITRE_RDC"), 600.0, 200.f, 200.f),
			Vitre(TEXT("W2"), TEXT("VITRE_VITRINE"), -600.0, 300.f, 250.f), Vitre(TEXT("W3"), TEXT("VITRE_VITRINE"), 1200.0, 300.f, 250.f) };
	}

	FString Dossier()
	{
		return FPaths::ProjectSavedDir() / TEXT("Claude/TM3/casse");
	}

	AStaticMeshActor* PoserBoite(UWorld* Monde, UStaticMesh* Cube, const FTransform& Place)
	{
		AStaticMeshActor* Boite = Monde->SpawnActor<AStaticMeshActor>(Place.GetLocation(), Place.Rotator());
		if (Boite)
		{
			Boite->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
			Boite->GetStaticMeshComponent()->SetStaticMesh(Cube);
			Boite->SetActorScale3D(Place.GetScale3D());
			Boite->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
			// fixe, comme le sol de la ville : sur un sol mobile, la correction du serveur est relative à ce sol, que l'invité ne sait pas
			// nommer dans une carte jamais enregistrée ; il jetait alors toutes les corrections, ce déplacement d'office compris
			// (CharacterMovementComponent.cpp, UE 5.9, l.11290 à 11297 ; rouge du 12/12 au 24/12)
			Boite->GetStaticMeshComponent()->SetMobility(EComponentMobility::Static);
		}
		return Boite;
	}

	bool CreerMonde(FAutomationTestBase* Test)
	{
		UWorld* Monde = FAutomationEditorCommonUtils::CreateNewMap();
		if (!Test->TestNotNull(TEXT("Nouvelle carte de test"), Monde))
		{
			return false;
		}
		Monde->GetWorldSettings()->DefaultGameMode = AHotPointJeuGameMode::StaticClass();
		UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		if (!Test->TestNotNull(TEXT("Cube de base"), Cube))
		{
			return false;
		}
		// le sol, et le mur (face sur la rue à y = MurY, 1 m d'épaisseur, 6 m de haut, 40 m de long)
		const bool bSol = PoserBoite(Monde, Cube, FTransform(FRotator::ZeroRotator, FVector(0.0, 0.0, -50.0), FVector(400.0, 400.0, 1.0))) != nullptr;
		const bool bMur = PoserBoite(Monde, Cube, FTransform(FRotator::ZeroRotator, FVector(0.0, MurY + 50.0, 300.0), FVector(40.0, 1.0, 6.0))) != nullptr;
		if (!Test->TestTrue(TEXT("Sol et mur"), bSol && bMur))
		{
			return false;
		}
		// le lampadaire (comme construire.py : un acteur, un composant à instances, sans collision ; étiqueté Cassable=LAMPADAIRE)
		UStaticMesh* Cylindre = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
		AActor* Porteur = Monde->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity);
		if (!Test->TestTrue(TEXT("Lampadaire de l'essai"), Cylindre && Porteur))
		{
			return false;
		}
		UHierarchicalInstancedStaticMeshComponent* C = NewObject<UHierarchicalInstancedStaticMeshComponent>(Porteur, TEXT("Instances"));
		Porteur->SetRootComponent(C);
		C->SetStaticMesh(Cylindre);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->ComponentTags.Add(FName(TEXT("Cassable=LAMPADAIRE")));
		C->RegisterComponent();
		C->AddInstance(FTransform(FRotator::ZeroRotator, FVector(PoteauX, PoteauY, 200.0), FVector(1.0, 1.0, 4.0)));
		Monde->SpawnActor<APlayerStart>(FVector(-600.0, 2000.0, 100.0), FRotator::ZeroRotator);
		return true;
	}
}

/** Les vitres de l'essai et le retour forcé, puis le fichier et le CSV */
class FHotPointVitresForcees : public IAutomationLatentCommand
{
public:
	explicit FHotPointVitresForcees(bool bInForcer) : bForcer(bInForcer) {}
	virtual bool Update() override
	{
		using namespace HotPointCasseVitresEssai;
		if (bForcer)
		{
			const TArray<FHotPointVitre> Vitres = VitresDeLEssai();
			UHotPointCasseSousSysteme::ForcerVitresPourEssai(&Vitres);
			UHotPointCasseSousSysteme::ForcerRetourPourEssai(RetourS);
		}
		else
		{
			UHotPointCasseSousSysteme::ForcerVitresPourEssai(nullptr);
			UHotPointCasseSousSysteme::ForcerRetourPourEssai(-1.f);
		}
		return true;
	}

private:
	bool bForcer;
};

class FHotPointCasseVitresReseau : public IAutomationLatentCommand
{
public:
	explicit FHotPointCasseVitresReseau(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual ~FHotPointCasseVitresReseau() override
	{
		if (UHotPointEvenements* Canal = Evenements.Get())
		{
			Canal->OnCrime.Remove(Abonnement);
		}
	}

	virtual bool Update() override
	{
		using namespace HotPointCasseVitresEssai;
		const double Horloge = FPlatformTime::Seconds();
		if (!bPret)
		{
			if (Horloge - DebutReel > PreteDelaiS)
			{
				return Echouer(TEXT("la partie à deux n'est pas prête"));
			}
			Preparer();
			return bEchec;
		}
		UWorld* MH = MondeH.Get();
		UWorld* MI = MondeI.Get();
		AHotPointPersonnage* Hote = HoteH.Get();
		AHotPointPersonnage* Invite = InviteH.Get();
		UHotPointCasseSousSysteme* CH = MH ? MH->GetSubsystem<UHotPointCasseSousSysteme>() : nullptr;
		UHotPointCasseSousSysteme* CI = MI ? MI->GetSubsystem<UHotPointCasseSousSysteme>() : nullptr;
		if (!CH || !CI || !Hote || !Invite)
		{
			return Echouer(TEXT("une partie, la casse ou un joueur a disparu"));
		}
		if (Horloge - DebutEssai > EssaiDelaiS)
		{
			return Echouer(FString::Printf(TEXT("essai pas fini à temps (étape %d)"), Etape));
		}
		const double T = Horloge - DebutEtape;
		switch (Etape)
		{
		case 0:
		{
			// même catalogue chez les deux ; les joueurs posés (l'hôte à 6 m du mur, l'invité à pied devant W2)
			if (!CI->GetReseau())
			{
				return false;
			}
			Ecrire(FString::Printf(TEXT("casse : %d objets dont %d vitres sur le serveur (empreinte %08x), %d dont %d chez l'invité (%08x) ; collision des balles : %s"),
				CH->NombreObjets(), CH->NombreVitres(), static_cast<uint32>(CH->Empreinte()), CI->NombreObjets(), CI->NombreVitres(),
				static_cast<uint32>(CI->Empreinte()), CH->GetPorteurVitres() ? TEXT("posée sur le serveur") : TEXT("ABSENTE")));
			Test->TestTrue(TEXT("Vitres : 4 vitres, même catalogue chez les deux ; collision des balles sur le serveur seulement"),
				CH->NombreVitres() == 4 && CI->NombreVitres() == 4 && CH->Empreinte() == CI->Empreinte() && CH->GetPorteurVitres() && !CI->GetPorteurVitres());
			// solides à pied (08/11) : l'invité posé à 3 m au sud du lampadaire de l'essai, face à lui
			Invite->SetActorLocation(FVector(PoteauX, PoteauY - 300.0, 100.0), false, nullptr, ETeleportType::TeleportPhysics);
			Suivante();
			return false;
		}
		case 1:
		{
			// l'invité marche vers le lampadaire (ses touches, chez lui) pendant 2,5 s : il doit s'arrêter devant, chez lui et sur le serveur
			AHotPointPersonnage* InviteChezLui = InviteI.Get();
			if (!InviteChezLui || T < 0.5)
			{
				return false;
			}
			if (!bDeplacementRecu)
			{
				// le déplacement d'office du serveur doit arriver chez l'invité avant qu'il marche (sinon l'essai mesure autre chose)
				if (FVector::Dist2D(InviteChezLui->GetActorLocation(), Invite->GetActorLocation()) > 50.0)
				{
					return T > 5.0 ? Echouer(FString::Printf(TEXT("l'invité n'a pas reçu son déplacement par le serveur (écart %.0f cm)"),
						FVector::Dist2D(InviteChezLui->GetActorLocation(), Invite->GetActorLocation()))) : false;
				}
				bDeplacementRecu = true;
				DebutEtape = Horloge - 0.5;
				return false;
			}
			if (T < 3.0)
			{
				InviteChezLui->AddMovementInput(FVector(0.0, 1.0, 0.0), 1.f);
				return false;
			}
			// le lampadaire est l'objet n° 0 (le mobilier vient avant les vitres dans le catalogue)
			const int32 Poteau = 0;
			const double Rayon = Invite->GetCapsuleComponent() ? Invite->GetCapsuleComponent()->GetScaledCapsuleRadius() : 34.0;
			const double Arret = PoteauY - RayonPoteau - Rayon + 10.0;
			YServeurDevant = Invite->GetActorLocation().Y;
			YInviteDevant = InviteChezLui->GetActorLocation().Y;
			bSolideDesDeux = Poteau != INDEX_NONE && CH->ASolide(Poteau) && CI->ASolide(Poteau);
			bArreteDevant = YServeurDevant < Arret && YInviteDevant < Arret && YServeurDevant > PoteauY - 300.0 + 50.0;
			Ecrire(FString::Printf(TEXT("solides à pied : boîte du lampadaire %s ; l'invité marche vers lui : arrêté à %.0f cm du poteau sur le serveur, %.0f chez lui (contact à %.0f cm)"),
				bSolideDesDeux ? TEXT("posée chez les deux") : TEXT("ABSENTE"), PoteauY - YServeurDevant, PoteauY - YInviteDevant, RayonPoteau + Rayon));
			Suivante();
			return false;
		}
		case 2:
		{
			// le serveur casse le lampadaire (comme une voiture qui le fauche) : la boîte s'en va chez les deux
			if (!bPoteauCasse)
			{
				bPoteauCasse = CH->CasserPourEssai(FName(TEXT("LAMPADAIRE")), FVector(PoteauX, PoteauY, 0.0), 1, 800.0) == 1;
			}
			if (!CI->EstCasse(0) || CI->ASolide(0) || CH->ASolide(0))
			{
				return T > 10.0 ? Echouer(TEXT("le lampadaire cassé garde sa boîte (ou n'arrive pas chez l'invité)")) : false;
			}
			Suivante();
			return false;
		}
		case 3:
		{
			// l'invité repart : le lampadaire cassé ne l'arrête plus
			AHotPointPersonnage* InviteChezLui = InviteI.Get();
			if (!InviteChezLui)
			{
				return false;
			}
			if (T < 2.5)
			{
				InviteChezLui->AddMovementInput(FVector(0.0, 1.0, 0.0), 1.f);
				return false;
			}
			bPasseApresCasse = Invite->GetActorLocation().Y > PoteauY + 100.0 && InviteChezLui->GetActorLocation().Y > PoteauY + 100.0;
			Ecrire(FString::Printf(TEXT("lampadaire cassé : l'invité passe (serveur y = %.0f, chez lui %.0f ; poteau à %.0f)"),
				Invite->GetActorLocation().Y, InviteChezLui->GetActorLocation().Y, PoteauY));
			// les vitres : l'hôte à 6 m du mur, l'invité à pied devant W2
			Hote->SetActorLocation(FVector(0.0, MurY - 600.0, 100.0), false, nullptr, ETeleportType::TeleportPhysics);
			Invite->SetActorLocation(FVector(-600.0, MurY - 150.0, 100.0), false, nullptr, ETeleportType::TeleportPhysics);
			// un invité seul essaie de casser W1 chez lui (coude et coup) : le serveur décide, rien ne doit casser
			CI->CasserVitreAuCoude(CI->ObjetDeVitre(1), InviteChezLui);
			CI->FrapperVitre(FVector(600.0, MurY - 2.0, 200.0), FVector(0.0, 1.0, 0.0), InviteChezLui);
			Suivante();
			return false;
		}
		case 4:
		{
			// W0 : une balle de l'hôte à pied, à 6 m ; elle s'arrête sur la vitre ; la balle suivante passe et touche le mur
			if (T < 0.5)
			{
				return false;
			}
			// l'essai de l'invité seul (étape 0) n'a rien cassé, ni chez lui ni sur le serveur
			bTricheRefusee = !CI->EstCasse(CI->ObjetDeVitre(1)) && !CH->EstCasse(CH->ObjetDeVitre(1));
			bBalleW0 = Tirer(MH, Hote, FVector(0.0, MurY - 600.0, 200.0));
			bPasseW0 = !Tirer(MH, Hote, FVector(0.0, MurY - 600.0, 200.0)) && MurTouche(MH, Hote, FVector(0.0, MurY - 600.0, 200.0));
			bBalleW1 = Tirer(MH, Hote, FVector(600.0, MurY - 600.0, 200.0));
			// W3 : l'hôte tire de 30 m (balle perdue : pas de crime)
			Hote->SetActorLocation(FVector(1200.0, MurY - 3000.0, 100.0), false, nullptr, ETeleportType::TeleportPhysics);
			bBalleW3 = Tirer(MH, Hote, FVector(1200.0, MurY - 3000.0, 200.0));
			const int32 W3 = CI->ObjetDeVitre(3);
			Ecrire(FString::Printf(TEXT("balles de l'hôte : W0 %s, la suivante %s ; W1 %s ; W3 (30 m) %s ; W3 chez l'invité avant réception : %s"),
				bBalleW0 ? TEXT("cassée") : TEXT("RATÉE"), bPasseW0 ? TEXT("passe et touche le mur") : TEXT("ARRÊTÉE"),
				bBalleW1 ? TEXT("cassée") : TEXT("RATÉE"), bBalleW3 ? TEXT("cassée") : TEXT("RATÉE"), CI->EstCasse(W3) ? TEXT("cassée") : TEXT("intacte")));
			Suivante();
			return false;
		}
		case 5:
		{
			// W2 : la cible de E de l'invité (posée par le serveur, chez lui seulement) vise W2 ; il la casse au coude
			AHotPointVitreProche* Cible = CH->VitreProcheDe(Cast<APlayerController>(Invite->GetController()));
			const int32 W2 = CH->ObjetDeVitre(2);
			int32 CiblesChezLui = 0;
			bool bDisponibleChezLui = false;
			for (TActorIterator<AHotPointVitreProche> It(MI); It; ++It)
			{
				++CiblesChezLui;
				bDisponibleChezLui |= It->EstDisponible() && InviteI.IsValid() && It->DonnerInfoInteraction(InviteI.Get()).bDisponible;
			}
			if (!Cible || Cible->GetObjet() != W2 || !bDisponibleChezLui)
			{
				return T > 10.0 ? Echouer(FString::Printf(TEXT("la cible de E de l'invité ne vise pas W2 (serveur : %s ; chez lui : %d cible(s), disponible : %s)"),
					Cible ? *FString::FromInt(Cible->GetObjet()) : TEXT("aucune"), CiblesChezLui, bDisponibleChezLui ? TEXT("oui") : TEXT("non"))) : false;
			}
			CiblesChezLuiVues = CiblesChezLui;
			const FHotPointInfoInteraction Info = Cible->DonnerInfoInteraction(Invite);
			Ecrire(FString::Printf(TEXT("cible de E de l'invité : W2, « %s », %.1f s ; %d cible(s) chez lui (la sienne seulement)"),
				*Info.Message.ToString(), Info.DureeMaintienS, CiblesChezLui));
			Cible->DebutMaintien(Invite);
			Cible->Interagir(Invite);
			Cible->FinMaintien(Invite, true);
			Suivante();
			return false;
		}
		case 6:
		{
			// l'invité reçoit les 4 vitres cassées (et leurs plaques de verre brisé)
			int32 Cassees = 0;
			for (int32 V = 0; V < 4; ++V)
			{
				Cassees += CI->EstCasse(CI->ObjetDeVitre(V)) ? 1 : 0;
			}
			if (Cassees < 4 || CI->PlaquesPosees() < 4)
			{
				return T > 10.0 ? Echouer(FString::Printf(TEXT("l'invité ne voit que %d vitres cassées sur 4 (%d plaques)"), Cassees, CI->PlaquesPosees())) : false;
			}
			Ecrire(FString::Printf(TEXT("chez l'invité : 4 vitres cassées sur 4, %d plaques de verre brisé, %.1f s après les coups"), CI->PlaquesPosees(), T));
			// on s'éloigne : les vitres peuvent revenir (personne à moins de 100 m)
			Hote->SetActorLocation(FVector(0.0, -15000.0, 100.0), false, nullptr, ETeleportType::TeleportPhysics);
			Invite->SetActorLocation(FVector(0.0, -16000.0, 100.0), false, nullptr, ETeleportType::TeleportPhysics);
			Suivante();
			return false;
		}
		case 7:
		{
			// le retour : les 4 vitres reviennent chez les deux, plus aucune plaque, et la balle s'arrête de nouveau sur W0
			int32 Cassees = 0;
			for (int32 V = 0; V < 4; ++V)
			{
				Cassees += CH->EstCasse(CH->ObjetDeVitre(V)) || CI->EstCasse(CI->ObjetDeVitre(V)) ? 1 : 0;
			}
			if (Cassees > 0 || CI->PlaquesPosees() > 0 || CH->PlaquesPosees() > 0)
			{
				return T > 15.0 ? Echouer(FString::Printf(TEXT("les vitres ne reviennent pas (%d encore cassées)"), Cassees)) : false;
			}
			TempsRetour = T;
			const FHitResult Coup = Viser(MH, Hote, FVector(0.0, MurY - 600.0, 200.0));
			bArretApresRetour = Coup.GetActor() == CH->GetPorteurVitres();
			Conclure(*CH);
			return true;
		}
		default:
			return true;
		}
	}

private:
	bool Echouer(const FString& Message)
	{
		Test->AddError(FString::Printf(TEXT("Vitres (réseau) : %s"), *Message));
		bEchec = true;
		Ecrire(TEXT("ÉCHEC : ") + Message);
		Enregistrer();
		return true;
	}

	void Ecrire(const FString& Texte)
	{
		UE_LOG(LogTemp, Display, TEXT("TM3e vitres %s"), *Texte);
		Test->AddInfo(Texte);
		Bilan.Add(Texte);
	}

	void Enregistrer()
	{
		FPlatformFileManager::Get().GetPlatformFile().CreateDirectoryTree(*HotPointCasseVitresEssai::Dossier());
		FFileHelper::SaveStringArrayToFile(Bilan, *(HotPointCasseVitresEssai::Dossier() / TEXT("vitres_reseau.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}

	void Suivante()
	{
		++Etape;
		DebutEtape = FPlatformTime::Seconds();
	}

	/** La trace d'un tir (comme UHotPointArmes::ServeurTirer : ECC_Visibility, le tireur ignoré) depuis Depart vers le mur */
	FHitResult Viser(UWorld* Monde, AActor* Tireur, const FVector& Depart) const
	{
		FHitResult Coup;
		FCollisionQueryParams Requete(SCENE_QUERY_STAT(EssaiVitre), false, Tireur);
		Monde->LineTraceSingleByChannel(Coup, Depart, Depart + FVector(0.0, 5000.0, 0.0), ECC_Visibility, Requete);
		return Coup;
	}

	/** Un tir : si la trace touche un acteur cible des balles, il reçoit la balle ; vrai si c'est la collision des vitres */
	bool Tirer(UWorld* Monde, AActor* Tireur, const FVector& Depart) const
	{
		const FHitResult Coup = Viser(Monde, Tireur, Depart);
		AActor* Acteur = Coup.GetActor();
		if (!Acteur || !Acteur->GetClass()->ImplementsInterface(UHotPointCibleBalle::StaticClass()))
		{
			return false;
		}
		Cast<IHotPointCibleBalle>(Acteur)->RecevoirBalle(0.5f, Tireur, Coup);
		return Cast<AHotPointCasseVitres>(Acteur) != nullptr;
	}

	bool MurTouche(UWorld* Monde, AActor* Tireur, const FVector& Depart) const
	{
		const FHitResult Coup = Viser(Monde, Tireur, Depart);
		return Coup.bBlockingHit && Cast<AStaticMeshActor>(Coup.GetActor()) != nullptr;
	}

	void Preparer()
	{
		for (const FWorldContext& Contexte : GEngine->GetWorldContexts())
		{
			UWorld* W = Contexte.World();
			if (!W || Contexte.WorldType != EWorldType::PIE)
			{
				continue;
			}
			if (W->GetNetMode() == NM_ListenServer)
			{
				MondeH = W;
			}
			else if (W->GetNetMode() == NM_Client)
			{
				MondeI = W;
			}
		}
		UWorld* MH = MondeH.Get();
		UWorld* MI = MondeI.Get();
		if (!MH || !MI || MH->GetTimeSeconds() < 3.0)
		{
			return;
		}
		for (FConstPlayerControllerIterator It = MH->GetPlayerControllerIterator(); It; ++It)
		{
			APlayerController* PC = It->Get();
			AHotPointPersonnage* P = PC ? Cast<AHotPointPersonnage>(PC->GetPawn()) : nullptr;
			(PC && PC->IsLocalController() ? HoteH : InviteH) = P;
		}
		for (FConstPlayerControllerIterator It = MI->GetPlayerControllerIterator(); It; ++It)
		{
			if (APlayerController* PC = It->Get())
			{
				InviteI = Cast<AHotPointPersonnage>(PC->GetPawn());
			}
		}
		if (!HoteH.IsValid() || !InviteH.IsValid() || !InviteI.IsValid())
		{
			return;
		}
		if (UHotPointEvenements* Canal = UHotPointEvenements::Get(MH))
		{
			Evenements = Canal;
			Abonnement = Canal->OnCrime.AddLambda([this](const FHotPointCrime& Crime)
			{
				if (Crime.Acte == FName(TEXT("VITRE_BRISEE")))
				{
					CrimesLieux.Add(Crime.Lieu);
				}
			});
		}
		bPret = true;
		DebutEssai = FPlatformTime::Seconds();
		DebutEtape = DebutEssai;
	}

	void Conclure(const UHotPointCasseSousSysteme& CH)
	{
		using namespace HotPointCasseVitresEssai;
		const FHotPointCasseMesures& M = CH.GetMesures();
		auto Crime = [this](double X)
		{
			return CrimesLieux.ContainsByPredicate([X](const FVector& L) { return FMath::Abs(L.X - X) < 1.0; });
		};
		Ecrire(FString::Printf(TEXT("serveur : %d vitres cassées par balle, %d au coude, %d par voiture ; crimes « vitre brisée » : %d (W0 %s, W2 %s, W1 %s, W3 %s) ; retour %.1f s après l'éloignement ; balle de nouveau arrêtée sur W0 : %s"),
			M.VitresBalle, M.VitresCoude, M.VitresVoiture, CrimesLieux.Num(), Crime(0.0) ? TEXT("oui") : TEXT("non"), Crime(-600.0) ? TEXT("oui") : TEXT("non"),
			Crime(600.0) ? TEXT("oui") : TEXT("non"), Crime(1200.0) ? TEXT("oui") : TEXT("non"), TempsRetour, bArretApresRetour ? TEXT("oui") : TEXT("non")));
		Enregistrer();
		Test->TestTrue(TEXT("Vitres : la balle s'arrête sur la vitre et la casse (W0, W1, W3)"), bBalleW0 && bBalleW1 && bBalleW3);
		Test->TestTrue(TEXT("Vitres : la balle suivante passe par la vitre cassée et touche le mur"), bPasseW0);
		Test->TestTrue(TEXT("Vitres : un invité seul ne casse rien (le serveur décide)"), bTricheRefusee);
		Test->TestTrue(TEXT("Vitres : la cible de E de l'invité n'existe que chez lui"), CiblesChezLuiVues == 1);
		Test->TestTrue(TEXT("Vitres : 3 balles et 1 coude comptés sur le serveur"), M.VitresBalle == 3 && M.VitresCoude == 1);
		Test->TestTrue(TEXT("Vitres : crime « vitre brisée » pour la vitrine à 6 m (balle) et au coude, pas pour le rez-de-chaussée ni de loin"),
			CrimesLieux.Num() == 2 && Crime(0.0) && Crime(-600.0) && !Crime(600.0) && !Crime(1200.0));
		Test->TestTrue(TEXT("Vitres : elles reviennent chez les deux, et la balle s'y arrête de nouveau"), bArretApresRetour);
		Test->TestTrue(TEXT("Solides à pied : la boîte du lampadaire est posée chez les deux, et l'invité s'arrête devant (chez lui et sur le serveur)"), bSolideDesDeux && bArreteDevant);
		Test->TestTrue(TEXT("Solides à pied : cassé, le lampadaire ne l'arrête plus"), bPoteauCasse && bPasseApresCasse);
	}

	FAutomationTestBase* Test;
	TWeakObjectPtr<UWorld> MondeH;
	TWeakObjectPtr<UWorld> MondeI;
	TWeakObjectPtr<AHotPointPersonnage> HoteH;
	TWeakObjectPtr<AHotPointPersonnage> InviteH;
	TWeakObjectPtr<AHotPointPersonnage> InviteI;
	TWeakObjectPtr<UHotPointEvenements> Evenements;
	FDelegateHandle Abonnement;
	TArray<FVector> CrimesLieux;
	bool bPret = false;
	bool bEchec = false;
	bool bBalleW0 = false;
	bool bPasseW0 = false;
	bool bBalleW1 = false;
	bool bBalleW3 = false;
	bool bTricheRefusee = false;
	bool bArretApresRetour = false;
	bool bSolideDesDeux = false;
	bool bArreteDevant = false;
	bool bPoteauCasse = false;
	bool bDeplacementRecu = false;
	bool bPasseApresCasse = false;
	double YServeurDevant = 0.0;
	double YInviteDevant = 0.0;
	int32 CiblesChezLuiVues = 0;
	int32 Etape = 0;
	double DebutReel = FPlatformTime::Seconds();
	double DebutEssai = 0.0;
	double DebutEtape = 0.0;
	double TempsRetour = 0.0;
	TArray<FString> Bilan;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTM3VitresReseauTest, "HotPoint.TM3.Vitres.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTM3VitresReseauTest::RunTest(const FString& Parameters)
{
	using namespace HotPointCasseVitresEssai;
	if (!CreerMonde(this))
	{
		return false;
	}
	FApp::SetUseFixedTimeStep(false);
	// le personnage de l'hôte posé sur le sol d'une carte jamais enregistrée (piège connu, HotPointT02sTest.cpp) : ce message ne compte pas
	AddExpectedMessagePlain(TEXT("Invalid LongPackageName \"StaticMeshActor_0\""), ELogVerbosity::Error, EAutomationExpectedMessageFlags::Contains, -1);

	ULevelEditorPlaySettings* Reglages = NewObject<ULevelEditorPlaySettings>();
	Reglages->SetPlayNetMode(PIE_ListenServer);
	Reglages->SetRunUnderOneProcess(true);
	Reglages->SetPlayNumberOfClients(2);
	Reglages->bLaunchSeparateServer = false;
	FLevelEditorPlayNetworkEmulationSettings& Emulation = Reglages->NetworkEmulationSettings;
	Emulation.bIsNetworkEmulationEnabled = true;
	Emulation.EmulationTarget = NetworkEmulationTarget::Client;
	Emulation.CurrentProfile = TEXT("Custom");
	Emulation.OutPackets.MinLatency = RetardParSensMs;
	Emulation.OutPackets.MaxLatency = RetardParSensMs;
	Emulation.OutPackets.PacketLossPercentage = PertesPct;
	Emulation.InPackets.MinLatency = RetardParSensMs;
	Emulation.InPackets.MaxLatency = RetardParSensMs;
	Emulation.InPackets.PacketLossPercentage = PertesPct;
	Reglages->AddToRoot(); // relâché par FHotPointDemarrerPIE

	FRequestPlaySessionParams Parametres;
	Parametres.EditorPlaySettings = Reglages;
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointVitresForcees(true));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointCasseVitresReseau(this));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointVitresForcees(false));
	return true;
}

#endif // WITH_AUTOMATION_TESTS && WITH_EDITOR
