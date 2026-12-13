// Le sous-système des distributeurs : voir HotPointDistributeurs.h. Numéros D… : TASKS/T06d-distributeurs.md.

#include "Ville/Distributeurs/HotPointDistributeurs.h"

#include "Engine/World.h"
#include "TimerManager.h"
#include "Player/HotPointPersonnage.h"
#include "Ville/Commerces/HotPointCommerceObjets.h"
#include "Ville/Commerces/HotPointVilleOutils.h"
#include "Ville/Commerces/HotPointVilleTables.h"
#include "Ville/Distributeurs/HotPointDistributeur.h"

UHotPointDistributeurs* UHotPointDistributeurs::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointDistributeurs>() : nullptr;
}

bool UHotPointDistributeurs::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer))
	{
		return false;
	}
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld();
}

void UHotPointDistributeurs::OnWorldBeginPlay(UWorld& Monde)
{
	Super::OnWorldBeginPlay(Monde);
	if (!HotPointVilleTables::TrouverReglesDistributeurs(Regles))
	{
		UE_LOG(LogHotPointVille, Warning, TEXT("Distributeurs : ligne DEFAUT absente de Data/Distributeurs.csv (valeurs par défaut)"));
	}
	Hasard.Initialize(static_cast<int32>(FPlatformTime::Cycles()));
	// les places de la ville neuve seulement (le fichier de la session carte n'a pas de colonne de carte)
	if (bPoses || Monde.GetNetMode() == NM_Client || !Monde.GetMapName().Contains(TEXT("VilleNeuve")))
	{
		return;
	}
	bPoses = true;
	for (const TPair<FName, FHotPointLignePlaceDistributeur>& Paire : HotPointVilleTables::PlacesDistributeursTous())
	{
		const FHotPointLignePlaceDistributeur& P = Paire.Value;
		const FTransform Place(FRotator(0.f, P.lacet_deg, 0.f), FVector(P.x_m, P.y_m, P.z_m) * 100.f);
		Poser(Paire.Key, P.grappe, P.porteur, Place, P.nom_affiche);
	}
	UE_LOG(LogHotPointVille, Log, TEXT("Distributeurs : %d posés en %d grappes"), Distributeurs.Num(), Grappes.Num());
}

AHotPointDistributeur* UHotPointDistributeurs::Poser(FName Nom, FName Grappe, FName Porteur, const FTransform& Place, const FString& NomAffiche)
{
	UWorld* Monde = GetWorld();
	if (!Monde || Monde->GetNetMode() == NM_Client)
	{
		return nullptr;
	}
	if (Regles.butin_max <= 0)
	{
		HotPointVilleTables::TrouverReglesDistributeurs(Regles);
	}
	FActorSpawnParameters Parametres;
	Parametres.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Parametres.ObjectFlags |= RF_Transient;
	AHotPointDistributeur* Distributeur = Monde->SpawnActor<AHotPointDistributeur>(AHotPointDistributeur::StaticClass(), Place, Parametres);
	if (Distributeur)
	{
		Distributeur->Initialiser(Nom, Grappe, Porteur, NomAffiche);
		Distributeurs.Add(Distributeur);
		Grappes.FindOrAdd(Grappe);
	}
	return Distributeur;
}

TArray<AHotPointDistributeur*> UHotPointDistributeurs::DeLaGrappe(FName Grappe) const
{
	TArray<AHotPointDistributeur*> Resultat;
	for (AHotPointDistributeur* D : Distributeurs)
	{
		if (D && D->GetGrappe() == Grappe)
		{
			Resultat.Add(D);
		}
	}
	return Resultat;
}

bool UHotPointDistributeurs::GrappeEnRecharge(FName Grappe, double* FinOut) const
{
	const FGrappe* G = Grappes.Find(Grappe);
	if (FinOut)
	{
		*FinOut = G ? G->RechargeFinS : -1.0;
	}
	return G && G->RechargeFinS >= 0.0;
}

