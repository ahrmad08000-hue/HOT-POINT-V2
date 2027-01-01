#include "ModeleArme/HotPointTirModele.h"

#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"
#include "HotPoint.h"
#include "Data/HotPointTablesJeu.h"

namespace
{
	const TCHAR* TirModeleNomRefus(EHotPointRefusTir R)
	{
		switch (R)
		{
		case EHotPointRefusTir::Aucun: return TEXT("aucun");
		case EHotPointRefusTir::ArmeInconnue: return TEXT("arme inconnue ou pas en main chez le serveur");
		case EHotPointRefusTir::Sprint: return TEXT("en sprint");
		case EHotPointRefusTir::CourseVersTir: return TEXT("trop tôt après le sprint");
		case EHotPointRefusTir::Cadence: return TEXT("plus vite que la cadence");
		case EHotPointRefusTir::NumeroDejaVu: return TEXT("numéro de tir déjà vu");
		case EHotPointRefusTir::HeureImpossible: return TEXT("heure du tir impossible");
		case EHotPointRefusTir::ViseeTropLoin: return TEXT("visée trop loin de celle que voit le serveur");
		case EHotPointRefusTir::SelInconnu: return TEXT("sel de la graine pas encore reçu");
		case EHotPointRefusTir::NumeroSaute: return TEXT("numéro sauté (pas le suivant)");
		case EHotPointRefusTir::FilePleine: return TEXT("file de tirs pleine (plus de 0,5 s de tir en attente)");
		}
		return TEXT("?");
	}

	/** Une visée ramenée à trois flottants (le même calcul des deux côtés) */
	FVector TirModeleExacte(const FVector& V)
	{
		return FHotPointVecteurExact(V.GetSafeNormal()).Vecteur();
	}

	/** Un état annoncé lisible : allures connues, durées finies (sinon le serveur prend le sien) */
	bool TirModeleEtatValide(const FHotPointEtatTireur& E)
	{
		const uint8 Derniere = static_cast<uint8>(EHotPointAllure::Glissade);
		return static_cast<uint8>(E.Allure) <= Derniere && static_cast<uint8>(E.AllurePrecedente) <= Derniere
			&& FMath::IsFinite(E.AllureDepuisS) && FMath::IsFinite(E.ViseeDepuisS) && FMath::IsFinite(E.SprintFiniDepuisS);
	}
}

UHotPointTirModele::UHotPointTirModele()
{
	SetIsReplicatedByDefault(true);
	// l'image ne sert qu'à la file de tirs (SetFileDeTirs) : coupée tant qu'elle n'est pas allumée
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UHotPointTirModele::SetFileDeTirs(bool bActive)
{
	bFileDeTirs = bActive;
	SetComponentTickEnabled(bActive);
	if (!bActive)
	{
		File.Vider();
		EnFile.Reset();
	}
}

void UHotPointTirModele::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	ServeurSuivreFile();
}

void UHotPointTirModele::ServeurSuivreFile()
{
	if (!bFileDeTirs || File.Attente.Num() == 0 || !GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}
	const double Maintenant = HeureCommune();
	File.Traiter(Maintenant, [this, Maintenant](const FHotPointTirEnFile& T, double HeureJugee)
	{
		TPair<FVector, FHotPointResultatTir> Tir;
		if (EnFile.RemoveAndCopyValue(T.Id, Tir))
		{
			Tir.Value.HeureTirS = HeureJugee; // jugé à l'heure où il a été tiré (bornée à remontee_max_s)
			Tir.Value.AttenteFileS = FMath::Max(0.0, Maintenant - T.ArriveeS); // (atelier A) l'attente en file, horloge du serveur
			OnTirServeur.Broadcast(Tir.Key, Tir.Value);
		}
	});
}

const IHotPointTireur* UHotPointTirModele::Tireur() const
{
	// le propriétaire lui-même (tireur d'essai, notre personnage), ou l'un de ses composants (UHotPointTireurPersonnage sur le pack)
	const AActor* Proprio = GetOwner();
	if (const IHotPointTireur* T = Cast<IHotPointTireur>(Proprio))
	{
		return T;
	}
	return Proprio ? Cast<IHotPointTireur>(Proprio->FindComponentByInterface(UHotPointTireur::StaticClass())) : nullptr;
}

