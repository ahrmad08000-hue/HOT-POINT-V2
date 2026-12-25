// La scène de crime : voir HotPointIndices.h

#include "Crime/HotPointIndices.h"
#include "Crime/HotPointIndicesActeurs.h"
#include "Crime/HotPointIndicesCarnet.h"
#include "Crime/HotPointIndicesDonnees.h"
#include "HotPoint.h"
#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointEvenements.h"
#include "Player/HotPointInteractif.h"
#include "Police/HotPointPolice.h"
#include "Police/HotPointPolicierIA.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "GameFramework/Character.h"
#include "Weapons/HotPointArmes.h"
#include "Weapons/HotPointSante.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

namespace
{
	FString Duree(double Secondes)
	{
		const int32 S = FMath::Max(0, FMath::RoundToInt(Secondes));
		return S < 60 ? FString::Printf(TEXT("%d s"), S) : FString::Printf(TEXT("%d min %02d s"), S / 60, S % 60);
	}

	float LacetVers(const FVector& De, const FVector& Vers)
	{
		const FVector D = Vers - De;
		return static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)));
	}

	const FName FamillesPlaquettes[] = { TEXT("PLAQUETTE_CLASSIQUE"), TEXT("PLAQUETTE_CONE") };

	/** La clé d'un tireur : son état de joueur (survit à sa réapparition), sinon son personnage (PNJ) */
	UObject* CleTireur(const AHotPointIndicesTas* T)
	{
		return T->EtatTireur.IsValid() ? static_cast<UObject*>(T->EtatTireur.Get()) : static_cast<UObject*>(T->Tireur.Get());
	}
}

// ============================================================================================================
// Le sous-système
// ============================================================================================================

UHotPointIndices* UHotPointIndices::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointIndices>() : nullptr;
}

bool UHotPointIndices::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld();
}

void UHotPointIndices::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Collection.InitializeDependency<UHotPointEvenements>();
	Brancher(UHotPointEvenements::Get(this));
}

void UHotPointIndices::Deinitialize()
{
	Brancher(nullptr);
	Super::Deinitialize();
}

TStatId UHotPointIndices::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UHotPointIndices, STATGROUP_Tickables);
}

void UHotPointIndices::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (PeutAgir())
	{
		Avancer(DeltaTime);
	}
}

bool UHotPointIndices::PeutAgir() const
{
	const UWorld* Monde = GetWorld();
	return !Monde || UHotPointEvenements::DiffuseDans(Monde->GetNetMode());
}

void UHotPointIndices::Brancher(UHotPointEvenements* Evenements)
{
	if (UHotPointEvenements* Ancien = Canal.Get())
	{
		Ancien->OnCrime.Remove(HCrime);
		Ancien->OnMisATerre.Remove(HATerre);
		Ancien->OnArrestation.Remove(HArrestation);
	}
	Canal = Evenements;
	if (Evenements)
	{
		HCrime = Evenements->OnCrime.AddUObject(this, &UHotPointIndices::SurCrime);
		HATerre = Evenements->OnMisATerre.AddUObject(this, &UHotPointIndices::SurMisATerre);
		HArrestation = Evenements->OnArrestation.AddUObject(this, &UHotPointIndices::SurArrestation);
	}
}

bool UHotPointIndices::EstPolice(const AActor* Acteur)
{
	if (!Acteur)
	{
		return false;
	}
	if (const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(Acteur))
	{
		return Etat->GetEquipe() == EHotPointEquipe::Police;
	}
	const APawn* Pion = Cast<APawn>(Acteur);
	return Pion && Cast<AHotPointPolicierIA>(Pion->GetController()) != nullptr;
}

FString UHotPointIndices::NomDe(const AActor* Acteur)
{
	if (!Acteur)
	{
		return TEXT("inconnu");
	}
	if (const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(Acteur))
	{
		if (!Etat->GetPlayerName().IsEmpty())
		{
			return Etat->GetPlayerName();
		}
	}
	return Acteur->GetName();
}

// ============================================================================================================
// Ce que disent les autres systèmes
// ============================================================================================================

void UHotPointIndices::SurCrime(const FHotPointCrime& Crime)
{
	if (!PeutAgir() || Crime.Type != EHotPointTypeCrime::Tir || !Crime.Auteur)
	{
		return;
	}
	// l'arme en main si c'est une arme à feu ; sinon celle dont les tirs ont cet acte (un tir sans arme en main : essais, PNJ)
	const UHotPointArmes* Armes = Crime.Auteur->FindComponentByClass<UHotPointArmes>();
	const FName Arme = (Armes && Armes->EstArmeAFeu()) ? Armes->GetArme() : HotPointIndicesDonnees::ArmeParActe(Crime.Acte);
	TasPourTir(Crime.Auteur, Arme, Crime.Victime);
}

void UHotPointIndices::SurMisATerre(AActor* Victime, AActor* Auteur)
{
	if (!PeutAgir() || !Victime)
	{
		return;
	}
	PoserMarque(Victime, Auteur, static_cast<uint8>(EHotPointGenreMarque::Chute), Victime->GetActorLocation(), Victime->GetActorRotation().Yaw, FString());
}

void UHotPointIndices::SurArrestation(AActor* Policier, AActor* Bandit)
{
	if (!PeutAgir() || !Bandit)
	{
		return;
	}
	PoserMarque(Bandit, Policier, static_cast<uint8>(EHotPointGenreMarque::Arrestation), Bandit->GetActorLocation(), Bandit->GetActorRotation().Yaw, FString());
}

AHotPointIndicesMarque* UHotPointIndices::SignalerMort(AActor* Mort, AActor* Auteur, const FVector& Lieu, float LacetDeg, const FString& Role)
{
	if (!PeutAgir())
	{
		return nullptr;
	}
	return PoserMarque(Mort, Auteur, static_cast<uint8>(EHotPointGenreMarque::Mort), Lieu, LacetDeg, Role);
}

// ============================================================================================================
// Poser les traces
// ============================================================================================================

FVector UHotPointIndices::Sol(const FVector& Lieu, const AActor* Ignore) const
{
	const UWorld* Monde = GetWorld();
	if (!Monde)
	{
		return Lieu;
	}
	FCollisionQueryParams Requete(SCENE_QUERY_STAT(IndicesSol), false, Ignore);
	FHitResult Touche;
	if (Monde->LineTraceSingleByObjectType(Touche, Lieu + FVector(0.f, 0.f, 50.f), Lieu - FVector(0.f, 0.f, 300.f), FCollisionObjectQueryParams(ECC_WorldStatic), Requete))
	{
		return Touche.ImpactPoint;
	}
	return Lieu;
}

