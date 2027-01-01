// T16 : voir HotPointMods.h

#include "Weapons/HotPointMods.h"
#include "Data/HotPointTablesJeu.h"
#include "Munitions/HotPointMunitionsJoueur.h"
#include "GameFramework/Pawn.h"
#include "HotPoint.h"
#include "Net/UnrealNetwork.h"
#include "UI/HotPointTextes.h"

namespace HotPointMods
{
	namespace
	{
		struct FTables
		{
			bool bLues = false;
			TArray<FMod> Mods;
			TMap<FName, FPlaces> Places;
			TArray<FString> Erreurs;
		};

		FTables& Lues()
		{
			static FTables T;
			if (T.bLues)
			{
				return T;
			}
			T.bLues = true;
			TArray<TMap<FString, FString>> Lignes;
			if (!HotPointUI::LireCsv(TEXT("Data/Mods.csv"), Lignes))
			{
				T.Erreurs.Add(TEXT("Data/Mods.csv illisible"));
			}
			for (const TMap<FString, FString>& L : Lignes)
			{
				FMod M;
				M.Nom = FName(*HotPointUI::Chaine(L, TEXT("Name")));
				const FString E = HotPointUI::Chaine(L, TEXT("emplacement"));
				M.Emplacement = E == TEXT("OPTIQUE") ? EEmplacement::Optique : (E == TEXT("CROSSE") ? EEmplacement::Crosse : EEmplacement::Bouche);
				if (E != TEXT("BOUCHE") && E != TEXT("OPTIQUE") && E != TEXT("CROSSE"))
				{
					T.Erreurs.Add(M.Nom.ToString() + TEXT(" : emplacement inconnu"));
				}
				TArray<FString> Armes;
				HotPointUI::Chaine(L, TEXT("armes")).ParseIntoArray(Armes, TEXT("|"), true);
				for (const FString& A : Armes)
				{
					M.Armes.Add(FName(*A));
				}
				M.DegatsPct = HotPointUI::Nombre(L, TEXT("degats_pct"));
				M.BruitPct = HotPointUI::Nombre(L, TEXT("bruit_pct"));
				M.FlashPct = HotPointUI::Nombre(L, TEXT("flash_pct"));
				M.ReculVPct = HotPointUI::Nombre(L, TEXT("recul_v_pct"));
				M.ReculHPct = HotPointUI::Nombre(L, TEXT("recul_h_pct"));
				M.DispersionPct = HotPointUI::Nombre(L, TEXT("dispersion_pct"));
				M.HanchePct = HotPointUI::Nombre(L, TEXT("hanche_pct"));
				M.ViseePct = HotPointUI::Nombre(L, TEXT("visee_pct"));
				M.MarchePct = HotPointUI::Nombre(L, TEXT("marche_pct"));
				M.MiseEnJouePct = HotPointUI::Nombre(L, TEXT("mise_en_joue_pct"));
				M.Zoom = HotPointUI::Nombre(L, TEXT("zoom"));
				M.ChampDeg = HotPointUI::Nombre(L, TEXT("champ_deg"));
				M.ChargeurPct = HotPointUI::Nombre(L, TEXT("chargeur_pct"));
				M.RechargePct = HotPointUI::Nombre(L, TEXT("recharge_pct"));
				M.LampeM = HotPointUI::Nombre(L, TEXT("lampe_m"));
				M.bLaser = HotPointUI::Nombre(L, TEXT("laser")) > 0.f;
				M.Maillage = HotPointUI::Chaine(L, TEXT("maillage"));
				M.Echelle = FVector(HotPointUI::Nombre(L, TEXT("echelle_x"), 1.f), HotPointUI::Nombre(L, TEXT("echelle_y"), 1.f), HotPointUI::Nombre(L, TEXT("echelle_z"), 1.f));
				M.Phrase = HotPointUI::Chaine(L, TEXT("phrase"));
				if (!M.Nom.IsNone())
				{
					T.Mods.Add(MoveTemp(M));
				}
			}
			Lignes.Reset();
			if (!HotPointUI::LireCsv(TEXT("Data/Mods_Places.csv"), Lignes))
			{
				T.Erreurs.Add(TEXT("Data/Mods_Places.csv illisible"));
			}
			for (const TMap<FString, FString>& L : Lignes)
			{
				FPlaces P;
				auto Point = [&L](const TCHAR* Y, const TCHAR* Z, const TCHAR* X = nullptr)
				{
					return FVector(X ? HotPointUI::Nombre(L, X) : 0.f, HotPointUI::Nombre(L, Y), HotPointUI::Nombre(L, Z));
				};
				P.Bouche = Point(TEXT("bouche_y"), TEXT("bouche_z"));
				P.Optique = Point(TEXT("optique_y"), TEXT("optique_z"));
				P.Dessous = Point(TEXT("dessous_y"), TEXT("dessous_z"));
				P.Cote = Point(TEXT("cote_y"), TEXT("cote_z"), TEXT("cote_x"));
				T.Places.Add(FName(*HotPointUI::Chaine(L, TEXT("Name"))), P);
			}
			return T;
		}
	}

	const TArray<FMod>& Liste()
	{
		return Lues().Mods;
	}

	const FMod* Trouver(FName Nom)
	{
		return Nom.IsNone() ? nullptr : Lues().Mods.FindByPredicate([Nom](const FMod& M) { return M.Nom == Nom; });
	}

	bool Places(FName Arme, FPlaces& Sortie)
	{
		if (const FPlaces* P = Lues().Places.Find(Arme))
		{
			Sortie = *P;
			return true;
		}
		return false;
	}

	bool Compatible(FName Mod, FName Arme)
	{
		const FMod* M = Trouver(Mod);
		return M && M->Armes.Contains(Arme);
	}

