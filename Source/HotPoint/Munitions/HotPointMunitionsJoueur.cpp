#include "Munitions/HotPointMunitionsJoueur.h"
#include "Competences/HotPointCompetences.h"
#include "Player/HotPointJoueurFPS.h"
#include "Weapons/HotPointMods.h"

#include "Data/HotPointTablesJeu.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HotPoint.h"
#include "ModeleArme/HotPointModeleArme.h"
#include "Net/UnrealNetwork.h"
#include "UI/HotPointTextes.h"

namespace
{
	const TCHAR* MunitionsNomRefus(EHotPointRefusMunitions R)
	{
		switch (R)
		{
		case EHotPointRefusMunitions::Aucun: return TEXT("aucun");
		case EHotPointRefusMunitions::ArmeInconnue: return TEXT("arme inconnue, sans chargeur, pas portée ou pas en main chez le serveur");
		case EHotPointRefusMunitions::ChargeurPlein: return TEXT("chargeur plein");
		case EHotPointRefusMunitions::SansReserve: return TEXT("plus de munitions de ce calibre");
		case EHotPointRefusMunitions::DejaEnCours: return TEXT("recharge déjà en cours");
		case EHotPointRefusMunitions::ChargeurVide: return TEXT("chargeur vide");
		case EHotPointRefusMunitions::EnRecharge: return TEXT("chargeur vide, recharge pas finie");
		}
		return TEXT("?");
	}
}

// ============================================================================================================
// Le registre (pur)
// ============================================================================================================

bool FHotPointRegistreMunitions::LireArme(FName Arme, int32& Capacite, float& DureeS, FName& Calibre)
{
	FHotPointLigneArme L;
	if (Arme.IsNone() || !HotPointTablesJeu::TrouverArme(Arme, L) || L.chargeur <= 0)
	{
		return false;
	}
	Capacite = L.chargeur;
	DureeS = FMath::Max(0.f, L.rechargement_s);
	Calibre = L.calibre;
	return true;
}

float FHotPointRegistreMunitions::ReglageGeste(const TCHAR* Nom, float Defaut)
{
	static TMap<FString, float> Valeurs;
	static bool bLu = false;
	if (!bLu)
	{
		bLu = true;
		TArray<TMap<FString, FString>> Lignes;
		if (!HotPointUI::LireCsv(TEXT("Data/Mecaniques/GesteNet.csv"), Lignes))
		{
			UE_LOG(LogHotPoint, Warning, TEXT("Data/Mecaniques/GesteNet.csv introuvable : réglages par défaut"));
		}
		for (const TMap<FString, FString>& L : Lignes)
		{
			Valeurs.Add(HotPointUI::Chaine(L, TEXT("Name")).TrimStartAndEnd(), HotPointUI::Nombre(L, TEXT("valeur")));
		}
	}
	const float* V = Valeurs.Find(Nom);
	return V ? *V : Defaut;
}

int32 FHotPointRegistreMunitions::JugerGeste(double HeureS, double ClicS)
{
	const double Ecart = FMath::Abs(HeureS - ClicS - ReglageGeste(TEXT("apres_clic_s"), 0.25f));
	if (Ecart <= ReglageGeste(TEXT("parfait_s"), 0.1f) * 0.5f) { return 2; }
	return Ecart <= ReglageGeste(TEXT("bien_s"), 0.3f) * 0.5f ? 1 : 0;
}

