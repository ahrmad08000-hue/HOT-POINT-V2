#include "Planque/HotPointPlanque.h"

#include "Carriere/HotPointCarriere.h"
#include "Carriere/HotPointCarriereTables.h"
#include "Competences/HotPointCompetences.h"
#include "Economie/HotPointEconomie.h"
#include "HotPoint.h"
#include "Net/UnrealNetwork.h"
#include "Progression/HotPointProgression.h"
#include "Sac/HotPointSac.h"
#include "Sac/HotPointSacTables.h"
#include "Salon/HotPointCatalogue.h"
#include "UI/HotPointTextes.h"

// ============================================================================================================ les tables

namespace HotPointPlanque
{
	namespace Prive
	{
		struct FTout
		{
			bool bLu = false;
			TArray<FModule> Modules;
			TArray<FLogement> Logements;
			TMap<FName, float> Reglages;
			TMap<FName, FString> Noms;
			TArray<FString> Erreurs;
		};

		FTout& Tout()
		{
			static FTout T;
			if (T.bLu) { return T; }
			T = FTout();
			T.bLu = true;
			const auto Lire = [](const TCHAR* Fichier, TFunctionRef<void(const TMap<FString, FString>&, FName)> Faire)
			{
				TArray<TMap<FString, FString>> Lignes;
				const FString Chemin = FString::Printf(TEXT("Data/Planque/%s.csv"), Fichier);
				if (!HotPointUI::LireCsv(Chemin, Lignes) || Lignes.IsEmpty()) { T.Erreurs.Add(Chemin + TEXT(" absent ou vide")); }
				for (const TMap<FString, FString>& L : Lignes) { Faire(L, FName(*HotPointUI::Chaine(L, TEXT("Name")))); }
			};
			const auto Entier = [](const TMap<FString, FString>& L, const TCHAR* C) { return FMath::RoundToInt(HotPointUI::Nombre(L, C)); };
			Lire(TEXT("Reglages"), [](const TMap<FString, FString>& L, FName N) { T.Reglages.Add(N, HotPointUI::Nombre(L, TEXT("valeur"))); });
			Lire(TEXT("Objets"), [](const TMap<FString, FString>& L, FName N) { T.Noms.Add(N, HotPointUI::Chaine(L, TEXT("nom"))); });
			Lire(TEXT("Logements"), [&](const TMap<FString, FString>& L, FName N)
			{
				T.Logements.Add({ N, HotPointUI::Chaine(L, TEXT("nom")), HotPointUI::Chaine(L, TEXT("phrase")), Entier(L, TEXT("fortune_min")), Entier(L, TEXT("prix_propre")), Entier(L, TEXT("installations")), Entier(L, TEXT("charges")) });
			});
			Lire(TEXT("Modules"), [](const TMap<FString, FString>& L, FName N)
			{
				T.Modules.Add({ N, FName(*HotPointUI::Chaine(L, TEXT("effet"))), HotPointUI::Chaine(L, TEXT("camp")) == TEXT("POLICE"), HotPointUI::Chaine(L, TEXT("nom")), HotPointUI::Chaine(L, TEXT("phrase")) });
			});
			Lire(TEXT("Niveaux"), [&](const TMap<FString, FString>& L, FName N)
			{
				const FName Mod(*HotPointUI::Chaine(L, TEXT("module")));
				FModule* M = T.Modules.FindByPredicate([Mod](const FModule& X) { return X.Nom == Mod; });
				if (!M) { T.Erreurs.Add(FString::Printf(TEXT("%s : installation %s inconnue"), *N.ToString(), *Mod.ToString())); return; }
				FNiveau& V = M->Niveaux.AddDefaulted_GetRef();
				V.Niveau = Entier(L, TEXT("niveau"));
				V.NiveauJoueur = Entier(L, TEXT("niveau_joueur"));
				V.Prix = Entier(L, TEXT("prix"));
				V.bSale = HotPointUI::Chaine(L, TEXT("monnaie")) == TEXT("SALE");
				V.Parties = Entier(L, TEXT("parties"));
				V.Valeur = HotPointUI::Nombre(L, TEXT("valeur"));
				TArray<FString> Morceaux;
				HotPointUI::Chaine(L, TEXT("objets")).ParseIntoArray(Morceaux, TEXT("|"));
				for (const FString& X : Morceaux)
				{
					FString Objet, Nombre;
					if (X.Split(TEXT(":"), &Objet, &Nombre)) { V.Objets.Emplace(FName(*Objet), FCString::Atoi(*Nombre)); }
					else { T.Erreurs.Add(FString::Printf(TEXT("%s : objet « %s » sans nombre"), *N.ToString(), *X)); }
				}
			});
			for (const FString& E : T.Erreurs) { UE_LOG(LogHotPoint, Error, TEXT("Planque : %s"), *E); }
			return T;
		}
	}