uint8 UHotPointIndices::PlaceLibre(const FVector& Lieu, float LacetDeg, const AActor* Ignore) const
{
	const UWorld* Monde = GetWorld();
	if (!Monde)
	{
		return 20;
	}
	FCollisionQueryParams Requete(SCENE_QUERY_STAT(IndicesPlace), false, Ignore);
	const FVector Bas = Lieu + FVector(0.f, 0.f, 30.f);
	const FVector Axe = FRotator(0.f, LacetDeg, 0.f).Vector();
	double Libre = 0.0;
	for (const double Sens : { 1.0, -1.0 })
	{
		FHitResult Mur;
		const FVector Fin = Bas + Axe * Sens * 100.0;
		Libre += Monde->LineTraceSingleByObjectType(Mur, Bas, Fin, FCollisionObjectQueryParams(ECC_WorldStatic), Requete) ? Mur.Distance : 100.0;
	}
	return static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(Libre / 10.0), 0, 20));
}

UHotPointIndices::FScene* UHotPointIndices::TrouverScene(int32 Id)
{
	return Scenes.FindByPredicate([Id](const FScene& S) { return S.Id == Id; });
}

UHotPointIndices::FScene& UHotPointIndices::SceneEn(const FVector& Lieu)
{
	const float Rayon = HotPointIndicesDonnees::Reglages().scene_rayon_cm;
	for (FScene& S : Scenes)
	{
		if (FVector::Dist2D(S.Centre, Lieu) <= Rayon && FMath::Abs(S.Centre.Z - Lieu.Z) < 400.f)
		{
			return S;
		}
	}
	FScene& S = Scenes.AddDefaulted_GetRef();
	S.Id = ProchaineScene++;
	S.Centre = Lieu;
	S.HeureCreation = Horloge;
	S.FamillePlaquette = FamillesPlaquettes[FMath::RandRange(0, static_cast<int32>(UE_ARRAY_COUNT(FamillesPlaquettes)) - 1)];
	return S;
}

AHotPointIndicesTas* UHotPointIndices::TasPourTir(AActor* Tireur, FName Arme, AActor* Victime)
{
	UWorld* Monde = GetWorld();
	FHotPointLigneIndiceArme LigneArme;
	if (!Monde || !Tireur || !HotPointIndicesDonnees::TrouverArme(Arme, LigneArme) || LigneArme.douille.IsNone() || LigneArme.douille == TEXT("AUCUNE"))
	{
		return nullptr;
	}
	const FHotPointLigneIndices& R = HotPointIndicesDonnees::Reglages();
	const FVector Pos = Tireur->GetActorLocation();
	const FRotator Lacet(0.f, Tireur->GetActorRotation().Yaw, 0.f);
	const FVector Ejection = Pos + FRotationMatrix(Lacet).GetUnitAxis(EAxis::Y) * R.douille_ejection_droite_cm - Lacet.Vector() * 20.f;
	const int32 Plein = FMath::Clamp(R.tas_max_douilles, 1, 255);

	// le tas du même tireur, tout près, récent et pas plein : la douille s'y ajoute (plein : un tas de plus à côté, D1)
	for (const TWeakObjectPtr<AHotPointIndicesTas>& Faible : Tas)
	{
		AHotPointIndicesTas* T = Faible.Get();
		if (T && T->Tireur.Get() == Tireur && T->Etat == EHotPointEtatTas::AuSol && T->Famille == LigneArme.douille && T->Nombre < Plein
			&& Horloge - T->HeureDernierTir <= R.tas_fenetre_s && FVector::Dist2D(T->GetActorLocation(), Ejection) <= R.tas_rayon_cm)
		{
			T->HeureDernierTir = Horloge;
			T->PositionTir = Pos;
			T->Suivi.Reset();
			if (Victime && !T->bTrajectoire)
			{
				T->bTrajectoire = true;
				T->TrajectoireLacetDeg = LacetVers(T->GetActorLocation(), Victime->GetActorLocation());
			}
			++T->Nombre;
			DernierTas.Add(Tireur, T);
			if (FScene* S = TrouverScene(T->Scene))
			{
				++S->NbDouilles;
				MettreAJourGravite(*S);
			}
			T->EtatChange();
			return T;
		}
	}

	// sinon un nouveau tas, au sol, à droite du tireur (un peu décalé si le précédent est plein)
	const FVector Lieu = Sol(Ejection + FVector(FMath::FRandRange(-25.f, 25.f), FMath::FRandRange(-25.f, 25.f), 0.f), Tireur);
	const FTransform Place(Lacet, Lieu);
	AHotPointIndicesTas* T = Monde->SpawnActorDeferred<AHotPointIndicesTas>(AHotPointIndicesTas::StaticClass(), Place, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!T)
	{
		return nullptr;
	}
	T->Famille = LigneArme.douille;
	T->Nombre = 1;
	T->Graine = static_cast<int32>(FMath::Rand() ^ (++GrainesDonnees * 7919));
	T->bLisible = !EstPolice(Tireur);
	T->Tireur = Tireur;
	T->EtatTireur = AHotPointEtatJoueur::De(Tireur);
	T->NomTireur = NomDe(Tireur);
	T->Arme = Arme;
	T->HeurePremierTir = Horloge;
	T->HeureDernierTir = Horloge;
	T->PositionTir = Pos;
	if (Victime)
	{
		T->bTrajectoire = true;
		T->TrajectoireLacetDeg = LacetVers(Lieu, Victime->GetActorLocation());
	}
	FScene& S = SceneEn(Lieu);
	const int32 IdScene = S.Id;
	T->Scene = IdScene;
	++S.NbDouilles;
	T->FinishSpawning(Place);
	Tas.Add(T);
	DernierTas.Add(Tireur, T);
	if (FScene* Sc = TrouverScene(IdScene))
	{
		MettreAJourGravite(*Sc);
	}
	Plafonner();
	return T;
}

