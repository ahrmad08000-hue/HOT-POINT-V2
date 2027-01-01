// Essais du salon (S14 salon, fiche TASKS/TL1-salon-boutique.md, question 4 « Fini quand »).
//   HotPoint.TL1.Donnees      : Data/Boutique.csv, Salon.csv, Armure.csv cohérents avec les armes (S8), les objets du sac (S6),
//                               les soins (S5) et les voitures jouables (S2) ; un kit et une voiture de départ par camp ; plafonds.
//   HotPoint.TL1.Reseau       : 2 joueurs (hôte + invité), 50 ms par sens, 1 % de pertes : l'invité achète (le serveur vérifie niveau,
//                               prix, monnaie, camp), un tricheur est refusé (niveau, camp, objet non possédé, plafond), il choisit,
//                               lance, et apparaît en partie avec son arme, son gilet, ses soins, ses munitions et sa voiture à côté ;
//                               vu pareil chez lui ; la réserve est relue de la sauvegarde (Narrative Pro).
//   HotPoint.TL1.ServeurDedie : le même chemin avec un serveur dédié.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "Editor.h"
#include "FileHelpers.h"
#include "PlayInEditorDataTypes.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "HotPoint.h"
#include "Core/HotPointEtatJoueur.h"
#include "Data/HotPointTablesJeu.h"
#include "Equipement/HotPointArmure.h"
#include "Player/HotPointJeuGameMode.h"
#include "Player/HotPointPersonnage.h"
#include "Police/HotPointPolice.h"
#include "Sac/HotPointSac.h"
#include "Salon/HotPointBoutique.h"
#include "Salon/HotPointSalon.h"
#include "UI/HotPointTextes.h"
#include "Weapons/HotPointMods.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Weapons/HotPointArmeAuSol.h"
#include "Weapons/HotPointArmes.h"

namespace HotPointTL1
{
	static const TCHAR* Carte = TEXT("/Game/Maps/L_Quartier_Proto");
	static constexpr double DureeMaxEtapeS = 60.0;
	static constexpr double DelaiReseauS = 1.5;

	static void Ecrire(const FString& Ligne)
	{
		UE_LOG(LogHotPoint, Display, TEXT("TL1 : %s"), *Ligne);
	}

	static TSet<FString> ColonneCsv(const TCHAR* Fichier, const TCHAR* Colonne)
	{
		TSet<FString> Valeurs;
		TArray<TMap<FString, FString>> Lignes;
		HotPointUI::LireCsv(Fichier, Lignes);
		for (const TMap<FString, FString>& L : Lignes)
		{
			Valeurs.Add(HotPointUI::Chaine(L, Colonne));
		}
		return Valeurs;
	}
}

