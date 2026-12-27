#include "Carriere/HotPointCarriere.h"

#include "Competences/HotPointCompetences.h"
#include "Planque/HotPointPlanque.h"

#include "Carriere/HotPointCarriereTables.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/IConsoleManager.h"
#include "HotPoint.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Net/UnrealNetwork.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieTypes.h"
#include "Partie/HotPointViesPartie.h"
#include "Progression/HotPointProgression.h"
#include "Partie/HotPointPlanPartie.h"
#include "Sac/HotPointSacTables.h"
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
	DOREPLIFETIME(UHotPointCarriere, Grade); // à tous : ses barrettes se voient sur l'épaule
	DOREPLIFETIME_CONDITION(UHotPointCarriere, GradesPerdus, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointCarriere, DollarsExtraits, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointCarriere, Trahisons, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointCarriere, Journal, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointCarriere, Rivaux, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointCarriere, Signature, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointCarriere, Signatures, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointCarriere, Titre, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointCarriere, TitresGagnes, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointCarriere, DettePayee, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointCarriere, DetteInterets, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointCarriere, Departs, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointCarriere, LegendesGardees, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointCarriere, PlansReussis, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointCarriere, PlansRates, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointCarriere, RivauxBattus, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointCarriere, Plan, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointCarriere, Cible, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointCarriere, Vitrine, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointCarriere, DernierPlan, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointCarriere, DernierVerdict, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointCarriere, bSignable, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointCarriere, Message, COND_OwnerOnly);
}

UHotPointCarriere* UHotPointCarriere::De(const AActor* Acteur)
{
	// le même joueur que son salon : les deux composants vivent sur l'état du joueur
	const UHotPointSalon* S = UHotPointSalon::De(Acteur);
	const AActor* Etat = S ? S->GetOwner() : Acteur;
	return Etat ? Etat->FindComponentByClass<UHotPointCarriere>() : nullptr;
}

namespace HotPointCarrierePrive
{
	const FName TitreLegende(TEXT("LEGENDE"));
	TAutoConsoleVariable<int32> CVarTousLesPlans(TEXT("HotPoint.Plan.Tous"), 0, TEXT("Essais : 1 accepte aussi les plans marqués « pret = 0 » dans Data/Plans.csv"), ECVF_Cheat);

	/** Ce que « Partir et revenir » laisse (Data/LegendeDepart.csv) */
	int32 ValeurDepart(FName Nom)
	{
		const TablesCarriere::FLegendeDepart* L = TablesCarriere::LegendeDepart().FindByPredicate([Nom](const TablesCarriere::FLegendeDepart& X) { return X.Nom == Nom; });
		return L ? L->Valeur : 0;
	}

	FString Romain(int32 N)
	{
		static const TCHAR* const Dix[] = { TEXT(""), TEXT("X"), TEXT("XX"), TEXT("XXX"), TEXT("XL"), TEXT("L"), TEXT("LX"), TEXT("LXX"), TEXT("LXXX"), TEXT("XC") };
		static const TCHAR* const Un[] = { TEXT(""), TEXT("I"), TEXT("II"), TEXT("III"), TEXT("IV"), TEXT("V"), TEXT("VI"), TEXT("VII"), TEXT("VIII"), TEXT("IX") };
		N = FMath::Clamp(N, 0, 99);
		return FString(Dix[N / 10]) + Un[N % 10];
	}

	const TablesCarriere::FSignature* TrouverSignature(FName Nom)
	{
		return TablesCarriere::Signatures().FindByPredicate([Nom](const TablesCarriere::FSignature& X) { return X.Nom == Nom; });
	}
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
	if (const UHotPointPlanque* P = GetOwner()->FindComponentByClass<UHotPointPlanque>()) { Total += P->GetInvesti(); } // T15 : sa planque est à lui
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
	// T22 : chaque Légende laissée derrière soi vaut un point, pour toujours
	return Points + (bPolice ? 0 : LegendesGardees * HotPointCarrierePrive::ValeurDepart(TEXT("POINTS_COMPETENCE")));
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
	if (EnPleinePartie()) { return Refuser(TEXT("au salon seulement, pas en pleine partie"), Raison); }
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
	if (!bPolice) { DettePayee = DetteInterets = DettePayeeVue = 0; }
	Mien.Mesures.Reset(); // les objectifs en cours repartent ; les paliers déjà atteints restent
	Message = FString::Printf(TEXT("Mobile : %s"), *M->NomAffiche);
	UE_LOG(LogHotPoint, Display, TEXT("Carrière : %s prend le mobile %s (%d $)"), *S->CaseSauvegarde(), *Nom.ToString(), Cout);
	Evaluer(bPolice);
	S->ServeurSauver();
	return true;
}

