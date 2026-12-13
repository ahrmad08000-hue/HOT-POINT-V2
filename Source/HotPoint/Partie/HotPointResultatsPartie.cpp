#include "Partie/HotPointResultatsPartie.h"

#include "Dom/JsonObject.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "HAL/FileManager.h"
#include "HotPoint.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Partie/HotPointCompteurPartie.h"
#include "Partie/HotPointDeconnexionPartie.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Progression/HotPointProgression.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace
{
	const TCHAR* ResultatsNomCamp(EHotPointEquipe Camp)
	{
		return Camp == EHotPointEquipe::Bandit ? TEXT("voleurs") : (Camp == EHotPointEquipe::Police ? TEXT("police") : TEXT("aucun"));
	}

	const TCHAR* ResultatsNomEtat(EHotPointEtatVie E)
	{
		switch (E)
		{
		case EHotPointEtatVie::EnJeu: return TEXT("en_jeu");
		case EHotPointEtatVie::AttenteRetour: return TEXT("attente_retour");
		case EHotPointEtatVie::Elimine: return TEXT("elimine");
		case EHotPointEtatVie::Parti: return TEXT("parti_convoi");
		case EHotPointEtatVie::HorsPartie: return TEXT("hors_partie");
		case EHotPointEtatVie::AttenteReanimation: return TEXT("attente_reanimation");
		}
		return TEXT("?");
	}
}

UHotPointResultatsPartie* UHotPointResultatsPartie::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointResultatsPartie>() : nullptr;
}

bool UHotPointResultatsPartie::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld() && HotPointPartieDonnees::ReglesActives(); // interrupteur général (Partie.csv)
}

void UHotPointResultatsPartie::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	DossierFichiers = FPaths::ProjectSavedDir() / TEXT("HotPoint") / TEXT("Resultats");
	if (UHotPointPartie* P = Collection.InitializeDependency<UHotPointPartie>())
	{
		HMoment = P->OnMoment.AddUObject(this, &UHotPointResultatsPartie::SurMoment);
	}
	Collection.InitializeDependency<UHotPointProgressionPartie>();
	if (UHotPointCompteurPartie* K = Collection.InitializeDependency<UHotPointCompteurPartie>())
	{
		HBilan = K->OnBilan.AddLambda([this](const FHotPointBilanPartie& B)
		{
			Bilan = B;
			bBilan = true;
		});
	}
	if (UHotPointDeconnexionPartie* D = Collection.InitializeDependency<UHotPointDeconnexionPartie>())
	{
		// parti sans revenir (L10) : « partie quittée », ni bonus de victoire ni XP de temps (B7)
		HAbsenceFinie = D->OnAbsenceFinie.AddLambda([this](const FHotPointAbsence& A, bool bElimine)
		{
			FHotPointResultatJoueur& Q = Quittees.AddDefaulted_GetRef();
			Q.Identite = A.Identite;
			Q.Nom = A.Nom;
			Q.Camp = A.Camp;
			Q.EtatFinal = bElimine ? EHotPointEtatVie::Elimine : EHotPointEtatVie::HorsPartie;
			Q.bPartieQuittee = !bElimine;
		});
	}
}

void UHotPointResultatsPartie::Deinitialize()
{
	if (UHotPointPartie* P = UHotPointPartie::Get(this))
	{
		P->OnMoment.Remove(HMoment);
	}
	if (UHotPointCompteurPartie* K = UHotPointCompteurPartie::Get(this))
	{
		K->OnBilan.Remove(HBilan);
	}
	if (UHotPointDeconnexionPartie* D = UHotPointDeconnexionPartie::Get(this))
	{
		D->OnAbsenceFinie.Remove(HAbsenceFinie);
	}
	Super::Deinitialize();
}

bool UHotPointResultatsPartie::EstServeur() const
{
	const UWorld* Monde = GetWorld();
	return Monde && Monde->GetNetMode() != NM_Client;
}

void UHotPointResultatsPartie::SurMoment(EHotPointMomentPartie Ancien, EHotPointMomentPartie Nouveau)
{
	if (!EstServeur())
	{
		return;
	}
	if (Nouveau == EHotPointMomentPartie::MiseEnPlace)
	{
		// une partie neuve : rien de la précédente
		Bilan = FHotPointBilanPartie();
		bBilan = false;
		bEnvoye = false;
		Quittees.Reset();
	}
	else if (Nouveau == EHotPointMomentPartie::Fermee)
	{
		Envoyer();
	}
}