UHotPointTirModele* UHotPointTirModele::De(const AActor* Acteur)
{
	return Acteur ? Acteur->FindComponentByClass<UHotPointTirModele>() : nullptr;
}

void UHotPointTirModele::BeginPlay()
{
	Super::BeginPlay();
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		// le sel : tiré par le serveur à chaque nouveau composant (une vie), jamais nul
		Sel = static_cast<int32>(HashCombine(static_cast<uint32>(FMath::Rand()), static_cast<uint32>(FPlatformTime::Cycles())) | 1u);
	}
}

void UHotPointTirModele::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(UHotPointTirModele, Sel, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointTirModele, bDelaisActifs, COND_OwnerOnly);
}

double UHotPointTirModele::HeureCommune() const
{
	const UWorld* Monde = GetWorld();
	if (!Monde)
	{
		return 0.0;
	}
	const AGameStateBase* Etat = Monde->GetGameState();
	return Etat ? Etat->GetServerWorldTimeSeconds() : Monde->GetTimeSeconds();
}

float UHotPointTirModele::ReticuleDeg() const
{
	const IHotPointTireur* T = Tireur();
	if (!T)
	{
		return 0.f;
	}
	FHotPointModeleArme Copie = ModeleLocal;
	Copie.Prendre(T->DonnerArmeEnMain());
	Copie.Effets = HotPointMods::DuPersonnage(GetOwner(), Copie.Arme);
	return Copie.Dispersion(T->DonnerEtatTireur(), HeureCommune());
}

bool UHotPointTirModele::TirerLocal(FHotPointResultatTir& Sortie, EHotPointRefusTir* Raison)
{
	const auto Rendre = [Raison](EHotPointRefusTir R)
	{
		if (Raison)
		{
			*Raison = R;
		}
		return R == EHotPointRefusTir::Aucun;
	};
	const IHotPointTireur* T = Tireur();
	if (!T)
	{
		return Rendre(EHotPointRefusTir::ArmeInconnue);
	}
	const FName Arme = T->DonnerArmeEnMain();
	ModeleLocal.Prendre(Arme);
	ModeleLocal.Effets = HotPointMods::DuPersonnage(GetOwner(), Arme);
	const FHotPointEtatTireur Etat = T->DonnerEtatTireur();
	const double Heure = HeureCommune();
	// les délais du modèle (cadence, sprint, course → tir) ne refusent que s'ils sont actifs (sinon la cadence du pack reste seule)
	if (bDelaisActifs)
	{
		const EHotPointRefusTir Refus = ModeleLocal.PeutTirer(Etat, Heure);
		if (Refus != EHotPointRefusTir::Aucun)
		{
			return Rendre(Refus);
		}
	}
	const FVector Visee = TirModeleExacte(T->DonnerVisee());
	// sans sel encore reçu (tout début de vie) : graine provisoire à l'affichage ; le serveur refait le tir avec la vraie, son trait fait foi
	const FHotPointResultatTir R = ModeleLocal.Tirer(Etat, Heure, Visee, Sel);
	if (R.Numero == 0)
	{
		// arme absente des tables du modèle : rien n'est envoyé, aucun numéro consommé ; le chemin du pack tire lui-même
		return Rendre(EHotPointRefusTir::ArmeInconnue);
	}
	Sortie = R;
	FHotPointTirAnnonce A;
	A.Arme = Arme;
	A.Numero = Sortie.Numero;
	A.HeureS = Heure;
	A.Etat = Etat;
	A.Oeil = FHotPointVecteurExact(T->DonnerOeil());
	A.Visee = FHotPointVecteurExact(Visee);
	A.Trait = Sortie.Directions.Num() > 0 ? FHotPointVecteurExact(Sortie.Directions[0]) : FHotPointVecteurExact(Visee);
	OnTirLocal.Broadcast(A.Oeil.Vecteur(), Sortie);
	if (GetOwner()->HasAuthority())
	{
		ServeurRecevoir(A); // l'hôte qui joue : pas d'aller-retour
	}
	else
	{
		ServerTirer(A); // appel fiable : tous les tirs arrivent, dans l'ordre (le numéro doit être exactement le suivant)
	}
	return Rendre(EHotPointRefusTir::Aucun);
}

