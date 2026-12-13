// Les petits outils communs de S13 : voir HotPointVilleOutils.h

#include "Ville/Commerces/HotPointVilleOutils.h"

#include "Animation/AnimSequence.h"
#include "Camera/CameraComponent.h"
#include "CollisionQueryParams.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointEvenements.h"
#include "Crime/Lieux/HotPointLieux.h"
#include "Player/HotPointPersonnage.h"
#include "Sac/HotPointSac.h"
#include "Weapons/HotPointArmes.h"

DEFINE_LOG_CATEGORY(LogHotPointVille);

namespace
{
	/** « /Game/X/Y » → « /Game/X/Y.Y » (chemin d'objet complet) */
	FString CheminObjet(const FString& Chemin)
	{
		FString Propre = Chemin.TrimStartAndEnd();
		if (Propre.IsEmpty() || Propre.Contains(TEXT(".")))
		{
			return Propre;
		}
		FString Nom;
		if (!Propre.Split(TEXT("/"), nullptr, &Nom, ESearchCase::IgnoreCase, ESearchDir::FromEnd))
		{
			return Propre;
		}
		return Propre + TEXT(".") + Nom;
	}

	template <typename T>
	T* ChargerParChemin(const FString& Chemin)
	{
		const FString Complet = CheminObjet(Chemin);
		if (Complet.IsEmpty())
		{
			return nullptr;
		}
		// une absence n'est dite qu'une fois par chemin (un pack hors Git peut manquer chez Ibrahim : forme simple à la place)
		static TSet<FString> DejaDits;
		T* Objet = LoadObject<T>(nullptr, *Complet, nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Objet && !DejaDits.Contains(Complet))
		{
			DejaDits.Add(Complet);
			UE_LOG(LogHotPointVille, Warning, TEXT("S13 : %s introuvable (pack absent ?) : remplacé ou omis"), *Complet);
		}
		return Objet;
	}

	UHotPointSac* SacDe(const AActor* Porteur)
	{
		return Porteur ? UHotPointSac::De(Porteur) : nullptr;
	}
}

double HotPointVille::TempsServeur(const UWorld* Monde)
{
	if (!Monde)
	{
		return 0.0;
	}
	const AGameStateBase* Etat = Monde->GetGameState();
	return Etat ? Etat->GetServerWorldTimeSeconds() : Monde->GetTimeSeconds();
}

EHotPointEquipe HotPointVille::EquipeDe(const AActor* Acteur)
{
	const AHotPointEtatJoueur* Etat = Acteur ? AHotPointEtatJoueur::De(Acteur) : nullptr;
	return Etat ? Etat->GetEquipe() : EHotPointEquipe::Aucune;
}

bool HotPointVille::EstBandit(const AActor* Acteur)
{
	// un personnage sans camp (essais, prototype) compte comme un bandit : seul le policier est mis à part (règle 11)
	return Cast<AHotPointPersonnage>(Acteur) && EquipeDe(Acteur) != EHotPointEquipe::Police;
}

bool HotPointVille::EstPolicier(const AActor* Acteur)
{
	return EquipeDe(Acteur) == EHotPointEquipe::Police;
}

bool HotPointVille::EstLibreAPied(const AHotPointPersonnage* Perso)
{
	return Perso && !Perso->EstNeutralise() && !Perso->EstEnVoiture() && !Perso->IsHidden();
}

FName HotPointVille::ArmeEnMain(const AHotPointPersonnage* Perso)
{
	const UHotPointArmes* Armes = Perso ? Perso->GetArmes() : nullptr;
	return Armes ? Armes->GetArme() : NAME_None;
}

bool HotPointVille::ArmeAFeuEnMain(const AHotPointPersonnage* Perso)
{
	const UHotPointArmes* Armes = Perso ? Perso->GetArmes() : nullptr;
	return Armes && Armes->EstArmeAFeu();
}

