#include "Competences/HotPointCompetences.h"

#include "Carriere/HotPointCarriere.h"
#include "Core/HotPointEtatJoueur.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "HotPoint.h"
#include "Net/UnrealNetwork.h"
#include "Partie/HotPointExtractionPartie.h"
#include "Planque/HotPointPlanque.h"
#include "Player/HotPointActeur.h"
#include "Progression/HotPointProgression.h"
#include "Salon/HotPointSalon.h"
#include "UI/HotPointTextes.h"

// ============================================================================================================ les tables

namespace HotPointCompetences
{
	namespace Prive
	{
		struct FTout
		{
			bool bLu = false;
			TArray<FEffet> Effets;
			TArray<FBranche> Branches;
			TArray<FCompetence> Competences;
			TMap<FName, float> Reglages;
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
				const FString Chemin = FString::Printf(TEXT("Data/Competences/%s.csv"), Fichier);
				if (!HotPointUI::LireCsv(Chemin, Lignes) || Lignes.IsEmpty()) { T.Erreurs.Add(Chemin + TEXT(" absent ou vide")); }
				TSet<FName> Vus;
				for (const TMap<FString, FString>& L : Lignes)
				{
					const FName N(*HotPointUI::Chaine(L, TEXT("Name")));
					if (Vus.Contains(N)) { T.Erreurs.Add(FString::Printf(TEXT("%s : %s en double"), *Chemin, *N.ToString())); }
					Vus.Add(N);
					Faire(L, N);
				}
			};
			Lire(TEXT("Reglages"), [](const TMap<FString, FString>& L, FName N) { T.Reglages.Add(N, HotPointUI::Nombre(L, TEXT("valeur"))); });
			Lire(TEXT("Effets"), [](const TMap<FString, FString>& L, FName N)
			{
				T.Effets.Add({ N, FName(*HotPointUI::Chaine(L, TEXT("unite"))), HotPointUI::Nombre(L, TEXT("plafond")), HotPointUI::Chaine(L, TEXT("texte")) });
			});
			Lire(TEXT("Branches"), [](const TMap<FString, FString>& L, FName N)
			{
				T.Branches.Add({ N, HotPointUI::Chaine(L, TEXT("camp")) == TEXT("POLICE"), HotPointUI::Chaine(L, TEXT("nom")), HotPointUI::Chaine(L, TEXT("role")), HotPointUI::Chaine(L, TEXT("phrase")) });
			});
			Lire(TEXT("Competences"), [](const TMap<FString, FString>& L, FName N)
			{
				FCompetence& C = T.Competences.AddDefaulted_GetRef();
				C.Nom = N;
				C.Branche = FName(*HotPointUI::Chaine(L, TEXT("branche")));
				const FBranche* B = T.Branches.FindByPredicate([&C](const FBranche& X) { return X.Nom == C.Branche; });
				if (!B) { T.Erreurs.Add(FString::Printf(TEXT("%s : branche %s inconnue"), *N.ToString(), *C.Branche.ToString())); }
				C.bPolice = B && B->bPolice;
				C.Numero = FMath::RoundToInt(HotPointUI::Nombre(L, TEXT("numero")));
				C.NomAffiche = HotPointUI::Chaine(L, TEXT("nom"));
				C.bPret = HotPointUI::Nombre(L, TEXT("pret")) > 0.f;
				for (const TCHAR* I : { TEXT("1"), TEXT("2") })
				{
					const FString E = HotPointUI::Chaine(L, *(FString(TEXT("effet_")) + I));
					if (E.IsEmpty()) { continue; }
					FBonus& Bo = C.Bonus.AddDefaulted_GetRef();
					Bo.Effet = FName(*E);
					TArray<FString> V;
					HotPointUI::Chaine(L, *(FString(TEXT("valeurs_")) + I)).ParseIntoArray(V, TEXT("|"));
					for (const FString& X : V) { Bo.Valeurs.Add(FCString::Atof(*X)); }
				}
			});
			for (const FString& E : T.Erreurs) { UE_LOG(LogHotPoint, Error, TEXT("Compétences : %s"), *E); }
			return T;
		}

		APlayerState* EtatDe(const AActor* Qui)
		{
			const UHotPointSalon* S = UHotPointSalon::De(Qui);
			return S ? Cast<APlayerState>(S->GetOwner()) : nullptr;
		}

