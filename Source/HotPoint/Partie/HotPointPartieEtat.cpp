#include "Partie/HotPointPartieEtat.h"

#include "Engine/World.h"
#include "HotPoint.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointReapparitionPartie.h"
#include "Partie/HotPointFinPartie.h"
#include "Partie/HotPointExtractionPartie.h"
#include "Partie/HotPointReanimation.h"

AHotPointPartieEtat::AHotPointPartieEtat()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(4.f);
}

double AHotPointPartieEtat::HeureServeur() const
{
	const UWorld* Monde = GetWorld();
	if (!Monde)
	{
		return 0.0;
	}
	if (!HasAuthority() && bDecalageClient)
	{
		return Monde->GetTimeSeconds() + DecalageClient;
	}
	const AGameStateBase* EtatJeu = Monde->GetGameState();
	return EtatJeu ? EtatJeu->GetServerWorldTimeSeconds() : Monde->GetTimeSeconds();
}

void AHotPointPartieEtat::PreReplication(IRepChangedPropertyTracker& ChangedPropertyTracker)
{
	Super::PreReplication(ChangedPropertyTracker);
	if (const UWorld* Monde = GetWorld())
	{
		HeureServeurEnvoiS = Monde->GetTimeSeconds();
	}
}

void AHotPointPartieEtat::OnRep_HeureEnvoi()
{
	const UWorld* Monde = GetWorld();
	if (!Monde || HasAuthority())
	{
		return;
	}
	const double Ici = Monde->GetTimeSeconds();
	Decalages.Add(TPair<double, double>(Ici, HeureServeurEnvoiS - Ici));
	Decalages.RemoveAll([Ici](const TPair<double, double>& D) { return Ici - D.Key > 10.0; });
	double Plus = Decalages[0].Value;
	for (const TPair<double, double>& D : Decalages)
	{
		Plus = FMath::Max(Plus, D.Value);
	}
	DecalageClient = Plus;
	bDecalageClient = true;
}

float AHotPointPartieEtat::GetHeurePartieS() const
{
	if (!bEnMarche)
	{
		return HeurePartieReferenceS;
	}
	return HeurePartieReferenceS + static_cast<float>(HeureServeur() - HeureServeurReferenceS) * Vitesse;
}

void AHotPointPartieEtat::ServeurDefinir(EHotPointMomentPartie NouveauMoment, float HeurePartieS, bool bMarche)
{
	if (!HasAuthority())
	{
		return;
	}
	Moment = NouveauMoment;
	HeurePartieReferenceS = HeurePartieS;
	HeureServeurReferenceS = HeureServeur();
	bEnMarche = bMarche;
	ForceNetUpdate();
}

void AHotPointPartieEtat::BeginPlay()
{
	Super::BeginPlay();
	if (UHotPointPartie* Partie = UHotPointPartie::Get(this))
	{
		Partie->EtatArrive(this);
	}
}

void AHotPointPartieEtat::ServeurDefinirCompteur(const FHotPointCompteurCamps& Nouveau)
{
	if (!HasAuthority() || Nouveau == Compteur)
	{
		return;
	}
	Compteur = Nouveau;
	ForceNetUpdate();
	OnRep_Compteur(); // la machine du serveur (hôte) l'affiche aussi
}

void AHotPointPartieEtat::OnRep_Compteur()
{
	if (UHotPointPartie* Partie = UHotPointPartie::Get(this))
	{
		Partie->OnCompteur.Broadcast(Compteur);
	}
}

void AHotPointPartieEtat::ServeurDefinirRecherches(const TArray<FHotPointRecherche>& Nouvelles)
{
	if (!HasAuthority())
	{
		return;
	}
	Recherches = Nouvelles;
	ForceNetUpdate();
	OnRep_Recherches(); // la machine du serveur (hôte) l'affiche aussi
}

void AHotPointPartieEtat::OnRep_Recherches()
{
	if (UHotPointPartie* Partie = UHotPointPartie::Get(this))
	{
		Partie->OnRecherches.Broadcast(Recherches);
	}
}

