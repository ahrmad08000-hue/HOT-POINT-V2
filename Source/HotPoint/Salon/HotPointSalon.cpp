// Le salon d'un joueur : voir HotPointSalon.h

#include "Salon/HotPointSalon.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerState.h"
#include "Salon/HotPointLobby.h"
#include "Carriere/HotPointCarriere.h"
#include "Competences/HotPointCompetences.h"
#include "Planque/HotPointPlanque.h"
#include "Carriere/HotPointCarriereTables.h"
#include "Progression/HotPointProgression.h"
#include "HotPoint.h"
#include "Vehicles/Habillage/HotPointFinitions.h"
#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointEvenements.h"
#include "Data/HotPointTablesJeu.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Equipement/HotPointArmure.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Containers/Ticker.h"
#include "Kismet/GameplayStatics.h"
#include "NarrativeSave.h"
#include "Net/UnrealNetwork.h"
#include "Munitions/HotPointMunitionsJoueur.h"
#include "Partie/HotPointReapparitionPartie.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointDeconnexionPartie.h"
#include "Partie/HotPointExtractionPartie.h"
#include "Partie/HotPointViesPartie.h"
#include "Engine/TargetPoint.h"
#include "GameFramework/Character.h"
#include "Algo/RandomShuffle.h"
#include "Partie/HotPointPartieEtat.h"
#include "Player/HotPointPersonnage.h"
#include "Police/HotPointCommissariat.h"
#include "Police/HotPointForces.h"
#include "Sac/HotPointSac.h"
#include "Salon/HotPointBoutique.h"
#include "Subsystems/NarrativeSaveSubsystem.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Weapons/HotPointArmeAuSol.h"
#include "Weapons/HotPointArmes.h"

// ============================================================================================================
// Le composant
// ============================================================================================================

UHotPointSalon::UHotPointSalon()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UHotPointSalon::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(UHotPointSalon, NiveauVoleur, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointSalon, NiveauPolice, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointSalon, ArgentSale, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointSalon, ArgentPropre, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointSalon, XpVoleur, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointSalon, XpPolice, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointSalon, Reserve, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointSalon, Choix, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointSalon, Montages, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointSalon, ClesGarage, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointSalon, bDepartDemande, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointSalon, Message, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointSalon, ChoixRetour, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointSalon, bChoixRetour, COND_OwnerOnly);
}

UHotPointSalon* UHotPointSalon::De(const AActor* Acteur)
{
	if (!Acteur)
	{
		return nullptr;
	}
	if (const APlayerState* Etat = Cast<APlayerState>(Acteur))
	{
		return Etat->FindComponentByClass<UHotPointSalon>();
	}
	if (const AController* Controleur = Cast<AController>(Acteur))
	{
		return Controleur->PlayerState ? Controleur->PlayerState->FindComponentByClass<UHotPointSalon>() : nullptr;
	}
	if (const AHotPointVoiture* Voiture = Cast<AHotPointVoiture>(Acteur))
	{
		if (const AController* Conducteur = Voiture->GetController())
		{
			return De(Conducteur);
		}
		return De(Voiture->GetConducteur());
	}
	if (const APawn* Pion = Cast<APawn>(Acteur))
	{
		if (const APlayerState* Etat = Pion->GetPlayerState())
		{
			return Etat->FindComponentByClass<UHotPointSalon>();
		}
	}
	return nullptr;
}

bool UHotPointSalon::EstPolicier() const
{
	const AHotPointEtatJoueur* Etat = Cast<AHotPointEtatJoueur>(GetOwner());
	return Etat && Etat->GetEquipe() == EHotPointEquipe::Police;
}

int32 UHotPointSalon::Possede(FName Article) const
{
	if (const FHotPointArticle* A = HotPointBoutique::Trouver(Article))
	{
		if (A->bKit)
		{
			return 1;
		}
		if (UHotPointLobby::EstPretee(*A) && A->PourCamp(EstPolicier()))
		{
			const FHotPointStock* Mien = Reserve.FindByPredicate([Article](const FHotPointStock& S) { return S.Article == Article; });
			return FMath::Max(1, Mien ? Mien->Quantite : 0);
		}
	}
	for (const FHotPointStock& S : Reserve)
	{
		if (S.Article == Article)
		{
			return S.Quantite;
		}
	}
	return 0;
}

bool UHotPointSalon::EstAbimee(FName Article) const
{
	for (const FHotPointStock& S : Reserve)
	{
		if (S.Article == Article)
		{
			return S.bAbimee;
		}
	}
	return false;
}

int32 UHotPointSalon::Plafond() const
{
	return HotPointBoutique::Plafond(GetNiveau(EstPolicier()));
}

int32 UHotPointSalon::ValeurChoix(const FHotPointChoixSalon& Quoi) const
{
	int64 Total = 0;
	auto Compte = [](FName Nom) -> int32
	{
		const FHotPointArticle* A = HotPointBoutique::Trouver(Nom);
		return (A && !A->bKit && !UHotPointLobby::EstPretee(*A)) ? A->Valeur : 0; // une arme prêtée ne compte pas dans la valeur emportée
	};
	Total += Compte(Quoi.Arme);
	Total += Compte(Quoi.Gilet);
	Total += static_cast<int64>(Compte(TEXT("PLAQUE_RENFORCEE"))) * FMath::Max(0, Quoi.Plaques);
	for (const FHotPointStock& O : Quoi.Objets)
	{
		Total += static_cast<int64>(Compte(O.Article)) * FMath::Max(0, O.Quantite);
	}
	// T16 : les accessoires montés sur les armes emportées comptent aussi : on les perd avec elles
	const FHotPointArticle* Choisie = HotPointBoutique::Trouver(Quoi.Arme);
	TArray<FName> Armes = { HotPointTablesJeu::NomPistolet() };
	if (Choisie) { Armes.AddUnique(Choisie->Objet); }
	for (const FName Arme : Armes)
	{
		for (const FName Mod : ModsDe(Arme))
		{
			Total += Compte(Mod);
		}
	}
	return static_cast<int32>(FMath::Min<int64>(Total, MAX_int32));
}

void UHotPointSalon::Ajouter(FName Article, int32 Quantite)
{
	for (FHotPointStock& S : Reserve)
	{
		if (S.Article == Article)
		{
			S.Quantite += Quantite;
			return;
		}
	}
	FHotPointStock& S = Reserve.AddDefaulted_GetRef();
	S.Article = Article;
	S.Quantite = Quantite;
}

bool UHotPointSalon::Retirer(FName Article, int32 Quantite)
{
	const FHotPointArticle* A = HotPointBoutique::Trouver(Article);
	if (A && A->bKit)
	{
		return true;
	}
	for (int32 I = 0; I < Reserve.Num(); ++I)
	{
		if (Reserve[I].Article == Article && Reserve[I].Quantite >= Quantite)
		{
			Reserve[I].Quantite -= Quantite;
			if (Reserve[I].Quantite <= 0)
			{
				Reserve.RemoveAt(I);
			}
			return true;
		}
	}
	return false;
}

void UHotPointSalon::Repondre(bool bReussi, const FString& Texte, FString* Raison)
{
	Message = Texte;
	if (Raison)
	{
		*Raison = Texte;
	}
	if (!bReussi)
	{
		UE_LOG(LogHotPoint, Log, TEXT("Salon : refus pour %s : %s"), *CaseSauvegarde(), *Texte);
	}
}

int32 UHotPointSalon::PrixPour(const FHotPointArticle& Article) const
{
	return HotPointCompetences::Prix(GetOwner(), Article.Categorie == EHotPointCategorieArticle::Voiture ? HotPointEconomie::PrixVoiture(Article.Prix) : Article.Prix);
}

// ---- Demandes ----

void UHotPointSalon::DemanderAchat(FName Article)
{
	if (GetOwner() && GetOwner()->HasAuthority()) { ServeurAcheter(Article); } else { RpcAcheter(Article); }
}

void UHotPointSalon::DemanderChoix(const FHotPointChoixSalon& NouveauChoix)
{
	if (GetOwner() && GetOwner()->HasAuthority()) { ServeurChoisir(NouveauChoix); } else { RpcChoisir(NouveauChoix); }
}

void UHotPointSalon::DemanderRemiseEnEtat(FName Article)
{
	if (GetOwner() && GetOwner()->HasAuthority()) { ServeurRemettreEnEtat(Article); } else { RpcRemettreEnEtat(Article); }
}

void UHotPointSalon::DemanderLancer()
{
	if (GetOwner() && GetOwner()->HasAuthority()) { ServeurLancer(); } else { RpcLancer(); }
}

bool UHotPointSalon::RefuserDemande()
{
	const double T = FPlatformTime::Seconds();
	if (T - FenetreDemandesS > 1.0) { FenetreDemandesS = T; DemandesDansFenetre = 0; }
	if (++DemandesDansFenetre > 15) { return true; } // chaque demande acceptée écrit le profil sur le disque du serveur
	const APlayerState* Etat = Cast<APlayerState>(GetOwner());
	const AController* Qui = Etat ? Etat->GetOwningController() : nullptr;
	if (Qui && UHotPointLobby::Actif(GetWorld()) && !UHotPointLobby::Retient(Qui))
	{
		Repondre(false, TEXT("au salon seulement, pas en ville"), nullptr);
		return true;
	}
	return false;
}

void UHotPointSalon::RpcAcheter_Implementation(FName Article) { if (!RefuserDemande()) { ServeurAcheter(Article); } }
void UHotPointSalon::RpcChoisir_Implementation(const FHotPointChoixSalon& NouveauChoix) { if (!RefuserDemande()) { ServeurChoisir(NouveauChoix); } }
void UHotPointSalon::RpcRemettreEnEtat_Implementation(FName Article) { if (!RefuserDemande()) { ServeurRemettreEnEtat(Article); } }
void UHotPointSalon::RpcLancer_Implementation() { if (!RefuserDemande()) { ServeurLancer(); } }

