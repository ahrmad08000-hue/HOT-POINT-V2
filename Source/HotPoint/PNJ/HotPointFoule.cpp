// La foule des civils : voir HotPointFoule.h

#include "PNJ/HotPointFoule.h"
#include "Ambiance/HotPointAmbianceDonnees.h"
#include "Player/HotPointActeur.h"
#include "PNJ/HotPointCivilIA.h"
#include "PNJ/HotPointPnjTables.h"
#include "Core/HotPointEvenements.h"
#include "Core/HotPointTypes.h"
#include "Crime/Lieux/HotPointLieu.h"
#include "Data/HotPointHorloge.h"
#include "Data/HotPointLieuxGeometrie.h"
#include "Engine/AssetManager.h"
#include "Engine/DamageEvents.h"
#include "Engine/StreamableManager.h"
#include "UnrealClient.h"
#include "Ville/Commerces/HotPointCommerce.h"
#include "Ville/Commerces/HotPointCommerces.h"
#include "Ville/Commerces/HotPointVilleOutils.h"
#include "Ville/Distributeurs/HotPointDistributeur.h"
#include "Ville/Distributeurs/HotPointDistributeurs.h"
#include "Weapons/HotPointArmes.h"
#include "Dom/JsonObject.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "Police/HotPointPolice.h"
#include "Police/HotPointPolicierIA.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "HotPoint.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "NavigationData.h"
#include "NavigationSystem.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	/** Le pas de la foule [s] (les décisions de chaque civil ont leur propre pas) */
	constexpr double FoPas = 0.25;
	/** Au début de la partie, la carte se remplit plus vite (10 civils par seconde au plus, contre 2 ensuite) */
	constexpr double FoDebutRapideS = 4.0;
	/** Deux bouts de trottoir à moins de cette distance se continuent (un coin de rue) [cm] */
	constexpr float FoCoinCm = 2500.f;
	/** Champ de vision compté large (140°) pour ne jamais faire apparaître un civil sous les yeux d'un joueur */
	constexpr float FoCosVue = 0.34f;
	constexpr float FoVueMaxCm = 15000.f;

	const FName FoVolRemarque(TEXT("VOL_CIVIL_REMARQUE"));
	const FName FoVolArrache(TEXT("VOL_CIVIL_ARRACHE"));
	const FName FoVolDiscret(TEXT("VOL_CIVIL_DISCRET"));
	const FName FoCivilTue(TEXT("CIVIL_TUE"));
	const FName FoBraquageCivil(TEXT("BRAQUAGE_CIVIL"));
	const FName FoCambriolageDiscret(TEXT("CAMBRIOLAGE_DISCRET"));
	/** Une alarme (commerce, banque, distributeur) s'entend dans ce rayon [cm] */
	constexpr float FoAlarmeCm = 2500.f;
	/** Un serveur de terrasse parti plus loin que ça (il a fui) est remplacé [cm] */
	constexpr float FoServeurPartiCm = 3000.f;
	/** Une voiture plus lente que ça ne heurte personne [cm/s] */
	constexpr float FoVoitureMinCms = 100.f;
	/** Un civil n'est heurté qu'une fois par passage [s] */
	constexpr double FoChocReposS = 1.5;

	AHotPointCivilIA* FoIA(const AHotPointCivil* C)
	{
		return C ? Cast<AHotPointCivilIA>(C->GetController()) : nullptr;
	}

	bool FoDansListe(const FString& Liste, const FString& Mot)
	{
		TArray<FString> Mots;
		Liste.ParseIntoArray(Mots, TEXT("|"), true);
		return Mots.ContainsByPredicate([&Mot](const FString& M) { return M.TrimStartAndEnd().Equals(Mot, ESearchCase::IgnoreCase); });
	}
}

double UHotPointFoule::CoutServeurS = 0.0;

UHotPointFoule* UHotPointFoule::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointFoule>() : nullptr;
}

bool UHotPointFoule::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Super::ShouldCreateSubsystem(Outer) && Monde && (Monde->WorldType == EWorldType::Game || Monde->WorldType == EWorldType::PIE);
}

TStatId UHotPointFoule::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UHotPointFoule, STATGROUP_Tickables);
}

double UHotPointFoule::Heure() const
{
	const UWorld* Monde = GetWorld();
	const AGameStateBase* Etat = Monde ? Monde->GetGameState() : nullptr;
	return Etat ? Etat->GetServerWorldTimeSeconds() : (Monde ? Monde->GetTimeSeconds() : 0.0);
}

void UHotPointFoule::OnWorldBeginPlay(UWorld& Monde)
{
	Super::OnWorldBeginPlay(Monde);
	// sur toutes les machines : les animations des gestes, les corps, le pistolet et les sons sont chargés en tâche de fond dès le
	// début de la partie et gardés (pas d'à-coup quand un civil joue un geste pour la première fois)
	if (UAssetManager::IsInitialized())
	{
		Prechargement = UAssetManager::GetStreamableManager().RequestAsyncLoad(HotPointPnjTables::ARecharger());
	}
	if (!UHotPointEvenements::DiffuseDans(Monde.GetNetMode()))
	{
		return;   // le serveur décide : rien chez un client
	}
	Tirage.Initialize(static_cast<int32>(FPlatformTime::Cycles() & 0x7fffffff));
	DebutS = Heure();
	if (UHotPointEvenements* Canal = UHotPointEvenements::Get(&Monde))
	{
		HCrime = Canal->OnCrime.AddUObject(this, &UHotPointFoule::SurCrime);
	}
}

void UHotPointFoule::Deinitialize()
{
	if (Prechargement.IsValid())
	{
		Prechargement->ReleaseHandle();
		Prechargement.Reset();
	}
	if (UHotPointEvenements* Canal = UHotPointEvenements::Get(this))
	{
		Canal->OnCrime.Remove(HCrime);
	}
	Super::Deinitialize();
}

// ------------------------------------------------------------------------------------------------ chargement

TArray<FHotPointVoiePietons> UHotPointFoule::LireTrottoirs(const FString& TexteJson)
{
	TArray<FHotPointVoiePietons> Sortie;
	TSharedPtr<FJsonObject> Racine;
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(TexteJson), Racine) || !Racine.IsValid())
	{
		return Sortie;
	}
	// largeur totale et chaussée de chaque tronçon (la plus grande de ses arêtes au sol) [m]
	TMap<FString, FVector2D> Largeurs;
	const TArray<TSharedPtr<FJsonValue>>* Aretes = nullptr;
	if (Racine->TryGetArrayField(TEXT("aretes"), Aretes))
	{
		for (const TSharedPtr<FJsonValue>& V : *Aretes)
		{
			const TSharedPtr<FJsonObject> A = V->AsObject();
			FString Niveau;
			if (!A.IsValid() || (A->TryGetStringField(TEXT("niveau"), Niveau) && Niveau != TEXT("SOL")))
			{
				continue;
			}
			FVector2D& L = Largeurs.FindOrAdd(A->GetStringField(TEXT("troncon")));
			L.X = FMath::Max(L.X, A->GetNumberField(TEXT("largeur")));
			L.Y = FMath::Max(L.Y, A->GetNumberField(TEXT("chaussee")));
		}
	}
	const TArray<TSharedPtr<FJsonValue>>* Troncons = nullptr;
	if (!Racine->TryGetArrayField(TEXT("troncons"), Troncons))
	{
		return Sortie;
	}
	for (const TSharedPtr<FJsonValue>& V : *Troncons)
	{
		const TSharedPtr<FJsonObject> T = V->AsObject();
		FString Niveau;
		if (!T.IsValid() || (T->TryGetStringField(TEXT("niveau"), Niveau) && Niveau != TEXT("SOL")))
		{
			continue;
		}
		const FVector2D* L = Largeurs.Find(T->GetStringField(TEXT("nom")));
		const double TrottoirM = L ? (L->X - L->Y) * 0.5 : 0.0;
		if (!L || TrottoirM < 2.0)
		{
			continue;   // pas de trottoir (voie rapide, bande d'arrêt seule)
		}
		// la ligne des piétons : à 40 % de la largeur du trottoir depuis la bordure (mobilier vers les façades : mobilier.py)
		const double DecalageCm = (L->Y * 0.5 + 0.4 * TrottoirM) * 100.0;
		TArray<FVector> Axe;
		const TArray<TSharedPtr<FJsonValue>>* Points = nullptr;
		if (T->TryGetArrayField(TEXT("points"), Points))
		{
			for (const TSharedPtr<FJsonValue>& PV : *Points)
			{
				const TArray<TSharedPtr<FJsonValue>>& C = PV->AsArray();
				if (C.Num() >= 3)
				{
					Axe.Add(FVector(C[0]->AsNumber(), C[1]->AsNumber(), C[2]->AsNumber()) * 100.0);
				}
			}
		}
		if (Axe.Num() < 2)
		{
			continue;
		}
		for (const double Cote : { 1.0, -1.0 })
		{
			FHotPointVoiePietons Voie;
			for (int32 I = 0; I < Axe.Num(); ++I)
			{
				const FVector Tangente = (Axe[FMath::Min(I + 1, Axe.Num() - 1)] - Axe[FMath::Max(I - 1, 0)]).GetSafeNormal2D();
				const FVector Normale(-Tangente.Y, Tangente.X, 0.0);
				Voie.Points.Add(Axe[I] + Normale * Cote * DecalageCm + FVector(0.0, 0.0, 12.0));
			}
			Sortie.Add(MoveTemp(Voie));
		}
	}
	// les coins de rue : chaque bout continue vers les deux bouts les plus proches d'autres lignes (à moins de 25 m)
	for (int32 I = 0; I < Sortie.Num(); ++I)
	{
		for (int32 Bout = 0; Bout < 2; ++Bout)
		{
			const FVector Ici = Bout == 0 ? Sortie[I].Points[0] : Sortie[I].Points.Last();
			TArray<TTuple<float, int32, int32>> Proches;
			for (int32 J = 0; J < Sortie.Num(); ++J)
			{
				if (J == I)
				{
					continue;
				}
				for (int32 B = 0; B < 2; ++B)
				{
					const float D = FVector::Dist2D(Ici, B == 0 ? Sortie[J].Points[0] : Sortie[J].Points.Last());
					if (D < FoCoinCm)
					{
						Proches.Emplace(D, J, B);
					}
				}
			}
			Proches.Sort([](const TTuple<float, int32, int32>& A, const TTuple<float, int32, int32>& B) { return A.Get<0>() < B.Get<0>(); });
			for (int32 K = 0; K < FMath::Min(2, Proches.Num()); ++K)
			{
				Sortie[I].Suites[Bout].Emplace(Proches[K].Get<1>(), Proches[K].Get<2>());
			}
		}
	}
	return Sortie;
}