bool UHotPointCarriere::EnPleinePartie() const
{
	const UHotPointSalon* S = Salon();
	const UHotPointPartie* Partie = UHotPointPartie::Get(this);
	const UHotPointViesPartie* Vies = UHotPointViesPartie::Get(this);
	return S && S->EstApplique() && Partie && Partie->EstJouee() && Vies && Vies->EstEnJeu(Cast<APlayerState>(GetOwner()));
}

// ---- T22 : le rang, le triangle, la signature, les titres, la dette, le départ ----

int32 UHotPointCarriere::Legende(bool bPolice) const
{
	const UHotPointSalon* S = Salon();
	if (!S || S->GetNiveau(bPolice) < FMath::RoundToInt(HotPointProgression::Reglage(TEXT("niveau_max"), 30.f))) { return 0; }
	// la police : une médaille par tranche de mérite (GDD 01 §4.3)
	return bPolice ? FMath::FloorToInt(Merite / FMath::Max(1.f, TablesCarriere::Reglage(TEXT("medaille_merite"), 1000.f)))
		: HotPointProgression::PaliersReputation(S->GetXp(false));
}

FString UHotPointCarriere::NomRang(bool bPolice) const
{
	const UHotPointSalon* S = Salon();
	if (!S) { return FString(); }
	if (const int32 L = Legende(bPolice)) { return (bPolice ? TEXT("Médaille d'honneur ") : TEXT("Légende ")) + HotPointCarrierePrive::Romain(L); }
	const int32 Max = FMath::RoundToInt(HotPointProgression::Reglage(TEXT("niveau_max"), 30.f));
	const TablesCarriere::FRang* R = TablesCarriere::Rang(bPolice, FMath::Clamp(S->GetNiveau(bPolice), 1, Max));
	return R ? R->NomAffiche : FString();
}

void UHotPointCarriere::ServeurActualiserGrade()
{
	const UHotPointSalon* S = Salon();
	if (!EstServeur() || !S) { return; }
	const uint8 Avant = Grade;
	Grade = static_cast<uint8>(FMath::Max(1, TablesCarriere::NumeroGrade(S->GetNiveau(true)) - GradesPerdus));
	if (Grade != Avant) { GetOwner()->ForceNetUpdate(); } // l'état du joueur ne part sinon qu'une fois par seconde
}

bool UHotPointCarriere::GradeOuvre(FName Quoi, FString* Raison) const
{
	const int32 Requis = TablesCarriere::GradeQuiOuvre(Quoi);
	static const FName Tout(TEXT("TOUS_ACCES"));
	if (Grade >= Requis || Grade >= FMath::Max(1, TablesCarriere::GradeQuiOuvre(Tout))) { return true; }
	if (Raison)
	{
		int32 Niveau = 1;
		const FString Nom = TablesCarriere::NomGrade(Requis, &Niveau);
		*Raison = GradesPerdus > 0 && Grade + GradesPerdus >= Requis ? FString::Printf(TEXT("grade %s suspendu jusqu'à la fin de la partie"), *Nom)
			: FString::Printf(TEXT("grade %s requis (niveau %d)"), *Nom, Niveau);
	}
	return false;
}

float UHotPointCarriere::JaugeFortune() const
{
	// en échelle de racine : le premier millier se voit, la fortune reste loin
	return FMath::Sqrt(FMath::Clamp(static_cast<float>(Richesse()) / FMath::Max(1.f, TablesCarriere::Reglage(TEXT("triangle_fortune_plein"), 200000.f)), 0.f, 1.f));
}