// ============================================================================================================
// Données
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTL1DonneesTest, "HotPoint.TL1.Donnees", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTL1DonneesTest::RunTest(const FString& Parameters)
{
	HotPointBoutique::Recharger();
	const TArray<FHotPointArticle>& Articles = HotPointBoutique::Articles();
	TestTrue(TEXT("Data/Boutique.csv lue (au moins 40 articles)"), Articles.Num() >= 40);
	const TSet<FString> ObjetsSac = HotPointTL1::ColonneCsv(TEXT("Data/SacObjets.csv"), TEXT("Name"));
	const TSet<FString> Voitures = HotPointTL1::ColonneCsv(TEXT("Data/VoituresJouables.csv"), TEXT("id"));
	TSet<FName> Noms;
	int32 VoituresDepart[3] = { 0, 0, 0 };
	for (const FHotPointArticle& A : Articles)
	{
		TestFalse(FString::Printf(TEXT("%s : nom unique"), *A.Nom.ToString()), Noms.Contains(A.Nom));
		Noms.Add(A.Nom);
		TestTrue(FString::Printf(TEXT("%s : prix nul seulement pour le kit"), *A.Nom.ToString()), A.bKit == (A.Prix == 0));
		TestFalse(FString::Printf(TEXT("%s : nom affiché"), *A.Nom.ToString()), A.NomAffiche.IsEmpty());
		switch (A.Categorie)
		{
		case EHotPointCategorieArticle::Arme:
		{
			FHotPointLigneArme Ligne;
			TestTrue(FString::Printf(TEXT("%s : arme %s dans Data/Armes.csv"), *A.Nom.ToString(), *A.Objet.ToString()), HotPointTablesJeu::TrouverArme(A.Objet, Ligne));
			TestTrue(FString::Printf(TEXT("%s : arme payée en argent sale par les voleurs (marché noir, TL1 L1)"), *A.Nom.ToString()), A.Camp != 1 || A.bSale);
			break;
		}
		case EHotPointCategorieArticle::Munitions:
			TestTrue(FString::Printf(TEXT("%s : calibre LEGER ou LOURD"), *A.Nom.ToString()), A.Objet == TEXT("LEGER") || A.Objet == TEXT("LOURD"));
			break;
		case EHotPointCategorieArticle::Gilet:
		case EHotPointCategorieArticle::Plaque:
		{
			FHotPointLigneArmure Ligne;
			TestTrue(FString::Printf(TEXT("%s : ligne %s dans Data/Armure.csv"), *A.Nom.ToString(), *A.Objet.ToString()), UHotPointArmure::TrouverLigne(A.Objet, Ligne));
			break;
		}
		case EHotPointCategorieArticle::Soin:
		case EHotPointCategorieArticle::Outil:
			TestTrue(FString::Printf(TEXT("%s : objet %s dans Data/SacObjets.csv"), *A.Nom.ToString(), *A.Objet.ToString()), ObjetsSac.Contains(A.Objet.ToString()));
			break;
		case EHotPointCategorieArticle::Voiture:
			TestTrue(FString::Printf(TEXT("%s : voiture %s dans Data/VoituresJouables.csv"), *A.Nom.ToString(), *A.Objet.ToString()), Voitures.Contains(A.Objet.ToString()));
			TestFalse(FString::Printf(TEXT("%s : une voiture appartient à un camp"), *A.Nom.ToString()), A.Camp == 0);
			if (A.bKit)
			{
				++VoituresDepart[A.Camp];
			}
			TestFalse(FString::Printf(TEXT("%s : une voiture se paie en argent propre"), *A.Nom.ToString()), A.bSale);
			break;
		case EHotPointCategorieArticle::Accessoire:
			TestTrue(FString::Printf(TEXT("%s : accessoire %s dans Data/Mods.csv"), *A.Nom.ToString(), *A.Objet.ToString()), HotPointMods::Trouver(A.Objet) != nullptr && A.Nom == A.Objet);
			break;
		default:
			AddError(FString::Printf(TEXT("%s : catégorie inconnue"), *A.Nom.ToString()));
		}
	}
	TestEqual(TEXT("une voiture de départ gratuite pour les voleurs"), VoituresDepart[1], 1);
	TestEqual(TEXT("une voiture de départ gratuite pour la police"), VoituresDepart[2], 1);
	TestNotNull(TEXT("le pistolet est dans le kit de base"), HotPointBoutique::Trouver(TEXT("ARME_PISTOLET")));
	TestEqual(TEXT("plafond au niveau 1 (GAME_DESIGN §7 point 3)"), HotPointBoutique::Plafond(1), 300);
	TestEqual(TEXT("plafond au niveau 10"), HotPointBoutique::Plafond(10), 1200);
	TestEqual(TEXT("plafond borné"), HotPointBoutique::Plafond(100), 3000);
	return true;
}

// ============================================================================================================
// Le chemin principal à 2 joueurs
// ============================================================================================================

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FHotPointTL1RemettreMode, TWeakObjectPtr<AWorldSettings>, ReglagesCarte, TSubclassOf<AGameModeBase>, ModeAvant);
bool FHotPointTL1RemettreMode::Update()
{
	if (AWorldSettings* Reglages = ReglagesCarte.Get())
	{
		Reglages->DefaultGameMode = ModeAvant;
	}
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(0);
	}
	return true;
}