void UHotPointFoule::Charger()
{
	bCharge = true;
	UWorld* Monde = GetWorld();
	const FString Carte = UWorld::RemovePIEPrefix(Monde->GetMapName());
	const FHotPointLigneFoule& F = HotPointPnjTables::Foule();

	// les trottoirs : seulement sur la carte du plan
	FString Texte;
	if (FFileHelper::LoadFileToString(Texte, *(FPaths::ProjectDir() / TEXT("Data/VilleNeuve/Graphe_VilleNeuve.json"))) && Texte.Contains(FString::Printf(TEXT("\"%s\""), *Carte)))
	{
		Voies = LireTrottoirs(Texte);
		Quartiers = MakeShared<HotPointAmbiance::FCarte>();
		FString Erreur;
		if (!HotPointAmbiance::LireQuartiers(FPaths::ProjectDir() / TEXT("Data/VilleNeuve"), *Quartiers, Erreur))
		{
			UE_LOG(LogHotPoint, Warning, TEXT("Foule : %s, répartition générale"), *Erreur);
			Quartiers.Reset();
		}
		for (const auto& Entree : HotPointPnjTables::Civils())
		{
			TArray<FString> Noms;
			Entree.Value.quartiers.ParseIntoArray(Noms, TEXT("|"), true);
			auto& Secteurs = SecteursParType.FindOrAdd(Entree.Key);
			for (const FString& Nom : Noms) { Secteurs.Add(FName(*Nom.TrimStartAndEnd())); }
		}
	}

	// bancs, abribus, terrasses (Mobilier_VilleNeuve.csv : Name,type,x_m,y_m,z_m,lacet_deg ; +x du modèle vers la route : mobilier.py)
	TArray<FString> Lignes;
	if (Voies.Num() > 0 && FFileHelper::LoadFileToStringArray(Lignes, *(FPaths::ProjectDir() / TEXT("Data/VilleNeuve/Mobilier_VilleNeuve.csv"))))
	{
		for (int32 I = 1; I < Lignes.Num(); ++I)
		{
			TArray<FString> C;
			Lignes[I].ParseIntoArray(C, TEXT(","), false);
			if (C.Num() < 6)
			{
				continue;
			}
			const FString& Type = C[1];
			const FVector Centre(FCString::Atod(*C[2]) * 100.0, FCString::Atod(*C[3]) * 100.0, FCString::Atod(*C[4]) * 100.0);
			const float Lacet = FCString::Atof(*C[5]);
			const FRotator Rot(0.f, Lacet, 0.f);
			const FVector Avant = Rot.Vector();
			const FVector Droite = FRotator(0.f, Lacet + 90.f, 0.f).Vector();
			if (Type == TEXT("BANC") || Type == TEXT("ABRIBUS"))
			{
				const bool bBanc = Type == TEXT("BANC");
				const int32 N = FMath::Max(1, bBanc ? F.banc_places : F.abribus_places);
				const float Ecart = bBanc ? F.banc_ecart_cm : 80.f;
				for (int32 K = 0; K < N; ++K)
				{
					FHotPointPlaceScene S;
					S.Place = Centre + Avant * (bBanc ? F.banc_avant_cm : F.abribus_avant_cm) + Droite * ((K - (N - 1) * 0.5f) * Ecart);
					S.LacetDeg = Lacet;
					S.Groupe = bBanc ? FName(TEXT("BANC")) : FName(TEXT("ATTENTE"));
					Scenes.Add(S);
				}
			}
			else if (Type == TEXT("TERRASSE"))
			{
				// le serveur se tient à côté de la terrasse, tourné vers elle
				Terrasses.Emplace(FTransform(FRotator(0.f, Lacet - 90.f, 0.f), Centre + Droite * F.serveur_ecart_cm), nullptr);
			}
		}
	}

	// Un lieu nommé peut recevoir des clients sans ouvrir toute sa catégorie.
	// Une seule visite des repères, même si le lieu et son type sont tous deux inscrits.
	TArray<FString> Inscriptions;
	F.commerces_clients.ParseIntoArray(Inscriptions, TEXT("|"), true);
	TSet<FName> TypesClients, LieuxClients;
	for (FString& Entree : Inscriptions)
	{
		Entree.TrimStartAndEndInline();
		const bool bLieu = Entree.RemoveFromStart(TEXT("LIEU:"), ESearchCase::IgnoreCase);
		if (!Entree.IsEmpty()) (bLieu ? LieuxClients : TypesClients).Add(FName(*Entree));
	}
	for (const HotPointLieuxGeometrie::FHotPointLieuPose& Pose : HotPointLieuxGeometrie::LieuxDeLaCarte(Carte))
	{
		if (!TypesClients.Contains(Pose.Ligne.type) && !LieuxClients.Contains(Pose.Nom))
		{
			continue;
		}
		for (const HotPointLieuxGeometrie::FHotPointRepere& R : HotPointLieuxGeometrie::Reperes(Pose.Nom))
		{
			if (R.Nom == TEXT("CLIENT_1") || R.Nom == TEXT("CLIENT_2"))
			{
				FComptoir C;
				C.Lieu = Pose.Nom;
				C.Place = FTransform(FRotator(0.f, R.LacetDeg, 0.f), R.PositionCm) * Pose.Repere;
				C.ProchainS = Heure() + Tirage.FRandRange(5.f, F.client_intervalle_max_s);
				Comptoirs.Add(C);
			}
		}
	}
	int32 NPoints = 0;
	for (const FHotPointVoiePietons& V : Voies)
	{
		NPoints += V.Points.Num();
	}
	UE_LOG(LogHotPoint, Display, TEXT("Foule (%s) : %d lignes de trottoir (%d points), %d places de bancs et abribus, %d terrasses, %d comptoirs à clients"),
		*Carte, Voies.Num(), NPoints, Scenes.Num(), Terrasses.Num(), Comptoirs.Num());
}

// ------------------------------------------------------------------------------------------------ le pas de la foule

void UHotPointFoule::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UWorld* Monde = GetWorld();
	if (!Monde || !Monde->HasBegunPlay() || !UHotPointEvenements::DiffuseDans(Monde->GetNetMode()))
	{
		return;
	}
	const double T = Heure();
	if (!bPhotosVu)
	{
		bPhotosVu = true;
		bPhotosActif = Monde->URL.HasOption(TEXT("PhotosCivils"));
	}
	if (bPhotosActif)
	{
		PhotosCivils();
	}
	{
		// les chocs : à chaque image (une voiture à 20 m/s fait 5 m en un pas de foule)
		const double DebutChocs = FPlatformTime::Seconds();
		VerifierChocsVoitures();
		CoutServeurS += FPlatformTime::Seconds() - DebutChocs;
	}
	if (T < ProchainPasS)
	{
		return;
	}
	const double DebutCout = FPlatformTime::Seconds();
	ON_SCOPE_EXIT { CoutServeurS += FPlatformTime::Seconds() - DebutCout; };
	const double Pas = ProchainPasS > 0.0 ? FMath::Min(1.0, T - ProchainPasS + FoPas) : FoPas;
	ProchainPasS = T + FoPas;
	if (!bCharge)
	{
		Charger();
	}
	MettreAJourJoueurs();
	Recycler();
	if (!bAuto || JoueursConnus.Num() == 0)
	{
		return;
	}
	Peupler(static_cast<float>(Pas));
	if (T >= ProchainesRencontresS)
	{
		ProchainesRencontresS = T + FMath::Max(0.25f, HotPointPnjTables::Foule().rencontre_periode_s);
		Rencontres();
		Clients();
		Serveurs();
	}
}

