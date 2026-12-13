// Les banques de sons des voitures et leurs réglages : voir HotPointSonVoitureBanque.h

#include "Vehicles/Voiture/HotPointSonVoitureBanque.h"
#include "Async/Async.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/ScopeLock.h"
#include "Serialization/Csv/CsvParser.h"
#include "HotPoint.h"

// ============================================================================================================
// Une banque
// ============================================================================================================

namespace HotPointBanquePrive
{
	/** Lecteur d'octets petit-boutiste qui s'arrête au premier dépassement */
	struct FLecteur
	{
		const TArray<uint8>& D;
		int64 P = 0;
		bool bErreur = false;

		bool Peut(int64 N) { if (P + N > D.Num()) { bErreur = true; } return !bErreur; }
		uint8 U8() { if (!Peut(1)) { return 0; } return D[P++]; }
		uint16 U16() { if (!Peut(2)) { return 0; } const uint16 V = D[P] | (D[P + 1] << 8); P += 2; return V; }
		uint32 U32() { if (!Peut(4)) { return 0; } const uint32 V = D[P] | (D[P + 1] << 8) | (D[P + 2] << 16) | (uint32(D[P + 3]) << 24); P += 4; return V; }
		float F32() { const uint32 V = U32(); float F; FMemory::Memcpy(&F, &V, 4); return F; }
		FString Texte()
		{
			const uint16 N = U16();
			if (!Peut(N)) { return FString(); }
			const FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(D.GetData() + P), N);
			P += N;
			return FString(Conv.Length(), Conv.Get());
		}
	};

	FCriticalSection& Verrou()
	{
		static FCriticalSection V;
		return V;
	}
	TMap<FString, FHotPointBanqueSonPtr>& Pretes()
	{
		static TMap<FString, FHotPointBanqueSonPtr> M;
		return M;
	}
	TSet<FString>& EnLecture()
	{
		static TSet<FString> S;
		return S;
	}
	/** Banques absentes ou illisibles : on ne les redemande pas */
	TSet<FString>& Absentes()
	{
		static TSet<FString> S;
		return S;
	}

	FHotPointBanqueSonPtr LireFichier(const FString& Nom, FString& Erreur)
	{
		TArray<uint8> Contenu;
		const FString Chemin = FHotPointBanquesSon::Chemin(Nom);
		if (!FFileHelper::LoadFileToArray(Contenu, *Chemin, FILEREAD_Silent))
		{
			Erreur = FString::Printf(TEXT("%s absente (Tools/sons_voitures/construire_banques.py la fait)"), *Chemin);
			return nullptr;
		}
		return FHotPointBanqueSon::Lire(Nom, Contenu, Erreur);
	}
}

TSharedPtr<FHotPointBanqueSon, ESPMode::ThreadSafe> FHotPointBanqueSon::Lire(const FString& NomBanque, const TArray<uint8>& Contenu, FString& Erreur)
{
	HotPointBanquePrive::FLecteur L{ Contenu };
	if (Contenu.Num() < 16 || FMemory::Memcmp(Contenu.GetData(), "HPSB", 4) != 0)
	{
		Erreur = FString::Printf(TEXT("%s : pas une banque de sons"), *NomBanque);
		return nullptr;
	}
	L.P = 4;
	const uint32 Version = L.U32();
	const uint32 TauxLu = L.U32();
	const uint32 Nombre = L.U32();
	if (Version != 1 || TauxLu < 8000 || TauxLu > 192000 || Nombre > 100000)
	{
		Erreur = FString::Printf(TEXT("%s : version %u, %u Hz, %u sons : non reconnue"), *NomBanque, Version, TauxLu, Nombre);
		return nullptr;
	}
	TSharedPtr<FHotPointBanqueSon, ESPMode::ThreadSafe> B = MakeShared<FHotPointBanqueSon, ESPMode::ThreadSafe>();
	B->Nom = NomBanque;
	B->Taux = static_cast<int32>(TauxLu);
	B->Octets = Contenu.Num();
	B->Segments.Reserve(Nombre);
	for (uint32 Index = 0; Index < Nombre && !L.bErreur; ++Index)
	{
		FHotPointSegmentSon S;
		S.Genre = FName(*L.Texte());
		S.Charge = L.U8();
		S.Regime = L.F32();
		S.Nom = L.Texte();
		const uint32 N = L.U32();
		if (!L.Peut(int64(N) * 2))
		{
			break;
		}
		S.Echantillons.SetNumUninitialized(N);
		FMemory::Memcpy(S.Echantillons.GetData(), Contenu.GetData() + L.P, int64(N) * 2);
		L.P += int64(N) * 2;
		if (N > 0)
		{
			B->ParGenre.FindOrAdd(S.Genre).Add(B->Segments.Num());
			B->Segments.Add(MoveTemp(S));
		}
	}
	if (L.bErreur || L.P != Contenu.Num())
	{
		Erreur = FString::Printf(TEXT("%s : banque tronquée ou abîmée"), *NomBanque);
		return nullptr;
	}
	return B;
}

