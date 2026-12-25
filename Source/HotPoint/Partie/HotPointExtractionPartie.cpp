#include "Partie/HotPointExtractionPartie.h"
#include "Planque/HotPointPlanque.h"

#include "CollisionQueryParams.h"
#include "Data/HotPointLieuxGeometrie.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "HotPoint.h"
#include "Partie/HotPointCompteurPartie.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointPlanPartie.h"
#include "Partie/HotPointPartieEtat.h"
#include "Partie/HotPointViesPartie.h"
#include "Piste/HotPointPiste.h"
#include "Prison/HotPointArrestation.h"
#include "Prison/HotPointBlessure.h"
#include "Sac/HotPointSac.h"
#include "Sac/HotPointSacTables.h"

namespace
{
	float ExtrReglage(const TCHAR* Nom, float ParDefaut)
	{
		return HotPointPartieDonnees::ReglageExtraction(Nom, ParDefaut);
	}
}

UHotPointExtractionPartie* UHotPointExtractionPartie::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointExtractionPartie>() : nullptr;
}

UHotPointExtractionPartie::FCrochets& UHotPointExtractionPartie::Crochets()
{
	static FCrochets C;
	return C;
}

bool UHotPointExtractionPartie::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld() && HotPointPartieDonnees::ReglesActives(); // interrupteur général (Partie.csv)
}

void UHotPointExtractionPartie::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Collection.InitializeDependency<UHotPointViesPartie>();
	Collection.InitializeDependency<UHotPointCompteurPartie>();
	Collection.InitializeDependency<UHotPointPiste>();
	if (UHotPointPartie* P = Collection.InitializeDependency<UHotPointPartie>())
	{
		HAvance = P->OnAvance.AddUObject(this, &UHotPointExtractionPartie::SurAvance);
		HMoment = P->OnMoment.AddUObject(this, &UHotPointExtractionPartie::SurMoment);
	}
}

void UHotPointExtractionPartie::Deinitialize()
{
	if (UHotPointPartie* P = UHotPointPartie::Get(this))
	{
		P->OnAvance.Remove(HAvance);
		P->OnMoment.Remove(HMoment);
	}
	Super::Deinitialize();
}

void UHotPointExtractionPartie::OnWorldBeginPlay(UWorld& Monde)
{
	Super::OnWorldBeginPlay(Monde);
	if (!EstServeur() || Points.Num() > 0)
	{
		return;
	}
	// les lieux EXTRACTION de la carte en cours (Data/VilleNeuve/Lieux_VilleNeuve.csv : Port, Plage, rive nord ; 6 à placer, lot 08)
	for (const HotPointLieuxGeometrie::FHotPointLieuPose& L : HotPointLieuxGeometrie::LieuxDeLaCarte(Monde.GetMapName()))
	{
		if (L.Ligne.type == FName(TEXT("EXTRACTION")))
		{
			Points.Add({ L.Nom, L.Repere.GetLocation() });
		}
	}
	if (Points.Num() > 0)
	{
		UE_LOG(LogHotPoint, Display, TEXT("Extraction : %d points sur %s"), Points.Num(), *Monde.GetMapName());
	}
}

bool UHotPointExtractionPartie::EstServeur() const
{
	const UWorld* Monde = GetWorld();
	return Monde && Monde->GetNetMode() != NM_Client;
}

void UHotPointExtractionPartie::ServeurDefinirPoints(const TArray<FHotPointPointExtraction>& Nouveaux)
{
	if (EstServeur())
	{
		Points = Nouveaux;
		Remettre();
	}
}

void UHotPointExtractionPartie::ServeurOuvrir(int32 Point, int32 Groupe, float JusquAS)
{
	if (!EstServeur() || !Points.IsValidIndex(Point))
	{
		return;
	}
	if (FOuverture* O = Ouvertures.FindByPredicate([Point, Groupe](const FOuverture& X) { return X.Point == Point && X.Groupe == Groupe; }))
	{
		O->JusquAS = JusquAS;
		return;
	}
	Ouvertures.Add({ Point, Groupe, JusquAS });
}