// ---- Serveur ----

bool UHotPointSalon::ServeurAcheter(FName Article, FString* Raison, bool bExpress, bool bGuichet)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return false;
	}
	const FHotPointArticle* A = HotPointBoutique::Trouver(Article);
	const bool bPolice = EstPolicier();
	if (!A)
	{
		Repondre(false, TEXT("article inconnu"), Raison);
		return false;
	}
	if (!A->PourCamp(bPolice))
	{
		Repondre(false, TEXT("pas pour ton camp"), Raison);
		return false;
	}
	if (A->bKit)
	{
		Repondre(false, TEXT("déjà dans ton kit de base"), Raison);
		return false;
	}
	if (const int32 Requis = A->NiveauPour(bPolice); GetNiveau(bPolice) < Requis)
	{
		const FString Grade = bPolice ? HotPointCarriereTables::NomGrade(HotPointCarriereTables::NumeroGrade(Requis)) : FString();
		Repondre(false, Grade.IsEmpty() ? FString::Printf(TEXT("niveau %d requis"), Requis) : FString::Printf(TEXT("grade %s, niveau %d requis"), *Grade, Requis), Raison);
		return false;
	}
	if (!bGuichet && (A->Categorie == EHotPointCategorieArticle::Voiture || (bPolice && A->Categorie == EHotPointCategorieArticle::Arme)))
	{
		Repondre(false, bPolice ? TEXT("Vente au commissariat uniquement") : TEXT("Vente à la concession du Port uniquement"), Raison);
		return false;
	}
	if (A->Categorie == EHotPointCategorieArticle::Voiture && Possede(Article) > 0)
	{
		Repondre(false, TEXT("déjà dans ton garage"), Raison);
		return false;
	}
	// la police n'a pas d'argent sale : elle paie tout en argent propre (TL1 L1)
	const bool bSale = A->bSale && !bPolice;
	int32& Bourse = bSale ? ArgentSale : ArgentPropre;
	const bool bVoiture = A->Categorie == EHotPointCategorieArticle::Voiture;
	const int32 Prix = Facturer(*A, bExpress);
	if (Bourse < Prix)
	{
		Repondre(false, FString::Printf(TEXT("pas assez d'argent %s (%d $ requis)"), bSale ? TEXT("sale") : TEXT("propre"), Prix), Raison);
		return false;
	}
	Bourse -= Prix;
	Ajouter(Article, 1);
	int32 Attente = 0;
	if (FHotPointStock* S = bVoiture && !bExpress ? Reserve.FindByPredicate([Article](const FHotPointStock& X) { return X.Article == Article; }) : nullptr)
	{
		Attente = FMath::Clamp(FMath::RoundToInt(HotPointEconomie::Regle(TEXT("livraison_parties"), 1.f)), 0, 255);
		S->Attente = static_cast<uint8>(Attente);
	}
	Repondre(true, Attente > 0 ? FString::Printf(TEXT("commandée : %s, livrée après ta prochaine partie"), *A->NomAffiche) : FString::Printf(TEXT("acheté : %s"), *A->NomAffiche), Raison);
	ServeurSauver();
	return true;
}

bool UHotPointSalon::Verifier(const FHotPointChoixSalon& NouveauChoix, FString& Pourquoi) const
{
	const bool bPolice = EstPolicier();
	auto Valide = [&](FName Nom, EHotPointCategorieArticle Categorie, int32 Combien, FString& Motif) -> bool
	{
		if (Nom.IsNone() || Combien <= 0)
		{
			return true;
		}
		const FHotPointArticle* A = HotPointBoutique::Trouver(Nom);
		if (!A || A->Categorie != Categorie)
		{
			Motif = FString::Printf(TEXT("%s : article inconnu ici"), *Nom.ToString());
			return false;
		}
		if (!A->PourCamp(bPolice))
		{
			Motif = FString::Printf(TEXT("%s : pas pour ton camp"), *A->NomAffiche);
			return false;
		}
		// T36 : acheté comme voleur (niveau 5), un objet de grade ne se prend pas comme policier sans ce grade ; jugé ici, là où passent
		// tous les choix, donc aussi ceux qu'un joueur enverrait sans le menu
		int32 NiveauGrade = 0;
		const FString Grade = bPolice ? HotPointCarriereTables::NomGrade(HotPointCarriereTables::GradeQuiOuvre(A->Objet), &NiveauGrade) : FString();
		if (bPolice && GetNiveau(true) < NiveauGrade)
		{
			Motif = FString::Printf(TEXT("%s : grade %s, niveau %d requis"), *A->NomAffiche, *Grade, NiveauGrade);
			return false;
		}
		if (Possede(Nom) < Combien)
		{
			Motif = FString::Printf(TEXT("%s : tu n'en as pas assez"), *A->NomAffiche);
			return false;
		}
		if (EstAbimee(Nom))
		{
			Motif = FString::Printf(TEXT("%s : à remettre en état"), *A->NomAffiche);
			return false;
		}
		if (const FHotPointStock* S = EnReserve(Nom); S && S->Attente > 0)
		{
			Motif = FString::Printf(TEXT("%s : pas encore livrée"), *A->NomAffiche);
			return false;
		}
		return true;
	};
	bool bOk = Valide(NouveauChoix.Arme, EHotPointCategorieArticle::Arme, 1, Pourquoi)
		&& Valide(NouveauChoix.Gilet, EHotPointCategorieArticle::Gilet, 1, Pourquoi)
		&& Valide(NouveauChoix.Voiture, EHotPointCategorieArticle::Voiture, 1, Pourquoi);
	if (bOk && NouveauChoix.Plaques > 0)
	{
		FHotPointLigneArmure Plaque;
		const int32 Max = UHotPointArmure::TrouverLigne(TEXT("PLAQUE_RENFORCEE"), Plaque) ? Plaque.Max : 5;
		if (NouveauChoix.Gilet.IsNone() || NouveauChoix.Plaques > Max)
		{
			Pourquoi = FString::Printf(TEXT("plaques renforcées : %d au plus, sur un gilet"), Max);
			bOk = false;
		}
		else
		{
			bOk = Valide(TEXT("PLAQUE_RENFORCEE"), EHotPointCategorieArticle::Plaque, NouveauChoix.Plaques, Pourquoi);
		}
	}
	for (const FHotPointStock& O : NouveauChoix.Objets)
	{
		if (!bOk)
		{
			break;
		}
		const FHotPointArticle* A = HotPointBoutique::Trouver(O.Article);
		const bool bEmportable = A && (A->Categorie == EHotPointCategorieArticle::Munitions || A->Categorie == EHotPointCategorieArticle::Soin
			|| A->Categorie == EHotPointCategorieArticle::Outil || (A->Categorie == EHotPointCategorieArticle::Plaque && A->Nom != TEXT("PLAQUE_RENFORCEE")));
		if (!bEmportable || O.Quantite < 0)
		{
			Pourquoi = FString::Printf(TEXT("%s : ne s'emporte pas ainsi"), *O.Article.ToString());
			bOk = false;
			break;
		}
		// une seule ligne par article : vingt lignes « 1 plaque » passaient avec une seule plaque possédée
		int32 Lignes = 0;
		for (const FHotPointStock& X : NouveauChoix.Objets) { Lignes += X.Article == O.Article ? 1 : 0; }
		if (Lignes > 1)
		{
			Pourquoi = FString::Printf(TEXT("%s : compté deux fois"), *A->NomAffiche);
			bOk = false;
			break;
		}
		bOk = Valide(O.Article, A->Categorie, O.Quantite, Pourquoi);
	}
	if (bOk && !NouveauChoix.PocheSure.IsNone())
	{
		// TL3 : la poche sûre : un soin ou un outil possédé en plus de ceux du sac
		const FHotPointArticle* A = HotPointBoutique::Trouver(NouveauChoix.PocheSure);
		const FHotPointStock* DansLeSac = NouveauChoix.Objets.FindByPredicate([A](const FHotPointStock& S) { return A && S.Article == A->Nom; });
		if (!A || (A->Categorie != EHotPointCategorieArticle::Soin && A->Categorie != EHotPointCategorieArticle::Outil))
		{
			Pourquoi = TEXT("poche sûre : un soin ou un outil seulement");
			bOk = false;
		}
		else
		{
			bOk = Valide(A->Nom, A->Categorie, 1 + (DansLeSac ? DansLeSac->Quantite : 0), Pourquoi);
		}
	}
	if (bOk)
	{
		const int32 Valeur = ValeurChoix(NouveauChoix);
		if (Valeur > Plafond())
		{
			Pourquoi = FString::Printf(TEXT("valeur emportée %d $ au-dessus de ton plafond (%d $)"), Valeur, Plafond());
			bOk = false;
		}
	}
	return bOk;
}

bool UHotPointSalon::ServeurChoisir(const FHotPointChoixSalon& NouveauChoix, FString* Raison)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return false;
	}
	FString Pourquoi;
	const bool bOk = Verifier(NouveauChoix, Pourquoi);
	if (!bOk)
	{
		Repondre(false, Pourquoi, Raison);
		return false;
	}
	Choix = NouveauChoix;
	Repondre(true, TEXT("équipement choisi"), Raison);
	ServeurSauver();
	return true;
}