int32 FHotPointRegistreMunitions::GesteRecharge(double HeureS, double MaintenantS)
{
	const double Retour = ReglageGeste(TEXT("retour_s"), 0.15f);
	// l'heure annoncée : ni dans le futur, ni vieille de plus que le retour permis (et 0,1 s de marge d'horloge)
	if (ArmeEnRecharge.IsNone() || bGesteFait || !FMath::IsFinite(HeureS) || HeureS > MaintenantS + 0.1 || HeureS < MaintenantS - Retour - 0.1
		|| HeureS < ClicRechargeS - ReglageGeste(TEXT("appui_avant_s"), 0.3f))
	{
		return -1;
	}
	bGesteFait = true; // un seul essai par recharge : marteler la touche ne sert à rien
	const double Heure = FMath::Max(HeureS, MaintenantS - Retour);
	const int32 Note = JugerGeste(Heure, ClicRechargeS);
	if (Note > 0)
	{
		const float Facteur = Note == 2 ? ReglageGeste(TEXT("parfait_facteur"), 0.333f) : ReglageGeste(TEXT("bien_facteur"), 0.7f);
		FinRechargeS = FMath::Max(MaintenantS, Heure + (FinRechargeS - Heure) * Facteur);
	}
	return Note;
}

float FHotPointRegistreMunitions::Tolerance()
{
	static float Valeur = -1.f;
	if (Valeur < 0.f)
	{
		Valeur = 0.1f;
		TArray<TMap<FString, FString>> Lignes;
		if (HotPointUI::LireCsv(TEXT("Data/Munitions/Registre.csv"), Lignes))
		{
			for (const TMap<FString, FString>& L : Lignes)
			{
				if (HotPointUI::Chaine(L, TEXT("Name")).TrimStartAndEnd() == TEXT("tolerance_recharge_pct"))
				{
					Valeur = FMath::Clamp(HotPointUI::Nombre(L, TEXT("valeur"), 10.f) / 100.f, 0.f, 0.9f);
				}
			}
		}
	}
	return Valeur;
}

int32 FHotPointRegistreMunitions::Donner(FName Calibre, int32 Nombre)
{
	FHotPointLigneMunitions M;
	if (Calibre.IsNone() || Nombre <= 0 || !HotPointTablesJeu::TrouverMunitions(Calibre, M))
	{
		return 0;
	}
	int32& R = Reserve.FindOrAdd(Calibre);
	const int32 Plafond = M.plafond + (Calibre == TEXT("LEGER") ? LegeresEnPlus : 0);
	const int32 Pris = M.plafond > 0 ? FMath::Clamp(Plafond - R, 0, Nombre) : Nombre;
	R += Pris;
	return Pris;
}

bool FHotPointRegistreMunitions::DonnerArme(FName Arme, int32 Balles)
{
	int32 Capacite = 0;
	float Duree = 0.f;
	FName Calibre;
	if (!LireArme(Arme, Capacite, Duree, Calibre))
	{
		return false;
	}
	Capacite = CapaciteMontee(Arme, Capacite);
	Chargeurs.Add(Arme, Balles < 0 ? Capacite : FMath::Min(Balles, Capacite));
	return true;
}

EHotPointRefusMunitions FHotPointRegistreMunitions::DemanderRecharge(FName Arme, double MaintenantS)
{
	Avancer(MaintenantS);
	int32 Capacite = 0;
	float Duree = 0.f;
	FName Calibre;
	if (!LireArme(Arme, Capacite, Duree, Calibre) || !Chargeurs.Contains(Arme))
	{
		return EHotPointRefusMunitions::ArmeInconnue;
	}
	Capacite = CapaciteMontee(Arme, Capacite);
	if (ArmeEnRecharge == Arme)
	{
		return EHotPointRefusMunitions::DejaEnCours; // demande doublée : la recharge garde son heure de début
	}
	if (GetChargeur(Arme) >= Capacite)
	{
		return EHotPointRefusMunitions::ChargeurPlein;
	}
	if (GetReserve(Calibre) <= 0)
	{
		return EHotPointRefusMunitions::SansReserve;
	}
	ArmeEnRecharge = Arme; // une recharge d'une autre arme est remplacée (une seule arme en main)
	DebutRechargeS = MaintenantS;
	const float* Monte = FacteurRechargeArme.Find(Arme);
	FinRechargeS = MaintenantS + Duree * FacteurRecharge * (Monte ? *Monte : 1.f) * (1.0 - Tolerance());
	ClicRechargeS = MaintenantS + (FinRechargeS - MaintenantS) * ReglageGeste(TEXT("clic_part"), 0.4f)
		+ FMath::FRandRange(-1.f, 1.f) * ReglageGeste(TEXT("clic_variation_s"), 0.08f);
	bGesteFait = false;
	return EHotPointRefusMunitions::Aucun;
}

