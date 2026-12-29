// TM4 — circulation civile : le sous-système du monde (voir l'en-tête).

#include "Circulation/HotPointCirculationSousSysteme.h"
#include "Player/HotPointActeur.h"

#include "Circulation/HotPointFeuxCirculation.h"
#include "Circulation/HotPointVoitureCirculation.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Core/HotPointEvenements.h"
#include "Crime/HotPointIndices.h"
#include "Crime/HotPointIndicesActeurs.h"
#include "Core/HotPointTypes.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/PlatformTime.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Sound/SoundBase.h"
#include "PNJ/HotPointCivil.h"
#include "PNJ/HotPointCivilIA.h"
#include "PNJ/HotPointFoule.h"
#include "Vehicles/Voiture/HotPointCarrosserie.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "HotPoint.h"
#include "VilleNeuve/HotPointCiel.h"
#include "Vehicles/Voiture/HotPointSonVoiture.h"

DEFINE_LOG_CATEGORY_STATIC(LogHotPointCirculation, Log, All);

namespace HotPointCircSSCalc
{
	constexpr float CaseApparition = 10000.f; // 100 m
	constexpr float PasApparition = 2500.f;   // un point tous les 25 m

	/** Deux rectangles (centre, sens, demi-longueur, demi-largeur) se touchent-ils dans le plan ? (axes séparateurs) */
	bool Rectangles(const FVector& CA, const FVector& DA, float LA, float WA, const FVector& CB, const FVector& DB, float LB, float WB)
	{
		const FVector2D Axes[4] = {
			FVector2D(DA.X, DA.Y).GetSafeNormal(), FVector2D(-DA.Y, DA.X).GetSafeNormal(),
			FVector2D(DB.X, DB.Y).GetSafeNormal(), FVector2D(-DB.Y, DB.X).GetSafeNormal() };
		const FVector2D T(CB.X - CA.X, CB.Y - CA.Y);
		for (const FVector2D& Ax : Axes)
		{
			const float RA = LA * FMath::Abs(FVector2D::DotProduct(Axes[0], Ax)) + WA * FMath::Abs(FVector2D::DotProduct(Axes[1], Ax));
			const float RB = LB * FMath::Abs(FVector2D::DotProduct(Axes[2], Ax)) + WB * FMath::Abs(FVector2D::DotProduct(Axes[3], Ax));
			if (FMath::Abs(FVector2D::DotProduct(T, Ax)) > RA + RB)
			{
				return false;
			}
		}
		return true;
	}
}

bool UHotPointCirculationSousSysteme::ChocAVenir(const FVector& CentreA, const FVector& AvantA, const FVector& VitesseA, const FVector& DemiA,
	const FVector& CentreB, const FVector& AvantB, const FVector& VitesseB, const FVector& DemiB, float TTC)
{
	if (FMath::Abs(CentreA.Z - CentreB.Z) > 400.f)
	{
		return false;
	}
	// rectangles des caisses gonflés de 15 cm, maintenant et aux instants à venir jusqu'à TTC
	for (float T : { 0.f, TTC * 0.33f, TTC * 0.66f, TTC })
	{
		if (HotPointCircSSCalc::Rectangles(CentreA + VitesseA * T, AvantA, DemiA.X + 15.f, DemiA.Y + 15.f, CentreB + VitesseB * T, AvantB,
			DemiB.X + 15.f, DemiB.Y + 15.f))
		{
			return true;
		}
	}
	return false;
}

UHotPointCirculationSousSysteme* UHotPointCirculationSousSysteme::Get(const UObject* Contexte)
{
	UWorld* W = (GEngine && Contexte) ? GEngine->GetWorldFromContextObject(Contexte, EGetWorldErrorMode::ReturnNull) : nullptr;
	return W ? W->GetSubsystem<UHotPointCirculationSousSysteme>() : nullptr;
}

bool UHotPointCirculationSousSysteme::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* W = Cast<UWorld>(Outer);
	return W && (W->WorldType == EWorldType::Game || W->WorldType == EWorldType::PIE) && Super::ShouldCreateSubsystem(Outer);
}

TStatId UHotPointCirculationSousSysteme::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UHotPointCirculationSousSysteme, STATGROUP_Tickables);
}

double UHotPointCirculationSousSysteme::Horloge() const
{
	const UWorld* W = GetWorld();
	if (!bHorlogeConnue || !W)
	{
		return MaintenantServeur();
	}
	// depuis la dernière mise à jour (le sous-système passe après les voitures dans l'image) : le temps écoulé du monde
	return HorlogeLissee + (W->GetTimeSeconds() - TempsMondeHorloge);
}

void UHotPointCirculationSousSysteme::GererHorloges(UWorld* W)
{
	if (W->GetTimeSeconds() < ProchainesHorloges)
	{
		return;
	}
	if (!bServeur)
	{
		// client : son horloge arrive par la réplication (à lui seul)
		if (!MonHorloge.IsValid())
		{
			for (TActorIterator<AHotPointCirculationHorloge> It(W); It; ++It)
			{
				MonHorloge = *It;
				break;
			}
		}
		ProchainesHorloges = W->GetTimeSeconds() + (MonHorloge.IsValid() ? 1.0 : 0.2);
		return;
	}
	ProchainesHorloges = W->GetTimeSeconds() + 1.0;
	// serveur : une horloge par joueur distant ; celle d'un joueur parti disparaît
	for (int32 K = Horloges.Num() - 1; K >= 0; --K)
	{
		AHotPointCirculationHorloge* H = Horloges[K];
		if (!IsValid(H) || !IsValid(H->GetOwner()))
		{
			if (IsValid(H))
			{
				H->Destroy();
			}
			Horloges.RemoveAt(K);
		}
	}
	for (FConstPlayerControllerIterator It = W->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		if (!PC || PC->IsLocalController())
		{
			continue;
		}
		if (!Horloges.ContainsByPredicate([PC](const TObjectPtr<AHotPointCirculationHorloge>& H) { return H && H->GetOwner() == PC; }))
		{
			FActorSpawnParameters P;
			P.Owner = PC;
			P.ObjectFlags |= RF_Transient;
			if (AHotPointCirculationHorloge* H = W->SpawnActor<AHotPointCirculationHorloge>(AHotPointCirculationHorloge::StaticClass(), FTransform::Identity, P))
			{
				Horloges.Add(H);
			}
		}
	}
}