void UHotPointExtractionPartie::ServeurFermer(int32 Point, int32 Groupe, bool bInterrompre)
{
	Ouvertures.RemoveAll([Point, Groupe](const FOuverture& X) { return X.Point == Point && X.Groupe == Groupe; });
	if (!bInterrompre)
	{
		return;
	}
	UHotPointPiste* Pi = UHotPointPiste::Get(this);
	for (int32 I = 0; I < EnCours.Num();)
	{
		FEnCours& E = EnCours[I];
		if (E.Point != Point || (Groupe != TousLesGroupes && E.Groupe != Groupe))
		{
			++I;
			continue;
		}
		for (const TWeakObjectPtr<APlayerState>& Present : E.Presents)
		{
			if (APlayerState* J = Present.Get())
			{
				if (Pi)
				{
					Pi->ServeurDefinirPlanque(J, false);
				}
				Publier(J, FHotPointEtatExtraction());
			}
			EnPlanque.Remove(Present);
		}
		UE_LOG(LogHotPoint, Display, TEXT("Extraction : %s fermé, compteur interrompu"), *Points[E.Point].Nom.ToString());
		const int32 P = E.Point;
		const int32 G = E.Groupe;
		EnCours.RemoveAt(I);
		OnInterrompue.Broadcast(P, G);
	}
}

bool UHotPointExtractionPartie::EstOuvert(int32 Point, int32 Groupe) const
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	const float Heure = P ? P->GetHeurePartieS() : 0.f;
	return Ouvertures.ContainsByPredicate([Point, Groupe, Heure](const FOuverture& X)
	{
		return X.Point == Point && (X.Groupe == TousLesGroupes || X.Groupe == Groupe) && Heure <= X.JusquAS + KINDA_SMALL_NUMBER;
	});
}

int32 UHotPointExtractionPartie::GroupeDe(const APlayerState* Joueur) const
{
	const FCrochets& C = Crochets();
	if (C.Groupe && Joueur)
	{
		return C.Groupe(Joueur);
	}
	return Joueur ? static_cast<int32>(Joueur->GetUniqueID()) : 0; // chacun seul tant que le lot 08 ne donne pas les groupes (L37)
}

float UHotPointExtractionPartie::GetFait(int32 Point, int32 Groupe) const
{
	const FEnCours* E = EnCours.FindByPredicate([Point, Groupe](const FEnCours& X) { return X.Point == Point && X.Groupe == Groupe; });
	return E ? E->FaitS : -1.f;
}

bool UHotPointExtractionPartie::EstEnPause(int32 Point, int32 Groupe) const
{
	const FEnCours* E = EnCours.FindByPredicate([Point, Groupe](const FEnCours& X) { return X.Point == Point && X.Groupe == Groupe; });
	return E && E->bPause;
}

TOptional<FVector> UHotPointExtractionPartie::PositionDe(const APlayerState* Joueur) const
{
	const FCrochets& C = Crochets();
	if (C.Position)
	{
		return C.Position(Joueur);
	}
	if (const APawn* Pion = Joueur ? Joueur->GetPawn() : nullptr)
	{
		return Pion->GetActorLocation();
	}
	return TOptional<FVector>();
}

TArray<FHotPointForceExtraction> UHotPointExtractionPartie::ForcesActuelles() const
{
	const FCrochets& C = Crochets();
	if (C.Forces)
	{
		return C.Forces();
	}
	// par défaut : les policiers joueurs en jeu, debout s'ils ne sont pas à terre (les IA viendront du lot 03 par le crochet)
	TArray<FHotPointForceExtraction> Forces;
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	const UHotPointViesPartie* V = UHotPointViesPartie::Get(this);
	const UHotPointCompteurPartie* K = UHotPointCompteurPartie::Get(this);
	if (!P || !V)
	{
		return Forces;
	}
	for (APlayerState* J : P->GetJoueurs())
	{
		const APawn* Pion = J ? J->GetPawn() : nullptr;
		if (Pion && P->GetCamp(J) == EHotPointEquipe::Police && V->GetEtat(J) == EHotPointEtatVie::EnJeu)
		{
			Forces.Add({ Pion->GetPawnViewLocation(), !(K && K->EstATerre(J)) });
		}
	}
	return Forces;
}

