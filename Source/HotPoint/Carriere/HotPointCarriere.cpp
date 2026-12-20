#include "Carriere/HotPointCarriere.h"

#include "Carriere/HotPointCarriereTables.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/IConsoleManager.h"
#include "HotPoint.h"
#include "Net/UnrealNetwork.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieTypes.h"
#include "Partie/HotPointViesPartie.h"
#include "Progression/HotPointProgression.h"
#include "Salon/HotPointBoutique.h"
#include "Salon/HotPointSalon.h"

namespace TablesCarriere = HotPointCarriereTables;

int32 FHotPointMobileCarriere::PalierDe(FName Quel) const
{
	const FHotPointPalierMobile* P = Paliers.FindByPredicate([Quel](const FHotPointPalierMobile& X) { return X.Mobile == Quel; });
	return P ? P->Palier : 0;
}

double FHotPointMobileCarriere::ValeurDe(FName Mesure) const
{
	const FHotPointMesureCarriere* M = Mesures.FindByPredicate([Mesure](const FHotPointMesureCarriere& X) { return X.Mesure == Mesure; });
	return M ? M->Valeur : 0.0;
}

UHotPointCarriere::UHotPointCarriere()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UHotPointCarriere::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(UHotPointCarriere, MobileVoleur, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointCarriere, MobilePolice, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointCarriere, Notoriete, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointCarriere, NotorieteEnJeu, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointCarriere, Merite, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointCarriere, MeriteEnJeu, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointCarriere, DollarsExtraits, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointCarriere, Trahisons, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointCarriere, Journal, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointCarriere, Rivaux, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointCarriere, Message, COND_OwnerOnly);
}

UHotPointCarriere* UHotPointCarriere::De(const AActor* Acteur)
{
	// le même joueur que son salon : les deux composants vivent sur l'état du joueur
	const UHotPointSalon* S = UHotPointSalon::De(Acteur);
	const AActor* Etat = S ? S->GetOwner() : Acteur;
	return Etat ? Etat->FindComponentByClass<UHotPointCarriere>() : nullptr;
}

bool UHotPointCarriere::EstServeur() const
{
	return GetOwner() && GetOwner()->HasAuthority();
}

UHotPointSalon* UHotPointCarriere::Salon() const
{
	return GetOwner() ? GetOwner()->FindComponentByClass<UHotPointSalon>() : nullptr;
}

bool UHotPointCarriere::Refuser(const FString& Texte, FString* Raison)
{
	Message = Texte;
	if (Raison) { *Raison = Texte; }
	UE_LOG(LogHotPoint, Log, TEXT("Carrière : refus pour %s : %s"), *GetNameSafe(GetOwner()), *Texte);
	return false;
}

int64 UHotPointCarriere::Richesse() const
{
	const UHotPointSalon* S = Salon();
	if (!S) { return 0; }
	int64 Total = static_cast<int64>(S->GetArgentPropre()) + S->GetArgentSale();
	for (const FHotPointStock& R : S->GetReserve())
	{
		if (const FHotPointArticle* A = HotPointBoutique::Trouver(R.Article)) { Total += static_cast<int64>(A->Prix) * R.Quantite; }
	}
	return Total;
}

int32 UHotPointCarriere::PointsCompetence(bool bPolice) const
{
	int32 Points = 0;
	for (const FHotPointPalierMobile& P : GetMobile(bPolice).Paliers)
	{
		for (int32 N = 1; N <= P.Palier; ++N)
		{
			const TablesCarriere::FObjectif* O = TablesCarriere::Objectif(P.Mobile, N);
			Points += (O && O->Recompense == TEXT("POINT_COMPETENCE")) ? O->RecompenseValeur : 0;
		}
	}
	return Points;
}

// ---- Le mobile ----

void UHotPointCarriere::DemanderMobile(FName Mobile)
{
	if (EstServeur()) { ServeurChoisirMobile(Mobile); } else { RpcChoisirMobile(Mobile); }
}

void UHotPointCarriere::RpcChoisirMobile_Implementation(FName Mobile) { ServeurChoisirMobile(Mobile); }