	const TArray<FModule>& Modules() { return Prive::Tout().Modules; }
	const FModule* Trouver(FName Nom) { return Modules().FindByPredicate([Nom](const FModule& X) { return X.Nom == Nom; }); }
	const TArray<FLogement>& Logements() { return Prive::Tout().Logements; }
	void Recharger() { Prive::Tout().bLu = false; }
	float Reglage(const TCHAR* Nom, float ParDefaut)
	{
		const float* V = Prive::Tout().Reglages.Find(FName(Nom));
		return V ? *V : ParDefaut;
	}

	FString NomObjet(FName Objet)
	{
		if (const FString* N = Prive::Tout().Noms.Find(Objet)) { return *N; }
		if (const HotPointCatalogue::FObjet* O = HotPointCatalogue::Trouver(Objet); O && !O->NomAffiche.IsEmpty()) { return O->NomAffiche; }
		const FString T = Objet.ToString().Replace(TEXT("_"), TEXT(" ")).ToLower();
		return HotPointUI::Majuscules(T.Left(1)) + T.Mid(1);
	}

	bool Verifier(TArray<FString>& Erreurs)
	{
		Erreurs.Append(Prive::Tout().Erreurs);
		for (const FModule& M : Modules())
		{
			const auto Dire = [&](const FString& T) { Erreurs.Add(FString::Printf(TEXT("%s : %s"), *M.Nom.ToString(), *T)); };
			const HotPointCompetences::FEffet* E = HotPointCompetences::Effet(M.Effet);
			if (!E) { Dire(FString::Printf(TEXT("effet %s inconnu"), *M.Effet.ToString())); }
			if (M.Niveaux.IsEmpty() || M.NomAffiche.IsEmpty()) { Dire(TEXT("sans niveau ou sans nom")); }
			for (int32 I = 0; I < M.Niveaux.Num(); ++I)
			{
				const FNiveau& N = M.Niveaux[I];
				const FNiveau* A = I > 0 ? &M.Niveaux[I - 1] : nullptr;
				if (N.Niveau != I + 1 || N.Prix <= 0 || N.Parties < 1) { Dire(FString::Printf(TEXT("niveau %d : numéro, prix ou parties faux"), I + 1)); }
				if (A && (N.Valeur <= A->Valeur || N.NiveauJoueur <= A->NiveauJoueur || N.Prix <= A->Prix)) { Dire(FString::Printf(TEXT("niveau %d : pas mieux que le précédent"), I + 1)); }
				if (E && N.Valeur > E->Plafond) { Dire(TEXT("dépasse le plafond de son effet")); }
				if (M.bPolice && (N.bSale || N.Objets.Num() > 0)) { Dire(TEXT("la police paie en argent propre, sans butin")); }
				for (const TPair<FName, int32>& O : N.Objets)
				{
					FHotPointLigneSacObjet L;
					if (!HotPointSacTables::Objet(O.Key, L) || L.butin == 0 || O.Value < 1) { Dire(FString::Printf(TEXT("%s n'est pas du butin"), *O.Key.ToString())); }
					if (!Prive::Tout().Noms.Contains(O.Key)) { Dire(FString::Printf(TEXT("%s sans nom lisible (Objets.csv)"), *O.Key.ToString())); }
				}
			}
		}
		for (int32 I = 1; I < Logements().Num(); ++I)
		{
			const FLogement &A = Logements()[I - 1], &B = Logements()[I];
			if (B.FortuneMin <= A.FortuneMin || B.Installations <= A.Installations || B.Prix > B.FortuneMin) { Erreurs.Add(B.Nom.ToString() + TEXT(" : logement pas mieux que le précédent, ou trop cher pour sa fortune")); }
		}
		return Erreurs.IsEmpty();
	}
}

