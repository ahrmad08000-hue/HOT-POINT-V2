// Accès aux tables des civils : voir HotPointPnjTables.h

#include "PNJ/HotPointPnjTables.h"
#include "Mecaniques/HotPointAnnonce.h"
#include "Engine/DataTable.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationAsset.h"
#include "Data/HotPointTableCsv.h"
#include "HAL/PlatformTime.h"
#include "HotPoint.h"
#include "UObject/ObjectKey.h"

namespace
{
	constexpr double PnjRelectureS = 1.0;

	FHotPointLigneFoule GPnjFoule;
	double GPnjFouleLueS = -1.0;

	TMap<FName, FHotPointGroupeGestes> GPnjGroupes;
	double GPnjGroupesLusS = -1.0;

	TArray<TPair<FName, FHotPointLigneCivilPnj>> GPnjCivils;
	double GPnjCivilsLusS = -1.0;

	TMap<FString, TWeakObjectPtr<UAnimSequenceBase>> GPnjAnimations;
	TMap<FObjectKey, float> GPnjVitesses;
	TMap<FString, float> GPnjDurees;

	/** Vrai si la table n'est plus celle qu'on a lue (le CSV a changé) */
	bool PnjTableNeuve(FHotPointTableCsv& Table, TWeakObjectPtr<const UDataTable>& Lue)
	{
		const UDataTable* DT = Table.Charger();
		const bool bNeuve = !Lue.IsValid() || Lue.Get() != DT;
		Lue = DT;
		return bNeuve;
	}

	bool PnjARelire(double& LuS)
	{
		const double Maintenant = FPlatformTime::Seconds();
		if (LuS < 0.0 || Maintenant - LuS > PnjRelectureS)
		{
			LuS = Maintenant;
			return true;
		}
		return false;
	}
}

FHotPointTableCsv& HotPointPnjTables::TableGestes()
{
	static FHotPointTableCsv Instance(TEXT("/Game/PNJ/Donnees/DT_PnjGestes.DT_PnjGestes"), TEXT("Data/PNJ/Gestes.csv"), &FHotPointLigneGestePnj::StaticStruct);
	return Instance;
}

FHotPointTableCsv& HotPointPnjTables::TableFoule()
{
	static FHotPointTableCsv Instance(TEXT("/Game/PNJ/Donnees/DT_PnjFoule.DT_PnjFoule"), TEXT("Data/PNJ/Foule.csv"), &FHotPointLigneFoule::StaticStruct);
	return Instance;
}

FHotPointTableCsv& HotPointPnjTables::TableCivils()
{
	static FHotPointTableCsv Instance(TEXT("/Game/PNJ/Donnees/DT_PnjCivils.DT_PnjCivils"), TEXT("Data/PNJ/Civils.csv"), &FHotPointLigneCivilPnj::StaticStruct);
	return Instance;
}

const FHotPointLigneFoule& HotPointPnjTables::Foule()
{
	if (PnjARelire(GPnjFouleLueS))
	{
		FHotPointLigneFoule Lue;
		if (TableFoule().TrouverLigne(TEXT("FOULE"), &Lue))
		{
			// Son et dégâts de la riposte civile utilisent le même contact que la séquence Blender.
			// L'ancienne colonne de Foule reste un repli si la table des annonces manque.
			if (const auto* Coup = UHotPointAnnonceAttaque::Regle(TEXT("MELEE")))
				Lue.riposte_frappe_instant_s = Coup->PreparationMs / 1000.f;
			GPnjFoule = Lue;
		}
	}
	return GPnjFoule;
}