int32 UHotPointExtractionPartie::PointDe(const APlayerState* Voleur) const
{
	const TOptional<FVector> Position = PositionDe(Voleur);
	if (!Position.IsSet())
	{
		return INDEX_NONE;
	}
	const double Rayon = ExtrReglage(TEXT("rayon_m"), 10.f) * 100.0;
	const double Hauteur = ExtrReglage(TEXT("hauteur_m"), 3.f) * 100.0;
	int32 Meilleur = INDEX_NONE;
	double MeilleureDistance = TNumericLimits<double>::Max();
	for (int32 I = 0; I < Points.Num(); ++I)
	{
		const FVector D = Position.GetValue() - Points[I].Centre;
		const double APlat = FVector2D(D.X, D.Y).Size();
		if (APlat <= Rayon && FMath::Abs(D.Z) <= Hauteur && APlat < MeilleureDistance)
		{
			Meilleur = I;
			MeilleureDistance = APlat;
		}
	}
	return Meilleur;
}

bool UHotPointExtractionPartie::EnPause(const FHotPointPointExtraction& Point) const
{
	const FCrochets& C = Crochets();
	const TArray<FHotPointForceExtraction> Forces = ForcesActuelles();
	const double Portee = ExtrReglage(TEXT("pause_forces_m"), 30.f) * 100.0;
	const FVector Cible = Point.Centre + FVector(0.0, 0.0, 100.0); // le cercle, à hauteur d'homme
	for (const FHotPointForceExtraction& F : Forces)
	{
		if (!F.bDebout || FVector::Dist(F.Oeil, Point.Centre) > Portee)
		{
			continue; // une force à terre ou trop loin ne met rien en pause
		}
		bool bVoit = true;
		if (C.Vue)
		{
			bVoit = C.Vue(F.Oeil, Cible);
		}
		else if (const UWorld* Monde = GetWorld())
		{
			// la vue : rien de fixe ni de mobile (murs, voitures) entre son œil et le cercle ; les personnages ne cachent rien
			FCollisionObjectQueryParams Objets;
			Objets.AddObjectTypesToQuery(ECC_WorldStatic);
			Objets.AddObjectTypesToQuery(ECC_WorldDynamic);
			bVoit = !Monde->LineTraceTestByObjectType(F.Oeil, Cible, Objets, FCollisionQueryParams(SCENE_QUERY_STAT(HotPointExtractionVue), true));
		}
		if (bVoit)
		{
			return true;
		}
	}
	return false;
}

void UHotPointExtractionPartie::Publier(APlayerState* Voleur, const FHotPointEtatExtraction& Etat)
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	if (AHotPointPartieJoueur* Canal = (P && Voleur) ? P->GetCanal(Voleur) : nullptr)
	{
		Canal->ServeurDefinirExtraction(Etat);
	}
}

/** 25/12 : la police l'a eu. Sans ça, un voleur menotté dans le cercle mettait son butin à l'abri sous les yeux du policier ; libéré ou
 *  relevé par un allié, il compte de nouveau. */
bool UHotPointExtractionPartie::EstNeutralise(const APlayerState* J)
{
	if (const auto& Essai = UHotPointExtractionPartie::Crochets().Neutralise)
	{
		return Essai(J);
	}
	const APawn* Pion = J ? J->GetPawn() : nullptr;
	const UHotPointArrestation* A = Pion ? Pion->FindComponentByClass<UHotPointArrestation>() : nullptr;
	const UHotPointBlessure* B = Pion ? Pion->FindComponentByClass<UHotPointBlessure>() : nullptr;
	return (A && A->EstImmobilise()) || (B && B->EstATerre());
}