bool UHotPointSalon::ServeurRemettreEnEtat(FName Article, FString* Raison)
{
	const FHotPointArticle* A = HotPointBoutique::Trouver(Article);
	if (!GetOwner() || !GetOwner()->HasAuthority() || !A || A->Categorie != EHotPointCategorieArticle::Voiture || !EstAbimee(Article))
	{
		Repondre(false, TEXT("rien à remettre en état"), Raison);
		return false;
	}
	const int32 Cout = PrixReparation(Article);
	if (ArgentPropre < Cout)
	{
		Repondre(false, FString::Printf(TEXT("remise en état : %d $ d'argent propre requis"), Cout), Raison);
		return false;
	}
	ArgentPropre -= Cout;
	for (FHotPointStock& S : Reserve)
	{
		if (S.Article == Article)
		{
			S.bAbimee = S.bCouverte = false;
			S.Etat = EHotPointEtatGarage::Bonne;
		}
	}
	Repondre(true, FString::Printf(TEXT("remise en état : %s (%d $)"), *A->NomAffiche, Cout), Raison);
	ServeurSauver();
	return true;
}

bool UHotPointSalon::ServeurLancer(FString* Raison)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return false;
	}
	// la réserve a pu changer depuis le choix : on revérifie tout
	const FHotPointChoixSalon Copie = Choix;
	if (!ServeurChoisir(Copie, Raison))
	{
		return false;
	}
	bDepartDemande = true;
	bApplique = false;
	const APlayerState* Etat = Cast<APlayerState>(GetOwner());
	PionAuLancer = Etat ? Etat->GetPawn() : nullptr;
	Repondre(true, TEXT("prêt : en route"), Raison);
	ServeurSauver();
	return true;
}

void UHotPointSalon::DonnerArme(APawn* Personnage, FName Arme)
{
	UHotPointArmes* Armes = UHotPointArmes::De(Personnage);
	if (!Armes || Arme.IsNone() || Armes->Porte(Arme))
	{
		return;
	}
	// L4 : l'arme choisie remplace le pistolet du kit dans l'emplacement 2 ; le couteau reste l'arme de repos.
	// En attendant UHotPointArmes::ServeurEquiperDepart (demandé à S8) : le pistolet en main, l'échange, le pistolet tombé est retiré.
	UWorld* Monde = Personnage->GetWorld();
	const FName Pistolet = HotPointTablesJeu::NomPistolet();
	TSet<AHotPointArmeAuSol*> Avant;
	for (TActorIterator<AHotPointArmeAuSol> It(Monde); It; ++It)
	{
		Avant.Add(*It);
	}
	if (Armes->Porte(Pistolet))
	{
		Armes->ServeurChoisirArme(Pistolet);
	}
	Armes->ServeurDonnerArme(Arme, -1, true);
	for (TActorIterator<AHotPointArmeAuSol> It(Monde); It; ++It)
	{
		if (!Avant.Contains(*It) && It->GetArme() == Pistolet && FVector::Dist(It->GetActorLocation(), Personnage->GetActorLocation()) < 600.f)
		{
			It->Destroy();
		}
	}
	Armes->ServeurChoisirArme(HotPointTablesJeu::NomCouteau());
}

namespace
{
	// Une place accessible à pied, plane et libre sous toute la voiture. On privilégie
	// l'avant du joueur pour qu'il voie sa voiture en arrivant.
	/** TL3 : où regarder en arrivant : sa voiture si possible, sinon on tourne ; jamais dos à un mur, où la caméra (2,9 m derrière lui)
	 *  serait collée à sa tête */
	FRotator CapDegage(const UWorld* Monde, const APawn* Pion, const FVector& Pied, double Voulu)
	{
		const FVector Oeil = Pied + FVector(0, 0, 64);
		const FCollisionQueryParams Dos(TEXT("GarageDos"), false, Pion);
		for (const double Tour : { 0., 35., -35., 70., -70., 110., -110., 180. })
		{
			const FRotator Essai(0, Voulu + Tour, 0);
			if (!Monde->SweepTestByChannel(Oeil, Oeil + Essai.RotateVector(FVector(-290, 58, 25)), FQuat::Identity, ECC_Camera, FCollisionShape::MakeSphere(12.f), Dos))
			{
				return Essai;
			}
		}
		return FRotator(0, Voulu, 0);
	}

	bool PlaceGarage(UWorld* Monde, APawn* Pion, const FTransform& Entree, FTransform& Place, bool bRue = false)
	{
		const double Distance = HotPointBoutique::Reglage(TEXT("voiture_distance_m"), 6.f) * 100.;
		const FVector Pied = Entree.GetLocation();
		const FRotator Cap(0, Entree.Rotator().Yaw, 0);
		const FCollisionQueryParams Params(TEXT("SalonVoiture"), false, Pion);
		auto Sol = [&](const FVector& P, FVector& Resultat)
		{
			FHitResult H;
			if (!Monde->LineTraceSingleByChannel(H, P + FVector(0,0,85), P - FVector(0,0,205), ECC_Visibility, Params)
				|| H.ImpactNormal.Z < 0.96 || FMath::Abs(H.ImpactPoint.Z - Pied.Z + 95.) > 72.) return false;
			Resultat = H.ImpactPoint;
			return true;
		};
		for (double Rayon : {Distance, Distance + 200., Distance + 400.})
		{
			for (double Angle : {45., 70., 90., 110., 135., 35., -45., -90., 0., 180.})
			{
				if (bRue && (Angle <= 0. || Angle >= 180.)) continue;
				FVector Centre;
				if (!Sol(Pied + FRotator(0, Cap.Yaw + Angle, 0).Vector() * Rayon, Centre)) continue;
				if (Monde->LineTraceTestByChannel(Pied, Centre + FVector(0,0,95), ECC_Visibility, Params)) continue;
				for (double Tour : {0., 90.})
				{
					if (bRue && Tour != 0.) continue;
					const FQuat R = FRotator(0, Cap.Yaw + Tour, 0).Quaternion();
					if (Monde->OverlapBlockingTestByChannel(Centre + FVector(0,0,103), R, ECC_Pawn,
						FCollisionShape::MakeBox(FVector(260,120,76)), Params)) continue;
					bool bLibre = true;
					for (double X : {-160., 160.})
					{
						for (double Y : {-80., 80.})
						{
							FVector Appui;
							if (!Sol(Centre + R.RotateVector(FVector(X,Y,0)), Appui) || FMath::Abs(Appui.Z - Centre.Z) > 24.)
								bLibre = false;
						}
					}
					if (bLibre)
					{
						Place = FTransform(R, Centre + FVector(0,0,60));
						return true;
					}
				}
			}
		}
		return false;
	}
}

const FHotPointArticle* UHotPointSalon::VoiturePourPartir() const
{
	FHotPointChoixSalon Garage;
	Garage.Voiture = Choix.Voiture;
	FString Motif;
	return !Garage.Voiture.IsNone() && Verifier(Garage, Motif) ? HotPointBoutique::Trouver(Garage.Voiture) : HotPointBoutique::VoitureDeDepart(EstPolicier());
}

bool UHotPointSalon::PoserVoiture(APawn* Personnage, const FTransform& Place)
{
	if (!Personnage || !Personnage->HasAuthority() || VoitureDePartie.IsValid()) return false;
	const bool bPolice = EstPolicier();
	const FHotPointArticle* A = VoiturePourPartir();
	if (!A) return false;
	AHotPointVoiture* Voiture = Personnage->GetWorld()->SpawnActorDeferred<AHotPointVoiture>(
		AHotPointVoiture::StaticClass(), Place, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Voiture) return false;
	Voiture->bGaree = false; // personnelle : pas de retour automatique des épaves de rue
	if (bPolice) Voiture->TypeVoiture = TEXT("POLICE");
	Voiture->PreparerModele(A->Objet);
	if (!bPolice) Voiture->ServeurDonnerCles({Personnage->GetPlayerState()});
	Voiture->FinishSpawning(Place);
	if (!Voiture->EstVoitureValide())
	{
		Voiture->Destroy();
		return false;
	}
	// TL3 : sa voiture a toujours la couleur de sa photo au garage (une voiture de rue, elle, est tirée au hasard)
	if (const int32 Peinture = HotPointBoutique::PeintureVoiture(A->Objet); !bPolice && Peinture >= 0 && !Voiture->DefinirHabillage(static_cast<uint8>(Peinture), HotPointFinitions::PrepareeAuGarage(Voiture->GetNomCarrosserie())))
	{
		UE_LOG(LogHotPoint, Error, TEXT("Garage : pas de peinture %d pour %s"), Peinture, *A->Objet.ToString());
	}
	VoitureDePartie = Voiture;
	ArticleVoitureDePartie = A->Nom;
	UE_LOG(LogHotPoint, Display, TEXT("Garage : %s reçoit %s (%s) à %.2f m en %s"), *GetNameSafe(GetOwner()),
		*Voiture->GetNomCarrosserie(), *Voiture->GetNomVoiture(), FVector::Dist2D(Personnage->GetActorLocation(), Place.GetLocation()) / 100.,
		*Place.GetLocation().ToCompactString());
	return true;
}

AHotPointVoiture* UHotPointSalon::GetVoitureDePartie() const
{
	return VoitureDePartie.Get();
}