const TMap<FName, FHotPointGroupeGestes>& HotPointPnjTables::Groupes()
{
	static TWeakObjectPtr<const UDataTable> Lue;
	if (PnjARelire(GPnjGroupesLusS) && PnjTableNeuve(TableGestes(), Lue))
	{
		TMap<FName, FHotPointGroupeGestes> Nouveaux;
		for (const FName& Nom : TableGestes().NomsLignes())
		{
			FHotPointLigneGestePnj L;
			if (!TableGestes().TrouverLigne(Nom, &L) || L.groupe.IsNone())
			{
				continue;
			}
			FHotPointGestePnj G;
			G.Nom = Nom;
			G.Chemin = L.animation.TrimStartAndEnd();
			G.Repetitions = FMath::Max(1, L.repetitions);
			G.Cadence = L.cadence > 0.f ? L.cadence : 1.f;
			G.Fondu = FMath::Clamp(L.fondu_s, 0.f, 1.f);
			G.Poids = FMath::Max(0.f, L.poids);
			G.VitessePropreCms = FMath::Max(0.f, L.vitesse_propre_cms);
			FHotPointGroupeGestes& Groupe = Nouveaux.FindOrAdd(L.groupe);
			const FString Place = L.place.ToString();
			(Place == TEXT("DEBUT") ? Groupe.Debut : (Place == TEXT("FIN") ? Groupe.Fin : Groupe.Boucle)).Add(G);
		}
		if (Nouveaux.Num() > 0)
		{
			GPnjGroupes = MoveTemp(Nouveaux);
		}
	}
	return GPnjGroupes;
}

const FHotPointGroupeGestes* HotPointPnjTables::Groupe(FName NomGroupe)
{
	return NomGroupe.IsNone() ? nullptr : Groupes().Find(NomGroupe);
}

const TArray<TPair<FName, FHotPointLigneCivilPnj>>& HotPointPnjTables::Civils()
{
	static TWeakObjectPtr<const UDataTable> Lue;
	if (PnjARelire(GPnjCivilsLusS) && PnjTableNeuve(TableCivils(), Lue))
	{
		TArray<TPair<FName, FHotPointLigneCivilPnj>> Nouveaux;
		for (const FName& Nom : TableCivils().NomsLignes())
		{
			FHotPointLigneCivilPnj L;
			if (TableCivils().TrouverLigne(Nom, &L))
			{
				Nouveaux.Emplace(Nom, L);
			}
		}
		if (Nouveaux.Num() > 0)
		{
			GPnjCivils = MoveTemp(Nouveaux);
		}
	}
	return GPnjCivils;
}

bool HotPointPnjTables::Civil(FName Nom, FHotPointLigneCivilPnj& Sortie)
{
	for (const TPair<FName, FHotPointLigneCivilPnj>& Paire : Civils())
	{
		if (Paire.Key == Nom)
		{
			Sortie = Paire.Value;
			return true;
		}
	}
	return false;
}

bool HotPointPnjTables::ARole(const FHotPointLigneCivilPnj& Ligne, const TCHAR* Role)
{
	TArray<FString> Roles;
	Ligne.roles.ParseIntoArray(Roles, TEXT("|"), true);
	for (const FString& R : Roles)
	{
		if (R.TrimStartAndEnd().Equals(Role, ESearchCase::IgnoreCase))
		{
			return true;
		}
	}
	return false;
}

float HotPointPnjTables::VitesseMarche(const FHotPointLigneCivilPnj& Ligne)
{
	const FHotPointLigneFoule& F = Foule();
	if (Ligne.marche == TEXT("JOGGING"))
	{
		return F.jogging_cms;
	}
	if (Ligne.allure == TEXT("JEUNE"))
	{
		return F.marche_jeune_cms;
	}
	return Ligne.allure == TEXT("AGE") ? F.marche_age_cms : F.marche_adulte_cms;
}

float HotPointPnjTables::VitesseFuite(const FHotPointLigneCivilPnj& Ligne)
{
	const FHotPointLigneFoule& F = Foule();
	if (Ligne.allure == TEXT("JEUNE"))
	{
		return F.fuite_jeune_cms;
	}
	return Ligne.allure == TEXT("AGE") ? F.fuite_age_cms : F.fuite_adulte_cms;
}