void AHotPointPartieEtat::OnRep_Moment()
{
	if (UHotPointPartie* Partie = UHotPointPartie::Get(this))
	{
		Partie->ClientMomentRecu(Moment);
	}
}

void AHotPointPartieEtat::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointPartieEtat, Moment);
	DOREPLIFETIME(AHotPointPartieEtat, HeurePartieReferenceS);
	DOREPLIFETIME(AHotPointPartieEtat, HeureServeurReferenceS);
	DOREPLIFETIME(AHotPointPartieEtat, Vitesse);
	DOREPLIFETIME(AHotPointPartieEtat, bEnMarche);
	DOREPLIFETIME(AHotPointPartieEtat, Compteur);
	DOREPLIFETIME(AHotPointPartieEtat, Recherches);
	DOREPLIFETIME(AHotPointPartieEtat, CampRenfort);
	DOREPLIFETIME(AHotPointPartieEtat, HeureServeurEnvoiS);
}

// ------------------------------------------------------------------------------------------------------------

AHotPointPartieJoueur::AHotPointPartieJoueur()
{
	bReplicates = true;
	bAlwaysRelevant = false;
	bOnlyRelevantToOwner = true;
	SetNetUpdateFrequency(2.f);
}

void AHotPointPartieJoueur::BeginPlay()
{
	Super::BeginPlay();
	if (UHotPointPartie* Partie = UHotPointPartie::Get(this))
	{
		Partie->CanalArrive(this);
	}
}

void AHotPointPartieJoueur::ServeurDire(const FHotPointAnnonce& Annonce)
{
	if (HasAuthority())
	{
		ClientAnnonce(Annonce);
	}
}

void AHotPointPartieJoueur::ServeurDefinirVies(uint8 NouvellesVies, EHotPointEtatVie NouvelEtat, const TArray<FHotPointVieJoueur>& NouvelleEquipe)
{
	if (!HasAuthority())
	{
		return;
	}
	Vies = NouvellesVies;
	EtatVie = NouvelEtat;
	Equipe = NouvelleEquipe;
	ForceNetUpdate();
}

void AHotPointPartieJoueur::ServeurDefinirRetour(const FHotPointRetour& Nouveau)
{
	if (HasAuthority())
	{
		Retour = Nouveau;
		ForceNetUpdate();
	}
}

void AHotPointPartieJoueur::ServerChoisirRetour_Implementation(const FHotPointChoixSalon& Choix)
{
	// l'appel n'arrive que du propriétaire du canal : il ne choisit que pour lui
	UE_LOG(LogHotPoint, Log, TEXT("RETOUR RESERVE : demande recue par le canal de %s"), *GetNameSafe(EtatJoueur));
	if (UHotPointSalon* Salon = UHotPointSalon::De(EtatJoueur))
	{
		Salon->ServeurChoisirRetour(Choix);
	}
}

void AHotPointPartieJoueur::ServerValiderRetour_Implementation()
{
	// l'appel n'arrive que du propriétaire du canal (son contrôleur) : il ne peut valider que pour lui
	if (UHotPointReapparitionPartie* R = UHotPointReapparitionPartie::Get(this))
	{
		R->ServeurValider(EtatJoueur);
	}
}

void AHotPointPartieJoueur::ServerApresElimination_Implementation(bool bRegarder)
{
	if (UHotPointFinPartie* F = UHotPointFinPartie::Get(this))
	{
		F->ServeurApresElimination(EtatJoueur, bRegarder);
	}
}

void AHotPointPartieJoueur::ServerRegarder_Implementation(APlayerState* Cible)
{
	if (UHotPointFinPartie* F = UHotPointFinPartie::Get(this))
	{
		F->ServeurRegarder(EtatJoueur, Cible);
	}
}

void AHotPointPartieJoueur::ServeurDefinirPointsOuverts(const TArray<FHotPointPointOuvert>& Nouveaux)
{
	if (HasAuthority() && Nouveaux != PointsOuverts)
	{
		PointsOuverts = Nouveaux;
		ForceNetUpdate();
	}
}

