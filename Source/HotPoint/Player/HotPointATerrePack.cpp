// Le joueur de la base à terre (ramper, relever, abandonner) : voir HotPointATerrePack.h

#include "Player/HotPointATerrePack.h"
#include "Mecaniques/HotPointAnnonce.h"
#include "Player/HotPointTouches.h"
#include "Competences/HotPointCompetences.h"
#include "Acces/HotPointSerrures.h"
#include "Sac/HotPointSac.h"
#include "Player/HotPointActeur.h"
#include "Carriere/HotPointCarriere.h"
#include "Player/HotPointJoueurFPS.h"
#include "HotPoint.h"
#include "Animation/AnimSequenceBase.h"
#include "Core/HotPointEtatJoueur.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Equipement/HotPointArmure.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Net/UnrealNetwork.h"
#include "Partie/HotPointPartie.h"
#include "Player/HotPointJoueurPack.h"
#include "Police/HotPointProcedure.h"
#include "Prison/HotPointArrestation.h"
#include "Prison/HotPointBlessure.h"
#include "Prison/HotPointLigneArrestation.h"
#include "Prison/HotPointTableArrestation.h"
#include "Sound/SoundBase.h"
#include "Kismet/GameplayStatics.h"
#include "Prison/HotPointCellule.h"
#include "UI/HotPointMenusPack.h"
#include "UI/HotPointTextes.h"
#include "Weapons/HotPointSante.h"

namespace
{
	// Essais réseau sans clavier : 1 = la touche tenue chez le joueur local (même chemin que la vraie touche)
	TAutoConsoleVariable<int32> CVarATerreToucheE(TEXT("HotPoint.ATerre.ToucheE"), 0, TEXT("Essai : 1 = E tenue pour relever un allié chez le joueur local"));
	TAutoConsoleVariable<int32> CVarATerreToucheX(TEXT("HotPoint.ATerre.ToucheX"), 0, TEXT("Essai : 1 = X tenue pour abandonner (à terre) ou se rendre (menotté) chez le joueur local"));

	/** Le personnage que le joueur local a en main (celui dont ce composant envoie les demandes) */
	ACharacter* JoueurLocal(UWorld* Monde)
	{
		for (TActorIterator<ACharacter> It(Monde); It; ++It)
		{
			if (It->IsLocallyControlled() && UHotPointATerrePack::De(*It))
			{
				return *It;
			}
		}
		return nullptr;
	}

	// Essai du tricheur : « releve » envoie une relève sur l'autre joueur le plus proche, « abandon » un abandon, sans aucune vérification locale
	FAutoConsoleCommandWithWorldAndArgs CommandeTricheATerre(TEXT("HotPoint.ATerre.Triche"), TEXT("Essai : releve | menottes | delivrance | abandon | serendre : envoie la demande au serveur sans vérifier (tricheur)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			ACharacter* Moi = JoueurLocal(Monde);
			UHotPointATerrePack* Comp = UHotPointATerrePack::De(Moi);
			const FString Quoi = Args.Num() > 0 ? Args[0] : TEXT("releve");
			if (!Comp)
			{
				UE_LOG(LogHotPoint, Warning, TEXT("ATERRE TRICHE : aucun joueur local avec le composant : rien envoye"));
				return;
			}
			if (Quoi == TEXT("serendre"))
			{
				Comp->bSeRendreTriche = true;
				UE_LOG(LogHotPoint, Warning, TEXT("ATERRE TRICHE : %s envoie « se rendre » sans verifier"), *Moi->GetName());
				return;
			}
			Comp->TypeTriche = Quoi == TEXT("menottes") ? EHotPointGesteSurCorps::Menotter : (Quoi == TEXT("delivrance") ? EHotPointGesteSurCorps::Delivrer
				: (Quoi == TEXT("plaquage") ? EHotPointGesteSurCorps::Plaquer : EHotPointGesteSurCorps::Relever));
			if (Quoi == TEXT("abandon"))
			{
				Comp->bAbandonTriche = true;
				UE_LOG(LogHotPoint, Warning, TEXT("ATERRE TRICHE : %s envoie un abandon sans verifier"), *Moi->GetName());
				return;
			}
			AActor* Autre = nullptr;
			float Mieux = TNumericLimits<float>::Max();
			for (TActorIterator<ACharacter> It(Monde); It; ++It)
			{
				if (*It != Moi && UHotPointATerrePack::De(*It))
				{
					const float D = FVector::Dist(It->GetActorLocation(), Moi->GetActorLocation());
					if (D < Mieux)
					{
						Mieux = D;
						Autre = *It;
					}
				}
			}
			Comp->CibleTriche = Autre;
			UE_LOG(LogHotPoint, Warning, TEXT("ATERRE TRICHE : %s envoie %s sur %s a %.0f cm sans verifier"), *Moi->GetName(), *Quoi, Autre ? *Autre->GetName() : TEXT("personne"), Autre ? Mieux : -1.f);
		}));

	EHotPointEquipe CampDe(const AActor* A)
	{
		const AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(A);
		return E ? E->GetEquipe() : EHotPointEquipe::Aucune;
	}

	const FHotPointLigneArrestation& LigneArrestation()
	{
		static FHotPointLigneArrestation L;
		static bool bLue = false;
		if (!bLue)
		{
			bLue = HotPointTableArrestation::Trouver(HotPointTableArrestation::VersionParDefaut(), L);
		}
		return L;
	}

	FString Minutes(double Secondes)
	{
		const int32 S = FMath::Max(0, FMath::CeilToInt(Secondes));
		return FString::Printf(TEXT("%d:%02d"), S / 60, S % 60);
	}
}

UHotPointATerrePack::UHotPointATerrePack()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
	SetIsReplicatedByDefault(true);
}

UHotPointATerrePack* UHotPointATerrePack::De(const AActor* Acteur)
{
	return Acteur ? Acteur->FindComponentByClass<UHotPointATerrePack>() : nullptr;
}

const FHotPointLigneATerre& UHotPointATerrePack::Ligne()
{
	static FHotPointLigneATerre L;
	static bool bLue = false;
	if (!bLue)
	{
		bLue = true;
		TArray<TMap<FString, FString>> Csv;
		HotPointUI::LireCsv(TEXT("Data/ATerre.csv"), Csv);
		for (const TMap<FString, FString>& C : Csv)
		{
			if (HotPointUI::Chaine(C, TEXT("Name")) == TEXT("ATERRE"))
			{
				L.RelevePorteeCm = HotPointUI::Nombre(C, TEXT("releve_portee_cm"), L.RelevePorteeCm);
				L.ReleveMargeReseauCm = HotPointUI::Nombre(C, TEXT("releve_marge_reseau_cm"), L.ReleveMargeReseauCm);
				L.ReleveConeDeg = HotPointUI::Nombre(C, TEXT("releve_cone_deg"), L.ReleveConeDeg);
				L.AbandonMaintienS = HotPointUI::Nombre(C, TEXT("abandon_maintien_s"), L.AbandonMaintienS);
				L.AbandonApresVoleurS = HotPointUI::Nombre(C, TEXT("abandon_apres_voleur_s"), L.AbandonApresVoleurS);
				L.AbandonApresPoliceS = HotPointUI::Nombre(C, TEXT("abandon_apres_police_s"), L.AbandonApresPoliceS);
				L.AbandonForceProcheM = HotPointUI::Nombre(C, TEXT("abandon_force_proche_m"), L.AbandonForceProcheM);
				L.RetourHorsPartieS = HotPointUI::Nombre(C, TEXT("retour_hors_partie_s"), L.RetourHorsPartieS);
			}
		}
		if (Csv.Num() == 0)
		{
			UE_LOG(LogHotPoint, Error, TEXT("ATERRE : Data/ATerre.csv illisible : chiffres par defaut"));
		}
	}
	return L;
}

// ============================================================================================================
// Les règles (pures)
// ============================================================================================================

FString UHotPointATerrePack::VerifierReleve(const FHotPointCasReleve& Cas, const FHotPointLigneATerre& L, float MargeCm)
{
	if (Cas.bSauveurATerre)
	{
		return TEXT("le sauveteur est a terre");
	}
	if (Cas.bSauveurEnVoiture)
	{
		return TEXT("le sauveteur est en voiture");
	}
	if (!Cas.bCible)
	{
		return TEXT("aucune cible");
	}
	if (Cas.CampSauveur == EHotPointEquipe::Aucune || Cas.CampCible != Cas.CampSauveur)
	{
		return TEXT("la cible n'est pas du meme camp");
	}
	if (Cas.bCibleMorte)
	{
		return TEXT("la cible est morte");
	}
	if (!Cas.bCibleATerre)
	{
		return TEXT("la cible n'est pas a terre");
	}
	if (Cas.bCibleTenueParUnAutre)
	{
		return TEXT("un autre fait deja un geste sur ce corps");
	}
	if (Cas.bMur)
	{
		return TEXT("un mur entre les deux");
	}
	if (Cas.DistanceCm > L.RelevePorteeCm + MargeCm)
	{
		return FString::Printf(TEXT("trop loin (%.0f cm, permis %.0f)"), Cas.DistanceCm, L.RelevePorteeCm + MargeCm);
	}
	return FString();
}

FString UHotPointATerrePack::VerifierAbandon(const FHotPointCasAbandon& Cas, const FHotPointLigneATerre& L)
{
	if (!Cas.bATerre || Cas.bMort)
	{
		return TEXT("pas a terre");
	}
	if (Cas.bTenu)
	{
		return TEXT("un allie le releve");
	}
	if (Cas.Camp == EHotPointEquipe::Police)
	{
		return Cas.DepuisS < L.AbandonApresPoliceS ? FString::Printf(TEXT("trop tot (%.1f s a terre, permis apres %.0f)"), Cas.DepuisS, L.AbandonApresPoliceS) : FString();
	}
	if (Cas.DepuisS < L.AbandonApresVoleurS)
	{
		return FString::Printf(TEXT("trop tot (%.1f s a terre, permis apres %.0f)"), Cas.DepuisS, L.AbandonApresVoleurS);
	}
	if (Cas.PolicierLePlusProcheM < L.AbandonForceProcheM)
	{
		return FString::Printf(TEXT("un policier a %.1f m (permis au-dela de %.0f)"), Cas.PolicierLePlusProcheM, L.AbandonForceProcheM);
	}
	return FString();
}