class FHotPointTL1Commande : public IAutomationLatentCommand
{
public:
	FHotPointTL1Commande(FAutomationTestBase* InTest, bool bInDedie) : Test(InTest), bDedie(bInDedie) {}

	virtual bool Update() override
	{
		const double Maintenant = FPlatformTime::Seconds();
		if (Etape == 0)
		{
			if (Maintenant - DebutReel > 120.0)
			{
				Test->AddError(TEXT("La partie en réseau n'est pas prête après 120 s"));
				return true;
			}
			if (!Trouver() || ++ImagesAttente < 60)
			{
				return false;
			}
			if (UHotPointPolice* Central = UHotPointPolice::Get(MondeS.Get()))
			{
				Central->DefinirPlacesPourTest(0);
			}
			Passer(Maintenant);
		}
		if (!MondeS.IsValid() || !MondeC.IsValid() || !PCS.IsValid())
		{
			Test->AddError(TEXT("Une des parties a disparu"));
			return true;
		}
		const double Depuis = Maintenant - DebutEtape;
		if (Depuis > HotPointTL1::DureeMaxEtapeS)
		{
			Test->AddError(FString::Printf(TEXT("Étape %d trop longue"), Etape));
			return true;
		}
		UHotPointSalon* SalonS = UHotPointSalon::De(PCS.Get());
		UHotPointSalon* SalonC = PCC.IsValid() ? UHotPointSalon::De(PCC.Get()) : nullptr;
		switch (Etape)
		{
		case 1:
		{
			// le salon est posé par le serveur sur l'état de l'invité et répliqué chez lui ; profil neuf, niveau 10, argent
			if (!SalonS || !SalonC)
			{
				return Depuis > 10.0 ? Echec(TEXT("salon absent chez le serveur ou chez l'invité")) : false;
			}
			UGameplayStatics::DeleteGameInSlot(SalonS->CaseSauvegarde(), 0);
			SalonS->ServeurProfilNeuf();
			SalonS->ServeurDefinirNiveau(false, 10);
			SalonS->ServeurDonnerArgent(10000, 10000);
			Passer(Maintenant);
			return false;
		}
		case 2:
		{
			if ((SalonC->GetArgentSale() != 10000 || SalonC->GetNiveau(false) != 10) && Depuis < 10.0)
			{
				return false;
			}
			Verifier(SalonC->GetArgentSale() == 10000 && SalonC->GetArgentPropre() == 10500 && SalonC->GetNiveau(false) == 10,
				TEXT("invité : il reçoit son niveau et son argent (sale 10 000, propre 500 + 10 000)"));
			// un autre joueur ne reçoit pas le profil de l'invité
			if (!bDedie)
			{
				for (APlayerState* Autre : MondeC->GetGameState()->PlayerArray)
				{
					if (Autre != PCC->PlayerState)
					{
						const UHotPointSalon* SalonAutre = Autre ? Autre->FindComponentByClass<UHotPointSalon>() : nullptr;
						Verifier(!SalonAutre || (SalonAutre->GetArgentSale() == 0 && SalonAutre->GetReserve().Num() == 0),
							TEXT("le profil de l'hôte n'est pas envoyé à l'invité (propriétaire seul)"));
					}
				}
			}
			for (const TCHAR* Article : { TEXT("ARME_MITRAILLETTE_V"), TEXT("GILET_CIVIL_2"), TEXT("SOIN_PANSEMENT"), TEXT("SOIN_PANSEMENT"),
				TEXT("MUN_LEGER_V"), TEXT("VOITURE_car_047") })
			{
				SalonC->DemanderAchat(Article);
			}
			Passer(Maintenant);
			return false;
		}
		case 3:
		{
			if ((SalonS->Possede(TEXT("VOITURE_car_047")) == 0 || Depuis < HotPointTL1::DelaiReseauS) && Depuis < 15.0)
			{
				return false;
			}
			Verifier(SalonS->Possede(TEXT("ARME_MITRAILLETTE_V")) == 1 && SalonS->Possede(TEXT("GILET_CIVIL_2")) == 1 && SalonS->Possede(TEXT("SOIN_PANSEMENT")) == 2
				&& SalonS->Possede(TEXT("MUN_LEGER_V")) == 1 && SalonS->Possede(TEXT("VOITURE_car_047")) == 1,
				TEXT("serveur : les 6 achats demandés par l'invité sont dans sa réserve"));
			Verifier(SalonS->GetArgentSale() == 10000 - 300 - 20 && SalonS->GetArgentPropre() == 10500 - 200 - 2 * 20 - (600 + 148),
				TEXT("serveur : argent sale débité des armes et munitions, argent propre du gilet, des soins, de la voiture et de ses papiers (600 + 8 % + 100)"));
			Verifier(SalonS->EnReserve(TEXT("VOITURE_car_047")) && SalonS->EnReserve(TEXT("VOITURE_car_047"))->Attente == 1, TEXT("serveur : la voiture est commandée, pas encore livrée (T103)"));
			SalonS->ServeurAvancerLivraisons();
			// le tricheur : niveau trop bas, mauvais camp, objet non possédé, plafond dépassé, deuxième voiture identique
			FString Raison;
			{ const bool bRefus = !SalonS->ServeurAcheter(TEXT("ARME_MITRAILLEUSE_V"), &Raison) && Raison.Contains(TEXT("niveau")); Verifier(bRefus, TEXT("refusé : mitrailleuse au niveau 10 (niveau 18 requis) : ") + Raison); }
			{ const bool bRefus = !SalonS->ServeurAcheter(TEXT("ARME_FUSIL_ASSAUT_P"), &Raison); Verifier(bRefus, TEXT("refusé : article de la police pour un voleur : ") + Raison); }
			{ const bool bRefus = !SalonS->ServeurAcheter(TEXT("VOITURE_car_047"), &Raison); Verifier(bRefus, TEXT("refusé : la même voiture deux fois : ") + Raison); }
			{ const bool bRefus = !SalonS->ServeurAcheter(TEXT("ARME_PISTOLET"), &Raison); Verifier(bRefus, TEXT("refusé : le kit de base ne s'achète pas : ") + Raison); }
			FHotPointChoixSalon Triche;
			Triche.Arme = TEXT("ARME_FUSIL_ASSAUT_V");
			{ const bool bRefus = !SalonS->ServeurChoisir(Triche, &Raison); Verifier(bRefus, TEXT("refusé : choisir une arme non possédée : ") + Raison); }
			SalonS->ServeurDefinirNiveau(false, 1);
			Choix.Arme = TEXT("ARME_MITRAILLETTE_V");
			Choix.Gilet = TEXT("GILET_CIVIL_2");
			Choix.Voiture = TEXT("VOITURE_car_047");
			FHotPointStock Pansements;
			Pansements.Article = TEXT("SOIN_PANSEMENT");
			Pansements.Quantite = 2;
			FHotPointStock Boite;
			Boite.Article = TEXT("MUN_LEGER_V");
			Boite.Quantite = 1;
			Choix.Objets.Add(Pansements);
			Choix.Objets.Add(Boite);
			{ const bool bRefus = !SalonS->ServeurChoisir(Choix, &Raison) && Raison.Contains(TEXT("plafond")); Verifier(bRefus, TEXT("refusé : au niveau 1, 530 $ dépassent le plafond de 300 $ : ") + Raison); }
			SalonS->ServeurDefinirNiveau(false, 10);
			// le joueur choisit et lance (demandes envoyées au serveur)
			SalonC->DemanderChoix(Choix);
			SalonC->DemanderLancer();
			Passer(Maintenant);
			return false;
		}
		case 4:
		{
			if ((!SalonS->EstDepartDemande() || Depuis < HotPointTL1::DelaiReseauS) && Depuis < 15.0)
			{
				return false;
			}
			Verifier(SalonS->EstDepartDemande() && SalonS->GetChoix().Arme == TEXT("ARME_MITRAILLETTE_V"), TEXT("serveur : choix retenu et départ demandé"));
			// le départ en partie : le personnage de l'invité réapparaît (comme à l'entrée en partie)
			APawn* Ancien = PCS->GetPawn();
			PCS->UnPossess();
			if (Ancien)
			{
				Ancien->Destroy();
			}
			if (AGameModeBase* Mode = MondeS->GetAuthGameMode())
			{
				Mode->RestartPlayer(PCS.Get());
			}
			Passer(Maintenant);
			return false;
		}
		case 5:
		{
			AHotPointPersonnage* PionS = Cast<AHotPointPersonnage>(PCS->GetPawn());
			if ((!PionS || !SalonS->EstApplique() || Depuis < 2.0 * HotPointTL1::DelaiReseauS) && Depuis < 20.0)
			{
				return false;
			}
			UHotPointArmes* ArmesS = UHotPointArmes::De(PionS);
			const UHotPointArmure* ArmureS = UHotPointArmure::De(PionS);
			const UHotPointSac* SacS = UHotPointSac::De(PionS);
			Verifier(SalonS->EstApplique(), TEXT("serveur : le choix est donné au nouveau personnage"));
			Verifier(ArmesS && ArmesS->Porte(TEXT("MITRAILLETTE")) && !ArmesS->Porte(HotPointTablesJeu::NomPistolet()) && ArmesS->Porte(HotPointTablesJeu::NomCouteau()),
				TEXT("serveur : couteau (repos) + mitraillette à la place du pistolet du kit"));
			Verifier(ArmesS && ArmesS->GetReserve() >= 24 + 36, FString::Printf(TEXT("serveur : réserve légère %d = 24 du kit (36 = chargeur 12 + réserve 24, GAME_DESIGN §6) + 36 de la boîte achetée"), ArmesS ? ArmesS->GetReserve() : -1));
			int32 PistoletsAuSol = 0;
			for (TActorIterator<AHotPointArmeAuSol> It(MondeS.Get()); It; ++It)
			{
				PistoletsAuSol += (PionS && It->GetArme() == HotPointTablesJeu::NomPistolet() && FVector::Dist(It->GetActorLocation(), PionS->GetActorLocation()) < 600.f) ? 1 : 0;
			}
			Verifier(PistoletsAuSol == 0, TEXT("serveur : aucun pistolet laissé au sol à l'apparition"));
			Verifier(ArmureS && ArmureS->GetGilet() == TEXT("GILET_CIVIL_2") && FMath::IsNearlyEqual(ArmureS->GetArmureMax(), 50.f), TEXT("serveur : gilet civil 2 porté, bouclier 50"));
			Verifier(SacS && SacS->GetContenu().Combien(TEXT("PANSEMENT")) >= 4, TEXT("serveur : les 2 pansements achetés s'ajoutent aux 2 du kit du sac"));
			AHotPointVoiture* Voiture = SalonS->GetVoitureDePartie();
			Verifier(Voiture && Voiture->GetNomVoiture() == TEXT("car_047") && PionS && FVector::Dist(Voiture->GetActorLocation(), PionS->GetActorLocation()) < 1500.f,
				TEXT("serveur : sa voiture du garage (car_047) posée à côté de lui"));
			Verifier(SalonS->Possede(TEXT("ARME_MITRAILLETTE_V")) == 0 && SalonS->Possede(TEXT("GILET_CIVIL_2")) == 0 && SalonS->Possede(TEXT("SOIN_PANSEMENT")) == 0
				&& SalonS->Possede(TEXT("MUN_LEGER_V")) == 0 && SalonS->Possede(TEXT("VOITURE_car_047")) == 1,
				TEXT("serveur : ce qui est emporté a quitté la réserve ; la voiture reste au garage (TL1 L6)"));
			Verifier(!SalonS->EstDepartDemande(), TEXT("serveur : départ consommé (une seule fois par partie)"));
			// chez l'invité : son personnage, son gilet, son arme, sa voiture
			AHotPointPersonnage* PionC = Cast<AHotPointPersonnage>(PCC->GetPawn());
			const UHotPointArmure* ArmureC = UHotPointArmure::De(PionC);
			UHotPointArmes* ArmesC = UHotPointArmes::De(PionC);
			Verifier(ArmureC && FMath::IsNearlyEqual(ArmureC->GetArmureMax(), 50.f), TEXT("invité : il voit son bouclier de 50"));
			Verifier(ArmesC && ArmesC->Porte(TEXT("MITRAILLETTE")), TEXT("invité : il porte sa mitraillette"));
			bool bVoitureC = false;
			for (TActorIterator<AHotPointVoiture> It(MondeC.Get()); It; ++It)
			{
				bVoitureC |= (Voiture && It->GetNomVoiture() == TEXT("car_047") && FVector::Dist(It->GetActorLocation(), Voiture->GetActorLocation()) < 300.f);
			}
			Verifier(bVoitureC, TEXT("invité : il voit sa voiture car_047 au même endroit"));
			// la sauvegarde : on oublie le profil et on le relit (Narrative Pro)
			const int32 ArgentAvant = SalonS->GetArgentPropre();
			const int32 LignesAvant = SalonS->GetReserve().Num();
			SalonS->ServeurProfilNeuf();
			const bool bRelu = SalonS->ServeurCharger();
			Verifier(bRelu && SalonS->GetArgentPropre() == ArgentAvant && SalonS->GetReserve().Num() == LignesAvant && SalonS->Possede(TEXT("VOITURE_car_047")) == 1,
				TEXT("serveur : profil relu de la sauvegarde Narrative (argent, réserve, garage)"));
			// remise en état d'une voiture au moteur cassé (T104 : 4 % du prix, sans assurance)
			SalonS->ServeurVoitureAbimee(EHotPointEtatGarage::Detruite);
			FString Raison;
			{ const bool bRefus = !SalonS->ServeurChoisir(Choix, &Raison); Verifier(bRefus, TEXT("refusé : partir avec une voiture saisie avant sa remise en état : ") + Raison); }
			const int32 Propre = SalonS->GetArgentPropre();
			Verifier(SalonS->ServeurRemettreEnEtat(TEXT("VOITURE_car_047"), &Raison) && SalonS->GetArgentPropre() == Propre - 24, TEXT("remise en état payée (4 % de 600 $)"));
			UGameplayStatics::DeleteGameInSlot(SalonS->CaseSauvegarde(), 0);
			return true;
		}
		default:
			return true;
		}
	}

private:
	bool Echec(const FString& Quoi)
	{
		Test->AddError(Quoi);
		return true;
	}

