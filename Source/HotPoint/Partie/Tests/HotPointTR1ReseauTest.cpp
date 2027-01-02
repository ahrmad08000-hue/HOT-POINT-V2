// Essai réseau du chef d'orchestre (atelier B, lot 01) : HotPoint.TR1.Partie.Reseau
// Serveur dédié + 2 clients dans le même programme (PIE), 50 ms de retard par sens et 1 % de pertes chez les clients, sur une carte vide
// à nous (/Game/Partie/Tests/L_TR1_Partie, fabriquée par l'essai si elle manque) et sous le mode de jeu le plus nu du moteur
// (AGameModeBase : ni notre mode ni celui du pack) : la partie ne dépend d'aucun mode de jeu.
// Vérifie : le moment et le chrono arrivent aux deux clients (écart ≤ ecart_chrono_max_s), chaque client reçoit les annonces de tous,
// une annonce de la police n'arrive jamais sur la machine du voleur (ni son canal), et un client tricheur ne change rien.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Tests/AutomationCommon.h"
#include "Editor.h"
#include "PlayInEditorDataTypes.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "EngineUtils.h"
#include "Engine/NetDriver.h"
#include "IPAddress.h"
#include "FileHelpers.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/WorldSettings.h"
#include "HotPoint.h"
#include "Misc/PackageName.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "Partie/HotPointPartie.h"
#include "UI/HotPointInterfaceJeu.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointPartieEtat.h"
#include "Partie/HotPointViesPartie.h"
#include "Partie/HotPointCompteurPartie.h"
#include "Partie/HotPointDeconnexionPartie.h"
#include "Partie/HotPointReapparitionPartie.h"
#include "Piste/HotPointPiste.h"
#include "Pieges/HotPointPiege.h"
#include "Partie/Tests/HotPointTR1Outils.h"

namespace HotPointTR1Reseau
{
	static const TCHAR* Carte = TEXT("/Game/Partie/Tests/L_TR1_Partie");

	/** La carte vide de l'essai (une seule fois : elle est enregistrée dans Content/Partie/Tests) */
	static bool OuvrirCarte(FAutomationTestBase* Test)
	{
		if (!FPackageName::DoesPackageExist(Carte))
		{
			UWorld* Nouveau = UEditorLoadingAndSavingUtils::NewBlankMap(false);
			if (!Test->TestNotNull(TEXT("carte vide fabriquée"), Nouveau))
			{
				return false;
			}
			Nouveau->GetWorldSettings()->DefaultGameMode = AGameModeBase::StaticClass();
			if (!Test->TestTrue(TEXT("carte vide enregistrée"), UEditorLoadingAndSavingUtils::SaveMap(Nouveau, Carte)))
			{
				return false;
			}
		}
		if (!Test->TestTrue(TEXT("ouverture de la carte d'essai"), FEditorFileUtils::LoadMap(Carte, false, false)))
		{
			return false;
		}
		UWorld* MondeEditeur = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
		if (AWorldSettings* R = MondeEditeur ? MondeEditeur->GetWorldSettings() : nullptr)
		{
			R->DefaultGameMode = AGameModeBase::StaticClass();
		}
		return true;
	}

	struct FEssai
	{
		FAutomationTestBase* Test = nullptr;
		TWeakObjectPtr<UWorld> Serveur;
		TWeakObjectPtr<UWorld> ClientVoleur;
		TWeakObjectPtr<UWorld> ClientPolice;
		TWeakObjectPtr<APlayerState> EtatVoleurServeur;
		TWeakObjectPtr<APlayerState> EtatPoliceServeur;
		double Depuis = 0.0;
		FString IdentiteRetour;

		UHotPointPartie* PS() const { return UHotPointPartie::Get(Serveur.Get()); }
		UHotPointPartie* PV() const { return UHotPointPartie::Get(ClientVoleur.Get()); }
		UHotPointPartie* PP() const { return UHotPointPartie::Get(ClientPolice.Get()); }

		static int32 Recues(UHotPointPartie* P, FName Cle)
		{
			int32 N = 0;
			if (const AHotPointPartieJoueur* C = P ? P->GetCanal(nullptr) : nullptr)
			{
				for (const FHotPointAnnonce& A : C->GetRecues()) { N += A.Cle == Cle ? 1 : 0; }
			}
			return N;
		}
	};

	struct FEtape
	{
		FString Nom;
		TFunction<void(FEssai&)> Debut;
		TFunction<bool(FEssai&)> Boucle;
		double DureeMaxS = 20.0;
	};

	class FCommande : public IAutomationLatentCommand
	{
	public:
		FCommande(FAutomationTestBase* InTest, TArray<FEtape>&& InEtapes) : Etapes(MoveTemp(InEtapes)) { E.Test = InTest; }