bool UHotPointCarriere::ServeurChoisirMobile(FName Nom, FString* Raison)
{
	if (!EstServeur()) { return false; }
	const TablesCarriere::FMotivation* M = TablesCarriere::Motivation(Nom);
	if (!M) { return Refuser(TEXT("mobile inconnu"), Raison); }
	UHotPointSalon* S = Salon();
	if (!S) { return Refuser(TEXT("profil absent"), Raison); }
	const APlayerState* Etat = Cast<APlayerState>(GetOwner());
	const UHotPointPartie* Partie = UHotPointPartie::Get(this);
	const UHotPointViesPartie* Vies = UHotPointViesPartie::Get(this);
	if (S->EstApplique() && Partie && Partie->EstJouee() && Vies && Vies->EstEnJeu(Etat))
	{
		return Refuser(TEXT("au salon seulement, pas en pleine partie"), Raison);
	}
	const bool bPolice = M->Camp == TablesCarriere::ECamp::Police;
	FHotPointMobileCarriere& Mien = Mobile(bPolice);
	if (Mien.Mobile == Nom) { return Refuser(TEXT("c'est déjà ton mobile"), Raison); }
	const bool bPremier = Mien.Mobile.IsNone();
	const bool bGratuit = bPremier || Mien.Changements < FMath::RoundToInt(TablesCarriere::Reglage(TEXT("mobile_changements_gratuits"), 1.f));
	const int32 Cout = bGratuit ? 0 : FMath::RoundToInt(TablesCarriere::Reglage(TEXT("mobile_change_cout_propre"), 300.f));
	if (S->GetArgentPropre() < Cout) { return Refuser(FString::Printf(TEXT("il faut %d $ propres pour changer de mobile"), Cout), Raison); }
	if (Cout > 0) { S->ServeurDonnerArgent(0, -Cout); }
	Mien.Changements += bPremier ? 0 : 1;
	Mien.Mobile = Nom;
	Mien.Mesures.Reset(); // les objectifs en cours repartent ; les paliers déjà atteints restent
	Message = FString::Printf(TEXT("Mobile : %s"), *M->NomAffiche);
	UE_LOG(LogHotPoint, Display, TEXT("Carrière : %s prend le mobile %s (%d $)"), *S->CaseSauvegarde(), *Nom.ToString(), Cout);
	Evaluer(bPolice);
	S->ServeurSauver();
	return true;
}

// ---- Les mesures et les paliers ----

void UHotPointCarriere::EcrireMesure(FHotPointMobileCarriere& M, FName Mesure, double Valeur) const
{
	FHotPointMesureCarriere* X = M.Mesures.FindByPredicate([Mesure](const FHotPointMesureCarriere& Y) { return Y.Mesure == Mesure; });
	if (!X)
	{
		X = &M.Mesures.AddDefaulted_GetRef();
		X->Mesure = Mesure;
	}
	X->Valeur = Valeur;
}

void UHotPointCarriere::ServeurAvancerMesure(FName Nom, double Valeur)
{
	const TablesCarriere::FMesure* Me = TablesCarriere::Mesure(Nom);
	if (!EstServeur() || !Me) { return; }
	for (const bool bPolice : { false, true })
	{
		FHotPointMobileCarriere& Mien = Mobile(bPolice);
		// on ne garde que les mesures du mobile choisi
		const bool bUtile = !Mien.Mobile.IsNone() && TablesCarriere::PourCamp(Me->Camp, bPolice) && TablesCarriere::Objectifs().ContainsByPredicate(
			[&Mien, Nom](const TablesCarriere::FObjectif& O) { return O.Motivation == Mien.Mobile && O.Mesure == Nom; });
		if (!bUtile) { continue; }
		const double Avant = Mien.ValeurDe(Nom);
		switch (Me->Mode)
		{
		case TablesCarriere::EMode::Somme: EcrireMesure(Mien, Nom, Avant + FMath::Max(0.0, Valeur)); break;
		case TablesCarriere::EMode::Max: EcrireMesure(Mien, Nom, FMath::Max(Avant, Valeur)); break;
		case TablesCarriere::EMode::Serie: EcrireMesure(Mien, Nom, Valeur > 0.0 ? Avant + Valeur : 0.0); break;
		}
		Evaluer(bPolice);
	}
}