AHotPointIndicesMarque* UHotPointIndices::PoserMarque(AActor* Personne, AActor* Auteur, uint8 Genre, const FVector& Lieu, float LacetDeg, const FString& Role)
{
	UWorld* Monde = GetWorld();
	if (!Monde)
	{
		return nullptr;
	}
	const EHotPointGenreMarque LeGenre = static_cast<EHotPointGenreMarque>(Genre);
	const FVector Pieds = Sol(Lieu, Personne);

	// une marque qui attend déjà pour cette personne, au même endroit : rien de plus (mise à terre puis menottée sur place, etc.)
	for (const TWeakObjectPtr<AHotPointIndicesMarque>& Faible : Marques)
	{
		AHotPointIndicesMarque* M = Faible.Get();
		if (M && Personne && M->Personne.Get() == Personne && M->Etat == EHotPointEtatMarque::Attente && FVector::Dist2D(M->GetActorLocation(), Pieds) < 150.f)
		{
			if (LeGenre == EHotPointGenreMarque::Mort && M->Genre != EHotPointGenreMarque::Mort)
			{
				// il a succombé là où il était tombé ou menotté
				M->Genre = LeGenre;
				M->bTraitee = false;
				if (!Role.IsEmpty())
				{
					M->NomPersonne = Role;
				}
				if (Auteur)
				{
					M->Auteur = Auteur;
				}
				M->EtatChange();
				if (FScene* S = TrouverScene(M->Scene))
				{
					S->bMort = true;
					MettreAJourGravite(*S);
				}
			}
			return M;
		}
	}
	// deux personnes tombées l'une contre l'autre : une seule silhouette, double
	if (LeGenre == EHotPointGenreMarque::Chute)
	{
		for (const TWeakObjectPtr<AHotPointIndicesMarque>& Faible : Marques)
		{
			AHotPointIndicesMarque* M = Faible.Get();
			if (M && M->Genre == EHotPointGenreMarque::Chute && M->Etat == EHotPointEtatMarque::Attente && !M->bDouble
				&& FVector::Dist2D(M->GetActorLocation(), Pieds) < 120.f)
			{
				M->bDouble = true;
				M->EtatChange();
				return M;
			}
		}
	}

	const FTransform Place(FRotator(0.f, LacetDeg, 0.f), Pieds);
	AHotPointIndicesMarque* M = Monde->SpawnActorDeferred<AHotPointIndicesMarque>(AHotPointIndicesMarque::StaticClass(), Place, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!M)
	{
		return nullptr;
	}
	FScene& S = SceneEn(Pieds);
	const int32 IdScene = S.Id;
	M->Genre = LeGenre;
	M->Etat = EHotPointEtatMarque::Attente;
	M->Graine = static_cast<int32>(FMath::Rand() ^ (++GrainesDonnees * 104729));
	M->Lettre = static_cast<uint8>(((S.ProchaineLettre++ - 1) % 26) + 1);
	M->PlaceLibreDm = PlaceLibre(Pieds, LacetDeg, Personne);
	M->Personne = Personne;
	M->NomPersonne = Role.IsEmpty() ? NomDe(Personne) : Role;
	M->Auteur = Auteur;
	M->HeureFait = Horloge;
	M->HeureEtat = Horloge;
	M->Scene = IdScene;
	if (LeGenre == EHotPointGenreMarque::Mort)
	{
		S.bMort = true;
	}
	M->FinishSpawning(Place);
	Marques.Add(M);
	if (FScene* Sc = TrouverScene(IdScene))
	{
		MettreAJourGravite(*Sc);
	}
	Plafonner();
	return M;
}

void UHotPointIndices::MettreAJourGravite(FScene& Scene)
{
	const FHotPointLigneIndices& R = HotPointIndicesDonnees::Reglages();
	bool bPersonne = false;
	for (const TWeakObjectPtr<AHotPointIndicesMarque>& Faible : Marques)
	{
		bPersonne |= Faible.IsValid() && Faible->Scene == Scene.Id;
	}
	Scene.bGrave = bPersonne || Scene.NbDouilles >= R.scene_grave_douilles;
	// le ruban n'est posé qu'au passage de la police (TraiterScene) ; ici, la housse pliée s'ajoute s'il y a désormais un mort
	if (AHotPointIndicesPerimetre* P = Scene.Perimetre.Get())
	{
		if (Scene.bMort && !P->bMort)
		{
			P->bMort = true;
			P->EtatChange();
		}
	}
}

void UHotPointIndices::PoserPerimetre(FScene& Scene)
{
	UWorld* Monde = GetWorld();
	if (!Monde)
	{
		return;
	}
	const FHotPointLigneIndices& R = HotPointIndicesDonnees::Reglages();
	// le centre : le milieu des traces de la scène ; le rayon : la plus loin, plus la marge
	TArray<FVector> Points;
	for (const TWeakObjectPtr<AHotPointIndicesTas>& T : Tas)
	{
		if (T.IsValid() && T->Scene == Scene.Id)
		{
			Points.Add(T->GetActorLocation());
		}
	}
	for (const TWeakObjectPtr<AHotPointIndicesMarque>& M : Marques)
	{
		if (M.IsValid() && M->Scene == Scene.Id)
		{
			Points.Add(M->GetActorLocation());
		}
	}
	if (Points.IsEmpty())
	{
		return;
	}
	FVector Centre = FVector::ZeroVector;
	for (const FVector& P : Points)
	{
		Centre += P;
	}
	Centre /= Points.Num();
	float Rayon = 0.f;
	for (const FVector& P : Points)
	{
		Rayon = FMath::Max(Rayon, static_cast<float>(FVector::Dist2D(P, Centre)));
	}
	Rayon = FMath::Clamp(Rayon + R.perimetre_marge_cm, R.perimetre_rayon_min_cm, R.perimetre_rayon_max_cm);
	const FVector Pieds = Sol(Centre, nullptr);
	const FTransform Place(FRotator::ZeroRotator, Pieds);
	AHotPointIndicesPerimetre* P = Monde->SpawnActorDeferred<AHotPointIndicesPerimetre>(AHotPointIndicesPerimetre::StaticClass(), Place, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!P)
	{
		return;
	}
	P->RayonCm = Rayon;
	P->Graine = static_cast<int32>(FMath::Rand() ^ (++GrainesDonnees * 15485863));
	const int32 NbPoteaux = FMath::Clamp(FMath::CeilToInt(UE_TWO_PI * Rayon / FMath::Max(100.f, R.perimetre_pas_poteau_cm)), 6, 24);
	P->Poteaux = AHotPointIndicesPerimetre::CalculerPoteaux(Monde, Pieds, Rayon, NbPoteaux, P->Graine);
	P->bMort = Scene.bMort;
	P->Scene = Scene.Id;
	P->HeurePose = Horloge;
	P->FinishSpawning(Place);
	Scene.Perimetre = P;
	Perimetres.Add(P);
}