	void Verifier(bool bVrai, const FString& Quoi) const
	{
		if (bVrai)
		{
			HotPointTL1::Ecrire(TEXT("vu : ") + Quoi);
		}
		else
		{
			Test->AddError(Quoi);
		}
	}

	void Passer(double Maintenant)
	{
		++Etape;
		DebutEtape = Maintenant;
	}

	bool Trouver()
	{
		for (const FWorldContext& Contexte : GEngine->GetWorldContexts())
		{
			UWorld* W = Contexte.World();
			if (Contexte.WorldType != EWorldType::PIE || !W)
			{
				continue;
			}
			const ENetMode Mode = W->GetNetMode();
			if (Mode == NM_ListenServer || Mode == NM_DedicatedServer)
			{
				MondeS = W;
			}
			else if (Mode == NM_Client)
			{
				MondeC = W;
			}
		}
		if (!MondeS.IsValid() || !MondeC.IsValid())
		{
			return false;
		}
		for (FConstPlayerControllerIterator It = MondeS->GetPlayerControllerIterator(); It; ++It)
		{
			APlayerController* PC = It->Get();
			if (PC && !PC->IsLocalController() && Cast<AHotPointPersonnage>(PC->GetPawn()))
			{
				PCS = PC;
			}
		}
		PCC = MondeC->GetFirstPlayerController();
		return PCS.IsValid() && PCC.IsValid() && PCC->GetPawn() != nullptr;
	}