void AHotPointPartieJoueur::ServeurDefinirExtraction(const FHotPointEtatExtraction& Nouvelle)
{
	if (HasAuthority() && !(Nouvelle == Extraction))
	{
		Extraction = Nouvelle;
		ForceNetUpdate();
	}
}

void AHotPointPartieJoueur::ServerPartirExtraction_Implementation()
{
	// l'appel n'arrive que du propriétaire du canal : il ne peut partir que pour lui
	if (UHotPointExtractionPartie* X = UHotPointExtractionPartie::Get(this))
	{
		X->ServeurPartir(EtatJoueur);
	}
}

void AHotPointPartieJoueur::ServeurDefinirReanimation(const FHotPointReanimationVue& Nouvelle)
{
	if (HasAuthority() && !(Nouvelle == Reanimation))
	{
		Reanimation = Nouvelle;
		ForceNetUpdate();
	}
}

void AHotPointPartieJoueur::ServerReanimer_Implementation(APlayerState* Mort, bool bDebut)
{
	// l'appel n'arrive que du propriétaire du canal : il ne paie et ne tient E que pour lui
	if (UHotPointReanimation* R = UHotPointReanimation::Get(this))
	{
		if (bDebut)
		{
			R->ServeurCommencer(EtatJoueur, Mort);
		}
		else
		{
			R->ServeurArreter(EtatJoueur, TEXT("touche lachee"));
		}
	}
}

void AHotPointPartieJoueur::ServeurDefinirCibleSpectateur(APlayerState* Cible)
{
	if (HasAuthority())
	{
		CibleSpectateur = Cible;
		ForceNetUpdate();
	}
}

void AHotPointPartieJoueur::ServeurEnvoyerBilan(const FHotPointBilanPartie& SonBilan)
{
	if (HasAuthority())
	{
		ClientBilan(SonBilan);
	}
}

void AHotPointPartieJoueur::ClientBilan_Implementation(const FHotPointBilanPartie& SonBilan)
{
	Bilan = SonBilan;
	bBilanRecu = true;
	if (UHotPointPartie* Partie = UHotPointPartie::Get(this))
	{
		Partie->OnBilanRecu.Broadcast(Bilan);
	}
}

void AHotPointPartieJoueur::ClientAnnonce_Implementation(const FHotPointAnnonce& Annonce)
{
	Recues.Add(Annonce);
	if (UHotPointPartie* Partie = UHotPointPartie::Get(this))
	{
		Partie->OnAnnonce.Broadcast(Annonce);
	}
}

void AHotPointPartieJoueur::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointPartieJoueur, EtatJoueur);
	DOREPLIFETIME(AHotPointPartieJoueur, Vies);
	DOREPLIFETIME(AHotPointPartieJoueur, EtatVie);
	DOREPLIFETIME(AHotPointPartieJoueur, Equipe);
	DOREPLIFETIME(AHotPointPartieJoueur, Retour);
	DOREPLIFETIME(AHotPointPartieJoueur, CibleSpectateur);
	DOREPLIFETIME(AHotPointPartieJoueur, RenfortPct);
	DOREPLIFETIME(AHotPointPartieJoueur, Extraction);
	DOREPLIFETIME(AHotPointPartieJoueur, PointsOuverts);
	DOREPLIFETIME(AHotPointPartieJoueur, Reanimation);
}

void AHotPointPartieEtat::ServeurDefinirCampRenfort(EHotPointEquipe Camp)
{
	if (HasAuthority() && CampRenfort != Camp)
	{
		CampRenfort = Camp;
		ForceNetUpdate();
	}
}

void AHotPointPartieJoueur::ServeurDefinirRenfort(int32 Pct)
{
	const uint8 Nouveau = static_cast<uint8>(FMath::Clamp(Pct, 0, 255));
	if (HasAuthority() && RenfortPct != Nouveau)
	{
		RenfortPct = Nouveau;
		ForceNetUpdate();
	}
}