bool HotPointVille::ArmeVide(const AHotPointPersonnage* Perso)
{
	const UHotPointArmes* Armes = Perso ? Perso->GetArmes() : nullptr;
	return Armes && Armes->EstArmeAFeu() && Armes->GetChargeur() <= 0;
}

bool HotPointVille::Regard(const APawn* Pion, FVector& OeilOut, FVector& DirectionOut)
{
	if (!Pion)
	{
		return false;
	}
	const AHotPointPersonnage* Perso = Cast<AHotPointPersonnage>(Pion);
	const UCameraComponent* Camera = Perso ? Perso->GetCamera() : nullptr;
	OeilOut = Camera ? Camera->GetComponentLocation() : Pion->GetPawnViewLocation();
	DirectionOut = Pion->GetViewRotation().Vector();
	return true;
}

float HotPointVille::AngleVers(const FVector& Oeil, const FVector& Direction, const FVector& Cible)
{
	const FVector Vers = (Cible - Oeil).GetSafeNormal();
	if (Vers.IsNearlyZero() || Direction.IsNearlyZero())
	{
		return 0.f;
	}
	return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Vers, Direction.GetSafeNormal()), -1.f, 1.f)));
}

bool HotPointVille::LigneDeVue(const UWorld* Monde, const FVector& De, const FVector& A, const TArray<const AActor*>& Ignores)
{
	if (!Monde)
	{
		return false;
	}
	FCollisionQueryParams Parametres(SCENE_QUERY_STAT(HotPointVilleVue), false);
	for (const AActor* Acteur : Ignores)
	{
		if (Acteur)
		{
			Parametres.AddIgnoredActor(Acteur);
		}
	}
	FHitResult Touche;
	return !Monde->LineTraceSingleByChannel(Touche, De, A, ECC_Visibility, Parametres);
}

UStaticMesh* HotPointVille::Maillage(const FString& Chemin)
{
	return ChargerParChemin<UStaticMesh>(Chemin);
}

USkeletalMesh* HotPointVille::MaillageSquelette(const FString& Chemin)
{
	return ChargerParChemin<USkeletalMesh>(Chemin);
}

UAnimSequence* HotPointVille::Geste(const FString& Chemin)
{
	return ChargerParChemin<UAnimSequence>(Chemin);
}

int32 HotPointVille::TirageStable(FName Graine, int32 Indice, int32 Nombre)
{
	if (Nombre <= 1)
	{
		return 0;
	}
	// le hachage du texte (pas du FName, dont le numéro diffère d'une machine à l'autre)
	const uint32 Hachage = HashCombine(GetTypeHash(Graine.ToString()), GetTypeHash(Indice));
	return static_cast<int32>(Hachage % static_cast<uint32>(Nombre));
}

// ---- Le sac ----

int32 HotPointVille::Argent(const AActor* Porteur)
{
	const UHotPointSac* Sac = SacDe(Porteur);
	return Sac ? Sac->GetArgent() : 0;
}

int32 HotPointVille::Combien(const AActor* Porteur, FName Objet)
{
	const UHotPointSac* Sac = SacDe(Porteur);
	return Sac ? Sac->GetContenu().Combien(Objet) : 0;
}

bool HotPointVille::Payer(AActor* Porteur, int32 Montant)
{
	if (Montant <= 0 || EstPolicier(Porteur))
	{
		return true;
	}
	UHotPointSac* Sac = SacDe(Porteur);
	if (!Sac || Sac->GetArgent() < Montant)
	{
		return false;
	}
	// l'argent froid d'abord (l'argent sale paie aussi la nourriture : réponse C du créateur, 07/11) ; en attendant une fonction
	// de paiement de la session sacs (demandée dans les notes partagées), le contenu est réécrit par le serveur
	FHotPointContenuSac Contenu = Sac->GetContenu();
	const int32 Froid = FMath::Max(0, Contenu.Argent - Contenu.ArgentChaud);
	if (Montant > Froid)
	{
		Contenu.ArgentChaud = FMath::Max(0, Contenu.ArgentChaud - (Montant - Froid));
	}
	Contenu.Argent -= Montant;
	Contenu.ArgentChaud = FMath::Min(Contenu.ArgentChaud, Contenu.Argent);
	Sac->ServeurDefinirContenu(Contenu);
	return true;
}