void UHotPointCarriere::Evaluer(bool bPolice)
{
	static const FName MesureNiveau(TEXT("NIVEAU")), MesureNotoriete(TEXT("NOTORIETE")), GainXp(TEXT("XP"));
	FHotPointMobileCarriere& Mien = Mobile(bPolice);
	UHotPointSalon* S = Salon();
	if (Mien.Mobile.IsNone() || !S) { return; }
	while (const TablesCarriere::FObjectif* O = TablesCarriere::Objectif(Mien.Mobile, Mien.PalierDe(Mien.Mobile) + 1))
	{
		if (O->Mesure == MesureNiveau) { EcrireMesure(Mien, MesureNiveau, FMath::Max<double>(Mien.ValeurDe(MesureNiveau), S->GetNiveau(bPolice))); }
		if (O->Mesure == MesureNotoriete) { EcrireMesure(Mien, MesureNotoriete, FMath::Max<double>(Mien.ValeurDe(MesureNotoriete), Notoriete)); }
		if (Mien.ValeurDe(O->Mesure) + 1e-4 < O->Seuil) { return; }
		FHotPointPalierMobile* P = Mien.Paliers.FindByPredicate([&Mien](const FHotPointPalierMobile& X) { return X.Mobile == Mien.Mobile; });
		if (!P)
		{
			P = &Mien.Paliers.AddDefaulted_GetRef();
			P->Mobile = Mien.Mobile;
		}
		P->Palier = O->Palier;
		Message = FString::Printf(TEXT("Objectif atteint : %s"), *O->Titre);
		UE_LOG(LogHotPoint, Display, TEXT("Carrière : %s atteint %s « %s » (%s %d)"), *S->CaseSauvegarde(), *O->Nom.ToString(), *O->Titre,
			*O->Recompense.ToString(), O->RecompenseValeur);
		if (O->Recompense == GainXp)
		{
			S->ServeurEcrireFinDePartie(bPolice, O->RecompenseValeur, 0); // XP seulement ; enregistré
		}
	}
}

// ---- La notoriété et le mérite ----

float UHotPointCarriere::Borner(FName Source, float Delta, float Plafond)
{
	float& Deja = DejaCompte.FindOrAdd(Source);
	if (Plafond > 0.f)
	{
		Delta = FMath::Clamp(Deja + Delta, -Plafond, Plafond) - Deja;
	}
	Deja += Delta;
	return Delta;
}

float UHotPointCarriere::ServeurNoterNotoriete(FName Source, float Valeur)
{
	const TablesCarriere::FSourceNotoriete* S = TablesCarriere::Notoriete().FindByPredicate([Source](const TablesCarriere::FSourceNotoriete& X) { return X.Nom == Source; });
	if (!EstServeur() || !S) { return 0.f; }
	float Delta = S->Valeur + S->ParUnite * FMath::Max(0.f, Valeur);
	const TablesCarriere::FMotivation* M = TablesCarriere::Motivation(MobileVoleur.Mobile);
	if (Delta > 0.f && M && M->BonusType == TEXT("NOTORIETE_PCT")) { Delta *= 1.f + M->BonusValeur / 100.f; }
	Delta = Borner(Source, Delta, S->PlafondPartie);
	if (Source == TEXT("TRAHISON")) { ++Trahisons; }
	if (S->bImmediat)
	{
		const float Avant = Notoriete;
		Notoriete = FMath::Clamp(Notoriete + Delta, 0.f, 100.f);
		RenomPartie += Notoriete - Avant;
		Evaluer(false);
		return Notoriete - Avant;
	}
	NotorieteEnJeu += Delta;
	return Delta;
}

void UHotPointCarriere::ServeurEncaisser()
{
	if (!EstServeur()) { return; }
	const float Avant = Notoriete;
	Notoriete = FMath::Clamp(Notoriete + NotorieteEnJeu, 0.f, 100.f);
	RenomPartie += Notoriete - Avant;
	NotorieteEnJeu = 0.f;
	Evaluer(false);
}

void UHotPointCarriere::ServeurPerdreEnJeu(bool bArrete)
{
	if (!EstServeur()) { return; }
	NotorieteEnJeu = 0.f;
	if (bArrete) { ServeurNoterNotoriete(TEXT("ARRESTATION")); }
}

float UHotPointCarriere::ServeurNoterMerite(FName Source, float Valeur)
{
	const TablesCarriere::FSourceMerite* S = TablesCarriere::Merite().FindByPredicate([Source](const TablesCarriere::FSourceMerite& X) { return X.Nom == Source; });
	if (!EstServeur() || !S) { return 0.f; }
	const float Avant = MeriteEnJeu;
	float Delta = S->Valeur + S->ParUnite * FMath::Max(0.f, Valeur);
	const TablesCarriere::FMotivation* M = TablesCarriere::Motivation(MobilePolice.Mobile);
	if (Delta > 0.f && M && (M->BonusType == TEXT("MERITE_PCT") || (M->BonusType == TEXT("MERITE_CIVILS_PCT") && Source == TEXT("CIVIL_SECOURU"))))
	{
		Delta *= 1.f + M->BonusValeur / 100.f;
	}
	// la part en % se prend sur ce qui est gagné, jamais sur une dette (elle l'allégerait)
	if (MeriteEnJeu > 0.f) { MeriteEnJeu *= 1.f + S->PctPartie / 100.f; }
	MeriteEnJeu += Borner(Source, Delta, S->PlafondPartie);
	return MeriteEnJeu - Avant;
}