bool UHotPointIndices::AFaire(const FScene& Scene, bool bIA) const
{
	if (Scene.bGrave && !Scene.Perimetre.IsValid())
	{
		return true;
	}
	for (const TWeakObjectPtr<AHotPointIndicesMarque>& M : Marques)
	{
		if (M.IsValid() && M->Scene == Scene.Id && !M->bTraitee)
		{
			return true;
		}
	}
	if (bIA)
	{
		for (const TWeakObjectPtr<AHotPointIndicesTas>& T : Tas)
		{
			if (T.IsValid() && T->Scene == Scene.Id && T->Etat == EHotPointEtatTas::AuSol && T->bLisible)
			{
				return true;
			}
		}
	}
	return false;
}

// ============================================================================================================
// Relever, ramasser, traiter
// ============================================================================================================

bool UHotPointIndices::ServeurAgirSurTas(AHotPointIndicesTas* T, AActor* Joueur)
{
	if (!PeutAgir() || !T || !Joueur)
	{
		return false;
	}
	// un client tricheur qui demanderait de loin : refusé (le personnage a déjà vérifié la portée ; on revérifie ici)
	if (FVector::Dist(T->GetActorLocation(), Joueur->GetActorLocation()) > 400.f)
	{
		return false;
	}
	const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(Joueur);
	if (!Etat)
	{
		return false;
	}
	if (Etat->GetEquipe() == EHotPointEquipe::Police)
	{
		return Relever(T, Joueur, false);
	}
	if (Etat->GetEquipe() == EHotPointEquipe::Bandit)
	{
		return Effacer(T, Joueur);
	}
	return false;
}

bool UHotPointIndices::Relever(AHotPointIndicesTas* T, AActor* Lecteur, bool bIA)
{
	if (!PeutAgir() || !T || T->Etat != EHotPointEtatTas::AuSol || !T->bLisible || !EstPolice(Lecteur))
	{
		return false;
	}
	FScene* S = TrouverScene(T->Scene);
	if (!S)
	{
		FScene& Nouvelle = SceneEn(T->GetActorLocation());
		T->Scene = Nouvelle.Id;
		S = &Nouvelle;
	}
	const int32 IdScene = S->Id;

	// l'état : relevé, numéroté ; la direction de fuite si le tireur a été vu partir (depuis sa place au dernier tir)
	T->Etat = EHotPointEtatTas::Releve;
	T->Numero = static_cast<uint8>(FMath::Clamp(S->ProchainNumero++, 1, 255));
	T->FamillePlaquette = S->FamillePlaquette;
	T->HeureReleve = Horloge;
	if (!T->Suivi.IsEmpty())
	{
		const FVector Loin = T->Suivi.Last();
		if (FVector::Dist2D(Loin, T->PositionTir) >= 150.f)
		{
			T->bFuite = true;
			T->FuiteLacetDeg = LacetVers(T->PositionTir, Loin);
		}
	}
	T->EtatChange();
	HotPointSons::JouerPourTous(T, TEXT("INDICE"), TEXT("RELEVE"), Lecteur);

	// une preuve contre le joueur qui a tiré (rangée par joueur : elle survit à sa réapparition)
	if (AHotPointEtatJoueur* EtatTireur = T->EtatTireur.Get())
	{
		if (EtatTireur->GetEquipe() != EHotPointEquipe::Police)
		{
			Preuves.FindOrAdd(EtatTireur) += 1;
		}
	}

	// un humain : rapport et carnet tout de suite (une fois par tireur et par scène), puis la scène est traitée ;
	// une IA : TraiterScene regroupe les tas par tireur et signale une fois
	if (!bIA)
	{
		if (!S->TireursSignales.Contains(CleTireur(T)))
		{
			S->TireursSignales.Add(CleTireur(T));
			Signaler({ T }, Lecteur, false);
		}
		TraiterScene(IdScene, Lecteur, false);
	}
	return true;
}

void UHotPointIndices::Signaler(const TArray<AHotPointIndicesTas*>& TasDuTireur, AActor* Lecteur, bool bIA)
{
	if (TasDuTireur.IsEmpty())
	{
		return;
	}
	const AHotPointIndicesTas* Premier = TasDuTireur[0];
	FHotPointRapportIndice Rapport;
	Rapport.Genre = TEXT("DOUILLES");
	Rapport.Lecteur = Lecteur;
	Rapport.bLecteurIA = bIA;
	Rapport.Suspect = Premier->Tireur;
	Rapport.EtatSuspect = Premier->EtatTireur;
	Rapport.NomSuspect = Premier->NomTireur;
	Rapport.bSuspectRecherche = Premier->EtatTireur.IsValid() && Premier->EtatTireur->EstRecherche();
	Rapport.Lieu = Premier->GetActorLocation();
	FHotPointLigneIndiceArme LigneArme;
	if (HotPointIndicesDonnees::TrouverArme(Premier->Arme, LigneArme))
	{
		Rapport.Calibre = LigneArme.calibre;
		Rapport.GenreArme = LigneArme.genre;
	}
	int32 NumeroMin = 255;
	int32 NumeroMax = 0;
	for (const AHotPointIndicesTas* T : TasDuTireur)
	{
		Rapport.Nombre += T->Nombre;
		Rapport.HeureFait = FMath::Max(Rapport.HeureFait, T->HeureDernierTir);
		NumeroMin = FMath::Min<int32>(NumeroMin, T->Numero);
		NumeroMax = FMath::Max<int32>(NumeroMax, T->Numero);
	}
	Rapport.Numero = NumeroMin;
	Rapport.AgeS = Horloge - Rapport.HeureFait;
	const FString Numeros = NumeroMax > NumeroMin ? FString::Printf(TEXT("n°%d-%d"), NumeroMin, NumeroMax) : FString::Printf(TEXT("n°%d"), NumeroMin);
	// règle 6 de T04b : un tireur qui n'est pas recherché n'est pas nommé (la police ne peut rien contre lui)
	const FString Qui = Rapport.bSuspectRecherche ? FString::Printf(TEXT("tireur : %s (recherché)"), *Rapport.NomSuspect) : FString(TEXT("tireur non identifié"));
	Rapport.Texte = FString::Printf(TEXT("[Indice %s] Douilles %s (%s) ×%d, il y a %s — %s%s"), *Numeros, *Rapport.Calibre, *Rapport.GenreArme,
		Rapport.Nombre, *Duree(Rapport.AgeS), *Qui, bIA ? TEXT(" — relevé par l'IA") : TEXT(""));

	EcrireAuxPoliciers(Rapport.Texte, Rapport.Lieu);
	EcrireA(Premier->EtatTireur.Get(), FString::Printf(TEXT("Tes douilles ont été relevées par la police (%s)"), *Numeros), Rapport.Lieu);
	Diffuser(Rapport);
}