const TArray<int32>& FHotPointBanqueSon::Genre(FName G) const
{
	static const TArray<int32> Vide;
	const TArray<int32>* T = ParGenre.Find(G);
	return T ? *T : Vide;
}

int32 FHotPointBanqueSon::Hasard(FName G, uint32& Graine, int32 Force) const
{
	const TArray<int32>& T = Genre(G);
	if (T.Num() == 0)
	{
		return INDEX_NONE;
	}
	Graine = Graine * 1664525u + 1013904223u;
	if (Force > 0)
	{
		// parmi ceux de cette force (régime = force pour les chocs), sinon le plus proche
		TArray<int32, TInlineAllocator<32>> Memes;
		for (const int32 I : T)
		{
			if (FMath::RoundToInt(Segments[I].Regime) == Force)
			{
				Memes.Add(I);
			}
		}
		if (Memes.Num() > 0)
		{
			return Memes[(Graine >> 8) % Memes.Num()];
		}
	}
	return T[(Graine >> 8) % T.Num()];
}

// ============================================================================================================
// Le cache des banques
// ============================================================================================================

FString FHotPointBanquesSon::Dossier()
{
	return FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Sons/Voitures/Banques"));
}

FString FHotPointBanquesSon::Chemin(const FString& Nom)
{
	return Dossier() / (Nom + TEXT(".hpbank"));
}

bool FHotPointBanquesSon::Existe(const FString& Nom)
{
	return IFileManager::Get().FileExists(*Chemin(Nom));
}

FHotPointBanqueSonPtr FHotPointBanquesSon::Demander(const FString& Nom)
{
	using namespace HotPointBanquePrive;
	if (Nom.IsEmpty())
	{
		return nullptr;
	}
	{
		FScopeLock Garde(&Verrou());
		if (const FHotPointBanqueSonPtr* Trouvee = Pretes().Find(Nom))
		{
			return *Trouvee;
		}
		if (EnLecture().Contains(Nom) || Absentes().Contains(Nom))
		{
			return nullptr;
		}
		EnLecture().Add(Nom);
	}
	Async(EAsyncExecution::ThreadPool, [Nom]()
	{
		FString Erreur;
		const double Debut = FPlatformTime::Seconds();
		FHotPointBanqueSonPtr B = LireFichier(Nom, Erreur);
		FScopeLock Garde(&Verrou());
		EnLecture().Remove(Nom);
		if (B.IsValid())
		{
			Pretes().Add(Nom, B);
			UE_LOG(LogHotPoint, Display, TEXT("Sons des voitures : banque %s lue (%d sons, %.1f Mo, %.0f ms)"), *Nom, B->Segments.Num(),
				B->Octets / 1e6, (FPlatformTime::Seconds() - Debut) * 1000.0);
		}
		else
		{
			Absentes().Add(Nom);
			UE_LOG(LogHotPoint, Warning, TEXT("Sons des voitures : %s ; repli sur le son calculé"), *Erreur);
		}
	});
	return nullptr;
}