		/** Où il est vraiment : à pied, au volant ou passager */
		const APawn* Corps(const APlayerState* J) { return J ? J->GetPawn() : nullptr; }
	}

	const TArray<FEffet>& Effets() { return Prive::Tout().Effets; }
	const FEffet* Effet(FName Nom) { return Effets().FindByPredicate([Nom](const FEffet& X) { return X.Nom == Nom; }); }
	const TArray<FBranche>& Branches() { return Prive::Tout().Branches; }
	const FBranche* Branche(FName Nom) { return Branches().FindByPredicate([Nom](const FBranche& X) { return X.Nom == Nom; }); }
	const TArray<FCompetence>& Toutes() { return Prive::Tout().Competences; }
	const FCompetence* Trouver(FName Nom) { return Toutes().FindByPredicate([Nom](const FCompetence& X) { return X.Nom == Nom; }); }
	void Recharger() { Prive::Tout().bLu = false; }

	float Reglage(const TCHAR* Nom, float ParDefaut)
	{
		const float* V = Prive::Tout().Reglages.Find(FName(Nom));
		return V ? *V : ParDefaut;
	}

	int32 Cout(const FCompetence& C, int32 Rang)
	{
		if (C.Maitrise()) { return FMath::RoundToInt(Reglage(TEXT("cout_maitrise"), 5.f)); }
		return FMath::RoundToInt(Reglage(*FString::Printf(TEXT("cout_rang_%d"), FMath::Clamp(Rang, 1, 5)), 1.f));
	}

	int32 Porte(const FCompetence& C)
	{
		if (!C.Porte()) { return 0; }
		// la porte du GDD suppose toute la branche construite ; tant qu'il en manque, elle demande la même part de ce qui existe
		const int32 Avant = C.Maitrise() ? 7 : 4;
		int32 Pretes = 0;
		for (const FCompetence& X : Toutes()) { Pretes += X.Branche == C.Branche && X.bPret && X.Numero <= Avant ? 1 : 0; }
		return FMath::CeilToInt(Reglage(C.Maitrise() ? TEXT("porte_maitrise") : TEXT("porte_points"), C.Maitrise() ? 50.f : 18.f) * Pretes / Avant);
	}

	FString Phrase(FName Nom, float Valeur)
	{
		const FEffet* E = Effet(Nom);
		if (!E) { return FString(); }
		FString V = FMath::IsNearlyEqual(Valeur, FMath::RoundToFloat(Valeur), 0.001f) ? FString::FromInt(FMath::RoundToInt(Valeur)) : FString::SanitizeFloat(FMath::RoundToFloat(Valeur * 100.f) / 100.f);
		V.ReplaceInline(TEXT("."), TEXT(","));
		return E->Texte.Replace(TEXT("{v}"), *V);
	}

	bool Verifier(TArray<FString>& Erreurs)
	{
		Erreurs.Append(Prive::Tout().Erreurs);
		TSet<TPair<FName, int32>> Places;
		TSet<FName> Servis;
		for (const FCompetence& C : Toutes())
		{
			const auto Dire = [&](const FString& T) { Erreurs.Add(FString::Printf(TEXT("%s : %s"), *C.Nom.ToString(), *T)); };
			if (C.NomAffiche.IsEmpty() || C.Numero < 1 || C.Numero > 8) { Dire(TEXT("nom ou numéro faux")); }
			if (Places.Contains({ C.Branche, C.Numero })) { Dire(TEXT("place déjà prise dans la branche")); }
			Places.Add({ C.Branche, C.Numero });
			if (C.bPret && C.Bonus.IsEmpty()) { Dire(TEXT("prête, sans effet")); }
			TArray<float> Sommes;
			Sommes.SetNumZeroed(C.RangMax());
			for (const FBonus& B : C.Bonus)
			{
				const FEffet* E = Effet(B.Effet);
				if (!E) { Dire(FString::Printf(TEXT("effet %s inconnu"), *B.Effet.ToString())); continue; }
				Servis.Add(B.Effet);
				if (B.Valeurs.Num() != C.RangMax()) { Dire(TEXT("une valeur par rang")); continue; }
				if (B.Valeurs.Last() > E->Plafond + 0.001f) { Dire(FString::Printf(TEXT("%s dépasse son plafond"), *B.Effet.ToString())); }
				for (int32 I = 0; I < B.Valeurs.Num(); ++I)
				{
					Sommes[I] += B.Valeurs[I];
					if (I > 0 && B.Valeurs[I] < B.Valeurs[I - 1]) { Dire(TEXT("un rang rend moins fort")); }
				}
			}
			for (int32 I = 0; C.bPret && I < Sommes.Num(); ++I)
			{
				if (Sommes[I] <= (I > 0 ? Sommes[I - 1] : 0.f)) { Dire(FString::Printf(TEXT("le rang %d ne donne rien"), I + 1)); }
			}
		}
		for (const FEffet& E : Effets())
		{
			if (E.Plafond <= 0.f || !E.Texte.Contains(TEXT("{v}"))) { Erreurs.Add(E.Nom.ToString() + TEXT(" : plafond ou phrase manquante")); }
		}
		return Erreurs.IsEmpty();
	}

	// ======================================================================================================== les effets

	float Bonus(const AActor* Qui, FName Nom)
	{
		const APlayerState* J = Prive::EtatDe(Qui);
		if (!J) { return 0.f; }
		const UHotPointSalon* S = J->FindComponentByClass<UHotPointSalon>();
		const bool bPolice = S && S->EstPolicier();
		const UHotPointCompetences* C = J->FindComponentByClass<UHotPointCompetences>();
		const UHotPointPlanque* P = J->FindComponentByClass<UHotPointPlanque>();
		const float Total = (C ? C->Valeur(Nom, bPolice) : 0.f) + (P ? P->Valeur(Nom, bPolice) : 0.f);
		if (Total <= 0.f) { return 0.f; }
		const FEffet* E = Effet(Nom);
		return E ? FMath::Min(Total, E->Plafond) : 0.f;
	}

	float Reduire(const AActor* Qui, FName Nom, float Valeur) { return Valeur * (1.f - Bonus(Qui, Nom) / 100.f); }
	float Augmenter(const AActor* Qui, FName Nom, float Valeur) { return Valeur * (1.f + Bonus(Qui, Nom) / 100.f); }

	float Meilleur(const UObject* Contexte, FName Nom)
	{
		const UWorld* W = Contexte ? Contexte->GetWorld() : nullptr;
		const AGameStateBase* G = W ? W->GetGameState() : nullptr;
		float Mieux = 0.f;
		for (const APlayerState* J : G ? G->PlayerArray : TArray<TObjectPtr<APlayerState>>())
		{
			const AHotPointEtatJoueur* E = Cast<AHotPointEtatJoueur>(J);
			if (E && E->GetEquipe() == EHotPointEquipe::Police && Prive::Corps(E)) { Mieux = FMath::Max(Mieux, Bonus(E, Nom)); }
		}
		return Mieux;
	}

	float Aura(const AActor* Qui, FName Nom, bool bLuiAussi)
	{
		const APlayerState* Moi = Prive::EtatDe(Qui);
		const APawn* Ici = Prive::Corps(Moi);
		const UWorld* W = Ici ? Ici->GetWorld() : nullptr;
		const AGameStateBase* G = W ? W->GetGameState() : nullptr;
		const AHotPointEtatJoueur* E = Cast<AHotPointEtatJoueur>(Moi);
		if (!G || !E) { return 0.f; }
		// les policiers sont une seule équipe ; un voleur ne profite que de son groupe
		const UHotPointExtractionPartie* X = UHotPointExtractionPartie::Get(W);
		const int32 Groupe = X ? X->GroupeDe(Moi) : 0;
		const double Max2 = FMath::Square(100.0 * Reglage(TEXT("equipe_portee_m"), 15.f));
		float Mieux = 0.f;
		for (const APlayerState* J : G->PlayerArray)
		{
			const AHotPointEtatJoueur* A = Cast<AHotPointEtatJoueur>(J);
			const APawn* La = Prive::Corps(J);
			if (!A || !La || (J == Moi && !bLuiAussi) || A->GetEquipe() != E->GetEquipe()) { continue; }
			if (J != Moi && E->GetEquipe() == EHotPointEquipe::Bandit && (Groupe <= 0 || X->GroupeDe(J) != Groupe)) { continue; }
			if (FVector::DistSquared(La->GetActorLocation(), Ici->GetActorLocation()) > Max2 || HotPointActeur::Neutralise(La)) { continue; }
			Mieux = FMath::Max(Mieux, Bonus(J, Nom));
		}
		return Mieux;
	}

	float DureeCrochetage(const AActor* Qui, float DureeS)
	{
		const float Plancher = FMath::Min(DureeS, Reglage(TEXT("crochetage_min_s"), 3.f));
		return FMath::Max(Plancher, DureeS * (1.f - Bonus(Qui, TEXT("CROCHETAGE")) / 100.f) * (1.f - Aura(Qui, TEXT("CHEF_BANDE")) / 100.f));
	}

	float DureeMenottes(const AActor* Policier, const AActor* Cible, float DureeS)
	{
		float Moins = Bonus(Policier, TEXT("MENOTTES")) + Aura(Policier, TEXT("CHEF_EQUIPE"), false);
		if (const float Etau = Bonus(Policier, TEXT("ETAU")); Etau > 0.f && Cible)
		{
			// les agents IA ne comptent pas : l'étau se fait entre joueurs
			const AGameStateBase* G = Cible->GetWorld()->GetGameState();
			int32 Nombre = 0;
			for (const APlayerState* J : G ? G->PlayerArray : TArray<TObjectPtr<APlayerState>>())
			{
				const AHotPointEtatJoueur* E = Cast<AHotPointEtatJoueur>(J);
				const APawn* P = Prive::Corps(J);
				Nombre += E && P && E->GetEquipe() == EHotPointEquipe::Police && !HotPointActeur::Neutralise(P)
					&& FVector::Dist(P->GetActorLocation(), Cible->GetActorLocation()) <= 100.f * Reglage(TEXT("etau_portee_m"), 30.f) ? 1 : 0;
			}
			if (Nombre >= FMath::RoundToInt(Reglage(TEXT("etau_policiers"), 2.f))) { Moins += Etau; }
		}
		return FMath::Max(FMath::Min(DureeS, Reglage(TEXT("menottes_min_s"), 2.f)), DureeS - Moins);
	}

	float DureeReleve(const AActor* Sauveur, float DureeS)
	{
		return Reduire(Sauveur, TEXT("RELEVER"), DureeS) * (Aura(Sauveur, TEXT("CHEF_EQUIPE"), false) > 0.f ? 0.9f : 1.f);
	}

	float XpEquipePct(const APlayerState* Joueur)
	{
		const UWorld* W = Joueur ? Joueur->GetWorld() : nullptr;
		const UHotPointExtractionPartie* X = W ? UHotPointExtractionPartie::Get(W) : nullptr;
		const int32 Groupe = X ? X->GroupeDe(Joueur) : 0;
		const AGameStateBase* G = W ? W->GetGameState() : nullptr;
		if (!G || Groupe <= 0) { return 0.f; }
		TSet<FName> Roles;
		bool bChef = false;
		for (const APlayerState* J : G->PlayerArray)
		{
			if (!J || X->GroupeDe(J) != Groupe) { continue; }
			bChef |= J != Joueur && Bonus(J, TEXT("CHEF_BANDE")) > 0.f;
			const UHotPointCompetences* C = J->FindComponentByClass<UHotPointCompetences>();
			if (const FName R = C ? C->Role(false) : NAME_None; !R.IsNone()) { Roles.Add(R); }
		}
		return (Roles.Num() >= FMath::RoundToInt(Reglage(TEXT("equipe_roles"), 3.f)) ? Bonus(Joueur, TEXT("XP_EQUIPE")) : 0.f) + (bChef ? 10.f : 0.f);
	}

	int32 Prix(const AActor* Qui, int32 Prix) { return Prix <= 0 ? Prix : FMath::Max(1, FMath::RoundToInt(Reduire(Qui, TEXT("PRIX"), static_cast<float>(Prix)))); }
}