void UHotPointDistributeurs::OuvrirRecharge(FName Grappe)
{
	// D5 : 10 min par grappe, comptées dès la première alarme ou le premier forçage fini ; rien ne l'arrête
	FGrappe& G = Grappes.FindOrAdd(Grappe);
	if (G.RechargeFinS >= 0.0)
	{
		return;
	}
	const double Maintenant = HotPointVille::TempsServeur(GetWorld());
	G.RechargeFinS = Maintenant + FMath::Max(1.f, Regles.recharge_s);
	TWeakObjectPtr<UHotPointDistributeurs> Moi(this);
	GetWorld()->GetTimerManager().SetTimer(G.Minuterie, FTimerDelegate::CreateLambda([Moi, Grappe]()
	{
		if (UHotPointDistributeurs* S = Moi.Get())
		{
			S->FinirRecharge(Grappe);
		}
	}), FMath::Max(1.f, Regles.recharge_s), false);
}

void UHotPointDistributeurs::FinirRecharge(FName Grappe)
{
	FGrappe& G = Grappes.FindOrAdd(Grappe);
	G.RechargeFinS = -1.0;
	G.bAlarmeDeLaVisite = false;
	if (UWorld* Monde = GetWorld())
	{
		Monde->GetTimerManager().ClearTimer(G.Minuterie);
	}
	for (AHotPointDistributeur* D : DeLaGrappe(Grappe))
	{
		D->ServeurDefinirVide(false);
	}
}

void UHotPointDistributeurs::FinirRechargePourTest(FName Grappe)
{
	FinirRecharge(Grappe);
}

void UHotPointDistributeurs::ServeurDebutForcage(AHotPointDistributeur* Distributeur, AHotPointPersonnage* Bandit)
{
	if (!Distributeur || !Bandit)
	{
		return;
	}
	FGrappe& G = Grappes.FindOrAdd(Distributeur->GetGrappe());
	// D6 : l'alarme dès le début du maintien, une fois par grappe et par visite ; toute la grappe sonne
	if (G.bAlarmeDeLaVisite)
	{
		return;
	}
	G.bAlarmeDeLaVisite = true;
	++NbAlarmes;
	const double Fin = HotPointVille::TempsServeur(GetWorld()) + Regles.alarme_duree_s;
	for (AHotPointDistributeur* D : DeLaGrappe(Distributeur->GetGrappe()))
	{
		D->ServeurDefinirAlarme(Fin);
	}
	HotPointVille::DiffuserCrime(this, EHotPointTypeCrime::Alarme, Bandit, Distributeur, Distributeur->GetActorLocation(), TEXT("CAMBRIOLAGE"));
	OuvrirRecharge(Distributeur->GetGrappe());
}

int32 UHotPointDistributeurs::ServeurFinForcage(AHotPointDistributeur* Distributeur, AHotPointPersonnage* Bandit)
{
	if (!Distributeur || !Bandit || Distributeur->EstVide())
	{
		return 0;
	}
	const int32 Montant = Hasard.RandRange(FMath::Min(Regles.butin_min, Regles.butin_max), FMath::Max(Regles.butin_min, Regles.butin_max));
	// forcé : de l'argent chaud (AS1) ; un policier n'en reçoit pas (refusé par le sac)
	if (!HotPointVille::DonnerArgent(Bandit, Montant, true))
	{
		return 0;
	}
	Distributeur->ServeurDefinirVide(true);
	OuvrirRecharge(Distributeur->GetGrappe());
	// le butin compte pour la chaleur (BUTIN_PAR_100_PIECES)
	HotPointVille::DiffuserCrime(this, EHotPointTypeCrime::ButinPorte, Bandit, Distributeur, Distributeur->GetActorLocation(), NAME_None, static_cast<float>(Montant));
	return Montant;
}

bool UHotPointDistributeurs::PeutRetirer(const AHotPointPersonnage* Bandit, FString& RaisonOut) const
{
	if (!Bandit || HotPointVille::Combien(Bandit, TEXT("CARTE_BANCAIRE")) <= 0)
	{
		RaisonOut = TEXT("Pas de carte");
		return false;
	}
	const FCartes* C = Cartes.Find(const_cast<AHotPointPersonnage*>(Bandit));
	if (C)
	{
		const double Maintenant = HotPointVille::TempsServeur(GetWorld());
		int32 DansLHeure = 0;
		for (const double T : C->Retraits)
		{
			DansLHeure += (Maintenant - T < 3600.0) ? 1 : 0;
		}
		if (DansLHeure >= Regles.retraits_par_heure_max)
		{
			RaisonOut = TEXT("Trop de retraits : la banque bloque");
			return false;
		}
	}
	return true;
}

