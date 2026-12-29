// Données et calculs purs des ambiances (S12) : voir HotPointAmbianceDonnees.h.

#include "Ambiance/HotPointAmbianceDonnees.h"

#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace HotPointAmbiance
{
	// ---------------------------------------------------------------- lecture

	/** Découpe une ligne CSV (champs entre guillemets permis, "" = guillemet) */
	static TArray<FString> Champs(const FString& Ligne)
	{
		TArray<FString> Sortie;
		FString Courant;
		bool bGuillemets = false;
		for (int32 i = 0; i < Ligne.Len(); ++i)
		{
			const TCHAR C = Ligne[i];
			if (bGuillemets)
			{
				if (C == TEXT('"'))
				{
					if (i + 1 < Ligne.Len() && Ligne[i + 1] == TEXT('"')) { Courant.AppendChar(C); ++i; }
					else { bGuillemets = false; }
				}
				else { Courant.AppendChar(C); }
			}
			else if (C == TEXT('"')) { bGuillemets = true; }
			else if (C == TEXT(',')) { Sortie.Add(Courant.TrimStartAndEnd()); Courant.Reset(); }
			else { Courant.AppendChar(C); }
		}
		Sortie.Add(Courant.TrimStartAndEnd());
		return Sortie;
	}

	TArray<TMap<FString, FString>> LireCsv(const FString& Texte)
	{
		TArray<TMap<FString, FString>> Sortie;
		TArray<FString> Lignes;
		Texte.ParseIntoArrayLines(Lignes, true);
		if (Lignes.Num() < 2)
		{
			return Sortie;
		}
		FString Tete0 = Lignes[0];
		Tete0.RemoveFromStart(TEXT("\xFEFF"));
		const TArray<FString> Tete = Champs(Tete0);
		for (int32 i = 1; i < Lignes.Num(); ++i)
		{
			if (Lignes[i].StartsWith(TEXT("#")))
			{
				continue;
			}
			const TArray<FString> V = Champs(Lignes[i]);
			if (V.Num() == 0 || V[0].IsEmpty())
			{
				continue;
			}
			TMap<FString, FString>& L = Sortie.AddDefaulted_GetRef();
			for (int32 k = 0; k < Tete.Num(); ++k)
			{
				L.Add(Tete[k], V.IsValidIndex(k) ? V[k] : FString());
			}
		}
		return Sortie;
	}

	static float Nombre(const TMap<FString, FString>& L, const TCHAR* Col, float Defaut)
	{
		const FString* V = L.Find(Col);
		return (V && !V->IsEmpty()) ? FCString::Atof(**V) : Defaut;
	}

	static FString Texte(const TMap<FString, FString>& L, const TCHAR* Col)
	{
		const FString* V = L.Find(Col);
		return V ? *V : FString();
	}

	static TArray<FName> Noms(const FString& Liste)
	{
		TArray<FString> Morceaux;
		Liste.ParseIntoArray(Morceaux, TEXT("|"), true);
		TArray<FName> Sortie;
		for (FString& M : Morceaux)
		{
			M.TrimStartAndEndInline();
			if (!M.IsEmpty() && M != TEXT("*"))
			{
				Sortie.Add(FName(*M.ToUpper()));
			}
		}
		return Sortie;
	}

	TArray<FCouche> LireCouches(const FString& TexteCsv, FString& Erreur)
	{
		TArray<FCouche> Sortie;
		for (const TMap<FString, FString>& L : LireCsv(TexteCsv))
		{
			FCouche C;
			C.Nom = FName(*Texte(L, TEXT("Name")));
			const FString Genre = Texte(L, TEXT("genre")).ToUpper();
			if (Genre == TEXT("LIT")) C.Genre = EGenre::Lit;
			else if (Genre == TEXT("POINT")) C.Genre = EGenre::Point;
			else if (Genre == TEXT("PONCTUEL")) C.Genre = EGenre::Ponctuel;
			else if (Genre == TEXT("TONNERRE")) C.Genre = EGenre::Tonnerre;
			else if (Genre == TEXT("CLOCHE")) C.Genre = EGenre::Cloche;
			else { Erreur += FString::Printf(TEXT("%s : genre inconnu « %s » ; "), *C.Nom.ToString(), *Genre); continue; }
			Texte(L, TEXT("sons")).ParseIntoArray(C.Sons, TEXT("|"), true);
			for (FString& S : C.Sons) { S.TrimStartAndEndInline(); }
			if (C.Sons.Num() == 0)
			{
				Erreur += FString::Printf(TEXT("%s : aucun son ; "), *C.Nom.ToString());
				continue;
			}
			C.VolumeDb = Nombre(L, TEXT("volume_db"), 0.f);
			C.Zones = Noms(Texte(L, TEXT("zones")));
			const FString Heures = Texte(L, TEXT("heures"));
			FString A, B;
			if (Heures.Split(TEXT("-"), &A, &B))
			{
				C.bToujours = false;
				C.HeureDebut = FCString::Atof(*A);
				C.HeureFin = FCString::Atof(*B);
			}
			C.FonduH = Nombre(L, TEXT("fondu_h"), 1.f);
			const TArray<FName> Meteo = Noms(Texte(L, TEXT("meteo")));
			C.Meteo = Meteo.Num() ? Meteo[0] : NAME_None;
			const FString Lieu = Texte(L, TEXT("lieu")).ToUpper();
			C.Lieu = Lieu == TEXT("DEDANS") ? ELieu::Dedans : Lieu == TEXT("PARTOUT") ? ELieu::Partout
				: Lieu == TEXT("COUVERT") ? ELieu::Couvert : ELieu::Dehors;
			C.Usages = Noms(Texte(L, TEXT("usages")));
			FString Source = Texte(L, TEXT("source")).ToUpper(), Type;
			if (Source.Split(TEXT(":"), &A, &Type))
			{
				Source = A;
				C.SourceType = FName(*Type);
			}
			C.Source = Source.IsEmpty() ? NAME_None : FName(*Source);
			C.DistanceMinM = Nombre(L, TEXT("distance_min_m"), 0.f);
			C.DistanceMaxM = FMath::Max(C.DistanceMinM + 1.f, Nombre(L, TEXT("distance_max_m"), 100.f));
			C.IntervalleMinS = FMath::Max(0.5f, Nombre(L, TEXT("intervalle_min_s"), 20.f));
			C.IntervalleMaxS = FMath::Max(C.IntervalleMinS, Nombre(L, TEXT("intervalle_max_s"), 60.f));
			C.HauteurMin = Nombre(L, TEXT("hauteur_min"), 1.f);
			C.HauteurMax = FMath::Max(C.HauteurMin, Nombre(L, TEXT("hauteur_max"), 1.f));
			C.PasseBasHz = Nombre(L, TEXT("passe_bas_hz"), 0.f);
			C.bReaction = Nombre(L, TEXT("reaction"), 0.f) > 0.5f;
			C.MaxSimultanes = FMath::Clamp(static_cast<int32>(Nombre(L, TEXT("max_simultanes"), 1.f)), 1, 8);
			if ((C.Genre == EGenre::Point || C.Genre == EGenre::Cloche) && C.Source.IsNone())
			{
				Erreur += FString::Printf(TEXT("%s : POINT ou CLOCHE sans source ; "), *C.Nom.ToString());
				continue;
			}
			Sortie.Add(MoveTemp(C));
		}
		return Sortie;
	}

	TArray<FEcho> LireEchos(const FString& TexteCsv)
	{
		TArray<FEcho> Sortie;
		for (const TMap<FString, FString>& L : LireCsv(TexteCsv))
		{
			FEcho E;
			E.Nom = FName(*Texte(L, TEXT("Name")).ToUpper());
			E.bAucun = Nombre(L, TEXT("aucun"), 0.f) > 0.5f;
			E.Densite = Nombre(L, TEXT("densite"), 1.f);
			E.Diffusion = Nombre(L, TEXT("diffusion"), 1.f);
			E.Gain = Nombre(L, TEXT("gain"), 0.3162f);
			E.GainAigus = Nombre(L, TEXT("gain_aigus"), 0.8913f);
			E.Declin = Nombre(L, TEXT("declin_s"), 1.49f);
			E.DeclinAigus = Nombre(L, TEXT("declin_aigus"), 0.83f);
			E.Reflexions = Nombre(L, TEXT("reflexions"), 0.05f);
			E.RetardReflexions = Nombre(L, TEXT("retard_reflexions_s"), 0.007f);
			E.Queue = Nombre(L, TEXT("queue"), 1.2589f);
			E.RetardQueue = Nombre(L, TEXT("retard_queue_s"), 0.011f);
			E.AbsorptionAir = Nombre(L, TEXT("absorption_air"), 0.9943f);
			E.Volume = Nombre(L, TEXT("volume"), 0.5f);
			E.FonduS = Nombre(L, TEXT("fondu_s"), 0.8f);
			Sortie.Add(E);
		}
		return Sortie;
	}

	TArray<FInterieur> LireInterieurs(const FString& TexteCsv)
	{
		TArray<FInterieur> Sortie;
		for (const TMap<FString, FString>& L : LireCsv(TexteCsv))
		{
			FInterieur I;
			I.Usage = FName(*Texte(L, TEXT("Name")).ToUpper());
			I.Echo = FName(*Texte(L, TEXT("echo")).ToUpper());
			I.Toit = FName(*Texte(L, TEXT("toit")).ToUpper());
			Sortie.Add(I);
		}
		return Sortie;
	}

	FReglages LireReglages(const FString& TexteCsv)
	{
		FReglages R;
		TMap<FString, FString> V;
		for (const TMap<FString, FString>& L : LireCsv(TexteCsv))
		{
			V.Add(Texte(L, TEXT("Name")), Texte(L, TEXT("valeur")));
		}
		auto F = [&](const TCHAR* Nom, float& Cible) { if (const FString* S = V.Find(Nom)) { Cible = FCString::Atof(**S); } };
		if (const FString* S = V.Find(TEXT("cartes"))) { S->ParseIntoArray(R.Cartes, TEXT("|"), true); }
		if (const FString* S = V.Find(TEXT("dossier_sons"))) { R.DossierSons = *S; }
		F(TEXT("cible_lufs"), R.CibleLufs);
		F(TEXT("volume_general_db"), R.VolumeGeneralDb);
		F(TEXT("fondu_zone_m"), R.FonduZoneM);
		F(TEXT("mise_a_jour_s"), R.MiseAJourS);
		F(TEXT("lissage_s"), R.LissageS);
		F(TEXT("seuil_arret_db"), R.SeuilArretDb);
		F(TEXT("interieur_gain"), R.InterieurGain);
		F(TEXT("interieur_passe_bas_hz"), R.InterieurPasseBasHz);
		F(TEXT("toit_gain"), R.ToitGain);
		F(TEXT("altitude_vent_m"), R.AltitudeVentM);
		F(TEXT("altitude_passe_bas_hz"), R.AltitudePasseBasHz);
		F(TEXT("reaction_rayon_m"), R.ReactionRayonM);
		F(TEXT("reaction_duree_s"), R.ReactionDureeS);
		F(TEXT("reaction_gain"), R.ReactionGain);
		F(TEXT("sondes_s"), R.SondesS);
		F(TEXT("sondes_portee_m"), R.SondesPorteeM);
		F(TEXT("ruelle_largeur_m"), R.RuelleLargeurM);
		F(TEXT("rue_largeur_m"), R.RueLargeurM);
		F(TEXT("couvert_hauteur_m"), R.CouvertHauteurM);
		F(TEXT("echo_tenue_s"), R.EchoTenueS);
		F(TEXT("tonnerre_distance_min_m"), R.TonnerreDistanceMinM);
		F(TEXT("tonnerre_distance_max_m"), R.TonnerreDistanceMaxM);
		F(TEXT("cloche_intervalle_s"), R.ClocheIntervalleS);
		float MaxVoix = static_cast<float>(R.MaxVoix);
		F(TEXT("max_voix"), MaxVoix);
		R.MaxVoix = FMath::Clamp(FMath::RoundToInt(MaxVoix), 4, 32);
		R.MiseAJourS = FMath::Clamp(R.MiseAJourS, 0.02f, 1.f);
		R.SondesS = FMath::Clamp(R.SondesS, 0.05f, 2.f);
		return R;
	}

	void LireSons(const FString& TexteCsv, TMap<FName, FString>& Dossiers, TMap<FName, float>& Sonies)
	{
		for (const TMap<FString, FString>& L : LireCsv(TexteCsv))
		{
			const FName Nom(*Texte(L, TEXT("Name")));
			Dossiers.Add(Nom, Texte(L, TEXT("dossier")));
			const FString S = Texte(L, TEXT("sonie_lufs"));
			if (!S.IsEmpty())
			{
				Sonies.Add(Nom, FCString::Atof(*S));
			}
		}
	}

	static TArray<FVector2D> Polygone(const FString& Texte)
	{
		TArray<FString> Points;
		Texte.ParseIntoArray(Points, TEXT("|"), true);
		TArray<FVector2D> Sortie;
		for (const FString& P : Points)
		{
			FString X, Y;
			if (P.Split(TEXT(":"), &X, &Y))
			{
				Sortie.Add(FVector2D(FCString::Atof(*X), FCString::Atof(*Y)) * 100.f);
			}
		}
		return Sortie;
	}

	static bool Lire(const FString& Chemin, FString& Sortie)
	{
		return FFileHelper::LoadFileToString(Sortie, *Chemin);
	}

	bool LireQuartiers(const FString& Dossier, FCarte& Carte, FString& Erreur)
	{
		Carte.Quartiers.Reset();
		FString T;
		if (!Lire(Dossier / TEXT("Quartiers.csv"), T))
		{
			Erreur = TEXT("Quartiers.csv introuvable");
			return false;
		}
		for (const TMap<FString, FString>& L : LireCsv(T))
		{
			FQuartier Q;
			Q.Nom = FName(*Texte(L, TEXT("Name")));
			Q.Type = FName(*Texte(L, TEXT("type")).ToUpper());
			Q.Poly = Polygone(Texte(L, TEXT("polygone")));
			if (Q.Poly.Num() >= 3)
			{
				for (const FVector2D& P : Q.Poly) { Q.Boite += P; }
				Carte.Quartiers.Add(MoveTemp(Q));
			}
		}
		return true;
	}

	bool LireCarte(const FString& Dossier, FCarte& Carte, FString& Erreur)
	{
		Carte = FCarte();
		if (!LireQuartiers(Dossier, Carte, Erreur)) { return false; }
		FString T;
		if (Lire(Dossier / TEXT("Relief.csv"), T))
		{
			for (const TMap<FString, FString>& L : LireCsv(T))
			{
				if (Texte(L, TEXT("type")).ToUpper() == TEXT("MER"))
				{
					Carte.Mer = Polygone(Texte(L, TEXT("polygone")));
					Carte.ZMer = Nombre(L, TEXT("z_eau_m"), -6.f) * 100.f;
				}
			}
		}
		if (Lire(Dossier / TEXT("Fleuve.csv"), T))
		{
			for (const TMap<FString, FString>& L : LireCsv(T))
			{
				const float Z = Nombre(L, TEXT("z_eau_m"), -6.f) * 100.f;
				for (const FVector2D& P : Polygone(Texte(L, TEXT("points")))) { Carte.Fleuve.Add(FVector(P, Z)); }
				Carte.FleuveDemiLargeur = Nombre(L, TEXT("largeur_eau_m"), 100.f) * 50.f;
			}
		}
		if (Lire(Dossier / TEXT("Graphe_VilleNeuve.json"), T))
		{
			TSharedPtr<FJsonObject> Racine;
			const TSharedRef<TJsonReader<>> Lecteur = TJsonReaderFactory<>::Create(T);
			if (FJsonSerializer::Deserialize(Lecteur, Racine) && Racine.IsValid())
			{
				const TArray<TSharedPtr<FJsonValue>>* Troncons = nullptr;
				if (Racine->TryGetArrayField(TEXT("troncons"), Troncons))
				{
					for (const TSharedPtr<FJsonValue>& V : *Troncons)
					{
						const TSharedPtr<FJsonObject> O = V->AsObject();
						if (!O.IsValid()) continue;
						const FString Type = O->GetStringField(TEXT("type"));
						const FString Niveau = O->GetStringField(TEXT("niveau"));
						const FString Nom = O->GetStringField(TEXT("nom"));
						TArray<FVector> Ligne;
						const TArray<TSharedPtr<FJsonValue>>* Points = nullptr;
						if (O->TryGetArrayField(TEXT("points"), Points))
						{
							for (const TSharedPtr<FJsonValue>& PV : *Points)
							{
								const TArray<TSharedPtr<FJsonValue>>& C = PV->AsArray();
								if (C.Num() >= 3)
								{
									Ligne.Add(FVector(C[0]->AsNumber(), C[1]->AsNumber(), C[2]->AsNumber()) * 100.f);
								}
							}
						}
						if (Ligne.Num() < 2) continue;
						if (Type == TEXT("AUTOROUTE") && Niveau != TEXT("TUNNEL")) { Carte.Autoroutes.Add(MoveTemp(Ligne)); }
						else if (Nom == TEXT("BARRAGE")) { Carte.Barrage = MoveTemp(Ligne); }
					}
				}
			}
		}
		if (Lire(Dossier / TEXT("Batiments_VilleNeuve.csv"), T))
		{
			for (const TMap<FString, FString>& L : LireCsv(T))
			{
				FBatiment B;
				B.Nom = FName(*Texte(L, TEXT("Name")));
				B.Usage = FName(*Texte(L, TEXT("usage")).ToUpper());
				B.Style = FName(*Texte(L, TEXT("style")).ToUpper());
				B.Centre = FVector2D(Nombre(L, TEXT("x_m"), 0.f), Nombre(L, TEXT("y_m"), 0.f)) * 100.f;
				const float Lacet = FMath::DegreesToRadians(Nombre(L, TEXT("lacet_deg"), 0.f));
				B.Axe = FVector2D(FMath::Cos(Lacet), FMath::Sin(Lacet));
				B.DemiProfondeur = Nombre(L, TEXT("profondeur_m"), 10.f) * 50.f;
				B.DemiLongueur = Nombre(L, TEXT("longueur_m"), 10.f) * 50.f;
				B.ZBas = Nombre(L, TEXT("z_m"), 0.f) * 100.f;
				B.ZHaut = B.ZBas + Nombre(L, TEXT("hauteur_m"), 10.f) * 100.f;
				B.Niveaux = FMath::Max(1, static_cast<int32>(Nombre(L, TEXT("niveaux"), 1.f)));
				Carte.Batiments.Add(B);
			}
		}
		if (Lire(Dossier / TEXT("Reperes_VilleNeuve.csv"), T))
		{
			for (const TMap<FString, FString>& L : LireCsv(T))
			{
				Carte.Reperes.Add({ FName(*Texte(L, TEXT("type")).ToUpper()),
					FVector(Nombre(L, TEXT("x_m"), 0.f), Nombre(L, TEXT("y_m"), 0.f), Nombre(L, TEXT("z_m"), 0.f)) * 100.f });
			}
		}
		if (Lire(Dossier / TEXT("Marine_VilleNeuve.csv"), T))
		{
			for (const TMap<FString, FString>& L : LireCsv(T))
			{
				Carte.Reperes.Add({ FName(*(TEXT("MARINE_") + Texte(L, TEXT("type")).ToUpper())),
					FVector(Nombre(L, TEXT("x_m"), 0.f), Nombre(L, TEXT("y_m"), 0.f), Nombre(L, TEXT("z_m"), 0.f)) * 100.f });
			}
		}
		Carte.ConstruireGrille();
		if (Carte.Quartiers.Num() == 0)
		{
			Erreur = TEXT("aucun quartier lu");
			return false;
		}
		return true;
	}

	// ---------------------------------------------------------------- carte

	void FCarte::ConstruireGrille()
	{
		Grille.Reset();
		for (int32 i = 0; i < Batiments.Num(); ++i)
		{
			const FBatiment& B = Batiments[i];
			const float R = FMath::Sqrt(FMath::Square(B.DemiProfondeur) + FMath::Square(B.DemiLongueur));
			const int32 X0 = FMath::FloorToInt((B.Centre.X - R) / CaseCm), X1 = FMath::FloorToInt((B.Centre.X + R) / CaseCm);
			const int32 Y0 = FMath::FloorToInt((B.Centre.Y - R) / CaseCm), Y1 = FMath::FloorToInt((B.Centre.Y + R) / CaseCm);
			for (int32 X = X0; X <= X1; ++X)
			{
				for (int32 Y = Y0; Y <= Y1; ++Y)
				{
					Grille.FindOrAdd(FIntPoint(X, Y)).Add(i);
				}
			}
		}
	}

	const FBatiment* FCarte::BatimentA(const FVector& P, bool& bToit) const
	{
		bToit = false;
		const TArray<int32>* Liste = Grille.Find(FIntPoint(FMath::FloorToInt(P.X / CaseCm), FMath::FloorToInt(P.Y / CaseCm)));
		if (!Liste)
		{
			return nullptr;
		}
		for (const int32 i : *Liste)
		{
			const FBatiment& B = Batiments[i];
			const FVector2D D = FVector2D(P) - B.Centre;
			const float Prof = FVector2D::DotProduct(D, B.Axe);
			const float Long = FVector2D::DotProduct(D, FVector2D(-B.Axe.Y, B.Axe.X));
			if (FMath::Abs(Prof) <= B.DemiProfondeur && FMath::Abs(Long) <= B.DemiLongueur && P.Z >= B.ZBas - 100.f
				&& P.Z <= B.ZHaut + 500.f)            // plus haut : en l'air (hélicoptère, saut), ni dedans ni sur le toit
			{
				if (P.Z > B.ZHaut - 50.f)
				{
					bToit = true;      // debout sur le toit : dehors, en hauteur
				}
				return &B;
			}
		}
		return nullptr;
	}

	// ---------------------------------------------------------------- calculs

	float DistanceSignee(const TArray<FVector2D>& Poly, const FVector2D& P)
	{
		float Min2 = TNumericLimits<float>::Max();
		bool bDedans = false;
		const int32 N = Poly.Num();
		for (int32 i = 0, j = N - 1; i < N; j = i++)
		{
			const FVector2D& A = Poly[j];
			const FVector2D& B = Poly[i];
			if (((B.Y > P.Y) != (A.Y > P.Y)) && (P.X < (A.X - B.X) * (P.Y - B.Y) / (A.Y - B.Y) + B.X))
			{
				bDedans = !bDedans;
			}
			const FVector2D AB = B - A;
			const float L2 = AB.SizeSquared();
			const float T = L2 > 0.f ? FMath::Clamp(FVector2D::DotProduct(P - A, AB) / L2, 0.f, 1.f) : 0.f;
			Min2 = FMath::Min(Min2, FVector2D::DistSquared(P, A + T * AB));
		}
		const float D = FMath::Sqrt(Min2);
		return bDedans ? -D : D;
	}

	void PoidsZones(const FCarte& Carte, const FVector2D& P, float FonduCm, TMap<FName, float>& Poids)
	{
		Poids.Reset();
		float Somme = 0.f;
		for (const FQuartier& Q : Carte.Quartiers)
		{
			if (!Q.Boite.ExpandBy(FonduCm).IsInside(P))
			{
				continue;
			}
			const float D = DistanceSignee(Q.Poly, P);
			// fondu de part et d'autre du bord : 1 à FonduCm dedans, 0,5 sur le bord, 0 à FonduCm dehors
			const float W = 1.f - FMath::SmoothStep(-FonduCm, FonduCm, D);   // SmoothStep(A, B, X) : 0 sous A, 1 au-dessus de B
			if (W > 0.f)
			{
				float& Actuel = Poids.FindOrAdd(Q.Type);
				Actuel = FMath::Max(Actuel, W);
			}
		}
		for (const TPair<FName, float>& KV : Poids) { Somme += KV.Value; }
		const float Hors = FMath::Max(0.f, 1.f - Somme);
		if (Hors > 0.f) { Poids.Add(FName(TEXT("HORS")), Hors); }
		// à puissance constante : chaque poids est normalisé, puis passé à la racine (deux fonds se croisent sans creux)
		const float Total = FMath::Max(1.f, Somme + Hors);
		for (TPair<FName, float>& KV : Poids) { KV.Value = FMath::Sqrt(KV.Value / Total); }
	}

	float PoidsHeure(float Heure, float Debut, float Fin, float FonduH)
	{
		if (Fin - Debut >= 24.f)
		{
			return 1.f;
		}
		auto Ecart = [](float A, float B) { return FMath::Fmod(B - A + 48.f, 24.f); };   // de A à B, en avançant sur le cadran
		const float Longueur = Ecart(Debut, Fin);
		const float Depuis = Ecart(Debut, Heure);                 // temps écoulé depuis le début de la fenêtre
		// distance (heures) au bord le plus proche : positive dedans, négative dehors ; 0,5 sur le bord, 1 (ou 0) à FonduH
		const float Bord = Depuis <= Longueur ? FMath::Min(Depuis, Longueur - Depuis)
		                                      : -FMath::Min(Depuis - Longueur, 24.f - Depuis);
		if (FonduH <= 0.f)
		{
			return Bord >= 0.f ? 1.f : 0.f;
		}
		return FMath::Clamp(0.5f + 0.5f * Bord / FonduH, 0.f, 1.f);
	}

	float FacteurMeteo(FName Meteo, const FEtat& E, float AltitudeVentM)
	{
		static const FName Sec(TEXT("SEC")), Pluie(TEXT("PLUIE")), Humide(TEXT("HUMIDE")), Orage(TEXT("ORAGE")),
			Brouillard(TEXT("BROUILLARD")), Vent(TEXT("VENT")), Soleil(TEXT("SOLEIL")), Calme(TEXT("CALME"));
		if (Meteo.IsNone()) return 1.f;
		if (Meteo == Sec) return FMath::Clamp(1.f - E.Pluie / 0.5f, 0.f, 1.f);   // une vraie pluie (0,7 : PLUIE de Meteo.csv) éteint le sec
		if (Meteo == Pluie) return E.Pluie;
		if (Meteo == Humide) return FMath::Max(E.Humidite, E.Pluie) * (1.f - 0.5f * E.Pluie);
		if (Meteo == Orage) return E.Eclairs;
		if (Meteo == Brouillard) return FMath::Clamp((E.Brume - 0.02f) / 0.05f, 0.f, 1.f);
		if (Meteo == Soleil) return (1.f - E.Pluie) * FMath::Clamp((E.Soleil - 0.3f) / 0.5f, 0.f, 1.f);
		if (Meteo == Calme) return FMath::Clamp(1.f - E.Nuages - E.Pluie, 0.f, 1.f);
		if (Meteo == Vent)
		{
			// le vent : un peu toujours, plus sous les nuages, la pluie et l'orage, et plein sur les toits (Prototype, GTA V
			// « WindElevationSounds »)
			const float Ciel = 0.25f + 0.3f * FMath::Clamp(E.Nuages, 0.f, 1.f) + 0.35f * E.Pluie + 0.4f * E.Eclairs;
			const float Haut = AltitudeVentM > 0.f ? FMath::Clamp(E.Altitude / AltitudeVentM, 0.f, 1.f) : 0.f;
			return FMath::Clamp(Ciel + 0.75f * Haut, 0.f, 1.f);
		}
		return 1.f;
	}

	FVector PointLePlusProche(const TArray<FVector>& Ligne, const FVector& P)
	{
		if (Ligne.Num() == 0) return P;
		if (Ligne.Num() == 1) return Ligne[0];
		FVector Meilleur = Ligne[0];
		float Min2 = TNumericLimits<float>::Max();
		for (int32 i = 1; i < Ligne.Num(); ++i)
		{
			const FVector Q = FMath::ClosestPointOnSegment(P, Ligne[i - 1], Ligne[i]);
			const float D2 = FVector::DistSquared2D(P, Q);
			if (D2 < Min2) { Min2 = D2; Meilleur = Q; }
		}
		return Meilleur;
	}

	FVector PointLePlusProcheBord(const TArray<FVector2D>& Poly, const FVector& P, float Z)
	{
		FVector2D Meilleur = Poly.Num() ? Poly[0] : FVector2D(P);
		float Min2 = TNumericLimits<float>::Max();
		const FVector2D P2(P);
		for (int32 i = 0, j = Poly.Num() - 1; i < Poly.Num(); j = i++)
		{
			const FVector2D AB = Poly[i] - Poly[j];
			const float L2 = AB.SizeSquared();
			const float T = L2 > 0.f ? FMath::Clamp(FVector2D::DotProduct(P2 - Poly[j], AB) / L2, 0.f, 1.f) : 0.f;
			const FVector2D Q = Poly[j] + T * AB;
			const float D2 = FVector2D::DistSquared(P2, Q);
			if (D2 < Min2) { Min2 = D2; Meilleur = Q; }
		}
		return FVector(Meilleur, Z);
	}

	float GainCouche(const FCouche& C, const FEtat& E, const FReglages& R)
	{
		float G = FMath::Pow(10.f, C.VolumeDb / 20.f);
		if (C.Zones.Num() > 0)
		{
			float Z = 0.f;
			for (const FName& N : C.Zones)
			{
				if (const float* W = E.Zones.Find(N)) { Z = FMath::Max(Z, *W); }
			}
			G *= Z;
		}
		if (!C.bToujours)
		{
			G *= PoidsHeure(E.Heure, C.HeureDebut, C.HeureFin, C.FonduH);
		}
		G *= FacteurMeteo(C.Meteo, E, R.AltitudeVentM);
		const bool bDedans = E.Batiment != nullptr && !E.bSurToit;
		switch (C.Lieu)
		{
		case ELieu::Dehors:
			if (bDedans) { G *= R.InterieurGain; }
			break;
		case ELieu::Dedans:
			if (!bDedans) { return 0.f; }
			if (C.Usages.Num() > 0 && !C.Usages.Contains(E.Batiment->Usage) && !C.Usages.Contains(E.Batiment->Style)
				&& (E.Toit.IsNone() || !C.Usages.Contains(E.Toit)))
			{
				return 0.f;
			}
			if (C.Meteo == FName(TEXT("PLUIE")) && !E.bDernierEtage)
			{
				G *= R.ToitGain;     // la pluie sur le toit, quelques étages plus bas
			}
			break;
		case ELieu::Partout:
			break;
		case ELieu::Couvert:
			if (bDedans || !E.bCouvert) { return 0.f; }
			break;
		}
		return G;
	}

	FName ChoisirEchoDehors(const float H[8], float Haut, const FReglages& R)
	{
		static const FName Ruelle(TEXT("RUELLE")), Rue(TEXT("RUE")), SousPont(TEXT("SOUS_PONT")), Tunnel(TEXT("TUNNEL")),
			PleinAir(TEXT("PLEIN_AIR"));
		int32 Touches = 0;
		for (int32 i = 0; i < 8; ++i) { Touches += H[i] >= 0.f ? 1 : 0; }
		if (Haut >= 0.f && Haut < R.CouvertHauteurM * 100.f)
		{
			// quelque chose au-dessus (tablier de pont, voûte) : tunnel s'il est fermé presque partout autour, pont sinon
			return Touches >= 6 ? Tunnel : SousPont;
		}
		// largeur de la rue : la plus petite somme des deux côtés opposés touchés
		float Largeur = TNumericLimits<float>::Max();
		for (int32 i = 0; i < 4; ++i)
		{
			if (H[i] >= 0.f && H[i + 4] >= 0.f) { Largeur = FMath::Min(Largeur, H[i] + H[i + 4]); }
		}
		if (Largeur <= R.RuelleLargeurM * 100.f && Touches >= 3) return Ruelle;
		if (Largeur <= R.RueLargeurM * 100.f) return Rue;
		return PleinAir;
	}

	int32 CoupsCloche(int32 Heure)
	{
		const int32 H = ((Heure % 12) + 12) % 12;
		return H == 0 ? 12 : H;
	}
}
