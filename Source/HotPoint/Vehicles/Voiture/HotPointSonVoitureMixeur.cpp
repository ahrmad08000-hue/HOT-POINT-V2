// Le mélangeur du son d'une voiture : voir HotPointSonVoitureMixeur.h

#include "Vehicles/Voiture/HotPointSonVoitureMixeur.h"
#include "Misc/ScopeLock.h"

namespace HotPointMixeurPrive
{
	const FName Moteur(TEXT("MOTEUR"));
	const FName Echappement(TEXT("ECHAPPEMENT"));
	const FName MoteurLoin(TEXT("MOTEUR_LOIN"));
	const FName EchappementLoin(TEXT("ECHAPPEMENT_LOIN"));

	inline float Db(float Decibels)
	{
		return FMath::Pow(10.f, Decibels / 20.f);
	}

	inline float Lisser(float Valeur, float Cible, float Dt, float TempsS)
	{
		return TempsS <= 0.f ? Cible : Valeur + (Cible - Valeur) * (1.f - FMath::Exp(-Dt / TempsS));
	}
}

FHotPointMixeurSonVoiture::FHotPointMixeurSonVoiture(float InTauxSortie, FHotPointBanqueSonPtr InVoiture, FHotPointBanqueSonPtr InCommun,
	const FHotPointReglagesSonVoiture& Reglages, const FHotPointLigneSonVoiture& InLigne, uint32 GraineFixe)
	: TauxSortie(FMath::Max(InTauxSortie, 8000.f))
	, Voiture(InVoiture)
	, Commun(InCommun)
	, R(Reglages)
	, Ligne(InLigne)
{
	const int32 NV = Voiture.IsValid() ? Voiture->Segments.Num() : 0;
	const int32 NC = Commun.IsValid() ? Commun->Segments.Num() : 0;
	Voix.SetNum(NV + NC);
	Actives.Reserve(64);
	// une graine propre à la voiture : deux voitures du même modèle ne jouent pas les mêmes variantes au même moment
	// (hors du jeu : une graine fixe, pour que les essais soient reproductibles)
	Graine = GraineFixe != 0 ? GraineFixe : (Graine ^ GetTypeHash(Ligne.Nom) ^ static_cast<uint32>(reinterpret_cast<UPTRINT>(this)));
}

void FHotPointMixeurSonVoiture::DefinirEtat(const FHotPointEtatSonVoiture& Etat)
{
	FScopeLock Garde(&VerrouEtat);
	EtatPartage = Etat;
}

void FHotPointMixeurSonVoiture::Pousser(const FHotPointEvenementSon& Evenement)
{
	Evenements.Enqueue(Evenement);
}

const FHotPointSegmentSon* FHotPointMixeurSonVoiture::Segment(int32 Index) const
{
	const int32 NV = Voiture.IsValid() ? Voiture->Segments.Num() : 0;
	if (Index < NV)
	{
		return &Voiture->Segments[Index];
	}
	return Commun.IsValid() && Commun->Segments.IsValidIndex(Index - NV) ? &Commun->Segments[Index - NV] : nullptr;
}

FHotPointMixeurSonVoiture::FJeu FHotPointMixeurSonVoiture::Jeu(const FHotPointBanqueSon* B, FName Genre, uint8 ChargeVoulue, int32 Base) const
{
	FJeu J;
	J.Banque = B;
	J.Base = Base;
	if (!B)
	{
		return J;
	}
	TArray<TPair<float, int32>> Tries;
	float Min = TNumericLimits<float>::Max();
	for (const int32 I : B->Genre(Genre))
	{
		const FHotPointSegmentSon& S = B->Segments[I];
		if ((S.Charge == ChargeVoulue || S.Charge == 2) && S.Regime > 0.f)
		{
			Tries.Emplace(S.Regime, I);
			Min = FMath::Min(Min, S.Regime);
		}
	}
	// le ralenti enregistré, placé au ralenti de la voiture s'il est sous la première boucle
	for (const int32 I : B->Genre(Genre))
	{
		const FHotPointSegmentSon& S = B->Segments[I];
		if ((S.Charge == ChargeVoulue || S.Charge == 2) && S.Regime < 0.f && E.Ralenti < Min - 50.f)
		{
			Tries.Emplace(E.Ralenti, I);
			J.bRalenti = true;
			break;
		}
	}
	Tries.Sort([](const TPair<float, int32>& A, const TPair<float, int32>& Bp) { return A.Key < Bp.Key; });
	for (const TPair<float, int32>& T : Tries)
	{
		J.Regimes.Add(T.Key);
		J.Indices.Add(T.Value);
	}
	return J;
}

