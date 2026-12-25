#include "Partie/HotPointPlanPartie.h"
#include "Competences/HotPointCompetences.h"

#include "Crime/HotPointTraces.h"

#include "Carriere/HotPointCarriere.h"
#include "Carriere/HotPointCarriereTables.h"
#include "Core/HotPointEvenements.h"
#include "Crime/Lieux/HotPointLieu.h"
#include "Crime/Lieux/HotPointLieux.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "HotPoint.h"
#include "Partie/HotPointCompteurPartie.h"
#include "Partie/HotPointDeconnexionPartie.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointRecherchesPartie.h"
#include "Partie/HotPointViesPartie.h"
#include "Piste/HotPointPiste.h"
#include "Prison/HotPointPrison.h"
#include "Progression/HotPointProgression.h"
#include "Sac/HotPointSac.h"
#include "Sac/HotPointSacTables.h"
#include "Salon/HotPointBoutique.h"
#include "Salon/HotPointSalon.h"

namespace HotPointPlanPrive
{
	namespace Tables = HotPointCarriereTables;

	const Tables::FPlan* Plan(FName Nom)
	{
		return Tables::Plans().FindByPredicate([Nom](const Tables::FPlan& X) { return X.Nom == Nom; });
	}

	const Tables::FCommande* Commande(FName Nom)
	{
		return Tables::Commandes().FindByPredicate([Nom](const Tables::FCommande& X) { return X.Nom == Nom; });
	}

	bool Demande(FName NomPlan, const TCHAR* Condition)
	{
		const Tables::FPlan* P = Plan(NomPlan);
		return P && P->Condition == Condition;
	}

	APlayerState* Etat(AActor* A)
	{
		const APawn* Pion = Cast<APawn>(A);
		return Pion ? Pion->GetPlayerState() : Cast<APlayerState>(A);
	}
}

UHotPointPlanPartie* UHotPointPlanPartie::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointPlanPartie>() : nullptr;
}

bool UHotPointPlanPartie::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld() && HotPointPartieDonnees::ReglesActives();
}

bool UHotPointPlanPartie::EstServeur() const
{
	const UWorld* Monde = GetWorld();
	return Monde && Monde->GetNetMode() != NM_Client;
}