double UHotPointCirculationSousSysteme::MaintenantServeur() const
{
	const UWorld* W = GetWorld();
	if (!W)
	{
		return 0.0;
	}
	const AGameStateBase* GS = W->GetGameState();
	double T = GS ? GS->GetServerWorldTimeSeconds() : W->GetTimeSeconds();
	if (W->GetNetMode() == NM_Client)
	{
		// mesurée par l'échange de Cristian (AHotPointCirculationHorloge) : l'heure du serveur au présent, trajet et images compris
		double Decalage = 0.0, AllerRetour = 0.0;
		if (MesureHorloge(Decalage, AllerRetour))
		{
			return W->GetTimeSeconds() + Decalage;
		}
		// en attendant la première mesure : le retard d'un aller (demi-ping du moteur, sans le temps d'image)
		const APlayerController* PC = W->GetFirstPlayerController();
		const APlayerState* PS = PC ? PC->PlayerState.Get() : nullptr;
		T += PS ? FMath::Clamp(PS->GetPingInMilliseconds(), 0.f, 600.f) * 0.0005 : 0.0;
	}
	return T;
}

void UHotPointCirculationSousSysteme::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	bServeur = InWorld.GetNetMode() != NM_Client;
	// seulement sur la carte du plan (les essais sur d'autres cartes appellent Forcer)
	const FString Carte = UWorld::RemovePIEPrefix(FPackageName::GetShortName(InWorld.GetOutermost()->GetName()));
	if (Carte == TEXT("L_VilleNeuve"))
	{
		if (!Construire(FString()))
		{
			UE_LOG(LogHotPointCirculation, Error, TEXT("Circulation : %s"), *Erreur);
		}
	}
}

bool UHotPointCirculationSousSysteme::Forcer(const FString& JsonRemplacant)
{
	if (UWorld* W = GetWorld())
	{
		bServeur = W->GetNetMode() != NM_Client;
	}
	return Construire(JsonRemplacant);
}

bool UHotPointCirculationSousSysteme::Construire(const FString& JsonRemplacant)
{
	bPret = false;
	const FString Dossier = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Data"));
	if (!Donnees.Charger(Dossier, Erreur))
	{
		return false;
	}
	Params.Lire(Donnees);
	VoituresParJoueur = FMath::RoundToInt(Donnees.Valeur(TEXT("voitures_par_joueur"), 12.f));
	PlafondServeur = FMath::RoundToInt(Donnees.Valeur(TEXT("plafond_serveur"), 96.f));
	const bool bConstruit = JsonRemplacant.IsEmpty()
		? Reseau.ConstruireDepuisDossier(Dossier, Donnees, Erreur)
		: Reseau.Construire(JsonRemplacant, Donnees, TArray<FVector>(), Erreur);
	if (!bConstruit)
	{
		return false;
	}
	Simulation.Initialiser(&Reseau, Params);
	Voitures.Reset();
	Suivis.Reset();
	Modeles.Reset();
	Modeles.SetNum(Donnees.Modeles.Num());
	ModelesRoues.Reset();
	ModelesRoues.SetNum(Donnees.Modeles.Num());
	Hasard.Initialize(20261111);
	// la caisse : glisse sans frotter sur le sol (ses pneus sont refaits par des forces) ; rebond de la matière « Car » du pack
	MatiereCaisse = NewObject<UPhysicalMaterial>(this, TEXT("HotPointCirculationCaisse"));
	MatiereCaisse->Friction = 0.f;
	MatiereCaisse->StaticFriction = 0.f;
	MatiereCaisse->bOverrideFrictionCombineMode = true;
	MatiereCaisse->FrictionCombineMode = EFrictionCombineMode::Min;
	const int32 Car = Donnees.IndexSurface(TEXT("Car"));
	MatiereCaisse->Restitution = Donnees.Surfaces.IsValidIndex(Car) ? Donnees.Surfaces[Car].Rebond : 0.3f;
	PreparerApparitions();
	// les feux de la carte montrent la phase (machines avec écran ; un acteur local, non répliqué)
	if (UWorld* W = GetWorld(); W && W->GetNetMode() != NM_DedicatedServer && Reseau.FeuxLieux.Num() > 0 && !Feux)
	{
		FActorSpawnParameters P;
		P.ObjectFlags |= RF_Transient;
		Feux = W->SpawnActor<AHotPointFeuxCirculation>(AHotPointFeuxCirculation::StaticClass(), FTransform::Identity, P);
		if (Feux)
		{
			const int32 Rattaches = Feux->Preparer(Reseau, Reseau.FeuxLieux, Reseau.FeuxLacets);
			UE_LOG(LogHotPointCirculation, Log, TEXT("Circulation : %d feux de la carte sur %d rattachés à une approche"), Rattaches, Reseau.FeuxLieux.Num());
		}
	}
	if (bServeur && !AbonnementCrime.IsValid())
	{
		if (UHotPointEvenements* Ev = UHotPointEvenements::Get(this))
		{
			AbonnementCrime = Ev->OnCrime.AddUObject(this, &UHotPointCirculationSousSysteme::SurCrime);
		}
	}
	bPret = true;
	UE_LOG(LogHotPointCirculation, Log, TEXT("Circulation : %d voies (%d d'apparition), %d carrefours, %d modèles, %d sols"),
		Reseau.NbVoies(), Reseau.VoiesApparition.Num(), Reseau.Carrefours.Num(), Donnees.Modeles.Num(), Donnees.Surfaces.Num());
	return true;
}

void UHotPointCirculationSousSysteme::Deinitialize()
{
	if (AbonnementCrime.IsValid())
	{
		if (UHotPointEvenements* Ev = UHotPointEvenements::Get(this))
		{
			Ev->OnCrime.Remove(AbonnementCrime);
		}
		AbonnementCrime.Reset();
	}
	Super::Deinitialize();
}

void UHotPointCirculationSousSysteme::SurCrime(const FHotPointCrime& Crime)
{
	if (Crime.Type == EHotPointTypeCrime::Tir)
	{
		Tirs.Add(Crime.Lieu);
	}
}

void UHotPointCirculationSousSysteme::PreparerApparitions()
{
	using namespace HotPointCircSSCalc;
	PointsApparition.Reset();
	CasesApparition.Reset();
	for (int32 V : Reseau.VoiesApparition)
	{
		const FHotPointCircVoie& Voie = Reseau.Voie(V);
		const FName Type = Reseau.NomsTypes.IsValidIndex(Voie.TypeRoute) ? Reseau.NomsTypes[Voie.TypeRoute] : NAME_None;
		const FHotPointCircTypeRoute* T = Donnees.TypeRoute(Type);
		const float Poids = T ? T->PoidsApparition : 1.f;
		for (float S = 1000.f; S < Voie.Longueur - 1000.f; S += PasApparition)
		{
			FVector Lieu, Dir;
			Reseau.Position(V, S, 0.f, Lieu, Dir);
			const int32 Index = PointsApparition.Add({ V, S, Lieu, Poids });
			CasesApparition.FindOrAdd(FIntPoint(FMath::FloorToInt(Lieu.X / CaseApparition), FMath::FloorToInt(Lieu.Y / CaseApparition))).Add(Index);
		}
	}
}