// ---- Les rivaux ----

void UHotPointCarriere::ServeurNoterRival(const FString& Nom, FName Raison)
{
	if (!EstServeur() || Nom.IsEmpty()) { return; }
	FHotPointRival R;
	const int32 I = Rivaux.IndexOfByPredicate([&Nom](const FHotPointRival& X) { return X.Nom == Nom; });
	if (I != INDEX_NONE)
	{
		R = Rivaux[I];
		Rivaux.RemoveAt(I);
	}
	R.Nom = Nom;
	R.Raison = Raison;
	R.Date = FDateTime::UtcNow().ToUnixTimestamp();
	++R.Fois;
	Rivaux.Add(R); // le plus récent à la fin
	while (Rivaux.Num() > FMath::Max(1, FMath::RoundToInt(TablesCarriere::Reglage(TEXT("rivaux_max"), 10.f)))) { Rivaux.RemoveAt(0); }
}

bool UHotPointCarriere::ServeurRivalBattu(const FString& Nom)
{
	FHotPointRival* R = EstServeur() ? Rivaux.FindByPredicate([&Nom](const FHotPointRival& X) { return X.Nom == Nom; }) : nullptr;
	if (!R) { return false; }
	++R->Battu;
	ServeurNoterNotoriete(TEXT("RIVAL_BATTU"));
	return true;
}

// ---- La partie ----

void UHotPointCarriere::ServeurDebutPartie()
{
	if (!EstServeur()) { return; }
	DejaCompte.Reset();
	NotorieteEnJeu = MeriteEnJeu = RenomPartie = 0.f;
}

void UHotPointCarriere::ServeurFinDePartie(const FHotPointXpPartie& Feuille, const FHotPointLigneBilan& Ligne, FName Plan, int32 PlanReussi)
{
	if (!EstServeur()) { return; }
	const bool bPolice = Feuille.Camp == EHotPointEquipe::Police;
	FHotPointLigneJournal J;
	J.Date = FDateTime::UtcNow().ToUnixTimestamp();
	J.bPolice = bPolice;
	J.Plan = Plan;
	J.Dollars = Ligne.Dollars;
	J.Xp = Feuille.XpTotale;
	if (const TablesCarriere::FBilan* B = TablesCarriere::Bilan(Ligne.bGagnant, Plan.IsNone() || PlanReussi < 0 ? TablesCarriere::EPlan::Aucun : (PlanReussi > 0 ? TablesCarriere::EPlan::Reussi : TablesCarriere::EPlan::Rate)))
	{
		J.Bilan = B->Nom;
	}

	// les actes de la feuille d'XP portent les mêmes noms que les mesures
	TArray<FHotPointLigneXp> Actes = Feuille.Lignes;
	Actes.RemoveAll([](const FHotPointLigneXp& A) { return A.Nombre <= 0 || A.Cle == TEXT("TEMPS"); });
	for (const FHotPointLigneXp& A : Actes)
	{
		ServeurAvancerMesure(A.Cle == TEXT("POLICE_SEMEE_P4") ? FName(TEXT("EVASION_P4")) : A.Cle, A.Nombre);
	}
	Actes.StableSort([](const FHotPointLigneXp& A, const FHotPointLigneXp& B) { return A.Xp > B.Xp; });
	for (int32 I = 0; I < FMath::Min(Actes.Num(), FMath::RoundToInt(TablesCarriere::Reglage(TEXT("journal_faits_max"), 3.f))); ++I) { J.Faits.Add(Actes[I].Cle); }

	if (bPolice)
	{
		const float Avant = Merite;
		Merite = FMath::Max(0.f, Merite + MeriteEnJeu);
		MeriteEnJeu = 0.f;
		J.Renom = Merite - Avant;
	}
	else
	{
		DollarsExtraits += FMath::Max(0, Ligne.Dollars);
		ServeurAvancerMesure(TEXT("DOLLARS_EXTRAITS"), Ligne.Dollars);
		if (Ligne.Arrestations > 0) { ServeurAvancerMesure(TEXT("EXTRACTIONS_SANS_ARRESTATION"), 0.0); }
		else if (Ligne.Extractions > 0) { ServeurAvancerMesure(TEXT("EXTRACTIONS_SANS_ARRESTATION"), 1.0); }
		J.Renom = RenomPartie;
	}
	Evaluer(bPolice); // le niveau a pu monter
	Journal.Add(J);
	while (Journal.Num() > FMath::Max(1, FMath::RoundToInt(TablesCarriere::Reglage(TEXT("journal_lignes_max"), 50.f)))) { Journal.RemoveAt(0); }
	UE_LOG(LogHotPoint, Display, TEXT("Carrière : %s, fin de partie %s : %s, %d $, renom %+.1f, %d ligne(s) au journal, %lld $ extraits en tout"),
		*GetNameSafe(GetOwner()), bPolice ? TEXT("police") : TEXT("voleur"), *J.Bilan.ToString(), J.Dollars, J.Renom, Journal.Num(), DollarsExtraits);
}