// ============================================================================================================ le composant

UHotPointCompetences::UHotPointCompetences()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UHotPointCompetences::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(UHotPointCompetences, Rangs, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointCompetences, ReprisesVoleur, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointCompetences, ReprisesPolice, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointCompetences, Message, COND_OwnerOnly);
}

UHotPointCompetences* UHotPointCompetences::De(const AActor* Acteur)
{
	const UHotPointSalon* S = UHotPointSalon::De(Acteur);
	return S ? S->GetOwner()->FindComponentByClass<UHotPointCompetences>() : nullptr;
}

int32 UHotPointCompetences::Rang(FName Competence) const
{
	const FHotPointRangCompetence* R = Rangs.FindByPredicate([Competence](const FHotPointRangCompetence& X) { return X.Competence == Competence; });
	return R ? R->Rang : 0;
}

int32 UHotPointCompetences::PointsGagnes(bool bPolice) const
{
	const UHotPointSalon* S = GetOwner() ? GetOwner()->FindComponentByClass<UHotPointSalon>() : nullptr;
	const UHotPointCarriere* C = GetOwner() ? GetOwner()->FindComponentByClass<UHotPointCarriere>() : nullptr;
	if (!S) { return 0; }
	const int32 Max = FMath::RoundToInt(HotPointProgression::Reglage(TEXT("niveau_max"), 30.f));
	const int32 Niveau = FMath::Clamp(S->GetNiveau(bPolice), 1, Max);
	const int32 Paliers = S->GetNiveau(bPolice) >= Max ? HotPointProgression::PaliersReputation(S->GetXp(bPolice)) : 0;
	return (Niveau - 1) * FMath::RoundToInt(HotPointProgression::Reglage(TEXT("points_par_niveau"), 3.f))
		+ Paliers * FMath::RoundToInt(HotPointCompetences::Reglage(TEXT("points_legende"), 2.f)) + (C ? C->PointsCompetence(bPolice) : 0);
}

