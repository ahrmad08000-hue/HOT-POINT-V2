#include "UI/HotPointRevelation.h"

#include "HAL/IConsoleManager.h"
#include "HotPoint.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "Salon/HotPointBoutique.h"
#include "Salon/HotPointSalon.h"
#include "UI/HotPointTextes.h"

namespace
{
	struct FTable
	{
		bool bLu = false;
		TArray<HotPointRevelation::FLigne> Lignes;
	};

	FTable& Table()
	{
		static FTable T;
		if (!T.bLu)
		{
			T.bLu = true;
			TArray<TMap<FString, FString>> Lues;
			if (!HotPointUI::LireCsv(TEXT("Data/Interface/Revelation.csv"), Lues))
			{
				UE_LOG(LogHotPoint, Warning, TEXT("Révélation : Data/Interface/Revelation.csv absent"));
			}
			for (const TMap<FString, FString>& L : Lues)
			{
				HotPointRevelation::FLigne R;
				R.Cle = FName(*HotPointUI::Chaine(L, TEXT("Name")));
				R.Niveau = FMath::RoundToInt(HotPointUI::Nombre(L, TEXT("niveau")));
				R.Genre = HotPointUI::Chaine(L, TEXT("genre"));
				R.Source = HotPointUI::Chaine(L, TEXT("source"));
				R.bPret = HotPointUI::Nombre(L, TEXT("pret")) > 0.f;
				R.Tache = HotPointUI::Chaine(L, TEXT("tache"));
				R.Nom = HotPointUI::Chaine(L, TEXT("nom"));
				T.Lignes.Add(R);
			}
		}
		return T;
	}

	TAutoConsoleVariable<int32> CVarNiveau(TEXT("HotPoint.Revelation.Niveau"), 0,
		TEXT("Essais et captures : montre l'écran d'un voleur de ce niveau (0 : son vrai niveau). N'ouvre aucun achat."));

	const TCHAR* SectionDebutant = TEXT("HotPoint.Debutant");

	bool MemoireFermee()
	{
		FString Profil;
		return GIsEditor || IsRunningDedicatedServer() || !GConfig || FParse::Value(FCommandLine::Get(), TEXT("-ProfilPersonnage="), Profil);
	}

	void Ecrire(const FHotPointDebutant& D)
	{
		GConfig->SetInt(SectionDebutant, TEXT("Finies"), D.Finies, GGameUserSettingsIni);
		GConfig->SetString(SectionDebutant, TEXT("Erreur"), *D.Erreur.ToString(), GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
}

const TArray<HotPointRevelation::FLigne>& HotPointRevelation::Lignes()
{
	return Table().Lignes;
}

const HotPointRevelation::FLigne* HotPointRevelation::Trouver(FName Cle)
{
	return Table().Lignes.FindByPredicate([Cle](const FLigne& L) { return L.Cle == Cle; });
}

void HotPointRevelation::Recharger()
{
	Table() = FTable();
}

bool HotPointRevelation::Ouvert(FName Cle, int32 NiveauVoleur)
{
	const FLigne* L = Trouver(Cle);
	return L && L->bPret && NiveauVoleur >= L->Niveau;
}

int32 HotPointRevelation::NiveauVu(const AActor* Joueur)
{
#if !UE_BUILD_SHIPPING
	if (const int32 Force = CVarNiveau.GetValueOnGameThread(); Force > 0) { return Force; }
#endif
	const UHotPointSalon* Salon = UHotPointSalon::De(Joueur);
	return Salon ? Salon->GetNiveau(false) : 1;
}

bool HotPointRevelation::Ouvert(const AActor* Joueur, FName Cle)
{
	return Ouvert(Cle, NiveauVu(Joueur));
}

void HotPointRevelation::Verifier(TArray<FString>& Erreurs)
{
	TArray<TMap<FString, FString>> Boutique, Progression;
	HotPointUI::LireCsv(TEXT("Data/Boutique.csv"), Boutique);
	HotPointUI::LireCsv(TEXT("Data/Progression.csv"), Progression);
	const auto Valeur = [](const TArray<TMap<FString, FString>>& Ou, const FString& Nom, const TCHAR* Colonne)
	{
		const TMap<FString, FString>* L = Ou.FindByPredicate([&Nom](const TMap<FString, FString>& M) { return M.FindRef(TEXT("Name")) == Nom; });
		return L ? FMath::RoundToInt(HotPointUI::Nombre(*L, Colonne)) : -1;
	};
	TSet<FName> Vues;
	for (const FLigne& L : Lignes())
	{
		const FString Nom = L.Cle.ToString();
		bool bDeja = false;
		Vues.Add(L.Cle, &bDeja);
		if (bDeja) { Erreurs.Add(Nom + TEXT(" : deux lignes")); }
		if (L.Niveau < 1 || L.Nom.IsEmpty() || L.Genre.IsEmpty()) { Erreurs.Add(Nom + TEXT(" : niveau, genre ou nom manquant")); }
		if (!L.bPret && L.Tache.IsEmpty()) { Erreurs.Add(Nom + TEXT(" : pas construit, et aucune tâche ne le construit")); }
		FString Ou, Quoi;
		if (L.Source.IsEmpty()) { continue; }
		const bool bBoutique = L.Source.Split(TEXT(":"), &Ou, &Quoi) && Ou == TEXT("BOUTIQUE");
		const int32 Ecrit = bBoutique ? Valeur(Boutique, Quoi, TEXT("niveau")) : Valeur(Progression, Quoi, TEXT("valeur"));
		if (Ecrit != L.Niveau) { Erreurs.Add(FString::Printf(TEXT("%s : niveau %d ici, %d dans %s"), *Nom, L.Niveau, Ecrit, *L.Source)); }
		if (bBoutique && (Valeur(Boutique, Quoi, TEXT("pret")) > 0) != L.bPret) { Erreurs.Add(Nom + TEXT(" : « pret » différent de la boutique")); }
	}
}

FHotPointDebutant FHotPointDebutant::Lire()
{
	FHotPointDebutant D;
	FString Nom;
	if (GConfig)
	{
		GConfig->GetInt(SectionDebutant, TEXT("Finies"), D.Finies, GGameUserSettingsIni);
		if (GConfig->GetString(SectionDebutant, TEXT("Erreur"), Nom, GGameUserSettingsIni) && !Nom.IsEmpty()) { D.Erreur = FName(*Nom); }
	}
	return D;
}

void FHotPointDebutant::NoterErreur(FName Quoi)
{
	if (MemoireFermee()) { return; }
	FHotPointDebutant D = Lire();
	if (D.EstDebutant() && D.Erreur != Quoi)
	{
		D.Erreur = Quoi;
		Ecrire(D);
	}
}

void FHotPointDebutant::NoterFinDePartie()
{
	if (MemoireFermee()) { return; }
	FHotPointDebutant D = Lire();
	if (D.EstDebutant())
	{
		++D.Finies;
		Ecrire(D);
	}
}