// ---- Le profil ----

void UHotPointCarriere::ServeurUsure(int64 Maintenant)
{
	if (!EstServeur() || DerniereVue <= 0 || Maintenant <= DerniereVue) { return; }
	const int64 Jours = (Maintenant - DerniereVue) / 86400;
	const float Avant = Notoriete;
	Notoriete = FMath::Max(0.f, Notoriete - Jours * TablesCarriere::Reglage(TEXT("notoriete_usure_pct_jour"), 1.f));
	DerniereVue = Maintenant;
	if (Avant != Notoriete)
	{
		UE_LOG(LogHotPoint, Display, TEXT("Carrière : %s, %lld jour(s) sans jouer : notoriété %.1f -> %.1f %%"), *GetNameSafe(GetOwner()), Jours, Avant, Notoriete);
	}
}

void UHotPointCarriere::ServeurProfilNeuf()
{
	if (!EstServeur()) { return; }
	MobileVoleur = MobilePolice = FHotPointMobileCarriere();
	Notoriete = Merite = 0.f;
	DollarsExtraits = 0;
	Trahisons = 0;
	Journal.Reset();
	Rivaux.Reset();
	Message.Reset();
	DerniereVue = 0;
	ServeurDebutPartie();
}

void UHotPointCarriere::PrepareForSave_Implementation()
{
	DerniereVue = FDateTime::UtcNow().ToUnixTimestamp();
}

void UHotPointCarriere::Load_Implementation()
{
	ServeurUsure(FDateTime::UtcNow().ToUnixTimestamp());
}

// ============================================================================================================
// Commandes d'essai
//   HotPoint.Carriere.Mobile <NOM>  : demande ce mobile pour le joueur local (le serveur décide)
//   HotPoint.Carriere.Lire          : écrit sa carrière dans le journal
// ============================================================================================================

namespace HotPointCarriereCommandes
{
	UHotPointCarriere* Locale(UWorld* Monde)
	{
		const APlayerController* PC = Monde ? Monde->GetFirstPlayerController() : nullptr;
		return PC ? UHotPointCarriere::De(PC->PlayerState) : nullptr;
	}

	FAutoConsoleCommandWithWorldAndArgs CommandeMobile(TEXT("HotPoint.Carriere.Mobile"), TEXT("Choisit un mobile de Data/Motivations.csv : HotPoint.Carriere.Mobile FORTUNE"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			if (UHotPointCarriere* C = Locale(Monde)) { C->DemanderMobile(Args.Num() > 0 ? FName(*Args[0]) : NAME_None); }
		}));

	FAutoConsoleCommandWithWorld CommandeLire(TEXT("HotPoint.Carriere.Lire"), TEXT("Écrit la carrière du joueur local dans le journal"),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* Monde)
		{
			if (const UHotPointCarriere* C = Locale(Monde))
			{
				UE_LOG(LogHotPoint, Display, TEXT("Carrière : mobiles %s / %s, notoriété %.1f %% (%+.1f en jeu), mérite %.0f, %lld $ extraits, richesse %lld $, %d partie(s), %d rival(aux)"),
					*C->GetMobile(false).Mobile.ToString(), *C->GetMobile(true).Mobile.ToString(), C->GetNotoriete(), C->GetNotorieteEnJeu(), C->GetMerite(),
					C->GetDollarsExtraits(), C->Richesse(), C->GetJournal().Num(), C->GetRivaux().Num());
			}
		}));
}