// ============================================================================================================ le composant

UHotPointPlanque::UHotPointPlanque()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UHotPointPlanque::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(UHotPointPlanque, Liste, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointPlanque, Palier, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointPlanque, Butin, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointPlanque, Projet, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointPlanque, Investi, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointPlanque, Message, COND_OwnerOnly);
}

UHotPointPlanque* UHotPointPlanque::De(const AActor* Acteur)
{
	const UHotPointSalon* S = UHotPointSalon::De(Acteur);
	return S ? S->GetOwner()->FindComponentByClass<UHotPointPlanque>() : nullptr;
}

UHotPointSalon* UHotPointPlanque::Salon() const { return GetOwner() ? GetOwner()->FindComponentByClass<UHotPointSalon>() : nullptr; }

const FHotPointInstallation* UHotPointPlanque::Trouver(FName Module) const { return Liste.FindByPredicate([Module](const FHotPointInstallation& X) { return X.Module == Module; }); }

FHotPointInstallation& UHotPointPlanque::Installation(FName Module)
{
	if (FHotPointInstallation* I = Liste.FindByPredicate([Module](const FHotPointInstallation& X) { return X.Module == Module; })) { return *I; }
	FHotPointInstallation& I = Liste.AddDefaulted_GetRef();
	I.Module = Module;
	return I;
}

int32 UHotPointPlanque::Niveau(FName Module) const { const FHotPointInstallation* I = Trouver(Module); return I ? I->Niveau : 0; }
int32 UHotPointPlanque::Chantier(FName Module) const { const FHotPointInstallation* I = Trouver(Module); return I ? I->Reste : 0; }

int32 UHotPointPlanque::NiveauActif(FName Module) const
{
	const HotPointPlanque::FModule* M = HotPointPlanque::Trouver(Module);
	const UHotPointSalon* S = Salon();
	int32 N = M && S ? FMath::Min(Niveau(Module), M->Niveaux.Num()) : 0;
	while (N > 0 && S->GetNiveau(M->bPolice) < M->Niveaux[N - 1].NiveauJoueur) { --N; }
	return N;
}

int32 UHotPointPlanque::Chantiers(bool bPolice) const
{
	int32 N = 0;
	for (const FHotPointInstallation& I : Liste)
	{
		const HotPointPlanque::FModule* M = HotPointPlanque::Trouver(I.Module);
		N += M && M->bPolice == bPolice && I.Reste > 0 ? 1 : 0;
	}
	return N;
}

int32 UHotPointPlanque::ChantiersMax() const
{
	return FMath::RoundToInt(HotPointPlanque::Reglage(TEXT("chantiers"), 2.f) + HotPointCompetences::Bonus(GetOwner(), TEXT("CHANTIERS")));
}

int32 UHotPointPlanque::Installations(bool bPolice) const
{
	int32 N = 0;
	for (const FHotPointInstallation& I : Liste)
	{
		const HotPointPlanque::FModule* M = HotPointPlanque::Trouver(I.Module);
		N += M && M->bPolice == bPolice && (I.Niveau > 0 || I.Reste > 0) ? 1 : 0;
	}
	return N;
}

const HotPointPlanque::FLogement& UHotPointPlanque::Logement() const
{
	static const HotPointPlanque::FLogement Rien;
	const TArray<HotPointPlanque::FLogement>& L = HotPointPlanque::Logements();
	return L.IsEmpty() ? Rien : L[FMath::Clamp<int32>(Palier, 1, L.Num()) - 1];
}

const HotPointPlanque::FLogement* UHotPointPlanque::LogementSuivant() const { return HotPointPlanque::Logements().IsValidIndex(Palier) ? &HotPointPlanque::Logements()[Palier] : nullptr; }