int32 UHotPointCompetences::PointsDansBranche(FName Branche) const
{
	int32 Total = 0;
	for (const FHotPointRangCompetence& R : Rangs)
	{
		const HotPointCompetences::FCompetence* C = HotPointCompetences::Trouver(R.Competence);
		for (int32 I = 1; C && C->Branche == Branche && I <= R.Rang; ++I) { Total += HotPointCompetences::Cout(*C, I); }
	}
	return Total;
}

int32 UHotPointCompetences::PointsMis(bool bPolice) const
{
	int32 Total = 0;
	for (const HotPointCompetences::FBranche& B : HotPointCompetences::Branches()) { Total += B.bPolice == bPolice ? PointsDansBranche(B.Nom) : 0; }
	return Total;
}

void UHotPointCompetences::Calculer()
{
	Totaux[0].Reset();
	Totaux[1].Reset();
	for (const FHotPointRangCompetence& R : Rangs)
	{
		const HotPointCompetences::FCompetence* C = HotPointCompetences::Trouver(R.Competence);
		if (!C || !C->bPret || R.Rang < 1) { continue; }
		for (const HotPointCompetences::FBonus& B : C->Bonus)
		{
			if (B.Valeurs.IsEmpty()) { continue; }
			Totaux[C->bPolice ? 1 : 0].FindOrAdd(B.Effet) += B.Valeurs[FMath::Clamp<int32>(R.Rang, 1, B.Valeurs.Num()) - 1];
		}
	}
}