void UHotPointExtractionPartie::SurAvance(float Avant, float Apres)
{
	UHotPointPartie* P = UHotPointPartie::Get(this);
	const UHotPointViesPartie* V = UHotPointViesPartie::Get(this);
	UHotPointPiste* Pi = UHotPointPiste::Get(this);
	if (!EstServeur() || !P || !V || Points.Num() == 0)
	{
		return;
	}
	const float Delta = FMath::Max(0.f, Apres - Avant);
	const bool bJouee = P->EstJouee();
	const float Duree = ExtrReglage(TEXT("duree_s"), 30.f);

	// 1. qui est dans quel cercle (voleurs en jeu seulement)
	TMap<TPair<int32, int32>, TArray<APlayerState*>> Dans;
	if (bJouee)
	{
		for (APlayerState* J : P->GetJoueurs())
		{
			if (J && P->GetCamp(J) == EHotPointEquipe::Bandit && V->GetEtat(J) == EHotPointEtatVie::EnJeu && !EstNeutralise(J))
			{
				const int32 Pt = PointDe(J);
				if (Pt != INDEX_NONE)
				{
					Dans.FindOrAdd(TPair<int32, int32>(Pt, GroupeDe(J))).Add(J);
				}
			}
		}
	}
	// 2. un groupe sorti du cercle après sa fin peut relancer
	for (auto It = AttendentSortie.CreateIterator(); It; ++It)
	{
		if (!Dans.Contains(*It))
		{
			It.RemoveCurrent();
		}
	}
	// 3. les lancements (plus aucun après la fermeture)
	if (bJouee && Apres <= ExtrReglage(TEXT("fermeture_s"), 2700.f) + KINDA_SMALL_NUMBER)
	{
		for (const TPair<TPair<int32, int32>, TArray<APlayerState*>>& D : Dans)
		{
			const int32 Pt = D.Key.Key;
			const int32 Groupe = D.Key.Value;
			if (AttendentSortie.Contains(D.Key) || GetFait(Pt, Groupe) >= 0.f || !EstOuvert(Pt, Groupe))
			{
				continue;
			}
			FEnCours& E = EnCours.AddDefaulted_GetRef();
			E.Point = Pt;
			E.Groupe = Groupe;
			UE_LOG(LogHotPoint, Display, TEXT("Extraction : %d voleur(s) lancent le compteur à %s"), D.Value.Num(), *Points[Pt].Nom.ToString());
			OnLancee.Broadcast(Pt, Groupe);
		}
	}
	// 4. chaque compteur avance, s'arrête (pause) ou se remet à zéro
	const float Remise = ExtrReglage(TEXT("sortie_remise_s"), 3.f);
	const float Receleur = ExtrReglage(TEXT("arrivee_receleur_s"), 10.f);
	for (int32 I = 0; I < EnCours.Num();)
	{
		FEnCours& E = EnCours[I];
		const TArray<APlayerState*>* Presents = Dans.Find(TPair<int32, int32>(E.Point, E.Groupe));
		// ceux qui ne sont plus dans le cercle : traque reprise, barre retirée
		for (const TWeakObjectPtr<APlayerState>& Avait : E.Presents)
		{
			APlayerState* J = Avait.Get();
			if (J && (!Presents || !Presents->Contains(J)))
			{
				if (Pi)
				{
					Pi->ServeurDefinirPlanque(J, false);
				}
				EnPlanque.Remove(Avait);
				Publier(J, FHotPointEtatExtraction());
			}
		}
		E.Presents.Reset();
		if (!bJouee || !Presents || Presents->Num() == 0)
		{
			E.SansPersonneS += Delta;
			if (!bJouee || E.SansPersonneS > Remise + KINDA_SMALL_NUMBER)
			{
				UE_LOG(LogHotPoint, Display, TEXT("Extraction : compteur remis à zéro à %s (plus personne dans le cercle)"), *Points[E.Point].Nom.ToString());
				OnInterrompue.Broadcast(E.Point, E.Groupe);
				EnCours.RemoveAt(I);
				continue;
			}
			++I;
			continue;
		}
		E.SansPersonneS = 0.f;
		for (APlayerState* J : *Presents)
		{
			E.Presents.Add(J);
			if (!EnPlanque.Contains(J))
			{
				EnPlanque.Add(J);
				if (Pi)
				{
					Pi->ServeurDefinirPlanque(J, true); // pendant le compteur, la traque du palier 4 s'arrête
				}
			}
		}
		const bool bPause = EnPause(Points[E.Point]);
		if (bPause != E.bPause)
		{
			E.bPause = bPause;
			UE_LOG(LogHotPoint, Display, TEXT("Extraction : %s %s"), *Points[E.Point].Nom.ToString(), bPause ? TEXT("en pause (police en vue)") : TEXT("reprend"));
			OnPause.Broadcast(E.Point, E.Groupe, bPause);
		}
		if (!bPause)
		{
			E.FaitS = FMath::Min(Duree, E.FaitS + Delta);
		}
		if (!E.bReceleur && Receleur > 0.f && E.FaitS >= Duree - Receleur)
		{
			E.bReceleur = true;
			OnReceleur.Broadcast(E.Point, E.Groupe);
		}
		if (E.FaitS >= Duree - KINDA_SMALL_NUMBER)
		{
			Finir(E, Apres);
			EnCours.RemoveAt(I);
			continue;
		}
		FHotPointEtatExtraction Etat;
		Etat.Point = static_cast<int8>(E.Point);
		Etat.NomPoint = Points[E.Point].Nom;
		Etat.FaitS = E.FaitS;
		Etat.DureeS = Duree;
		Etat.bPause = E.bPause;
		for (APlayerState* J : *Presents)
		{
			Publier(J, Etat);
		}
		++I;
	}
	// 5. les fenêtres « Partir » passées
	const float Fenetre = ExtrReglage(TEXT("partir_fenetre_s"), 10.f);
	for (int32 I = 0; I < Finis.Num();)
	{
		if (Apres > Finis[I].FiniAS + Fenetre + KINDA_SMALL_NUMBER || !Finis[I].Voleur.IsValid())
		{
			Publier(Finis[I].Voleur.Get(), FHotPointEtatExtraction());
			Finis.RemoveAt(I);
			continue;
		}
		++I;
	}
}