int32 UHotPointPlanque::Objets(FName Objet) const
{
	const FHotPointStock* S = Butin.FindByPredicate([Objet](const FHotPointStock& X) { return X.Article == Objet; });
	return S ? S->Quantite : 0;
}

const HotPointPlanque::FNiveau* UHotPointPlanque::Suivant(FName Module) const
{
	const HotPointPlanque::FModule* M = HotPointPlanque::Trouver(Module);
	const int32 N = Niveau(Module);
	return M && M->Niveaux.IsValidIndex(N) ? &M->Niveaux[N] : nullptr;
}

int32 UHotPointPlanque::PrixDe(const HotPointPlanque::FNiveau& N) const { return FMath::RoundToInt(HotPointCompetences::Reduire(GetOwner(), TEXT("CHANTIER_PRIX"), static_cast<float>(N.Prix))); }

bool UHotPointPlanque::PeutConstruire(FName Module, TArray<FCondition>* Conditions, FString* Raison) const
{
	const HotPointPlanque::FModule* M = HotPointPlanque::Trouver(Module);
	const HotPointPlanque::FNiveau* N = Suivant(Module);
	const UHotPointSalon* S = Salon();
	FString Non;
	if (!M || !S) { Non = TEXT("installation inconnue"); }
	else if (M->bPolice != S->EstPolicier()) { Non = TEXT("pas pour ton camp"); }
	else if (Chantier(Module) > 0) { Non = TEXT("travaux déjà en cours"); }
	else if (!N) { Non = TEXT("déjà au maximum"); }
	else
	{
		const auto Ajouter = [&](const FString& Texte, bool bOk)
		{
			if (Conditions) { Conditions->Add({ Texte, bOk }); }
			if (!bOk && Non.IsEmpty()) { Non = Texte; }
		};
		const int32 Prix = PrixDe(*N);
		Ajouter(HotPointCarriereTables::LibelleNiveau(M->bPolice, N->NiveauJoueur), S->GetNiveau(M->bPolice) >= N->NiveauJoueur);
		Ajouter(FString::Printf(TEXT("%d $ %s"), Prix, N->bSale ? TEXT("sales") : TEXT("propres")), (N->bSale ? S->GetArgentSale() : S->GetArgentPropre()) >= Prix);
		for (const TPair<FName, int32>& O : N->Objets)
		{
			Ajouter(FString::Printf(TEXT("%s : %d sur %d"), *HotPointPlanque::NomObjet(O.Key), FMath::Min(Objets(O.Key), O.Value), O.Value), Objets(O.Key) >= O.Value);
		}
		if (!M->bPolice && Niveau(Module) == 0 && Installations(false) >= Logement().Installations)
		{
			Ajouter(FString::Printf(TEXT("%s plein : déménage pour l'installer"), *Logement().NomAffiche), false);
		}
		if (Chantiers(M->bPolice) >= ChantiersMax()) { Ajouter(FString::Printf(TEXT("%d travaux en même temps au plus"), ChantiersMax()), false); }
	}
	if (Raison) { *Raison = Non; }
	return Non.IsEmpty();
}

int32 UHotPointPlanque::PrixFinir(FName Module) const
{
	const HotPointPlanque::FNiveau* N = Chantier(Module) > 0 ? Suivant(Module) : nullptr;
	return N ? FMath::RoundToInt(PrixDe(*N) * HotPointPlanque::Reglage(TEXT("finir_pct"), 50.f) / 100.f) : 0;
}

bool UHotPointPlanque::PeutDemenager(FString* Raison) const
{
	const HotPointPlanque::FLogement* L = LogementSuivant();
	const UHotPointSalon* S = Salon();
	const UHotPointCarriere* C = S ? GetOwner()->FindComponentByClass<UHotPointCarriere>() : nullptr;
	FString Non;
	if (!L || !S || !C) { Non = TEXT("c'est déjà la plus belle adresse de la ville"); }
	else if (C->Richesse() < L->FortuneMin) { Non = FString::Printf(TEXT("fortune de %lld $ demandée"), L->FortuneMin); }
	else if (S->GetArgentPropre() < L->Prix) { Non = FString::Printf(TEXT("%d $ propres demandés"), L->Prix); }
	if (Raison) { *Raison = Non; }
	return Non.IsEmpty();
}