const FHotPointLigneMenottes& UHotPointATerrePack::LigneMenottes()
{
	static FHotPointLigneMenottes L;
	static bool bLue = false;
	if (!bLue)
	{
		bLue = true;
		TArray<TMap<FString, FString>> Csv;
		HotPointUI::LireCsv(TEXT("Data/Menottes.csv"), Csv);
		for (const TMap<FString, FString>& C : Csv)
		{
			if (HotPointUI::Chaine(C, TEXT("Name")) == TEXT("MENOTTES"))
			{
				L.MenottesS = HotPointUI::Nombre(C, TEXT("menottes_s"), L.MenottesS);
				L.MenottesPlaqueS = HotPointUI::Nombre(C, TEXT("menottes_plaque_s"), L.MenottesPlaqueS);
				L.FouilleS = HotPointUI::Nombre(C, TEXT("fouille_s"), L.FouilleS);
				L.PorteeCm = HotPointUI::Nombre(C, TEXT("menottes_portee_cm"), L.PorteeCm);
				L.MargeReseauCm = HotPointUI::Nombre(C, TEXT("menottes_marge_reseau_cm"), L.MargeReseauCm);
				L.BougerMaxCm = HotPointUI::Nombre(C, TEXT("menottes_bouger_max_cm"), L.BougerMaxCm);
				L.MenotteDelaiS = HotPointUI::Nombre(C, TEXT("menotte_delai_s"), L.MenotteDelaiS);
				L.DelivranceS = HotPointUI::Nombre(C, TEXT("delivrance_s"), L.DelivranceS);
				L.DelivrancePorteeCm = HotPointUI::Nombre(C, TEXT("delivrance_portee_cm"), L.DelivrancePorteeCm);
				L.DelivranceMargeCm = HotPointUI::Nombre(C, TEXT("delivrance_marge_cm"), L.DelivranceMargeCm);
				L.SeRendreApresS = HotPointUI::Nombre(C, TEXT("se_rendre_apres_s"), L.SeRendreApresS);
				L.SeRendreS = HotPointUI::Nombre(C, TEXT("se_rendre_s"), L.SeRendreS);
				L.PlaquagePorteeCm = HotPointUI::Nombre(C, TEXT("plaquage_portee_cm"), L.PlaquagePorteeCm);
				L.PlaquageMargeCm = HotPointUI::Nombre(C, TEXT("plaquage_marge_cm"), L.PlaquageMargeCm);
				L.PlaquageAuSolS = HotPointUI::Nombre(C, TEXT("plaquage_au_sol_s"), L.PlaquageAuSolS);
				L.PlaquageProtectionS = HotPointUI::Nombre(C, TEXT("plaquage_protection_s"), L.PlaquageProtectionS);
			}
		}
		if (Csv.Num() == 0)
		{
			UE_LOG(LogHotPoint, Error, TEXT("MENOTTES : Data/Menottes.csv illisible : chiffres par defaut"));
		}
	}
	return L;
}

FString UHotPointATerrePack::VerifierMenottes(const FHotPointCasCorps& Cas, const FHotPointLigneMenottes& L, float MargeCm)
{
	if (Cas.CampAgent != EHotPointEquipe::Police)
	{
		return TEXT("pas un policier");
	}
	if (Cas.bAgentNeutralise || Cas.bAgentEnVoiture)
	{
		return TEXT("le policier est a terre, menotte ou en voiture");
	}
	if (!Cas.bCible || Cas.CampCible != EHotPointEquipe::Bandit)
	{
		return TEXT("la cible n'est pas un voleur");
	}
	if (!Cas.bCibleRecherchee)
	{
		return TEXT("la cible n'est pas recherchee");
	}
	// 02.11 : à terre, ou plaquée (10 s au sol : le temps de commencer les menottes)
	if (Cas.bCibleMorte || (!Cas.bCibleATerre && !Cas.bCiblePlaquee))
	{
		return TEXT("la cible n'est pas a terre ni plaquee");
	}
	if (Cas.bCibleTenueParUnAutre)
	{
		return TEXT("un autre fait deja un geste sur ce corps");
	}
	if (Cas.bMur)
	{
		return TEXT("un mur entre les deux");
	}
	if (Cas.DistanceCm > L.PorteeCm + MargeCm)
	{
		return FString::Printf(TEXT("trop loin (%.0f cm, permis %.0f)"), Cas.DistanceCm, L.PorteeCm + MargeCm);
	}
	return FString();
}

/** T36 : jugé en dernier, donc tout le reste est bon */
static const TCHAR* const RefusGrade = TEXT("grade trop bas pour fouiller");

FString UHotPointATerrePack::VerifierFouille(const FHotPointCasCorps& Cas, const FHotPointLigneMenottes& L, float MargeCm)
{
	if (Cas.CampAgent != EHotPointEquipe::Police || Cas.bAgentNeutralise || Cas.bAgentEnVoiture) { return TEXT("pas un policier debout"); }
	if (!Cas.bCible || Cas.CampCible != EHotPointEquipe::Bandit || !Cas.bCibleMenottee) { return TEXT("la cible n'est pas un voleur menotte"); }
	if (Cas.bCibleTenueParUnAutre) { return TEXT("un autre fait deja un geste sur ce corps"); }
	if (Cas.DistanceCm > L.PorteeCm + MargeCm) { return TEXT("trop loin"); }
	if (Cas.bMur) { return TEXT("un mur entre les deux"); }
	if (!Cas.bAgentPeutFouiller) { return RefusGrade; }
	return FString();
}

FString UHotPointATerrePack::VerifierPlaquage(const FHotPointCasCorps& Cas, const FHotPointLigneMenottes& L, float MargeCm)
{
	if (Cas.CampAgent != EHotPointEquipe::Police)
	{
		return TEXT("pas un policier");
	}
	if (Cas.bAgentNeutralise || Cas.bAgentEnVoiture)
	{
		return TEXT("le policier est a terre, menotte ou en voiture");
	}
	if (!Cas.bCible || Cas.CampCible != EHotPointEquipe::Bandit)
	{
		return TEXT("la cible n'est pas un voleur");
	}
	if (!Cas.bCibleRecherchee)
	{
		return TEXT("la cible n'est pas recherchee");
	}
	if (Cas.bCibleMorte || Cas.bCibleATerre || Cas.bCibleMenottee || Cas.bCiblePlaquee)
	{
		return TEXT("la cible n'est pas debout (a terre, plaquee ou menottee)");
	}
	if (Cas.bCibleEnVoiture)
	{
		return TEXT("la cible est en voiture");
	}
	if (Cas.bCibleProtegee)
	{
		return TEXT("la cible est protegee (plaquee il y a moins de 5 s)");
	}
	if (Cas.bMur)
	{
		return TEXT("un mur entre les deux");
	}
	if (Cas.DistanceCm > L.PlaquagePorteeCm + MargeCm)
	{
		return FString::Printf(TEXT("trop loin (%.0f cm, permis %.0f)"), Cas.DistanceCm, L.PlaquagePorteeCm + MargeCm);
	}
	return FString();
}

FString UHotPointATerrePack::VerifierDelivrance(const FHotPointCasCorps& Cas, const FHotPointLigneMenottes& L, float MargeCm)
{
	if (Cas.CampAgent != EHotPointEquipe::Bandit)
	{
		return TEXT("pas un voleur");
	}
	if (Cas.bAgentNeutralise || Cas.bAgentEnVoiture)
	{
		return TEXT("le voleur est a terre, menotte ou en voiture");
	}
	if (!Cas.bCible || !Cas.bCibleMenottee)
	{
		return TEXT("la cible n'est pas menottee");
	}
	if (!Cas.bCibleLiberable)
	{
		return TEXT("arrete par les militaires");
	}
	if (Cas.bCibleTenueParUnAutre)
	{
		return TEXT("un autre le delivre deja");
	}
	if (Cas.bMur)
	{
		return TEXT("un mur entre les deux");
	}
	if (Cas.DistanceCm > L.DelivrancePorteeCm + MargeCm)
	{
		return FString::Printf(TEXT("trop loin (%.0f cm, permis %.0f)"), Cas.DistanceCm, L.DelivrancePorteeCm + MargeCm);
	}
	return FString();
}

FString UHotPointATerrePack::VerifierSeRendre(const FHotPointCasSeRendre& Cas, const FHotPointLigneMenottes& L)
{
	if (!Cas.bMenotte || !Cas.bLiberable)
	{
		return TEXT("pas menotte par la police");
	}
	if (Cas.bTenu)
	{
		return TEXT("un allie le delivre");
	}
	if (Cas.DepuisS < L.SeRendreApresS)
	{
		return FString::Printf(TEXT("trop tot (%.1f s menotte, permis apres %.0f)"), Cas.DepuisS, L.SeRendreApresS);
	}
	return FString();
}

bool UHotPointATerrePack::EstNeutralise(const AActor* Acteur)
{
	const UHotPointSante* S = Acteur ? Acteur->FindComponentByClass<UHotPointSante>() : nullptr;
	const UHotPointArrestation* A = Acteur ? Acteur->FindComponentByClass<UHotPointArrestation>() : nullptr;
	return (S && (S->EstATerre() || S->EstMort())) || (A && A->EstImmobilise());
}