void UHotPointIndices::Diffuser(const FHotPointRapportIndice& Rapport)
{
	Rapports.Add(Rapport);
	if (Rapports.Num() > 64)
	{
		Rapports.RemoveAt(0, Rapports.Num() - 64);
	}
	OnRapportIndice.Broadcast(Rapport);
}

bool UHotPointIndices::Effacer(AHotPointIndicesTas* T, AActor* Bandit)
{
	if (!PeutAgir() || !T || T->Etat != EHotPointEtatTas::AuSol || !T->bLisible)
	{
		return false;
	}
	const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(Bandit);
	if (!Etat || Etat->GetEquipe() != EHotPointEquipe::Bandit)
	{
		return false;
	}
	if (FScene* S = TrouverScene(T->Scene))
	{
		S->NbDouilles = FMath::Max(0, S->NbDouilles - T->Nombre);
		MettreAJourGravite(*S);
	}
	T->Etat = EHotPointEtatTas::Ramasse;
	T->EtatChange();
	HotPointSons::JouerPourTous(T, TEXT("INDICE"), TEXT("RAMASSE"), Bandit);
	T->SetLifeSpan(1.5f);
	Tas.Remove(T);
	return true;
}

void UHotPointIndices::TraiterScene(int32 Id, AActor* Qui, bool bIA)
{
	if (!PeutAgir())
	{
		return;
	}
	FScene* S = TrouverScene(Id);
	if (!S)
	{
		return;
	}
	S->bTraitee = true;
	S->TempsPresence = 0.f;

	if (bIA)
	{
		// le policier IA relève tout ce qui est au sol, puis signale une fois par tireur (pas une ligne par tas)
		TArray<AHotPointIndicesTas*> ALire;
		for (const TWeakObjectPtr<AHotPointIndicesTas>& T : Tas)
		{
			if (T.IsValid() && T->Scene == Id && T->Etat == EHotPointEtatTas::AuSol && T->bLisible)
			{
				ALire.Add(T.Get());
			}
		}
		TMap<UObject*, TArray<AHotPointIndicesTas*>> ParTireur;
		for (AHotPointIndicesTas* T : ALire)
		{
			if (Relever(T, Qui, true))
			{
				ParTireur.FindOrAdd(CleTireur(T)).Add(T);
			}
		}
		for (TPair<UObject*, TArray<AHotPointIndicesTas*>>& Paire : ParTireur)
		{
			FScene* Encore = TrouverScene(Id);
			if (Encore && !Encore->TireursSignales.Contains(Paire.Key))
			{
				Encore->TireursSignales.Add(Paire.Key);
				Signaler(Paire.Value, Qui, true);
			}
		}
	}

	// les marques présentes sont traitées (celles qui arriveront attendront le prochain passage) ; le ruban si la scène est grave
	for (const TWeakObjectPtr<AHotPointIndicesMarque>& M : Marques)
	{
		if (M.IsValid() && M->Scene == Id)
		{
			M->bTraitee = true;
		}
	}
	if (FScene* Encore = TrouverScene(Id))
	{
		MettreAJourGravite(*Encore);
		if (Encore->bGrave && !Encore->Perimetre.IsValid())
		{
			PoserPerimetre(*Encore);
		}
	}
	FaireVivreMarques();
}

// ============================================================================================================
// Le temps qui passe
// ============================================================================================================

void UHotPointIndices::Avancer(float DeltaS)
{
	if (!PeutAgir())
	{
		return;
	}
	Horloge += DeltaS;
	SuivreTireurs();
	PassageDeLaPolice(DeltaS);
	ChronoRuban += DeltaS;
	if (ChronoRuban >= HotPointIndicesDonnees::Reglages().controle_ruban_s)
	{
		ChronoRuban = 0.f;
		ControlerRubans();
	}
	FaireVivreMarques();
	Expirer();
	ChronoCarnets += DeltaS;
	if (ChronoCarnets >= 5.f)
	{
		ChronoCarnets = 0.f;
		RangerCarnets();
	}
}

void UHotPointIndices::SuivreTireurs()
{
	const FHotPointLigneIndices& R = HotPointIndicesDonnees::Reglages();
	// seul le dernier tas de chaque tireur suit sa fuite (un vieux tas ne reçoit pas la fuite d'un tir ailleurs)
	for (auto It = DernierTas.CreateIterator(); It; ++It)
	{
		const AActor* Tireur = It.Key().Get();
		AHotPointIndicesTas* T = It.Value().Get();
		if (!Tireur || !T)
		{
			It.RemoveCurrent();
			continue;
		}
		if (T->Etat != EHotPointEtatTas::AuSol || Horloge - T->HeureDernierTir > R.empreintes_suivi_s)
		{
			continue;
		}
		// un point tous les 50 cm parcourus au plus : le chemin des premières secondes de la fuite
		const FVector Ici = Tireur->GetActorLocation();
		if ((T->Suivi.IsEmpty() || FVector::Dist2D(T->Suivi.Last(), Ici) >= 50.f) && T->Suivi.Num() < 16)
		{
			T->Suivi.Add(Ici);
		}
	}
}