void UHotPointFoule::MettreAJourJoueurs()
{
	JoueursConnus.Reset();
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		if (APawn* Pion = It->Get() ? It->Get()->GetPawn() : nullptr)
		{
			JoueursConnus.Add(Pion);
		}
	}
	JoueursFictifs.RemoveAll([](const TWeakObjectPtr<APawn>& P) { return !P.IsValid(); });
	JoueursConnus.Append(JoueursFictifs);
	VoituresConnues = JoueursConnus.FilterByPredicate([](const TWeakObjectPtr<APawn>& P) { return P.IsValid() && !P->IsA<ACharacter>(); });
	if (const UHotPointPolice* Police = UHotPointPolice::Get(this))
	{
		for (const AHotPointPolicierIA* Agent : Police->GetPoliciers())
		{
			if (Agent && Agent->GetVoiture())
			{
				VoituresConnues.Add(Agent->GetPawn());
			}
		}
	}
}

bool UHotPointFoule::EstVu(const FVector& Position) const
{
	const FVector Cible = Position + FVector(0.f, 0.f, 120.f);
	for (const TWeakObjectPtr<APawn>& Faible : JoueursConnus)
	{
		const APawn* Pion = Faible.Get();
		if (!Pion)
		{
			continue;
		}
		const FVector Yeux = Pion->IsA<ACharacter>() ? Pion->GetPawnViewLocation() : Pion->GetActorLocation() + FVector(0.f, 0.f, 150.f);
		const FVector Vers = Cible - Yeux;
		const float Distance = Vers.Size();
		if (Distance > FoVueMaxCm)
		{
			continue;
		}
		const FRotator Regard = Pion->GetController() ? Pion->GetController()->GetControlRotation() : Pion->GetActorRotation();
		if (Distance > 300.f && FVector::DotProduct(Vers / Distance, Regard.Vector()) < FoCosVue)
		{
			continue;
		}
		FHitResult Touche;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(HotPointFouleVue), false, Pion);
		if (!GetWorld()->LineTraceSingleByChannel(Touche, Yeux, Cible, ECC_Visibility, Params))
		{
			return true;
		}
	}
	return false;
}

FVector UHotPointFoule::AuSol(const FVector& Point) const
{
	FHitResult Touche;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(HotPointFouleSol), false);
	FCollisionObjectQueryParams Objets(ECC_WorldStatic);
	// depuis 1,2 m au-dessus du point du plan (sous les toits d'abribus, parasols et auvents), jusqu'à 10 m plus bas
	if (GetWorld()->LineTraceSingleByObjectType(Touche, Point + FVector(0.f, 0.f, 120.f), Point - FVector(0.f, 0.f, 1000.f), Objets, Params))
	{
		return Touche.ImpactPoint;
	}
	return Point;
}

bool UHotPointFoule::NavigationPrete() const
{
	// NavigationSystem.h l.759 (GetDefaultNavDataInstance const) et l.1101 (IsNavigationBuildInProgress)
	UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	return Nav && Nav->GetDefaultNavDataInstance() != nullptr && !Nav->IsNavigationBuildInProgress();
}

bool UHotPointFoule::PointApparition(const FVector& Joueur, float MinCm, float MaxCm, FVector& Sortie, float& LacetDeg)
{
	// les points de trottoir de l'anneau autour du joueur (la ville fait 2 km : on ne tire que parmi eux)
	TArray<TPair<int32, int32>> Anneau;
	for (int32 V = 0; V < Voies.Num(); ++V)
	{
		for (int32 I = 0; I < Voies[V].Points.Num(); ++I)
		{
			const float D = FVector::Dist2D(Voies[V].Points[I], Joueur);
			if (D >= MinCm && D <= MaxCm)
			{
				Anneau.Emplace(V, I);
			}
		}
	}
	if (Voies.Num() > 0 && Anneau.Num() == 0)
	{
		return false;
	}
	for (int32 Essai = 0; Essai < 40; ++Essai)
	{
		FVector P;
		float Lacet = Tirage.FRandRange(0.f, 360.f);
		if (Voies.Num() > 0)
		{
			const TPair<int32, int32>& Tire = Anneau[Tirage.RandRange(0, Anneau.Num() - 1)];
			const FHotPointVoiePietons& V = Voies[Tire.Key];
			const int32 I = Tire.Value;
			P = V.Points[I];
			if (V.Points.Num() > 1)
			{
				const FVector Sens = V.Points[FMath::Min(I + 1, V.Points.Num() - 1)] - V.Points[FMath::Max(I - 1, 0)];
				Lacet = Sens.Rotation().Yaw + (Tirage.FRand() < 0.5f ? 180.f : 0.f);
			}
		}
		else if (!PointAuHasard(Joueur, MaxCm, P))
		{
			return false;
		}
		const float D = FVector::Dist2D(P, Joueur);
		if (D < MinCm || D > MaxCm)
		{
			continue;
		}
		P = AuSol(P);
		if (EstVu(P))
		{
			continue;
		}
		Sortie = P;
		LacetDeg = Lacet;
		return true;
	}
	return false;
}

bool UHotPointFoule::ChoisirType(const FVector& Ou, FName& Type)
{
	// Une seule passe par apparition. Priorité aux silhouettes absentes dans les 14 m.
	TSet<FName> Voisins;
	for (const auto& Ref : Liste)
	{
		const AHotPointCivil* C = Ref.Get();
		if (C && FVector::DistSquared(C->GetActorLocation(), Ou) < FMath::Square(1400.0))
		{
			Voisins.Add(C->GetTypeCivil());
		}
	}
	TMap<FName, float> Zones;
	if (Quartiers) { HotPointAmbiance::PoidsZones(*Quartiers, FVector2D(Ou), 1500.f, Zones); }
	struct FCandidat { FName Nom; float Cumul; };
	TArray<FCandidat, TInlineAllocator<24>> Choix;
	float Total = 0.f;
	bool bSansDouble = false;
	for (const auto& P : HotPointPnjTables::Civils())
	{
		if (P.Value.poids_foule <= 0.f || !HotPointPnjTables::ARole(P.Value, TEXT("PASSANT"))) { continue; }
		if (Voisins.Contains(P.Key))
		{
			if (bSansDouble) { continue; }
		}
		else if (!bSansDouble)
		{
			bSansDouble = true;
			Choix.Reset();
			Total = 0.f;
		}
		float Affinite = 0.f;
		if (const auto* Secteurs = SecteursParType.Find(P.Key))
		{
			for (FName Zone : *Secteurs) { Affinite = FMath::Max(Affinite, Zones.FindRef(Zone)); }
		}
		// Les autres habitants peuvent aussi traverser le quartier.
		Total += P.Value.poids_foule * (1.f + 1.5f * Affinite);
		Choix.Add(FCandidat{P.Key, Total});
	}
	const float R = Tirage.FRandRange(0.f, Total);
	for (const auto& C : Choix)
	{
		if (R <= C.Cumul) { Type = C.Nom; return true; }
	}
	return false;
}

AHotPointCivil* UHotPointFoule::FaireDescendre(const FVector& Ou, float LacetDeg)
{
	FName Type;
	return ChoisirType(Ou, Type) ? FaireApparaitre(Type, EHotPointRoleCivil::Passant, Ou, LacetDeg) : nullptr;
}