	FAutomationTestBase* Test = nullptr;
	bool bDedie = false;
	int32 Etape = 0;
	int32 ImagesAttente = 0;
	double DebutReel = FPlatformTime::Seconds();
	double DebutEtape = 0.0;
	TWeakObjectPtr<UWorld> MondeS;
	TWeakObjectPtr<UWorld> MondeC;
	TWeakObjectPtr<APlayerController> PCS;
	TWeakObjectPtr<APlayerController> PCC;
	FHotPointChoixSalon Choix;
};

static bool HotPointTL1Demarrer(FAutomationTestBase* Test, bool bDedie)
{
	if (!Test->TestTrue(TEXT("Ouverture de la carte d'essai"), FEditorFileUtils::LoadMap(HotPointTL1::Carte, false, false)))
	{
		return false;
	}
	UWorld* MondeEditeur = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	AWorldSettings* ReglagesCarte = MondeEditeur ? MondeEditeur->GetWorldSettings() : nullptr;
	if (!Test->TestNotNull(TEXT("Réglages de la carte ouverte"), ReglagesCarte))
	{
		return false;
	}
	const TSubclassOf<AGameModeBase> ModeAvant = ReglagesCarte->DefaultGameMode;
	ReglagesCarte->DefaultGameMode = AHotPointJeuGameMode::StaticClass();
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		FApp::SetUseFixedTimeStep(false);
		MaxFps->Set(60);
	}

	ULevelEditorPlaySettings* Reglages = NewObject<ULevelEditorPlaySettings>();
	Reglages->SetPlayNetMode(bDedie ? PIE_Client : PIE_ListenServer);
	Reglages->SetRunUnderOneProcess(true);
	Reglages->SetPlayNumberOfClients(bDedie ? 1 : 2);
	Reglages->bLaunchSeparateServer = false;
	FLevelEditorPlayNetworkEmulationSettings& Emulation = Reglages->NetworkEmulationSettings;
	Emulation.bIsNetworkEmulationEnabled = true;
	Emulation.EmulationTarget = NetworkEmulationTarget::Client;
	Emulation.CurrentProfile = TEXT("Custom");
	Emulation.OutPackets.MinLatency = 50;
	Emulation.OutPackets.MaxLatency = 50;
	Emulation.OutPackets.PacketLossPercentage = 1;
	Emulation.InPackets.MinLatency = 50;
	Emulation.InPackets.MaxLatency = 50;
	Emulation.InPackets.PacketLossPercentage = 1;
	Reglages->AddToRoot(); // relâché par FHotPointDemarrerPIE

	FRequestPlaySessionParams Parametres;
	Parametres.EditorPlaySettings = Reglages;
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointTL1Commande(Test, bDedie));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointTL1RemettreMode(ReglagesCarte, ModeAvant));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTL1ReseauTest, "HotPoint.TL1.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTL1ReseauTest::RunTest(const FString& Parameters)
{
	return HotPointTL1Demarrer(this, false);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTL1DedieTest, "HotPoint.TL1.ServeurDedie", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTL1DedieTest::RunTest(const FString& Parameters)
{
	return HotPointTL1Demarrer(this, true);
}

#endif