void UHotPointIndices::PassageDeLaPolice(float DeltaS)
{
	UWorld* Monde = GetWorld();
	if (!Monde || Scenes.IsEmpty())
	{
		return;
	}
	const FHotPointLigneIndices& R = HotPointIndicesDonnees::Reglages();
	// les policiers à pied : les humains (leur personnage) et les IA du central
	TArray<TPair<APawn*, bool>> Policiers;
	for (FConstPlayerControllerIterator It = Monde->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		const AHotPointEtatJoueur* Etat = PC ? PC->GetPlayerState<AHotPointEtatJoueur>() : nullptr;
		if (Etat && Etat->GetEquipe() == EHotPointEquipe::Police && PC->GetPawn() && !PC->GetPawn()->IsA<AHotPointVoiture>())
		{
			Policiers.Emplace(PC->GetPawn(), false);
		}
	}
	if (const UHotPointPolice* Central = UHotPointPolice::Get(this))
	{
		for (AHotPointPolicierIA* IA : Central->GetPoliciers())
		{
			// (08.15 : au volant, son pion est la voiture : il ne traite rien depuis son siège)
			if (APawn* Pion = IA && !IA->GetVoiture() ? IA->GetPawn() : nullptr)
			{
				Policiers.Emplace(Pion, true);
			}
		}
	}
	// les bandits debout (une scène n'est traitée que sécurisée : pas de ruban au milieu d'une fusillade) ; à terre, ils ne comptent pas
	TArray<FVector> Bandits;
	for (TActorIterator<APawn> It(Monde); It; ++It)
	{
		const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(*It);
		const UHotPointSante* Sante = It->FindComponentByClass<UHotPointSante>();
		if (Etat && Etat->GetEquipe() == EHotPointEquipe::Bandit && !(Sante && Sante->EstATerre()) && !It->IsHidden())
		{
			Bandits.Add(It->GetActorLocation());
		}
	}
	TArray<TPair<int32, TPair<APawn*, bool>>> ATraiter;
	for (FScene& S : Scenes)
	{
		bool bSecurisee = true;
		for (const FVector& B : Bandits)
		{
			bSecurisee &= FVector::Dist2D(B, S.Centre) > R.traitement_ia_rayon_cm;
		}
		if (!bSecurisee)
		{
			S.TempsPresence = 0.f;
			continue;
		}
		// à portée et quelque chose à faire pour lui (un humain relève les douilles lui-même, avec E ; une IA relève tout)
		const TPair<APawn*, bool>* Present = nullptr;
		for (const TPair<APawn*, bool>& P : Policiers)
		{
			if (FVector::Dist2D(P.Key->GetActorLocation(), S.Centre) <= R.traitement_ia_rayon_cm && AFaire(S, P.Value))
			{
				Present = &P;
				break;
			}
		}
		if (!Present)
		{
			S.TempsPresence = 0.f; // il faut rester : trois passages éclair ne suffisent pas
			continue;
		}
		S.TempsPresence += DeltaS;
		if (S.TempsPresence >= R.traitement_ia_s)
		{
			ATraiter.Emplace(S.Id, *Present);
		}
	}
	for (const TPair<int32, TPair<APawn*, bool>>& A : ATraiter)
	{
		TraiterScene(A.Key, A.Value.Key, A.Value.Value);
	}
}

void UHotPointIndices::ControlerRubans()
{
	UWorld* Monde = GetWorld();
	if (!Monde)
	{
		return;
	}
	Perimetres.RemoveAll([](const TWeakObjectPtr<AHotPointIndicesPerimetre>& P) { return !P.IsValid(); });
	TSet<TWeakObjectPtr<AActor>> Vus;
	// les personnages et les voitures des joueurs (des pions) ; les voitures de circulation s'arrêtent devant (S3)
	for (TActorIterator<APawn> It(Monde); It; ++It)
	{
		APawn* Pion = *It;
		if (!Pion || Pion->IsHidden())
		{
			continue;
		}
		const FVector Ici = Pion->GetActorLocation();
		Vus.Add(Pion);
		const FVector* Avant = PositionsAvant.Find(Pion);
		// la police passe sous le ruban sans le casser (réel : on le soulève)
		if (Avant && !EstPolice(Pion))
		{
			for (const TWeakObjectPtr<AHotPointIndicesPerimetre>& Faible : Perimetres)
			{
				AHotPointIndicesPerimetre* P = Faible.Get();
				// loin du ruban avant ET après : rien à vérifier (un passage rapide de dedans à très loin compte quand même)
				if (!P || FMath::Min(FVector::Dist2D(P->GetActorLocation(), Ici), FVector::Dist2D(P->GetActorLocation(), *Avant)) > P->RayonCm + 600.f)
				{
					continue;
				}
				const int32 Travee = P->TraveeFranchie(*Avant, Ici);
				if (Travee != INDEX_NONE && P->CasserTravee(Travee))
				{
					HotPointSons::JouerPourTous(P, TEXT("RUBAN"), TEXT("CASSE"), nullptr, &Ici);
					// la police l'apprend (sans nom : le ruban ne dit pas qui), une fois toutes les 30 s par scène
					FScene* S = TrouverScene(P->Scene);
					if (S && Horloge - S->HeureDernierRubanFranchi >= 30.0)
					{
						S->HeureDernierRubanFranchi = Horloge;
						EcrireAuxPoliciers(TEXT("[Scène] Ruban franchi"), Ici);
					}
				}
			}
		}
		PositionsAvant.Add(Pion, Ici);
	}
	for (auto It = PositionsAvant.CreateIterator(); It; ++It)
	{
		if (!Vus.Contains(It.Key()))
		{
			It.RemoveCurrent();
		}
	}
}