int32 UHotPointPlanque::FraisPct() const
{
	return FMath::RoundToInt(FMath::Max(HotPointPlanque::Reglage(TEXT("blanchir_min_pct"), 15.f),
		HotPointPlanque::Reglage(TEXT("blanchir_pct"), 30.f) - HotPointCompetences::Bonus(GetOwner(), TEXT("BLANCHIMENT"))));
}

int32 UHotPointPlanque::PrixButin(FName Objet) const
{
	FHotPointLigneSacObjet L;
	return HotPointSacTables::Objet(Objet, L) ? FMath::RoundToInt((L.valeur_min + L.valeur_max) * 0.5f * HotPointPlanque::Reglage(TEXT("revente_butin_pct"), 80.f) / 100.f) : 0;
}

float UHotPointPlanque::Valeur(FName Effet, bool bPolice) const
{
	float Total = 0.f;
	for (const FHotPointInstallation& I : Liste)
	{
		const HotPointPlanque::FModule* M = HotPointPlanque::Trouver(I.Module);
		if (!M || M->bPolice != bPolice || M->Effet != Effet) { continue; }
		if (const int32 N = NiveauActif(I.Module); N > 0) { Total += M->Niveaux[N - 1].Valeur; }
	}
	return Total;
}

// ---- Les demandes ----

void UHotPointPlanque::DemanderConstruire(FName Module) { if (GetOwner() && GetOwner()->HasAuthority()) { ServeurConstruire(Module); } else { RpcConstruire(Module); } }
void UHotPointPlanque::DemanderFinir(FName Module) { if (GetOwner() && GetOwner()->HasAuthority()) { ServeurFinir(Module); } else { RpcFinir(Module); } }
void UHotPointPlanque::DemanderProjet(FName Module) { if (GetOwner() && GetOwner()->HasAuthority()) { ServeurProjet(Module); } else { RpcProjet(Module); } }
void UHotPointPlanque::DemanderDemenager() { if (GetOwner() && GetOwner()->HasAuthority()) { ServeurDemenager(); } else { RpcDemenager(); } }
void UHotPointPlanque::DemanderBlanchir(int32 Dollars) { if (GetOwner() && GetOwner()->HasAuthority()) { ServeurBlanchir(Dollars); } else { RpcBlanchir(Dollars); } }
void UHotPointPlanque::DemanderVendre(FName Objet) { if (GetOwner() && GetOwner()->HasAuthority()) { ServeurVendre(Objet); } else { RpcVendre(Objet); } }

void UHotPointPlanque::RpcConstruire_Implementation(FName Module) { if (!UHotPointCompetences::Refusee(*this, FenetreS, Demandes)) { ServeurConstruire(Module); } }
void UHotPointPlanque::RpcFinir_Implementation(FName Module) { if (!UHotPointCompetences::Refusee(*this, FenetreS, Demandes)) { ServeurFinir(Module); } }
void UHotPointPlanque::RpcProjet_Implementation(FName Module) { if (!UHotPointCompetences::Refusee(*this, FenetreS, Demandes)) { ServeurProjet(Module); } }
void UHotPointPlanque::RpcDemenager_Implementation() { if (!UHotPointCompetences::Refusee(*this, FenetreS, Demandes)) { ServeurDemenager(); } }
void UHotPointPlanque::RpcBlanchir_Implementation(int32 Dollars) { if (!UHotPointCompetences::Refusee(*this, FenetreS, Demandes)) { ServeurBlanchir(Dollars); } }
void UHotPointPlanque::RpcVendre_Implementation(FName Objet) { if (!UHotPointCompetences::Refusee(*this, FenetreS, Demandes)) { ServeurVendre(Objet); } }