UStaticMesh* UHotPointCirculationSousSysteme::ChargerModele(int32 Modele)
{
	if (!Donnees.Modeles.IsValidIndex(Modele))
	{
		return nullptr;
	}
	if (!Modeles[Modele] && !Donnees.Modeles[Modele].Modele.IsEmpty())
	{
		FHotPointCircModele& M = Donnees.Modeles[Modele];
		Modeles[Modele] = LoadObject<UStaticMesh>(nullptr, *M.Modele);
		if (!Modeles[Modele])
		{
			// repli : la silhouette de la voiture garée du même type (SM_VN_Voiture_Citadine_1…), qui porte ses roues
			FString Type = M.Nom.ToString();
			Type = Type.Left(1) + Type.Mid(1).ToLower();
			const FString Secours = FString::Printf(TEXT("/Game/VilleNeuve/Modeles/SM_VN_Voiture_%s.SM_VN_Voiture_%s"), *Type, *Type);
			UE_LOG(LogHotPointCirculation, Warning, TEXT("Circulation : modèle introuvable %s ; repli sur %s"), *M.Modele, *Secours);
			Modeles[Modele] = LoadObject<UStaticMesh>(nullptr, *Secours);
			M.Modele = Modeles[Modele] ? Secours : FString();
			M.RoueModele.Reset();
		}
	}
	return Modeles[Modele];
}

UStaticMesh* UHotPointCirculationSousSysteme::ChargerRoue(int32 Modele)
{
	if (!Donnees.Modeles.IsValidIndex(Modele) || Donnees.Modeles[Modele].RoueModele.IsEmpty())
	{
		return nullptr;
	}
	if (!ModelesRoues[Modele])
	{
		ModelesRoues[Modele] = LoadObject<UStaticMesh>(nullptr, *Donnees.Modeles[Modele].RoueModele);
		if (!ModelesRoues[Modele])
		{
			Donnees.Modeles[Modele].RoueModele.Reset();
		}
	}
	return ModelesRoues[Modele];
}

USoundBase* UHotPointCirculationSousSysteme::GetSonKlaxon()
{
	if (!bSonKlaxonCherche)
	{
		bSonKlaxonCherche = true;
		const FString Chemin = Donnees.Texte(TEXT("klaxon_son"));
		if (!Chemin.IsEmpty())
		{
			SonKlaxon = LoadObject<USoundBase>(nullptr, *Chemin);
		}
	}
	return SonKlaxon;
}

void UHotPointCirculationSousSysteme::NoterSol(int32 Agent, const UPhysicalMaterial* Matiere)
{
	if (!Suivis.IsValidIndex(Agent))
	{
		return;
	}
	int32 Index = INDEX_NONE;
	if (Matiere)
	{
		FString Nom = Matiere->GetName();
		Nom.RemoveFromStart(TEXT("PhysicalMaterial_"));
		Index = Donnees.IndexSurface(FName(*Nom));
	}
	Suivis[Agent].SolSurface = Index;
}

bool UHotPointCirculationSousSysteme::EstUrgence(const AActor* Acteur) const
{
	const AHotPointVoiture* V = Cast<AHotPointVoiture>(Acteur);
	if (!V)
	{
		return false;
	}
	// la sirène de S1 (répliquée sur chaque voiture)
	if (const UHotPointSonVoiture* Son = V->GetSon())
	{
		if (Son->GetSirene() != EHotPointSirene::Eteinte)
		{
			return true;
		}
	}
	return V->EstPolice() && V->GetTableau().bPiloteAuto;
}

AHotPointVoitureCirculation* UHotPointCirculationSousSysteme::GetVoiture(int32 Agent) const
{
	return Voitures.IsValidIndex(Agent) ? Voitures[Agent].Get() : nullptr;
}

int32 UHotPointCirculationSousSysteme::Apparaitre(int32 Voie, float S, float V, int32 Modele)
{
	UWorld* W = GetWorld();
	if (!bPret || !W || !Reseau.Voies.IsValidIndex(Voie))
	{
		return INDEX_NONE;
	}
	if (!Donnees.Modeles.IsValidIndex(Modele))
	{
		float Total = 0.f;
		for (const FHotPointCircModele& M : Donnees.Modeles)
		{
			Total += M.Poids;
		}
		float Tirage = Hasard.FRand() * Total;
		Modele = Donnees.Modeles.Num() - 1;
		for (int32 K = 0; K < Donnees.Modeles.Num(); ++K)
		{
			Tirage -= Donnees.Modeles[K].Poids;
			if (Tirage <= 0.f)
			{
				Modele = K;
				break;
			}
		}
	}
	const FHotPointCircModele& M = Donnees.Modeles[Modele];
	FHotPointApparenceCirculation Apparence;
	Apparence.Modele = static_cast<uint8>(Modele);
	if (M.Teintes != TEXT("FIXE"))
	{
		TArray<int32> Choix;
		TArray<FString> Noms;
		M.Teintes.ParseIntoArray(Noms, TEXT("|"));
		for (int32 K = 0; K < Donnees.Teintes.Num(); ++K)
		{
			const bool bListe = Noms.Contains(Donnees.Teintes[K].Nom.ToString());
			if ((M.Teintes == TEXT("COMMUNES") && Donnees.Teintes[K].bCommune) || bListe)
			{
				Choix.Add(K);
			}
		}
		if (Choix.Num() > 0)
		{
			Apparence.Teinte = static_cast<uint8>(Choix[Hasard.RandRange(0, Choix.Num() - 1)]);
		}
	}
	// saleté : comme le trafic du pack (DirtM x hasard), plus ou moins sale
	Apparence.Salete = static_cast<uint8>(Hasard.RandRange(0, 120));

	const int32 Agent = Simulation.Ajouter(Voie, S, V, M, Modele, ProchaineGraine++);
	Apparence.Numero = Simulation.Agents[Agent].Id; // unique pour toute la partie (un index d'agent est repris après un retrait)
	Apparence.Empreinte = Reseau.Empreinte;
	if (Voitures.Num() <= Agent)
	{
		Voitures.SetNum(Agent + 1);
		Suivis.SetNum(Agent + 1);
	}
	Suivis[Agent] = FSuivi();
	FVector Lieu, Dir;
	Simulation.Pose(Simulation.Agents[Agent], Lieu, Dir);
	const FTransform Place(Dir.Rotation(), Lieu + FVector(0.f, 0.f, M.HauteurM * 50.f));
	AHotPointVoitureCirculation* Voiture = W->SpawnActorDeferred<AHotPointVoitureCirculation>(AHotPointVoitureCirculation::StaticClass(), Place,
		nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Voiture)
	{
		Simulation.Retirer(Agent);
		return INDEX_NONE;
	}
	Voiture->Preparer(Agent, Apparence, M, MatiereCaisse);
	Voiture->FinishSpawning(Place);
	Voitures[Agent] = Voiture;
	Voiture->PoserSurVoie(Lieu, Dir);
	++NbApparitions;
	return Agent;
}