FHotPointCasCorps UHotPointATerrePack::LireCasCorps(const AActor* Agent, const AActor* Cible)
{
	FHotPointCasCorps Cas;
	Cas.CampAgent = CampDe(Agent);
	Cas.bAgentNeutralise = EstNeutralise(Agent);
	Cas.bAgentEnVoiture = UHotPointPackJoueur::VoitureDe(Agent) != nullptr;
	Cas.bCible = Cible != nullptr && Cible != Agent;
	if (!Cas.bCible)
	{
		return Cas;
	}
	Cas.CampCible = CampDe(Cible);
	const AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(Cible);
	Cas.bCibleRecherchee = E && E->EstRecherche();
	const UHotPointSante* SC = Cible->FindComponentByClass<UHotPointSante>();
	Cas.bCibleATerre = SC && SC->EstATerre();
	Cas.bCibleMorte = SC && SC->EstMort();
	const UHotPointArrestation* A = Cible->FindComponentByClass<UHotPointArrestation>();
	Cas.bCibleMenottee = A && A->EstMenotte();
	if (Cas.bCibleMenottee && Cas.CampAgent == EHotPointEquipe::Police)
	{
		const APawn* Pion = Cast<APawn>(Agent);
		const UHotPointCarriere* C = Pion ? UHotPointCarriere::De(Pion->GetPlayerState()) : nullptr;
		Cas.bAgentPeutFouiller = !C || C->GradeOuvre(TEXT("FOUILLE"));
	}
	Cas.bCibleLiberable = Cas.bCibleMenottee && A->EstLiberable() && !A->EstArreteParMilitaires();
	Cas.bCiblePlaquee = A && A->EstPlaque();
	Cas.bCibleProtegee = A && A->EstProtege();
	Cas.bCibleEnVoiture = UHotPointPackJoueur::VoitureDe(Cible) != nullptr;
	Cas.DistanceCm = Agent ? FVector::Dist(Agent->GetActorLocation(), Cible->GetActorLocation()) : 1e9f;
	Cas.bMur = Cas.DistanceCm < 400.f && !HotPointActeur::Voit(Cast<APawn>(Agent), Cible, true);
	if (UWorld* Monde = Cible->GetWorld())
	{
		for (TActorIterator<ACharacter> It(Monde); It; ++It)
		{
			const UHotPointATerrePack* Autre = De(*It);
			if (*It != Agent && Autre && Autre->GetCibleReleve() == Cible)
			{
				Cas.bCibleTenueParUnAutre = true;
			}
		}
	}
	return Cas;
}

FHotPointCasSeRendre UHotPointATerrePack::LireCasSeRendre(const AActor* Menotte)
{
	FHotPointCasSeRendre Cas;
	const UHotPointArrestation* A = Menotte ? Menotte->FindComponentByClass<UHotPointArrestation>() : nullptr;
	if (!A)
	{
		return Cas;
	}
	Cas.bMenotte = A->EstMenotte();
	Cas.bLiberable = A->EstLiberable() && !A->EstArreteParMilitaires();
	UWorld* Monde = Menotte->GetWorld();
	const AGameStateBase* Etat = Monde ? Monde->GetGameState() : nullptr;
	const double Maintenant = Etat ? Etat->GetServerWorldTimeSeconds() : (Monde ? Monde->GetTimeSeconds() : 0.0);
	Cas.DepuisS = Cas.bMenotte ? static_cast<float>(Maintenant - A->GetDebutSurPlace()) : 0.f;
	if (Monde)
	{
		for (TActorIterator<ACharacter> It(Monde); It; ++It)
		{
			if (const UHotPointATerrePack* Autre = De(*It); *It != Menotte && Autre && Autre->GetCibleReleve() == Menotte)
			{
				Cas.bTenu = true;
			}
		}
	}
	return Cas;
}

float UHotPointATerrePack::VitesseRamper(bool bFige, bool bSurLeDos, float VentreCmS, float DosCmS)
{
	return bFige ? 0.f : FMath::Max(0.f, bSurLeDos ? DosCmS : VentreCmS);
}

FHotPointCasReleve UHotPointATerrePack::LireCasReleve(const AActor* Sauveur, const AActor* Cible)
{
	FHotPointCasReleve Cas;
	Cas.CampSauveur = CampDe(Sauveur);
	const UHotPointSante* SS = Sauveur ? Sauveur->FindComponentByClass<UHotPointSante>() : nullptr;
	Cas.bSauveurATerre = (SS && (SS->EstATerre() || SS->EstMort())) || EstNeutralise(Sauveur);
	Cas.bSauveurEnVoiture = UHotPointPackJoueur::VoitureDe(Sauveur) != nullptr;
	Cas.bCible = Cible != nullptr && Cible != Sauveur;
	if (!Cas.bCible)
	{
		return Cas;
	}
	Cas.CampCible = CampDe(Cible);
	const UHotPointSante* SC = Cible->FindComponentByClass<UHotPointSante>();
	Cas.bCibleATerre = SC && SC->EstATerre();
	Cas.bCibleMorte = SC && SC->EstMort();
	Cas.DistanceCm = Sauveur ? FVector::Dist(Sauveur->GetActorLocation(), Cible->GetActorLocation()) : 1e9f;
	Cas.bMur = Cas.DistanceCm < 400.f && !HotPointActeur::Voit(Cast<APawn>(Sauveur), Cible, true);
	if (UWorld* Monde = Cible->GetWorld())
	{
		for (TActorIterator<ACharacter> It(Monde); It; ++It)
		{
			const UHotPointATerrePack* Autre = De(*It);
			if (*It != Sauveur && Autre && Autre->GetCibleReleve() == Cible)
			{
				Cas.bCibleTenueParUnAutre = true;
			}
		}
	}
	return Cas;
}

FHotPointCasAbandon UHotPointATerrePack::LireCasAbandon(const AActor* Blesse)
{
	FHotPointCasAbandon Cas;
	if (!Blesse)
	{
		return Cas;
	}
	Cas.Camp = CampDe(Blesse);
	const UHotPointSante* S = Blesse->FindComponentByClass<UHotPointSante>();
	Cas.bATerre = S && S->EstATerre();
	Cas.bMort = S && S->EstMort();
	Cas.bTenu = S && S->GetNbGestesEnCours() > 0;
	UWorld* Monde = Blesse->GetWorld();
	const AGameStateBase* Etat = Monde ? Monde->GetGameState() : nullptr;
	const double Maintenant = Etat ? Etat->GetServerWorldTimeSeconds() : (Monde ? Monde->GetTimeSeconds() : 0.0);
	Cas.DepuisS = Cas.bATerre ? static_cast<float>(Maintenant - S->GetDebutATerre()) : 0.f;
	// chez un client, « un geste en cours » se lit dans les relèves répliquées
	if (Monde)
	{
		for (TActorIterator<ACharacter> It(Monde); It; ++It)
		{
			if (*It == Blesse)
			{
				continue;
			}
			if (const UHotPointATerrePack* Autre = De(*It); Autre && Autre->GetCibleReleve() == Blesse)
			{
				Cas.bTenu = true;
			}
			// une force capable de menotter : un policier (joueur ou IA) debout
			if (CampDe(*It) != EHotPointEquipe::Police)
			{
				continue;
			}
			const UHotPointSante* SP = It->FindComponentByClass<UHotPointSante>();
			if (SP && (SP->EstATerre() || SP->EstMort()))
			{
				continue;
			}
			Cas.PolicierLePlusProcheM = FMath::Min(Cas.PolicierLePlusProcheM, static_cast<float>(FVector::Dist(It->GetActorLocation(), Blesse->GetActorLocation()) / 100.0));
		}
	}
	return Cas;
}

// ============================================================================================================
// L'état
// ============================================================================================================

double UHotPointATerrePack::HeureServeur() const
{
	const UWorld* Monde = GetWorld();
	const AGameStateBase* Etat = Monde ? Monde->GetGameState() : nullptr;
	return Etat ? Etat->GetServerWorldTimeSeconds() : (Monde ? Monde->GetTimeSeconds() : 0.0);
}

float UHotPointATerrePack::GetAvancementReleve() const
{
	if (!CibleReleve)
	{
		return -1.f;
	}
	const float Duree = FMath::Max(0.01f, DureeGeste());
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		return FMath::Clamp(EcouleReleve / Duree, 0.f, 1.f);
	}
	return FMath::Clamp(static_cast<float>((HeureServeur() - DebutReleveS) / Duree), 0.f, 1.f);
}

FHotPointLigneMenottes UHotPointATerrePack::LigneMenottesDe(const AActor* Policier)
{
	FHotPointLigneMenottes L = LigneMenottes();
	L.PlaquagePorteeCm += HotPointCompetences::Bonus(Policier, TEXT("PLAQUAGE"));
	L.PlaquageProtectionS = FMath::Max(0.f, L.PlaquageProtectionS - HotPointCompetences::Bonus(Policier, TEXT("PRISE")));
	return L;
}

float UHotPointATerrePack::DureeGeste() const { return DureeGesteS > 0.f ? DureeGesteS : CalculerDureeGeste(); }

float UHotPointATerrePack::CalculerDureeGeste() const
{
	switch (TypeGeste)
	{
	case EHotPointGesteSurCorps::Menotter:
	{
		// T31 : un plaqué se laisse menotter plus vite qu'un blessé à terre
		const UHotPointSante* SM = CibleReleve ? CibleReleve->FindComponentByClass<UHotPointSante>() : nullptr;
		return HotPointCompetences::DureeMenottes(GetOwner(), CibleReleve, SM && !SM->EstATerre() ? LigneMenottes().MenottesPlaqueS : LigneMenottes().MenottesS);
	}
	case EHotPointGesteSurCorps::Fouiller: return LigneMenottes().FouilleS;
	case EHotPointGesteSurCorps::Delivrer:
	{
		// T49 : avec la clé prise sur un policier, bien plus vite
		const UHotPointSac* Sac = UHotPointSac::De(GetOwner());
		const HotPointSerrures::FMethode* Cle = Sac && Sac->ACle(TEXT("CLE_MENOTTES")) ? HotPointSerrures::Methode(TEXT("CLE_MENOTTES")) : nullptr;
		return Cle ? Cle->DureeS : LigneMenottes().DelivranceS;
	}
	default:
	{
		const UHotPointSante* SC = CibleReleve ? CibleReleve->FindComponentByClass<UHotPointSante>() : nullptr;
		return HotPointCompetences::DureeReleve(GetOwner(), SC ? SC->GetLigne().releve_allie_s : 5.f);
	}
	}
}

float UHotPointATerrePack::GetAvancementSeRendre() const
{
	if (!bSeRendre)
	{
		return -1.f;
	}
	const float Duree = FMath::Max(0.01f, LigneMenottes().SeRendreS);
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		return FMath::Clamp(EcouleSeRendre / Duree, 0.f, 1.f);
	}
	return FMath::Clamp(static_cast<float>((HeureServeur() - DebutSeRendreS) / Duree), 0.f, 1.f);
}