float UHotPointCarriere::JaugeReputation(bool bPolice) const
{
	const UHotPointSalon* S = Salon();
	if (!S) { return 0.f; }
	const float Max = FMath::Max(1.f, HotPointProgression::Reglage(TEXT("niveau_max"), 30.f));
	const float Plein = FMath::Max(1.f, TablesCarriere::Reglage(TEXT("triangle_legende_plein"), 3.f));
	return 0.75f * FMath::Min(1.f, S->GetNiveau(bPolice) / Max) + 0.25f * FMath::Min(1.f, Legende(bPolice) / Plein);
}

float UHotPointCarriere::JaugePouvoir() const
{
	int32 Paliers = 0;
	for (const FHotPointPalierMobile& P : MobileVoleur.Paliers) { Paliers += P.Palier; }
	const float Points = RivauxBattus * TablesCarriere::Reglage(TEXT("pouvoir_rival_battu"), 5.f)
		+ PlansReussis * TablesCarriere::Reglage(TEXT("pouvoir_plan_reussi"), 2.f)
		+ Signatures.Num() * TablesCarriere::Reglage(TEXT("pouvoir_signature"), 4.f)
		+ Paliers * TablesCarriere::Reglage(TEXT("pouvoir_palier_mobile"), 3.f)
		+ Notoriete * TablesCarriere::Reglage(TEXT("pouvoir_notoriete"), 0.3f);
	return FMath::Clamp(Points / 100.f, 0.f, 1.f);
}

bool UHotPointCarriere::PossedeSignature(FName Nom) const
{
	const TablesCarriere::FSignature* X = HotPointCarrierePrive::TrouverSignature(Nom);
	return X && (X->Cout <= 0 || Signatures.Contains(Nom));
}

TArray<TPair<FName, FString>> UHotPointCarriere::Titres() const
{
	TArray<TPair<FName, FString>> Liste;
	for (const FHotPointMobileCarriere* M : { &MobileVoleur, &MobilePolice })
	{
		for (const FHotPointPalierMobile& P : M->Paliers)
		{
			for (int32 N = 1; N <= P.Palier; ++N)
			{
				if (const TablesCarriere::FObjectif* O = TablesCarriere::Objectif(P.Mobile, N)) { Liste.Emplace(O->Nom, O->Titre); }
			}
		}
	}
	for (const TablesCarriere::FPlan& P : TablesCarriere::Plans())
	{
		if (TitresGagnes.Contains(P.Nom) && !P.Titre.IsEmpty()) { Liste.Emplace(P.Nom, P.Titre); }
	}
	if (TitresGagnes.Contains(HotPointCarrierePrive::TitreLegende)) { Liste.Emplace(HotPointCarrierePrive::TitreLegende, TEXT("Légende")); }
	return Liste;
}

FString UHotPointCarriere::TitrePorte() const
{
	if (Titre.IsNone()) { return FString(); }
	for (const TPair<FName, FString>& T : Titres()) { if (T.Key == Titre) { return T.Value; } }
	return FString();
}

int32 UHotPointCarriere::GetDette() const
{
	return MobileVoleur.Mobile == TEXT("DETTE")
		? FMath::Max(0, FMath::RoundToInt(TablesCarriere::Reglage(TEXT("dette_montant"), 20000.f)) + DetteInterets - DettePayee) : 0;
}

int32 UHotPointCarriere::PlacesSac() const
{
	const TablesCarriere::FMotivation* M = TablesCarriere::Motivation(MobileVoleur.Mobile);
	return (M && M->BonusType == TEXT("SAC_PLACES") ? FMath::RoundToInt(M->BonusValeur) : 0)
		+ (Departs > 0 ? HotPointCarrierePrive::ValeurDepart(TEXT("SAC_PLACES")) : 0) // une seule fois : jamais un sac sans fin
		+ FMath::RoundToInt(HotPointCompetences::Bonus(GetOwner(), TEXT("SAC_PLACES")));
}