void UHotPointPlanPartie::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	if (UHotPointPartie* P = Collection.InitializeDependency<UHotPointPartie>())
	{
		HAvance = P->OnAvance.AddUObject(this, &UHotPointPlanPartie::SurAvance);
		HMoment = P->OnMoment.AddLambda([this](EHotPointMomentPartie, EHotPointMomentPartie Nouveau)
		{
			if (Nouveau == EHotPointMomentPartie::MiseEnPlace)
			{
				Suivis.Reset();
				Absents.Reset();
				Vols.Reset();
				ProchainTour = -1.f;
			}
		});
	}
	if (UHotPointCompteurPartie* K = Collection.InitializeDependency<UHotPointCompteurPartie>())
	{
		HExtraction = K->OnExtraction.AddUObject(this, &UHotPointPlanPartie::SurExtraction);
	}
	if (UHotPointViesPartie* V = Collection.InitializeDependency<UHotPointViesPartie>())
	{
		// arrêté ou mort : la cavale repart de zéro, et la notoriété pas encore encaissée est perdue
		HVie = V->OnViePerdue.AddLambda([this](APlayerState* J, EHotPointCauseVie Cause, int32, const TArray<AActor*>&)
		{
			FSuivi* S = Suivre(J);
			if (!S) { return; }
			S->PalierQuatreS = S->PoursuiteS = 0.f;
			S->PalierMax = 0;
			S->SigneDepuisS = -1.f;
			S->TypesVoles.Reset();
			const bool bArrete = Cause == EHotPointCauseVie::ArrestationConfirmee || Cause == EHotPointCauseVie::SeRendre
				|| Cause == EHotPointCauseVie::DecorPresForce || Cause == EHotPointCauseVie::DeconnexionTenue;
			if (UHotPointCarriere* C = UHotPointCarriere::De(J)) { C->ServeurPerdreEnJeu(bArrete); }
		});
	}
	if (UHotPointPiste* Pi = Collection.InitializeDependency<UHotPointPiste>())
	{
		HAlerte = Pi->OnSignalementTraite.AddLambda([this](const FHotPointSignalement& X, const FHotPointPointChaud&)
		{
			if (FSuivi* S = Suivre(X.Suspect)) { S->bAlerte = true; }
		});
	}
	if (UHotPointPrison* Pr = Collection.InitializeDependency<UHotPointPrison>())
	{
		HLibere = Pr->OnLiberationArrete.AddLambda([this](AActor* Arrete, AActor* Sauveur)
		{
			APlayerState* J = HotPointPlanPrive::Etat(Sauveur);
			if (!J || J == HotPointPlanPrive::Etat(Arrete)) { return; }
			if (UHotPointProgressionPartie* X = UHotPointProgressionPartie::Get(this)) { X->ServeurNoterActe(J, TEXT("ALLIE_DELIVRE")); }
			FSuivi* S = Suivre(J);
			if (S && HotPointPlanPrive::Demande(S->Plan, TEXT("ALLIE_DELIVRE"))) { Reussir(J, *S); }
		});
	}
	if (UHotPointEvenements* E = UHotPointEvenements::Get(this))
	{
		HTrahison = E->OnTrahison.AddLambda([this](AActor* Traitre, AActor*) { NoterNotoriete(HotPointPlanPrive::Etat(Traitre), TEXT("TRAHISON")); });
	}
	if (UHotPointDeconnexionPartie* D = Collection.InitializeDependency<UHotPointDeconnexionPartie>())
	{
		HAbsent = D->OnAbsent.AddLambda([this](APlayerState* J, const FHotPointAbsence& A)
		{
			FSuivi S;
			if (Suivis.RemoveAndCopyValue(J, S)) { Absents.Add(A.Identite, S); }
		});
		HRevenu = D->OnRevenu.AddLambda([this](APlayerState* J, const FHotPointAbsence& A)
		{
			FSuivi S;
			if (Absents.RemoveAndCopyValue(A.Identite, S)) { Suivis.Add(J, S); }
		});
	}
}

void UHotPointPlanPartie::Deinitialize()
{
	if (UHotPointPartie* P = UHotPointPartie::Get(this)) { P->OnAvance.Remove(HAvance); P->OnMoment.Remove(HMoment); }
	if (UHotPointCompteurPartie* K = UHotPointCompteurPartie::Get(this)) { K->OnExtraction.Remove(HExtraction); }
	if (UHotPointViesPartie* V = UHotPointViesPartie::Get(this)) { V->OnViePerdue.Remove(HVie); }
	if (UHotPointPiste* Pi = UHotPointPiste::Get(this)) { Pi->OnSignalementTraite.Remove(HAlerte); }
	if (UHotPointPrison* Pr = UHotPointPrison::Get(this)) { Pr->OnLiberationArrete.Remove(HLibere); }
	if (UHotPointEvenements* E = UHotPointEvenements::Get(this)) { E->OnTrahison.Remove(HTrahison); }
	if (UHotPointDeconnexionPartie* D = UHotPointDeconnexionPartie::Get(this)) { D->OnAbsent.Remove(HAbsent); D->OnRevenu.Remove(HRevenu); }
	Super::Deinitialize();
}

UHotPointPlanPartie::FSuivi* UHotPointPlanPartie::Suivre(APlayerState* Voleur)
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	if (!EstServeur() || !Voleur || !P || !P->EstJouee() || P->GetCamp(Voleur) != EHotPointEquipe::Bandit) { return nullptr; }
	FSuivi& S = Suivis.FindOrAdd(Voleur);
	const UHotPointCarriere* C = S.bFige ? nullptr : UHotPointCarriere::De(Voleur);
	const UHotPointSalon* Salon = C ? UHotPointSalon::De(Voleur) : nullptr;
	if (Salon)
	{
		// encore au salon pendant que la partie tourne : il peut changer d'avis ; en ville, c'est figé
		S.Plan = C->GetPlan();
		S.Cible = C->GetCible();
		S.Niveau = Salon->GetNiveau(false);
		S.bFige = Salon->EstApplique();
	}
	return &S;
}