void UHotPointCirculationSousSysteme::MettreEnPhysique(int32 I, const FVector& Vitesse, AActor* VoitureJoueur)
{
	FHotPointCircAgent& G = Simulation.Agents[I];
	AHotPointVoitureCirculation* Voiture = GetVoiture(I);
	if (!G.bActif || G.Etat != EHotPointCircEtat::Roule || !Voiture)
	{
		return;
	}
	const float ArretChoc = Donnees.Valeur(TEXT("choc_arret_s"), 4.f);
	Simulation.Sortir(I);
	Voiture->PasserEnPhysique(Vitesse);
	FSuivi& Su = Suivis[I];
	Su.EnPhysique = 0.f;
	Su.ApresChoc = ArretChoc;
	Su.SansJoueur = 0.f;
	Su.Retournee = 0.f;
	G.Detresse = ArretChoc;
	if (G.ReposKlaxon <= 0.f)
	{
		++G.Klaxons;
		G.ReposKlaxon = Params.KlaxonRepos;
	}
	++NbPassagesPhysique;
	// pour la chaleur ou la piste : un choc entre une voiture de joueur et la circulation (aucun crime en soi : c'est le témoin ou la
	// police qui le signale, comme dans GTA V)
	OnChocCirculation.Broadcast(Voiture, VoitureJoueur);
}

void UHotPointCirculationSousSysteme::ChocImprevu(int32 Agent, AActor* VoitureJoueur)
{
	if (!bServeur || !Simulation.Agents.IsValidIndex(Agent))
	{
		return;
	}
	const FHotPointCircAgent& G = Simulation.Agents[Agent];
	if (const AHotPointVoitureCirculation* V = GetVoiture(Agent))
	{
		MettreEnPhysique(Agent, V->GetActorForwardVector() * G.V, VoitureJoueur);
		++NbChocsImprevus;
	}
}

void UHotPointCirculationSousSysteme::Retirer(int32 Agent)
{
	if (!Simulation.Agents.IsValidIndex(Agent) || !Simulation.Agents[Agent].bActif)
	{
		return;
	}
	Simulation.Retirer(Agent);
	if (AHotPointVoitureCirculation* V = GetVoiture(Agent))
	{
		V->Destroy();
	}
	Voitures[Agent] = nullptr;
	Suivis[Agent] = FSuivi();
	++NbRetraits;
}

void UHotPointCirculationSousSysteme::Retenir(int32 Agent, float DureeS)
{
	if (bServeur && Simulation.Agents.IsValidIndex(Agent) && Simulation.Agents[Agent].bActif)
	{
		Simulation.Agents[Agent].Retenue = FMath::Max(Simulation.Agents[Agent].Retenue, DureeS);
	}
}

AHotPointVoiture* UHotPointCirculationSousSysteme::ServeurVider(AHotPointVoitureCirculation* V, AActor* Auteur, float Blessure)
{
	UWorld* W = GetWorld();
	const int32 Agent = V ? V->GetAgent() : INDEX_NONE;
	if (!bServeur || !W || !V || GetVoiture(Agent) != V || !Donnees.Modeles.IsValidIndex(V->GetApparence().Modele))
	{
		return nullptr;
	}
	const FName Type = Donnees.Modeles[V->GetApparence().Modele].Nom;
	FName Ligne;
	for (const auto& Paire : HotPointCarrosserie::Legeres())
	{
		if (Paire.Value.TypeGaree == Type)
		{
			Ligne = Paire.Key;
			break;
		}
	}
	if (Ligne.IsNone())
	{
		return nullptr;
	}
	const FVector Avant = V->GetActorForwardVector();
	const float VitesseCmS = V->EstEnPhysique() ? static_cast<float>(FVector::DotProduct(V->GetVelocity(), Avant)) : Simulation.Agents[Agent].V;
	const FVector Sol = V->GetActorLocation() - V->GetActorUpVector() * V->GetDemiCaisse().Z;
	const FTransform Pose(FRotator(V->GetActorRotation().Pitch, V->GetActorRotation().Yaw, 0.f), Sol + V->GetActorUpVector() * 58.0);
	const uint8 Teinte = V->GetApparence().Teinte;
	const float Proprete = 1.f - V->GetApparence().Salete / 255.f;
	Retirer(Agent);
	AHotPointVoiture* N = W->SpawnActorDeferred<AHotPointVoiture>(AHotPointVoiture::StaticClass(), Pose, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!N)
	{
		return nullptr;
	}
	N->bGaree = false;
	N->bModeleDeRue = true;
	N->bVolDiscret = true; // son conducteur est là : c'est lui qui appelle, pas l'antivol
	if (Donnees.Teintes.IsValidIndex(Teinte))
	{
		N->TeinteRue = Donnees.Teintes[Teinte].Couleur;
		N->TeinteRue.A = Proprete;
	}
	N->PreparerModele(Ligne);
	N->FinishSpawning(Pose);
	if (!IsValid(N) || !N->EstVoitureValide())
	{
		if (IsValid(N)) { N->Destroy(); }
		return nullptr;
	}
	N->Teleporter(Pose, VitesseCmS);
	if (Blessure > 0.f)
	{
		Blesses.Add({ N, Auteur, Blessure, W->GetTimeSeconds() });
	}
	else
	{
		SortirConducteur(N, Auteur, 0.f);
	}
	UE_LOG(LogHotPoint, Log, TEXT("Circulation : %s (%s) n'a plus de conducteur (%s, %.0f km/h)"), *N->GetName(), *Type.ToString(), Blessure > 0.f ? TEXT("touché") : TEXT("sorti"), VitesseCmS * 0.036f);
	return N;
}

void UHotPointCirculationSousSysteme::SortirConducteur(AHotPointVoiture* V, AActor* Auteur, float Blessure)
{
	UHotPointFoule* Foule = UHotPointFoule::Get(this);
	UWorld* W = GetWorld();
	if (!Foule || !W || !V)
	{
		return;
	}
	// à sa portière, à gauche ; contre un mur, de l'autre côté
	const FVector Bas = V->GetActorTransform().TransformPosition(V->GetSolSousCentreLocal());
	FVector Ou = Bas;
	for (const double Cote : { -1.0, 1.0 })
	{
		Ou = Bas + V->GetActorRightVector() * (Cote * (V->DemiBoiteCm.Y + 75.0));
		FCollisionQueryParams Q(SCENE_QUERY_STAT(ConducteurSort), false, V);
		if (!W->OverlapBlockingTestByChannel(Ou + FVector(0.0, 0.0, 110.0), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(32.f, 80.f), Q))
		{
			break;
		}
	}
	AHotPointCivil* C = Foule->FaireDescendre(Ou, V->GetActorRotation().Yaw - 90.f);
	if (!C)
	{
		return;
	}
	if (Blessure > 0.f)
	{
		FHitResult H;
		H.Location = H.ImpactPoint = C->GetActorLocation() + FVector(0.0, 0.0, 50.0);
		C->RecevoirBalle(Blessure, Auteur, H);
	}
	else if (AHotPointCivilIA* IA = Cast<AHotPointCivilIA>(C->GetController()))
	{
		IA->Entendre(C->GetActorLocation(), Auteur, false, true);
	}
}