bool UHotPointSalon::ServeurAppliquer(APawn* Personnage)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || !Personnage || !bDepartDemande || bApplique || Personnage == PionAuLancer.Get())
	{
		return false;
	}
	UHotPointArmes* Armes = UHotPointArmes::De(Personnage);
	const AHotPointPersonnage* Corps = Cast<AHotPointPersonnage>(Personnage);
	// le kit de base doit être là (donné par les armes au début du personnage)
	if (!Corps || !Personnage->GetController() || !Armes || !Armes->Porte(HotPointTablesJeu::NomPistolet()))
	{
		return false;
	}
	FString Raison;
	const FHotPointChoixSalon Copie = Choix;
	const bool bValide = ServeurChoisir(Copie, &Raison);
	bApplique = true;
	bDepartDemande = false;
	if (bValide)
	{
		if (const FHotPointArticle* A = Armes ? HotPointBoutique::Trouver(Choix.Arme) : nullptr)
		{
			DonnerArme(Personnage, A->Objet);
			Retirer(A->Nom, 1);
		}
		if (const FHotPointArticle* A = HotPointBoutique::Trouver(Choix.Gilet))
		{
			UHotPointArmures* Armures = UHotPointArmures::Get(this);
			if (UHotPointArmure* Armure = Armures ? Armures->Assurer(Personnage) : nullptr)
			{
				Armure->bDejaEquipeParServeur = true;
				Armure->ServeurEquiperGilet(A->Objet, Choix.Plaques);
				Retirer(A->Nom, 1);
				Retirer(TEXT("PLAQUE_RENFORCEE"), Choix.Plaques);
			}
		}
		UHotPointSac* Sac = UHotPointSac::De(Personnage);
		for (const FHotPointStock& O : Choix.Objets)
		{
			const FHotPointArticle* A = HotPointBoutique::Trouver(O.Article);
			if (!A || O.Quantite <= 0)
			{
				continue;
			}
			int32 Donnes = 0;
			if (A->Categorie == EHotPointCategorieArticle::Munitions && Armes)
			{
				Armes->ServeurAjouterMunitions(A->Objet, A->Quantite * O.Quantite);
				Donnes = O.Quantite;
			}
			else if (A->Categorie == EHotPointCategorieArticle::Plaque)
			{
				if (UHotPointArmure* Armure = UHotPointArmure::De(Personnage))
				{
					Armure->ServeurAjouterPlaquesRechange(A->Quantite * O.Quantite);
					Donnes = O.Quantite;
				}
			}
			else if (Sac)
			{
				// soins et outils : dans le sac ; ce qui ne tient pas reste dans la réserve
				const int32 PasTenu = Sac->RecevoirObjet(A->Objet, A->Quantite * O.Quantite);
				Donnes = FMath::Clamp(O.Quantite - FMath::DivideAndRoundUp(PasTenu, FMath::Max(1, A->Quantite)), 0, O.Quantite);
			}
			Retirer(A->Nom, Donnes);
		}
	}
	else
	{
		Repondre(false, FString::Printf(TEXT("départ avec le kit de base : %s"), *Raison), nullptr);
	}
	// Dans la ville, le départ est commun au personnage de base et au pack.
	if (!Personnage->GetWorld()->GetMapName().EndsWith(TEXT("L_VilleNeuve")))
	{
		FTransform Place;
		if (PlaceGarage(Personnage->GetWorld(), Personnage, Personnage->GetActorTransform(), Place))
			PoserVoiture(Personnage, Place);
	}
	// ce qui n'est plus possédé sort du choix (le joueur refait son choix au salon)
	FHotPointChoixSalon Reste;
	Reste.Voiture = Choix.Voiture;
	if (Possede(Choix.Arme) > 0) { Reste.Arme = Choix.Arme; }
	if (Possede(Choix.Gilet) > 0) { Reste.Gilet = Choix.Gilet; Reste.Plaques = FMath::Min(Choix.Plaques, Possede(TEXT("PLAQUE_RENFORCEE"))); }
	Choix = Reste;
	ServeurSauver();
	return true;
}

void UHotPointSalon::ServeurRendre(const TArray<FHotPointStock>& Rendus)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}
	for (const FHotPointStock& R : Rendus)
	{
		const FHotPointArticle* A = HotPointBoutique::Trouver(R.Article);
		if (A && !A->bKit && R.Quantite > 0)
		{
			Ajouter(A->Nom, R.Quantite);
		}
	}
	ServeurSauver();
}

void UHotPointSalon::ServeurVoitureAbimee(EHotPointEtatGarage Etat)
{
	const FHotPointArticle* A = HotPointBoutique::Trouver(ArticleVoitureDePartie);
	if (!GetOwner() || !GetOwner()->HasAuthority() || !A || A->bKit || bVoitureFigee || Etat == EHotPointEtatGarage::Bonne)
	{
		return;
	}
	// TL3 : un policier ne perd jamais rien (GD §7.3) : sa voiture reste à lui, la réparation est retenue sur sa solde (T107)
	if (EstPolicier())
	{
		EtatService = FMath::Max(EtatService, Etat);
		return;
	}
	if (HotPointEconomie::EstDebutant(GetNiveau(false)))
	{
		return;
	}
	bool bChange = false;
	for (FHotPointStock& S : Reserve)
	{
		if (S.Article == A->Nom && S.Etat < Etat)
		{
			S.bCouverte = S.bAbimee ? S.bCouverte : S.bAssuree;
			S.bAbimee = true;
			S.Etat = Etat; // le plus grave seulement : on ne paie pas deux fois la même partie
			bChange = true;
		}
	}
	if (bChange) { ServeurSauver(); }
}

void UHotPointSalon::ServeurFinDePartie()
{
	const AHotPointVoiture* Voiture = VoitureDePartie.Get();
	if (Voiture && Voiture->EstMoteurCasse())
	{
		ServeurVoitureAbimee(EHotPointEtatGarage::Detruite);
	}
}

void UHotPointSalon::ServeurDonnerArgent(int32 Sale, int32 Propre)
{
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		ArgentSale = FMath::Max(0, ArgentSale + Sale);
		ArgentPropre = FMath::Max(0, ArgentPropre + Propre);
		ServeurSauver();
	}
}

void UHotPointSalon::ServeurDefinirNiveau(bool bPolice, int32 Niveau, bool bSauver)
{
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		(bPolice ? NiveauPolice : NiveauVoleur) = FMath::Clamp(Niveau, 1, 100);
		if (UHotPointCarriere* C = GetOwner()->FindComponentByClass<UHotPointCarriere>()) { C->ServeurActualiserGrade(); }
		if (bSauver) { ServeurSauver(); }
	}
}

void UHotPointSalon::ServeurRepartirVoleur()
{
	if (!GetOwner() || !GetOwner()->HasAuthority()) { return; }
	NiveauVoleur = FMath::Max(1, FMath::RoundToInt(HotPointBoutique::Reglage(TEXT("niveau_depart"), 1.f)));
	XpVoleur = HotPointProgression::XpPourNiveau(NiveauVoleur);
	ArgentSale = FMath::RoundToInt(HotPointBoutique::Reglage(TEXT("argent_sale_depart"), 0.f));
	ArgentPropre = FMath::RoundToInt(HotPointBoutique::Reglage(TEXT("argent_propre_depart"), 500.f));
	Montages.RemoveAll([](const FHotPointMontage& M) { return !M.bPolice; });
	// sa réserve part aussi : sinon il suffirait de tout acheter avant de repartir
	Reserve.RemoveAll([](const FHotPointStock& R)
	{
		const FHotPointArticle* A = HotPointBoutique::Trouver(R.Article);
		return !A || A->PourCamp(false);
	});
	FHotPointChoixSalon Neuf;
	if (HotPointBoutique::Trouver(TEXT("ARME_FUSIL_PRET"))) { Neuf.Arme = TEXT("ARME_FUSIL_PRET"); }
	(bChoixDePolice ? ChoixAutreCamp : Choix) = Neuf;
	if (!bDernierDepartPolice) { bDernierDepart = false; }
	// T13 : ses compétences aussi (Data/LegendeDepart.csv) ; sa planque reste, elle dort jusqu'à ce qu'il en retrouve le niveau (T15)
	if (UHotPointCompetences* C = GetOwner()->FindComponentByClass<UHotPointCompetences>()) { C->ServeurOublierVoleur(); }
	ServeurSauver();
}

void UHotPointSalon::ServeurEcrireFinDePartie(bool bPolice, int32 Xp, int32 Dollars)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}
	int64& XpCamp = bPolice ? XpPolice : XpVoleur;
	int32& NiveauCamp = bPolice ? NiveauPolice : NiveauVoleur;
	// un profil d'avant l'XP (niveau donné sans XP) part du bas de son niveau : on ne redescend jamais
	XpCamp = FMath::Max<int64>(XpCamp, HotPointProgression::XpPourNiveau(NiveauCamp)) + FMath::Max(0, Xp);
	NiveauCamp = FMath::Clamp(FMath::Max(NiveauCamp, HotPointProgression::Niveau(XpCamp)), 1, 100);
	(bPolice ? ArgentPropre : ArgentSale) += FMath::Max(0, Dollars);
	if (UHotPointCarriere* C = GetOwner()->FindComponentByClass<UHotPointCarriere>()) { C->ServeurActualiserGrade(); }
	UE_LOG(LogHotPoint, Display, TEXT("Profil : %s %s +%d XP (%lld, niveau %d), +%d $ %s"), GetOwner() ? *GetOwner()->GetName() : TEXT("?"),
		bPolice ? TEXT("police") : TEXT("voleur"), Xp, XpCamp, NiveauCamp, Dollars, bPolice ? TEXT("propres") : TEXT("sales"));
	ServeurSauver();
}

void UHotPointSalon::ServeurProfilNeuf()
{
	NiveauVoleur = NiveauPolice = FMath::Max(1, FMath::RoundToInt(HotPointBoutique::Reglage(TEXT("niveau_depart"), 1.f)));
	ArgentSale = FMath::RoundToInt(HotPointBoutique::Reglage(TEXT("argent_sale_depart"), 0.f));
	ArgentPropre = FMath::RoundToInt(HotPointBoutique::Reglage(TEXT("argent_propre_depart"), 500.f));
	XpVoleur = HotPointProgression::XpPourNiveau(NiveauVoleur);
	XpPolice = HotPointProgression::XpPourNiveau(NiveauPolice);
	Reserve.Reset();
	Montages.Reset();
	MontagesSortis.Reset();
	Choix = FHotPointChoixSalon();
	ChoixAutreCamp = FHotPointChoixSalon();
	DernierDepart = FHotPointChoixSalon();
	bDernierDepart = false;
	bChoixDePolice = EstPolicier();
	if (HotPointBoutique::Trouver(TEXT("ARME_FUSIL_PRET")))
	{
		// TL3 : un nouveau joueur part avec le fusil prêté tant que le joueur neuf ne tient que deux armes (fiche TL3 (c))
		Choix.Arme = ChoixAutreCamp.Arme = TEXT("ARME_FUSIL_PRET");
	}
	bDepartDemande = false;
	bApplique = false;
	bProfilLu = true;
	Message.Reset();
	if (UHotPointCarriere* Carriere = GetOwner() ? GetOwner()->FindComponentByClass<UHotPointCarriere>() : nullptr)
	{
		Carriere->ServeurProfilNeuf(); // T12 : même profil, même sauvegarde
	}
	if (UHotPointCompetences* C = GetOwner() ? GetOwner()->FindComponentByClass<UHotPointCompetences>() : nullptr) { C->ServeurProfilNeuf(); }
	if (UHotPointPlanque* C = GetOwner() ? GetOwner()->FindComponentByClass<UHotPointPlanque>() : nullptr) { C->ServeurProfilNeuf(); }
}