	const TCHAR* NomEmplacement(EEmplacement E)
	{
		switch (E)
		{
		case EEmplacement::Bouche: return TEXT("Bouche");
		case EEmplacement::Optique: return TEXT("Optique");
		default: return TEXT("Crosse et poignée");
		}
	}

	FHotPointEffetsMods Cumuler(const TArray<FName>& Mods)
	{
		FHotPointEffetsMods E;
		auto Appliquer = [](float& Valeur, float Pct) { Valeur *= FMath::Max(0.f, 1.f + Pct / 100.f); };
		for (const FName Nom : Mods)
		{
			const FMod* M = Trouver(Nom);
			if (!M)
			{
				continue;
			}
			Appliquer(E.Degats, M->DegatsPct);
			Appliquer(E.Bruit, M->BruitPct);
			Appliquer(E.Flash, M->FlashPct);
			Appliquer(E.ReculV, M->ReculVPct);
			Appliquer(E.ReculH, M->ReculHPct);
			Appliquer(E.Dispersion, M->DispersionPct);
			Appliquer(E.Hanche, M->HanchePct);
			Appliquer(E.Visee, M->ViseePct);
			Appliquer(E.Marche, M->MarchePct);
			Appliquer(E.MiseEnJoue, M->MiseEnJouePct);
			Appliquer(E.Chargeur, M->ChargeurPct);
			Appliquer(E.Recharge, M->RechargePct);
			E.Zoom = FMath::Max(E.Zoom, M->Zoom);
			E.ChampDeg += M->ChampDeg;
			E.LampeM = FMath::Max(E.LampeM, M->LampeM);
			E.bLaser |= M->bLaser;
		}
		return E;
	}

	int32 Chargeur(int32 Base, const FHotPointEffetsMods& E)
	{
		return Base <= 0 ? Base : FMath::Max(1, FMath::RoundToInt(Base * E.Chargeur));
	}

	TArray<FName> PortesPar(const AActor* Personnage, FName Arme)
	{
		const UHotPointAccessoires* A = UHotPointAccessoires::De(Personnage);
		return A ? A->Mods(Arme) : TArray<FName>();
	}

	FHotPointEffetsMods DuPersonnage(const AActor* Personnage, FName Arme)
	{
		return Cumuler(PortesPar(Personnage, Arme));
	}

	bool Verifier(TArray<FString>& Erreurs)
	{
		const FTables& T = Lues();
		Erreurs.Append(T.Erreurs);
		if (T.Mods.Num() == 0)
		{
			Erreurs.Add(TEXT("aucun accessoire"));
		}
		TSet<FName> Vus;
		for (const FMod& M : T.Mods)
		{
			const FString Qui = M.Nom.ToString();
			if (Vus.Contains(M.Nom)) { Erreurs.Add(Qui + TEXT(" : deux fois")); }
			Vus.Add(M.Nom);
			if (M.Armes.Num() == 0) { Erreurs.Add(Qui + TEXT(" : aucune arme")); }
			for (const FName Arme : M.Armes)
			{
				FHotPointLigneArme L;
				if (!HotPointTablesJeu::TrouverArme(Arme, L)) { Erreurs.Add(Qui + TEXT(" : arme inconnue ") + Arme.ToString()); }
				if (!T.Places.Contains(Arme)) { Erreurs.Add(Qui + TEXT(" : pas de place relevée sur ") + Arme.ToString()); }
			}
			// un accessoire qui ne fait rien ne se vend pas
			const bool bEffet = M.DegatsPct != 0.f || M.BruitPct != 0.f || M.FlashPct != 0.f || M.ReculVPct != 0.f || M.ReculHPct != 0.f
				|| M.DispersionPct != 0.f || M.HanchePct != 0.f || M.ViseePct != 0.f || M.MarchePct != 0.f || M.MiseEnJouePct != 0.f
				|| M.Zoom != 0.f || M.ChargeurPct != 0.f || M.RechargePct != 0.f || M.LampeM > 0.f || M.bLaser;
			if (!bEffet) { Erreurs.Add(Qui + TEXT(" : aucun effet")); }
			if (M.Phrase.IsEmpty()) { Erreurs.Add(Qui + TEXT(" : sans phrase")); }
		}
		return Erreurs.Num() == 0;
	}

	void Recharger()
	{
		FTables& T = Lues();
		T.bLues = false;
		T.Mods.Reset();
		T.Places.Reset();
		T.Erreurs.Reset();
	}
}

UHotPointAccessoires::UHotPointAccessoires()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UHotPointAccessoires::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UHotPointAccessoires, Montages);
}

UHotPointAccessoires* UHotPointAccessoires::De(const AActor* Personnage)
{
	return Personnage ? Personnage->FindComponentByClass<UHotPointAccessoires>() : nullptr;
}

void UHotPointAccessoires::ServeurPoser(APawn* Personnage, const TArray<FHotPointMontage>& Montages)
{
	if (!Personnage || !Personnage->HasAuthority())
	{
		return;
	}
	UHotPointAccessoires* A = De(Personnage);
	if (!A)
	{
		if (Montages.Num() == 0)
		{
			return;
		}
		A = NewObject<UHotPointAccessoires>(Personnage, TEXT("AccessoiresHotPoint"));
		A->RegisterComponent();
	}
	A->Montages = Montages;
	++A->Version;
	if (UHotPointMunitionsJoueur* Mu = UHotPointMunitionsJoueur::De(Personnage))
	{
		Mu->ServeurAccessoires(Montages);
	}
}

TArray<FName> UHotPointAccessoires::Mods(FName Arme) const
{
	const FHotPointMontage* M = Montages.FindByPredicate([Arme](const FHotPointMontage& X) { return X.Arme == Arme; });
	return M ? M->Mods : TArray<FName>();
}