void UHotPointCirculationSousSysteme::RemettreMesures()
{
	TempsMoyenMs = TempsMaxMs = 0.0;
	NbImagesMesurees = 0;
	NbApparitions = NbRetraits = NbPassagesPhysique = NbRetoursVoie = NbAccidents = NbEnvois = NbPhysiqueMax = 0;
}

void UHotPointCirculationSousSysteme::LireMeteo(double Maintenant)
{
	if (Maintenant < ProchaineMeteo)
	{
		return;
	}
	ProchaineMeteo = Maintenant + 1.0;
	if (!Ciel.IsValid())
	{
		for (TActorIterator<AHotPointCiel> It(GetWorld()); It; ++It)
		{
			Ciel = *It;
			break;
		}
	}
	if (const AHotPointCiel* C = Cast<AHotPointCiel>(Ciel.Get()))
	{
		Mouille = FMath::Clamp(C->MeteoActuelle().Humidite, 0.f, 1.f);
		const float Heure = C->HeureActuelle();
		bNuit = Heure < 7.f || Heure > 20.5f;
	}
}

void UHotPointCirculationSousSysteme::ListerJoueurs(TArray<FHotPointCircJoueur>& Joueurs) const
{
	Joueurs.Reset();
	if (JoueursFictifs.Num() > 0)
	{
		Joueurs = JoueursFictifs;
		return;
	}
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		if (!PC)
		{
			continue;
		}
		// la vue du joueur : sa caméra (envoyée par son client au serveur, comme pour la pertinence réseau) ; caméra libre en voiture,
		// spectateur ou joueur à terre compris
		FVector Oeil;
		FRotator Vue;
		PC->GetPlayerViewPoint(Oeil, Vue);
		FHotPointCircJoueur J;
		J.Lieu = PC->GetPawn() ? PC->GetPawn()->GetActorLocation() : Oeil;
		J.Regard = Vue.Vector();
		Joueurs.Add(J);
	}
}

void UHotPointCirculationSousSysteme::ListerObstacles(TArray<FHotPointCircObstacle>& Obstacles) const
{
	Obstacles.Reset();
	UWorld* W = GetWorld();
	for (TActorIterator<AHotPointVoiture> It(W); It; ++It)
	{
		const AHotPointVoiture* V = *It;
		FHotPointCircObstacle O;
		O.Lieu = V->GetActorLocation();
		O.Vitesse = V->GetVelocity();
		O.Avant = V->GetActorForwardVector();
		O.DemiLongueur = static_cast<float>(V->DemiBoiteCm.X);
		O.DemiLargeur = static_cast<float>(V->DemiBoiteCm.Y);
		O.bUrgence = EstUrgence(V);
		O.bVoitureJoueur = HotPointActeur::Conducteur(V) != nullptr || V->GetTableau().bPiloteAuto;
		Obstacles.Add(O);
	}
	for (TActorIterator<ACharacter> It(W); It; ++It)
	{
		const ACharacter* C = *It;
		if (C->GetAttachParentActor() || C->IsHidden())
		{
			continue; // assis dans une voiture
		}
		FHotPointCircObstacle O;
		O.bPieton = true;
		O.Lieu = C->GetActorLocation();
		O.Vitesse = C->GetVelocity();
		O.Avant = C->GetActorForwardVector();
		const float R = C->GetCapsuleComponent() ? C->GetCapsuleComponent()->GetScaledCapsuleRadius() : 40.f;
		O.DemiLongueur = O.DemiLargeur = R + 10.f;
		Obstacles.Add(O);
	}
	// le ruban d'une scène de crime (S4, UHotPointIndices) : la circulation s'arrête devant ou le contourne, comme devant un barrage
	if (const UHotPointIndices* Indices = UHotPointIndices::Get(this))
	{
		for (const AHotPointIndicesPerimetre* P : Indices->GetPerimetres())
		{
			if (!P)
			{
				continue;
			}
			FHotPointCircObstacle O;
			O.Lieu = P->GetActorLocation();
			O.Avant = FVector::ForwardVector;
			O.DemiLongueur = O.DemiLargeur = P->RayonCm;
			Obstacles.Add(O);
		}
	}
	for (int32 I = 0; I < Simulation.Agents.Num(); ++I)
	{
		const FHotPointCircAgent& G = Simulation.Agents[I];
		const AHotPointVoitureCirculation* V = GetVoiture(I);
		if (!G.bActif || G.Etat == EHotPointCircEtat::Roule || !V)
		{
			continue;
		}
		FHotPointCircObstacle O;
		O.Lieu = V->GetActorLocation();
		O.Vitesse = V->GetVelocity();
		O.Avant = V->GetActorForwardVector();
		O.DemiLongueur = V->GetDemiCaisse().X;
		O.DemiLargeur = V->GetDemiCaisse().Y;
		O.Agent = I;
		Obstacles.Add(O);
	}
}

bool UHotPointCirculationSousSysteme::EstVue(const FVector& Lieu, const TArray<FHotPointCircJoueur>& Joueurs, float DistanceVue) const
{
	const float Cos = FMath::Cos(FMath::DegreesToRadians(Donnees.Valeur(TEXT("vue_demi_angle_deg"), 70.f)));
	const float VueToujours = Donnees.Valeur(TEXT("vue_toujours_m"), 40.f) * 100.f;
	for (const FHotPointCircJoueur& J : Joueurs)
	{
		const FVector D = Lieu - J.Lieu;
		const float Dist = D.Size();
		if (Dist < VueToujours)
		{
			return true;
		}
		if (Dist < DistanceVue && FVector::DotProduct(D / Dist, J.Regard.GetSafeNormal()) > Cos)
		{
			return true;
		}
	}
	return false;
}