float UHotPointATerrePack::GetAvancementAbandon() const
{
	if (!bAbandon)
	{
		return -1.f;
	}
	const float Duree = FMath::Max(0.01f, Ligne().AbandonMaintienS);
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		return FMath::Clamp(EcouleAbandon / Duree, 0.f, 1.f);
	}
	return FMath::Clamp(static_cast<float>((HeureServeur() - DebutAbandonS) / Duree), 0.f, 1.f);
}

float UHotPointATerrePack::ProtectionDe() const
{
	const UHotPointSante* S = GetOwner() ? GetOwner()->FindComponentByClass<UHotPointSante>() : nullptr;
	const UHotPointArmure* A = GetOwner() ? GetOwner()->FindComponentByClass<UHotPointArmure>() : nullptr;
	return (S ? S->GetSante() : 0.f) + (A ? A->GetArmure() : 0.f);
}

// ============================================================================================================
// Serveur : relève et abandon
// ============================================================================================================

void UHotPointATerrePack::ServeurCommencerReleve_Implementation(AActor* Cible)
{
	ServeurDemarrerReleve(Cible);
}

void UHotPointATerrePack::ServeurArreterReleve_Implementation()
{
	if (CibleReleve)
	{
		ServeurCouperReleve(TEXT("touche relachee"));
	}
}

void UHotPointATerrePack::ServeurCommencerMenottes_Implementation(AActor* Cible)
{
	ServeurDemarrerGeste(Cible, EHotPointGesteSurCorps::Menotter);
}

void UHotPointATerrePack::ServeurDemanderPlaquage_Implementation(AActor* Cible, double HeureVue)
{
	// Le client ne réserve pas un contact ancien. Le serveur juge à nouveau à la frappe.
	AActor* Moi = GetOwner();
	const FHotPointLigneMenottes LM = LigneMenottesDe(Moi);
	if (!IsValid(Cible) || !VerifierPlaquage(LireCasCorps(Moi, Cible), LM, LM.PlaquageMargeCm).IsEmpty())
	{
		++NbPlaquagesRefuses;
		return;
	}
	if (!UHotPointAnnonceAttaque::Preparer(Moi, TEXT("PLAQUAGE"),
		[Composant = MakeWeakObjectPtr(this), Vise = MakeWeakObjectPtr(Cible)]()
		{
			if (Composant.IsValid() && Vise.IsValid())
				Composant->ServeurPlaquerCible(Vise.Get(), Composant->GetWorld()->GetTimeSeconds());
		}))
	{
		++NbPlaquagesRefuses;
	}
}

bool UHotPointATerrePack::ServeurPlaquerCible(AActor* Cible, double HeureVue, FString* Raison)
{
	// 02.11 : le serveur juge sur ce qu'il sait (règle pure, place actuelle + marge du réseau), puis l'arrestation refait la distance sur la
	// place rembobinée de la cible à l'heure vue (bornée par Tir.csv) : un client ne plaque ni de loin, ni deux fois, ni un protégé
	AActor* Moi = GetOwner();
	if (!Moi || !Moi->HasAuthority())
	{
		return false;
	}
	const FHotPointLigneMenottes LM = LigneMenottesDe(Moi);
	FString Refus = VerifierPlaquage(LireCasCorps(Moi, Cible), LM, LM.PlaquageMargeCm);
	UHotPointArrestation* Arr = Cible ? Cible->FindComponentByClass<UHotPointArrestation>() : nullptr;
	if (Refus.IsEmpty() && !Arr)
	{
		Refus = TEXT("la cible n'a pas d'arrestation");
	}
	if (Refus.IsEmpty() && !Arr->ServeurPlaquerAvec(Moi, HeureVue, LM.PlaquagePorteeCm + LM.PlaquageMargeCm, LM.PlaquageAuSolS, LM.PlaquageProtectionS))
	{
		Refus = TEXT("refuse par l'arrestation (place rembobinee trop loin, ou deja tenu)");
	}
	if (!Refus.IsEmpty())
	{
		++NbPlaquagesRefuses;
		UE_LOG(LogHotPoint, Warning, TEXT("ATERRE : plaquage de %s par %s REFUSE : %s"), Cible ? *Cible->GetName() : TEXT("rien"), *Moi->GetName(), *Refus);
		if (Raison)
		{
			*Raison = Refus;
		}
		return false;
	}
	++NbPlaquagesReussis;
	UE_LOG(LogHotPoint, Warning, TEXT("ATERRE : plaquage de %s par %s REUSSI (%.0f cm ; au sol %.0f s, protege %.0f s ensuite)"), *Cible->GetName(), *Moi->GetName(),
		FVector::Dist(Moi->GetActorLocation(), Cible->GetActorLocation()), LM.PlaquageAuSolS, LM.PlaquageProtectionS);
	return true;
}

void UHotPointATerrePack::ServeurCommencerFouille_Implementation(AActor* Cible)
{
	ServeurDemarrerGeste(Cible, EHotPointGesteSurCorps::Fouiller);
}

void UHotPointATerrePack::ServeurCommencerDelivrance_Implementation(AActor* Cible)
{
	ServeurDemarrerGeste(Cible, EHotPointGesteSurCorps::Delivrer);
}

void UHotPointATerrePack::ServeurCommencerSeRendre_Implementation()
{
	ServeurDemarrerSeRendre();
}

void UHotPointATerrePack::ServeurArreterSeRendre_Implementation()
{
	if (bSeRendre)
	{
		ServeurCouperSeRendre(TEXT("touche relachee"));
	}
}

void UHotPointATerrePack::ServeurCommencerAbandon_Implementation()
{
	ServeurDemarrerAbandon();
}

void UHotPointATerrePack::ServeurArreterAbandon_Implementation()
{
	if (bAbandon)
	{
		ServeurCouperAbandon(TEXT("touche relachee"));
	}
}

bool UHotPointATerrePack::ServeurDemarrerReleve(AActor* Cible, FString* Raison)
{
	return ServeurDemarrerGeste(Cible, EHotPointGesteSurCorps::Relever, Raison);
}

namespace
{
	const TCHAR* NomGeste(EHotPointGesteSurCorps Type)
	{
		switch (Type)
		{
		case EHotPointGesteSurCorps::Menotter: return TEXT("menottes");
		case EHotPointGesteSurCorps::Delivrer: return TEXT("delivrance");
		case EHotPointGesteSurCorps::Plaquer: return TEXT("plaquage");
		case EHotPointGesteSurCorps::Fouiller: return TEXT("fouille");
		default: return TEXT("releve");
		}
	}
}

bool UHotPointATerrePack::ServeurDemarrerGeste(AActor* Cible, EHotPointGesteSurCorps Type, FString* Raison)
{
	AActor* Moi = GetOwner();
	if (!Moi || !Moi->HasAuthority())
	{
		return false;
	}
	if (CibleReleve)
	{
		ServeurCouperReleve(TEXT("nouvelle demande"));
	}
	const FHotPointLigneMenottes& LM = LigneMenottes();
	FString Refus;
	switch (Type)
	{
	case EHotPointGesteSurCorps::Menotter: Refus = VerifierMenottes(LireCasCorps(Moi, Cible), LM, LM.MargeReseauCm); break;
	case EHotPointGesteSurCorps::Delivrer: Refus = VerifierDelivrance(LireCasCorps(Moi, Cible), LM, LM.DelivranceMargeCm); break;
	case EHotPointGesteSurCorps::Fouiller: Refus = VerifierFouille(LireCasCorps(Moi, Cible), LM, LM.DelivranceMargeCm); break;
	case EHotPointGesteSurCorps::Relever: Refus = VerifierReleve(LireCasReleve(Moi, Cible), Ligne(), Ligne().ReleveMargeReseauCm); break;
	default: Refus = TEXT("geste inconnu"); break;
	}
	if (Raison)
	{
		*Raison = Refus;
	}
	if (!Refus.IsEmpty())
	{
		(Type == EHotPointGesteSurCorps::Menotter ? NbMenottesRefusees : (Type == EHotPointGesteSurCorps::Delivrer ? NbDelivrancesRefusees : NbRelevesRefusees))++;
		UE_LOG(LogHotPoint, Warning, TEXT("ATERRE : %s de %s par %s REFUSEE : %s"), NomGeste(Type), Cible ? *Cible->GetName() : TEXT("rien"), *Moi->GetName(), *Refus);
		return false;
	}
	CibleReleve = Cible;
	TypeGeste = Type;
	DureeGesteS = CalculerDureeGeste(); // T13 : fixée au début et envoyée à tous (les compétences d'un autre ne se voient pas)
	DebutReleveS = HeureServeur();
	EcouleReleve = 0.f;
	ProtectionDebut = ProtectionDe();
	DepartGeste = Moi->GetActorLocation();
	// un corps à terre est « tenu » (il ne rampe plus) et sa mort attend la fin d'un geste commencé (relève, menottes : L3)
	if (Type != EHotPointGesteSurCorps::Delivrer && Type != EHotPointGesteSurCorps::Fouiller)
	{
		if (UHotPointSante* SC = Cible->FindComponentByClass<UHotPointSante>())
		{
			SC->ServeurGesteCommence();
		}
		if (UHotPointBlessure* BC = Cible->FindComponentByClass<UHotPointBlessure>())
		{
			BC->ServeurDefinirTenu(true);
		}
	}
	if (UHotPointBlessure* BM = Moi->FindComponentByClass<UHotPointBlessure>())
	{
		BM->ServeurDefinirGesteMains(Type == EHotPointGesteSurCorps::Menotter ? EHotPointGesteMains::Menotter
			: (Type == EHotPointGesteSurCorps::Delivrer ? EHotPointGesteMains::Liberer : EHotPointGesteMains::Relever));
	}
	UE_LOG(LogHotPoint, Warning, TEXT("ATERRE : %s de %s par %s COMMENCEE (%.1f s)"), NomGeste(Type), *Cible->GetName(), *Moi->GetName(), DureeGeste());
	return true;
}