const UHotPointPlanPartie::FSuivi* UHotPointPlanPartie::Trouver(const APlayerState* Voleur) const
{
	return Suivis.Find(TWeakObjectPtr<APlayerState>(const_cast<APlayerState*>(Voleur)));
}

FName UHotPointPlanPartie::GetPlan(const APlayerState* Voleur) const
{
	const FSuivi* S = Trouver(Voleur);
	return S ? S->Plan : NAME_None;
}

int32 UHotPointPlanPartie::Verdict(const APlayerState* Voleur) const
{
	const FSuivi* S = Trouver(Voleur);
	return !S || S->Plan.IsNone() ? -1 : (S->bReussi ? 1 : 0);
}

float UHotPointPlanPartie::BonusXpPct(const APlayerState* Voleur) const
{
	const FSuivi* S = Trouver(Voleur);
	const HotPointCarriereTables::FPlan* P = S && S->bReussi ? HotPointPlanPrive::Plan(S->Plan) : nullptr;
	return P ? P->BonusXpPct + HotPointCompetences::Bonus(Voleur, TEXT("PLAN_XP")) : 0.f; // T13, T15
}

void UHotPointPlanPartie::Reussir(APlayerState* Voleur, FSuivi& S)
{
	const HotPointCarriereTables::FPlan* P = HotPointPlanPrive::Plan(S.Plan);
	if (!P || S.bReussi) { return; }
	S.bReussi = true;
	UE_LOG(LogHotPoint, Display, TEXT("Plan : %s réussit %s"), *Voleur->GetPlayerName(), *S.Plan.ToString());
	if (UHotPointCarriere* C = P->NotorietePlus > 0.f ? UHotPointCarriere::De(Voleur) : nullptr)
	{
		C->ServeurNoterNotoriete(TEXT("PLAN"), P->NotorietePlus); // en jeu : perdue s'il est arrêté avant de rentrer
	}
	if (UHotPointPartie* Partie = UHotPointPartie::Get(this)) { Partie->ServeurAnnoncer(TEXT("PLAN_REUSSI"), Voleur, P->NomAffiche); }
}

void UHotPointPlanPartie::SurAvance(float Avant, float Apres)
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	if (!EstServeur() || !P || !P->EstJouee()) { return; }
	AvancerSignatures(Apres);
	if (Apres < ProchainTour) { return; }
	const float Passe = ProchainTour < 0.f ? 0.f : Apres - (ProchainTour - 1.f);
	ProchainTour = Apres + 1.f;
	const UHotPointPiste* Pi = UHotPointPiste::Get(this);
	const UHotPointViesPartie* V = UHotPointViesPartie::Get(this);
	for (APlayerState* J : P->GetJoueurs())
	{
		FSuivi* S = Suivre(J);
		if (!S || !Pi || !V || !V->EstEnJeu(J)) { continue; }
		// ce qu'il peut signer ici (son écran le propose)
		const AHotPointLieu* Ici = LieuASigner(J, *S);
		if (UHotPointCarriere* C = UHotPointCarriere::De(J)) { C->ServeurDefinirSignable(Ici != nullptr); }
		// une poursuite tenue ; une chaleur perdue après le palier 3
		const int32 Palier = Pi->GetPalier(J);
		S->PoursuiteS = Palier >= 3 ? S->PoursuiteS + Passe : 0.f;
		if (S->PoursuiteS >= HotPointCarriereTables::Reglage(TEXT("poursuite_s"), 120.f))
		{
			S->PoursuiteS = 0.f;
			NoterNotoriete(J, TEXT("POURSUITE"));
		}
		S->PalierMax = FMath::Max(S->PalierMax, Palier);
		if (Palier == 0)
		{
			if (S->PalierMax >= 3) { NoterNotoriete(J, TEXT("EVASION")); }
			S->PalierMax = 0;
		}
		if (S->bReussi || Palier < 4) { continue; }
		S->PalierQuatreS += Passe;
		if (HotPointPlanPrive::Demande(S->Plan, TEXT("SECONDES_PALIER_4")) && S->PalierQuatreS >= HotPointPlanPrive::Plan(S->Plan)->SeuilPour(S->Niveau)) { Reussir(J, *S); }
	}
}