AHotPointCivil* UHotPointFoule::FaireApparaitre(FName Type, EHotPointRoleCivil Role, const FVector& Ou, float LacetDeg, FName Lieu)
{
	UWorld* Monde = GetWorld();
	if (!Monde || !UHotPointEvenements::DiffuseDans(Monde->GetNetMode()))
	{
		return nullptr;
	}
	const FTransform Place(FRotator(0.f, LacetDeg, 0.f), Ou + FVector(0.f, 0.f, 92.f));
	AHotPointCivil* Civil = Monde->SpawnActorDeferred<AHotPointCivil>(AHotPointCivil::StaticClass(), Place, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (!Civil)
	{
		return nullptr;
	}
	Civil->ServeurInitialiser(Type, Role, Tirage.RandRange(0, 0x7ffffff), Lieu);
	Civil->FinishSpawning(Place);
	Liste.Add(Civil);
	return Civil;
}

void UHotPointFoule::Retirer(AHotPointCivil* Civil)
{
	if (!Civil)
	{
		return;
	}
	for (FHotPointPlaceScene& S : Scenes)
	{
		if (S.Occupant.Get() == Civil)
		{
			S.Occupant.Reset();
		}
	}
	Liste.Remove(Civil);
	Morts.Remove(Civil);
	AController* Controleur = Civil->GetController();
	Civil->Destroy();
	if (Controleur)
	{
		Controleur->Destroy();
	}
}

TArray<AHotPointCivil*> UHotPointFoule::Civils() const
{
	TArray<AHotPointCivil*> Sortie;
	for (const TWeakObjectPtr<AHotPointCivil>& F : Liste)
	{
		if (AHotPointCivil* C = F.Get())
		{
			Sortie.Add(C);
		}
	}
	return Sortie;
}

int32 UHotPointFoule::NombrePassants() const
{
	int32 N = 0;
	for (const TWeakObjectPtr<AHotPointCivil>& F : Liste)
	{
		const AHotPointCivil* C = F.Get();
		N += C && !C->EstMort() && C->GetRole() != EHotPointRoleCivil::Garde ? 1 : 0;
	}
	return N;
}

void UHotPointFoule::Recycler()
{
	const FHotPointLigneFoule& F = HotPointPnjTables::Foule();
	const double T = Heure();
	Liste.RemoveAll([](const TWeakObjectPtr<AHotPointCivil>& C) { return !C.IsValid(); });
	TArray<AHotPointCivil*> ARetirer;
	for (const TWeakObjectPtr<AHotPointCivil>& Faible : Liste)
	{
		AHotPointCivil* C = Faible.Get();
		if (!C)
		{
			continue;
		}
		if (C->EstMort())
		{
			// le corps reste corps_s secondes (S4 le couvre et l'emporte), puis disparaît hors de la vue
			const double Mort = Morts.FindOrAdd(C, T);
			if (T - Mort >= (CorpsSEssai >= 0.f ? CorpsSEssai : F.corps_s) && !EstVu(C->GetActorLocation()))
			{
				ARetirer.Add(C);
			}
			continue;
		}
		if (C->GetRole() == EHotPointRoleCivil::Garde || !bAuto)
		{
			continue;
		}
		// un témoin en alerte ou dont l'appel est prévu n'est jamais retiré : l'appel aboutira (la piste en a besoin)
		if (const AHotPointCivilIA* IA = FoIA(C))
		{
			if (IA->EstEnAlerte() || IA->AppelPrevu())
			{
				continue;
			}
		}
		float Proche = TNumericLimits<float>::Max();
		for (const TWeakObjectPtr<APawn>& J : JoueursConnus)
		{
			if (J.IsValid())
			{
				Proche = FMath::Min(Proche, static_cast<float>(FVector::Dist2D(J->GetActorLocation(), C->GetActorLocation())));
			}
		}
		if (Proche > F.retrait_m * 100.f && !EstVu(C->GetActorLocation()))
		{
			ARetirer.Add(C);
		}
	}
	for (AHotPointCivil* C : ARetirer)
	{
		Retirer(C);
	}
}

void UHotPointFoule::Peupler(float DeltaS)
{
	const FHotPointLigneFoule& F = HotPointPnjTables::Foule();
	const bool bDebut = Heure() - DebutS < FoDebutRapideS;
	Credit = FMath::Min(Credit + DeltaS * (bDebut ? 10.f : 2.f), 10.f);
	// un joueur sans place libre hors de vue (au milieu des autres, en terrain découvert) est passé pour ce tour :
	// le suivant le moins entouré est servi, sans perdre le crédit
	TArray<const APawn*, TInlineAllocator<16>> SansPlace;
	while (Credit >= 1.f)
	{
		if (NombrePassants() >= Plafond())
		{
			Credit = 0.f;
			return;
		}
		// le joueur le moins entouré
		APawn* Choisi = nullptr;
		int32 Manque = 0;
		for (const TWeakObjectPtr<APawn>& J : JoueursConnus)
		{
			if (!J.IsValid() || SansPlace.Contains(J.Get()))
			{
				continue;
			}
			int32 Autour = 0;
			for (const TWeakObjectPtr<AHotPointCivil>& Faible : Liste)
			{
				const AHotPointCivil* C = Faible.Get();
				Autour += C && !C->EstMort() && FVector::Dist2D(C->GetActorLocation(), J->GetActorLocation()) <= F.rayon_joueur_m * 100.f ? 1 : 0;
			}
			if (CibleParJoueur() - Autour > Manque)
			{
				Manque = CibleParJoueur() - Autour;
				Choisi = J.Get();
			}
		}
		if (!Choisi)
		{
			// tout le monde est servi : le crédit se perd ; des joueurs sans place : il attend le tour suivant
			Credit = SansPlace.Num() > 0 ? Credit : 0.f;
			return;
		}
		FVector Ou;
		float Lacet = 0.f;
		const float Min = (bDebut ? F.apparition_hors_vue_min_m : F.apparition_min_m) * 100.f;
		FName Type;
		if (!PointApparition(Choisi->GetActorLocation(), Min, F.rayon_joueur_m * 100.f, Ou, Lacet) || !ChoisirType(Ou, Type))
		{
			SansPlace.Add(Choisi);
			continue;
		}
		Credit -= 1.f;
		AHotPointCivil* A = FaireApparaitre(Type, EHotPointRoleCivil::Passant, Ou, Lacet);
		AHotPointCivilIA* IA = FoIA(A);
		if (!IA)
		{
			continue;
		}
		const float Tire = Tirage.FRand();
		if (Tire < F.part_groupe && NombrePassants() < Plafond() && ChoisirType(Ou, Type))
		{
			// deux connaissances qui discutent, face à face
			const FVector Droite = FRotator(0.f, Lacet + 90.f, 0.f).Vector();
			AHotPointCivil* B = FaireApparaitre(Type, EHotPointRoleCivil::Passant, Ou + Droite * 110.f, Lacet + 180.f);
			if (AHotPointCivilIA* IAB = FoIA(B))
			{
				const float Duree = Tirage.FRandRange(F.parler_min_s, F.parler_max_s);
				const int32 Graine = A->TirerGraine();
				IA->CommencerDiscussion(B, Duree, Graine);
				IAB->CommencerDiscussion(A, Duree, Graine);
			}
		}
		else if (Tire < F.part_groupe + F.part_activite)
		{
			static const FName Activites[] = { TEXT("TELEPHONE"), TEXT("PAUSE"), TEXT("FLANER"), TEXT("ATTENTE") };
			IA->CommencerActivite(Activites[Tirage.RandRange(A->PeutAppeler() ? 0 : 1, 3)], Tirage.FRandRange(F.activite_min_s, F.activite_max_s));
		}
	}
}

void UHotPointFoule::Rencontres(float Part)
{
	const FHotPointLigneFoule& F = HotPointPnjTables::Foule();
	TArray<AHotPointCivil*> Libres;
	for (const TWeakObjectPtr<AHotPointCivil>& Faible : Liste)
	{
		AHotPointCivil* C = Faible.Get();
		const AHotPointCivilIA* IA = FoIA(C);
		if (IA && C->GetRole() == EHotPointRoleCivil::Passant && IA->GetMode() == EHotPointModeCivil::Promenade)
		{
			Libres.Add(C);
		}
	}
	TSet<AHotPointCivil*> Pris;
	for (int32 I = 0; I < Libres.Num(); ++I)
	{
		for (int32 J = I + 1; J < Libres.Num(); ++J)
		{
			AHotPointCivil* A = Libres[I];
			AHotPointCivil* B = Libres[J];
			// assez près pour un salut qui se touche (poignée de main, accolade : moins d'1,4 m) ; même salut pour les deux
			if (Pris.Contains(A) || Pris.Contains(B) || FVector::Dist2D(A->GetActorLocation(), B->GetActorLocation()) > F.rencontre_rayon_cm
				|| Tirage.FRand() > (Part >= 0.f ? Part : F.rencontre_part))
			{
				continue;
			}
			const float Duree = Tirage.FRandRange(F.parler_min_s, F.parler_max_s) * 0.5f;
			const int32 Graine = A->TirerGraine();
			FoIA(A)->CommencerDiscussion(B, Duree, Graine);
			FoIA(B)->CommencerDiscussion(A, Duree, Graine);
			Pris.Add(A);
			Pris.Add(B);
		}
	}
}

void UHotPointFoule::Clients()
{
	const FHotPointLigneFoule& F = HotPointPnjTables::Foule();
	const double T = Heure();
	for (FComptoir& C : Comptoirs)
	{
		// le comptoir est pris tant que son client y est (il repart ensuite se promener comme un passant)
		const AHotPointCivilIA* IAClient = FoIA(C.Client.Get());
		if ((IAClient && IAClient->GetMode() == EHotPointModeCivil::Client) || T < C.ProchainS || NombrePassants() >= Plafond())
		{
			continue;
		}
		// fermé (heures d'ouverture, braqué, vidé : S13) : pas de client
		bool bFerme = false;
		if (const UHotPointCommerces* Commerces = UHotPointCommerces::Get(this))
		{
			for (const TObjectPtr<AHotPointCommerce>& Commerce : Commerces->GetCommerces())
			{
				if (Commerce && Commerce->GetLieu() && Commerce->GetLieu()->GetNomLieu() == C.Lieu)
				{
					bFerme = !Commerce->EstOuvert();
					break;
				}
			}
		}
		if (bFerme)
		{
			continue;
		}
		const FVector Ou = C.Place.GetLocation();
		bool bJoueurPres = false;
		bool bTropPres = false;
		for (const TWeakObjectPtr<APawn>& J : JoueursConnus)
		{
			const float D = J.IsValid() ? FVector::Dist2D(J->GetActorLocation(), Ou) : TNumericLimits<float>::Max();
			bJoueurPres |= D <= F.rayon_joueur_m * 100.f;
			bTropPres |= D < 1200.f;
		}
		if (!bJoueurPres || bTropPres || EstVu(Ou))
		{
			continue;
		}
		FName Type;
		if (!ChoisirType(Ou, Type))
		{
			continue;
		}
		AHotPointCivil* Client = FaireApparaitre(Type, EHotPointRoleCivil::Client, Ou, C.Place.Rotator().Yaw, C.Lieu);
		if (AHotPointCivilIA* IA = FoIA(Client))
		{
			const float Duree = Tirage.FRandRange(F.client_duree_min_s, F.client_duree_max_s);
			IA->DevenirClient(Duree);
			C.Client = Client;
			C.ProchainS = T + Duree + Tirage.FRandRange(F.client_intervalle_min_s, F.client_intervalle_max_s);
			// l'employé du comptoir (S13) encaisse
			OnClientAuComptoir.Broadcast(Client, C.Lieu, Duree);
		}
	}
}

void UHotPointFoule::Serveurs()
{
	const FHotPointLigneFoule& F = HotPointPnjTables::Foule();
	int32 Nombre = 0;
	for (const TPair<FTransform, TWeakObjectPtr<AHotPointCivil>>& T : Terrasses)
	{
		Nombre += T.Value.IsValid() && !T.Value->EstMort() ? 1 : 0;
	}
	const bool bOuvertes = TerrassesOuvertes();
	for (TPair<FTransform, TWeakObjectPtr<AHotPointCivil>>& T : Terrasses)
	{
		if (AHotPointCivil* Serveur = T.Value.Get())
		{
			// terrasse fermée, ou serveur parti (il a fui) : il redevient un passant et rentre chez lui ; la place est libre
			const AHotPointCivilIA* IA = FoIA(Serveur);
			const bool bParti = FVector::Dist2D(Serveur->GetActorLocation(), T.Key.GetLocation()) > FoServeurPartiCm;
			if (!Serveur->EstMort() && (!bOuvertes || bParti) && (!IA || !IA->EstEnAlerte()))
			{
				if (AHotPointCivilIA* Cerveau = FoIA(Serveur))
				{
					Cerveau->QuitterPoste();
				}
				Serveur->ServeurDefinirRole(EHotPointRoleCivil::Passant);
				T.Value.Reset();
				--Nombre;
			}
			else if (Serveur->EstMort())
			{
				T.Value.Reset();
			}
		}
		if (!bOuvertes || Nombre >= F.serveurs_max || NombrePassants() >= Plafond())
		{
			continue;
		}
		if (T.Value.IsValid())
		{
			continue;
		}
		const FVector Ou = T.Key.GetLocation();
		bool bJoueurPres = false;
		for (const TWeakObjectPtr<APawn>& J : JoueursConnus)
		{
			bJoueurPres |= J.IsValid() && FVector::Dist2D(J->GetActorLocation(), Ou) <= F.rayon_joueur_m * 100.f;
		}
		if (!bJoueurPres || EstVu(Ou))
		{
			continue;
		}
		const FVector Sol = AuSol(Ou);
		AHotPointCivil* Serveur = FaireApparaitre(TEXT("CIVIL_14"), EHotPointRoleCivil::Commerce, Sol, T.Key.Rotator().Yaw);
		if (AHotPointCivilIA* IA = FoIA(Serveur))
		{
			IA->DefinirPoste(Sol, T.Key.Rotator().Yaw, TEXT("SERVIR"));
			T.Value = Serveur;
			++Nombre;
		}
	}
}

// ------------------------------------------------------------------------------------------------ navigation des civils

bool UHotPointFoule::EntrerSurVoie(const FVector& Pres, int32& Voie, int32& Index, int32& Sens, FVector& Sortie) const
{
	float Meilleure = 4000.f;
	Voie = INDEX_NONE;
	for (int32 V = 0; V < Voies.Num(); ++V)
	{
		for (int32 I = 0; I < Voies[V].Points.Num(); ++I)
		{
			const float D = FVector::Dist2D(Voies[V].Points[I], Pres);
			if (D < Meilleure)
			{
				Meilleure = D;
				Voie = V;
				Index = I;
			}
		}
	}
	if (Voie == INDEX_NONE)
	{
		return false;
	}
	Sens = (Index + Voie) % 2 == 0 ? 1 : -1;
	Sortie = Voies[Voie].Points[Index];
	return true;
}

bool UHotPointFoule::PointSuivant(int32& Voie, int32& Index, int32& Sens, FVector& Sortie)
{
	if (!Voies.IsValidIndex(Voie))
	{
		return false;
	}
	Index += Sens;
	const FHotPointVoiePietons& V = Voies[Voie];
	if (!V.Points.IsValidIndex(Index))
	{
		const int32 Bout = Index < 0 ? 0 : 1;
		const TArray<TPair<int32, int32>>& Suites = V.Suites[Bout];
		if (Suites.Num() == 0)
		{
			Sens = -Sens;
			Index = FMath::Clamp(Index + 2 * Sens, 0, V.Points.Num() - 1);
		}
		else
		{
			const TPair<int32, int32>& S = Suites[Tirage.RandRange(0, Suites.Num() - 1)];
			Voie = S.Key;
			Index = S.Value == 0 ? 0 : Voies[Voie].Points.Num() - 1;
			Sens = S.Value == 0 ? 1 : -1;
		}
	}
	Sortie = Voies[Voie].Points[Index];
	return true;
}

bool UHotPointFoule::PointAuHasard(const FVector& Pres, float RayonCm, FVector& Sortie) const
{
	if (const UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
	{
		FNavLocation Point;
		if (NavigationPrete() && Nav->GetRandomReachablePointInRadius(Pres, RayonCm, Point))
		{
			Sortie = Point.Location;
			return true;
		}
	}
	const float Angle = FMath::FRandRange(0.f, 2.f * PI);
	Sortie = Pres + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.f) * FMath::FRandRange(RayonCm * 0.3f, RayonCm);
	return true;
}

bool UHotPointFoule::PointLoin(const FVector& Depuis, const FVector& Direction, float DistanceCm, FVector& Sortie) const
{
	const FVector Vise = Depuis + Direction.GetSafeNormal2D() * DistanceCm;
	if (Voies.Num() > 0)
	{
		// le point de trottoir le plus proche du point visé (qui reste du bon côté : plus loin du danger que le départ)
		float Meilleure = TNumericLimits<float>::Max();
		for (const FHotPointVoiePietons& V : Voies)
		{
			for (const FVector& P : V.Points)
			{
				const float D = FVector::DistSquared2D(P, Vise);
				if (D < Meilleure && FVector::DotProduct(P - Depuis, Direction) > DistanceCm * 0.4f)
				{
					Meilleure = D;
					Sortie = P;
				}
			}
		}
		if (Meilleure < FMath::Square(DistanceCm))
		{
			return true;
		}
	}
	if (const UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
	{
		FNavLocation Point;
		if (NavigationPrete() && Nav->ProjectPointToNavigation(Vise, Point, FVector(1500.f, 1500.f, 500.f)))
		{
			Sortie = Point.Location;
			return true;
		}
	}
	Sortie = Vise;
	return true;
}

int32 UHotPointFoule::ReserverScene(AHotPointCivil* Civil, const FVector& Pres, float RayonCm, FVector& Place, float& LacetDeg, FName& Groupe)
{
	int32 Meilleure = INDEX_NONE;
	float Distance = RayonCm;
	for (int32 I = 0; I < Scenes.Num(); ++I)
	{
		const FHotPointPlaceScene& S = Scenes[I];
		if (S.Occupant.IsValid() && !S.Occupant->EstMort())
		{
			continue;
		}
		const float D = FVector::Dist2D(S.Place, Pres);
		if (D < Distance)
		{
			Distance = D;
			Meilleure = I;
		}
	}
	if (Meilleure != INDEX_NONE)
	{
		Scenes[Meilleure].Occupant = Civil;
		Place = Scenes[Meilleure].Place;
		LacetDeg = Scenes[Meilleure].LacetDeg;
		Groupe = Scenes[Meilleure].Groupe;
	}
	return Meilleure;
}

void UHotPointFoule::LibererScene(int32 Indice, AHotPointCivil* Civil)
{
	if (Scenes.IsValidIndex(Indice) && (Scenes[Indice].Occupant.Get() == Civil || !Scenes[Indice].Occupant.IsValid()))
	{
		Scenes[Indice].Occupant.Reset();
	}
}

// ------------------------------------------------------------------------------------------------ ce que la foule entend et dit

void UHotPointFoule::SurCrime(const FHotPointCrime& Crime)
{
	const bool bTir = Crime.Type == EHotPointTypeCrime::Tir;
	const bool bCoup = Crime.Type == EHotPointTypeCrime::Coup;
	const bool bVol = Crime.Acte == FoVolRemarque || Crime.Acte == FoVolArrache;
	// une alarme qui sonne, un commerce braqué ou cambriolé (S13 : Alarme, ButinPorte) : ceux qui sont là fuient ou se cachent ;
	// les actes des civils eux-mêmes (tué, braqué : ils ont déjà réagi au tir ou à l'arme) n'y comptent pas
	// alarme sonore seulement (l'alarme muette d'un cambriolage discret ne s'entend pas) ; d'un commerce, seuls les actes qui se voient
	// (braquage du gérant, gérant tué : Foule.csv, actes_vus) : une fouille, un retrait ou un sabotage discrets ne font fuir personne
	const bool bAlarme = Crime.Type == EHotPointTypeCrime::Alarme && Crime.Acte != FoCambriolageDiscret;
	const bool bCommerce = Crime.Type == EHotPointTypeCrime::ButinPorte && !Crime.Acte.IsNone()
		&& FoDansListe(HotPointPnjTables::Foule().actes_vus, Crime.Acte.ToString());
	if (bAlarme || bCommerce)
	{
		const FHotPointLigneFoule& F = HotPointPnjTables::Foule();
		const float Rayon = bAlarme ? FoAlarmeCm : F.audition_coup_m * 100.f;
		for (const TWeakObjectPtr<AHotPointCivil>& Faible : Liste)
		{
			AHotPointCivil* C = Faible.Get();
			AHotPointCivilIA* IA = FoIA(C);
			if (IA && !C->EstMort() && FVector::Dist(C->GetActorLocation(), Crime.Lieu) <= Rayon)
			{
				IA->Entendre(Crime.Lieu, Crime.Auteur, false, false);
			}
		}
		return;
	}
	if (!bTir && !bCoup && !bVol)
	{
		return;   // un vol en douce sans témoin (VOL_CIVIL_DISCRET) : personne ne remarque rien (créateur, 07/11)
	}
	const FHotPointLigneFoule& F = HotPointPnjTables::Foule();
	AActor* Auteur = Crime.Auteur;
	const FVector Lieu = Auteur ? Auteur->GetActorLocation() : Crime.Lieu;
	for (const TWeakObjectPtr<AHotPointCivil>& Faible : Liste)
	{
		AHotPointCivil* C = Faible.Get();
		AHotPointCivilIA* IA = FoIA(C);
		if (!IA || C->EstMort())
		{
			continue;
		}
		if (C == Crime.Victime)
		{
			// la victime d'un vol remarqué ou arraché (S6) ; une victime de coup ou de balle passe par TakeDamage
			if (bVol)
			{
				IA->Entendre(Lieu, Auteur, false, true);
			}
			continue;
		}
		const FVector Tete = C->GetActorLocation() + FVector(0.f, 0.f, 60.f);
		const float Distance = FVector::Dist(Tete, Lieu) / 100.f;
		if (bTir)
		{
			if (Distance > F.audition_tir_m)
			{
				continue;
			}
			// un bâtiment entre eux : il l'entend de moins loin
			FHitResult Touche;
			FCollisionQueryParams Params(SCENE_QUERY_STAT(HotPointFouleTir), false, C);
			if (Auteur)
			{
				Params.AddIgnoredActor(Auteur);
			}
			const bool bMur = GetWorld()->LineTraceSingleByChannel(Touche, Lieu + FVector(0.f, 0.f, 50.f), Tete, ECC_Visibility, Params);
			if (bMur && Distance > F.audition_tir_mur_m)
			{
				continue;
			}
		}
		else if (Distance > F.audition_coup_m)
		{
			continue;
		}
		IA->Entendre(Lieu, Auteur, bTir, false);
	}
}

void UHotPointFoule::Contagion(AHotPointCivil* Source, const FVector& Lieu, AActor* Auteur)
{
	const FHotPointLigneFoule& F = HotPointPnjTables::Foule();
	if (!Source)
	{
		return;
	}
	for (const TWeakObjectPtr<AHotPointCivil>& Faible : Liste)
	{
		AHotPointCivil* C = Faible.Get();
		AHotPointCivilIA* IA = FoIA(C);
		if (IA && C != Source && !C->EstMort() && FVector::Dist2D(C->GetActorLocation(), Source->GetActorLocation()) <= F.contagion_m * 100.f)
		{
			IA->Contagion(Lieu, Auteur);
		}
	}
}

#if WITH_AUTOMATION_TESTS
int32 UHotPointFoule::AvancerClientsPourEssai(FName Lieu)
{
	int32 Nombre = 0;
	for (FComptoir& C : Comptoirs)
	{
		if (C.Lieu != Lieu) continue;
		C.ProchainS = 0.;
		++Nombre;
	}
	return Nombre;
}
#endif

void UHotPointFoule::AjouterComptoirPourEssai(FName Lieu, const FTransform& Place)
{
	FComptoir C;
	C.Lieu = Lieu;
	C.Place = Place;
	Comptoirs.Add(C);
}

void UHotPointFoule::TemoinAppel(AHotPointCivil* Temoin, AActor* Auteur, const FVector& Lieu, FName Source)
{
	OnTemoinAppel.Broadcast(Temoin, Auteur, Lieu, Source);
}

void UHotPointFoule::CivilCede(AHotPointCivil* Civil, AActor* Bandit)
{
	OnCivilCede.Broadcast(Civil, Bandit);
}

void UHotPointFoule::SurCivilMort(AHotPointCivil* Civil, AActor* Auteur)
{
	Morts.Add(Civil, Heure());
	OnCivilTue.Broadcast(Civil, Auteur);
}

// ------------------------------------------------------------------------------------------------ heure, scènes d'essai, ordre, corps

bool UHotPointFoule::EstNuit() const
{
	const FHotPointLigneFoule& F = HotPointPnjTables::Foule();
	float H = 12.f;
	const UHotPointHorloge* Horloge = UHotPointHorloge::Get(this);
	return Horloge && Horloge->Heure(H) && UHotPointHorloge::DansLaPlage(H, F.nuit_debut_h, F.nuit_fin_h);
}

bool UHotPointFoule::TerrassesOuvertes() const
{
	const FHotPointLigneFoule& F = HotPointPnjTables::Foule();
	float H = 12.f;
	const UHotPointHorloge* Horloge = UHotPointHorloge::Get(this);
	// sans horloge (quartier gris, essais) : ouvertes
	return !Horloge || !Horloge->Heure(H) || UHotPointHorloge::DansLaPlage(H, F.terrasse_ouverture_h, F.terrasse_fermeture_h);
}

int32 UHotPointFoule::CibleParJoueur() const
{
	const FHotPointLigneFoule& F = HotPointPnjTables::Foule();
	return EstNuit() ? FMath::Max(1, FMath::RoundToInt(F.par_joueur * F.densite_nuit)) : F.par_joueur;
}

int32 UHotPointFoule::Plafond() const
{
	const FHotPointLigneFoule& F = HotPointPnjTables::Foule();
	return EstNuit() ? FMath::Max(1, FMath::RoundToInt(F.plafond * F.densite_nuit)) : F.plafond;
}

void UHotPointFoule::AjouterScenePourEssai(const FVector& Place, float LacetDeg, FName Groupe)
{
	FHotPointPlaceScene S;
	S.Place = Place;
	S.LacetDeg = LacetDeg;
	S.Groupe = Groupe;
	Scenes.Add(S);
}

int32 UHotPointFoule::OrdreATerre(AActor* Bandit)
{
	const APawn* Pion = Cast<APawn>(Bandit);
	if (!HotPointActeur::ArmeAFeu(Pion))
	{
		return 0;   // un cri sans arme sortie ne fait coucher personne
	}
	const FHotPointLigneFoule& F = HotPointPnjTables::Foule();
	const FVector Yeux = Pion->GetPawnViewLocation();
	int32 Nombre = 0;
	for (const TWeakObjectPtr<AHotPointCivil>& Faible : Liste)
	{
		AHotPointCivil* C = Faible.Get();
		AHotPointCivilIA* IA = FoIA(C);
		if (!IA || C->EstMort() || FVector::Dist(C->GetActorLocation(), Yeux) > F.a_terre_ordre_m * 100.f)
		{
			continue;
		}
		// il voit le bandit (rien de solide entre eux) : il obéit
		FHitResult Touche;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(HotPointFouleATerre), false, Bandit);
		Params.AddIgnoredActor(C);
		if (GetWorld()->LineTraceSingleByChannel(Touche, Yeux, C->GetActorLocation() + FVector(0.f, 0.f, 50.f), ECC_Visibility, Params))
		{
			continue;
		}
		IA->OrdreATerre(Bandit);
		++Nombre;
	}
	return Nombre;
}

bool UHotPointFoule::CommerceProche(const FVector& Pres, float RayonCm, FVector& Sortie) const
{
	float Meilleure = RayonCm;
	bool bTrouve = false;
	for (const FComptoir& C : Comptoirs)
	{
		const float D = FVector::Dist2D(C.Place.GetLocation(), Pres);
		if (D < Meilleure)
		{
			Meilleure = D;
			Sortie = C.Place.GetLocation();
			bTrouve = true;
		}
	}
	return bTrouve;
}

AActor* UHotPointFoule::CorpsVisible(const AHotPointCivil* Temoin, float RayonCm, const TArray<TWeakObjectPtr<AActor>>& DejaVus) const
{
	if (!Temoin)
	{
		return nullptr;
	}
	const FVector Tete = Temoin->GetActorLocation() + FVector(0.f, 0.f, 60.f);
	for (const TPair<TWeakObjectPtr<AHotPointCivil>, double>& Mort : Morts)
	{
		AHotPointCivil* Corps = Mort.Key.Get();
		if (!Corps || Corps == Temoin || DejaVus.Contains(Corps) || FVector::Dist(Corps->GetActorLocation(), Tete) > RayonCm)
		{
			continue;
		}
		FHitResult Touche;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(HotPointFouleCorps), false, Temoin);
		Params.AddIgnoredActor(Corps);
		if (!GetWorld()->LineTraceSingleByChannel(Touche, Tete, Corps->GetActorLocation(), ECC_Visibility, Params))
		{
			return Corps;
		}
	}
	return nullptr;
}