// ---- Sauvegarde (Narrative Pro) ----

FString UHotPointSalon::CaseSauvegarde() const
{
	if (!CaseFigee.IsEmpty()) { return CaseFigee; }
	const APlayerState* Etat = Cast<APlayerState>(GetOwner());
	// le nom du joueur, comme la sauvegarde « joueur seul » de Narrative (NarrativeSaveSubsystem.cpp l.308) ; plus tard, l'identifiant Nakama
	FString Id = Etat ? Etat->GetPlayerName() : FString(TEXT("inconnu"));
	for (TCHAR& C : Id)
	{
		if (!FChar::IsAlnum(C))
		{
			C = TEXT('_');
		}
	}
	// un contrôle ou des photos (-ProfilPersonnage=essai…, Tools/joueur/controle.ps1) n'écrivent jamais dans le profil du vrai joueur : sans
	// -StableNullID, le premier Unreal ouvert prend quand même son nom, et son argent était remplacé par celui des essais (20, 26 et 27/12)
	FString Profil;
	const bool bEssai = FParse::Value(FCommandLine::Get(), TEXT("ProfilPersonnage="), Profil) && Profil.StartsWith(TEXT("essai"));
	return FString::Printf(TEXT("HotPointSalon_%s%s"), bEssai ? TEXT("Essai_") : TEXT(""), *Id);
}

void UHotPointSalon::PrepareForSave_Implementation()
{
	VersionProfil = 1;
}

void UHotPointSalon::Load_Implementation()
{
	// un article retiré de la boutique (le fusil prêté, T105) sort des équipements gardés : sinon il refuserait tout le départ
	for (FHotPointChoixSalon* C : { &Choix, &ChoixAutreCamp, &DernierDepart })
	{
		if (!C->Arme.IsNone() && !HotPointBoutique::Trouver(C->Arme)) { C->Arme = NAME_None; }
	}
	bProfilLu = true;
}

bool UHotPointSalon::ServeurSauver()
{
	AActor* Etat = GetOwner();
	UWorld* Monde = GetWorld();
	UNarrativeSaveSubsystem* Sauvegarde = Monde ? Monde->GetSubsystem<UNarrativeSaveSubsystem>() : nullptr;
	if (!Etat || !Etat->HasAuthority() || !Sauvegarde)
	{
		return false;
	}
	FNarrativeActorRecord Enregistrement;
	Sauvegarde->CreateActorRecord(Etat, Enregistrement);
	Enregistrement.Transform = FTransform::Identity;
	UNarrativeSave* Fichier = Cast<UNarrativeSave>(UGameplayStatics::CreateSaveGameObject(UNarrativeSave::StaticClass()));
	if (!Fichier)
	{
		return false;
	}
	Fichier->PlayerData.PlayerStateData = Enregistrement;
	return UGameplayStatics::SaveGameToSlot(Fichier, CaseSauvegarde(), 0);
}

bool UHotPointSalon::ServeurCharger()
{
	AActor* Etat = GetOwner();
	UWorld* Monde = GetWorld();
	UNarrativeSaveSubsystem* Sauvegarde = Monde ? Monde->GetSubsystem<UNarrativeSaveSubsystem>() : nullptr;
	if (!Etat || !Etat->HasAuthority())
	{
		return false;
	}
	CaseFigee.Reset();
	const FString Case = CaseSauvegarde();
	const APlayerState* Joueur = Cast<APlayerState>(Etat);
	if (Joueur && !Joueur->GetPlayerName().IsEmpty()) { CaseFigee = Case; }
	UNarrativeSave* Fichier = UGameplayStatics::DoesSaveGameExist(Case, 0) ? Cast<UNarrativeSave>(UGameplayStatics::LoadGameFromSlot(Case, 0)) : nullptr;
	if (!Fichier || !Sauvegarde)
	{
		ServeurProfilNeuf();
		return false;
	}
	if (UHotPointCarriere* Carriere = Etat->FindComponentByClass<UHotPointCarriere>())
	{
		Carriere->ServeurProfilNeuf(); // une valeur par défaut n'est pas écrite dans la sauvegarde : on relit sur un profil vide
	}
	UHotPointCompetences* Competences = Etat->FindComponentByClass<UHotPointCompetences>();
	if (Competences) { Competences->ServeurProfilNeuf(); }
	if (UHotPointPlanque* Planque = Etat->FindComponentByClass<UHotPointPlanque>()) { Planque->ServeurProfilNeuf(); }
	Sauvegarde->LoadActorFromRecord(Etat, Fichier->PlayerData.PlayerStateData);
	// T01 (18/12) : la preuve, d'une partie à l'autre, que le profil écrit à la fin est relu
	UE_LOG(LogHotPoint, Display, TEXT("Profil : %s lu : voleur niveau %d (%lld XP), police niveau %d (%lld XP), %d $ sales, %d $ propres"),
		*Case, NiveauVoleur, XpVoleur, NiveauPolice, XpPolice, ArgentSale, ArgentPropre);
	if (UHotPointCarriere* C = Etat->FindComponentByClass<UHotPointCarriere>()) { C->ServeurActualiserGrade(); }
	if (Competences) { Competences->ServeurVerifierPoints(); }
	bProfilLu = true;
	bApplique = false;
	return true;
}

// ============================================================================================================
// Le retour en jeu du voleur (05.7 bis ; méthode : fiche 05 (n)) : le choix dans la réserve, seulement sur l'écran de retour
// ============================================================================================================

namespace HotPointSalonRetour
{
	FString Decrire(const FHotPointChoixSalon& Q)
	{
		TArray<FString> M;
		if (!Q.Arme.IsNone()) { M.Add(Q.Arme.ToString()); }
		if (!Q.Gilet.IsNone()) { M.Add(FString::Printf(TEXT("%s+%d plaques"), *Q.Gilet.ToString(), Q.Plaques)); }
		for (const FHotPointStock& O : Q.Objets) { M.Add(FString::Printf(TEXT("%sx%d"), *O.Article.ToString(), O.Quantite)); }
		if (!Q.Voiture.IsNone()) { M.Add(Q.Voiture.ToString()); }
		return M.Num() ? FString::Join(M, TEXT(", ")) : FString(TEXT("rien (kit de base)"));
	}
}

void UHotPointSalon::DemanderChoixRetour(const FHotPointChoixSalon& NouveauChoix)
{
	const bool bAutorite = GetOwner() && GetOwner()->HasAuthority();
	const UHotPointPartie* Partie = UHotPointPartie::Get(this);
	AHotPointPartieJoueur* Canal = (!bAutorite && Partie) ? Partie->GetCanal(Cast<APlayerState>(GetOwner())) : nullptr;
	UE_LOG(LogHotPoint, Log, TEXT("RETOUR RESERVE : chemin de la demande : %s (proprietaire %s, mode reseau %d)"),
		bAutorite ? TEXT("serveur local") : (Canal ? TEXT("canal prive") : TEXT("appel du salon")), *GetNameSafe(GetOwner()), GetWorld() ? (int32)GetWorld()->GetNetMode() : -1);
	if (bAutorite)
	{
		ServeurChoisirRetour(NouveauChoix);
	}
	else if (Canal)
	{
		// chez le joueur : par son canal privé de partie (possédé par son contrôleur)
		Canal->ServerChoisirRetour(NouveauChoix);
	}
	else
	{
		RpcChoisirRetour(NouveauChoix);
	}
}

void UHotPointSalon::RpcChoisirRetour_Implementation(const FHotPointChoixSalon& NouveauChoix) { ServeurChoisirRetour(NouveauChoix); }

bool UHotPointSalon::ServeurChoisirRetour(const FHotPointChoixSalon& NouveauChoix, FString* Raison)
{
	APlayerState* Etat = Cast<APlayerState>(GetOwner());
	if (!Etat || !Etat->HasAuthority())
	{
		return false;
	}
	const UHotPointReapparitionPartie* Reap = UHotPointReapparitionPartie::Get(this);
	const FHotPointRetour* Retour = Reap ? Reap->GetRetour(Etat) : nullptr;
	FString Pourquoi;
	if (EstPolicier())
	{
		Pourquoi = TEXT("le policier retrouve son armoire : pas de choix dans la réserve");
	}
	else if (!Retour || !Retour->bEnAttente || !Retour->bEcran)
	{
		Pourquoi = TEXT("la réserve ne s'ouvre que sur l'écran de retour en jeu");
	}
	else if (!NouveauChoix.Voiture.IsNone())
	{
		Pourquoi = TEXT("pas de voiture au retour en jeu");
	}
	else
	{
		Verifier(NouveauChoix, Pourquoi);
	}
	if (!Pourquoi.IsEmpty())
	{
		++NbRefusRetour;
		UE_LOG(LogHotPoint, Warning, TEXT("RETOUR RESERVE : %s : REFUSE (%s) : %s"), *Etat->GetPlayerName(), *Pourquoi, *HotPointSalonRetour::Decrire(NouveauChoix));
		Repondre(false, Pourquoi, Raison);
		return false;
	}
	ChoixRetour = NouveauChoix;
	bChoixRetour = true;
	UE_LOG(LogHotPoint, Warning, TEXT("RETOUR RESERVE : %s : choix RETENU : %s (valeur %d $, plafond %d $)"), *Etat->GetPlayerName(),
		*HotPointSalonRetour::Decrire(NouveauChoix), ValeurChoix(NouveauChoix), Plafond());
	Repondre(true, TEXT("choix retenu pour le retour"), Raison);
	return true;
}