void UHotPointCarriere::DemanderSignature(FName Nom) { if (EstServeur()) { ServeurChoisirSignature(Nom); } else { RpcSignature(Nom); } }
void UHotPointCarriere::DemanderTitre(FName Nom) { if (EstServeur()) { ServeurPorterTitre(Nom); } else { RpcTitre(Nom); } }
void UHotPointCarriere::DemanderRembourser(int32 Dollars) { if (EstServeur()) { ServeurRembourser(Dollars); } else { RpcRembourser(Dollars); } }
void UHotPointCarriere::DemanderPartir() { if (EstServeur()) { ServeurPartirEtRevenir(); } else { RpcPartir(); } }
void UHotPointCarriere::RpcSignature_Implementation(FName Nom) { ServeurChoisirSignature(Nom); }
void UHotPointCarriere::RpcTitre_Implementation(FName Nom)
{
	// chaque titre porté écrit le profil sur le disque du serveur
	const double T = FPlatformTime::Seconds();
	if (T - DernierTitreS < 0.2) { return; }
	DernierTitreS = T;
	ServeurPorterTitre(Nom);
}
void UHotPointCarriere::RpcRembourser_Implementation(int32 Dollars) { ServeurRembourser(Dollars); }
void UHotPointCarriere::RpcPartir_Implementation() { ServeurPartirEtRevenir(); }

bool UHotPointCarriere::ServeurChoisirSignature(FName Nom, FString* Raison)
{
	if (!EstServeur()) { return false; }
	const TablesCarriere::FSignature* X = HotPointCarrierePrive::TrouverSignature(Nom);
	UHotPointSalon* S = Salon();
	if (!X || !S) { return Refuser(TEXT("signature inconnue"), Raison); }
	if (EnPleinePartie()) { return Refuser(TEXT("au salon seulement, pas en pleine partie"), Raison); }
	if (!PossedeSignature(Nom))
	{
		if (S->GetNiveau(false) < X->NiveauMin) { return Refuser(FString::Printf(TEXT("%s : niveau %d de voleur"), *X->NomAffiche, X->NiveauMin), Raison); }
		if ((X->bSale ? S->GetArgentSale() : S->GetArgentPropre()) < X->Cout)
		{
			return Refuser(FString::Printf(TEXT("il faut %d $ %s"), X->Cout, X->bSale ? TEXT("sales") : TEXT("propres")), Raison);
		}
		Signatures.Add(Nom);
		S->ServeurDonnerArgent(X->bSale ? -X->Cout : 0, X->bSale ? 0 : -X->Cout);
	}
	Signature = Nom;
	Message = FString::Printf(TEXT("Signature : %s"), *X->NomAffiche);
	S->ServeurSauver();
	return true;
}

bool UHotPointCarriere::ServeurPorterTitre(FName Nom, FString* Raison)
{
	UHotPointSalon* S = Salon();
	if (!EstServeur() || !S) { return false; }
	if (!Nom.IsNone() && !Titres().ContainsByPredicate([Nom](const TPair<FName, FString>& T) { return T.Key == Nom; }))
	{
		return Refuser(TEXT("ce titre n'est pas à toi"), Raison);
	}
	Titre = Nom;
	Message = Nom.IsNone() ? FString(TEXT("Aucun titre porté")) : TEXT("Titre : ") + TitrePorte();
	S->ServeurSauver();
	return true;
}

int32 UHotPointCarriere::ServeurRembourser(int32 Dollars)
{
	UHotPointSalon* S = Salon();
	if (!EstServeur() || !S) { return 0; }
	const int32 Paye = FMath::Min3(FMath::Max(0, Dollars), GetDette(), S->GetArgentPropre());
	if (Paye <= 0)
	{
		Refuser(GetDette() > 0 ? TEXT("pas d'argent propre pour payer") : TEXT("tu ne dois rien"), nullptr);
		return 0;
	}
	DettePayee += Paye;
	S->ServeurDonnerArgent(0, -Paye);
	Message = GetDette() > 0 ? FString::Printf(TEXT("%d $ payés, reste %d $"), Paye, GetDette()) : FString(TEXT("Tu ne dois plus rien"));
	ServeurAvancerMesure(TEXT("DETTE_REMBOURSEE"), Paye);
	if (GetDette() <= 0) { ServeurAvancerMesure(TEXT("DETTE_SOLDEE"), 1.0); }
	S->ServeurSauver();
	return Paye;
}