void UHotPointTirModele::ServerTirer_Implementation(const FHotPointTirAnnonce& Tir)
{
	ServeurRecevoir(Tir);
}

bool UHotPointTirModele::Refuser(const FHotPointTirAnnonce& Tir, EHotPointRefusTir Raison)
{
	++NbRefus;
	DernierRefus = Raison;
	UE_LOG(LogHotPoint, Display, TEXT("Modèle d'arme : tir n° %u de %s refusé (%s)"), Tir.Numero, *GetNameSafe(GetOwner()), TirModeleNomRefus(Raison));
	OnRefus.Broadcast(Tir, Raison);
	return false;
}

bool UHotPointTirModele::RefuserApresNumero(const FHotPointTirAnnonce& Tir, EHotPointRefusTir Raison, FName ArmeServeur, const FHotPointEtatTireur& EtatServeur, double Heure, const FVector& ViseeServeur)
{
	// le tir a eu lieu chez le joueur (sa copie a chauffé) : la copie du serveur le compte aussi, sans balle. Brûler un numéro coûte
	// donc un vrai tir (chaleur, précision du premier tir perdue) : on ne gagne rien à en brûler pour tomber sur une graine au centre.
	ModeleServeur.Prendre(ArmeServeur);
	ModeleServeur.Effets = HotPointMods::DuPersonnage(GetOwner(), ArmeServeur);
	ModeleServeur.Numero = Tir.Numero - 1;
	ModeleServeur.Tirer(EtatServeur, Heure, ViseeServeur, Sel);
	DerniereHeureServeur = Heure;
	return Refuser(Tir, Raison);
}