/** Le geste fini ou coupé : le corps n'est plus tenu, les mains se libèrent, la mort qui attendait tombe (en dernier) */
static void HotPointATerreLibererCorps(AActor* Moi, AActor* Cible, EHotPointGesteSurCorps Type)
{
	if (Type != EHotPointGesteSurCorps::Delivrer && Type != EHotPointGesteSurCorps::Fouiller)
	{
		if (UHotPointBlessure* BC = Cible->FindComponentByClass<UHotPointBlessure>())
		{
			BC->ServeurDefinirTenu(false);
		}
	}
	if (UHotPointBlessure* BM = Moi->FindComponentByClass<UHotPointBlessure>())
	{
		BM->ServeurDefinirGesteMains(EHotPointGesteMains::Aucun);
	}
	if (Type != EHotPointGesteSurCorps::Delivrer && Type != EHotPointGesteSurCorps::Fouiller)
	{
		if (UHotPointSante* SC = Cible->FindComponentByClass<UHotPointSante>())
		{
			SC->ServeurGesteFini();
		}
	}
}

void UHotPointATerrePack::ServeurCouperReleve(const TCHAR* Raison)
{
	AActor* Cible = CibleReleve;
	if (!Cible)
	{
		return;
	}
	const EHotPointGesteSurCorps Type = TypeGeste;
	(Type == EHotPointGesteSurCorps::Menotter ? NbMenottesCoupees : (Type == EHotPointGesteSurCorps::Delivrer ? NbDelivrancesCoupees : NbRelevesCoupees))++;
	UE_LOG(LogHotPoint, Warning, TEXT("ATERRE : %s de %s par %s COUPEE apres %.2f s : %s"), NomGeste(Type), *Cible->GetName(), *GetOwner()->GetName(), EcouleReleve, Raison);
	CibleReleve = nullptr;
	TypeGeste = EHotPointGesteSurCorps::Aucun;
	DebutReleveS = 0.0;
	EcouleReleve = 0.f;
	HotPointATerreLibererCorps(GetOwner(), Cible, Type);
}

bool UHotPointATerrePack::ServeurDemarrerSeRendre(FString* Raison)
{
	AActor* Moi = GetOwner();
	if (!Moi || !Moi->HasAuthority())
	{
		return false;
	}
	const FString Refus = VerifierSeRendre(LireCasSeRendre(Moi), LigneMenottes());
	if (Raison)
	{
		*Raison = Refus;
	}
	if (!Refus.IsEmpty())
	{
		++NbRendusRefuses;
		UE_LOG(LogHotPoint, Warning, TEXT("ATERRE : se rendre de %s REFUSE : %s"), *Moi->GetName(), *Refus);
		return false;
	}
	bSeRendre = true;
	DebutSeRendreS = HeureServeur();
	EcouleSeRendre = 0.f;
	UE_LOG(LogHotPoint, Warning, TEXT("ATERRE : se rendre de %s COMMENCE (%.1f s)"), *Moi->GetName(), LigneMenottes().SeRendreS);
	return true;
}

void UHotPointATerrePack::ServeurCouperSeRendre(const TCHAR* Raison)
{
	if (!bSeRendre)
	{
		return;
	}
	UE_LOG(LogHotPoint, Warning, TEXT("ATERRE : se rendre de %s COUPE apres %.2f s : %s"), *GetOwner()->GetName(), EcouleSeRendre, Raison);
	bSeRendre = false;
	DebutSeRendreS = 0.0;
	EcouleSeRendre = 0.f;
}

bool UHotPointATerrePack::ServeurDemarrerAbandon(FString* Raison)
{
	AActor* Moi = GetOwner();
	if (!Moi || !Moi->HasAuthority())
	{
		return false;
	}
	const FString Refus = VerifierAbandon(LireCasAbandon(Moi), Ligne());
	if (Raison)
	{
		*Raison = Refus;
	}
	if (!Refus.IsEmpty())
	{
		++NbAbandonsRefuses;
		UE_LOG(LogHotPoint, Warning, TEXT("ATERRE : abandon de %s REFUSE : %s"), *Moi->GetName(), *Refus);
		return false;
	}
	bAbandon = true;
	DebutAbandonS = HeureServeur();
	EcouleAbandon = 0.f;
	UE_LOG(LogHotPoint, Warning, TEXT("ATERRE : abandon de %s COMMENCE (%.1f s)"), *Moi->GetName(), Ligne().AbandonMaintienS);
	return true;
}

void UHotPointATerrePack::ServeurCouperAbandon(const TCHAR* Raison)
{
	if (!bAbandon)
	{
		return;
	}
	++NbAbandonsCoupes;
	UE_LOG(LogHotPoint, Warning, TEXT("ATERRE : abandon de %s COUPE apres %.2f s : %s"), *GetOwner()->GetName(), EcouleAbandon, Raison);
	bAbandon = false;
	DebutAbandonS = 0.0;
	EcouleAbandon = 0.f;
}

void UHotPointATerrePack::ServeurAvancer(float Dt)
{
	AActor* Moi = GetOwner();
	if (!Moi || !Moi->HasAuthority())
	{
		return;
	}
	if (AActor* Cible = CibleReleve)
	{
		const EHotPointGesteSurCorps Type = TypeGeste;
		const FHotPointLigneMenottes& LM = LigneMenottes();
		FString Refus;
		switch (Type)
		{
		case EHotPointGesteSurCorps::Menotter: Refus = VerifierMenottes(LireCasCorps(Moi, Cible), LM, LM.MargeReseauCm); break;
		case EHotPointGesteSurCorps::Delivrer: Refus = VerifierDelivrance(LireCasCorps(Moi, Cible), LM, LM.DelivranceMargeCm); break;
		case EHotPointGesteSurCorps::Fouiller: Refus = VerifierFouille(LireCasCorps(Moi, Cible), LM, LM.DelivranceMargeCm); break;
		default: Refus = VerifierReleve(LireCasReleve(Moi, Cible), Ligne(), Ligne().ReleveMargeReseauCm); break;
		}
		if (Refus.IsEmpty() && Type == EHotPointGesteSurCorps::Menotter && FVector::Dist2D(Moi->GetActorLocation(), DepartGeste) > LM.BougerMaxCm)
		{
			Refus = FString::Printf(TEXT("le policier a bouge de %.0f cm (permis %.0f)"), FVector::Dist2D(Moi->GetActorLocation(), DepartGeste), LM.BougerMaxCm);
		}
		if (!Refus.IsEmpty())
		{
			ServeurCouperReleve(*Refus);
		}
		else if (ProtectionDe() < ProtectionDebut - 0.01f)
		{
			ServeurCouperReleve(Type == EHotPointGesteSurCorps::Relever ? TEXT("le sauveteur est touche") : TEXT("celui qui agit est touche"));
		}
		else
		{
			EcouleReleve += Dt;
			if (EcouleReleve >= DureeGeste())
			{
				const float Fait = EcouleReleve;
				CibleReleve = nullptr;
				TypeGeste = EHotPointGesteSurCorps::Aucun;
				DebutReleveS = 0.0;
				EcouleReleve = 0.f;
				UHotPointSante* SC = Cible->FindComponentByClass<UHotPointSante>();
				UHotPointArrestation* Arr = Cible->FindComponentByClass<UHotPointArrestation>();
				if (Type == EHotPointGesteSurCorps::Menotter)
				{
					// menotté sur place (il passe à genoux, intouchable) ; le délai de la règle B3 (90 s) remplace celui d'Arrestation.csv
					const bool bFait = Arr && Arr->ServeurMenotter(Moi);
					if (bFait)
					{
						Arr->ServeurDefinirResteSurPlace(LM.MenotteDelaiS);
					}
					++NbMenottesReussies;
					UE_LOG(LogHotPoint, Warning, TEXT("ATERRE : menottes de %s par %s %s apres %.2f s"), *Cible->GetName(), *Moi->GetName(),
						bFait ? TEXT("REUSSIES : menotte") : TEXT("SANS EFFET (refusees par l'arrestation)"), Fait);
				}
				else if (Type == EHotPointGesteSurCorps::Fouiller)
				{
					if (UHotPointProcedure* Pr = UHotPointProcedure::De(Moi)) { Pr->ServeurFouilleFaite(Cible); }
				}
				else if (Type == EHotPointGesteSurCorps::Delivrer)
				{
					const bool bFait = Arr && Arr->ServeurLibererPar(Moi);
					++NbDelivrancesReussies;
					UE_LOG(LogHotPoint, Warning, TEXT("ATERRE : delivrance de %s par %s %s apres %.2f s : sante %.0f"), *Cible->GetName(), *Moi->GetName(),
						bFait ? TEXT("REUSSIE") : TEXT("SANS EFFET (refusee par l'arrestation)"), Fait, SC ? SC->GetSante() : -1.f);
				}
				else
				{
					const bool bRelevee = SC && SC->ServeurRelever(Moi);
					++NbRelevesReussies;
					UE_LOG(LogHotPoint, Warning, TEXT("ATERRE : releve de %s par %s %s apres %.2f s : sante %.0f"), *Cible->GetName(), *Moi->GetName(),
						bRelevee ? TEXT("REUSSIE") : TEXT("SANS EFFET (relever refuse par la sante)"), Fait, SC ? SC->GetSante() : -1.f);
				}
				HotPointATerreLibererCorps(Moi, Cible, Type);
			}
		}
	}
	if (bSeRendre)
	{
		const FString Refus = VerifierSeRendre(LireCasSeRendre(Moi), LigneMenottes());
		if (!Refus.IsEmpty())
		{
			ServeurCouperSeRendre(*Refus);
		}
		else
		{
			EcouleSeRendre += Dt;
			if (EcouleSeRendre >= LigneMenottes().SeRendreS)
			{
				UHotPointArrestation* Arr = Moi->FindComponentByClass<UHotPointArrestation>();
				UE_LOG(LogHotPoint, Warning, TEXT("ATERRE : se rendre de %s REUSSI apres %.2f s : arrestation confirmee"), *Moi->GetName(), EcouleSeRendre);
				bSeRendre = false;
				DebutSeRendreS = 0.0;
				EcouleSeRendre = 0.f;
				++NbRendusReussis;
				bDernierRendu = true;
				if (Arr)
				{
					Arr->ServeurConfirmerArrestation();
				}
			}
		}
	}
	if (bAbandon)
	{
		const FString Refus = VerifierAbandon(LireCasAbandon(Moi), Ligne());
		if (!Refus.IsEmpty())
		{
			ServeurCouperAbandon(*Refus);
		}
		else
		{
			EcouleAbandon += Dt;
			if (EcouleAbandon >= Ligne().AbandonMaintienS)
			{
				UHotPointSante* S = Moi->FindComponentByClass<UHotPointSante>();
				const bool bFait = S && S->ServeurAbandonner();
				++NbAbandonsReussis;
				UE_LOG(LogHotPoint, Warning, TEXT("ATERRE : abandon de %s %s apres %.2f s"), *Moi->GetName(), bFait ? TEXT("REUSSI : mort") : TEXT("SANS EFFET"), EcouleAbandon);
				bAbandon = false;
				DebutAbandonS = 0.0;
				EcouleAbandon = 0.f;
			}
		}
	}
}