		virtual bool Update() override
		{
			const double Maintenant = FPlatformTime::Seconds();
			if (!bPret)
			{
				if (Maintenant - Debut > 90.0)
				{
					E.Test->AddError(TEXT("la partie réseau n'est pas prête après 90 s"));
					return true;
				}
				bPret = Preparer();
				return false;
			}
			if (Index >= Etapes.Num())
			{
				return true;
			}
			FEtape& Etape = Etapes[Index];
			if (!bDebute)
			{
				bDebute = true;
				DebutEtape = Maintenant;
				UE_LOG(LogHotPoint, Display, TEXT("TR1 réseau : étape « %s »"), *Etape.Nom);
				if (Etape.Debut)
				{
					Etape.Debut(E);
				}
			}
			E.Depuis = Maintenant - DebutEtape;
			if (E.Depuis > Etape.DureeMaxS)
			{
				E.Test->AddError(FString::Printf(TEXT("étape « %s » trop longue (> %.0f s)"), *Etape.Nom, Etape.DureeMaxS));
				return true;
			}
			if (!Etape.Boucle || Etape.Boucle(E))
			{
				++Index;
				bDebute = false;
			}
			return false;
		}

	private:
		bool Preparer()
		{
			UWorld* S = nullptr;
			TArray<UWorld*> Clients;
			for (const FWorldContext& C : GEngine->GetWorldContexts())
			{
				UWorld* W = C.World();
				if (C.WorldType != EWorldType::PIE || !W)
				{
					continue;
				}
				if (W->GetNetMode() == NM_DedicatedServer)
				{
					S = W;
				}
				else if (W->GetNetMode() == NM_Client)
				{
					Clients.Add(W);
				}
			}
			if (!S || Clients.Num() < 2)
			{
				return false;
			}
			UHotPointPartie* P = UHotPointPartie::Get(S);
			if (!P || P->GetJoueurs().Num() < 2)
			{
				return false;
			}
			// chaque client : son contrôleur, son état, son canal et l'état de la partie reçus
			for (UWorld* W : Clients)
			{
				APlayerController* PC = W->GetFirstPlayerController();
				UHotPointPartie* PW = UHotPointPartie::Get(W);
				if (!PC || !PC->PlayerState || !PW || !PW->GetCanal(nullptr) || !PW->GetEtat())
				{
					return false;
				}
			}
			E.Serveur = S;
			E.ClientVoleur = Clients[0];
			E.ClientPolice = Clients[1];
			auto EtatServeur = [P](UWorld* W) -> APlayerState*
			{
				const int32 Id = W->GetFirstPlayerController()->PlayerState->GetPlayerId();
				for (APlayerState* J : P->GetJoueurs())
				{
					if (J->GetPlayerId() == Id)
					{
						return J;
					}
				}
				return nullptr;
			};
			E.EtatVoleurServeur = EtatServeur(Clients[0]);
			E.EtatPoliceServeur = EtatServeur(Clients[1]);
			return E.EtatVoleurServeur.IsValid() && E.EtatPoliceServeur.IsValid();
		}

		FEssai E;
		TArray<FEtape> Etapes;
		int32 Index = 0;
		bool bPret = false;
		bool bDebute = false;
		double Debut = FPlatformTime::Seconds();
		double DebutEtape = 0.0;
	};