void UHotPointPlanPartie::ServeurNoterVol(FName Objet, int32 Quantite, FName TypeLieu)
{
	// négatif : ce qui n'a pas tenu dans le sac et reste sur place
	if (EstServeur() && Quantite != 0 && !Objet.IsNone()) { Vols.FindOrAdd({ Objet, TypeLieu }) += Quantite; }
}

int32 UHotPointPlanPartie::Vole(FName Objet, FName TypeLieu) const
{
	return Vols.FindRef({ Objet, TypeLieu });
}

int32 UHotPointPlanPartie::ServeurAvantExtraction(APlayerState* Voleur, int32 Ensemble)
{
	FSuivi* S = Suivre(Voleur);
	if (!S) { return 0; }
	S->Ensemble = Ensemble;
	const bool bClient = HotPointPlanPrive::Demande(S->Plan, TEXT("COMMANDE_LIVREE"));
	const bool bTrophee = HotPointPlanPrive::Demande(S->Plan, TEXT("TROPHEE_GARDE"));
	const HotPointCarriereTables::FCommande* C = (bClient || bTrophee) && !S->bLivre ? HotPointPlanPrive::Commande(S->Cible) : nullptr;
	UHotPointSac* Sac = C && Voleur->GetPawn() ? Voleur->GetPawn()->FindComponentByClass<UHotPointSac>() : nullptr;
	FHotPointLigneSacObjet Ligne;
	if (!Sac || !HotPointSacTables::Objet(C->Objet, Ligne)) { return 0; }
	// jamais plus que ce qui a été volé là-bas dans cette partie
	const int32 N = FMath::Min(Sac->GetContenu().Combien(C->Objet), Vole(C->Objet, C->TypeLieu));
	if (N <= 0) { return 0; }
	S->bLivre = true;
	int32 Plus = 0;
	if (bTrophee)
	{
		// l'objet part à la vitrine : il n'est pas vendu
		Sac->ServeurRetirer(C->Objet, 1);
		if (UHotPointCarriere* Car = UHotPointCarriere::De(Voleur)) { Car->ServeurAjouterVitrine(C->Objet); }
	}
	else if (Ligne.butin != 0)
	{
		// le receleur paie déjà l'objet avec le reste du sac : le client ajoute sa part
		int32 Reste = N;
		for (const FHotPointCaseSac& Case : Sac->GetContenu().Cases)
		{
			if (Case.Objet != C->Objet) { continue; }
			const int32 Pris = FMath::Min(Reste, Case.Quantite);
			Plus += FMath::RoundToInt(Pris * Case.ValeurUnitaire * C->BonusPct / 100.f);
			Reste -= Pris;
		}
	}
	else
	{
		// un soin n'a pas de prix au receleur : le client le prend au prix du magasin, plus sa part
		const FHotPointArticle* A = HotPointBoutique::Articles().FindByPredicate([C](const FHotPointArticle& X) { return X.Objet == C->Objet && X.Prix > 0; });
		Sac->ServeurRetirer(C->Objet, N);
		Plus = A ? FMath::RoundToInt(N * A->Prix * (1.f + C->BonusPct / 100.f)) : 0;
	}
	UE_LOG(LogHotPoint, Display, TEXT("Plan : %s rapporte %d %s (%s), %d $ en plus"), *Voleur->GetPlayerName(), N, *C->Objet.ToString(), *C->Nom.ToString(), Plus);
	Reussir(Voleur, *S);
	return Plus;
}