float UHotPointCompetences::Valeur(FName Effet, bool bPolice) const { return Totaux[bPolice ? 1 : 0].FindRef(Effet); }

FName UHotPointCompetences::Role(bool bPolice) const
{
	const int32 Seuil = FMath::RoundToInt(HotPointCompetences::Reglage(TEXT("role_rang"), 3.f)), Nombre = FMath::RoundToInt(HotPointCompetences::Reglage(TEXT("role_nombre"), 3.f));
	FName Mieux;
	int32 Points = 0;
	for (const HotPointCompetences::FBranche& B : HotPointCompetences::Branches())
	{
		if (B.bPolice != bPolice) { continue; }
		int32 N = 0;
		for (const FHotPointRangCompetence& R : Rangs)
		{
			const HotPointCompetences::FCompetence* C = HotPointCompetences::Trouver(R.Competence);
			N += C && C->Branche == B.Nom && R.Rang >= Seuil ? 1 : 0;
		}
		if (const int32 P = PointsDansBranche(B.Nom); N >= Nombre && P > Points) { Mieux = B.Nom; Points = P; }
	}
	return Mieux;
}

bool UHotPointCompetences::PeutApprendre(FName Competence, FString* Raison) const
{
	const HotPointCompetences::FCompetence* C = HotPointCompetences::Trouver(Competence);
	FString R;
	if (!C || !C->bPret) { R = TEXT("cette compétence n'est pas encore dans le jeu"); }
	else
	{
		const int32 Ici = Rang(Competence), Dedans = PointsDansBranche(C->Branche), Porte = HotPointCompetences::Porte(*C);
		if (Ici >= C->RangMax()) { R = TEXT("déjà au maximum"); }
		else if (Dedans < Porte)
		{
			const HotPointCompetences::FBranche* B = HotPointCompetences::Branche(C->Branche);
			R = FString::Printf(TEXT("mets encore %d point%s dans %s"), Porte - Dedans, Porte - Dedans > 1 ? TEXT("s") : TEXT(""), B ? *B->NomAffiche : TEXT("la branche"));
		}
		else if (const int32 Manque = HotPointCompetences::Cout(*C, Ici + 1) - PointsLibres(C->bPolice); Manque > 0)
		{
			R = FString::Printf(TEXT("il te manque %d point%s"), Manque, Manque > 1 ? TEXT("s") : TEXT(""));
		}
	}
	if (Raison) { *Raison = R; }
	return R.IsEmpty();
}