int32 UHotPointExtractionPartie::Deposer(APlayerState* J, int32 Ensemble, FName Ou, float Heure, int32 SacDe)
{
	const FCrochets& C = Crochets();
	const bool bBonus = Heure + KINDA_SMALL_NUMBER >= ExtrReglage(TEXT("bonus_convoi_s"), 2400.f);
	// tout le butin sort, déposé automatiquement (rien n'est perdu pour un oubli de touche) ; +25 % après 40:00 (Sac.csv)
	// T23 : avant, la commande livrée ou le trophée gardé (le client paie à part : ni bonus du convoi, ni commission)
	int32 DuClient = 0;
	int32 Dollars = 0;
	if (SacDe >= 0)
	{
		Dollars = FMath::RoundToInt(SacDe * (bBonus ? 1.f + HotPointSacTables::Reglages().extraction_bonus_pct / 100.f : 1.f));
	}
	else
	{
		UHotPointPlanPartie* Plans = UHotPointPlanPartie::Get(this);
		DuClient = Plans ? Plans->ServeurAvantExtraction(J, Ensemble) : 0;
		UHotPointSac* Sac = J->GetPawn() ? J->GetPawn()->FindComponentByClass<UHotPointSac>() : nullptr;
		// T15 : ce que son projet demande va à sa planque, pas au receleur ; la valeur compte quand même pour son camp (retirée de sa poche
		// à la fin, UHotPointPlanque::ServeurFinDePartie)
		if (UHotPointPlanque* Planque = UHotPointPlanque::De(J)) { DuClient += Planque->ServeurAvantDepot(Sac); }
		Dollars = C.Extraire ? C.Extraire(J, bBonus) : (Sac ? Sac->ServeurExtraire(bBonus) : 0);
	}
	// la commission du réseau (T79) : elle ne compte pour personne
	if (Prelevement)
	{
		const int32 Pris = FMath::Clamp(Prelevement(J, Dollars, Heure), 0, Dollars);
		if (Pris > 0)
		{
			UE_LOG(LogHotPoint, Display, TEXT("Extraction : %d $ prélevés sur %d $ de %s"), Pris, Dollars, *J->GetPlayerName());
			Dollars -= Pris;
		}
	}
	Dollars += DuClient;
	if (UHotPointCompteurPartie* K = UHotPointCompteurPartie::Get(this))
	{
		K->ServeurAjouterExtraction(J, Dollars);
	}
	UE_LOG(LogHotPoint, Display, TEXT("Extraction : %s dépose %d $ à %s%s"), *J->GetPlayerName(), Dollars, *Ou.ToString(), bBonus ? TEXT(" (+25 % du convoi)") : TEXT(""));
	return Dollars;
}

bool UHotPointExtractionPartie::ServeurSortir(APlayerState* Voleur, int32 Ensemble, FName Ou)
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	UHotPointViesPartie* V = UHotPointViesPartie::Get(this);
	if (!EstServeur() || !P || !V || !Voleur || P->GetCamp(Voleur) != EHotPointEquipe::Bandit || V->GetEtat(Voleur) != EHotPointEtatVie::EnJeu)
	{
		return false;
	}
	Deposer(Voleur, Ensemble, Ou, P->GetHeurePartieS());
	return Partir(Voleur, INDEX_NONE);
}

void UHotPointExtractionPartie::ServeurSacPasse(APlayerState* Voleur, int32 ValeurButin, FName Ou)
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	if (EstServeur() && P && Voleur && ValeurButin > 0)
	{
		Deposer(Voleur, 1, Ou, P->GetHeurePartieS(), ValeurButin);
	}
}