FHotPointBanqueSonPtr FHotPointBanquesSon::LireTout(const FString& Nom, FString* Erreur)
{
	using namespace HotPointBanquePrive;
	{
		FScopeLock Garde(&Verrou());
		if (const FHotPointBanqueSonPtr* Trouvee = Pretes().Find(Nom))
		{
			return *Trouvee;
		}
	}
	FString E;
	FHotPointBanqueSonPtr B = LireFichier(Nom, E);
	if (Erreur)
	{
		*Erreur = E;
	}
	if (B.IsValid())
	{
		FScopeLock Garde(&Verrou());
		Pretes().Add(Nom, B);
		Absentes().Remove(Nom);
	}
	return B;
}

void FHotPointBanquesSon::Vider()
{
	using namespace HotPointBanquePrive;
	FScopeLock Garde(&Verrou());
	Pretes().Reset();
	Absentes().Reset();
}

int64 FHotPointBanquesSon::OctetsEnMemoire()
{
	using namespace HotPointBanquePrive;
	FScopeLock Garde(&Verrou());
	int64 Total = 0;
	for (const TPair<FString, FHotPointBanqueSonPtr>& Paire : Pretes())
	{
		Total += Paire.Value.IsValid() ? Paire.Value->Octets : 0;
	}
	return Total;
}

// ============================================================================================================
// Les tables (CSV)
// ============================================================================================================

namespace HotPointTablesSonPrive
{
	struct FEtat
	{
		FHotPointReglagesSonVoiture Reglages;
		TArray<FHotPointLigneSonVoiture> Lignes;
		TArray<FHotPointFamilleChoc> Chocs;
		FDateTime Dates[3];
		double DerniereVerification = -1.0;
		bool bLu = false;
	};

	FEtat& Etat()
	{
		static FEtat E;
		return E;
	}

	/** Les rangs d'un CSV (UTF-8, avec ou sans BOM) ; l'en-tête est le premier */
	bool Rangs(const FString& Chemin, TArray<TArray<FString>>& Sortie)
	{
		FString Texte;
		if (!FFileHelper::LoadFileToString(Texte, *Chemin))
		{
			return false;
		}
		const FCsvParser Lecteur(Texte);
		for (const TArray<const TCHAR*>& Rang : Lecteur.GetRows())
		{
			TArray<FString>& R = Sortie.AddDefaulted_GetRef();
			for (const TCHAR* Case : Rang)
			{
				R.Add(FString(Case).TrimStartAndEnd());
			}
		}
		return Sortie.Num() > 0;
	}

	float Nombre(const FString& Texte, float Defaut)
	{
		return Texte.IsEmpty() ? Defaut : FCString::Atof(*Texte.Replace(TEXT(","), TEXT(".")));
	}