void FHotPointMixeurSonVoiture::PreparerJeux()
{
	RalentiJeux = E.Ralenti;
	const FHotPointBanqueSon* B = Voiture.Get();
	using namespace HotPointMixeurPrive;
	{
		const FJeu On = Jeu(B, Moteur, 1, 0), Off = Jeu(B, Moteur, 0, 0);
		MoteurOn = Combler(On, Off);
		MoteurOff = Combler(Off, On);
	}
	{
		const FJeu On = Jeu(B, Echappement, 1, 0), Off = Jeu(B, Echappement, 0, 0);
		EchapOn = Combler(On, Off);
		EchapOff = Combler(Off, On);
	}
	MoteurLoinOn = Jeu(B, MoteurLoin, 1, 0);
	MoteurLoinOff = Jeu(B, MoteurLoin, 0, 0);
	EchapLoinOn = Jeu(B, EchappementLoin, 1, 0);
	EchapLoinOff = Jeu(B, EchappementLoin, 0, 0);
}

FHotPointMixeurSonVoiture::FJeu FHotPointMixeurSonVoiture::Combler(const FJeu& J, const FJeu& Autre)
{
	FJeu Sortie = J;
	TArray<TPair<float, int32>> Ajouts;
	for (int32 K = 0; K + 1 < J.Regimes.Num(); ++K)
	{
		const float A = J.Regimes[K], B = J.Regimes[K + 1];
		if (B / FMath::Max(A, 1.f) <= 1.5f)
		{
			continue;
		}
		for (int32 I = Autre.bRalenti ? 1 : 0; I < Autre.Regimes.Num(); ++I)
		{
			const float R = Autre.Regimes[I];
			if (R > A * 1.12f && R < B / 1.12f && !Sortie.Indices.Contains(Autre.Indices[I]))
			{
				Ajouts.Emplace(R, Autre.Indices[I]);
			}
		}
	}
	if (Ajouts.Num() == 0)
	{
		return Sortie;
	}
	TArray<TPair<float, int32>> Tous;
	for (int32 I = 0; I < Sortie.Regimes.Num(); ++I)
	{
		Tous.Emplace(Sortie.Regimes[I], Sortie.Indices[I]);
	}
	Tous.Append(Ajouts);
	// le ralenti reste le premier (son régime est celui de la voiture, sous toutes les boucles)
	Tous.StableSort([](const TPair<float, int32>& X, const TPair<float, int32>& Y) { return X.Key < Y.Key; });
	Sortie.Regimes.Reset();
	Sortie.Indices.Reset();
	for (const TPair<float, int32>& T : Tous)
	{
		Sortie.Regimes.Add(T.Key);
		Sortie.Indices.Add(T.Value);
	}
	return Sortie;
}

void FHotPointMixeurSonVoiture::Viser(int32 Index, float GainLin, float Hauteur, uint8 Groupe)
{
	if (!Voix.IsValidIndex(Index) || GainLin <= 1e-5f)
	{
		return;
	}
	FVoix& V = Voix[Index];
	const FHotPointSegmentSon* S = Segment(Index);
	const int32 TauxSource = Index < (Voiture.IsValid() ? Voiture->Segments.Num() : 0) ? Voiture->Taux : (Commun.IsValid() ? Commun->Taux : 44100);
	if (!S)
	{
		return;
	}
	V.Cible += GainLin;
	V.HauteurCible = FMath::Clamp(Hauteur, 0.35f, 2.6f) * Doppler * TauxSource / TauxSortie;
	V.Groupe = Groupe;
	if (!V.bActive)
	{
		V.bActive = true;
		V.Gain = 0.f;
		V.Hauteur = V.HauteurCible;
		// départ au hasard dans la boucle : deux boucles qui se croisent ne sont pas en phase
		Graine = Graine * 1664525u + 1013904223u;
		V.Position = static_cast<double>((Graine >> 8) % FMath::Max(S->Echantillons.Num(), 1));
		Actives.Add(Index);
	}
}