void UHotPointIndices::FaireVivreMarques()
{
	const FHotPointLigneIndices& R = HotPointIndicesDonnees::Reglages();
	// copie : un abonné peut appeler SignalerMort pendant une diffusion (la liste grandirait sous nos pieds)
	TArray<AHotPointIndicesMarque*> Copie;
	for (const TWeakObjectPtr<AHotPointIndicesMarque>& Faible : Marques)
	{
		if (Faible.IsValid())
		{
			Copie.Add(Faible.Get());
		}
	}
	for (AHotPointIndicesMarque* M : Copie)
	{
		if (!IsValid(M) || !M->bTraitee)
		{
			continue;
		}
		switch (M->Etat)
		{
		case EHotPointEtatMarque::Attente:
			if (M->Genre == EHotPointGenreMarque::Mort)
			{
				// la police couvre le corps ; le système qui le montrait le cache (son corps à lui, poupée de chiffon ou mannequin)
				M->Etat = EHotPointEtatMarque::Drap;
				M->HeureEtat = Horloge;
				M->EtatChange();
				FHotPointRapportIndice Rapport;
				Rapport.Genre = TEXT("MORT");
				Rapport.Suspect = M->Auteur;
				Rapport.EtatSuspect = AHotPointEtatJoueur::De(M->Auteur.Get());
				Rapport.NomSuspect = M->Auteur.IsValid() ? NomDe(M->Auteur.Get()) : FString();
				Rapport.Victime = M->Personne;
				Rapport.RoleVictime = M->NomPersonne;
				Rapport.Lieu = M->GetActorLocation();
				Rapport.HeureFait = M->HeureFait;
				Rapport.AgeS = Horloge - M->HeureFait;
				Rapport.Texte = FString::Printf(TEXT("[Scène] Corps (%s), lettre %c, il y a %s"), *M->NomPersonne, TCHAR('A' + M->Lettre - 1), *Duree(Rapport.AgeS));
				EcrireAuxPoliciers(Rapport.Texte, Rapport.Lieu);
				Diffuser(Rapport);
				OnCorpsCouvert.Broadcast(M->Personne.Get());
			}
			else
			{
				// la silhouette (ou les mains) n'est tracée qu'une fois la personne partie (relevée, libérée, réapparue)
				const AActor* Personne = M->Personne.Get();
				const UHotPointSante* Sante = Personne ? Personne->FindComponentByClass<UHotPointSante>() : nullptr;
				const bool bPartie = !Personne || FVector::Dist2D(Personne->GetActorLocation(), M->GetActorLocation()) > R.silhouette_depart_cm
					|| (M->Genre == EHotPointGenreMarque::Chute && Sante && !Sante->EstATerre());
				if (bPartie)
				{
					M->Etat = EHotPointEtatMarque::Craie;
					M->HeureEtat = Horloge;
					M->EtatChange();
					FHotPointRapportIndice Rapport;
					Rapport.Genre = M->Genre == EHotPointGenreMarque::Arrestation ? FName(TEXT("ARRESTATION")) : FName(TEXT("CHUTE"));
					Rapport.Suspect = M->Auteur;
					Rapport.EtatSuspect = AHotPointEtatJoueur::De(M->Auteur.Get());
					Rapport.NomSuspect = M->Auteur.IsValid() ? NomDe(M->Auteur.Get()) : FString();
					Rapport.Victime = M->Personne;
					Rapport.RoleVictime = M->NomPersonne;
					Rapport.Lieu = M->GetActorLocation();
					Rapport.HeureFait = M->HeureFait;
					Rapport.AgeS = Horloge - M->HeureFait;
					Diffuser(Rapport);
				}
			}
			break;
		case EHotPointEtatMarque::Drap:
			if (Horloge - M->HeureEtat >= R.housse_apres_s)
			{
				M->Etat = EHotPointEtatMarque::Housse;
				M->HeureEtat = Horloge;
				M->EtatChange();
			}
			break;
		case EHotPointEtatMarque::Housse:
			if (Horloge - M->HeureEtat >= R.housse_emportee_s)
			{
				M->Etat = EHotPointEtatMarque::Craie;
				M->HeureEtat = Horloge;
				M->EtatChange();
			}
			break;
		default:
			break;
		}
	}
}

void UHotPointIndices::Expirer()
{
	const FHotPointLigneIndices& R = HotPointIndicesDonnees::Reglages();
	for (const TWeakObjectPtr<AHotPointIndicesTas>& Faible : Tas)
	{
		AHotPointIndicesTas* T = Faible.Get();
		if (!T)
		{
			continue;
		}
		// un tas au sol dure à partir de son DERNIER tir ; relevé, à partir du relevé
		const bool bVieux = T->Etat == EHotPointEtatTas::AuSol
			? Horloge - T->HeureDernierTir > (T->bLisible ? R.douille_duree_s : R.douille_police_duree_s)
			: Horloge - T->HeureReleve > R.marquage_duree_s;
		if (bVieux)
		{
			T->Destroy();
		}
	}
	for (const TWeakObjectPtr<AHotPointIndicesMarque>& Faible : Marques)
	{
		AHotPointIndicesMarque* M = Faible.Get();
		if (!M)
		{
			continue;
		}
		// la craie reste 5 min ; une marque jamais traitée part avec les douilles (10 min), sauf un mort pas encore couvert
		const bool bVieux = M->Etat == EHotPointEtatMarque::Craie ? Horloge - M->HeureEtat > R.marquage_duree_s
			: (M->Etat == EHotPointEtatMarque::Attente && M->Genre != EHotPointGenreMarque::Mort && Horloge - M->HeureFait > R.douille_duree_s);
		if (bVieux)
		{
			M->Destroy();
		}
	}
	for (const TWeakObjectPtr<AHotPointIndicesPerimetre>& Faible : Perimetres)
	{
		AHotPointIndicesPerimetre* P = Faible.Get();
		if (P && Horloge - P->HeurePose > R.perimetre_duree_s)
		{
			P->Destroy();
		}
	}
	Tas.RemoveAll([](const TWeakObjectPtr<AHotPointIndicesTas>& T) { return !T.IsValid() || T->IsActorBeingDestroyed(); });
	Marques.RemoveAll([](const TWeakObjectPtr<AHotPointIndicesMarque>& M) { return !M.IsValid() || M->IsActorBeingDestroyed(); });
	Perimetres.RemoveAll([](const TWeakObjectPtr<AHotPointIndicesPerimetre>& P) { return !P.IsValid() || P->IsActorBeingDestroyed(); });
	// une scène sans plus rien dedans disparaît
	Scenes.RemoveAll([this](const FScene& S)
	{
		if (S.Perimetre.IsValid() && !S.Perimetre->IsActorBeingDestroyed())
		{
			return false;
		}
		for (const TWeakObjectPtr<AHotPointIndicesTas>& T : Tas)
		{
			if (T->Scene == S.Id)
			{
				return false;
			}
		}
		for (const TWeakObjectPtr<AHotPointIndicesMarque>& M : Marques)
		{
			if (M->Scene == S.Id)
			{
				return false;
			}
		}
		return true;
	});
}