int32 HotPointVille::RetirerObjet(AActor* Porteur, FName Objet, int32 Quantite)
{
	UHotPointSac* Sac = SacDe(Porteur);
	return (Sac && Quantite > 0) ? Sac->ServeurRetirer(Objet, Quantite) : 0;
}

int32 HotPointVille::DonnerObjet(AActor* Porteur, FName Objet, int32 Quantite)
{
	UHotPointSac* Sac = SacDe(Porteur);
	return Sac ? Sac->RecevoirObjet(Objet, Quantite) : Quantite;
}

bool HotPointVille::DonnerArgent(AActor* Porteur, int32 Montant, bool bChaud)
{
	UHotPointSac* Sac = SacDe(Porteur);
	return Sac && Sac->AjouterArgent(Montant, bChaud);
}

void HotPointVille::Remettre(APawn* Bandit, const TArray<FHotPointObjetTire>& Objets, TArray<FHotPointObjetTire>& Reste)
{
	Reste.Reset();
	if (const UHotPointLieux* Lieux = UHotPointLieux::Get(Bandit))
	{
		Lieux->Remettre(Bandit, Objets, Reste);
		return;
	}
	// hors d'un monde de partie (essais purs) : le sac directement
	for (const FHotPointObjetTire& Objet : Objets)
	{
		const int32 PasTenu = Objet.Categorie == TEXT("PIECES")
			? (DonnerArgent(Bandit, Objet.Quantite, Objet.bChaud) ? 0 : Objet.Quantite)
			: DonnerObjet(Bandit, Objet.Objet, Objet.Quantite);
		if (PasTenu > 0)
		{
			FHotPointObjetTire Morceau = Objet;
			Morceau.Quantite = PasTenu;
			Reste.Add(Morceau);
		}
	}
}

// ---- Les crimes ----

void HotPointVille::DiffuserCrime(const UObject* Contexte, EHotPointTypeCrime Type, AActor* Auteur, AActor* Victime, const FVector& Lieu,
	FName Acte, float ValeurButin)
{
	UHotPointEvenements* Canal = UHotPointEvenements::Get(Contexte);
	if (!Canal)
	{
		return;
	}
	FHotPointCrime Crime;
	Crime.Type = Type;
	Crime.Auteur = Auteur;
	Crime.Victime = Victime;
	Crime.Lieu = Lieu;
	Crime.Acte = Acte;
	Crime.ValeurButin = ValeurButin;
	Canal->DiffuserCrime(Crime);
}

// ---- Les places ----

FVector HotPointVille::PositionLocale(const FHotPointLigneMobilier& Ligne, const FVector& TailleLieuCm, int32 Ix, int32 Iy, int32 Iz)
{
	return FVector(
		Ligne.fx * TailleLieuCm.X * 0.5f + (Ligne.dx_m + Ix * Ligne.pas_x_m) * 100.f,
		Ligne.fy * TailleLieuCm.Y * 0.5f + (Ligne.dy_m + Iy * Ligne.pas_y_m) * 100.f,
		(Ligne.z_m + Iz * Ligne.pas_z_m) * 100.f);
}

namespace
{
	/** « PRESENTOIR_2 » → (PRESENTOIR, 2) ; « COMPTOIR » → (COMPTOIR, 1) */
	void RoleEtRang(FName Nom, FName& RoleOut, int32& RangOut)
	{
		const FString Texte = Nom.ToString();
		FString Gauche;
		FString Droite;
		RoleOut = Nom;
		RangOut = 1;
		if (Texte.Split(TEXT("_"), &Gauche, &Droite, ESearchCase::IgnoreCase, ESearchDir::FromEnd) && Droite.IsNumeric())
		{
			RoleOut = FName(*Gauche);
			RangOut = FMath::Max(1, FCString::Atoi(*Droite));
		}
	}
}