void UHotPointExtractionPartie::Finir(FEnCours& E, float Heure)
{
	UHotPointPiste* Pi = UHotPointPiste::Get(this);
	const float Duree = ExtrReglage(TEXT("duree_s"), 30.f);
	const bool bPeutPartir = Heure + KINDA_SMALL_NUMBER >= ExtrReglage(TEXT("partir_des_s"), 0.f);
	for (const TWeakObjectPtr<APlayerState>& Present : E.Presents)
	{
		APlayerState* J = Present.Get();
		if (!J)
		{
			continue;
		}
		const int32 Dollars = Deposer(J, E.Presents.Num(), Points[E.Point].Nom, Heure);
		OnDepose.Broadcast(J, E.Point, Dollars);
		if (Pi)
		{
			Pi->ServeurDefinirPlanque(J, false);
		}
		EnPlanque.Remove(Present);
		Finis.Add({ J, E.Point, Heure });
		FHotPointEtatExtraction Etat;
		Etat.Point = static_cast<int8>(E.Point);
		Etat.NomPoint = Points[E.Point].Nom;
		Etat.FaitS = Duree;
		Etat.DureeS = Duree;
		Etat.bPeutPartir = bPeutPartir;
		Publier(J, Etat);
		// « Partir » reçu dans les dernières secondes : appliqué maintenant
		if (VeulentPartir.Remove(J) > 0 && bPeutPartir)
		{
			Partir(J, E.Point);
		}
	}
	AttendentSortie.Add(TPair<int32, int32>(E.Point, E.Groupe));
}

bool UHotPointExtractionPartie::ServeurPartir(APlayerState* Voleur)
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	if (!EstServeur() || !P || !Voleur)
	{
		return false;
	}
	const float Heure = P->GetHeurePartieS();
	if (Heure + KINDA_SMALL_NUMBER < ExtrReglage(TEXT("partir_des_s"), 0.f))
	{
		return false;
	}
	const int32 Pt = PointDe(Voleur);
	if (Pt == INDEX_NONE)
	{
		return false; // seulement dans le cercle
	}
	// E maintenu 2 s : l'intention peut arriver dans les dernières secondes du compteur ; elle s'applique à la fin
	const float Duree = ExtrReglage(TEXT("duree_s"), 30.f);
	const float Maintien = ExtrReglage(TEXT("partir_maintien_s"), 2.f);
	const int32 Groupe = GroupeDe(Voleur);
	if (const FEnCours* E = EnCours.FindByPredicate([Pt, Groupe](const FEnCours& X) { return X.Point == Pt && X.Groupe == Groupe; }))
	{
		if (E->FaitS + Maintien + KINDA_SMALL_NUMBER >= Duree)
		{
			VeulentPartir.AddUnique(Voleur);
			return true;
		}
		return false;
	}
	// après la fin : dans la fenêtre, au même point
	const float Fenetre = ExtrReglage(TEXT("partir_fenetre_s"), 10.f);
	const FFini* F = Finis.FindByPredicate([Voleur](const FFini& X) { return X.Voleur.Get() == Voleur; });
	if (!F || F->Point != Pt || Heure > F->FiniAS + Fenetre + KINDA_SMALL_NUMBER)
	{
		return false;
	}
	return Partir(Voleur, Pt);
}

bool UHotPointExtractionPartie::Partir(APlayerState* Voleur, int32 Point)
{
	UHotPointViesPartie* V = UHotPointViesPartie::Get(this);
	if (!V || !V->ServeurSignalerParti(Voleur))
	{
		return false;
	}
	UE_LOG(LogHotPoint, Display, TEXT("Extraction : %s quitte la partie avec tout ce qu'il porte"), *Voleur->GetPlayerName());
	Finis.RemoveAll([Voleur](const FFini& X) { return X.Voleur.Get() == Voleur; });
	Publier(Voleur, FHotPointEtatExtraction());
	OnParti.Broadcast(Voleur, Point);
	return true;
}

void UHotPointExtractionPartie::SurMoment(EHotPointMomentPartie Ancien, EHotPointMomentPartie Nouveau)
{
	if (Nouveau == EHotPointMomentPartie::MiseEnPlace)
	{
		Remettre();
	}
}

void UHotPointExtractionPartie::Remettre()
{
	Ouvertures.Reset();
	EnCours.Reset();
	Finis.Reset();
	VeulentPartir.Reset();
	AttendentSortie.Reset();
	EnPlanque.Reset();
}