// ============================================================================================================
// Le ramper : la borne de vitesse, avant chaque pas (serveur et joueur)
// ============================================================================================================

void UHotPointATerrePack::BeginPlay()
{
	Super::BeginPlay();
	ACharacter* Perso = Cast<ACharacter>(GetOwner());
	if (!Perso)
	{
		return;
	}
	// après le personnage et le composant principal de la base (qui posent leurs vitesses), avant le mouvement (qui fait le pas)
	// CharacterMovement précède déjà le Tick du FPS. Imposer l'inverse crée une boucle.
	if (!Perso->IsA<AHotPointJoueurFPS>()) { AddTickPrerequisiteActor(Perso); }
	TInlineComponentArray<UActorComponent*> Composants(Perso);
	for (UActorComponent* C : Composants)
	{
		if (C && C != this && C->GetClass()->GetName().StartsWith(TEXT("BP_MainComponent")))
		{
			AddTickPrerequisiteComponent(C);
		}
	}
	if (UCharacterMovementComponent* Mouvement = Perso->GetCharacterMovement())
	{
		Mouvement->AddTickPrerequisiteComponent(this);
	}
	Perso->OnCharacterMovementUpdated.AddDynamic(this, &UHotPointATerrePack::SurPas);
}

void UHotPointATerrePack::SurPas(float DeltaSeconds, FVector AnciennePlace, FVector AncienneVitesse)
{
	ACharacter* Perso = Cast<ACharacter>(GetOwner());
	UCharacterMovementComponent* Mouvement = Perso ? Perso->GetCharacterMovement() : nullptr;
	const UHotPointSante* S = Perso ? Perso->FindComponentByClass<UHotPointSante>() : nullptr;
	if (!Mouvement || !Mouvement->UpdatedComponent || !S || !S->EstATerre() || S->EstMort() || DeltaSeconds <= 0.f)
	{
		return;
	}
	const UHotPointBlessure* B = Perso->FindComponentByClass<UHotPointBlessure>();
	const FHotPointLigneArrestation& L = LigneArrestation();
	const float Max = VitesseRamper(B && B->EstFige(), B && B->EstSurLeDos(), L.blesse_ventre_cm_s, L.blesse_dos_cm_s);
	const FVector Place = Mouvement->UpdatedComponent->GetComponentLocation();
	const FVector APlat(Place.X - AnciennePlace.X, Place.Y - AnciennePlace.Y, 0.0);
	const double Permis = static_cast<double>(Max) * DeltaSeconds;
	if (APlat.Size() > Permis + 0.01)
	{
		// ramené sur le chemin déjà parcouru (aucun mur entre les deux) ; la hauteur reste celle du pas (sol, pente)
		const FVector Bornee = AnciennePlace + APlat.GetSafeNormal() * Permis + FVector(0.0, 0.0, Place.Z - AnciennePlace.Z);
		Mouvement->UpdatedComponent->SetWorldLocation(Bornee, false, nullptr, ETeleportType::None);
		++NbPasBornes;
	}
	const FVector V = Mouvement->Velocity;
	const FVector VPlat(V.X, V.Y, 0.0);
	if (VPlat.Size() > Max)
	{
		const FVector VB = VPlat.GetSafeNormal() * Max;
		Mouvement->Velocity = FVector(VB.X, VB.Y, V.Z);
	}
}

void UHotPointATerrePack::EndPlay(const EEndPlayReason::Type Raison)
{
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		ServeurCouperReleve(TEXT("le sauveteur quitte la partie"));
		ServeurCouperSeRendre(TEXT("il quitte la partie"));
	}
	Super::EndPlay(Raison);
}

void UHotPointATerrePack::BornerVitesse()
{
	ACharacter* Perso = Cast<ACharacter>(GetOwner());
	UCharacterMovementComponent* Mouvement = Perso ? Perso->GetCharacterMovement() : nullptr;
	const UHotPointSante* S = Perso ? Perso->FindComponentByClass<UHotPointSante>() : nullptr;
	if (!Mouvement)
	{
		return;
	}
	const bool bAuSol = S && S->EstATerre() && !S->EstMort();
	// T01 étape 4 (01.12) : pendant les 20 s de mise en place, personne ne bouge (fiche 01 « Mise en place ») ; le moment est répliqué :
	// le serveur et le joueur qui prédit appliquent la même borne, comme pour le ramper
	const UHotPointPartie* Partie = UHotPointPartie::Get(this);
	const bool bMiseEnPlace = Partie && Partie->GetMoment() == EHotPointMomentPartie::MiseEnPlace;
	if (!bAuSol && !bMiseEnPlace)
	{
		if (bBorne)
		{
			Mouvement->MaxWalkSpeed = MarcheAvant;
			Mouvement->MaxWalkSpeedCrouched = AccroupiAvant;
			bBorne = false;
			Borne = -1.f;
		}
		return;
	}
	if (!bBorne)
	{
		MarcheAvant = Mouvement->MaxWalkSpeed;
		AccroupiAvant = Mouvement->MaxWalkSpeedCrouched;
		bBorne = true;
	}
	const UHotPointBlessure* B = Perso->FindComponentByClass<UHotPointBlessure>();
	const FHotPointLigneArrestation& L = LigneArrestation();
	Borne = bMiseEnPlace ? 0.f : VitesseRamper(B && B->EstFige(), B && B->EstSurLeDos(), L.blesse_ventre_cm_s, L.blesse_dos_cm_s);
	Mouvement->MaxWalkSpeed = Borne;
	Mouvement->MaxWalkSpeedCrouched = Borne;
}

void UHotPointATerrePack::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	APawn* Pion = Cast<APawn>(GetOwner());
	if (!Pion)
	{
		return;
	}
	// la borne : là où le pas se calcule (le serveur, et le joueur qui prédit le sien)
	if (Pion->HasAuthority() || Pion->IsLocallyControlled())
	{
		BornerVitesse();
		// 02.12 : menotté, le déplacement reste coupé (la base peut le rendre d'elle-même) ; libre, l'arrestation le rend
		if (UHotPointArrestation* Arr = Pion->FindComponentByClass<UHotPointArrestation>(); Arr && Arr->EstImmobilise())
		{
			Arr->AppliquerPosture();
		}
	}
	if (Pion->HasAuthority())
	{
		ServeurAvancer(DeltaTime);
	}
	TickLocal(DeltaTime);
}

// ============================================================================================================
// Joueur local : touches et invites
// ============================================================================================================