// ------------------------------------------------------------------------------------------------ distributeurs (T06d D10)

AActor* UHotPointFoule::ReserverDistributeur(AHotPointCivil* Civil, FVector& Place, float& LacetDeg)
{
	UHotPointDistributeurs* Distributeurs = UHotPointDistributeurs::Get(this);
	if (!Civil || !Distributeurs)
	{
		return nullptr;
	}
	// la liste suit les distributeurs posés (S13 les pose au début de la partie, les essais à la main)
	for (const TObjectPtr<AHotPointDistributeur>& Machine : Distributeurs->GetDistributeurs())
	{
		if (Machine && !PlacesDistributeurs.ContainsByPredicate([&Machine](const FPlaceDistributeur& P) { return P.Machine.Get() == Machine.Get(); }))
		{
			FPlaceDistributeur P;
			P.Machine = Machine.Get();
			PlacesDistributeurs.Add(P);
		}
	}
	const FHotPointLigneDistributeur& R = Distributeurs->GetRegles();
	const FHotPointLigneFoule& F = HotPointPnjTables::Foule();
	// un retrait par distributeur toutes les jour / 69 secondes (104 s pour une journée de 2 h : T06d D10)
	const double Rythme = F.jour_jeu_s / FMath::Max(1.f, R.civil_retraits_par_jour_jeu);
	const double T = Heure();
	for (FPlaceDistributeur& P : PlacesDistributeurs)
	{
		const AHotPointDistributeur* D = Cast<AHotPointDistributeur>(P.Machine.Get());
		if (!D || P.Occupant.IsValid() || T - P.DernierRetraitS < Rythme
			|| FVector::Dist2D(D->GetActorLocation(), Civil->GetActorLocation()) > R.civil_detour_m * 100.f)
		{
			continue;
		}
		// libre et en service : ni vidé, ni en alarme, ni forcé, ni occupé par un joueur, grappe pas en recharge
		if (D->EstVide() || D->AlarmeSonne() || D->EstForcageEnCours() || D->GetOccupant() || Distributeurs->GrappeEnRecharge(D->GetGrappe()))
		{
			continue;
		}
		// devant l'écran (l'avant de l'acteur, +X : HotPointDistributeur.cpp), tourné vers lui
		const FBox Boite = D->CalculateComponentsBoundingBoxInLocalSpace(true);
		const float Avant = (Boite.IsValid ? static_cast<float>(Boite.Max.X) : 40.f) + 45.f;
		Place = AuSol(D->GetActorLocation() + D->GetActorForwardVector() * Avant);
		LacetDeg = D->GetActorRotation().Yaw + 180.f;
		P.Occupant = Civil;
		P.DernierRetraitS = T;
		return P.Machine.Get();
	}
	return nullptr;
}