void UHotPointPlanPartie::SurExtraction(APlayerState* Voleur, int32 Dollars)
{
	FSuivi* S = Suivre(Voleur);
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	if (!S) { return; }
	S->Dollars += FMath::Max(0, Dollars);
	// sortir les mains presque vides n'est pas un coup
	const bool bVraiCoup = Dollars >= FMath::RoundToInt(HotPointCarriereTables::Reglage(TEXT("plan_extraction_min"), 100.f));
	if (bVraiCoup && !S->bAlerte)
	{
		if (UHotPointProgressionPartie* X = UHotPointProgressionPartie::Get(this)) { X->ServeurNoterActe(Voleur, TEXT("COUP_SANS_ALERTE"), UHotPointProgressionPartie::XpDe(TEXT("BUTIN_EXTRAIT"), Dollars)); }
	}
	// T26 : ce que l'extraction rapporte de notoriété, puis tout ce qui était en jeu est gardé
	ON_SCOPE_EXIT
	{
		if (UHotPointCarriere* Carriere = UHotPointCarriere::De(Voleur))
		{
			const HotPointCarriereTables::FPlan* Fait = S->bReussi ? HotPointPlanPrive::Plan(S->Plan) : nullptr;
			Carriere->ServeurEncaisser(Fait ? Fait->BonusNotorietePct : 0.f);
		}
		S->TypesVoles.Reset();
	};
	NoterNotoriete(Voleur, TEXT("EXTRACTION"), Dollars);
	if (bVraiCoup && !S->bAlerte) { NoterNotoriete(Voleur, TEXT("COUP_SANS_ALERTE")); }
	if (const TFunction<int32(const APlayerState*)>& Prime = UHotPointRecherchesPartie::FournisseurPrime()) { NoterNotoriete(Voleur, TEXT("PRIME"), Prime(Voleur)); }
	int32 Rang = -1;
	for (const FName Type : S->TypesVoles) { Rang = FMath::Max(Rang, HotPointCarriereTables::RangGrandCoup(Type)); }
	if (bVraiCoup && Rang >= 0) { NoterNotoriete(Voleur, TEXT("GRAND_COUP"), Rang); }

	const HotPointCarriereTables::FPlan* Plan = HotPointPlanPrive::Plan(S->Plan);
	if (!Plan) { return; }
	const float Seuil = Plan->SeuilPour(S->Niveau);
	const FName C = Plan->Condition;
	const bool bFait = (C == TEXT("DOLLARS_EXTRAITS") && S->Dollars >= Seuil)
		|| (C == TEXT("COUP_SANS_ALERTE") && bVraiCoup && !S->bAlerte)
		|| (C == TEXT("EXTRACTION_ENSEMBLE") && bVraiCoup && S->Ensemble >= Seuil)
		|| (C == TEXT("EXTRACTION_APRES_S") && bVraiCoup && P->GetHeurePartieS() + KINDA_SMALL_NUMBER >= Seuil);
	if (bFait) { Reussir(Voleur, *S); }
}

// ---- T26 : la notoriété et la signature ----

void UHotPointPlanPartie::NoterNotoriete(APlayerState* Voleur, FName Source, float Valeur)
{
	UHotPointCarriere* C = Suivre(Voleur) && Valeur >= 0.f ? UHotPointCarriere::De(Voleur) : nullptr;
	if (C) { C->ServeurNoterNotoriete(Source, Valeur); }
}

void UHotPointPlanPartie::ServeurNoterCoup(APlayerState* Voleur, const AHotPointLieu& Lieu)
{
	if (FSuivi* S = Suivre(Voleur))
	{
		S->Coups.Add(Lieu.GetNomLieu(), Lieu.GetPose().Ligne.type);
		S->TypesVoles.Add(Lieu.GetPose().Ligne.type);
	}
}