FString UHotPointDistributeurs::TexteRetrait(const AHotPointPersonnage* Bandit) const
{
	const FCartes* C = Cartes.Find(const_cast<AHotPointPersonnage*>(Bandit));
	if (C && C->Codes > 0)
	{
		return FString::Printf(TEXT("E — Retirer avec la carte volée (%s s)"), *HotPointVille::TexteDuree(Regles.retrait_s));
	}
	return FString::Printf(TEXT("E — Taper un code au hasard (essai %d sur %d, %s s)"), (C ? C->Essais : 0) + 1, Regles.code_essais,
		*HotPointVille::TexteDuree(Regles.retrait_s));
}

bool UHotPointDistributeurs::ServeurRetrait(AHotPointDistributeur* Distributeur, AHotPointPersonnage* Bandit, FString& MessageOut)
{
	FString Raison;
	if (!Distributeur || !Bandit || !PeutRetirer(Bandit, Raison))
	{
		MessageOut = Raison;
		return false;
	}
	FCartes& C = Cartes.FindOrAdd(Bandit);
	bool bCode = false;
	if (C.Codes > 0)
	{
		// D8 : le code vu, noté ou donné : toujours juste
		--C.Codes;
		bCode = true;
	}
	else
	{
		// D8 : 5 % des cartes ont leur code noté (tiré une fois par carte), sinon un essai au hasard (1,9 %)
		if (!C.bNoteTire)
		{
			C.bNoteTire = true;
			bCode = Hasard.FRand() * 100.f < Regles.code_note_pct;
		}
		if (!bCode)
		{
			bCode = Hasard.FRand() * 100.f < Regles.code_essai_pct;
		}
	}
	if (!bCode)
	{
		// un code faux : ni signalement ni chaleur (rien n'est volé) ; au 3e, la carte est avalée
		++C.Essais;
		if (C.Essais >= Regles.code_essais)
		{
			HotPointVille::RetirerObjet(Bandit, TEXT("CARTE_BANCAIRE"), 1);
			C.Essais = 0;
			C.bNoteTire = false;
			MessageOut = TEXT("Code faux : carte avalée");
		}
		else
		{
			MessageOut = FString::Printf(TEXT("Code faux (%d sur %d)"), C.Essais, Regles.code_essais);
		}
		return false;
	}
	// D9 : un seul retrait par carte, 20 à 80 $ en billets ; la carte libère son emplacement
	const int32 Montant = Hasard.RandRange(FMath::Min(Regles.retrait_carte_min, Regles.retrait_carte_max), FMath::Max(Regles.retrait_carte_min, Regles.retrait_carte_max));
	HotPointVille::RetirerObjet(Bandit, TEXT("CARTE_BANCAIRE"), 1);
	HotPointVille::DonnerArgent(Bandit, Montant, false);
	C.Essais = 0;
	C.bNoteTire = false;
	C.Retraits.Add(HotPointVille::TempsServeur(GetWorld()));
	// filmé par la caméra du distributeur (non masquée) : remarqué (RETRAIT_CARTE_VOLEE, 2) ; sinon personne ne le sait
	if (AHotPointCameraVille* Camera = Distributeur->GetCamera())
	{
		if (Camera->Filme(Bandit->GetActorLocation() + FVector(0.f, 0.f, 60.f), Bandit))
		{
			HotPointVille::DiffuserCrime(this, EHotPointTypeCrime::ButinPorte, Bandit, Distributeur, Distributeur->GetActorLocation(), TEXT("RETRAIT_CARTE_VOLEE"), static_cast<float>(Montant));
		}
	}
	MessageOut = FString::Printf(TEXT("+%d $"), Montant);
	return true;
}

void UHotPointDistributeurs::ServeurApprendreCode(AActor* Bandit)
{
	if (Bandit)
	{
		++Cartes.FindOrAdd(Bandit).Codes;
	}
}

int32 UHotPointDistributeurs::CodesConnus(const AActor* Bandit) const
{
	const FCartes* C = Cartes.Find(const_cast<AActor*>(Bandit));
	return C ? C->Codes : 0;
}