	static TArray<FEtape> Etapes()
	{
		TArray<FEtape> R;

		R.Add({ TEXT("camps, départ et saut à 19:55"), [](FEssai& E)
		{
			E.PS()->ServeurDefinirCamp(E.EtatVoleurServeur.Get(), EHotPointEquipe::Bandit);
			E.PS()->ServeurDefinirCamp(E.EtatPoliceServeur.Get(), EHotPointEquipe::Police);
			E.Test->TestTrue(TEXT("serveur : départ"), E.PS()->ServeurDemarrer());
			E.Test->TestTrue(TEXT("serveur : saut à 19:55"), E.PS()->ServeurAllerA(1195.f));
		}, nullptr });

		R.Add({ TEXT("le SWAT arrive chez les deux clients, chrono commun"), nullptr, [](FEssai& E)
		{
			if (E.PV()->GetMoment() != EHotPointMomentPartie::Swat || E.PP()->GetMoment() != EHotPointMomentPartie::Swat
				|| FEssai::Recues(E.PV(), TEXT("SWAT")) < 1 || FEssai::Recues(E.PP(), TEXT("SWAT")) < 1)
			{
				return false;
			}
			const float Ecart = HotPointPartieDonnees::Reglage(TEXT("ecart_chrono_max_s"), 0.2f);
			const float HS = E.PS()->GetHeurePartieS();
			const float HV = E.PV()->GetHeurePartieS();
			const float HP = E.PP()->GetHeurePartieS();
			E.Test->AddInfo(FString::Printf(TEXT("Décalage horloge : voleur %.3f s, police %.3f s"), FMath::Abs(HV - HS), FMath::Abs(HP - HS)));
			E.Test->TestTrue(FString::Printf(TEXT("chrono du voleur à %.3f s du serveur (≤ %.1f)"), FMath::Abs(HV - HS), Ecart), FMath::Abs(HV - HS) <= Ecart);
			E.Test->TestTrue(FString::Printf(TEXT("chrono du policier à %.3f s du serveur (≤ %.1f)"), FMath::Abs(HP - HS), Ecart), FMath::Abs(HP - HS) <= Ecart);
			E.Test->TestEqual(TEXT("voleur : SWAT reçu une fois"), FEssai::Recues(E.PV(), TEXT("SWAT")), 1);
			E.Test->TestEqual(TEXT("policier : SWAT reçu une fois"), FEssai::Recues(E.PP(), TEXT("SWAT")), 1);
			E.Test->TestEqual(TEXT("SWAT_BIENTOT sauté (55 s de retard)"), FEssai::Recues(E.PV(), TEXT("SWAT_BIENTOT")), 0);
			return true;
		}, 20.0 });

		R.Add({ TEXT("une annonce de la police ne va qu'à la police"), [](FEssai& E)
		{
			E.Test->TestTrue(TEXT("serveur : annonce EXTRACTION_EN_COURS"), E.PS()->ServeurAnnoncer(TEXT("EXTRACTION_EN_COURS"), nullptr, TEXT("Port")));
		}, [](FEssai& E)
		{
			if (FEssai::Recues(E.PP(), TEXT("EXTRACTION_EN_COURS")) < 1 || E.Depuis < 1.5)
			{
				return false;
			}
			E.Test->TestEqual(TEXT("le voleur ne la reçoit pas"), FEssai::Recues(E.PV(), TEXT("EXTRACTION_EN_COURS")), 0);
			int32 Canaux = 0;
			for (TActorIterator<AHotPointPartieJoueur> It(E.ClientVoleur.Get()); It; ++It)
			{
				++Canaux;
				E.Test->TestTrue(TEXT("le seul canal chez le voleur est le sien"), It->GetEtatJoueur() == E.ClientVoleur->GetFirstPlayerController()->PlayerState);
			}
			E.Test->TestEqual(TEXT("un seul canal chez le voleur (pas celui du policier)"), Canaux, 1);
			return true;
		}, 10.0 });

		R.Add({ TEXT("client tricheur"), [](FEssai& E)
		{
			UHotPointPartie* T = E.PV();
			E.Test->TestFalse(TEXT("tricheur : AllerA refusé"), T->ServeurAllerA(2650.f));
			E.Test->TestFalse(TEXT("tricheur : départ refusé"), T->ServeurDemarrer());
			E.Test->TestFalse(TEXT("tricheur : vitesse refusée"), T->ServeurDefinirVitesse(100.f));
			E.Test->TestFalse(TEXT("tricheur : fin plus tôt refusée"), T->ServeurFinirTot(0.f));
			E.Test->TestFalse(TEXT("tricheur : annonce refusée"), T->ServeurAnnoncer(TEXT("BOUCLAGE")));
			if (AHotPointPartieEtat* Copie = T->GetEtat())
			{
				Copie->ServeurDefinir(EHotPointMomentPartie::Bouclage, 2650.f, true); // sa copie locale : refusé (pas l'autorité)
			}
			GEngine->Exec(E.ClientVoleur.Get(), TEXT("HotPoint.Partie.AllerA 44:00"));
			GEngine->Exec(E.ClientVoleur.Get(), TEXT("HotPoint.Partie.Vitesse 100"));
		}, [](FEssai& E)
		{
			if (E.Depuis < 2.0)
			{
				return false;
			}
			E.Test->TestEqual(TEXT("serveur toujours au SWAT"), E.PS()->GetMoment(), EHotPointMomentPartie::Swat);
			E.Test->TestTrue(TEXT("serveur toujours vers 20:00"), E.PS()->GetHeurePartieS() < 1260.f);
			E.Test->TestEqual(TEXT("vitesse du serveur inchangée"), E.PS()->GetVitesse(), 1.f);
			E.Test->TestEqual(TEXT("le tricheur voit toujours le SWAT"), E.PV()->GetMoment(), EHotPointMomentPartie::Swat);
			E.Test->TestTrue(TEXT("chrono du tricheur toujours celui du serveur"), FMath::Abs(E.PV()->GetHeurePartieS() - E.PS()->GetHeurePartieS()) <= 0.5f);
			E.Test->TestEqual(TEXT("le policier n'a reçu aucun bouclage"), FEssai::Recues(E.PP(), TEXT("BOUCLAGE")), 0);
			return true;
		}, 10.0 });

		R.Add({ TEXT("vies : le voleur voit les siennes, chaque camp ne voit que le sien"), [](FEssai& E)
		{
			E.Test->TestTrue(TEXT("serveur : le voleur meurt"), UHotPointViesPartie::Get(E.Serveur.Get())->ServeurSignalerMort(E.EtatVoleurServeur.Get(), EHotPointCauseVie::Agonie));
		}, [](FEssai& E)
		{
			const AHotPointPartieJoueur* CV = E.PV()->GetCanal(nullptr);
			const AHotPointPartieJoueur* CP = E.PP()->GetCanal(nullptr);
			if (!CV || !CP || CV->GetVies() != 3)
			{
				return false;
			}
			E.Test->TestEqual(TEXT("voleur : en attente de réapparition"), CV->GetEtatVie(), EHotPointEtatVie::AttenteRetour);
			E.Test->TestEqual(TEXT("voleur : liste de son camp = lui seul"), CV->GetEquipe().Num(), 1);
			E.Test->TestEqual(TEXT("policier : une vie renouvelable"), (int32)CP->GetVies(), 1);
			E.Test->TestEqual(TEXT("policier : liste de son camp = lui seul"), CP->GetEquipe().Num(), 1);
			// le compteur des camps, envoyé à tous : 1 voleur en jeu (en attente de réapparition), 1 joueur debout, sans patrouille
			const FHotPointCompteurCamps KV = E.PV()->GetCompteur();
			const FHotPointCompteurCamps KP = E.PP()->GetCompteur();
			E.Test->TestTrue(FString::Printf(TEXT("voleur : compteur Voleurs %d/%d · Police %d/%d"), KV.VoleursEnJeu, KV.VoleursPlaces, KV.PoliceDebout, KV.PolicePlaces),
				KV.VoleursEnJeu == 1 && KV.VoleursPlaces == 10 && KV.PoliceDebout == 1 && KV.PolicePlaces == 5);
			E.Test->TestTrue(TEXT("policier : même compteur"), KP == KV);
			return true;
		}, 10.0 });

		R.Add({ TEXT("vies : client tricheur"), [](FEssai& E)
		{
			UWorld* C = E.ClientVoleur.Get();
			APlayerState* Moi = C->GetFirstPlayerController()->PlayerState;
			if (UHotPointViesPartie* VC = UHotPointViesPartie::Get(C))
			{
				E.Test->TestFalse(TEXT("tricheur : se rendre une vie refusé"), VC->ServeurRetourEnJeu(Moi));
				E.Test->TestFalse(TEXT("tricheur : faire perdre une vie refusé"), VC->ServeurSignalerMort(Moi, EHotPointCauseVie::Agonie));
			}
			if (AHotPointPartieJoueur* Canal = E.PV()->GetCanal(nullptr))
			{
				Canal->ServeurDefinirVies(9, EHotPointEtatVie::EnJeu, {}); // sa copie locale : refusé (pas l'autorité)
			}
			if (UHotPointCompteurPartie* KC = UHotPointCompteurPartie::Get(C))
			{
				E.Test->TestFalse(TEXT("tricheur : extraction refusée"), KC->ServeurAjouterExtraction(Moi, 99999));
				E.Test->TestEqual(TEXT("tricheur : saisie refusée"), KC->ServeurSignalerSaisie(EHotPointSaisie::Direct, 99999), -1);
			}
			if (AHotPointPartieEtat* Copie = E.PV()->GetEtat())
			{
				FHotPointCompteurCamps Faux;
				Faux.DollarsVoleurs = 99999;
				Copie->ServeurDefinirCompteur(Faux); // refusé (pas l'autorité)
			}
		}, [](FEssai& E)
		{
			if (E.Depuis < 1.5)
			{
				return false;
			}
			E.Test->TestEqual(TEXT("serveur : toujours 3 vies au voleur"), UHotPointViesPartie::Get(E.Serveur.Get())->GetVies(E.EtatVoleurServeur.Get()), 3);
			E.Test->TestEqual(TEXT("chez le tricheur : toujours 3"), (int32)E.PV()->GetCanal(nullptr)->GetVies(), 3);
			E.Test->TestEqual(TEXT("serveur : 0 $ extrait"), UHotPointCompteurPartie::Get(E.Serveur.Get())->GetCompteur().DollarsVoleurs, 0);
			E.Test->TestEqual(TEXT("chez le tricheur : 0 $"), E.PV()->GetCompteur().DollarsVoleurs, 0);
			return true;
		}, 10.0 });

		R.Add({ TEXT("réapparition : l'écran de retour chez le voleur, « Valider » tôt, réapparition à 10 s"), [](FEssai& E)
		{
			AHotPointPartieJoueur* Canal = E.PV()->GetCanal(nullptr);
			const FHotPointRetour R = Canal ? Canal->GetRetour() : FHotPointRetour();
			E.Test->TestTrue(TEXT("voleur : écran de retour ouvert chez lui"), R.bEnAttente && R.bEcran);
			E.Test->TestTrue(TEXT("voleur : minuteur 10 s / 20 s"), FMath::IsNearlyEqual(R.ValiderDesA - R.OuvertA, 10.f) && FMath::IsNearlyEqual(R.OfficeA - R.OuvertA, 20.f));
			if (Canal)
			{
				Canal->ServerValiderRetour(); // l'intention du client, tôt : gardée, la réapparition reste à 10 s
			}
		}, [](FEssai& E)
		{
			const UHotPointReapparitionPartie* RS = UHotPointReapparitionPartie::Get(E.Serveur.Get());
			const FHotPointRetour* R = RS ? RS->GetRetour(E.EtatVoleurServeur.Get()) : nullptr;
			const UHotPointViesPartie* VS = UHotPointViesPartie::Get(E.Serveur.Get());
			if (!R || !VS)
			{
				return false;
			}
			const float Heure = UHotPointPartie::Get(E.Serveur.Get())->GetHeurePartieS();
			if (VS->GetEtat(E.EtatVoleurServeur.Get()) == EHotPointEtatVie::AttenteRetour)
			{
				return false; // attendre la réapparition (10 s après l'ouverture)
			}
			E.Test->TestTrue(TEXT("validation du client reçue par le serveur"), R->bValide);
			E.Test->TestTrue(FString::Printf(TEXT("réapparu à 10 s et pas avant (%.2f s après l'ouverture)"), Heure - R->OuvertA), Heure - R->OuvertA >= 9.9f && Heure - R->OuvertA < 15.f);
			return true;
		}, 20.0 });

		R.Add({ TEXT("réapparition : « Valider » d'un tricheur hors de l'écran"), [](FEssai& E)
		{
			if (AHotPointPartieJoueur* Canal = E.PV()->GetCanal(nullptr))
			{
				Canal->ServerValiderRetour();
				Canal->ServeurDefinirRetour(FHotPointRetour()); // sa copie locale : refusé
			}
		}, [](FEssai& E)
		{
			if (E.Depuis < 1.5)
			{
				return false;
			}
			E.Test->TestEqual(TEXT("serveur : le voleur reste en jeu"), UHotPointViesPartie::Get(E.Serveur.Get())->GetEtat(E.EtatVoleurServeur.Get()), EHotPointEtatVie::EnJeu);
			E.Test->TestEqual(TEXT("serveur : toujours 3 vies"), UHotPointViesPartie::Get(E.Serveur.Get())->GetVies(E.EtatVoleurServeur.Get()), 3);
			return true;
		}, 10.0 });

		R.Add({ TEXT("piste : la police voit tout, le voleur seulement son point, jamais le lieu ni l'alarme silencieuse"), [](FEssai& E)
		{
			UHotPointPiste* Pi = UHotPointPiste::Get(E.Serveur.Get());
			Pi->ServeurDefinirPalier(E.EtatVoleurServeur.Get(), 2); // sans alerte ni traque : le point reste celui des alarmes
			FHotPointSignalement S;
			S.Source = TEXT("ALARME_LIEU");
			S.Suspect = E.EtatVoleurServeur.Get();
			S.Position = FVector(1000.f, 0.f, 0.f);
			S.Lieu = TEXT("SUPERETTE_QUAI");
			E.Test->TestTrue(TEXT("serveur : alarme du lieu"), Pi->ServeurSignaler(S));
		}, [](FEssai& E)
		{
			const UHotPointPiste* PV = UHotPointPiste::Get(E.ClientVoleur.Get());
			const UHotPointPiste* PP = UHotPointPiste::Get(E.ClientPolice.Get());
			const TArray<FHotPointPointChaud>* RV = PV ? PV->GetPointsRecus() : nullptr;
			const TArray<FHotPointPointChaud>* RP = PP ? PP->GetPointsRecus() : nullptr;
			if (!RV || !RP || RV->Num() < 1 || RP->Num() < 1)
			{
				return false;
			}
			E.Test->TestEqual(TEXT("police : le lieu exact"), (*RP)[0].Lieu, FName(TEXT("SUPERETTE_QUAI")));
			E.Test->TestTrue(TEXT("voleur : son point, sans le lieu"), RV->Num() == 1 && (*RV)[0].Lieu.IsNone());
			int32 Canaux = 0;
			for (TActorIterator<AHotPointPisteJoueur> It(E.ClientVoleur.Get()); It; ++It)
			{
				++Canaux;
			}
			E.Test->TestEqual(TEXT("voleur : un seul canal de piste (le sien)"), Canaux, 1);
			// 07.11 / 07.12 : ce que montre l'écran de chacun, lu dans ce que le serveur lui a envoyé
			UHotPointInterfaceJeu* IP = UHotPointInterfaceJeu::De(E.ClientPolice.Get());
			UHotPointInterfaceJeu* IV = UHotPointInterfaceJeu::De(E.ClientVoleur.Get());
			if (E.Test->TestTrue(TEXT("écran : interfaces des deux clients"), IP && IV))
			{
				IP->LirePiste(FVector::ZeroVector, E.ClientPolice->GetFirstPlayerController()->PlayerState);
				IV->LirePiste(FVector::ZeroVector, E.ClientVoleur->GetFirstPlayerController()->PlayerState);
				const FString Fil = IP->GetEtat().FilCentral.Num() > 0 ? IP->GetEtat().FilCentral[0] : FString();
				E.Test->TestTrue(FString::Printf(TEXT("écran police : appel du central « %s »"), *Fil), Fil.StartsWith(TEXT("[Alarme]")));
				E.Test->TestTrue(TEXT("écran police : rien sous la chaleur"), IP->GetEtat().Trahi.IsEmpty());
				// T91 : au niveau 1 il sait qu'on l'a vu, au niveau 3 il sait par quoi
				E.Test->TestTrue(FString::Printf(TEXT("écran voleur, niveau 1 : repéré, sans la cause « %s »"), *IV->GetEtat().Trahi),
					IV->GetEtat().Trahi.StartsWith(TEXT("REPÉRÉ")) && !IV->GetEtat().Trahi.Contains(TEXT("alarme")));
				IConsoleVariable* Niveau = IConsoleManager::Get().FindConsoleVariable(TEXT("HotPoint.Revelation.Niveau"));
				Niveau->Set(3);
				IV->LirePiste(FVector::ZeroVector, E.ClientVoleur->GetFirstPlayerController()->PlayerState);
				Niveau->Set(0);
				E.Test->TestTrue(FString::Printf(TEXT("écran voleur, niveau 3 : ce qui l'a trahi « %s »"), *IV->GetEtat().Trahi), IV->GetEtat().Trahi.Contains(TEXT("l'alarme du lieu")));
				E.Test->TestEqual(TEXT("écran voleur : aucun appel du central"), IV->GetEtat().FilCentral.Num(), 0);
			}
			return true;
		}, 10.0 });

		R.Add({ TEXT("piste : alarme silencieuse et tricheur"), [](FEssai& E)
		{
			FHotPointSignalement S;
			S.Source = TEXT("ALARME_SILENCIEUSE");
			S.Suspect = E.EtatVoleurServeur.Get();
			S.Position = FVector(5000.f, 0.f, 0.f);
			S.Lieu = TEXT("BIJOUTERIE");
			UHotPointPiste::Get(E.Serveur.Get())->ServeurSignaler(S);
			// le tricheur : se signaler loin pour égarer la police, ou effacer sa piste
			UHotPointPiste* T = UHotPointPiste::Get(E.ClientVoleur.Get());
			FHotPointSignalement Faux;
			Faux.Source = TEXT("VU_POLICIER_IA");
			Faux.Suspect = E.ClientVoleur->GetFirstPlayerController()->PlayerState;
			Faux.Position = FVector(900000.f, 0.f, 0.f);
			E.Test->TestFalse(TEXT("tricheur : faux signalement refusé"), T->ServeurSignaler(Faux));
			T->ServeurEffacer(Faux.Suspect);
		}, [](FEssai& E)
		{
			const TArray<FHotPointPointChaud>* RP = UHotPointPiste::Get(E.ClientPolice.Get())->GetPointsRecus();
			if (!RP || RP->Num() < 1 || (*RP)[0].Lieu != FName(TEXT("BIJOUTERIE")) || E.Depuis < 1.5)
			{
				return false;
			}
			const TArray<FHotPointPointChaud>* RV = UHotPointPiste::Get(E.ClientVoleur.Get())->GetPointsRecus();
			E.Test->TestTrue(TEXT("voleur : son point n'a pas bougé vers la bijouterie (alarme silencieuse)"), RV && RV->Num() == 1 && (*RV)[0].Source == FName(TEXT("ALARME_LIEU")));
			const FHotPointPointChaud* Serveur = UHotPointPiste::Get(E.Serveur.Get())->GetPointPolice(E.EtatVoleurServeur.Get());
			E.Test->TestTrue(TEXT("serveur : la piste n'a pas été effacée par le tricheur"), Serveur && Serveur->Lieu == FName(TEXT("BIJOUTERIE")));
			return true;
		}, 10.0 });

		R.Add({ TEXT("pièges : envoyés seulement aux joueurs proches, alerte au lieu exact chez les deux, tricheur"), [](FEssai& E)
		{
			UWorld* S = E.Serveur.Get();
			auto Poser = [S](FName Dispositif, FName Lieu, const FVector& Position)
			{
				FActorSpawnParameters Param;
				Param.bDeferConstruction = true;
				AHotPointPiege* Pg = S->SpawnActor<AHotPointPiege>(AHotPointPiege::StaticClass(), FTransform(Position), Param);
				Pg->Dispositif = Dispositif;
				Pg->Lieu = Lieu;
				Pg->NomLieu = Lieu.ToString();
				Pg->FinishSpawning(FTransform(Position));
				return Pg;
			};
			Poser(TEXT("CONTACT_PORTE"), TEXT("SUPERETTE_PROCHE"), FVector(500.f, 0.f, 0.f));
			Poser(TEXT("CONTACT_PORTE"), TEXT("LIEU_LOINTAIN"), FVector(300000.f, 0.f, 0.f)); // 3 km : au-delà des 150 m
		}, [](FEssai& E)
		{
			auto Compter = [](UWorld* W, FName Lieu) -> AHotPointPiege*
			{
				for (TActorIterator<AHotPointPiege> It(W); It; ++It)
				{
					if (It->Lieu == Lieu)
					{
						return *It;
					}
				}
				return nullptr;
			};
			AHotPointPiege* ProcheV = Compter(E.ClientVoleur.Get(), TEXT("SUPERETTE_PROCHE"));
			AHotPointPiege* ProcheP = Compter(E.ClientPolice.Get(), TEXT("SUPERETTE_PROCHE"));
			if (!ProcheV || !ProcheP || E.Depuis < 2.0)
			{
				return false;
			}
			E.Test->TestNull(TEXT("le piège à 3 km n'est envoyé à personne (sommeil)"), Compter(E.ClientVoleur.Get(), TEXT("LIEU_LOINTAIN")));
			// tricheur : déclencher ou couper sa copie
			E.Test->TestFalse(TEXT("tricheur : couper sa copie refusé"), ProcheV->ServeurCouper(E.ClientVoleur->GetFirstPlayerController()->PlayerState));
			E.Test->TestFalse(TEXT("tricheur : déclencher sa copie refusé"), ProcheV->ServeurDeclencher(E.ClientVoleur->GetFirstPlayerController()->PlayerState, true));
			// le serveur : le voleur force la porte
			AHotPointPiege* Serveur = Compter(E.Serveur.Get(), TEXT("SUPERETTE_PROCHE"));
			E.Test->TestTrue(TEXT("serveur : porte forcée par le voleur"), Serveur && Serveur->ServeurDeclencher(E.EtatVoleurServeur.Get(), true));
			return true;
		}, 15.0 });

		R.Add({ TEXT("pièges : même état et même bandeau chez les deux clients"), nullptr, [](FEssai& E)
		{
			AHotPointPiege* PV = nullptr;
			AHotPointPiege* PP = nullptr;
			for (TActorIterator<AHotPointPiege> It(E.ClientVoleur.Get()); It; ++It) { if (It->Lieu == FName(TEXT("SUPERETTE_PROCHE"))) { PV = *It; } }
			for (TActorIterator<AHotPointPiege> It(E.ClientPolice.Get()); It; ++It) { if (It->Lieu == FName(TEXT("SUPERETTE_PROCHE"))) { PP = *It; } }
			if (!PV || !PP || PV->GetEtat() != EHotPointEtatPiege::Declenche || PP->GetEtat() != EHotPointEtatPiege::Declenche
				|| FEssai::Recues(E.PV(), TEXT("ALERTE_LIEU")) < 1 || FEssai::Recues(E.PP(), TEXT("ALERTE_LIEU")) < 1)
			{
				return false;
			}
			E.Test->TestTrue(TEXT("même état chez les deux"), PV->GetEtat() == PP->GetEtat());
			return true;
		}, 10.0 });
		// Séparer la perte du canal de partie de celle du transport : les deux
		// clients restent observables pendant le départ puis la réinscription.
		R.Add({ TEXT("canal de partie perdu, réservation et compteur distant"), [](FEssai& E)
		{
			E.PS()->ServeurDepart(Cast<APlayerController>(E.EtatVoleurServeur->GetOwner()));
		}, [](FEssai& E)
		{
			return E.PV()->GetCanal(nullptr) == nullptr && E.PP()->GetCompteur().VoleursEnJeu == 0 &&
				UHotPointDeconnexionPartie::Get(E.Serveur.Get())->NbAbsents(EHotPointEquipe::Bandit) == 1;
		}, 10.0 });
		R.Add({ TEXT("canal recréé, vies et compteurs resynchronisés"), [](FEssai& E)
		{
			E.PS()->ServeurInscrire(Cast<APlayerController>(E.EtatVoleurServeur->GetOwner()));
		}, [](FEssai& E)
		{
			const auto* Canal = E.PV()->GetCanal(nullptr);
			if (!Canal || Canal->GetVies() != 3 || E.PP()->GetCompteur().VoleursEnJeu != 1 ||
				!(E.PV()->GetCompteur() == E.PP()->GetCompteur())) { return false; }
			E.Test->TestEqual(TEXT("aucune place en double"), UHotPointDeconnexionPartie::Get(E.Serveur.Get())->NbAbsents(EHotPointEquipe::Bandit), 0);
			E.Test->TestEqual(TEXT("retour dans le camp initial"), E.PS()->GetCamp(E.EtatVoleurServeur.Get()), EHotPointEquipe::Bandit);
			return true;
		}, 10.0 });
		// Le voyage absolu renouvelle aussi le transport, le contrôleur et le monde client.
		// Sur demande, uniquement vers le port de ce serveur PIE sur la boucle locale.
		if (FParse::Param(FCommandLine::Get(), TEXT("HotPointTestRetourLocal")))
		{
			R.Add({ TEXT("nouvelle connexion locale du voleur"), [](FEssai& E)
			{
				auto* Pilote = E.Serveur->GetNetDriver();
				const auto Adresse = Pilote ? Pilote->GetLocalAddr() : nullptr;
				if (!E.Test->TestTrue(TEXT("serveur PIE local uniquement"), Adresse.IsValid() &&
					Adresse->ToString(false) == TEXT("127.0.0.1") && Adresse->GetPort() > 0)) { return; }
				E.IdentiteRetour = UHotPointDeconnexionPartie::Identite(E.EtatVoleurServeur.Get());
				const FString URL = FString::Printf(TEXT("127.0.0.1:%d?PktLagMin=50?PktLagMax=50?PktLoss=1?PktIncomingLagMin=50?PktIncomingLagMax=50?PktIncomingLoss=1"), Adresse->GetPort());
				E.ClientVoleur->GetFirstPlayerController()->ClientTravel(URL, TRAVEL_Absolute);
			}, [](FEssai& E)
			{
				if (E.IdentiteRetour.IsEmpty()) { return true; }
				APlayerState* Retour = nullptr;
				for (APlayerState* J : E.PS()->GetJoueurs())
				{
					if (J != E.EtatVoleurServeur.Get() && UHotPointDeconnexionPartie::Identite(J) == E.IdentiteRetour) { Retour = J; }
				}
				if (!Retour || !E.PP() || E.PS()->GetJoueurs().Num() != 2) { return false; }
				for (const FWorldContext& C : GEngine->GetWorldContexts())
				{
					UWorld* Monde = C.World();
					if (C.WorldType != EWorldType::PIE || !Monde || Monde == E.ClientPolice.Get() || Monde->GetNetMode() != NM_Client) { continue; }
					auto* PC = Monde->GetFirstPlayerController();
					const auto* P = UHotPointPartie::Get(Monde);
					const auto* Canal = P ? P->GetCanal(nullptr) : nullptr;
					if (!PC || !PC->PlayerState || PC->PlayerState->GetPlayerId() != Retour->GetPlayerId() ||
						!Canal || Canal->GetVies() != 3 || P->GetCompteur().VoleursEnJeu != 1 ||
						!(P->GetCompteur() == E.PP()->GetCompteur())) { continue; }
					const auto* MesPoints = UHotPointPiste::Get(Monde)->GetPointsRecus();
					const auto* PointsPolice = UHotPointPiste::Get(E.ClientPolice.Get())->GetPointsRecus();
					if (!MesPoints || MesPoints->Num() != 1 || (*MesPoints)[0].Suspect != PC->PlayerState ||
						!PointsPolice || PointsPolice->Num() != 1 || !(*PointsPolice)[0].Suspect ||
						(*PointsPolice)[0].Suspect->GetPlayerId() != Retour->GetPlayerId()) { continue; }
					E.Test->TestTrue(TEXT("le lieu précis reste réservé à la police après retour"), (*MesPoints)[0].Lieu.IsNone() && !(*PointsPolice)[0].Lieu.IsNone());
					const float Ecart = FMath::Abs(P->GetHeurePartieS() - E.PS()->GetHeurePartieS());
					if (Ecart > HotPointPartieDonnees::Reglage(TEXT("ecart_chrono_max_s"), .2f)) { continue; }
					E.Test->TestEqual(TEXT("camp du voleur conservé sur la nouvelle connexion"), E.PS()->GetCamp(Retour), EHotPointEquipe::Bandit);
					E.Test->TestEqual(TEXT("réservation consommée"), UHotPointDeconnexionPartie::Get(E.Serveur.Get())->NbAbsents(EHotPointEquipe::Bandit), 0);
					E.Test->AddInfo(FString::Printf(TEXT("Reconnexion locale et compteurs synchronisés en %.2f s, écart horloge %.3f s"), E.Depuis, Ecart));
					return true;
				}
				return false;
			}, 25.0 });
		}
		return R;
	}
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointTR1TempsReel);
bool FHotPointTR1TempsReel::Update()
{
	FApp::SetUseFixedTimeStep(false);
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(60);
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointTR1TempsLibre);
bool FHotPointTR1TempsLibre::Update()
{
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(0);
	}
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1PartieReseau, FHotPointTR1Test, "HotPoint.TR1.Partie.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1PartieReseau::RunTest(const FString&)
{
	HotPointPartieDonnees::Recharger();
	// cet essai éprouve le retour du voleur (écran de retour, « Valider ») : 4 vies au voleur, comme avant la règle du 10/12 (GD §9 bis)
	if (IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(TEXT("HotPoint.Vies.VoleurEssai")))
	{
		C->Set(4, ECVF_SetByCode);
	}
	if (!HotPointTR1Reseau::OuvrirCarte(this))
	{
		return false;
	}
	// serveur dédié + 2 clients dans le même programme ; chez les clients : 50 ms par sens, 1 % de pertes
	ULevelEditorPlaySettings* Reglages = NewObject<ULevelEditorPlaySettings>();
	Reglages->SetPlayNetMode(PIE_Client);
	Reglages->SetRunUnderOneProcess(true);
	Reglages->SetPlayNumberOfClients(2);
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

	ADD_LATENT_AUTOMATION_COMMAND(FHotPointTR1TempsReel());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
	ADD_LATENT_AUTOMATION_COMMAND(HotPointTR1Reseau::FCommande(this, HotPointTR1Reseau::Etapes()));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointTR1TempsLibre());
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([]()
	{
		if (IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(TEXT("HotPoint.Vies.VoleurEssai")))
		{
			C->Set(0, ECVF_SetByCode);
		}
	}, 0.f));
	return true;
}

#endif