bool UHotPointSalon::ServeurDonnerRetour(APawn* Personnage)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || !Personnage)
	{
		return false;
	}
	bRetourADonner = false;
	if (EstPolicier())
	{
		return false;
	}
	AgrandirSac(Personnage); // T22 : avant tout refus
	// T16 : mort, ses armes sont restées là-bas avec leurs accessoires (le pistolet aussi)
	PerdreMontages({});
	FHotPointChoixSalon Quoi;
	const TCHAR* Source = TEXT("kit de base");
	if (bChoixRetour)
	{
		Quoi = ChoixRetour;
		Source = TEXT("choix de l'ecran");
	}
	else if (bDernierRetour)
	{
		Quoi = DernierRetour;
		Source = TEXT("dernier choix de la partie");
	}
	bChoixRetour = false;
	ChoixRetour = FHotPointChoixSalon();
	Quoi.Voiture = NAME_None;
	FString Pourquoi;
	if (!Verifier(Quoi, Pourquoi))
	{
		UE_LOG(LogHotPoint, Warning, TEXT("RETOUR RESERVE : %s : %s REFUSE au don (%s) : kit de base seul"), *CaseSauvegarde(), Source, *Pourquoi);
		Repondre(false, FString::Printf(TEXT("retour avec le kit de base : %s"), *Pourquoi), nullptr);
		PoserAccessoires(Personnage, NAME_None);
		return false;
	}
	TArray<FString> Faits;
	const FHotPointArticle* Reprise = HotPointBoutique::Trouver(Quoi.Arme);
	PoserAccessoires(Personnage, Reprise && !Reprise->bKit ? Reprise->Objet : FName());
	UHotPointMunitionsJoueur* Mu = UHotPointMunitionsJoueur::De(Personnage);
	if (const FHotPointArticle* A = HotPointBoutique::Trouver(Quoi.Arme); A && !A->bKit)
	{
		// l'arme : au registre du serveur (chargeur plein) ; le pack ne la met pas encore en main (fiche 05 (n))
		if (Mu && Mu->ServeurDonnerArme(A->Objet))
		{
			Retirer(A->Nom, 1);
			Faits.Add(A->Objet.ToString());
		}
	}
	if (const FHotPointArticle* A = HotPointBoutique::Trouver(Quoi.Gilet); A && !A->bKit)
	{
		// le joueur du pack porte déjà son armure (posée à son arrivée) ; Assurer ne sert qu'à nos personnages (essai du 09/12 : gilet oublié)
		UHotPointArmure* Armure = UHotPointArmure::De(Personnage);
		if (!Armure)
		{
			UHotPointArmures* Armures = UHotPointArmures::Get(this);
			Armure = Armures ? Armures->Assurer(Personnage) : nullptr;
		}
		if (!Armure)
		{
			UE_LOG(LogHotPoint, Warning, TEXT("RETOUR RESERVE : %s : gilet %s NON DONNE (pas d'armure sur %s) : reste dans la reserve"), *CaseSauvegarde(), *A->Nom.ToString(), *Personnage->GetName());
		}
		else
		{
			Armure->bDejaEquipeParServeur = true;
			Armure->ServeurEquiperGilet(A->Objet, Quoi.Plaques);
			Retirer(A->Nom, 1);
			Retirer(TEXT("PLAQUE_RENFORCEE"), Quoi.Plaques);
			Faits.Add(FString::Printf(TEXT("%s+%d plaques"), *A->Objet.ToString(), Quoi.Plaques));
		}
	}
	UHotPointSac* Sac = UHotPointSac::De(Personnage);
	for (const FHotPointStock& O : Quoi.Objets)
	{
		const FHotPointArticle* A = HotPointBoutique::Trouver(O.Article);
		if (!A || O.Quantite <= 0)
		{
			continue;
		}
		int32 Donnes = 0;
		if (A->Categorie == EHotPointCategorieArticle::Munitions && Mu)
		{
			Mu->ServeurDonner(A->Objet, A->Quantite * O.Quantite);
			Donnes = O.Quantite;
		}
		else if (A->Categorie == EHotPointCategorieArticle::Plaque)
		{
			if (UHotPointArmure* Armure = UHotPointArmure::De(Personnage))
			{
				Armure->ServeurAjouterPlaquesRechange(A->Quantite * O.Quantite);
				Donnes = O.Quantite;
			}
		}
		else if (Sac)
		{
			// soins et outils : dans le sac ; ce qui ne tient pas reste dans la réserve
			const int32 PasTenu = Sac->RecevoirObjet(A->Objet, A->Quantite * O.Quantite);
			Donnes = FMath::Clamp(O.Quantite - FMath::DivideAndRoundUp(PasTenu, FMath::Max(1, A->Quantite)), 0, O.Quantite);
		}
		Retirer(A->Nom, Donnes);
		if (Donnes > 0)
		{
			Faits.Add(FString::Printf(TEXT("%sx%d"), *A->Objet.ToString(), Donnes));
		}
	}
	DernierRetour = Quoi;
	bDernierRetour = true;
	ServeurSauver();
	UE_LOG(LogHotPoint, Warning, TEXT("RETOUR RESERVE : %s : DONNE a %s (%s) : %s ; retire de la reserve"), *CaseSauvegarde(), *Personnage->GetName(), Source,
		Faits.Num() ? *FString::Join(Faits, TEXT(", ")) : TEXT("kit de base seul"));
	Repondre(true, FString::Printf(TEXT("retour en jeu : %s"), Faits.Num() ? *FString::Join(Faits, TEXT(", ")) : TEXT("kit de base")), nullptr);
	return true;
}

// ============================================================================================================
// Le sous-système du serveur
// ============================================================================================================

UHotPointSalons* UHotPointSalons::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointSalons>() : nullptr;
}

bool UHotPointSalons::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld();
}

void UHotPointSalons::OnWorldBeginPlay(UWorld& Monde)
{
	Super::OnWorldBeginPlay(Monde);
	if (Monde.GetNetMode() == NM_Client)
	{
		return;
	}
	if (UHotPointEvenements* Canal = UHotPointEvenements::Get(&Monde))
	{
		HSaisie = Canal->OnVoitureSaisie.AddUObject(this, &UHotPointSalons::SurVoitureSaisie);
	}
	// 05.7 bis : le voleur réapparaît : son choix de l'écran de retour lui est donné au tic suivant (après la remise sur pied du pack)
	if (UHotPointReapparitionPartie* Reap = UHotPointReapparitionPartie::Get(&Monde))
	{
		HReapparition = Reap->OnReapparition.AddLambda([](APlayerState* Joueur, const FTransform&, float)
		{
			if (UHotPointSalon* Salon = Joueur ? Joueur->FindComponentByClass<UHotPointSalon>() : nullptr)
			{
				Salon->ServeurMarquerRetourADonner();
			}
		});
	}
	if (UHotPointForces* Forces = UHotPointForces::Get(&Monde))
	{
		TWeakObjectPtr<UHotPointSalons> Faible(this);
		HPhase = Forces->OnPhase.AddLambda([Faible](EHotPointPhaseForces Phase)
		{
			if (UHotPointSalons* Moi = Faible.Get())
			{
				Moi->SurPhase(static_cast<uint8>(Phase));
			}
		});
	}
}

void UHotPointSalons::SurPhase(uint8 Phase)
{
	const AGameStateBase* EtatJeu = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	if (!EtatJeu || Phase != static_cast<uint8>(EHotPointPhaseForces::Fin))
	{
		return;
	}
	for (APlayerState* Etat : EtatJeu->PlayerArray)
	{
		if (UHotPointSalon* Salon = Etat ? Etat->FindComponentByClass<UHotPointSalon>() : nullptr)
		{
			Salon->ServeurFinDePartie();
		}
	}
}

void UHotPointSalons::Deinitialize()
{
	if (UHotPointEvenements* Canal = UHotPointEvenements::Get(this))
	{
		Canal->OnVoitureSaisie.Remove(HSaisie);
	}
	if (UHotPointForces* Forces = UHotPointForces::Get(this))
	{
		Forces->OnPhase.Remove(HPhase);
	}
	if (UHotPointReapparitionPartie* Reap = UHotPointReapparitionPartie::Get(this))
	{
		Reap->OnReapparition.Remove(HReapparition);
	}
	HSaisie.Reset();
	HPhase.Reset();
	HReapparition.Reset();
	Super::Deinitialize();
}

TStatId UHotPointSalons::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UHotPointSalons, STATGROUP_Tickables);
}