void UHotPointIndices::Plafonner()
{
	const FHotPointLigneIndices& R = HotPointIndicesDonnees::Reglages();
	Tas.RemoveAll([](const TWeakObjectPtr<AHotPointIndicesTas>& T) { return !T.IsValid() || T->IsActorBeingDestroyed(); });
	while (Tas.Num() > FMath::Max(1, R.max_tas))
	{
		// le plus vieux part d'abord, ceux de la police avant ceux des bandits
		int32 Choix = 0;
		for (int32 i = 1; i < Tas.Num(); ++i)
		{
			const AHotPointIndicesTas* A = Tas[i].Get();
			const AHotPointIndicesTas* B = Tas[Choix].Get();
			if ((A->bLisible == B->bLisible && A->HeureDernierTir < B->HeureDernierTir) || (!A->bLisible && B->bLisible))
			{
				Choix = i;
			}
		}
		Tas[Choix]->Destroy();
		Tas.RemoveAt(Choix);
	}
	while (Scenes.Num() > FMath::Max(1, R.max_scenes))
	{
		// la scène la plus vieille part avec tout ce qu'elle contient, sauf une scène où un corps est sous drap ou en housse
		// (son corps a été caché par OnCorpsCouvert : il ne doit pas disparaître)
		int32 Choix = INDEX_NONE;
		for (int32 i = 0; i < Scenes.Num() && Choix == INDEX_NONE; ++i)
		{
			bool bCorps = false;
			for (const TWeakObjectPtr<AHotPointIndicesMarque>& M : Marques)
			{
				bCorps |= M.IsValid() && M->Scene == Scenes[i].Id && (M->Etat == EHotPointEtatMarque::Drap || M->Etat == EHotPointEtatMarque::Housse);
			}
			Choix = bCorps ? INDEX_NONE : i;
		}
		if (Choix == INDEX_NONE)
		{
			break;
		}
		const int32 Id = Scenes[Choix].Id;
		for (const TWeakObjectPtr<AHotPointIndicesTas>& T : Tas)
		{
			if (T.IsValid() && T->Scene == Id)
			{
				T->Destroy();
			}
		}
		for (const TWeakObjectPtr<AHotPointIndicesMarque>& M : Marques)
		{
			if (M.IsValid() && M->Scene == Id)
			{
				M->Destroy();
			}
		}
		if (Scenes[Choix].Perimetre.IsValid())
		{
			Scenes[Choix].Perimetre->Destroy();
		}
		Scenes.RemoveAt(Choix);
		Tas.RemoveAll([](const TWeakObjectPtr<AHotPointIndicesTas>& T) { return !T.IsValid() || T->IsActorBeingDestroyed(); });
		Marques.RemoveAll([](const TWeakObjectPtr<AHotPointIndicesMarque>& M) { return !M.IsValid() || M->IsActorBeingDestroyed(); });
	}
}

void UHotPointIndices::RangerCarnets()
{
	// un joueur parti : son carnet part aussi
	if (UWorld* Monde = GetWorld())
	{
		for (TActorIterator<AHotPointIndicesCarnet> It(Monde); It; ++It)
		{
			if (!IsValid(It->GetOwner()))
			{
				It->Destroy();
			}
		}
	}
}

void UHotPointIndices::ToutEffacer()
{
	for (const TWeakObjectPtr<AHotPointIndicesTas>& T : Tas)
	{
		if (T.IsValid())
		{
			T->Destroy();
		}
	}
	for (const TWeakObjectPtr<AHotPointIndicesMarque>& M : Marques)
	{
		if (M.IsValid())
		{
			M->Destroy();
		}
	}
	for (const TWeakObjectPtr<AHotPointIndicesPerimetre>& P : Perimetres)
	{
		if (P.IsValid())
		{
			P->Destroy();
		}
	}
	Tas.Empty();
	Marques.Empty();
	Perimetres.Empty();
	Scenes.Empty();
	Preuves.Empty();
	DernierTas.Empty();
	PositionsAvant.Empty();
	Rapports.Empty();
}

// ============================================================================================================
// Lecture et carnets
// ============================================================================================================

TArray<AHotPointIndicesTas*> UHotPointIndices::GetTas() const
{
	TArray<AHotPointIndicesTas*> Sortie;
	for (const TWeakObjectPtr<AHotPointIndicesTas>& T : Tas)
	{
		if (T.IsValid() && !T->IsActorBeingDestroyed())
		{
			Sortie.Add(T.Get());
		}
	}
	return Sortie;
}

TArray<AHotPointIndicesMarque*> UHotPointIndices::GetMarques() const
{
	TArray<AHotPointIndicesMarque*> Sortie;
	for (const TWeakObjectPtr<AHotPointIndicesMarque>& M : Marques)
	{
		if (M.IsValid() && !M->IsActorBeingDestroyed())
		{
			Sortie.Add(M.Get());
		}
	}
	return Sortie;
}

TArray<AHotPointIndicesPerimetre*> UHotPointIndices::GetPerimetres() const
{
	TArray<AHotPointIndicesPerimetre*> Sortie;
	for (const TWeakObjectPtr<AHotPointIndicesPerimetre>& P : Perimetres)
	{
		if (P.IsValid() && !P->IsActorBeingDestroyed())
		{
			Sortie.Add(P.Get());
		}
	}
	return Sortie;
}

bool UHotPointIndices::SceneTraitee(int32 Id) const
{
	const FScene* S = Scenes.FindByPredicate([Id](const FScene& Sc) { return Sc.Id == Id; });
	return S && S->bTraitee;
}

int32 UHotPointIndices::NbPreuves(const AActor* Joueur) const
{
	const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(Joueur);
	for (const TPair<TWeakObjectPtr<AHotPointEtatJoueur>, int32>& Paire : Preuves)
	{
		if (Etat && Paire.Key.Get() == Etat)
		{
			return Paire.Value;
		}
	}
	return 0;
}

void UHotPointIndices::EcrireAuxPoliciers(const FString& Texte, const FVector& Lieu)
{
	UWorld* Monde = GetWorld();
	if (!Monde)
	{
		return;
	}
	for (FConstPlayerControllerIterator It = Monde->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		const AHotPointEtatJoueur* Etat = PC ? PC->GetPlayerState<AHotPointEtatJoueur>() : nullptr;
		if (Etat && Etat->GetEquipe() == EHotPointEquipe::Police)
		{
			AHotPointIndicesCarnet::Ecrire(PC, Texte, Lieu);
		}
	}
}

void UHotPointIndices::EcrireA(AHotPointEtatJoueur* Joueur, const FString& Texte, const FVector& Lieu)
{
	if (APlayerController* PC = Joueur ? Joueur->GetPlayerController() : nullptr)
	{
		AHotPointIndicesCarnet::Ecrire(PC, Texte, Lieu);
	}
}