void UHotPointFoule::LibererDistributeur(AActor* Machine, AHotPointCivil* Civil)
{
	for (FPlaceDistributeur& P : PlacesDistributeurs)
	{
		if (P.Machine.Get() == Machine && (P.Occupant.Get() == Civil || !P.Occupant.IsValid()))
		{
			P.Occupant.Reset();
		}
	}
}

// ------------------------------------------------------------------------------------------------ chocs de voiture (GAME_DESIGN §6)

void UHotPointFoule::VerifierChocsVoitures()
{
	UWorld* Monde = GetWorld();
	if (!Monde || Liste.Num() == 0)
	{
		PositionsVoitures.Reset();
		return;
	}
	const FHotPointLigneFoule& F = HotPointPnjTables::Foule();
	const double T = Heure();
	TMap<TWeakObjectPtr<APawn>, FVector> Nouvelles;
	for (const TWeakObjectPtr<APawn>& Faible : VoituresConnues)
	{
		APawn* Voiture = Faible.Get();
		if (!Voiture || Voiture->IsA<ACharacter>())
		{
			continue;   // un joueur à pied : la bousculade (cerveau du civil)
		}
		const FVector Ici = Voiture->GetActorLocation();
		const FVector* Avant = PositionsVoitures.Find(Voiture);
		Nouvelles.Add(Voiture, Ici);
		const float Vitesse = Voiture->GetVelocity().Size2D();
		if (!Avant || Vitesse < FoVoitureMinCms)
		{
			continue;
		}
		// la caisse de la voiture dans son repère, élargie de la capsule d'un civil ; le civil vu depuis la voiture, avant et après son pas
		FBox Caisse = Voiture->CalculateComponentsBoundingBoxInLocalSpace(true);
		if (!Caisse.IsValid)
		{
			continue;
		}
		const float Marge = 34.f + F.voiture_marge_cm;
		Caisse = Caisse.ExpandBy(FVector(Marge, Marge, 90.f));
		const FTransform Repere = Voiture->GetActorTransform();
		const FVector Pas = Repere.InverseTransformVectorNoScale(Ici - *Avant);
		const float Portee = Caisse.GetExtent().Size2D() + Pas.Size2D() + 200.f;
		for (const TWeakObjectPtr<AHotPointCivil>& FaibleCivil : Liste)
		{
			AHotPointCivil* C = FaibleCivil.Get();
			if (!C || C->EstMort() || FVector::Dist2D(C->GetActorLocation(), Ici) > Portee)
			{
				continue;
			}
			const double* Dernier = DerniersChocs.Find(C);
			if (Dernier && T - *Dernier < FoChocReposS)
			{
				continue;
			}
			const FVector Apres = Repere.InverseTransformPositionNoScale(C->GetActorLocation());
			const FVector Debut = Apres + Pas;
			const FVector Trajet = Apres - Debut;
			const bool bTouche = Caisse.IsInside(Apres) || (!Trajet.IsNearlyZero() && FMath::LineBoxIntersection(Caisse, Debut, Apres, Trajet));
			if (!bTouche)
			{
				continue;
			}
			DerniersChocs.Add(C, T);
			AHotPointCivilIA* IA = FoIA(C);
			if (Vitesse < F.voiture_renverse_cms)
			{
				// au pas : bousculé du bon côté
				if (IA)
				{
					IA->SurPoussee(Voiture);
				}
				continue;
			}
			// renversé (blessé, à terre) ou tué au-delà de 40 km/h ; les témoins voient un coup (réactions), la mort fait CIVIL_TUE
			const float Part = FMath::Clamp((Vitesse - F.voiture_renverse_cms) / FMath::Max(1.f, F.voiture_tue_cms - F.voiture_renverse_cms), 0.f, 1.f);
			const float Degats = Vitesse >= F.voiture_tue_cms ? C->GetVie() + 1.f : FMath::Lerp(F.voiture_degats_min, F.vie * 0.9f, Part);
			if (Vitesse < F.voiture_tue_cms)
			{
				HotPointVille::DiffuserCrime(this, EHotPointTypeCrime::Coup, Voiture, C, C->GetActorLocation(), NAME_None);
			}
			C->TakeDamage(Degats, FDamageEvent(), Voiture->GetController(), Voiture);
		}
	}
	PositionsVoitures = MoveTemp(Nouvelles);
	DerniersChocs = DerniersChocs.FilterByPredicate([T](const TPair<TWeakObjectPtr<AHotPointCivil>, double>& P) { return P.Key.IsValid() && T - P.Value < 5.0; });
}