bool UHotPointTirModele::ServeurRecevoir(const FHotPointTirAnnonce& Tir)
{
	AActor* Proprio = GetOwner();
	const IHotPointTireur* T = Tireur();
	if (!Proprio || !Proprio->HasAuthority() || !T)
	{
		return false;
	}
	// 1. le numéro : exactement le suivant. L'appel est fiable (Server, Reliable) : les tirs arrivent tous, dans l'ordre. Déjà vu
	//    (tir rejoué) ou sauté (graine choisie d'avance) : refusé, rien n'est consommé.
	if (Tir.Numero != DernierNumeroServeur + 1)
	{
		return Refuser(Tir, Tir.Numero <= DernierNumeroServeur ? EHotPointRefusTir::NumeroDejaVu : EHotPointRefusTir::NumeroSaute);
	}
	// le numéro est consommé, même si le tir est refusé plus bas (sinon un seul refus bloquerait tous les tirs suivants de la vie)
	DernierNumeroServeur = Tir.Numero;

	// ce que voit le serveur
	const FName ArmeServeur = T->DonnerArmeEnMain();
	const bool bEnCourse = const_cast<IHotPointTireur*>(T)->CourtMaintenant(); // d'abord : il rafraîchit l'état lu ensuite
	const FHotPointEtatTireur EtatServeur = T->DonnerEtatTireur();
	const FVector ViseeServeur = TirModeleExacte(T->DonnerVisee());
	FHotPointLigneModeleArme L;
	const bool bLigne = HotPointModeleArme::Ligne(ArmeServeur, L);

	// 2. l'heure : jamais un motif de refus. Dans la fenêtre et pas avant le tir précédent : celle du joueur. Sinon celle du serveur :
	//    l'heure annoncée bornée à la fenêtre ; si elle tombe trop près du tir précédent, « tir précédent + un intervalle de
	//    cadence » (la cadence reste tenable), jamais avant le tir précédent ni après la fenêtre. Le tir est refait avec elle (le
	//    trait du serveur fait foi). (L'heure du serveur vue par le joueur n'est qu'une estimation : un quart de la tolérance
	//    d'avance est permis.)
	const double Maintenant = HeureCommune();
	const double Tolerance = bLigne ? L.ToleranceHeureS : 0.5;
	const double Bas = Maintenant - Tolerance;
	const double Haut = FMath::Max(Maintenant + Tolerance * 0.25, DerniereHeureServeur);
	double Heure = Tir.HeureS;
	if (!FMath::IsFinite(Heure) || Heure < Bas || Heure > Haut || Heure < DerniereHeureServeur)
	{
		FHotPointLigneArme Jeu;
		const double Intervalle = HotPointTablesJeu::TrouverArme(ArmeServeur, Jeu) && Jeu.cadence_par_s > 0.f ? 1.0 / Jeu.cadence_par_s : 0.0;
		const double Bornee = FMath::IsFinite(Tir.HeureS) ? FMath::Clamp(Tir.HeureS, Bas, Haut) : Maintenant;
		const double Suite = FMath::Min(DerniereHeureServeur + Intervalle, Haut);
		Heure = FMath::Max3(Bornee, Suite, DerniereHeureServeur);
		++NbHeuresCorrigees;
	}

	// 3. l'arme : celle que le serveur voit en main, ou celle qu'il voyait il y a au plus tolerance_heure_s (il voit un changement
	//    d'arme avec du retard : le dernier tir honnête de l'arme d'avant reste accepté)
	const FName Arme = (Tir.Arme != ArmeServeur && T->AvaitArmeRecemment(Tir.Arme, Tolerance)) ? Tir.Arme : ArmeServeur;
	if (Tir.Arme != Arme || !HotPointModeleArme::Ligne(Arme, L))
	{
		return RefuserApresNumero(Tir, EHotPointRefusTir::ArmeInconnue, ArmeServeur, EtatServeur, Heure, ViseeServeur);
	}
	// 3 bis. en pleine course on ne tire pas (GDD maître §9). La posture arrive par un appel fiable avant le tir, et le joueur attend
	//    que son arme remonte : un tir honnête n'arrive jamais pendant la course
	if (bEnCourse)
	{
		return RefuserApresNumero(Tir, EHotPointRefusTir::Sprint, ArmeServeur, EtatServeur, Heure, ViseeServeur);
	}
	// 4. la visée : à tolerance_visee_deg (30°) au plus de celle que le serveur connaît ; prise telle quelle (trois flottants
	//    exacts : le joueur a tiré avec ces mêmes bits)
	const FVector Visee = Tir.Visee.Vecteur();
	const bool bViseeLisible = !Visee.ContainsNaN() && !Visee.IsNearlyZero();
	const double Ecart = bViseeLisible ? FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Visee.GetSafeNormal(), ViseeServeur), -1.0, 1.0))) : 180.0;
	if (!bViseeLisible || Ecart > L.ToleranceViseeDeg)
	{
		return RefuserApresNumero(Tir, EHotPointRefusTir::ViseeTropLoin, ArmeServeur, EtatServeur, Heure, ViseeServeur);
	}
	// 5. l'état : le joueur ne peut pas se dire plus précis que ce que voit le serveur (10 % de marge pour le retard) ; un état
	//    illisible est remplacé aussi
	FHotPointEtatTireur Etat = Tir.Etat;
	if (!TirModeleEtatValide(Tir.Etat) || HotPointModeleArme::PlusPrecis(Arme, Tir.Etat, EtatServeur, 10.f, HotPointMods::DuPersonnage(Proprio, Arme).MiseEnJoue)
		|| (Tir.Etat.Allure != EHotPointAllure::Sprint && EtatServeur.Allure == EHotPointAllure::Sprint))
	{
		Etat = EtatServeur;
		++NbEtatsCorriges;
	}
	// 6. les délais (cadence, sprint, course → tir), avec la copie du serveur : seulement s'ils sont actifs
	ModeleServeur.Prendre(Arme);
	ModeleServeur.Effets = HotPointMods::DuPersonnage(Proprio, Arme);
	if (bDelaisActifs)
	{
		const EHotPointRefusTir Refus = ModeleServeur.PeutTirer(Etat, Heure);
		if (Refus != EHotPointRefusTir::Aucun)
		{
			return RefuserApresNumero(Tir, Refus, ArmeServeur, EtatServeur, Heure, ViseeServeur);
		}
	}
	// la file de tirs (si allumée) : son tour, ou refusé si plus de 0,5 s de tir attend déjà (rien n'en est envoyé au tracé)
	int32 IdFile = INDEX_NONE;
	if (bFileDeTirs)
	{
		FHotPointLigneArme Jeu;
		const float Cadence = HotPointTablesJeu::TrouverArme(Arme, Jeu) ? Jeu.cadence_par_s : 0.f;
		IdFile = ProchainIdFile++;
		if (!File.Recevoir(IdFile, Maintenant, Heure, Cadence))
		{
			return RefuserApresNumero(Tir, EHotPointRefusTir::FilePleine, ArmeServeur, EtatServeur, Heure, ViseeServeur);
		}
	}
	// 7. le tir refait : même graine (sel, numéro), même heure, même état → même trait
	ModeleServeur.Numero = Tir.Numero - 1;
	FHotPointResultatTir R = ModeleServeur.Tirer(Etat, Heure, Visee, Sel);
	R.ArmeValidee = Arme;
	DerniereHeureServeur = Heure;
	if (R.Numero == 0)
	{
		return Refuser(Tir, EHotPointRefusTir::ArmeInconnue); // arme absente des autres tables (tir, jeu) : aucune balle
	}
	++NbAcceptes;
	// (en double : en simple précision, le cosinus de 0,01° s'arrondit à 1 et le moindre arrondi compterait comme un écart)
	static const double CosTolerance = FMath::Cos(FMath::DegreesToRadians(0.01));
	if (R.Directions.Num() > 0 && FVector(R.Directions[0]).Dot(Tir.Trait.Vecteur().GetSafeNormal()) < CosTolerance)
	{
		++NbTraitsCorriges; // le trait du serveur fait foi
	}
	// 8. l'œil (départ du tracé) : jamais un refus ; borné autour de la tête que voit le serveur, le long de la visée (au plus
	//    avant_max_cm devant, arriere_max_cm derrière : la caméra à la troisième personne, cote_max_cm de côté), chaque borne
	//    élargie du chemin parcouru pendant le retard (vitesse vue par le serveur × (ping + marge)) ; un œil illisible devient la tête
	const FHotPointBornesOeil& Bornes = HotPointModeleArme::BornesOeil();
	const APawn* Pion = Cast<APawn>(Proprio);
	const APlayerState* EtatJoueur = Pion ? Pion->GetPlayerState() : nullptr;
	const double RetardS = FMath::Min(EtatJoueur ? EtatJoueur->GetPingInMilliseconds() / 1000.0 : 0.0, static_cast<double>(Bornes.RetardMaxS));
	const double MargeCm = Proprio->GetVelocity().Size() * (RetardS + Bornes.MargeS);
	FVector Oeil;
	if (!bBornerOeil)
	{
		// (atelier A, interrupteur éteint : l'œil d'avant la livraison 4 ; illisible : la tête vue par le serveur)
		Oeil = Tir.Oeil.Vecteur().ContainsNaN() ? T->DonnerOeil() : Tir.Oeil.Vecteur();
	}
	else if (HotPointModeleArme::BornerOeil(Tir.Oeil.Vecteur(), T->DonnerOeil(), Visee, MargeCm, Oeil))
	{
		++NbOeilsCorriges;
	}
	if (IdFile == INDEX_NONE)
	{
		OnTirServeur.Broadcast(Oeil, R);
		return true;
	}
	// en file : il part à son tour (tout de suite si son tour est venu), jugé à l'heure où il a été tiré
	EnFile.Add(IdFile, TPair<FVector, FHotPointResultatTir>(Oeil, R));
	ServeurSuivreFile();
	return true;
}

// ------------------------------------------------------------------------------------------------------------

AHotPointTireurEssai::AHotPointTireurEssai()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	Tir = CreateDefaultSubobject<UHotPointTirModele>(TEXT("TirModele"));
}