int32 UHotPointCompetences::PrixReprise(bool bPolice) const
{
	const UHotPointSalon* S = GetOwner() ? GetOwner()->FindComponentByClass<UHotPointSalon>() : nullptr;
	if (!S || (bPolice ? ReprisesPolice : ReprisesVoleur) < FMath::RoundToInt(HotPointCompetences::Reglage(TEXT("reprise_gratuites"), 1.f))) { return 0; }
	return FMath::RoundToInt(FMath::Min(HotPointCompetences::Reglage(TEXT("reprise_cout_max"), 600.f), HotPointCompetences::Reglage(TEXT("reprise_cout_base"), 200.f) * S->GetNiveau(bPolice) / 10.f));
}

bool UHotPointCompetences::Repondre(bool bBon, const FString& Texte, FString* Raison)
{
	Message = Texte;
	if (Raison) { *Raison = Texte; }
	if (!bBon) { UE_LOG(LogHotPoint, Log, TEXT("Compétences : refus pour %s : %s"), *GetNameSafe(GetOwner()), *Texte); }
	return bBon;
}

bool UHotPointCompetences::Refusee(const UActorComponent& C, double& Fenetre, int32& Nombre)
{
	const double T = FPlatformTime::Seconds();
	if (T - Fenetre > 1.0) { Fenetre = T; Nombre = 0; }
	const UHotPointCarriere* Car = C.GetOwner() ? C.GetOwner()->FindComponentByClass<UHotPointCarriere>() : nullptr;
	return ++Nombre > 15 || (Car && Car->EnPleinePartie());
}

void UHotPointCompetences::DemanderApprendre(FName Competence) { if (GetOwner() && GetOwner()->HasAuthority()) { ServeurApprendre(Competence); } else { RpcApprendre(Competence); } }
void UHotPointCompetences::DemanderReprendre(bool bPolice) { if (GetOwner() && GetOwner()->HasAuthority()) { ServeurReprendre(bPolice); } else { RpcReprendre(bPolice); } }
void UHotPointCompetences::RpcApprendre_Implementation(FName Competence) { if (!Refusee(*this, FenetreS, Demandes)) { ServeurApprendre(Competence); } }
void UHotPointCompetences::RpcReprendre_Implementation(bool bPolice) { if (!Refusee(*this, FenetreS, Demandes)) { ServeurReprendre(bPolice); } }