bool UHotPointPlanque::Repondre(bool bBon, const FString& Texte, FString* Raison)
{
	Message = Texte;
	if (Raison) { *Raison = Texte; }
	if (!bBon) { UE_LOG(LogHotPoint, Log, TEXT("Planque : refus pour %s : %s"), *GetNameSafe(GetOwner()), *Texte); }
	return bBon;
}

UHotPointSalon* UHotPointPlanque::Pret(FString* Raison)
{
	UHotPointSalon* S = Salon();
	if (!S || !GetOwner()->HasAuthority()) { return nullptr; }
	const UHotPointCarriere* C = GetOwner()->FindComponentByClass<UHotPointCarriere>();
	if (C && C->EnPleinePartie()) { Repondre(false, TEXT("au salon seulement, pas en pleine partie"), Raison); return nullptr; }
	return S;
}

// ---- Serveur ----

bool UHotPointPlanque::ServeurConstruire(FName Module, FString* Raison)
{
	UHotPointSalon* S = Pret(Raison);
	if (!S) { return false; }
	FString Non;
	if (!PeutConstruire(Module, nullptr, &Non)) { return Repondre(false, Non, Raison); }
	const HotPointPlanque::FNiveau N = *Suivant(Module);
	const int32 Prix = PrixDe(N);
	for (const TPair<FName, int32>& O : N.Objets) { ServeurDonnerButin(O.Key, -O.Value); }
	FHotPointInstallation& I = Installation(Module);
	I.Reste = static_cast<uint8>(FMath::Clamp(N.Parties, 1, 255));
	Investi += Prix;
	if (Projet == Module) { Projet = NAME_None; }
	UE_LOG(LogHotPoint, Display, TEXT("Planque : %s lance %s niveau %d (%d $, %d partie(s))"), *S->CaseSauvegarde(), *Module.ToString(), N.Niveau, Prix, N.Parties);
	Repondre(true, FString::Printf(TEXT("travaux lancés : %s"), *HotPointPlanque::Trouver(Module)->NomAffiche), Raison);
	S->ServeurDonnerArgent(N.bSale ? -Prix : 0, N.bSale ? 0 : -Prix);
	S->ServeurSauver();
	return true;
}

bool UHotPointPlanque::ServeurFinir(FName Module, FString* Raison)
{
	UHotPointSalon* S = Pret(Raison);
	if (!S) { return false; }
	const HotPointPlanque::FModule* M = HotPointPlanque::Trouver(Module);
	const HotPointPlanque::FNiveau* N = Suivant(Module);
	if (!M || !N || Chantier(Module) <= 0) { return Repondre(false, TEXT("aucuns travaux ici"), Raison); }
	if (M->bPolice != S->EstPolicier()) { return Repondre(false, TEXT("pas pour ton camp"), Raison); }
	const int32 Prix = PrixFinir(Module);
	if ((N->bSale ? S->GetArgentSale() : S->GetArgentPropre()) < Prix) { return Repondre(false, FString::Printf(TEXT("il faut %d $ %s"), Prix, N->bSale ? TEXT("sales") : TEXT("propres")), Raison); }
	const bool bSale = N->bSale;
	FHotPointInstallation& I = Installation(Module);
	I.Reste = 0;
	++I.Niveau;
	Investi += Prix;
	Repondre(true, FString::Printf(TEXT("%s : niveau %d prêt"), *M->NomAffiche, I.Niveau), Raison);
	S->ServeurDonnerArgent(bSale ? -Prix : 0, bSale ? 0 : -Prix);
	S->ServeurSauver();
	return true;
}

bool UHotPointPlanque::ServeurProjet(FName Module, FString* Raison)
{
	UHotPointSalon* S = Pret(Raison);
	if (!S) { return false; }
	const HotPointPlanque::FModule* M = HotPointPlanque::Trouver(Module);
	const HotPointPlanque::FNiveau* N = Suivant(Module);
	if (Projet == Module && !Module.IsNone()) { Projet = NAME_None; Repondre(true, TEXT("projet retiré : tout ton butin sera vendu"), Raison); }
	else if (!M || !N || M->bPolice || N->Objets.IsEmpty() || Chantier(Module) > 0) { return Repondre(false, TEXT("rien à garder pour cette installation"), Raison); }
	else { Projet = Module; Repondre(true, FString::Printf(TEXT("projet : %s"), *M->NomAffiche), Raison); }
	S->ServeurSauver();
	return true;
}