bool UHotPointCarriere::PeutPartir(FString* Raison) const
{
	const int32 Min = FMath::RoundToInt(TablesCarriere::Reglage(TEXT("legende_partir_min"), 3.f));
	FString R;
	if (Legende(false) < Min) { R = TEXT("il faut être Légende ") + HotPointCarrierePrive::Romain(Min); }
	else if (EnPleinePartie()) { R = TEXT("au salon seulement, pas en pleine partie"); }
	if (Raison) { *Raison = R; }
	return R.IsEmpty();
}

bool UHotPointCarriere::ServeurPartirEtRevenir(FString* Raison)
{
	UHotPointSalon* S = Salon();
	if (!EstServeur() || !S) { return false; }
	FString R;
	if (!PeutPartir(&R)) { return Refuser(R, Raison); }
	const int32 L = Legende(false);
	LegendesGardees += L;
	++Departs;
	TitresGagnes.AddUnique(HotPointCarrierePrive::TitreLegende);
	S->ServeurRepartirVoleur();
	Message = TEXT("Te revoilà, avec ton nom");
	UE_LOG(LogHotPoint, Display, TEXT("Carrière : %s part et revient (Légende %d, %d gardée(s), départ %d)"), *S->CaseSauvegarde(), L, LegendesGardees, Departs);
	S->ServeurSauver();
	return true;
}

// ---- T23 : le Plan du coup ----

void UHotPointCarriere::DemanderPlan(FName NomPlan, FName NomCible) { if (EstServeur()) { ServeurChoisirPlan(NomPlan, NomCible); } else { RpcPlan(NomPlan, NomCible); } }
void UHotPointCarriere::RpcPlan_Implementation(FName NomPlan, FName NomCible) { ServeurChoisirPlan(NomPlan, NomCible); }

void UHotPointCarriere::DemanderSigner(bool bTenir) { if (EstServeur()) { RpcSigner_Implementation(bTenir); } else { RpcSigner(bTenir); } }
void UHotPointCarriere::RpcSigner_Implementation(bool bTenir)
{
	// le serveur vérifie le lieu, l'état du voleur et le temps tenu (UHotPointPlanPartie)
	if (UHotPointPlanPartie* P = UHotPointPlanPartie::Get(this)) { P->ServeurSigner(Cast<APlayerState>(GetOwner()), bTenir); }
}

const HotPointCarriereTables::FPalierNotoriete* UHotPointCarriere::PalierDe(const AActor* PionOuEtat)
{
	const APawn* Pion = Cast<APawn>(PionOuEtat);
	const UHotPointCarriere* C = De(Pion ? Pion->GetPlayerState() : Cast<APlayerState>(PionOuEtat));
	return C ? TablesCarriere::PalierNotoriete(C->Notoriete) : nullptr;
}

bool UHotPointCarriere::PlanOuvert(FName NomPlan)
{
	const TablesCarriere::FPlan* P = TablesCarriere::Plans().FindByPredicate([NomPlan](const TablesCarriere::FPlan& X) { return X.Nom == NomPlan; });
	return P && (P->bPret || HotPointCarrierePrive::CVarTousLesPlans.GetValueOnGameThread() != 0);
}

bool UHotPointCarriere::PeutViser(FName NomPlan, FName NomCible, FString* Raison) const
{
	const TablesCarriere::FPlan* P = TablesCarriere::Plans().FindByPredicate([NomPlan](const TablesCarriere::FPlan& X) { return X.Nom == NomPlan; });
	const TablesCarriere::FCommande* C = TablesCarriere::Commandes().FindByPredicate([NomCible](const TablesCarriere::FCommande& X) { return X.Nom == NomCible; });
	const UHotPointSalon* S = Salon();
	const bool bTrophee = P && P->Condition == TEXT("TROPHEE_GARDE");
	FHotPointLigneSacObjet Objet;
	FString R;
	if (!P || !S || !(bTrophee || P->Condition == TEXT("COMMANDE_LIVREE"))) { R = TEXT("ce plan ne vise pas d'objet"); }
	else if (!C) { R = TEXT("choisis l'objet à rapporter"); }
	else if (S->GetNiveau(false) < C->NiveauMin) { R = FString::Printf(TEXT("cet objet demande le niveau %d"), C->NiveauMin); }
	else if (!HotPointSacTables::Objet(C->Objet, Objet) || (bTrophee && Objet.butin == 0)) { R = TEXT("cet objet ne va pas en vitrine"); }
	if (Raison) { *Raison = R; }
	return R.IsEmpty();
}