	const TMap<FString, float FHotPointReglagesSonVoiture::*>& Cles()
	{
		using R = FHotPointReglagesSonVoiture;
		static const TMap<FString, float R::*> M = {
			{ TEXT("portee_m"), &R::PorteeM }, { TEXT("detail_proche_m"), &R::DetailProcheM }, { TEXT("detail_loin_m"), &R::DetailLoinM },
			{ TEXT("sirene_portee_m"), &R::SirenePorteeM }, { TEXT("klaxon_portee_m"), &R::KlaxonPorteeM },
			{ TEXT("niveau_ralenti_db"), &R::NiveauRalentiDb }, { TEXT("pied_leve_ralenti_db"), &R::PiedLeveRalentiDb },
			{ TEXT("pied_leve_limite_db"), &R::PiedLeveLimiteDb }, { TEXT("moteur_gain_db"), &R::MoteurGainDb },
			{ TEXT("echappement_gain_db"), &R::EchappementGainDb }, { TEXT("moteur_interieur_db"), &R::MoteurInterieurDb },
			{ TEXT("echappement_interieur_db"), &R::EchappementInterieurDb }, { TEXT("turbo_gain_db"), &R::TurboGainDb },
			{ TEXT("compresseur_gain_db"), &R::CompresseurGainDb }, { TEXT("limiteur_gain_db"), &R::LimiteurGainDb },
			{ TEXT("mecanique_gain_db"), &R::MecaniqueGainDb }, { TEXT("lissage_charge_s"), &R::LissageChargeS },
			{ TEXT("turbo_debut_part"), &R::TurboDebutPart }, { TEXT("turbo_plein_part"), &R::TurboPleinPart },
			{ TEXT("turbo_temps_s"), &R::TurboTempsS }, { TEXT("soupape_charge_min"), &R::SoupapeChargeMin },
			{ TEXT("soupape_boost_min"), &R::SoupapeBoostMin }, { TEXT("soupape_gain_db"), &R::SoupapeGainDb },
			{ TEXT("pets_regime_part"), &R::PetsRegimePart }, { TEXT("pets_duree_s"), &R::PetsDureeS }, { TEXT("pets_par_s"), &R::PetsParS },
			{ TEXT("pet_gain_db"), &R::PetGainDb }, { TEXT("crepitement_gain_db"), &R::CrepitementGainDb },
			{ TEXT("admission_gain_db"), &R::AdmissionGainDb }, { TEXT("rapport_gain_db"), &R::RapportGainDb },
			{ TEXT("rapport_coupure_s"), &R::RapportCoupureS }, { TEXT("limiteur_coupures_hz"), &R::LimiteurCoupuresHz },
			{ TEXT("limiteur_profondeur"), &R::LimiteurProfondeur }, { TEXT("roulement_gain_db"), &R::RoulementGainDb },
			{ TEXT("roulement_plein_kmh"), &R::RoulementPleinKmh }, { TEXT("glisse_gain_db"), &R::GlisseGainDb },
			{ TEXT("vent_gain_db"), &R::VentGainDb }, { TEXT("vent_plein_kmh"), &R::VentPleinKmh }, { TEXT("pluie_gain_db"), &R::PluieGainDb },
			{ TEXT("frein_gain_db"), &R::FreinGainDb }, { TEXT("frein_max_kmh"), &R::FreinMaxKmh }, { TEXT("frein_decel_min"), &R::FreinDecelMin },
			{ TEXT("marche_arriere_gain_db"), &R::MarcheArriereGainDb }, { TEXT("nitro_gain_db"), &R::NitroGainDb },
			{ TEXT("flamme_gain_db"), &R::FlammeGainDb }, { TEXT("porte_gain_db"), &R::PorteGainDb }, { TEXT("choc_gain_db"), &R::ChocGainDb },
			{ TEXT("choc_min_kmh"), &R::ChocMinKmh }, { TEXT("choc_fort_kmh"), &R::ChocFortKmh }, { TEXT("crash_min_kmh"), &R::CrashMinKmh },
			{ TEXT("verre_min_kmh"), &R::VerreMinKmh }, { TEXT("toux_par_s"), &R::TouxParS }, { TEXT("calage_s"), &R::CalageS },
			{ TEXT("doppler_facteur"), &R::DopplerFacteur }, { TEXT("doppler_max"), &R::DopplerMax },
			{ TEXT("interieur_passe_bas_hz"), &R::InterieurPasseBasHz }, { TEXT("volume_db"), &R::VolumeDb },
			{ TEXT("sirene_gain_db"), &R::SireneGainDb }, { TEXT("sirene_ton1_hz"), &R::SireneTon1Hz }, { TEXT("sirene_ton2_hz"), &R::SireneTon2Hz },
			{ TEXT("sirene_cycles_par_min"), &R::SireneCyclesParMin }, { TEXT("yelp_cycles_par_s"), &R::YelpCyclesParS },
			{ TEXT("yelp_bas_hz"), &R::YelpBasHz }, { TEXT("yelp_haut_hz"), &R::YelpHautHz }, { TEXT("klaxon_gain_db"), &R::KlaxonGainDb },
		};
		return M;
	}