void UHotPointATerrePack::TickLocal(float DeltaTime)
{
	APawn* Moi = Cast<APawn>(GetOwner());
	APlayerController* PC = Moi ? Cast<APlayerController>(Moi->GetController()) : nullptr;
	if (!PC || !PC->IsLocalController())
	{
		return;
	}
	const FHotPointLigneATerre& L = Ligne();
	const FHotPointLigneMenottes LM = LigneMenottesDe(Moi);
	const UHotPointSante* S = Moi->FindComponentByClass<UHotPointSante>();
	const UHotPointArrestation* MonArr = Moi->FindComponentByClass<UHotPointArrestation>();
	const bool bMort = S && S->EstMort();
	const bool bAuSol = S && S->EstATerre() && !bMort;
	const bool bMenotte = MonArr && MonArr->EstMenotte();
	const bool bSuccombe = MonArr && MonArr->EstSuccombe();

	if (CibleTriche.IsValid())
	{
		if (TypeTriche == EHotPointGesteSurCorps::Menotter) { ServeurCommencerMenottes(CibleTriche.Get()); }
		else if (TypeTriche == EHotPointGesteSurCorps::Delivrer) { ServeurCommencerDelivrance(CibleTriche.Get()); }
		else if (TypeTriche == EHotPointGesteSurCorps::Plaquer) { ServeurDemanderPlaquage(CibleTriche.Get(), HeureServeur()); }
		else { ServeurCommencerReleve(CibleTriche.Get()); }
		UE_LOG(LogHotPoint, Warning, TEXT("ATERRE TRICHE : %s partie vers le serveur (%s)"), NomGeste(TypeTriche), *CibleTriche->GetName());
		CibleTriche.Reset();
	}
	if (bAbandonTriche)
	{
		ServeurCommencerAbandon();
		UE_LOG(LogHotPoint, Warning, TEXT("ATERRE TRICHE : abandon parti vers le serveur"));
		bAbandonTriche = false;
	}
	if (bSeRendreTriche)
	{
		ServeurCommencerSeRendre();
		UE_LOG(LogHotPoint, Warning, TEXT("ATERRE TRICHE : se rendre parti vers le serveur"));
		bSeRendreTriche = false;
	}

	// la cible : un corps devant le regard, à portée, sur lequel un geste est permis vu d'ici (le serveur juge de nouveau) :
	// un allié à terre (relever), un voleur recherché à terre (menotter, policier), un menotté (délivrer, voleur)
	ProchaineRecherche -= DeltaTime;
	if (ProchaineRecherche <= 0.f)
	{
		ProchaineRecherche = 0.1f;
		CibleVisee.Reset();
		TypeVise = EHotPointGesteSurCorps::Aucun;
		bGradeManque = false;
		if (!EstNeutralise(Moi))
		{
			FVector Oeil;
			FRotator Regard;
			PC->GetPlayerViewPoint(Oeil, Regard);
			const double Cos = FMath::Cos(FMath::DegreesToRadians(static_cast<double>(L.ReleveConeDeg)));
			const float PorteeMax2 = FMath::Square(FMath::Max(FMath::Max(L.RelevePorteeCm, LM.PorteeCm), FMath::Max(LM.DelivrancePorteeCm, LM.PlaquagePorteeCm)) + 1.f);
			float Mieux = TNumericLimits<float>::Max();
			for (TActorIterator<ACharacter> It(GetWorld()); It; ++It)
			{
				if (*It == Moi)
				{
					continue;
				}
				// les plus longues portées d'abord : la foule entière se lisait dix fois par seconde
				if (FVector::DistSquared(It->GetActorLocation(), Moi->GetActorLocation()) > PorteeMax2) { continue; }
				EHotPointGesteSurCorps Type = EHotPointGesteSurCorps::Aucun;
				const FHotPointCasCorps Cas = LireCasCorps(Moi, *It);
				if (VerifierReleve(LireCasReleve(Moi, *It), L, 0.f).IsEmpty()) { Type = EHotPointGesteSurCorps::Relever; }
				else if (VerifierMenottes(Cas, LM, 0.f).IsEmpty()) { Type = EHotPointGesteSurCorps::Menotter; }
				else if (VerifierDelivrance(Cas, LM, 0.f).IsEmpty()) { Type = EHotPointGesteSurCorps::Delivrer; }
				else if (VerifierFouille(Cas, LM, 0.f).IsEmpty() && !HotPointProcedure::DejaFouille(Moi, *It)) { Type = EHotPointGesteSurCorps::Fouiller; }
				else if (VerifierPlaquage(Cas, LM, 0.f).IsEmpty()) { Type = EHotPointGesteSurCorps::Plaquer; }
				if (Type == EHotPointGesteSurCorps::Aucun)
				{
					bGradeManque |= VerifierFouille(Cas, LM, 0.f) == RefusGrade;
					continue;
				}
				const FVector Vers = (It->GetActorLocation() - Moi->GetActorLocation()).GetSafeNormal2D();
				if (FVector::DotProduct(Vers, Regard.Vector().GetSafeNormal2D()) < Cos)
				{
					continue;
				}
				const float D = FVector::Dist(It->GetActorLocation(), Moi->GetActorLocation());
				if (D < Mieux)
				{
					Mieux = D;
					CibleVisee = *It;
					TypeVise = Type;
				}
			}
		}
	}

	const bool bMenu = UHotPointMenusPack::EstOuvert(GetWorld());
	const bool bE = (PC->IsInputKeyDown(HotPointTouches::Touche(TEXT("Agir"))) || CVarATerreToucheE.GetValueOnGameThread() != 0) && !bMenu;
	if (!bE)
	{
		if (bReleveEnvoyee)
		{
			bReleveEnvoyee = false;
			ServeurArreterReleve();
		}
	}
	else if (!bReleveEnvoyee && CibleVisee.IsValid())
	{
		bReleveEnvoyee = true;
		if (TypeVise == EHotPointGesteSurCorps::Plaquer) { ServeurDemanderPlaquage(CibleVisee.Get(), HeureServeur()); }
		else if (TypeVise == EHotPointGesteSurCorps::Menotter) { ServeurCommencerMenottes(CibleVisee.Get()); }
		else if (TypeVise == EHotPointGesteSurCorps::Fouiller) { ServeurCommencerFouille(CibleVisee.Get()); }
		else if (TypeVise == EHotPointGesteSurCorps::Delivrer) { ServeurCommencerDelivrance(CibleVisee.Get()); }
		else { ServeurCommencerReleve(CibleVisee.Get()); }
	}

	// X : abandonner (à terre) ou se rendre (menotté), seulement quand c'est permis vu d'ici (le serveur juge de nouveau)
	const FString RefusAbandon = bAuSol ? VerifierAbandon(LireCasAbandon(Moi), L) : FString(TEXT("debout"));
	const FString RefusRendre = bMenotte ? VerifierSeRendre(LireCasSeRendre(Moi), LM) : FString(TEXT("pas menotte"));
	const bool bX = (PC->IsInputKeyDown(EKeys::X) || CVarATerreToucheX.GetValueOnGameThread() != 0) && !bMenu;
	if (!bX)
	{
		if (bAbandonEnvoye)
		{
			bAbandonEnvoye = false;
			ServeurArreterAbandon();
		}
		if (bSeRendreEnvoye)
		{
			bSeRendreEnvoye = false;
			ServeurArreterSeRendre();
		}
	}
	else if (!bAbandonEnvoye && bAuSol && RefusAbandon.IsEmpty())
	{
		bAbandonEnvoye = true;
		ServeurCommencerAbandon();
	}
	else if (!bSeRendreEnvoye && bMenotte && RefusRendre.IsEmpty())
	{
		bSeRendreEnvoye = true;
		ServeurCommencerSeRendre();
	}

	// l'invite (une ligne, lue par les essais) et la carte d'état du corps (07.8, 07.9 : ce que dessine l'interface)
	Invite.Reset();
	InviteAvancee = -1.f;
	Ecran = FHotPointEcranCorps();
	if (bMort || bSuccombe)
	{
		Invite = bSuccombe ? TEXT("ARRÊTÉ — la police t'emmène") : TEXT("HORS DE COMBAT");
		Ecran.Etat = EHotPointEtatCorpsEcran::Fini;
		Ecran.Titre = bSuccombe ? TEXT("ARRÊTÉ") : TEXT("HORS DE COMBAT");
		Ecran.Aide = bSuccombe ? TEXT("La police t'emmène") : FString();
		return;
	}
	// T133 : en cellule : le temps qui reste, et les deux sorties
	if (MonArr && MonArr->EstEnCellule())
	{
		const double Reste = MonArr->GetFinCellule() - HeureServeur();
		FHotPointLigneArrestation LigneCellule;
		const double Peine = HotPointTableArrestation::Trouver(MonArr->GetVersion(), LigneCellule) ? LigneCellule.cellule_s : 180.0;
		Invite = FString::Printf(TEXT("EN CELLULE  %s"), *Minutes(Reste));
		InviteAvancee = FMath::Clamp(static_cast<float>(Reste / FMath::Max(1.0, Peine)), 0.f, 1.f);
		Ecran.Etat = EHotPointEtatCorpsEcran::Cellule;
		Ecran.Titre = TEXT("EN CELLULE");
		Ecran.Compteur = Minutes(Reste);
		Ecran.Anneau = InviteAvancee;
		// l'évasion au crochet : un appui, un envoi ; le serveur juge
		const double Heure = HeureServeur();
		const bool bAgir = (PC->IsInputKeyDown(HotPointTouches::Touche(TEXT("Agir"))) || CVarATerreToucheE.GetValueOnGameThread() != 0) && !UHotPointMenusPack::EstOuvert(GetWorld());
		if (bAgir && !bCrochetE)
		{
			const_cast<UHotPointArrestation*>(MonArr)->ServerCrocheter(Heure);
		}
		bCrochetE = bAgir;
		const double Clic = MonArr->GetCrochetClic();
		const int32 Voulus = FMath::RoundToInt32(AHotPointCellule::ReglageCrochet(TEXT("crans"), 5.f));
		const int32 Ronde = AHotPointCellule::Ronde(Heure);
		if (Ronde == 2)
		{
			Ecran.Aide = TEXT("LA RONDE PASSE : ne touche à rien");
		}
		else if (Heure < MonArr->GetCrochetReprise())
		{
			Ecran.Aide = FString::Printf(TEXT("Crochet dans %d s"), FMath::CeilToInt32(MonArr->GetCrochetReprise() - Heure));
		}
		else if (Clic > 0.0 && Heure < Clic)
		{
			Ecran.Aide = TEXT("Écoute le clic…");
		}
		else if (Clic > 0.0 && Heure <= Clic + AHotPointCellule::ReglageCrochet(TEXT("perime_s"), 1.5f))
		{
			Ecran.Aide = TEXT("CLIC ! E");
			if (ClicCrochetSonne != Clic)
			{
				ClicCrochetSonne = Clic;
				if (USoundBase* Son = LoadObject<USoundBase>(nullptr, TEXT("/Game/HotPoint/Audio/HP_Clic.HP_Clic")))
				{
					UGameplayStatics::PlaySound2D(this, Son);
				}
			}
		}
		else
		{
			Ecran.Aide = TEXT("E : crocheter sans bruit");
		}
		if (Ronde == 1)
		{
			Ecran.Aide += TEXT("  (des pas approchent)");
		}
		Ecran.Aide2 = FString::Printf(TEXT("Goupilles %d/%d. Un complice peut aussi forcer la grille."), MonArr->GetCrochetCrans(), Voulus);
		return;
	}
	// celui qui agit sur moi : un allié me relève, un policier me menotte, un allié me délivre (debout et libre : personne)
	for (TActorIterator<ACharacter> It(GetWorld()); EstNeutralise(Moi) && It; ++It)
	{
		const UHotPointATerrePack* Autre = De(*It);
		if (*It != Moi && Autre && Autre->GetCibleReleve() == Moi)
		{
			const EHotPointGesteSurCorps T = Autre->GetTypeGeste();
			Invite = T == EHotPointGesteSurCorps::Fouiller ? TEXT("On te fouille") : T == EHotPointGesteSurCorps::Menotter ? TEXT("On te menotte !") : (T == EHotPointGesteSurCorps::Delivrer ? TEXT("Un allié te délivre") : TEXT("Un allié te relève"));
			InviteAvancee = Autre->GetAvancementReleve();
			Ecran.Etat = EHotPointEtatCorpsEcran::Geste;
			Ecran.Titre = T == EHotPointGesteSurCorps::Fouiller ? TEXT("ON TE FOUILLE") : T == EHotPointGesteSurCorps::Menotter ? TEXT("ON TE MENOTTE") : (T == EHotPointGesteSurCorps::Delivrer ? TEXT("DÉLIVRANCE") : TEXT("RELÈVE"));
			Ecran.Aide = T == EHotPointGesteSurCorps::Fouiller ? TEXT("La police saura ce que tu portes") : T == EHotPointGesteSurCorps::Menotter ? TEXT("Un allié peut encore l'arrêter") : (T == EHotPointGesteSurCorps::Delivrer ? TEXT("Un allié te délivre : tu gardes tout") : TEXT("Un allié te relève"));
			Ecran.Anneau = InviteAvancee;
			return;
		}
	}
	if (MonArr && MonArr->EstPlaque())
	{
		const double Fin = MonArr->GetFinPlaque();
		Invite = FString::Printf(TEXT("PLAQUÉ  %s"), *Minutes(Fin - HeureServeur()));
		InviteAvancee = FMath::Clamp(static_cast<float>((Fin - HeureServeur()) / FMath::Max(0.1f, LM.PlaquageAuSolS)), 0.f, 1.f);
		Ecran.Etat = EHotPointEtatCorpsEcran::Plaque;
		Ecran.Titre = TEXT("PLAQUÉ");
		Ecran.Compteur = Minutes(Fin - HeureServeur());
		Ecran.Anneau = InviteAvancee;
		Ecran.Aide = TEXT("Le policier peut te menotter");
		return;
	}
	if (bMenotte)
	{
		const double Fin = MonArr->GetFinSurPlace();
		const double Debut = MonArr->GetDebutSurPlace();
		const double Maintenant = HeureServeur();
		Ecran.Etat = EHotPointEtatCorpsEcran::Menotte;
		Ecran.Titre = TEXT("MENOTTÉ");
		Ecran.Compteur = Minutes(Fin - Maintenant);
		Ecran.Anneau = Fin > Debut ? FMath::Clamp(static_cast<float>((Fin - Maintenant) / (Fin - Debut)), 0.f, 1.f) : -1.f;
		Ecran.Aide = TEXT("Un allié peut te délivrer : tu gardes tout");
		Ecran.Aide2 = TEXT("Ton équipe voit où tu es");
		{
			const FHotPointCasSeRendre CasRendre = LireCasSeRendre(Moi);
			if (CasRendre.bMenotte && CasRendre.bLiberable && !CasRendre.bTenu)
			{
				Ecran.Touche = TEXT("X");
				Ecran.Action = FString::Printf(TEXT("maintenir %.0f s : se rendre"), LM.SeRendreS);
				if (!RefusRendre.IsEmpty() && CasRendre.DepuisS < LM.SeRendreApresS)
				{
					Ecran.RaisonGrisee = FString::Printf(TEXT("dans %s"), *Minutes(LM.SeRendreApresS - CasRendre.DepuisS));
				}
			}
		}
		if (bSeRendre)
		{
			Invite = TEXT("X (maintenir) — Se rendre…");
			InviteAvancee = GetAvancementSeRendre();
			Ecran.ActionAvancee = InviteAvancee;
			return;
		}
		Invite = FString::Printf(TEXT("MENOTTÉ  %s — un allié peut te délivrer"), *Minutes(Fin - Maintenant));
		if (RefusRendre.IsEmpty())
		{
			Invite += TEXT("   ·   X (maintenir) : se rendre");
		}
		InviteAvancee = Fin > Debut ? FMath::Clamp(static_cast<float>((Fin - Maintenant) / (Fin - Debut)), 0.f, 1.f) : -1.f;
		return;
	}
	if (bAuSol)
	{
		const double Fin = S->GetFinATerre();
		const double Debut = S->GetDebutATerre();
		const double Maintenant = HeureServeur();
		Ecran.Etat = EHotPointEtatCorpsEcran::ATerre;
		Ecran.Titre = TEXT("À TERRE");
		Ecran.Compteur = Fin > 0.0 ? Minutes(Fin - Maintenant) : FString();
		Ecran.Anneau = Fin > Debut ? FMath::Clamp(static_cast<float>((Fin - Maintenant) / (Fin - Debut)), 0.f, 1.f) : -1.f;
		Ecran.Aide = TEXT("Un allié peut te relever");
		{
			// l'allié debout le plus proche (même camp), vu d'ici : la distance aide à décider d'attendre ou d'abandonner
			const AHotPointEtatJoueur* MonEtat = AHotPointEtatJoueur::De(Moi);
			const EHotPointEquipe MonCamp = MonEtat ? MonEtat->GetEquipe() : EHotPointEquipe::Aucune;
			double Proche = TNumericLimits<double>::Max();
			for (TActorIterator<ACharacter> It(GetWorld()); It; ++It)
			{
				const AHotPointEtatJoueur* Sien = AHotPointEtatJoueur::De(*It);
				if (*It == Moi || !Sien || MonCamp == EHotPointEquipe::Aucune || Sien->GetEquipe() != MonCamp || EstNeutralise(*It))
				{
					continue;
				}
				Proche = FMath::Min(Proche, FVector::Dist(It->GetActorLocation(), Moi->GetActorLocation()) / 100.0);
			}
			Ecran.Aide2 = Proche < 1e8 ? FString::Printf(TEXT("Allié le plus proche : %.0f m"), Proche) : FString(TEXT("Aucun allié debout"));
			const FHotPointCasAbandon CasAbandon = LireCasAbandon(Moi);
			if (!CasAbandon.bTenu)
			{
				Ecran.Touche = TEXT("X");
				Ecran.Action = CasAbandon.Camp == EHotPointEquipe::Police ? FString::Printf(TEXT("maintenir %.0f s : abandonner"), L.AbandonMaintienS)
					: FString::Printf(TEXT("maintenir %.0f s : abandonner (tu perds ce que tu portes)"), L.AbandonMaintienS);
				const float Apres = CasAbandon.Camp == EHotPointEquipe::Police ? L.AbandonApresPoliceS : L.AbandonApresVoleurS;
				if (CasAbandon.DepuisS < Apres)
				{
					Ecran.RaisonGrisee = FString::Printf(TEXT("dans %s"), *Minutes(Apres - CasAbandon.DepuisS));
				}
				else if (!RefusAbandon.IsEmpty())
				{
					Ecran.RaisonGrisee = TEXT("Policier trop proche");
				}
			}
		}
		if (bAbandon)
		{
			Invite = TEXT("X (maintenir) — Abandonner…");
			InviteAvancee = GetAvancementAbandon();
			Ecran.ActionAvancee = InviteAvancee;
			return;
		}
		Invite = Fin > 0.0 ? FString::Printf(TEXT("À TERRE  %s — un allié peut te relever"), *Minutes(Fin - Maintenant)) : FString(TEXT("À TERRE — un allié te relève"));
		if (RefusAbandon.IsEmpty())
		{
			Invite += TEXT("   ·   X (maintenir) : abandonner");
		}
		InviteAvancee = Fin > Debut ? FMath::Clamp(static_cast<float>((Fin - Maintenant) / (Fin - Debut)), 0.f, 1.f) : -1.f;
		return;
	}
	const EHotPointGesteSurCorps Montre = CibleReleve ? TypeGeste : (CibleVisee.IsValid() ? TypeVise : EHotPointGesteSurCorps::Aucun);
	if (Montre != EHotPointGesteSurCorps::Aucun)
	{
		Invite = Montre == EHotPointGesteSurCorps::Fouiller ? TEXT("E (maintenir) — Fouiller") : Montre == EHotPointGesteSurCorps::Plaquer ? TEXT("E — Plaquer") : Montre == EHotPointGesteSurCorps::Menotter ? TEXT("E (maintenir) — Menotter")
			: (Montre == EHotPointGesteSurCorps::Delivrer ? TEXT("E (maintenir) — Délivrer") : TEXT("E (maintenir) — Relever"));
		InviteAvancee = CibleReleve ? GetAvancementReleve() : -1.f;
	}
	else if (bGradeManque)
	{
		FString Raison;
		const UHotPointCarriere* C = UHotPointCarriere::De(Cast<APawn>(Moi)->GetPlayerState());
		if (C && !C->GradeOuvre(TEXT("FOUILLE"), &Raison)) { Invite = TEXT("Fouiller : ") + Raison; }
	}
}