UHotPointSalon* UHotPointSalons::Assurer(APlayerState* Etat)
{
	if (!Etat || !Etat->HasAuthority() || Etat->IsABot())
	{
		return nullptr;
	}
	UHotPointSalon* Salon = Etat->FindComponentByClass<UHotPointSalon>();
	if (!Salon)
	{
		Salon = NewObject<UHotPointSalon>(Etat, TEXT("SalonHotPoint"));
		Salon->SetIsReplicated(true);
		Salon->RegisterComponent();
		Etat->AddInstanceComponent(Salon);
	}
	// T12 : la carrière, posée avant la lecture du profil (elle est dans la même sauvegarde)
	if (!Etat->FindComponentByClass<UHotPointCarriere>())
	{
		UHotPointCarriere* Carriere = NewObject<UHotPointCarriere>(Etat, TEXT("CarriereHotPoint"));
		Carriere->SetIsReplicated(true);
		Carriere->RegisterComponent();
		Etat->AddInstanceComponent(Carriere);
	}
	// T13, T15 : les compétences et la planque, posées avant la lecture du profil elles aussi
	if (!Etat->FindComponentByClass<UHotPointCompetences>())
	{
		UHotPointCompetences* C = NewObject<UHotPointCompetences>(Etat, TEXT("CompetencesHotPoint"));
		C->SetIsReplicated(true);
		C->RegisterComponent();
		Etat->AddInstanceComponent(C);
	}
	if (!Etat->FindComponentByClass<UHotPointPlanque>())
	{
		UHotPointPlanque* C = NewObject<UHotPointPlanque>(Etat, TEXT("PlanqueHotPoint"));
		C->SetIsReplicated(true);
		C->RegisterComponent();
		Etat->AddInstanceComponent(C);
	}
	if (!Salon->EstProfilLu())
	{
		Salon->ServeurCharger();
	}
	return Salon;
}

void UHotPointSalons::SurVoitureSaisie(AActor* Voiture, AActor* Conducteur)
{
	const AGameStateBase* EtatJeu = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	if (!EtatJeu)
	{
		return;
	}
	for (APlayerState* Etat : EtatJeu->PlayerArray)
	{
		UHotPointSalon* Salon = Etat ? Etat->FindComponentByClass<UHotPointSalon>() : nullptr;
		// 08.15 : il ne paie que si lui ou son groupe la conduisait (un rival l'a volée puis perdue : ce n'est pas sa faute)
		const APlayerState* AuVolant = AHotPointEtatJoueur::De(Conducteur);
		const UHotPointExtractionPartie* X = UHotPointExtractionPartie::Get(this);
		const int32 Groupe = X && AuVolant ? X->GroupeDe(AuVolant) : 0;
		const bool bLesSiens = !AuVolant || AuVolant == Etat || (Groupe > 0 && X->GroupeDe(Etat) == Groupe);
		if (Salon && bLesSiens && Salon->GetVoitureDePartie() && Salon->GetVoitureDePartie() == Voiture)
		{
			// saisie : elle revient au garage, à remettre en état (TL1 L7) ; la voiture de départ n'a rien à payer
			Salon->ServeurVoitureAbimee(EHotPointEtatGarage::Saisie);
		}
	}
}

void UHotPointSalons::ActualiserCles()
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	const UHotPointExtractionPartie* X = UHotPointExtractionPartie::Get(this);
	if (!P || !X) return;
	const TArray<APlayerState*> Joueurs = P->GetJoueurs();
	for (const auto& Paire : Departs)
	{
		APlayerState* Titulaire = Paire.Value.Titulaire.Get();
		AHotPointVoiture* V = Paire.Value.Voiture.Get();
		if (!Titulaire || !V || !V->DepartFerme()) continue;
		TArray<APlayerState*> Cles = { Titulaire };
		if (X->Crochets().Groupe)
		{
			const int32 Groupe = X->GroupeDe(Titulaire);
			for (APlayerState* J : Joueurs)
			{
				if (J && Groupe > 0 && P->GetCamp(J) == EHotPointEquipe::Bandit && X->GroupeDe(J) == Groupe)
					Cles.AddUnique(J);
			}
		}
		V->ServeurDonnerCles(Cles);
	}
}

void UHotPointSalons::DemanderService(APawn* Pion)
{
	if (!Pion || !Pion->HasAuthority() || !Pion->IsPlayerControlled() || Pion->GetWorld() != GetWorld()) return;
	APlayerState* Etat = Pion->GetPlayerState();
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	UHotPointCommissariat* Cour = UHotPointCommissariat::Get(this);
	AHotPointBorneParc* Borne = Cour ? Cour->GetBorne() : nullptr;
	UHotPointSalon* Salon = Etat ? UHotPointSalon::De(Etat) : nullptr;
	const UHotPointViesPartie* Vies = UHotPointViesPartie::Get(this);
	if (!Borne || !Salon || !P || Etat->GetPawn() != Pion || Etat->IsOnlyASpectator() || !Salon->EstPolicier()
		|| P->GetCamp(Etat) != EHotPointEquipe::Police || !Borne->DonnerInfoInteraction(Pion).bDisponible
		|| (P->GetMoment() != EHotPointMomentPartie::MiseEnPlace && !P->EstJouee())
		|| (Vies && Vies->GetEtat(Etat) != EHotPointEtatVie::EnJeu)) return;
	const FVector Ecran = Borne->GetActorLocation() + FVector(0,0,42);
	const FVector Oeil = Pion->GetPawnViewLocation();
	if (FVector::DistSquared(Oeil,Ecran)>FMath::Square(290.) ||
		FVector::DotProduct(Oeil-Ecran,Borne->GetActorForwardVector()) < 0.) return;
	FCollisionQueryParams Vue(SCENE_QUERY_STAT(BorneParc), false, Pion);
	Vue.AddIgnoredActor(Borne);
	if (GetWorld()->LineTraceTestByChannel(Oeil,Ecran,ECC_Visibility,Vue)) return;
	const FString Id = UHotPointDeconnexionPartie::Identite(Etat);
	AHotPointPartieJoueur* Canal = P->GetCanal(Etat);
	if (!Canal || Id.IsEmpty()) return;
	auto Dire = [&](const FString& Texte)
	{
		FHotPointAnnonce A;
		A.Cle = TEXT("PARC_SERVICE");
		A.BandeauS = 4.f;
		A.HeurePartieS = P->GetHeurePartieS();
		A.Texte = Texte;
		Canal->ServeurDire(A);
		UE_LOG(LogHotPoint, Display, TEXT("Borne parc : %s"), *Texte);
	};
	if (const FDepart* D = Departs.Find(Id); D && D->Voiture.IsValid())
	{
		AHotPointVoiture* Ancienne = D->Voiture.Get();
		if (Ancienne->EstMoteurCasse())
		{
			if (Ancienne->GetConducteur() || Ancienne->GetController())
			{
				Dire(TEXT("Épave occupée · Attendez la sortie du conducteur"));
				return;
			}
			Salon->ServeurVoitureAbimee(EHotPointEtatGarage::Detruite);
			if (!Ancienne->Destroy()) return;
		}
		else
		{
			const int32 Numero = Cour->NumeroPlace(Ancienne);
			Dire(Numero ? FString::Printf(TEXT("Véhicule déjà prêt · Place %02d"), Numero)
				: FString(TEXT("Véhicule déjà en service")));
			return;
		}
	}
	const FHotPointArticle* Article = Salon->VoiturePourPartir();
	if (!Article || !Article->PourCamp(true)) return;
	AHotPointVoiture* V = Cour->Delivrer(Article->Objet);
	if (!V)
	{
		Dire(TEXT("Aucune place libre · Réessayez dans un instant"));
		return;
	}
	V->ServeurDonnerCles({Etat});
	Salon->VoitureDePartie = V;
	Salon->ArticleVoitureDePartie = Article->Nom;
	FDepart& D = Departs.FindOrAdd(Id);
	D.Titulaire = Etat;
	D.Voiture = V;
	D.Article = Article->Nom;
	Dire(FString::Printf(TEXT("%s · Place %02d dans la cour"), *V->GetNomCarrosserie().Replace(TEXT("_"),TEXT(" ")), Cour->NumeroPlace(V)));
}