bool FHotPointRegistreMunitions::Avancer(double MaintenantS)
{
	if (ArmeEnRecharge.IsNone() || MaintenantS < FinRechargeS)
	{
		return false;
	}
	int32 Capacite = 0;
	float Duree = 0.f;
	FName Calibre;
	const FName Arme = ArmeEnRecharge;
	ArmeEnRecharge = NAME_None;
	if (!LireArme(Arme, Capacite, Duree, Calibre))
	{
		return false;
	}
	Capacite = CapaciteMontee(Arme, Capacite);
	// le plus petit de « ce qui manque au chargeur » et « ce qui reste en réserve » : la recharge partielle est un cas normal
	int32& Chargeur = Chargeurs.FindOrAdd(Arme);
	int32& R = Reserve.FindOrAdd(Calibre);
	const int32 Transfert = FMath::Clamp(FMath::Min(Capacite - Chargeur, R), 0, Capacite);
	Chargeur += Transfert;
	R -= Transfert;
	return true;
}

EHotPointRefusMunitions FHotPointRegistreMunitions::Tirer(FName Arme, double MaintenantS)
{
	Avancer(MaintenantS);
	int32* Chargeur = Chargeurs.Find(Arme);
	if (!Chargeur)
	{
		return EHotPointRefusMunitions::ArmeInconnue;
	}
	if (*Chargeur <= 0)
	{
		return ArmeEnRecharge == Arme ? EHotPointRefusMunitions::EnRecharge : EHotPointRefusMunitions::ChargeurVide;
	}
	if (ArmeEnRecharge == Arme)
	{
		ArmeEnRecharge = NAME_None; // il tire avec ce qui lui restait : la recharge est abandonnée, rien n'est transféré
	}
	--*Chargeur;
	return EHotPointRefusMunitions::Aucun;
}

bool FHotPointRegistreMunitions::ChangerArme(FName ArmeEnMain)
{
	if (ArmeEnRecharge.IsNone() || ArmeEnRecharge == ArmeEnMain)
	{
		return false;
	}
	ArmeEnRecharge = NAME_None; // une autre arme en main : la recharge est coupée, rien n'est transféré
	return true;
}

FHotPointMunitionsPortees FHotPointRegistreMunitions::Perdre()
{
	FHotPointMunitionsPortees P;
	for (const TPair<FName, int32>& R : Reserve)
	{
		if (R.Value > 0)
		{
			P.Reserve.Add(R.Key, R.Value);
		}
	}
	for (const TPair<FName, int32>& C : Chargeurs)
	{
		if (C.Value > 0)
		{
			P.Chargeurs.Add(C.Key, C.Value);
		}
	}
	Reserve.Reset();
	Chargeurs.Reset();
	ArmeEnRecharge = NAME_None;
	return P;
}

// ============================================================================================================
// Le composant
// ============================================================================================================

UHotPointMunitionsJoueur::UHotPointMunitionsJoueur()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.05f;
	SetIsReplicatedByDefault(true);
}

UHotPointMunitionsJoueur* UHotPointMunitionsJoueur::De(const AActor* Acteur)
{
	return Acteur ? Acteur->FindComponentByClass<UHotPointMunitionsJoueur>() : nullptr;
}

void UHotPointMunitionsJoueur::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(UHotPointMunitionsJoueur, Etat, COND_OwnerOnly);
}

double UHotPointMunitionsJoueur::Maintenant() const
{
	const UWorld* Monde = GetWorld();
	return Monde ? Monde->GetTimeSeconds() : 0.0;
}

bool UHotPointMunitionsJoueur::EstServeur() const
{
	return GetOwner() && GetOwner()->HasAuthority();
}