void UHotPointCirculationSousSysteme::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UWorld* W = GetWorld();
	if (!bPret || !W)
	{
		return;
	}
	GererHorloges(W);
	const double Maintenant = MaintenantServeur();
	// l'horloge des voitures : sur le serveur, son heure ; chez un client, l'heure du serveur + un demi aller-retour, suivie en douceur
	// (le moteur la recale à chaque réception : sans lissage, toutes les voitures sautaient avec elle)
	if (bServeur || !bHorlogeConnue || FMath::Abs(Maintenant - HorlogeLissee) > 0.5)
	{
		HorlogeLissee = Maintenant;
		bHorlogeConnue = true;
	}
	else
	{
		HorlogeLissee += DeltaTime;
		HorlogeLissee += (Maintenant - HorlogeLissee) * FMath::Min(1.0, static_cast<double>(DeltaTime) * 2.0);
	}
	TempsMondeHorloge = W->GetTimeSeconds();
	LireMeteo(Maintenant);
	if (Feux && Maintenant >= ProchainsFeux)
	{
		ProchainsFeux = Maintenant + 0.1;
		Feux->MettreAJour(Reseau, Maintenant, Params.FeuVert, Params.FeuJaune, Params.FeuDegagement);
	}
	if (!bServeur)
	{
		return;
	}
	const uint64 Debut = FPlatformTime::Cycles64();
	const float Dt = FMath::Min(DeltaTime, 0.1f);

	TArray<FHotPointCircJoueur> Joueurs;
	ListerJoueurs(Joueurs);
	ListerObstacles(ObstaclesImage);
	const TArray<FHotPointCircObstacle>& Obstacles = ObstaclesImage;

	// adhérence de chaque voiture : son sol (rayon de la voiture, sinon le sol de sa route) et la pluie
	for (int32 I = 0; I < Simulation.Agents.Num(); ++I)
	{
		FHotPointCircAgent& G = Simulation.Agents[I];
		if (G.bActif && Suivis.IsValidIndex(I))
		{
			const int32 Sol = Suivis[I].SolSurface != INDEX_NONE ? Suivis[I].SolSurface
				: (Reseau.Voies.IsValidIndex(G.Voie) ? Reseau.Voie(G.Voie).Surface : INDEX_NONE);
			G.Adherence = Donnees.Adherence(Sol, Mouille);
		}
	}

	// les zones barrées (rubans de S4) pour le choix des chemins
	{
		TArray<FVector4> Zones;
		if (const UHotPointIndices* Indices = UHotPointIndices::Get(this))
		{
			for (const AHotPointIndicesPerimetre* P : Indices->GetPerimetres())
			{
				if (P)
				{
					const FVector L = P->GetActorLocation();
					Zones.Add(FVector4(L.X, L.Y, L.Z, P->RayonCm));
				}
			}
		}
		Simulation.DefinirBarrages(Zones);
	}
	// 27/12 : un conducteur touché : sa voiture ralentit, puis il en sort
	for (int32 I = Blesses.Num() - 1; I >= 0; --I)
	{
		const FBlesse B = Blesses[I];
		AHotPointVoiture* V = B.Voiture.Get();
		const bool bArretee = V && V->GetVitesseSolKmh() < 4.f;
		if (V && !V->GetController() && !bArretee && W->GetTimeSeconds() - B.Depuis < 8.0)
		{
			FHotPointEntreesVoiture Touches;
			Touches.Frein = V->GetVitesseKmh() > 6.f ? 0.5f : 0.f;
			Touches.bFreinMain = Touches.Frein <= 0.f;
			V->DefinirEntrees(Touches);
			continue;
		}
		Blesses.RemoveAt(I);
		if (V)
		{
			V->DefinirEntrees(FHotPointEntreesVoiture());
			V->RendreLeClavier();
			SortirConducteur(V, B.Auteur.Get(), B.Degats);
		}
	}
	GererPhysique(Dt, Joueurs);
	Simulation.Avancer(Dt, Maintenant, Obstacles, Tirs);
	Tirs.Reset();
	GererApparitions(Dt, Joueurs);
	PoserEtEnvoyer(Maintenant);

	const double Ms = FPlatformTime::ToMilliseconds64(FPlatformTime::Cycles64() - Debut);
	++NbImagesMesurees;
	TempsMoyenMs += (Ms - TempsMoyenMs) / static_cast<double>(NbImagesMesurees);
	TempsMaxMs = FMath::Max(TempsMaxMs, Ms);
}