UAnimSequenceBase* HotPointPnjTables::Animation(const FString& Chemin)
{
	if (Chemin.IsEmpty())
	{
		return nullptr;
	}
	if (TWeakObjectPtr<UAnimSequenceBase>* Trouvee = GPnjAnimations.Find(Chemin))
	{
		if (UAnimSequenceBase* A = Trouvee->Get())
		{
			return A;
		}
	}
	const FString Complet = CheminComplet(Chemin);
	// déjà en mémoire (préchargé par la foule) : aucun chargement pendant la partie
	UAnimSequenceBase* A = FindObject<UAnimSequenceBase>(nullptr, *Complet);
	if (!A)
	{
		A = LoadObject<UAnimSequenceBase>(nullptr, *Complet, nullptr, LOAD_NoWarn);
	}
	if (!A)
	{
		UE_LOG(LogHotPoint, Warning, TEXT("Civils : animation introuvable %s (Data/PNJ/Gestes.csv)"), *Chemin);
		return nullptr;
	}
	GPnjAnimations.Add(Chemin, A);
	return A;
}

float HotPointPnjTables::DureeAnimation(const FString& Chemin)
{
	if (const float* Connue = GPnjDurees.Find(Chemin))
	{
		return *Connue;
	}
	const UAnimSequenceBase* A = Animation(Chemin);
	const float Duree = A ? A->GetPlayLength() : 0.f;
	GPnjDurees.Add(Chemin, Duree);
	return Duree;
}

FString HotPointPnjTables::CheminComplet(const FString& Chemin)
{
	const FString Propre = Chemin.TrimStartAndEnd();
	return Propre.IsEmpty() || Propre.Contains(TEXT(".")) ? Propre : FString::Printf(TEXT("%s.%s"), *Propre, *FPaths::GetBaseFilename(Propre));
}

TArray<FSoftObjectPath> HotPointPnjTables::ARecharger()
{
	TSet<FString> Chemins;
	for (const TPair<FName, FHotPointGroupeGestes>& G : Groupes())
	{
		for (const TArray<FHotPointGestePnj>* Liste : { &G.Value.Debut, &G.Value.Boucle, &G.Value.Fin })
		{
			for (const FHotPointGestePnj& L : *Liste)
			{
				Chemins.Add(CheminComplet(L.Chemin));
			}
		}
	}
	for (const TPair<FName, FHotPointLigneCivilPnj>& C : Civils())
	{
		Chemins.Add(CheminComplet(C.Value.maillage));
	}
	const FHotPointLigneFoule& F = Foule();
	for (const FString* S : { &F.pistolet_maillage, &F.son_cri, &F.son_panique, &F.son_appel, &F.son_supplie, &F.son_bousculade, &F.son_frappe, &F.son_tir })
	{
		Chemins.Add(CheminComplet(*S));
	}
	TArray<FSoftObjectPath> Sortie;
	for (const FString& C : Chemins)
	{
		if (!C.IsEmpty())
		{
			Sortie.Emplace(C);
		}
	}
	return Sortie;
}

float HotPointPnjTables::VitessePropre(const FHotPointGestePnj& Geste, UAnimSequenceBase* Anim)
{
	return Geste.VitessePropreCms > 0.f ? Geste.VitessePropreCms : VitessePropre(Anim);
}

float HotPointPnjTables::VitessePropre(UAnimSequenceBase* Anim)
{
	if (!Anim)
	{
		return 0.f;
	}
	if (const float* Connue = GPnjVitesses.Find(FObjectKey(Anim)))
	{
		return *Connue;
	}
	float Vitesse = 0.f;
	const UAnimSequence* Sequence = Cast<UAnimSequence>(Anim);
	const double Duree = Anim->GetPlayLength();
	if (Sequence && Duree > 0.05)
	{
		// le mouvement racine d'un bout à l'autre (piste de l'os racine : Engine/Private/Animation/AnimSequence.cpp l.1606)
		const FAnimExtractContext Contexte;
		const FTransform Racine = Sequence->ExtractRootMotionFromRange(0.0, Duree, Contexte);
		Vitesse = static_cast<float>(Racine.GetTranslation().Size2D() / Duree);
	}
	GPnjVitesses.Add(FObjectKey(Anim), Vitesse);
	return Vitesse;
}