bool UHotPointPlanque::ServeurDemenager(FString* Raison)
{
	UHotPointSalon* S = Pret(Raison);
	if (!S) { return false; }
	FString Non;
	if (S->EstPolicier()) { return Repondre(false, TEXT("pas pour ton camp"), Raison); }
	if (!PeutDemenager(&Non)) { return Repondre(false, Non, Raison); }
	const int32 Prix = LogementSuivant()->Prix;
	++Palier;
	Investi += Prix;
	Repondre(true, FString::Printf(TEXT("te voilà chez toi : %s"), *Logement().NomAffiche), Raison);
	S->ServeurDonnerArgent(0, -Prix);
	S->ServeurSauver();
	return true;
}

int32 UHotPointPlanque::ServeurBlanchir(int32 Dollars, FString* Raison)
{
	UHotPointSalon* S = Pret(Raison);
	if (!S) { return 0; }
	if (S->EstPolicier()) { Repondre(false, TEXT("un policier n'a rien à blanchir"), Raison); return 0; }
	const int32 Sale = FMath::Min(FMath::Max(0, Dollars), S->GetArgentSale());
	const int32 Propre = static_cast<int32>(static_cast<int64>(Sale) * (100 - FraisPct()) / 100);
	if (Propre <= 0) { Repondre(false, TEXT("pas d'argent sale à blanchir"), Raison); return 0; }
	S->ServeurDonnerArgent(-Sale, Propre);
	Repondre(true, FString::Printf(TEXT("%d $ sales deviennent %d $ propres"), Sale, Propre), Raison);
	S->ServeurSauver();
	return Propre;
}

bool UHotPointPlanque::ServeurVendre(FName Objet, FString* Raison)
{
	UHotPointSalon* S = Pret(Raison);
	const int32 Prix = PrixButin(Objet);
	if (!S) { return false; }
	if (Objets(Objet) <= 0 || Prix <= 0) { return Repondre(false, TEXT("rien à vendre"), Raison); }
	ServeurDonnerButin(Objet, -1);
	Repondre(true, FString::Printf(TEXT("%s vendu %d $"), *HotPointPlanque::NomObjet(Objet), Prix), Raison);
	S->ServeurDonnerArgent(Prix, 0);
	S->ServeurSauver();
	return true;
}

void UHotPointPlanque::ServeurDonnerButin(FName Objet, int32 Quantite)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || Objet.IsNone()) { return; }
	FHotPointStock* S = Butin.FindByPredicate([Objet](const FHotPointStock& X) { return X.Article == Objet; });
	if (!S)
	{
		S = &Butin.AddDefaulted_GetRef();
		S->Article = Objet;
	}
	S->Quantite += Quantite;
	Butin.RemoveAll([](const FHotPointStock& X) { return X.Quantite <= 0; });
}

int32 UHotPointPlanque::ServeurAvantDepot(UHotPointSac* Sac)
{
	if (!Sac || !GetOwner() || !GetOwner()->HasAuthority()) { return 0; }
	int32 Garde = 0;
	const HotPointPlanque::FNiveau* N = Projet.IsNone() || Chantier(Projet) > 0 ? nullptr : Suivant(Projet);
	for (const TPair<FName, int32>& O : N ? N->Objets : TArray<TPair<FName, int32>>())
	{
		const int32 Voulus = FMath::Min(O.Value - Objets(O.Key), Sac->GetContenu().Combien(O.Key));
		if (Voulus <= 0) { continue; }
		int32 Reste = Voulus;
		for (const FHotPointCaseSac& Case : Sac->GetContenu().Cases)
		{
			if (Case.Objet != O.Key || Reste <= 0) { continue; }
			const int32 Pris = FMath::Min(Reste, Case.Quantite);
			Garde += Pris * Case.ValeurUnitaire;
			Reste -= Pris;
		}
		Sac->ServeurRetirer(O.Key, Voulus);
		ServeurDonnerButin(O.Key, Voulus);
		Nouvelles.Add(FString::Printf(TEXT("Mis de côté : %s ×%d"), *HotPointPlanque::NomObjet(O.Key), Voulus));
	}
	for (const FHotPointCaseSac& Case : Sac->GetContenu().Cases) { Vendus += Case.bButin ? Case.Valeur() : 0; }
	Retenue += Garde;
	return Garde;
}