void UHotPointResultatsPartie::Envoyer()
{
	if (bEnvoye)
	{
		return;
	}
	bEnvoye = true;
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	const UHotPointProgressionPartie* X = UHotPointProgressionPartie::Get(this);
	FHotPointResultatsPartie R;
	R.Date = FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M:%S"));
	R.HeureFinS = bBilan ? Bilan.HeureFinS : (P ? P->GetHeurePartieS() : 0.f);
	R.Gagnant = Bilan.Gagnant;
	R.DollarsVoleurs = Bilan.DollarsVoleurs;
	R.DollarsPolice = Bilan.DollarsPolice;
	R.ArrestationsConfirmees = Bilan.ArrestationsConfirmees;
	for (const FHotPointLigneBilan& L : Bilan.Lignes)
	{
		FHotPointResultatJoueur& J = R.Joueurs.AddDefaulted_GetRef();
		const APlayerState* PS = L.Joueur.Get();
		J.Identite = PS ? UHotPointDeconnexionPartie::Identite(PS) : L.Nom;
		J.Nom = L.Nom;
		J.Camp = L.Camp;
		J.EtatFinal = L.EtatFinal;
		J.ViesPerdues = L.ViesPerdues;
		J.Dollars = L.Dollars;
		J.Arrestations = L.Arrestations;
		J.Extractions = L.Extractions;
		J.bGagnant = L.bGagnant;
		J.bRenfort = L.bRenfort;
		J.DollarsGagnes = L.DollarsGagnes;
		if (const FHotPointXpPartie* F = (PS && X) ? X->GetFeuille(PS) : nullptr)
		{
			J.XpTotale = F->XpTotale;
			J.NiveauAvant = F->NiveauAvant;
			J.NiveauApres = F->NiveauApres;
		}
	}
	// les parties quittées (pas déjà dans le bilan : un absent revenu y est sous sa nouvelle fiche)
	for (const FHotPointResultatJoueur& Q : Quittees)
	{
		if (!R.Joueurs.ContainsByPredicate([&Q](const FHotPointResultatJoueur& J) { return J.Identite == Q.Identite; }))
		{
			R.Joueurs.Add(Q);
		}
	}
	Derniers = R;
	UE_LOG(LogHotPoint, Display, TEXT("Résultats : %d joueurs, gagnant %s"), R.Joueurs.Num(), ResultatsNomCamp(R.Gagnant));
	// en local tant que Nakama n'est pas là (L35)
	if (HotPointPartieDonnees::Reglage(TEXT("ecrire_resultats"), 1.f) > 0.5f)
	{
		IFileManager::Get().MakeDirectory(*DossierFichiers, true);
		const FString Chemin = DossierFichiers / FString::Printf(TEXT("partie_%s.json"), *FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S")));
		if (FFileHelper::SaveStringToFile(EnJson(R), *Chemin, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
		{
			DernierFichier = Chemin;
			UE_LOG(LogHotPoint, Display, TEXT("Résultats : écrits dans %s"), *Chemin);
		}
		else
		{
			UE_LOG(LogHotPoint, Warning, TEXT("Résultats : impossible d'écrire %s"), *Chemin);
		}
	}
	OnResultats.Broadcast(R);
}

FString UHotPointResultatsPartie::EnJson(const FHotPointResultatsPartie& R)
{
	TSharedRef<FJsonObject> Racine = MakeShared<FJsonObject>();
	Racine->SetStringField(TEXT("date"), R.Date);
	Racine->SetNumberField(TEXT("heure_fin_s"), R.HeureFinS);
	Racine->SetStringField(TEXT("gagnant"), ResultatsNomCamp(R.Gagnant));
	Racine->SetNumberField(TEXT("dollars_voleurs"), R.DollarsVoleurs);
	Racine->SetNumberField(TEXT("dollars_police"), R.DollarsPolice);
	Racine->SetNumberField(TEXT("arrestations_confirmees"), R.ArrestationsConfirmees);
	TArray<TSharedPtr<FJsonValue>> Joueurs;
	for (const FHotPointResultatJoueur& J : R.Joueurs)
	{
		TSharedRef<FJsonObject> O = MakeShared<FJsonObject>();
		O->SetStringField(TEXT("identite"), J.Identite);
		O->SetStringField(TEXT("nom"), J.Nom);
		O->SetStringField(TEXT("camp"), ResultatsNomCamp(J.Camp));
		O->SetStringField(TEXT("etat_final"), ResultatsNomEtat(J.EtatFinal));
		O->SetNumberField(TEXT("vies_perdues"), J.ViesPerdues);
		O->SetNumberField(TEXT("dollars"), J.Dollars);
		O->SetNumberField(TEXT("arrestations"), J.Arrestations);
		O->SetNumberField(TEXT("extractions"), J.Extractions);
		O->SetBoolField(TEXT("gagnant"), J.bGagnant);
		O->SetBoolField(TEXT("renfort"), J.bRenfort);
		O->SetNumberField(TEXT("dollars_gagnes"), J.DollarsGagnes);
		O->SetNumberField(TEXT("xp"), J.XpTotale);
		O->SetNumberField(TEXT("niveau_avant"), J.NiveauAvant);
		O->SetNumberField(TEXT("niveau_apres"), J.NiveauApres);
		O->SetBoolField(TEXT("partie_quittee"), J.bPartieQuittee);
		Joueurs.Add(MakeShared<FJsonValueObject>(O));
	}
	Racine->SetArrayField(TEXT("joueurs"), Joueurs);
	FString Texte;
	const TSharedRef<TJsonWriter<>> Ecrivain = TJsonWriterFactory<>::Create(&Texte);
	FJsonSerializer::Serialize(Racine, Ecrivain);
	return Texte;
}