void FHotPointMixeurSonVoiture::ViserJeu(const FJeu& J, float Regime, float GainLin, uint8 Groupe)
{
	const int32 N = J.Indices.Num();
	if (N == 0 || GainLin <= 1e-5f)
	{
		return;
	}
	// sous la première boucle (pas de ralenti enregistré) : le son s'éteint en dessous de 40 % de son régime
	const float Couverture = FMath::Clamp((Regime - 0.4f * J.Regimes[0]) / (0.25f * J.Regimes[0]), 0.f, 1.f);
	GainLin *= Couverture;
	auto Noter = [this](float Gain, float Hauteur)
	{
		SommeEcart += Gain * FMath::Abs(FMath::Log2(FMath::Max(Hauteur, 1e-3f)));
		SommeGainMoteur += Gain;
	};
	if (Regime <= J.Regimes[0] || N == 1)
	{
		Noter(GainLin, Regime / J.Regimes[0]);
		Viser(J.Base + J.Indices[0], GainLin, Regime / J.Regimes[0], Groupe);
		return;
	}
	if (Regime >= J.Regimes[N - 1])
	{
		Noter(GainLin, Regime / J.Regimes[N - 1]);
		Viser(J.Base + J.Indices[N - 1], GainLin, Regime / J.Regimes[N - 1], Groupe);
		return;
	}
	int32 Bas = 0;
	while (Bas < N - 2 && Regime >= J.Regimes[Bas + 1])
	{
		++Bas;
	}
	// la place entre les deux boucles se compte sur l'échelle des notes (logarithme du régime) : chacune est transposée au plus de la
	// moitié de l'intervalle qui les sépare
	const float T = FMath::Clamp(FMath::Loge(Regime / J.Regimes[Bas]) / FMath::Max(FMath::Loge(J.Regimes[Bas + 1] / J.Regimes[Bas]), 1e-4f), 0.f, 1.f);
	// fondu à puissance égale entre les deux boucles voisines, chacune transposée au régime exact
	Noter(GainLin * FMath::Cos(T * HALF_PI), Regime / J.Regimes[Bas]);
	Noter(GainLin * FMath::Sin(T * HALF_PI), Regime / J.Regimes[Bas + 1]);
	Viser(J.Base + J.Indices[Bas], GainLin * FMath::Cos(T * HALF_PI), Regime / J.Regimes[Bas], Groupe);
	Viser(J.Base + J.Indices[Bas + 1], GainLin * FMath::Sin(T * HALF_PI), Regime / J.Regimes[Bas + 1], Groupe);
}

void FHotPointMixeurSonVoiture::ViserBoucle(const FHotPointBanqueSon* B, int32 Base, FName Genre, float GainLin, float Hauteur, uint8 Groupe, int32 Variante)
{
	if (!B || GainLin <= 1e-5f)
	{
		return;
	}
	const TArray<int32>& T = B->Genre(Genre);
	if (T.Num() > 0)
	{
		Viser(Base + T[FMath::Abs(Variante) % T.Num()], GainLin, Hauteur, Groupe);
	}
}

void FHotPointMixeurSonVoiture::Lancer(const FHotPointEvenementSon& Ev)
{
	if (Ev.bDemarrage)
	{
		DemarrageS = TempsS;
		CalageS = -1.0;
	}
	if (Ev.bCalage)
	{
		CalageS = TempsS;
	}
	if (Ev.CoupureS > 0.f)
	{
		CoupureFinS = TempsS + Ev.CoupureS;
	}
	if (Ev.Genre.IsNone())
	{
		return;
	}
	const FHotPointBanqueSon* B = Ev.Banque == 0 ? Voiture.Get() : Commun.Get();
	if (!B)
	{
		return;
	}
	const int32 I = B->Hasard(Ev.Genre, Graine, Ev.Force);
	if (I == INDEX_NONE || Ponctuels.Num() >= 12)
	{
		return;
	}
	FPonctuel& P = Ponctuels.AddDefaulted_GetRef();
	P.Segment = &B->Segments[I];
	P.Gain = HotPointMixeurPrive::Db(Ev.GainDb);
	P.Hauteur = Ev.Hauteur * static_cast<float>(B->Taux) / TauxSortie;
	P.RetardS = Ev.RetardS;
}

