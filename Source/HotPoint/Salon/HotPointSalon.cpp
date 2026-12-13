// Le salon d'un joueur : voir HotPointSalon.h

#include "Salon/HotPointSalon.h"
#include "HotPoint.h"
#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointEvenements.h"
#include "Data/HotPointTablesJeu.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Equipement/HotPointArmure.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Containers/Ticker.h"
#include "Kismet/GameplayStatics.h"
#include "NarrativeSave.h"
#include "Net/UnrealNetwork.h"
#include "Munitions/HotPointMunitionsJoueur.h"
#include "Partie/HotPointReapparitionPartie.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieEtat.h"
#include "Player/HotPointPersonnage.h"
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
	DOREPLIFETIME_CONDITION(UHotPointSalon, Reserve, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointSalon, Choix, COND_OwnerOnly);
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
	auto Prix = [](FName Nom) -> int32
	{
		const FHotPointArticle* A = HotPointBoutique::Trouver(Nom);
		return (A && !A->bKit) ? A->Prix : 0;
	};
	Total += Prix(Quoi.Arme);
	Total += Prix(Quoi.Gilet);
	Total += static_cast<int64>(Prix(TEXT("PLAQUE_RENFORCEE"))) * FMath::Max(0, Quoi.Plaques);
	for (const FHotPointStock& O : Quoi.Objets)
	{
		Total += static_cast<int64>(Prix(O.Article)) * FMath::Max(0, O.Quantite);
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

void UHotPointSalon::RpcAcheter_Implementation(FName Article) { ServeurAcheter(Article); }
void UHotPointSalon::RpcChoisir_Implementation(const FHotPointChoixSalon& NouveauChoix) { ServeurChoisir(NouveauChoix); }
void UHotPointSalon::RpcRemettreEnEtat_Implementation(FName Article) { ServeurRemettreEnEtat(Article); }
void UHotPointSalon::RpcLancer_Implementation() { ServeurLancer(); }

// ---- Serveur ----

bool UHotPointSalon::ServeurAcheter(FName Article, FString* Raison)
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
	if (GetNiveau(bPolice) < A->Niveau)
	{
		Repondre(false, FString::Printf(TEXT("niveau %d requis"), A->Niveau), Raison);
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
	if (Bourse < A->Prix)
	{
		Repondre(false, FString::Printf(TEXT("pas assez d'argent %s (%d $ requis)"), bSale ? TEXT("sale") : TEXT("propre"), A->Prix), Raison);
		return false;
	}
	Bourse -= A->Prix;
	Ajouter(Article, 1);
	Repondre(true, FString::Printf(TEXT("acheté : %s"), *A->NomAffiche), Raison);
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
		bOk = Valide(O.Article, A->Categorie, O.Quantite, Pourquoi);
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
	const int32 Cout = FMath::RoundToInt(A->Prix * HotPointBoutique::Reglage(TEXT("remise_etat_pct"), 10.f) * 0.01f);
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
			S.bAbimee = false;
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

void UHotPointSalon::PoserVoiture(APawn* Personnage)
{
	const bool bPolice = EstPolicier();
	const FHotPointArticle* A = Choix.Voiture.IsNone() ? HotPointBoutique::VoitureDeDepart(bPolice) : HotPointBoutique::Trouver(Choix.Voiture);
	UWorld* Monde = Personnage ? Personnage->GetWorld() : nullptr;
	if (!A || !Monde)
	{
		return;
	}
	// à côté du joueur, sur le sol (un rayon vers le bas), dans le même sens que lui
	const float Distance = HotPointBoutique::Reglage(TEXT("voiture_distance_m"), 6.f) * 100.f;
	const FRotator Cap(0.f, Personnage->GetActorRotation().Yaw, 0.f);
	FVector Lieu = Personnage->GetActorLocation() + FRotationMatrix(Cap).GetUnitAxis(EAxis::Y) * Distance;
	FHitResult Sol;
	FCollisionQueryParams Parametres(TEXT("SalonVoiture"), false, Personnage);
	if (Monde->LineTraceSingleByChannel(Sol, Lieu + FVector(0.f, 0.f, 500.f), Lieu - FVector(0.f, 0.f, 3000.f), ECC_WorldStatic, Parametres))
	{
		Lieu = Sol.ImpactPoint;
	}
	const FTransform Ou(Cap, Lieu + FVector(0.f, 0.f, 60.f));
	AHotPointVoiture* Voiture = Monde->SpawnActorDeferred<AHotPointVoiture>(AHotPointVoiture::StaticClass(), Ou, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (!Voiture)
	{
		return;
	}
	// sa voiture : ouverte pour lui (E — Monter), comme toute voiture elle peut être volée (GAME_DESIGN §2)
	Voiture->bGaree = false;
	// le type de Data/Vehicules.csv : la police se reconnaît à POLICE* (S2) ; un voleur garde le type par défaut (CIVILE_SPORT)
	if (bPolice)
	{
		Voiture->TypeVoiture = TEXT("POLICE");
	}
	Voiture->FinishSpawning(Ou);
	Voiture->ChoisirVoiture(A->Objet.ToString());
	VoitureDePartie = Voiture;
	ArticleVoitureDePartie = A->Nom;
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
	PoserVoiture(Personnage);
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

void UHotPointSalon::ServeurVoitureAbimee()
{
	const FHotPointArticle* A = HotPointBoutique::Trouver(ArticleVoitureDePartie);
	if (!GetOwner() || !GetOwner()->HasAuthority() || !A || A->bKit)
	{
		return;
	}
	for (FHotPointStock& S : Reserve)
	{
		if (S.Article == A->Nom)
		{
			S.bAbimee = true;
		}
	}
	ServeurSauver();
}

void UHotPointSalon::ServeurFinDePartie()
{
	const AHotPointVoiture* Voiture = VoitureDePartie.Get();
	if (Voiture && Voiture->EstMoteurCasse())
	{
		ServeurVoitureAbimee();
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

void UHotPointSalon::ServeurDefinirNiveau(bool bPolice, int32 Niveau)
{
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		(bPolice ? NiveauPolice : NiveauVoleur) = FMath::Clamp(Niveau, 1, 100);
		ServeurSauver();
	}
}

void UHotPointSalon::ServeurProfilNeuf()
{
	NiveauVoleur = NiveauPolice = FMath::Max(1, FMath::RoundToInt(HotPointBoutique::Reglage(TEXT("niveau_depart"), 1.f)));
	ArgentSale = FMath::RoundToInt(HotPointBoutique::Reglage(TEXT("argent_sale_depart"), 0.f));
	ArgentPropre = FMath::RoundToInt(HotPointBoutique::Reglage(TEXT("argent_propre_depart"), 500.f));
	Reserve.Reset();
	Choix = FHotPointChoixSalon();
	bDepartDemande = false;
	bApplique = false;
	bProfilLu = true;
	Message.Reset();
}

// ---- Sauvegarde (Narrative Pro) ----

FString UHotPointSalon::CaseSauvegarde() const
{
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
	return FString::Printf(TEXT("HotPointSalon_%s"), *Id);
}

void UHotPointSalon::PrepareForSave_Implementation()
{
	VersionProfil = 1;
}

void UHotPointSalon::Load_Implementation()
{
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
	const FString Case = CaseSauvegarde();
	UNarrativeSave* Fichier = UGameplayStatics::DoesSaveGameExist(Case, 0) ? Cast<UNarrativeSave>(UGameplayStatics::LoadGameFromSlot(Case, 0)) : nullptr;
	if (!Fichier || !Sauvegarde)
	{
		ServeurProfilNeuf();
		return false;
	}
	Sauvegarde->LoadActorFromRecord(Etat, Fichier->PlayerData.PlayerStateData);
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
		return false;
	}
	TArray<FString> Faits;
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
		if (Salon && Salon->GetVoitureDePartie() && Salon->GetVoitureDePartie() == Voiture)
		{
			// saisie : elle revient au garage, à remettre en état (TL1 L7) ; la voiture de départ n'a rien à payer
			Salon->ServeurVoitureAbimee();
		}
	}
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
		if (Salon && Salon->EstRetourADonner())
		{
			if (APawn* Pion = Etat->GetPawn())
			{
				Salon->ServeurDonnerRetour(Pion);
			}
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