bool UHotPointCarriere::ServeurChoisirPlan(FName NomPlan, FName NomCible, FString* Raison)
{
	UHotPointSalon* S = Salon();
	if (!EstServeur() || !S) { return false; }
	if (EnPleinePartie()) { return Refuser(TEXT("au salon seulement, pas en pleine partie"), Raison); }
	const TablesCarriere::FPlan* P = TablesCarriere::Plans().FindByPredicate([NomPlan](const TablesCarriere::FPlan& X) { return X.Nom == NomPlan; });
	if (!NomPlan.IsNone() && (!P || !TablesCarriere::PourCamp(P->Camp, false))) { return Refuser(TEXT("plan inconnu"), Raison); }
	if (P && !PlanOuvert(NomPlan)) { return Refuser(TEXT("ce plan n'est pas encore ouvert"), Raison); }
	const bool bVise = P && (P->Condition == TEXT("COMMANDE_LIVREE") || P->Condition == TEXT("TROPHEE_GARDE"));
	FString R;
	if (bVise && !PeutViser(NomPlan, NomCible, &R)) { return Refuser(R, Raison); }
	Plan = NomPlan;
	Cible = bVise ? NomCible : NAME_None;
	Message = P ? TEXT("Plan : ") + P->NomAffiche : FString(TEXT("Sans plan"));
	S->ServeurSauver();
	return true;
}