FName UHotPointMunitionsJoueur::ArmeEnMain() const
{
	const AActor* Proprio = GetOwner();
	const IHotPointTireur* T = Cast<IHotPointTireur>(Proprio);
	if (!T && Proprio)
	{
		T = Cast<IHotPointTireur>(Proprio->FindComponentByInterface(UHotPointTireur::StaticClass()));
	}
	return T ? T->DonnerArmeEnMain() : NAME_None;
}

void UHotPointMunitionsJoueur::Publier()
{
	FHotPointEtatMunitions Nouveau;
	for (const TPair<FName, int32>& C : Registre.Chargeurs)
	{
		FHotPointBallesMunitions& B = Nouveau.Chargeurs.AddDefaulted_GetRef();
		B.Nom = C.Key;
		B.Balles = C.Value;
	}
	for (const TPair<FName, int32>& R : Registre.Reserve)
	{
		FHotPointBallesMunitions& B = Nouveau.Reserve.AddDefaulted_GetRef();
		B.Nom = R.Key;
		B.Balles = R.Value;
	}
	Nouveau.ArmeEnRecharge = Registre.ArmeEnRecharge;
	Nouveau.FinRechargeS = static_cast<float>(Registre.FinRechargeS);
	Nouveau.ClicRechargeS = static_cast<float>(Registre.ClicRechargeS);
	if (Nouveau.Chargeurs == Etat.Chargeurs && Nouveau.Reserve == Etat.Reserve && Nouveau.ArmeEnRecharge == Etat.ArmeEnRecharge
		&& FMath::IsNearlyEqual(Nouveau.FinRechargeS, Etat.FinRechargeS) && FMath::IsNearlyEqual(Nouveau.ClicRechargeS, Etat.ClicRechargeS))
	{
		return;
	}
	Nouveau.Version = static_cast<uint16>(Etat.Version + 1);
	Etat = Nouveau;
	OnEtatMunitions.Broadcast(Etat); // la machine du serveur (hôte) l'affiche aussi
}

void UHotPointMunitionsJoueur::OnRep_Etat()
{
	OnEtatMunitions.Broadcast(Etat);
}

EHotPointRefusMunitions UHotPointMunitionsJoueur::Refus(FName Arme, EHotPointRefusMunitions Raison)
{
	if (Raison != EHotPointRefusMunitions::Aucun)
	{
		++NbRefus;
		UE_LOG(LogHotPoint, Display, TEXT("Munitions : %s, %s refusé (%s)"), *GetNameSafe(GetOwner()), *Arme.ToString(), MunitionsNomRefus(Raison));
		OnRefus.Broadcast(Arme, Raison);
	}
	return Raison;
}

void UHotPointMunitionsJoueur::LireBonus()
{
	Registre.FacteurRecharge = HotPointCompetences::Reduire(GetOwner(), TEXT("RECHARGEMENT"), 1.f);
	Registre.LegeresEnPlus = FMath::RoundToInt(HotPointCompetences::Bonus(GetOwner(), TEXT("RESERVE_LEGERE")));
}

void UHotPointMunitionsJoueur::ServeurAccessoires(const TArray<FHotPointMontage>& Montages)
{
	if (!EstServeur())
	{
		return;
	}
	Registre.FacteurChargeur.Reset();
	Registre.FacteurRechargeArme.Reset();
	for (const FHotPointMontage& M : Montages)
	{
		const FHotPointEffetsMods E = HotPointMods::Cumuler(M.Mods);
		if (E.Chargeur != 1.f) { Registre.FacteurChargeur.Add(M.Arme, E.Chargeur); }
		if (E.Recharge != 1.f) { Registre.FacteurRechargeArme.Add(M.Arme, E.Recharge); }
	}
}

void UHotPointMunitionsJoueur::ServeurDonnerDepart()
{
	if (!EstServeur())
	{
		return;
	}
	LireBonus();
	for (const FName Calibre : { FName(TEXT("LEGER")), FName(TEXT("LOURD")) })
	{
		FHotPointLigneMunitions M;
		if (HotPointTablesJeu::TrouverMunitions(Calibre, M) && M.depart > 0)
		{
			Registre.Donner(Calibre, M.depart);
		}
	}
	Publier();
}