void UHotPointCirculationSousSysteme::GererPhysique(float Dt, const TArray<FHotPointCircJoueur>& Joueurs)
{
	using namespace HotPointCircSSCalc;
	UWorld* W = GetWorld();
	const float RayonChoc = Donnees.Valeur(TEXT("choc_rayon_m"), 25.f) * 100.f;
	const float TTC = Donnees.Valeur(TEXT("choc_ttc_s"), 0.35f);
	const int32 PhysiqueMax = FMath::RoundToInt(Donnees.Valeur(TEXT("physique_max"), 20.f));
	const float Retour = Donnees.Valeur(TEXT("physique_retour_s"), 2.f);
	const float PhysiqueLibre = Donnees.Valeur(TEXT("physique_libre_m"), 20.f) * 100.f;
	const float RetourneeMax = Donnees.Valeur(TEXT("retournee_s"), 3.f);
	const float PhysiqueDureeMax = Donnees.Valeur(TEXT("physique_max_s"), 12.f);

	struct FVoitureJoueur { FVector Lieu, Vitesse, Avant; float L, Wd; TWeakObjectPtr<AActor> Acteur; };
	TArray<FVoitureJoueur> VJ;
	for (TActorIterator<AHotPointVoiture> It(W); It; ++It)
	{
		const AHotPointVoiture* V = *It;
		VJ.Add({ V->GetActorLocation(), V->GetVelocity(), V->GetActorForwardVector(), static_cast<float>(V->DemiBoiteCm.X), static_cast<float>(V->DemiBoiteCm.Y),
			TWeakObjectPtr<AActor>(const_cast<AHotPointVoiture*>(V)) });
	}
	int32 NbPhysique = 0;
	for (const FHotPointCircAgent& G : Simulation.Agents)
	{
		NbPhysique += (G.bActif && G.Etat != EHotPointCircEtat::Roule) ? 1 : 0;
	}

	for (int32 I = 0; I < Simulation.Agents.Num(); ++I)
	{
		FHotPointCircAgent& G = Simulation.Agents[I];
		AHotPointVoitureCirculation* Voiture = GetVoiture(I);
		if (!G.bActif || !Voiture)
		{
			continue;
		}
		FSuivi& Su = Suivis[I];
		const FVector Centre = Voiture->GetActorLocation();
		const FVector Demi = Voiture->GetDemiCaisse();
		if (G.Etat == EHotPointCircEtat::Roule)
		{
			// un choc à venir avec une voiture de joueur (rectangles des caisses, maintenant et jusqu'à TTC) : physique avant le contact
			const FVector MonAvant = Voiture->GetActorForwardVector();
			const FVector MaVitesse = MonAvant * G.V;
			for (const FVoitureJoueur& J : VJ)
			{
				if (FVector::Dist2D(J.Lieu, Centre) <= RayonChoc
					&& ChocAVenir(Centre, MonAvant, MaVitesse, Demi, J.Lieu, J.Avant, J.Vitesse, FVector(J.L, J.Wd, 100.f), TTC))
				{
					MettreEnPhysique(I, MaVitesse, J.Acteur.Get());
					++NbPhysique;
					break;
				}
			}
			continue;
		}

		// en physique (ou accidentée) : les pneus freinent et tiennent la voiture (forces, comme le trafic du pack, pile P)
		Su.EnPhysique += Dt;
		Su.ApresChoc = FMath::Max(0.f, Su.ApresChoc - Dt);
		G.Detresse = FMath::Max(G.Detresse, 1.f);
		UBoxComponent* Corps = Voiture->GetCorps();
		const FVector Avant = Voiture->GetActorForwardVector().GetSafeNormal2D();
		const FVector Droite(-Avant.Y, Avant.X, 0.f);
		const FVector Haut = Voiture->GetActorUpVector();
		const FVector Vit = Corps->GetPhysicsLinearVelocity();
		FHitResult Hit;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(HotPointCirculationPneus), false, Voiture);
		const bool bAuSol = W->LineTraceSingleByObjectType(Hit, Centre, Centre - FVector(0.f, 0.f, Demi.Z + 40.f), FCollisionObjectQueryParams(ECC_WorldStatic), Q);
		const bool bDebout = Haut.Z > 0.7f;
		if (bAuSol && bDebout)
		{
			const float Mu = G.Adherence * 981.f;
			const float VAvant = FVector::DotProduct(Vit, Avant);
			const float VCote = FVector::DotProduct(Vit, Droite);
			const float ALong = FMath::Clamp(-VAvant / 0.6f, -0.8f * Mu, 0.8f * Mu);
			const float ACote = FMath::Clamp(-VCote / 0.15f, -Mu, Mu);
			Corps->AddForce(Avant * ALong + Droite * ACote, NAME_None, true);
			const float Lacet = Corps->GetPhysicsAngularVelocityInRadians().Z;
			Corps->AddTorqueInRadians(FVector(0.f, 0.f, FMath::Clamp(-Lacet / 0.3f, -3.f, 3.f)), NAME_None, true);
		}
		Su.Retournee = bDebout ? 0.f : Su.Retournee + Dt;
		bool bJoueurPres = false;
		for (const FVoitureJoueur& J : VJ)
		{
			if (FVector::Dist(J.Lieu, Centre) < PhysiqueLibre)
			{
				bJoueurPres = true;
				break;
			}
		}
		for (const FHotPointCircObstacle& O : ObstaclesImage)
		{
			if (O.Agent != I && FVector::Dist(O.Lieu, Centre) < 800.f)
			{
				bJoueurPres = true; // un personnage ou une autre voiture contre elle : elle ne se remet pas encore sur sa voie
				break;
			}
		}
		Su.SansJoueur = bJoueurPres ? 0.f : Su.SansJoueur + Dt;
		if (G.Etat == EHotPointCircEtat::Physique)
		{
			if (Su.ApresChoc <= 0.f && Su.SansJoueur >= Retour && bAuSol && bDebout && Vit.Size() < 300.f)
			{
				const FVector Sol = Centre - Haut * Demi.Z;
				if (Simulation.Reprendre(I, Sol, Avant, FVector::DotProduct(Vit, Avant)))
				{
					Voiture->RevenirSurVoie();
					Su.EnPhysique = 0.f;
					++NbRetoursVoie;
					continue;
				}
			}
			if (Su.Retournee > RetourneeMax || Su.EnPhysique > PhysiqueDureeMax)
			{
				Simulation.Accidenter(I);
				++NbAccidents;
			}
		}
	}
	int32 Compte = 0;
	for (const FHotPointCircAgent& G : Simulation.Agents)
	{
		Compte += (G.bActif && G.Etat != EHotPointCircEtat::Roule) ? 1 : 0;
	}
	for (int32 I = 0; I < Simulation.Agents.Num() && Compte > PhysiqueMax; ++I)
	{
		const FHotPointCircAgent& G = Simulation.Agents[I];
		const AHotPointVoitureCirculation* V = GetVoiture(I);
		if (G.bActif && G.Etat != EHotPointCircEtat::Roule && V && !EstVue(V->GetActorLocation(), Joueurs, Donnees.Valeur(TEXT("retrait_hors_vue_m"), 240.f) * 100.f))
		{
			Retirer(I);
			--Compte;
		}
	}
	NbPhysiqueMax = FMath::Max(NbPhysiqueMax, Compte);
}