void UHotPointSalons::PreparerDepart(APlayerState* Etat, UHotPointSalon* Salon)
{
	UWorld* Monde = GetWorld();
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	ACharacter* Pion = Cast<ACharacter>(Etat->GetPawn());
	if (!P || !Pion || !Pion->IsPlayerControlled() || !P->GetCanal(Etat) || Etat->IsOnlyASpectator()
		|| P->GetCamp(Etat) != (Salon->EstPolicier() ? EHotPointEquipe::Police : EHotPointEquipe::Bandit)
		|| (P->GetMoment() != EHotPointMomentPartie::MiseEnPlace && !P->EstJouee())) return;
	const FString Id = UHotPointDeconnexionPartie::Identite(Etat);
	if (Id.IsEmpty()) return;
	// Les scénarios automatisés du pack imposent leur propre camp et leur position après connexion.
	static const IConsoleVariable* Scenario = IConsoleManager::Get().FindConsoleVariable(TEXT("HotPoint.JoueurPack.JournalReseau"));
	if (Monde->GetNetMode() != NM_Standalone && Scenario && Scenario->GetInt() > 0) return;
	if (FDepart* D = Departs.Find(Id))
	{
		// Réassocier la même voiture au profil de retour, sans recréer de voiture ni de clés expirées.
		if (D->Titulaire.Get() != Etat && (!D->Titulaire.IsValid() || !P->GetCanal(D->Titulaire.Get())))
		{
			D->Titulaire = Etat;
			Salon->VoitureDePartie = D->Voiture;
			Salon->ArticleVoitureDePartie = D->Article;
			ActualiserCles();
		}
		return;
	}
	if (P->GetHeurePartieS() >= HotPointPartieDonnees::Reglage(TEXT("arrivee_fin_s"), 2940.f)) return;
	const UHotPointViesPartie* Vies = UHotPointViesPartie::Get(this);
	if (Salon->EstRetourADonner() || (Vies && Vies->GetEtat(Etat) != EHotPointEtatVie::EnJeu)) return;

	// La police retire son modèle à la borne. Ne pas consommer les essais automatiques.
	if (Salon->EstPolicier()) return;
	// Un passant peut bloquer le départ un instant. Les nouvelles tentatives restent bornées.
	int32& Essais = Tentatives.FindOrAdd(Etat);
	if (Essais >= 8) return;
	++Essais;
	FTransform Place;
	bool bTrouve = false;
	const UHotPointExtractionPartie* X = UHotPointExtractionPartie::Get(this);
	const int32 Numero = X && X->Crochets().Groupe ? X->GroupeDe(Etat) : 0;
	const int32 Groupe = Numero > 0 ? Numero : -static_cast<int32>(Etat->GetUniqueID());
	TArray<FTransform> Candidats;
	if (const FTransform* Deja = Entrees.Find(Groupe))
	{
		for (double Ecart : {200., -200., 400., -400., 600., -600.})
		{
			FTransform Voisin = *Deja;
			Voisin.AddToTranslation(Voisin.GetUnitAxis(EAxis::X) * Ecart);
			Candidats.Add(Voisin);
		}
	}
	else
	{
		for (TActorIterator<ATargetPoint> It(Monde); It; ++It)
		{
			if (!It->ActorHasTag(TEXT("HotPoint.Depart.Voleur"))) continue;
			bool bLibre = true;
			for (const auto& E : Entrees)
			{
				if (FVector::Dist2D(It->GetActorLocation(), E.Value.GetLocation()) < 30000.) bLibre = false;
			}
			if (bLibre)
			{
				FTransform T = It->GetActorTransform();
				if (It->ActorHasTag(TEXT("HotPoint.Route.Gauche")))
					T.ConcatenateRotation(FRotator(0, 180, 0).Quaternion());
				Candidats.Add(T);
			}
		}
		Algo::RandomShuffle(Candidats);
	}
	for (const FTransform& Entree : Candidats)
	{
		const FVector Pied = Entree.GetLocation();
		FHitResult Sol;
		const FCollisionQueryParams TestPion(TEXT("GaragePieton"), false, Pion);
		if (!Monde->LineTraceSingleByChannel(Sol, Pied, Pied - FVector(0,0,145), ECC_Visibility, TestPion)
			|| Sol.ImpactNormal.Z < 0.9 || Pied.Z - Sol.ImpactPoint.Z < 68.
			|| Monde->OverlapBlockingTestByChannel(Pied, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(42.f, 88.f), TestPion)
			|| !PlaceGarage(Monde, Pion, Entree, Place, true)) continue;
		const FRotator Vue = (Place.GetLocation() - Entree.GetLocation()).Rotation();
		const FRotator Cap = CapDegage(Monde, Pion, Pied, Vue.Yaw);
		if (!Pion->TeleportTo(Entree.GetLocation(), Cap)) continue;
		Pion->GetController()->SetControlRotation(Cap);
		Pion->GetController()->ClientSetRotation(Cap);
		Entrees.FindOrAdd(Groupe, Entree);
		bTrouve = true;
		break;
	}
	if (!bTrouve) bTrouve = PlaceGarage(Monde, Pion, Pion->GetActorTransform(), Place);
	if (!bTrouve || !Salon->PoserVoiture(Pion, Place))
	{
		UE_CLOG(Essais == 8, LogHotPoint, Warning, TEXT("Garage : aucune voiture placée pour %s"), *Etat->GetName());
		return;
	}
	FDepart& D = Departs.Add(Id);
	D.Titulaire = Etat;
	D.Voiture = Salon->VoitureDePartie;
	D.Article = Salon->ArticleVoitureDePartie;
	ActualiserCles();
}

void UHotPointSalons::Tick(float DeltaTime)
{
	UWorld* Monde = GetWorld();
	if (!Monde || Monde->GetNetMode() == NM_Client)
	{
		return;
	}
	Attente -= DeltaTime;
	if (Attente > 0.f)
	{
		return;
	}
	Attente = 0.25f;
	const AGameStateBase* EtatJeu = Monde->GetGameState();
	if (!EtatJeu)
	{
		return;
	}
	for (APlayerState* Etat : EtatJeu->PlayerArray)
	{
		UHotPointSalon* Salon = Assurer(Etat);
		if (Salon && Monde->GetMapName().EndsWith(TEXT("L_VilleNeuve")))
		{
			PreparerDepart(Etat, Salon);
			if (Salon->GetVoitureDePartie() && Salon->GetVoitureDePartie()->EstMoteurCasse())
			{
				Salon->ServeurVoitureAbimee(EHotPointEtatGarage::Detruite); // sans effet si c'est déjà noté
			}
		}
		if (Salon && Salon->EstRetourADonner())
		{
			if (APawn* Pion = Etat->GetPawn())
			{
				Salon->ServeurDonnerRetour(Pion);
				Salon->ServeurReequiperPolicier(Pion);
			}
		}
		if (Salon && Salon->EstApplique())
		{
			Salon->ServeurSuivreArme(Etat->GetPawn());
		}
		if (!Salon || !Salon->EstDepartDemande() || Salon->EstApplique())
		{
			continue;
		}
		// le départ en partie : sur le premier personnage du joueur
		if (APawn* Pion = Etat->GetPawn())
		{
			if (Cast<AHotPointPersonnage>(Pion))
			{
				Salon->ServeurAppliquer(Pion);
			}
			else
			{
				Salon->ServeurEquiperJoueur(Pion); // TL3 : le joueur neuf
			}
		}
	}
}

// ============================================================================================================
// Commandes (essais du créateur, serveur ou partie seule)
//   HotPoint.Salon.Donner <sale> <propre> [niveau]  : argent et niveau du joueur local
//   HotPoint.Salon.Acheter <ARTICLE>, HotPoint.Salon.Lancer
// ============================================================================================================

namespace
{
	UHotPointSalon* TL1SalonLocal(UWorld* Monde)
	{
		const APlayerController* PC = Monde ? Monde->GetFirstPlayerController() : nullptr;
		UHotPointSalons* Salons = UHotPointSalons::Get(Monde);
		return (PC && Salons && Monde->GetNetMode() != NM_Client) ? Salons->Assurer(PC->PlayerState) : (PC ? UHotPointSalon::De(PC) : nullptr);
	}

	FAutoConsoleCommandWithWorldAndArgs TL1CommandeDonner(TEXT("HotPoint.Salon.Donner"),
		TEXT("Argent sale, argent propre et niveau du joueur local (serveur) : HotPoint.Salon.Donner 5000 5000 10"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			UHotPointSalon* Salon = TL1SalonLocal(Monde);
			if (!Salon || !Salon->GetOwner()->HasAuthority())
			{
				return;
			}
			Salon->ServeurDonnerArgent(Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 0, Args.Num() > 1 ? FCString::Atoi(*Args[1]) : 0);
			if (Args.Num() > 2)
			{
				Salon->ServeurDefinirNiveau(Salon->EstPolicier(), FCString::Atoi(*Args[2]));
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs TL1CommandeAcheter(TEXT("HotPoint.Salon.Acheter"),
		TEXT("Achète un article de Data/Boutique.csv pour le joueur local : HotPoint.Salon.Acheter ARME_MITRAILLETTE_V"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			if (UHotPointSalon* Salon = TL1SalonLocal(Monde))
			{
				Salon->DemanderAchat(Args.Num() > 0 ? FName(*Args[0]) : NAME_None);
			}
		}));

	// 05.7 bis : HotPoint.Salon.Retour ARTICLE[:n] ... : le choix du retour en jeu du joueur local (envoyé au serveur, qui décide)
	FAutoConsoleCommandWithWorldAndArgs TL1CommandeRetour(TEXT("HotPoint.Salon.Retour"),
		TEXT("Choix du retour en jeu du joueur local (refusé hors de l'écran de retour) : HotPoint.Salon.Retour GILET_CIVIL_1 MUN_LEGER_V:2"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			UHotPointSalon* Salon = TL1SalonLocal(Monde);
			if (!Salon)
			{
				UE_LOG(LogHotPoint, Warning, TEXT("RETOUR RESERVE : pas de salon pour le joueur local"));
				return;
			}
			FHotPointChoixSalon Q;
			for (const FString& Arg : Args)
			{
				FString Nom = Arg, Nb;
				int32 N = 1;
				if (Arg.Split(TEXT(":"), &Nom, &Nb)) { N = FMath::Max(1, FCString::Atoi(*Nb)); }
				const FHotPointArticle* A = HotPointBoutique::Trouver(FName(*Nom));
				if (!A) { continue; }
				if (A->Categorie == EHotPointCategorieArticle::Arme) { Q.Arme = A->Nom; }
				else if (A->Categorie == EHotPointCategorieArticle::Gilet) { Q.Gilet = A->Nom; }
				else if (A->Nom == FName(TEXT("PLAQUE_RENFORCEE"))) { Q.Plaques = N; }
				else if (A->Categorie == EHotPointCategorieArticle::Voiture) { Q.Voiture = A->Nom; }
				else { FHotPointStock S; S.Article = A->Nom; S.Quantite = N; Q.Objets.Add(S); }
			}
			UE_LOG(LogHotPoint, Warning, TEXT("RETOUR RESERVE : demande envoyee : %s"), *HotPointSalonRetour::Decrire(Q));
			// au tic suivant du jeu : une commande lancée par un script Python s'exécute sous FEditorScriptExecutionGuard, où le moteur
			// joue tout appel « Server » en local (GAllowActorScriptExecutionInEditor, Actor.cpp GetFunctionCallspace) : rien ne partait
			TWeakObjectPtr<UHotPointSalon> Faible(Salon);
			FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Faible, Q](float)
			{
				if (UHotPointSalon* S = Faible.Get())
				{
					S->DemanderChoixRetour(Q);
				}
				return false;
			}));
		}));

	FAutoConsoleCommandWithWorldAndArgs TL1CommandeLancer(TEXT("HotPoint.Salon.Lancer"),
		TEXT("Retient le choix du joueur local pour son prochain départ en partie"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			if (UHotPointSalon* Salon = TL1SalonLocal(Monde))
			{
				Salon->DemanderLancer();
			}
		}));
}