bool HotPointVille::Place(const HotPointLieuxGeometrie::FHotPointLieuPose& Pose, const TArray<HotPointLieuxGeometrie::FHotPointRepere>& Reperes,
	const TArray<FHotPointLigneMobilier>& Mobilier, FName Nom, FTransform& PlaceOut)
{
	for (const HotPointLieuxGeometrie::FHotPointRepere& Repere : Reperes)
	{
		if (Repere.Nom == Nom)
		{
			const FTransform Local(FRotator(0.f, Repere.LacetDeg, 0.f), Repere.PositionCm);
			PlaceOut = Local * Pose.Repere;
			return true;
		}
	}
	FName Role;
	int32 Rang = 1;
	RoleEtRang(Nom, Role, Rang);
	// un repère « ROLE » seul vaut « ROLE_1 »
	if (Rang == 1)
	{
		for (const HotPointLieuxGeometrie::FHotPointRepere& Repere : Reperes)
		{
			if (Repere.Nom == Role)
			{
				PlaceOut = FTransform(FRotator(0.f, Repere.LacetDeg, 0.f), Repere.PositionCm) * Pose.Repere;
				return true;
			}
		}
	}
	int32 Compte = 0;
	for (const FHotPointLigneMobilier& Ligne : Mobilier)
	{
		if (Ligne.role != Role)
		{
			continue;
		}
		const int32 Repetitions = FMath::Max(1, Ligne.nx) * FMath::Max(1, Ligne.ny) * FMath::Max(1, Ligne.nz);
		if (Compte + Repetitions >= Rang)
		{
			const int32 I = Rang - Compte - 1;
			const int32 Nx = FMath::Max(1, Ligne.nx);
			const int32 Ny = FMath::Max(1, Ligne.ny);
			const FVector Local = PositionLocale(Ligne, Pose.TailleCm, I % Nx, (I / Nx) % Ny, I / (Nx * Ny));
			PlaceOut = FTransform(FRotator(0.f, Ligne.lacet_deg, 0.f), Local) * Pose.Repere;
			return true;
		}
		Compte += Repetitions;
	}
	return false;
}

int32 HotPointVille::NombrePlaces(const TArray<HotPointLieuxGeometrie::FHotPointRepere>& Reperes, const TArray<FHotPointLigneMobilier>& Mobilier, FName Role)
{
	int32 DesReperes = 0;
	for (const HotPointLieuxGeometrie::FHotPointRepere& Repere : Reperes)
	{
		FName RoleRepere;
		int32 Rang = 1;
		RoleEtRang(Repere.Nom, RoleRepere, Rang);
		if (RoleRepere == Role)
		{
			DesReperes = FMath::Max(DesReperes, Rang);
		}
	}
	if (DesReperes > 0)
	{
		return DesReperes;
	}
	int32 DuMobilier = 0;
	for (const FHotPointLigneMobilier& Ligne : Mobilier)
	{
		if (Ligne.role == Role)
		{
			DuMobilier += FMath::Max(1, Ligne.nx) * FMath::Max(1, Ligne.ny) * FMath::Max(1, Ligne.nz);
		}
	}
	return DuMobilier;
}

FString HotPointVille::TexteHeure(float Heure)
{
	const int32 Minutes = FMath::RoundToInt(FMath::Fmod(FMath::Max(0.f, Heure), 24.f) * 60.f) % (24 * 60);
	return FString::Printf(TEXT("%02d:%02d"), Minutes / 60, Minutes % 60);
}

FString HotPointVille::TexteDuree(float DureeS)
{
	const float Arrondi = FMath::RoundToFloat(DureeS);
	if (FMath::IsNearlyEqual(DureeS, Arrondi, 0.05f))
	{
		return FString::Printf(TEXT("%d"), FMath::RoundToInt(DureeS));
	}
	return FString::Printf(TEXT("%.1f"), DureeS).Replace(TEXT("."), TEXT(","));
}