const AHotPointLieu* UHotPointPlanPartie::LieuASigner(const APlayerState* Voleur, const FSuivi& S) const
{
	const APawn* Pion = Voleur ? Voleur->GetPawn() : nullptr;
	const UHotPointCarriere* C = UHotPointCarriere::De(Voleur);
	const UHotPointLieux* Lieux = GetWorld()->GetSubsystem<UHotPointLieux>();
	if (!Pion || !Lieux || !C || C->GetSignature().IsNone() || S.Coups.Num() <= S.Signes.Num()) { return nullptr; }
	for (const TObjectPtr<AHotPointLieu>& L : Lieux->GetLieux())
	{
		if (L && S.Coups.Contains(L->GetNomLieu()) && !S.Signes.Contains(L->GetNomLieu()) && HotPointLieuxGeometrie::EstDansPose(L->GetPose(), Pion->GetActorLocation())) { return L; }
	}
	return nullptr;
}

bool UHotPointPlanPartie::ServeurSigner(APlayerState* Voleur, bool bTenir)
{
	FSuivi* S = Suivre(Voleur);
	if (!S) { return false; }
	S->SigneDepuisS = -1.f;
	const UHotPointViesPartie* V = UHotPointViesPartie::Get(this);
	if (!bTenir || !V || !V->EstEnJeu(Voleur) || !LieuASigner(Voleur, *S)) { return false; }
	S->SigneDepuisS = UHotPointPartie::Get(this)->GetHeurePartieS();
	S->SigneOu = Voleur->GetPawn()->GetActorLocation();
	return true;
}

void UHotPointPlanPartie::AvancerSignatures(float Heure)
{
	for (TPair<TWeakObjectPtr<APlayerState>, FSuivi>& Paire : Suivis)
	{
		FSuivi& S = Paire.Value;
		APlayerState* J = Paire.Key.Get();
		if (S.SigneDepuisS < 0.f) { continue; }
		const AHotPointLieu* Lieu = LieuASigner(J, S);
		// il doit rester sur place
		if (!Lieu || FVector::Dist(J->GetPawn()->GetActorLocation(), S.SigneOu) > 150.f) { S.SigneDepuisS = -1.f; continue; }
		if (Heure - S.SigneDepuisS + KINDA_SMALL_NUMBER < HotPointCarriereTables::Reglage(TEXT("signature_s"), 2.f)) { continue; }
		S.SigneDepuisS = -1.f;
		S.Signes.Add(Lieu->GetNomLieu());
		UHotPointCarriere* C = UHotPointCarriere::De(J);
		const FName Nom = C->GetSignature();
		const HotPointCarriereTables::FSignature* Marque = HotPointCarriereTables::Signatures().FindByPredicate([Nom](const HotPointCarriereTables::FSignature& X) { return X.Nom == Nom; });
		C->ServeurDefinirSignable(false);
		C->ServeurNoterNotoriete(TEXT("SIGNATURE"));
		if (UHotPointTraces* Traces = UHotPointTraces::Get(this)) { Traces->ServeurPoser(TEXT("SIGNATURE"), J->GetPawn(), J->GetPawn()->GetActorLocation()); } // T29 : la carte laissée sur place
		if (!Marque) { continue; }
		// la police reconnaît sa méthode
		S.ConnuJusquaS = Heure + Marque->DureeMin * 60.f;
		UHotPointPartie::Get(this)->ServeurAnnoncer(TEXT("COUP_SIGNE"), nullptr, FString::Printf(TEXT("%s : %s"), *Lieu->GetPose().Ligne.nom_affiche, *Marque->NomAffiche));
	}
}

float UHotPointPlanPartie::FacteurRayon(const APlayerState* Voleur) const
{
	const FSuivi* S = Trouver(Voleur);
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	const UHotPointCarriere* C = S && P && S->ConnuJusquaS > P->GetHeurePartieS() ? UHotPointCarriere::De(Voleur) : nullptr;
	const FName Nom = C ? C->GetSignature() : NAME_None;
	const HotPointCarriereTables::FSignature* Marque = HotPointCarriereTables::Signatures().FindByPredicate([Nom](const HotPointCarriereTables::FSignature& X) { return X.Nom == Nom; });
	return C && Marque ? FMath::Clamp(1.f + Marque->EffetRayonPct / 100.f, 0.1f, 1.f) : 1.f;
}