int32 UHotPointMunitionsJoueur::ServeurDonner(FName Calibre, int32 Nombre)
{
	if (!EstServeur())
	{
		return 0;
	}
	LireBonus();
	const int32 Pris = Registre.Donner(Calibre, Nombre);
	Publier();
	return Pris;
}

bool UHotPointMunitionsJoueur::ServeurDonnerArme(FName Arme, int32 Balles)
{
	if (!EstServeur())
	{
		return false;
	}
	const bool bOk = Registre.DonnerArme(Arme, Balles);
	Publier();
	return bOk;
}

EHotPointRefusMunitions UHotPointMunitionsJoueur::ServeurDemanderRecharge(FName Arme)
{
	if (!EstServeur())
	{
		return EHotPointRefusMunitions::ArmeInconnue;
	}
	// l'arme annoncée doit être celle que le serveur voit en main (s'il le sait)
	const FName EnMain = ArmeEnMain();
	if (const auto* FPS = Cast<AHotPointJoueurFPS>(GetOwner()); FPS && (!FPS->PeutUtiliserFPS() || Arme != FPS->LigneFPS() || Arme.IsNone()))
	{
		return EHotPointRefusMunitions::ArmeInconnue;
	}
	if (!EnMain.IsNone() && EnMain != Arme)
	{
		return Refus(Arme, EHotPointRefusMunitions::ArmeInconnue);
	}
	LireBonus();
	const EHotPointRefusMunitions R = Registre.DemanderRecharge(Arme, Maintenant());
	Publier();
	// une demande doublée n'est pas une faute : sans effet, pas comptée comme refus
	return R == EHotPointRefusMunitions::DejaEnCours ? R : Refus(Arme, R);
}

bool UHotPointMunitionsJoueur::ServeurTirer(FName Arme, EHotPointRefusMunitions* Raison)
{
	EHotPointRefusMunitions R = EHotPointRefusMunitions::ArmeInconnue;
	if (EstServeur())
	{
		R = Registre.Tirer(Arme, Maintenant());
		Publier();
	}
	if (Raison)
	{
		*Raison = R;
	}
	return Refus(Arme, R) == EHotPointRefusMunitions::Aucun;
}

FHotPointMunitionsPortees UHotPointMunitionsJoueur::ServeurPerdre()
{
	if (!EstServeur())
	{
		return FHotPointMunitionsPortees();
	}
	const FHotPointMunitionsPortees P = Registre.Perdre();
	Publier();
	OnPerdues.Broadcast(P);
	return P;
}

void UHotPointMunitionsJoueur::ServerGesteRecharge_Implementation(float HeureS)
{
	if (EstServeur())
	{
		Registre.GesteRecharge(HeureS, Maintenant());
		Publier();
	}
}

void UHotPointMunitionsJoueur::ServerRecharger_Implementation(FName Arme)
{
	ServeurDemanderRecharge(Arme);
}

void UHotPointMunitionsJoueur::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	ServeurSuivre();
}

void UHotPointMunitionsJoueur::ServeurSuivre()
{
	if (!EstServeur())
	{
		return;
	}
	// l'arme en main change : une recharge d'une autre arme est coupée ; la recharge finie remplit le chargeur
	const auto* FPS = Cast<AHotPointJoueurFPS>(GetOwner());
	const FName EnMain = FPS ? (FPS->PeutUtiliserFPS() ? FPS->LigneFPS() : NAME_None) : ArmeEnMain();
	bool bChange = false;
	if (EnMain != DerniereArmeEnMain)
	{
		DerniereArmeEnMain = EnMain;
		bChange = (FPS || !EnMain.IsNone()) && Registre.ChangerArme(EnMain);
	}
	bChange |= Registre.Avancer(Maintenant());
	if (bChange)
	{
		Publier();
	}
}