void UHotPointCarriere::ServeurAjouterVitrine(FName Objet)
{
	if (EstServeur() && !Objet.IsNone()) { Vitrine.AddUnique(Objet); }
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
	if (Delta > 0.f) { Delta = HotPointCompetences::Augmenter(GetOwner(), TEXT("NOTORIETE"), Delta); }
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

void UHotPointCarriere::ServeurEncaisser(float BonusPct)
{
	if (!EstServeur()) { return; }
	const float Avant = Notoriete;
	Notoriete = FMath::Clamp(Notoriete + NotorieteEnJeu * (1.f + FMath::Max(0.f, BonusPct) / 100.f), 0.f, 100.f);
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
	if (Source.ToString().StartsWith(TEXT("BAVURE"))) { bBavureEnJeu = true; ++BavuresEnJeu; }
	if (Source == TEXT("RAPPORT_BAVURE"))
	{
		// T36 (GDD 02 §5 : le grade s'affaiblit avec les bavures) : jamais plus bas que Gardien
		GradesPerdus = static_cast<uint8>(FMath::Min(GradesPerdus + FMath::RoundToInt(TablesCarriere::Reglage(TEXT("grade_rapport_perdu"), 1.f)), GradesPerdus + Grade - 1));
		ServeurActualiserGrade();
	}
	float Delta = S->Valeur + S->ParUnite * FMath::Max(0.f, Valeur);
	const TablesCarriere::FMotivation* M = TablesCarriere::Motivation(MobilePolice.Mobile);
	if (Delta > 0.f && M && (M->BonusType == TEXT("MERITE_PCT") || (M->BonusType == TEXT("MERITE_CIVILS_PCT") && Source == TEXT("CIVIL_SECOURU"))))
	{
		Delta *= 1.f + M->BonusValeur / 100.f;
	}
	if (Delta > 0.f) { Delta = HotPointCompetences::Augmenter(GetOwner(), TEXT("MERITE"), Delta); } // T15 : salle de briefing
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
	++RivauxBattus;
	ServeurNoterNotoriete(TEXT("RIVAL_BATTU"));
	return true;
}

// ---- La partie ----

void UHotPointCarriere::ServeurDebutPartie()
{
	if (!EstServeur()) { return; }
	DejaCompte.Reset();
	NotorieteEnJeu = MeriteEnJeu = RenomPartie = 0.f;
	GradesPerdus = 0;
	BavuresEnJeu = 0;
	ServeurActualiserGrade();
}

void UHotPointCarriere::ServeurFinDePartie(const FHotPointXpPartie& Feuille, const FHotPointLigneBilan& Ligne, FName PlanJoue, int32 PlanReussi)
{
	if (!EstServeur()) { return; }
	const bool bPolice = Feuille.Camp == EHotPointEquipe::Police;
	FHotPointLigneJournal J;
	J.Date = FDateTime::UtcNow().ToUnixTimestamp();
	J.bPolice = bPolice;
	J.Plan = PlanJoue;
	DernierPlan = PlanJoue;
	DernierVerdict = PlanJoue.IsNone() ? -1 : PlanReussi;
	J.Dollars = Ligne.Dollars;
	J.Xp = Feuille.XpTotale;
	if (const TablesCarriere::FBilan* B = TablesCarriere::Bilan(Ligne.bGagnant, PlanJoue.IsNone() || PlanReussi < 0 ? TablesCarriere::EPlan::Aucun : (PlanReussi > 0 ? TablesCarriere::EPlan::Reussi : TablesCarriere::EPlan::Rate)))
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
		ServeurAvancerMesure(TEXT("PARTIES_SANS_BAVURE"), bBavureEnJeu ? 0.0 : 1.0); // T31
		bBavureEnJeu = false;
		BavuresEnJeu = 0;
		GradesPerdus = 0;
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
	if (!PlanJoue.IsNone() && PlanReussi >= 0)
	{
		++(PlanReussi > 0 ? PlansReussis : PlansRates);
		const TablesCarriere::FPlan* P = TablesCarriere::Plans().FindByPredicate([PlanJoue](const TablesCarriere::FPlan& X) { return X.Nom == PlanJoue; });
		if (PlanReussi > 0 && P && !P->Titre.IsEmpty()) { TitresGagnes.AddUnique(PlanJoue); }
	}
	if (!bPolice && Legende(false) > 0) { TitresGagnes.AddUnique(HotPointCarrierePrive::TitreLegende); }
	Evaluer(bPolice); // le niveau a pu monter
	ServeurActualiserGrade();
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
	// La Dette : un créancier n'attend pas, mais jamais plus que le plafond (GDD 01 §2)
	if (Jours > 0 && MobileVoleur.Mobile == TEXT("DETTE") && GetDette() > 0 && DettePayee <= DettePayeeVue)
	{
		const double Montant = TablesCarriere::Reglage(TEXT("dette_montant"), 20000.f);
		const int32 Plus = FMath::RoundToInt(FMath::Min<double>(static_cast<double>(Jours), 365.0) * GetDette() * TablesCarriere::Reglage(TEXT("dette_pct_jour"), 1.f) / 100.0);
		DetteInterets = FMath::Min(DetteInterets + Plus, FMath::RoundToInt(Montant * TablesCarriere::Reglage(TEXT("dette_plafond_pct"), 25.f) / 100.0));
	}
	if (Jours > 0) { DettePayeeVue = DettePayee; }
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
	Plan = Cible = DernierPlan = NAME_None;
	DernierVerdict = -1;
	Vitrine.Reset();
	Signature = Titre = NAME_None;
	Signatures.Reset();
	TitresGagnes.Reset();
	DettePayee = DetteInterets = DettePayeeVue = Departs = LegendesGardees = PlansReussis = PlansRates = RivauxBattus = 0;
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
	ServeurActualiserGrade();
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

	FAutoConsoleCommandWithWorldAndArgs CommandeDemander(TEXT("HotPoint.Carriere.Demander"), TEXT("T22 : signature <NOM>, titre <NOM>, payer <dollars> ou partir, pour le joueur local (le serveur décide)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			UHotPointCarriere* C = Locale(Monde);
			if (!C || Args.Num() == 0) { return; }
			const FString Quoi = Args.Num() > 1 ? Args[1] : FString();
			if (Args[0] == TEXT("signature")) { C->DemanderSignature(FName(*Quoi)); }
			else if (Args[0] == TEXT("titre")) { C->DemanderTitre(Quoi.IsEmpty() ? NAME_None : FName(*Quoi)); }
			else if (Args[0] == TEXT("payer")) { C->DemanderRembourser(FCString::Atoi(*Quoi)); }
			else if (Args[0] == TEXT("partir")) { C->DemanderPartir(); }
			else if (Args[0] == TEXT("plan")) { C->DemanderPlan(Quoi.IsEmpty() ? NAME_None : FName(*Quoi), Args.Num() > 2 ? FName(*Args[2]) : NAME_None); }
		}));

#if !UE_BUILD_SHIPPING
	// captures de l'écran Carrière : une longue carrière inventée. Jamais sur le vrai profil : seulement avec -ProfilPersonnage=essai… et sans -StableNullID (le nom fixe du créateur)
	FAutoConsoleCommandWithWorldAndArgs CommandeExemple(TEXT("HotPoint.Carriere.Exemple"), TEXT("T22 (captures, profil d'essai seulement) : remplit la carrière ; HotPoint.Carriere.Exemple 3 = Légende III"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			UHotPointCarriere* C = Locale(Monde);
			UHotPointSalon* S = C ? C->GetOwner()->FindComponentByClass<UHotPointSalon>() : nullptr;
			FString Profil;
			if (!S || !C->GetOwner()->HasAuthority() || !FParse::Value(FCommandLine::Get(), TEXT("ProfilPersonnage="), Profil) || !Profil.StartsWith(TEXT("essai"))
				|| FParse::Param(FCommandLine::Get(), TEXT("StableNullID")))
			{
				UE_LOG(LogHotPoint, Warning, TEXT("Carrière : exemple refusé (profil d'essai seulement)"));
				return;
			}
			S->ServeurProfilNeuf();
			S->ServeurDefinirNiveau(false, 18);
			S->ServeurDefinirNiveau(true, 11);
			S->ServeurDonnerArgent(14300, 9200);
			C->ServeurChoisirMobile(TEXT("FORTUNE"));
			C->ServeurAvancerMesure(TEXT("DOLLARS_EXTRAITS"), 23400);
			C->ServeurChoisirMobile(TEXT("DETTE"));
			C->ServeurRembourser(2500);
			C->ServeurChoisirSignature(TEXT("OEIL_OUVERT"));
			C->ServeurPorterTitre(TEXT("FORTUNE_2"));
			C->ServeurNoterRival(TEXT("Corbeau#4821"), TEXT("TRAHI"));
			C->ServeurNoterRival(TEXT("Lame#0077"), TEXT("TUE"));
			C->ServeurNoterRival(TEXT("Corbeau#4821"), TEXT("TRAHI"));
			C->ServeurRivalBattu(TEXT("Lame#0077"));
			static const TCHAR* const Plans[] = { TEXT("GROS_COUP"), TEXT("CAVALE"), TEXT("COUP_PROPRE"), TEXT("") };
			for (int32 I = 0; I < 11; ++I)
			{
				C->ServeurDebutPartie();
				C->ServeurNoterNotoriete(TEXT("EXTRACTION"), 3000.f + 500.f * I);
				if (I % 3 == 2) { C->ServeurPerdreEnJeu(true); } else { C->ServeurEncaisser(); }
				FHotPointXpPartie F;
				F.Camp = EHotPointEquipe::Bandit;
				F.XpTotale = 900 + 137 * I;
				FHotPointLigneXp A;
				A.Cle = I % 2 ? TEXT("POLICE_SEMEE_P3") : TEXT("COUP_SANS_ALERTE");
				A.Nombre = 1;
				A.Xp = 300;
				F.Lignes.Add(A);
				A.Cle = TEXT("EXTRACTION");
				A.Xp = 250;
				if (I % 3 != 2) { F.Lignes.Add(A); }
				FHotPointLigneBilan L;
				L.Dollars = I % 3 == 2 ? 0 : 1800 + 640 * I;
				L.bGagnant = I % 3 != 2;
				L.Extractions = I % 3 != 2 ? 1 : 0;
				L.Arrestations = I % 3 == 2 ? 1 : 0;
				C->ServeurFinDePartie(F, L, FName(Plans[I % 4]), I % 4 == 3 ? -1 : (I % 3 != 2 ? 1 : 0));
			}
			if (const int32 Legende = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 0; Legende > 0)
			{
				const int64 Vise = HotPointProgression::XpPourNiveau(FMath::RoundToInt(HotPointProgression::Reglage(TEXT("niveau_max"), 30.f))) + static_cast<int64>(Legende) * 10000 + 2500;
				S->ServeurEcrireFinDePartie(false, static_cast<int32>(Vise - S->GetXp(false)), 0);
			}
		}));
#endif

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