// ============================================================================================================
// Sondes
// ============================================================================================================

FString UHotPointATerrePack::InviteDe(const AActor* Acteur)
{
	const UHotPointATerrePack* C = De(Acteur);
	return C ? C->Invite : FString();
}

FString UHotPointATerrePack::GesteDe(const AActor* Acteur)
{
	const UHotPointBlessure* B = Acteur ? Acteur->FindComponentByClass<UHotPointBlessure>() : nullptr;
	if (!B)
	{
		return TEXT("-1 aucun composant");
	}
	const UAnimSequenceBase* Anim = B->GetAnimationJouee();
	return FString::Printf(TEXT("%d %s"), static_cast<int32>(B->GetGesteCorps()), Anim ? *Anim->GetName() : TEXT("-"));
}

bool UHotPointATerrePack::CorpsVisibleDe(const AActor* Acteur)
{
	const UHotPointBlessure* B = Acteur ? Acteur->FindComponentByClass<UHotPointBlessure>() : nullptr;
	return B && B->GetCorpsSepare() != nullptr;
}

int32 UHotPointATerrePack::PasBornesDe(const AActor* Acteur)
{
	const UHotPointATerrePack* C = De(Acteur);
	return C ? C->NbPasBornes : -1;
}

bool UHotPointATerrePack::CacheDe(const AActor* Acteur)
{
	return Acteur && Acteur->IsHidden();
}

int32 UHotPointATerrePack::ArrestationDe(const AActor* Acteur)
{
	const UHotPointArrestation* A = Acteur ? Acteur->FindComponentByClass<UHotPointArrestation>() : nullptr;
	return A ? static_cast<int32>(A->GetEtat()) : -1;
}

float UHotPointATerrePack::BorneDe(const AActor* Acteur)
{
	const UHotPointATerrePack* C = De(Acteur);
	return (C && C->bBorne) ? C->Borne : -1.f;
}

void UHotPointATerrePack::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UHotPointATerrePack, CibleReleve);
	DOREPLIFETIME(UHotPointATerrePack, DebutReleveS);
	DOREPLIFETIME(UHotPointATerrePack, DureeGesteS);
	DOREPLIFETIME(UHotPointATerrePack, bAbandon);
	DOREPLIFETIME(UHotPointATerrePack, DebutAbandonS);
	DOREPLIFETIME(UHotPointATerrePack, TypeGeste);
	DOREPLIFETIME(UHotPointATerrePack, bSeRendre);
	DOREPLIFETIME(UHotPointATerrePack, DebutSeRendreS);
}