	void Lire(FEtat& E)
	{
		E.Reglages = FHotPointReglagesSonVoiture();
		FString Texte;
		if (FFileHelper::LoadFileToString(Texte, *FHotPointTablesSonVoiture::CheminReglages()))
		{
			for (const FString& Inconnue : FHotPointTablesSonVoiture::LireReglages(Texte, E.Reglages))
			{
				UE_LOG(LogHotPoint, Warning, TEXT("Sons des voitures : clé inconnue « %s » dans SonsVoitures_Reglages.csv"), *Inconnue);
			}
		}
		E.Lignes.Reset();
		TArray<TArray<FString>> R;
		if (Rangs(FHotPointTablesSonVoiture::CheminVoitures(), R))
		{
			const TArray<FString>& T = R[0];
			auto Col = [&T](const TCHAR* Nom) { return T.IndexOfByKey(FString(Nom)); };
			const int32 CNom = Col(TEXT("Name")), CBanque = Col(TEXT("banque")), CCamp = Col(TEXT("camp")), CKlaxon = Col(TEXT("klaxon"));
			const int32 CPets = Col(TEXT("pets_chance")), CGain = Col(TEXT("gain_db")), CMoteur = Col(TEXT("moteur_gain_db"));
			const int32 CEchap = Col(TEXT("echappement_gain_db"));
			for (int32 I = 1; I < R.Num(); ++I)
			{
				const TArray<FString>& L = R[I];
				auto Case = [&L](int32 C) { return L.IsValidIndex(C) ? L[C] : FString(); };
				if (Case(CNom).IsEmpty())
				{
					continue;
				}
				FHotPointLigneSonVoiture& S = E.Lignes.AddDefaulted_GetRef();
				S.Nom = FName(*Case(CNom));
				S.Banque = Case(CBanque).IsEmpty() ? FString() : Case(CNom);
				S.Camp = Case(CCamp);
				S.Klaxon = FName(*(Case(CKlaxon).IsEmpty() ? FString(TEXT("A")) : Case(CKlaxon)));
				S.PetsChance = FMath::Clamp(Nombre(Case(CPets), 0.3f), 0.f, 1.f);
				S.GainDb = Nombre(Case(CGain), 0.f);
				S.MoteurGainDb = Nombre(Case(CMoteur), 0.f);
				S.EchappementGainDb = Nombre(Case(CEchap), 0.f);
			}
		}
		E.Chocs.Reset();
		R.Reset();
		if (Rangs(FHotPointTablesSonVoiture::CheminChocs(), R))
		{
			const TArray<FString>& T = R[0];
			const int32 CNom = T.IndexOfByKey(FString(TEXT("Name"))), CGenre = T.IndexOfByKey(FString(TEXT("genre")));
			const int32 CMots = T.IndexOfByKey(FString(TEXT("mots_cles"))), CCasse = T.IndexOfByKey(FString(TEXT("casse")));
			const int32 CGain = T.IndexOfByKey(FString(TEXT("gain_db")));
			for (int32 I = 1; I < R.Num(); ++I)
			{
				const TArray<FString>& L = R[I];
				auto Case = [&L](int32 C) { return L.IsValidIndex(C) ? L[C] : FString(); };
				if (Case(CNom).IsEmpty())
				{
					continue;
				}
				FHotPointFamilleChoc& F = E.Chocs.AddDefaulted_GetRef();
				F.Nom = FName(*Case(CNom));
				F.Genre = FName(*Case(CGenre));
				Case(CMots).ToLower().ParseIntoArray(F.MotsCles, TEXT(";"));
				F.Casse = Case(CCasse);
				F.GainDb = Nombre(Case(CGain), 0.f);
			}
		}
		E.bLu = true;
	}
}