float FHotPointMixeurSonVoiture::Lire(const FHotPointSegmentSon& S, double Position)
{
	// interpolation d'Hermite à 4 points (boucle : les indices font le tour)
	const int32 N = S.Echantillons.Num();
	const int32 I = static_cast<int32>(Position);
	const float F = static_cast<float>(Position - I);
	const int16* D = S.Echantillons.GetData();
	const float X0 = D[(I - 1 + N) % N] * (1.f / 32768.f);
	const float X1 = D[I % N] * (1.f / 32768.f);
	const float X2 = D[(I + 1) % N] * (1.f / 32768.f);
	const float X3 = D[(I + 2) % N] * (1.f / 32768.f);
	const float C1 = 0.5f * (X2 - X0);
	const float C2 = X0 - 2.5f * X1 + 2.f * X2 - 0.5f * X3;
	const float C3 = 0.5f * (X3 - X0) + 1.5f * (X1 - X2);
	return ((C3 * F + C2) * F + C1) * F + X1;
}

float FHotPointMixeurSonVoiture::Rendre(float* Sortie, int32 NumSamples)
{
	using namespace HotPointMixeurPrive;
	{
		FScopeLock Garde(&VerrouEtat);
		E = EtatPartage;
	}
	const float Dt = NumSamples / TauxSortie;
	FHotPointEvenementSon Ev;
	while (Evenements.Dequeue(Ev))
	{
		Lancer(Ev);
	}
	if (E.Ralenti != RalentiJeux)
	{
		PreparerJeux();
	}

	const FHotPointBanqueSon* BV = Voiture.Get();
	const FHotPointBanqueSon* BC = Commun.Get();
	const int32 BaseCommun = BV ? BV->Segments.Num() : 0;

	// ---- état lissé : charge, effet de passage, allumage, démarrage et calage
	Charge = Lisser(Charge, FMath::Clamp(E.Charge, 0.f, 1.f), Dt, R.LissageChargeS);
	Doppler = Lisser(Doppler, FMath::Clamp(E.Doppler, 1.f / R.DopplerMax, R.DopplerMax), Dt, 0.08f);
	float Regime = FMath::Max(E.Regime, 100.f);
	float ChargeMoteur = Charge;
	float Toux = FMath::Clamp(E.Toux, 0.f, 1.f);
	bool bAllume = E.bMoteur;
	if (DemarrageS >= 0.0)
	{
		// démarrage : le moteur prend, un coup de gaz (1,9 fois le ralenti en 0,18 s), puis retombe au ralenti en 0,9 s
		const float T = static_cast<float>(TempsS - DemarrageS);
		const float Env = T < 0.18f ? T / 0.18f : FMath::Max(0.f, 1.f - (T - 0.18f) / 0.72f);
		Regime = FMath::Max(Regime, E.Ralenti * (1.f + 0.9f * Env));
		ChargeMoteur = FMath::Max(ChargeMoteur, 0.8f * Env);
		if (T > 1.f)
		{
			DemarrageS = -1.0;
		}
	}
	if (CalageS >= 0.0)
	{
		// calage (moteur cassé) : il tousse en perdant ses tours, puis s'arrête
		const float T = static_cast<float>(TempsS - CalageS) / FMath::Max(R.CalageS, 0.1f);
		Toux = 1.f;
		Regime = FMath::Max(E.Ralenti * (1.1f - 0.6f * T), 200.f);
		bAllume = T < 1.f;
		if (T > 1.5f)
		{
			CalageS = -1.0;
		}
	}
	Allumage = Lisser(Allumage, bAllume ? 1.f : 0.f, Dt, bAllume ? 0.12f : 0.35f);

	for (const int32 I : Actives)
	{
		Voix[I].Cible = 0.f;
	}
	SommeEcart = 0.0;
	SommeGainMoteur = 0.0;

	// ---- moteur et échappement
	const float Ralenti = FMath::Max(E.Ralenti, 300.f);
	const float Limite = FMath::Max(E.Limite, Ralenti + 1000.f);
	const float Part = FMath::Clamp((Regime - Ralenti) / (Limite - Ralenti), 0.f, 1.f);
	const float GOn = Db(R.NiveauRalentiDb * (1.f - Part));
	const float GOff = Db(R.NiveauRalentiDb * (1.f - Part) + R.PiedLeveRalentiDb * (1.f - Part) + R.PiedLeveLimiteDb * Part);
	const float WOn = FMath::Sqrt(ChargeMoteur);
	const float WOff = FMath::Sqrt(1.f - ChargeMoteur);
	const float Commune = Allumage * Db(Ligne.GainDb + E.VolumeDb + R.VolumeDb);
	const float Interieur = FMath::Clamp(E.Interieur, 0.f, 1.f);
	const float Arriere = FMath::Clamp(E.Arriere, 0.f, 1.f);
	const float GMoteur = Commune * Db(R.MoteurGainDb + Ligne.MoteurGainDb + R.MoteurInterieurDb * Interieur - 3.f * Arriere * (1.f - Interieur));
	const float GEchap = Commune * Db(R.EchappementGainDb + Ligne.EchappementGainDb + R.EchappementInterieurDb * Interieur
		- 3.f * (1.f - Arriere) * (1.f - Interieur));
	const float Detail = FMath::Clamp(E.Detail, 0.f, 1.f);

	auto Couche = [&](const FJeu& On, const FJeu& Off, float Gain)
	{
		if (Gain <= 1e-5f || (On.Enregistrees() <= 0 && Off.Enregistrees() <= 0))
		{
			return;
		}
		// un jeu qui n'a que le ralenti (aucune boucle enregistrée à un régime) compte comme vide
		const FJeu& JOn = On.Enregistrees() <= 0 ? Off : On;
		if (Off.Enregistrees() <= 0)
		{
			// pied levé non enregistré : la boucle pied au plancher, au niveau du pied levé
			ViserJeu(JOn, Regime, Gain * (WOn * GOn + WOff * GOff), 0);
			return;
		}
		ViserJeu(JOn, Regime, Gain * WOn * GOn, 0);
		// sous la première boucle pied levé enregistrée : on passe peu à peu à celles pied au plancher
		const float K = FMath::Clamp((Off.RegimeMin() - Regime) / (0.35f * Off.RegimeMin()), 0.f, 1.f);
		ViserJeu(Off, Regime, Gain * WOff * GOff * (1.f - K), 0);
		if (K > 0.f)
		{
			ViserJeu(JOn, Regime, Gain * WOff * GOff * K, 0);
		}
	};
	const bool bLoinMoteur = !MoteurLoinOn.Vide() || !MoteurLoinOff.Vide();
	const bool bLoinEchap = !EchapLoinOn.Vide() || !EchapLoinOff.Vide();
	const float WProche = FMath::Sin(Detail * HALF_PI);
	const float WLoin = FMath::Cos(Detail * HALF_PI);
	Couche(MoteurOn, MoteurOff, GMoteur * (bLoinMoteur ? WProche : 1.f));
	Couche(EchapOn, EchapOff, GEchap * (bLoinEchap ? WProche : 1.f));
	if (bLoinMoteur)
	{
		Couche(MoteurLoinOn, MoteurLoinOff, GMoteur * WLoin);
	}
	if (bLoinEchap)
	{
		Couche(EchapLoinOn, EchapLoinOff, GEchap * WLoin);
	}

	EcartTransposition = SommeGainMoteur > 1e-6 ? static_cast<float>(SommeEcart / SommeGainMoteur) : 0.f;

	// ---- turbo, compresseur, limiteur, mécanique (au loin : seulement le moteur et l'échappement)
	if (BV && Detail > 0.02f)
	{
		const float Boost = FMath::Clamp(E.Boost, 0.f, 1.f);
		ViserBoucle(BV, 0, TEXT("TURBO"), Commune * Detail * Db(R.TurboGainDb) * FMath::Pow(Boost, 1.5f) * (0.35f + 0.65f * ChargeMoteur),
			0.55f + 0.75f * Boost, 1);
		for (const int32 I : BV->Genre(TEXT("COMPRESSEUR")))
		{
			const float W = BV->Segments[I].Charge == 1 ? WOn : WOff;
			Viser(I, Commune * Detail * Db(R.CompresseurGainDb) * (0.2f + 0.8f * Part) * W, 0.5f + 1.1f * Part, 0);
		}
		if (E.bLimiteur)
		{
			ViserBoucle(BV, 0, TEXT("LIMITEUR"), Commune * Detail * Db(R.LimiteurGainDb), 1.f, 1);
		}
	}
	if (BC && Detail > 0.02f)
	{
		ViserBoucle(BC, BaseCommun, TEXT("MECANIQUE"), Commune * Detail * Db(R.MecaniqueGainDb + 10.f * Interieur) * (0.3f + 0.7f * Part),
			0.6f + 0.8f * Part, 0);

		// ---- pneus : roulement selon le sol (sec, mouillé, terre, herbe, gravier), glisse, freins ; vent ; pluie ; nitro
		const float V = FMath::Abs(E.VitesseKmh);
		const float Roule = FMath::Clamp(V / FMath::Max(R.RoulementPleinKmh, 1.f), 0.f, 1.4f);
		const float GRoule = Detail * Db(R.RoulementGainDb) * FMath::Pow(Roule, 0.8f);
		const float HRoule = 0.75f + 0.5f * FMath::Min(Roule, 1.2f);
		const float Mouille = FMath::Clamp(E.Mouille, 0.f, 1.f);
		const uint8 Graine8 = static_cast<uint8>(GetTypeHash(Ligne.Nom));
		if (E.Sol == 0)
		{
			ViserBoucle(BC, BaseCommun, TEXT("ROULEMENT_SEC"), GRoule * (1.f - Mouille), HRoule, 1);
			ViserBoucle(BC, BaseCommun, TEXT("ROULEMENT_MOUILLE"), GRoule * Mouille * (1.f - Roule * 0.5f), HRoule, 1);
			ViserBoucle(BC, BaseCommun, TEXT("ROULEMENT_MOUILLE_FORT"), GRoule * Mouille * Roule * 0.7f, HRoule, 1, Graine8);
		}
		else if (E.Sol == 1)
		{
			ViserBoucle(BC, BaseCommun, Mouille > 0.5f ? FName(TEXT("TERRE_MOUILLEE")) : FName(TEXT("ROULEMENT_TERRE")), GRoule * 1.4f, HRoule, 1, Graine8);
		}
		else if (E.Sol == 2)
		{
			ViserBoucle(BC, BaseCommun, Roule > 0.6f ? FName(TEXT("ROULEMENT_HERBE_VITE")) : FName(TEXT("ROULEMENT_HERBE")), GRoule * 1.3f, HRoule, 1, Graine8);
		}
		else
		{
			ViserBoucle(BC, BaseCommun, Roule > 0.8f ? FName(TEXT("ROULEMENT_GRAVIER_VITE")) : FName(TEXT("ROULEMENT_GRAVIER")), GRoule * 1.6f, HRoule, 1, Graine8);
		}
		const float Lat = FMath::Clamp(E.GlisseLat, 0.f, 1.f);
		const float Long = FMath::Clamp(E.GlisseLong, 0.f, 1.f);
		const float GGlisse = Detail * Db(R.GlisseGainDb);
		if (E.Sol == 0)
		{
			ViserBoucle(BC, BaseCommun, TEXT("GLISSE_DERIVE"), GGlisse * FMath::Pow(Lat, 1.2f) * (1.f - Mouille), 0.92f + 0.16f * Lat, 1);
			ViserBoucle(BC, BaseCommun, TEXT("GLISSE_LAT"), GGlisse * 0.6f * FMath::Pow(Lat, 1.5f) * (1.f - Mouille), 0.9f + 0.2f * Lat, 1, Graine8);
			ViserBoucle(BC, BaseCommun, TEXT("GLISSE_LONG"), GGlisse * FMath::Pow(Long, 1.2f) * (1.f - Mouille), 0.9f + 0.2f * Long, 1);
			ViserBoucle(BC, BaseCommun, TEXT("GLISSE_MOUILLE"), GGlisse * 0.8f * FMath::Max(Lat, Long) * Mouille, 0.95f + 0.1f * Lat, 1, Graine8);
		}
		else
		{
			ViserBoucle(BC, BaseCommun, TEXT("GLISSE_HERBE_LAT"), GGlisse * 0.8f * Lat, 1.f, 1, Graine8);
			ViserBoucle(BC, BaseCommun, TEXT("GLISSE_HERBE_LONG"), GGlisse * 0.8f * Long, 1.f, 1, Graine8);
		}
		ViserBoucle(BC, BaseCommun, TEXT("FREIN"), Detail * Db(R.FreinGainDb) * FMath::Clamp(E.Freinage, 0.f, 1.f), 1.f, 1, Graine8);
		const float Vent = FMath::Clamp(V / FMath::Max(R.VentPleinKmh, 1.f), 0.f, 1.5f);
		ViserBoucle(BC, BaseCommun, TEXT("VENT"), Detail * Db(R.VentGainDb) * Vent * Vent, 0.8f + 0.4f * FMath::Min(Vent, 1.f), 1);
		const float Pluie = FMath::Clamp(E.Pluie, 0.f, 1.f);
		const float Forte = FMath::Clamp((Pluie - 0.4f) / 0.6f, 0.f, 1.f);
		const float GPluie = Db(R.PluieGainDb) * Pluie * (0.5f + 0.5f * Interieur);
		ViserBoucle(BC, BaseCommun, TEXT("PLUIE_FAIBLE"), GPluie * (1.f - Forte), 1.f, 1);
		ViserBoucle(BC, BaseCommun, TEXT("PLUIE_FORTE"), GPluie * Forte, 1.f, 1);
		if (E.bNitro)
		{
			ViserBoucle(BC, BaseCommun, TEXT("NITRO_BOUCLE"), Commune * Db(R.NitroGainDb), 1.f, 1);
			ViserBoucle(BC, BaseCommun, TEXT("FLAMME"), Commune * Db(R.FlammeGainDb), 1.f, 1);
		}
	}

	// ---- pets d'échappement et crépitements à la décélération (fenêtre ouverte par le fil du jeu)
	if (E.bPets && E.bMoteur && Detail > 0.02f)
	{
		while (TempsS >= ProchainPet)
		{
			Graine = Graine * 1664525u + 1013904223u;
			const float U = ((Graine >> 8) & 0xFFFF) / 65535.f;
			Graine = Graine * 1664525u + 1013904223u;
			const float U2 = ((Graine >> 8) & 0xFFFF) / 65535.f;
			ProchainPet = TempsS - FMath::Loge(FMath::Max(U, 1e-3f)) / FMath::Max(R.PetsParS, 0.1f);
			FHotPointEvenementSon Pet;
			if (U2 < Ligne.PetsChance)
			{
				Pet.Banque = BV && BV->A(TEXT("PET")) && U2 < Ligne.PetsChance * 0.5f ? 0 : 1;
				Pet.Genre = Pet.Banque == 0 ? FName(TEXT("PET")) : FName(TEXT("PET_COMMUN"));
				Pet.GainDb = R.PetGainDb + 20.f * FMath::LogX(10.f, FMath::Max(Commune, 1e-4f)) - 6.f * U;
				Pet.Hauteur = 0.9f + 0.2f * U2 / FMath::Max(Ligne.PetsChance, 0.01f);
				Lancer(Pet);
			}
			else if (BV && BV->A(TEXT("CREPITEMENT")))
			{
				Pet.Banque = 0;
				Pet.Genre = TEXT("CREPITEMENT");
				Pet.GainDb = R.CrepitementGainDb + 20.f * FMath::LogX(10.f, FMath::Max(Commune, 1e-4f));
				Pet.Hauteur = 0.95f + 0.1f * U;
				Lancer(Pet);
			}
		}
	}
	else
	{
		ProchainPet = TempsS + 0.08;
	}

	// ---- les voix : fin des voix éteintes
	for (int32 K = Actives.Num() - 1; K >= 0; --K)
	{
		FVoix& Vx = Voix[Actives[K]];
		if (Vx.Cible <= 1e-5f && Vx.Gain <= 1e-4f)
		{
			Vx.bActive = false;
			Vx.Gain = 0.f;
			Actives.RemoveAtSwap(K, EAllowShrinking::No);
		}
	}
	VoixActives = Actives.Num() + Ponctuels.Num();

	// ---- calcul des échantillons
	FMemory::Memzero(Sortie, sizeof(float) * NumSamples);
	TArray<float, TInlineAllocator<1024>> TamponMoteur;
	TamponMoteur.SetNumZeroed(NumSamples);
	const float Pas = 1.f / FMath::Max(NumSamples, 1);
	for (const int32 I : Actives)
	{
		FVoix& Vx = Voix[I];
		const FHotPointSegmentSon* S = Segment(I);
		const int32 N = S ? S->Echantillons.Num() : 0;
		if (N < 4)
		{
			continue;
		}
		const float G0 = Vx.Gain, G1 = Vx.Cible;
		const float H0 = Vx.Hauteur, H1 = Vx.HauteurCible;
		float* Dest = Vx.Groupe == 0 ? TamponMoteur.GetData() : Sortie;
		double Pos = Vx.Position;
		for (int32 J = 0; J < NumSamples; ++J)
		{
			const float T = (J + 1) * Pas;
			Dest[J] += (G0 + (G1 - G0) * T) * Lire(*S, Pos);
			Pos += H0 + (H1 - H0) * T;
			if (Pos >= N)
			{
				Pos = FMath::Fmod(Pos, static_cast<double>(N));
			}
		}
		Vx.Position = Pos;
		Vx.Gain = G1;
		Vx.Hauteur = H1;
	}

	// ---- le moteur : coupé par le limiteur (à-coups), la toux (moteur abîmé, calage) et le passage de rapport
	const float KPorte = 1.f - FMath::Exp(-1.f / (0.004f * TauxSortie));
	for (int32 J = 0; J < NumSamples; ++J)
	{
		const double T = TempsS + J / TauxSortie;
		float Vise = 1.f;
		if (E.bLimiteur)
		{
			PhaseLimiteur += R.LimiteurCoupuresHz / TauxSortie;
			PhaseLimiteur -= FMath::FloorToDouble(PhaseLimiteur);
			Vise = PhaseLimiteur < 0.45 ? 1.f - R.LimiteurProfondeur : 1.f;
		}
		if (Toux > 0.f)
		{
			if (T >= ToucheToux)
			{
				Graine = Graine * 1664525u + 1013904223u;
				const float U = FMath::Max(((Graine >> 8) & 0xFFFF) / 65535.f, 1e-3f);
				const double Duree = 0.06 + 0.08 * U;
				FinToux = T + Duree;
				ToucheToux = T + Duree - FMath::Loge(U) / FMath::Max(R.TouxParS * Toux, 0.1f);
			}
			if (T < FinToux)
			{
				Vise = FMath::Min(Vise, 0.15f);
			}
		}
		if (T < CoupureFinS)
		{
			Vise = FMath::Min(Vise, 0.35f);
		}
		Coupure += (Vise - Coupure) * KPorte;
		Sortie[J] += TamponMoteur[J] * Coupure;
	}

	// ---- marche arrière : le sifflement des pignons droits (aucun enregistrement dans le pack : une note qui suit la vitesse)
	if (E.bMarcheArriere && E.bMoteur && Detail > 0.02f)
	{
		const float V = FMath::Abs(E.VitesseKmh);
		const float F = FMath::Clamp(320.f + 42.f * V, 300.f, 1700.f) * Doppler;
		const float G = Commune * Db(R.MarcheArriereGainDb) * FMath::Clamp(V / 8.f, 0.f, 1.f) * (0.4f + 0.6f * ChargeMoteur);
		for (int32 J = 0; J < NumSamples; ++J)
		{
			PhaseRecul += F / TauxSortie;
			PhaseRecul -= FMath::FloorToDouble(PhaseRecul);
			Sortie[J] += G * (FMath::Sin(2.0 * PI * PhaseRecul) + 0.3f * FMath::Sin(4.0 * PI * PhaseRecul));
		}
	}

	// ---- les sons ponctuels
	for (int32 K = Ponctuels.Num() - 1; K >= 0; --K)
	{
		FPonctuel& P = Ponctuels[K];
		int32 Debut = 0;
		if (P.RetardS > 0.f)
		{
			const int32 Attente = FMath::CeilToInt(P.RetardS * TauxSortie);
			if (Attente >= NumSamples)
			{
				P.RetardS -= Dt;
				continue;
			}
			Debut = Attente;
			P.RetardS = 0.f;
		}
		const int32 N = P.Segment->Echantillons.Num();
		const float H = P.Hauteur * Doppler;
		double Pos = P.Position;
		const int16* D = P.Segment->Echantillons.GetData();
		for (int32 J = Debut; J < NumSamples && Pos < N - 1; ++J)
		{
			const int32 I = static_cast<int32>(Pos);
			const float F = static_cast<float>(Pos - I);
			Sortie[J] += P.Gain * (D[I] + (D[I + 1] - D[I]) * F) * (1.f / 32768.f);
			Pos += H;
		}
		P.Position = Pos;
		if (Pos >= N - 1)
		{
			Ponctuels.RemoveAtSwap(K, EAllowShrinking::No);
		}
	}

	// ---- dans l'habitacle : le son passe par la caisse (filtre passe-bas) ; jamais saturé
	const float Coupe = FMath::Lerp(20000.f, FMath::Max(R.InterieurPasseBasHz, 200.f), Interieur);
	const float KBas = 1.f - FMath::Exp(-2.f * PI * Coupe / TauxSortie);
	double Energie = 0.0;
	for (int32 J = 0; J < NumSamples; ++J)
	{
		PasseBas += (Sortie[J] - PasseBas) * KBas;
		const float X = Interieur > 0.01f ? PasseBas : Sortie[J];
		const float Y = FMath::Abs(X) < 0.6f ? X : FMath::Sign(X) * (0.6f + 0.35f * FMath::Tanh((FMath::Abs(X) - 0.6f) / 0.35f));
		Sortie[J] = Y;
		Energie += Y * Y;
	}
	TempsS += Dt;
	return static_cast<float>(FMath::Sqrt(Energie / FMath::Max(NumSamples, 1)));
}