bool UHotPointCompetences::ServeurApprendre(FName Competence, FString* Raison)
{
	UHotPointSalon* S = GetOwner() ? GetOwner()->FindComponentByClass<UHotPointSalon>() : nullptr;
	const UHotPointCarriere* Car = S ? GetOwner()->FindComponentByClass<UHotPointCarriere>() : nullptr;
	if (!S || !GetOwner()->HasAuthority()) { return false; }
	if (Car && Car->EnPleinePartie()) { return Repondre(false, TEXT("au salon seulement, pas en pleine partie"), Raison); }
	FString R;
	if (!PeutApprendre(Competence, &R)) { return Repondre(false, R, Raison); }
	FHotPointRangCompetence* Mien = Rangs.FindByPredicate([Competence](const FHotPointRangCompetence& X) { return X.Competence == Competence; });
	if (!Mien)
	{
		Mien = &Rangs.AddDefaulted_GetRef();
		Mien->Competence = Competence;
	}
	++Mien->Rang;
	const HotPointCompetences::FCompetence* C = HotPointCompetences::Trouver(Competence);
	UE_LOG(LogHotPoint, Display, TEXT("Compétences : %s prend %s rang %d"), *S->CaseSauvegarde(), *Competence.ToString(), Mien->Rang);
	Repondre(true, C->Maitrise() ? FString::Printf(TEXT("maîtrise : %s"), *C->NomAffiche) : FString::Printf(TEXT("%s : rang %d"), *C->NomAffiche, Mien->Rang), Raison);
	Calculer();
	S->ServeurSauver();
	return true;
}

void UHotPointCompetences::Oublier(bool bPolice)
{
	Rangs.RemoveAll([bPolice](const FHotPointRangCompetence& R)
	{
		const HotPointCompetences::FCompetence* C = HotPointCompetences::Trouver(R.Competence);
		return !C || C->bPolice == bPolice;
	});
	Calculer();
}

bool UHotPointCompetences::ServeurReprendre(bool bPolice, FString* Raison)
{
	UHotPointSalon* S = GetOwner() ? GetOwner()->FindComponentByClass<UHotPointSalon>() : nullptr;
	const UHotPointCarriere* Car = S ? GetOwner()->FindComponentByClass<UHotPointCarriere>() : nullptr;
	if (!S || !GetOwner()->HasAuthority()) { return false; }
	if (Car && Car->EnPleinePartie()) { return Repondre(false, TEXT("au salon seulement, pas en pleine partie"), Raison); }
	if (PointsMis(bPolice) <= 0) { return Repondre(false, TEXT("aucun point à reprendre"), Raison); }
	const int32 Prix = PrixReprise(bPolice);
	if (S->GetArgentPropre() < Prix) { return Repondre(false, FString::Printf(TEXT("il faut %d $ propres"), Prix), Raison); }
	Oublier(bPolice);
	++(bPolice ? ReprisesPolice : ReprisesVoleur);
	Repondre(true, TEXT("tous tes points sont revenus"), Raison);
	if (Prix > 0) { S->ServeurDonnerArgent(0, -Prix); }
	S->ServeurSauver();
	return true;
}

void UHotPointCompetences::ServeurOublierVoleur() { if (GetOwner() && GetOwner()->HasAuthority()) { Oublier(false); } }

void UHotPointCompetences::ServeurProfilNeuf()
{
	Rangs.Reset();
	ReprisesVoleur = ReprisesPolice = 0;
	Message.Reset();
	ProfileurA = -1e9;
	Calculer();
}

void UHotPointCompetences::ServeurVerifierPoints()
{
	for (const bool bPolice : { false, true })
	{
		if (PointsMis(bPolice) <= PointsGagnes(bPolice)) { continue; }
		UE_LOG(LogHotPoint, Display, TEXT("Compétences : %s, plus de points mis que gagnés : rendus"), *GetNameSafe(GetOwner()));
		Oublier(bPolice);
	}
}

void UHotPointCompetences::Load_Implementation()
{
	// un rang d'une compétence disparue ou trop haut sort du profil
	Rangs.RemoveAll([](const FHotPointRangCompetence& R) { return !HotPointCompetences::Trouver(R.Competence) || R.Rang < 1; });
	for (FHotPointRangCompetence& R : Rangs) { R.Rang = static_cast<uint8>(FMath::Min<int32>(R.Rang, HotPointCompetences::Trouver(R.Competence)->RangMax())); }
	Calculer();
}

bool UHotPointCompetences::ServeurPrendreProfileur(double Maintenant)
{
	if (HotPointCompetences::Bonus(GetOwner(), TEXT("PROFILEUR")) <= 0.f || Maintenant - ProfileurA < HotPointCompetences::Reglage(TEXT("profileur_reprise_s"), 1200.f)) { return false; }
	ProfileurA = Maintenant;
	return true;
}