FString FHotPointTablesSonVoiture::CheminVoitures()
{
	return FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Data/SonsVoitures.csv"));
}

FString FHotPointTablesSonVoiture::CheminReglages()
{
	return FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Data/SonsVoitures_Reglages.csv"));
}

FString FHotPointTablesSonVoiture::CheminChocs()
{
	return FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Data/SonsVoitures_Chocs.csv"));
}

TArray<FString> FHotPointTablesSonVoiture::LireReglages(const FString& Texte, FHotPointReglagesSonVoiture& Sortie)
{
	TArray<FString> Inconnues;
	const FCsvParser Lecteur(Texte);
	const FCsvParser::FRows& R = Lecteur.GetRows();
	for (int32 I = 1; I < R.Num(); ++I)
	{
		if (R[I].Num() < 2)
		{
			continue;
		}
		const FString Cle = FString(R[I][0]).TrimStartAndEnd();
		if (Cle.IsEmpty())
		{
			continue;
		}
		if (float FHotPointReglagesSonVoiture::* const* Champ = HotPointTablesSonPrive::Cles().Find(Cle))
		{
			Sortie.*(*Champ) = HotPointTablesSonPrive::Nombre(FString(R[I][1]).TrimStartAndEnd(), Sortie.*(*Champ));
		}
		else
		{
			Inconnues.Add(Cle);
		}
	}
	return Inconnues;
}

void FHotPointTablesSonVoiture::Relire()
{
	using namespace HotPointTablesSonPrive;
	FEtat& E = Etat();
	const double Maintenant = FPlatformTime::Seconds();
	if (E.bLu && (!GIsEditor || Maintenant - E.DerniereVerification < 0.5))
	{
		return;
	}
	E.DerniereVerification = Maintenant;
	const FString Chemins[3] = { CheminVoitures(), CheminReglages(), CheminChocs() };
	bool bChange = !E.bLu;
	for (int32 I = 0; I < 3; ++I)
	{
		const FDateTime D = IFileManager::Get().GetTimeStamp(*Chemins[I]);
		bChange |= D != E.Dates[I];
		E.Dates[I] = D;
	}
	if (bChange)
	{
		Lire(E);
	}
}

const FHotPointReglagesSonVoiture& FHotPointTablesSonVoiture::Reglages()
{
	Relire();
	return HotPointTablesSonPrive::Etat().Reglages;
}

const TArray<FHotPointLigneSonVoiture>& FHotPointTablesSonVoiture::Lignes()
{
	Relire();
	return HotPointTablesSonPrive::Etat().Lignes;
}

const TArray<FHotPointFamilleChoc>& FHotPointTablesSonVoiture::Chocs()
{
	Relire();
	return HotPointTablesSonPrive::Etat().Chocs;
}

const FHotPointLigneSonVoiture* FHotPointTablesSonVoiture::Ligne(const FString& NomVoiture)
{
	const TArray<FHotPointLigneSonVoiture>& T = Lignes();
	const FHotPointLigneSonVoiture* Trouvee = T.FindByPredicate([&NomVoiture](const FHotPointLigneSonVoiture& L) { return L.Nom.ToString() == NomVoiture; });
	if (Trouvee && !Trouvee->Banque.IsEmpty())
	{
		return Trouvee;
	}
	// DEFAUT (et toute ligne sans banque) : la voix de la voiture de départ des bandits
	return T.FindByPredicate([](const FHotPointLigneSonVoiture& L) { return L.Nom == FName(TEXT("Thunderbolt_T40")); });
}