void UHotPointCirculationSousSysteme::GererApparitions(float Dt, const TArray<FHotPointCircJoueur>& Joueurs)
{
	using namespace HotPointCircSSCalc;
	const bool bActif = bActifManuel && Donnees.Valeur(TEXT("actif"), 1.f) > 0.5f && VoituresParJoueur > 0 && PlafondServeur > 0;
	const float AppMin = Donnees.Valeur(TEXT("apparition_min_m"), 90.f) * 100.f;
	const float AppMax = Donnees.Valeur(TEXT("apparition_max_m"), 230.f) * 100.f;
	const float AppVue = Donnees.Valeur(TEXT("apparition_vue_m"), 170.f) * 100.f;
	const float RetraitLoin = Donnees.Valeur(TEXT("retrait_m"), 320.f) * 100.f;
	const float RetraitHorsVue = Donnees.Valeur(TEXT("retrait_hors_vue_m"), 240.f) * 100.f;
	const float EcartApparition = Donnees.Valeur(TEXT("ecart_apparition_m"), 20.f) * 100.f;
	const float RetraitAccident = Donnees.Valeur(TEXT("accidentee_retrait_s"), 25.f);
	const int32 Cible = (bActif && Joueurs.Num() > 0) ? FMath::Min(PlafondServeur, VoituresParJoueur * Joueurs.Num()) : 0;

	// ---- retraits
	int32 Actifs = Simulation.NbActifs();
	for (int32 I = 0; I < Simulation.Agents.Num(); ++I)
	{
		const FHotPointCircAgent& G = Simulation.Agents[I];
		const AHotPointVoitureCirculation* V = GetVoiture(I);
		if (!G.bActif)
		{
			continue;
		}
		const FVector Lieu = V ? V->GetActorLocation() : FVector::ZeroVector;
		float DMin = TNumericLimits<float>::Max();
		for (const FHotPointCircJoueur& J : Joueurs)
		{
			DMin = FMath::Min(DMin, static_cast<float>(FVector::Dist(Lieu, J.Lieu)));
		}
		const bool bVue = EstVue(Lieu, Joueurs, RetraitHorsVue);
		FSuivi& Su = Suivis[I];
		Su.HorsVue = bVue ? 0.f : Su.HorsVue + Dt;
		bool bRetirer = !bActif || !V || Joueurs.Num() == 0 || DMin > RetraitLoin || (DMin > RetraitHorsVue && Su.HorsVue > 3.f);
		bRetirer |= G.Etat == EHotPointCircEtat::Accidentee && (Su.HorsVue > 1.f || Su.EnPhysique > RetraitAccident);
		bRetirer |= G.Etat == EHotPointCircEtat::Roule && G.TempsArret > Donnees.Valeur(TEXT("arret_retrait_s"), 90.f) && Su.HorsVue > 2.f;
		bRetirer |= Actifs > Cible && Su.HorsVue > 2.f && DMin > AppMin;
		if (bRetirer)
		{
			Retirer(I);
			--Actifs;
		}
	}
	if (Cible <= 0)
	{
		return;
	}

	// ---- apparitions : au joueur qui en a le moins autour de lui, hors de sa vue
	CreditApparitions = FMath::Min(3.f, CreditApparitions + Dt * Donnees.Valeur(TEXT("apparitions_par_seconde"), 5.f));
	while (CreditApparitions >= 1.f && Simulation.NbActifs() < Cible)
	{
		TArray<int32> Compte;
		Compte.SetNumZeroed(Joueurs.Num());
		for (int32 I = 0; I < Simulation.Agents.Num(); ++I)
		{
			const AHotPointVoitureCirculation* V = GetVoiture(I);
			if (!Simulation.Agents[I].bActif || !V)
			{
				continue;
			}
			for (int32 J = 0; J < Joueurs.Num(); ++J)
			{
				Compte[J] += FVector::Dist(V->GetActorLocation(), Joueurs[J].Lieu) < AppMax ? 1 : 0;
			}
		}
		int32 Pauvre = INDEX_NONE;
		for (int32 J = 0; J < Joueurs.Num(); ++J)
		{
			if (Compte[J] < VoituresParJoueur && (Pauvre == INDEX_NONE || Compte[J] < Compte[Pauvre]))
			{
				Pauvre = J;
			}
		}
		if (Pauvre == INDEX_NONE)
		{
			break;
		}
		CreditApparitions -= 1.f;
		const FVector Centre = Joueurs[Pauvre].Lieu;
		TArray<int32> Candidats;
		const int32 R = FMath::CeilToInt(AppMax / CaseApparition);
		const FIntPoint C0(FMath::FloorToInt(Centre.X / CaseApparition), FMath::FloorToInt(Centre.Y / CaseApparition));
		for (int32 X = -R; X <= R; ++X)
		{
			for (int32 Y = -R; Y <= R; ++Y)
			{
				if (const TArray<int32>* Case = CasesApparition.Find(C0 + FIntPoint(X, Y)))
				{
					for (int32 P : *Case)
					{
						const float D = FVector::Dist(PointsApparition[P].Lieu, Centre);
						if (D >= AppMin && D <= AppMax)
						{
							Candidats.Add(P);
						}
					}
				}
			}
		}
		bool bPose = false;
		for (int32 Essai = 0; Essai < 16 && Candidats.Num() > 0 && !bPose; ++Essai)
		{
			const FPointApparition& P = PointsApparition[Candidats[Hasard.RandRange(0, Candidats.Num() - 1)]];
			if (Hasard.FRand() > P.Poids / 1.6f)
			{
				continue; // les grands axes d'abord (poids d'apparition du type de route)
			}
			bool bLoin = true;
			for (const FHotPointCircJoueur& J : Joueurs)
			{
				if (FVector::Dist(P.Lieu, J.Lieu) < AppMin)
				{
					bLoin = false;
					break;
				}
			}
			if (!bLoin || EstVue(P.Lieu, Joueurs, AppVue) || !Simulation.PlaceLibre(P.Voie, P.S, EcartApparition))
			{
				continue;
			}
			bool bEncombre = false;
			for (const FHotPointCircObstacle& O : ObstaclesImage)
			{
				if (FVector::Dist(O.Lieu, P.Lieu) < EcartApparition)
				{
					bEncombre = true;
					break;
				}
			}
			if (bEncombre)
			{
				continue;
			}
			const float VRoute = Reseau.Voie(P.Voie).VitesseMax;
			bPose = Apparaitre(P.Voie, P.S, VRoute * Hasard.FRandRange(Donnees.Valeur(TEXT("apparition_vitesse_min"), 0.6f),
				Donnees.Valeur(TEXT("apparition_vitesse_max"), 0.9f))) != INDEX_NONE;
		}
		if (!bPose)
		{
			break;
		}
	}
}

void UHotPointCirculationSousSysteme::PoserEtEnvoyer(double Maintenant)
{
	const float ErreurEnvoi = Donnees.Valeur(TEXT("erreur_envoi_cm"), 30.f);
	for (int32 I = 0; I < Simulation.Agents.Num(); ++I)
	{
		const FHotPointCircAgent& G = Simulation.Agents[I];
		AHotPointVoitureCirculation* Voiture = GetVoiture(I);
		if (!G.bActif || !Voiture)
		{
			continue;
		}
		FHotPointEtatCirculation E;
		E.Temps = Maintenant;
		E.Klaxons = G.Klaxons;
		E.Feux = (G.bFrein ? 1 : 0) | (G.Clignotant < 0 ? 2 : 0) | (G.Clignotant > 0 ? 4 : 0) | (G.Detresse > 0.f ? 8 : 0);
		if (G.Etat == EHotPointCircEtat::Roule)
		{
			FVector Lieu, Dir;
			Simulation.Pose(G, Lieu, Dir);
			if (Voiture->EstEnPhysique())
			{
				Voiture->RevenirSurVoie();
			}
			Voiture->PoserSurVoie(Lieu, Dir);
			E.Mode = 0;
			E.Voie = G.Voie;
			E.Suivante = G.Route.Num() > 0 ? G.Route[0] : INDEX_NONE;
			E.S = G.S;
			E.V = G.V;
			E.A = G.A;
			E.Decalage = G.Decalage;
			E.DecalageCible = G.DecalageCible;
			// pour un client dont le réseau de voies diffère (repli) : lieu, rotation et vitesse aussi
			E.Lieu = Voiture->GetActorLocation();
			E.Rotation = Voiture->GetActorRotation();
			E.Vitesse = Dir * G.V;
		}
		else
		{
			E.Mode = G.Etat == EHotPointCircEtat::Physique ? 1 : 2;
			E.Lieu = Voiture->GetActorLocation();
			E.Rotation = Voiture->GetActorRotation();
			E.Vitesse = Voiture->GetVelocity();
		}
		FSuivi& Su = Suivis[I];
		bool bEnvoyer = !Su.bEnvoye || E.Mode != Su.Envoye.Mode || E.Feux != Su.Envoye.Feux || E.Klaxons != Su.Envoye.Klaxons
			|| Maintenant - Su.DernierEnvoi > 2.0;
		if (!bEnvoyer && E.Mode == 0)
		{
			int32 VoiePredite;
			float SPredite, DecPredit;
			AHotPointVoitureCirculation::Predire(Reseau, Su.Envoye, Maintenant, VoiePredite, SPredite, DecPredit);
			bEnvoyer = VoiePredite != E.Voie || FMath::Abs(SPredite - E.S) > ErreurEnvoi || FMath::Abs(DecPredit - E.Decalage) > 20.f
				|| E.Suivante != Su.Envoye.Suivante || E.DecalageCible != Su.Envoye.DecalageCible;
		}
		else if (!bEnvoyer)
		{
			bEnvoyer = Maintenant - Su.DernierEnvoi >= 0.05;
		}
		if (bEnvoyer)
		{
			Voiture->Publier(E);
			Su.Envoye = E;
			Su.bEnvoye = true;
			Su.DernierEnvoi = Maintenant;
			++NbEnvois;
		}
	}
}