// ------------------------------------------------------------------------------------------------ photos du lanceur

void UHotPointFoule::PhotosCivils()
{
	UWorld* Monde = GetWorld();
	APlayerController* PC = Monde ? Monde->GetFirstPlayerController() : nullptr;
	APawn* Joueur = PC ? PC->GetPawn() : nullptr;
	if (!Joueur || !bCharge)
	{
		return;
	}
	const double T = FPlatformTime::Seconds();
	auto Photo = [this](int32 N)
	{
		const FString Chemin = FPaths::ProjectSavedDir() / FString::Printf(TEXT("Claude/S11/photos/civils_%d.png"), N);
		FScreenshotRequest::RequestScreenshot(Chemin, false, false);
	};
	auto Poser = [this, Joueur](int32 Nombre, int32 Depart)
	{
		for (const TWeakObjectPtr<AHotPointCivil>& Ancien : PhotoCivils)
		{
			Retirer(Ancien.Get());
		}
		PhotoCivils.Reset();
		const FVector Avant = Joueur->GetActorForwardVector().GetSafeNormal2D();
		const FVector Droite = FVector::CrossProduct(FVector::UpVector, Avant);
		static const TCHAR* Types[] = { TEXT("CIVIL_01"), TEXT("CIVIL_02"), TEXT("CIVIL_03"), TEXT("CIVIL_04"), TEXT("CIVIL_05"), TEXT("CIVIL_07"), TEXT("CIVIL_09"), TEXT("CIVIL_10"), TEXT("CIVIL_12"), TEXT("CIVIL_13"), TEXT("CIVIL_16"), TEXT("CIVIL_17") };
		for (int32 I = 0; I < Nombre; ++I)
		{
			const int32 Rang = I / 4;
			const float Cote = (I % 4 - 1.5f) * 320.f + 120.f;
			const FVector Ou = AuSol(Joueur->GetActorLocation() + Avant * (900.f + 330.f * Rang) + Droite * Cote);
			if (AHotPointCivil* C = FaireApparaitre(FName(Types[(Depart + I) % UE_ARRAY_COUNT(Types)]), EHotPointRoleCivil::Passant, Ou, Joueur->GetActorRotation().Yaw + 180.f + 25.f * (I % 3 - 1)))
			{
				PhotoCivils.Add(C);
			}
		}
	};
	if (PhotoEtape < 0)
	{
		PhotoEtape = 0;
		PhotoT0 = T;
		bAuto = false;
		for (AHotPointCivil* C : Civils())
		{
			Retirer(C);
		}
		IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir() / TEXT("Claude/S11/photos")), true);
		return;
	}
	const double Ecoule = T - PhotoT0;
	auto Ia = [this](int32 I) -> AHotPointCivilIA*
	{
		return PhotoCivils.IsValidIndex(I) ? FoIA(PhotoCivils[I].Get()) : nullptr;
	};
	switch (PhotoEtape)
	{
	case 0:   // 6 s : le jeu se pose ; une rangée de passants qui marchent
		if (Ecoule > 6.0)
		{
			Poser(8, 0);
			PhotoEtape = 1;
			PhotoT0 = T;
		}
		break;
	case 1:   // 5 s de marche, photo
		if (Ecoule > 5.0)
		{
			Photo(1);
			PhotoEtape = 2;
			PhotoT0 = T;
		}
		break;
	case 2:   // les activités : téléphone, pause, discussion
		if (Ecoule > 1.5)
		{
			Poser(8, 3);
			PhotoEtape = 3;
			PhotoT0 = T;
		}
		break;
	case 3:
		if (Ecoule > 0.8)
		{
			static const TCHAR* Activites[] = { TEXT("TELEPHONE"), TEXT("PAUSE"), TEXT("FLANER"), TEXT("LACETS") };
			for (int32 I = 4; I < 8; ++I)
			{
				if (AHotPointCivilIA* IA = Ia(I))
				{
					IA->CommencerActivite(Activites[I % 4], 60.f);
				}
			}
			if (AHotPointCivilIA* A = Ia(0)) { if (PhotoCivils.IsValidIndex(1)) { A->CommencerDiscussion(PhotoCivils[1].Get(), 60.f, 5); } }
			if (AHotPointCivilIA* B = Ia(1)) { if (PhotoCivils.IsValidIndex(0)) { B->CommencerDiscussion(PhotoCivils[0].Get(), 60.f, 5); } }
			if (AHotPointCivilIA* C = Ia(2)) { C->CommencerActivite(TEXT("PHOTO"), 60.f); }
			if (AHotPointCivilIA* D = Ia(3)) { D->CommencerActivite(TEXT("VITRINE"), 60.f); }
			PhotoEtape = 4;
			PhotoT0 = T;
		}
		break;
	case 4:
		if (Ecoule > 5.0)
		{
			Photo(2);
			PhotoEtape = 5;
			PhotoT0 = T;
		}
		break;
	case 5:   // un coup de feu du joueur : fuite, cachette, couché, appel
		if (Ecoule > 1.0)
		{
			Poser(8, 6);
			PhotoEtape = 6;
			PhotoT0 = T;
		}
		break;
	case 6:
		if (Ecoule > 1.0)
		{
			HotPointVille::DiffuserCrime(this, EHotPointTypeCrime::Tir, Joueur, nullptr, Joueur->GetActorLocation(), NAME_None);
			for (int32 I = 0; I < PhotoCivils.Num(); ++I)
			{
				if (AHotPointCivilIA* IA = Ia(I))
				{
					IA->ReagirPourEssai(I % 4 == 1 ? EHotPointModeCivil::Cache : (I % 4 == 2 ? EHotPointModeCivil::Couche : EHotPointModeCivil::Fuite), Joueur->GetActorLocation(), 20.f);
				}
			}
			PhotoEtape = 7;
			PhotoT0 = T;
		}
		break;
	case 7:
		if (Ecoule > 2.2)
		{
			Photo(3);
			PhotoEtape = 8;
			PhotoT0 = T;
		}
		break;
	case 8:   // braqués : mains levées et donner
		if (Ecoule > 1.0)
		{
			Poser(8, 1);
			PhotoEtape = 9;
			PhotoT0 = T;
		}
		break;
	case 9:
		if (Ecoule > 0.8)
		{
			for (int32 I = 0; I < PhotoCivils.Num(); ++I)
			{
				if (AHotPointCivilIA* IA = Ia(I))
				{
					IA->CommencerActivite(I % 3 == 0 ? TEXT("DONNER") : TEXT("MAINS_LEVEES"), 60.f);
				}
			}
			PhotoEtape = 10;
			PhotoT0 = T;
		}
		break;
	case 10:
		if (Ecoule > 3.0)
		{
			Photo(4);
			PhotoEtape = 11;
			PhotoT0 = T;
		}
		break;
	case 11:   // un volé qui frappe, un autre qui tire
		if (Ecoule > 1.0)
		{
			Poser(4, 9);
			PhotoEtape = 12;
			PhotoT0 = T;
		}
		break;
	case 12:
		if (Ecoule > 0.8)
		{
			if (AHotPointCivilIA* IA = Ia(1)) { IA->Riposter(Joueur, true); }
			if (AHotPointCivilIA* IA = Ia(2)) { IA->Riposter(Joueur, false); }
			PhotoEtape = 13;
			PhotoT0 = T;
		}
		break;
	case 13:
		if (Ecoule > 1.2)
		{
			Photo(5);
			PhotoEtape = 14;
			PhotoT0 = T;
		}
		break;
	case 14:
		if (Ecoule > 2.0)
		{
			FPlatformMisc::RequestExit(false);
			PhotoEtape = 15;
		}
		break;
	default:
		break;
	}
}