int32 UHotPointPlanque::ServeurFinDePartie(const FHotPointXpPartie& Feuille, int32 Dollars, bool bSorti)
{
	const bool bPolice = Feuille.Camp == EHotPointEquipe::Police;
	Gain = FMath::Max(0, Dollars - Retenue);
	// T102 : le camp et l'XP comptent la valeur entière ; dans sa poche, le receleur ne paie qu'une part des objets (les billets : tout)
	if (const int32 Objets = bPolice ? 0 : FMath::Min(Vendus, Gain); Objets > 0)
	{
		const float Pct = FMath::Clamp(HotPointEconomie::Regle(TEXT("receleur_pct"), 50.f) + HotPointCompetences::Bonus(GetOwner(), TEXT("VENTE_BUTIN")), 0.f, 100.f);
		const int32 Paye = HotPointEconomie::Part(Objets, Pct);
		Gain -= Objets - Paye;
		Nouvelles.Add(FString::Printf(TEXT("Receleur : %d $ d'objets payés %d $"), Objets, Paye));
	}
	Retenue = Vendus = 0;
	// une vraie partie seulement : entrer et sortir n'avance pas les travaux
	if (!bSorti && !VraiePartie(Feuille)) { return Gain; }
	for (FHotPointInstallation& I : Liste)
	{
		const HotPointPlanque::FModule* M = HotPointPlanque::Trouver(I.Module);
		if (!M || M->bPolice != bPolice || I.Reste == 0) { continue; }
		if (--I.Reste == 0)
		{
			++I.Niveau;
			Nouvelles.Add(FString::Printf(TEXT("Travaux finis : %s, niveau %d"), *M->NomAffiche, I.Niveau));
		}
		else { Nouvelles.Add(FString::Printf(TEXT("%s : encore %d partie%s"), *M->NomAffiche, I.Reste, I.Reste > 1 ? TEXT("s") : TEXT(""))); }
	}
	return Gain;
}

bool UHotPointPlanque::VraiePartie(const FHotPointXpPartie& Feuille)
{
	const FHotPointLigneXp* Temps = Feuille.Lignes.FindByPredicate([](const FHotPointLigneXp& L) { return L.Cle == TEXT("TEMPS"); });
	return Temps && Temps->Nombre >= FMath::RoundToInt(HotPointPlanque::Reglage(TEXT("partie_min"), 10.f));
}

void UHotPointPlanque::ServeurDebutPartie()
{
	Nouvelles.Reset();
	Gain = Retenue = Vendus = 0;
}

void UHotPointPlanque::ServeurProfilNeuf()
{
	Liste.Reset();
	Butin.Reset();
	Palier = 1;
	Projet = NAME_None;
	Investi = 0;
	Message.Reset();
	ServeurDebutPartie();
}

void UHotPointPlanque::Load_Implementation()
{
	// une installation retirée des tables sort du profil ; un niveau trop haut est ramené au dernier
	Liste.RemoveAll([](const FHotPointInstallation& I) { return !HotPointPlanque::Trouver(I.Module); });
	for (FHotPointInstallation& I : Liste)
	{
		const int32 Max = HotPointPlanque::Trouver(I.Module)->Niveaux.Num();
		I.Niveau = static_cast<uint8>(FMath::Min<int32>(I.Niveau, Max));
		if (I.Niveau >= Max) { I.Reste = 0; }
	}
	Palier = static_cast<uint8>(FMath::Clamp<int32>(Palier, 1, FMath::Max(1, HotPointPlanque::Logements().Num())));
}
