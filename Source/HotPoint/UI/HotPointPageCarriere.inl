// T22 (20/12) : l'onglet CARRIÈRE du salon (fiche TASKS/T22-ecran-carriere.md ; règles : Docs/GDD-COMPLET/05 §10, 01 §3 à §10).
// Inclus DANS la classe SEcranLobby (HotPointEcranLobby.cpp) : il se sert de ses traits (Panneau, Texte, Bouton, Case…).
// L'écran montre la carrière reçue du serveur (UHotPointCarriere) et envoie des demandes ; il ne calcule aucune récompense.
// Sous-pages (Maitre->Categorie) : 0 parcours, 1 mobile, 2 journal, 3 signatures, 4 titres et rivaux, 5 prochains articles.

enum { SousParcours, SousMobile, SousJournal, SousSignatures, SousTitres, SousArticles, SousNombre };

static constexpr float CarX = 372.f, CarY = 128.f, CarL = 1502.f, CarH = 722.f;

void PageCarriere(UHotPointEcranLobby& M) const
{
	UHotPointCarriere* Car = UHotPointCarriere::De(Canal->EtatJoueur);
	if (!Car) { Texte(TEXT("Ta carrière arrive…"), 960.f, 460.f, 34.f, Doux, Titre, 0.5f); return; }
	const bool bPolice = Salon->EstPolicier();
	const int32 Ou = FMath::Clamp(M.Categorie, 0, SousNombre - 1);
	static const TCHAR* const Noms[] = { TEXT("Parcours"), TEXT("Mobile"), TEXT("Journal"), TEXT("Signature"), TEXT("Titres et rivaux"), TEXT("Prochains articles") };
	float Y = CarY;
	for (int32 I = 0; I < SousNombre; ++I)
	{
		if (bPolice && I == SousSignatures) { continue; } // la signature est une affaire de voleur
		const uint32 K = Cle(TEXT("carriere"), I);
		const bool bIci = Ou == I;
		Panneau(46.f, Y, 296.f, 62.f, bIci || EstTenue(K) ? Accent : Trait, 8.f, bIci ? FondActif : FondCase, bIci ? 2.5f : 1.5f);
		Texte(Noms[I], 70.f, Y + 31.f, 27.f, bIci ? Accent : Blanc, Gras, 0.f, 250.f);
		Zone(K, 46.f, Y, 296.f, 62.f, [this, I]() { if (Maitre.IsValid()) { Maitre->Categorie = I; Maitre->Article = NAME_None; Maitre->Feuille = 0; } });
		Y += 74.f;
	}
	if (!Car->GetMessage().IsEmpty())
	{
		Texte(HotPointUI::Majuscules(Car->GetMessage().Left(1)) + Car->GetMessage().Mid(1), 46.f, 600.f, 22.f, Accent, Gras, 0.f, 300.f);
	}
	switch (Ou)
	{
	case SousMobile: CarriereMobile(M, *Car, bPolice); break;
	case SousJournal: CarriereJournal(M, *Car); break;
	case SousSignatures: if (bPolice) { CarriereParcours(M, *Car, bPolice); } else { CarriereSignatures(M, *Car); } break;
	case SousTitres: CarriereTitres(M, *Car); break;
	case SousArticles: CarriereArticles(bPolice); break;
	default: CarriereParcours(M, *Car, bPolice); break;
	}
}

/** En majuscules, accents compris (FString::ToUpper laisse « é ») */
static FString Haut(const FString& T) { return FText::FromString(T).ToUpper().ToString(); }

/** Ce qui coûte se clique deux fois : le premier clic demande, le second fait */
TFunction<void()> EnDeuxClics(FName Nom, bool bSur, TFunction<void()> Faire) const
{
	if (bSur) { return [this, Faire]() { if (Maitre.IsValid()) { Maitre->Article = NAME_None; } Faire(); }; }
	return [this, Nom]() { if (Maitre.IsValid()) { Maitre->Article = Nom; } };
}

/** Une demande sur sa carrière : le serveur tranche */
TFunction<void()> SurCarriere(TFunction<void(UHotPointCarriere&)> Quoi) const
{
	TWeakObjectPtr<UHotPointCarriere> Car(UHotPointCarriere::De(Canal->EtatJoueur));
	return [Car, Quoi]() { if (Car.IsValid()) { Quoi(*Car); } };
}

/** L'insigne du rang, en traits : un galon de plus à chaque rang, une étoile pour la Légende */
void Insigne(float X, float Y, float R, int32 Rang, int32 Legende) const
{
	Ligne2({ { X, Y - R }, { X + R * 0.86f, Y - R * 0.5f }, { X + R * 0.86f, Y + R * 0.5f }, { X, Y + R }, { X - R * 0.86f, Y + R * 0.5f }, { X - R * 0.86f, Y - R * 0.5f }, { X, Y - R } }, Accent, 3.f);
	if (Legende > 0)
	{
		TArray<FVector2f> Etoile;
		for (int32 I = 0; I <= 10; ++I)
		{
			const float A = -UE_HALF_PI + I * UE_PI / 5.f, L = R * (I % 2 ? 0.28f : 0.64f);
			Etoile.Add(FVector2f(X + FMath::Cos(A) * L, Y + FMath::Sin(A) * L));
		}
		Ligne2(Etoile, Accent, 4.f);
		return;
	}
	const int32 N = FMath::Clamp(Rang, 1, 7);
	const float Pas = R * 0.17f, Haut = Y - Pas * (N - 1) * 0.5f - R * 0.08f;
	for (int32 I = 0; I < N; ++I)
	{
		const float Yi = Haut + I * Pas;
		Ligne2({ { X - R * 0.42f, Yi + R * 0.14f }, { X, Yi }, { X + R * 0.42f, Yi + R * 0.14f } }, Blanc, 3.f);
	}
}

void CarriereParcours(UHotPointEcranLobby& M, UHotPointCarriere& Car, bool bPolice) const
{
	namespace Tables = HotPointCarriereTables;
	// --- à gauche : le triangle (voleur) ou le mérite (policier)
	Panneau(CarX, CarY, 720.f, CarH);
	if (!bPolice)
	{
		EnTete(TEXT("CE QUE TU ES DEVENU"), CarX + 30.f, CarY + 40.f, 640.f, 34.f);
		const FVector2f O(CarX + 360.f, CarY + 420.f);
		const float R = 220.f;
		const FVector2f Dir[3] = { { 0.f, -1.f }, { 0.866f, 0.5f }, { -0.866f, 0.5f } };
		const float Part[3] = { Car.JaugeFortune(), Car.JaugeReputation(false), Car.JaugePouvoir() };
		for (const float Cran : { 0.33f, 0.66f, 1.f })
		{
			Ligne2({ O + Dir[0] * (R * Cran), O + Dir[1] * (R * Cran), O + Dir[2] * (R * Cran), O + Dir[0] * (R * Cran) }, Cran > 0.9f ? Doux : Trait, Cran > 0.9f ? 2.5f : 1.5f);
		}
		TArray<FVector2f> Forme;
		for (int32 I = 0; I < 4; ++I)
		{
			const FVector2f D = Dir[I % 3];
			if (I < 3) { Ligne2({ O, O + D * R }, Trait, 1.5f); }
			Forme.Add(O + D * (R * FMath::Max(0.04f, Part[I % 3])));
		}
		// le dedans, en traits serrés du centre vers le bord
		for (int32 I = 1; I <= 22; ++I)
		{
			TArray<FVector2f> Bande;
			for (const FVector2f& A : Forme) { Bande.Add(O + (A - O) * (I / 22.f)); }
			Ligne2(Bande, FLinearColor(Accent.R, Accent.G, Accent.B, 0.16f), 5.f);
		}
		Ligne2(Forme, Accent, 4.f);
		Texte(TEXT("FORTUNE"), O.X, O.Y - R - 62.f, 30.f, Blanc, Titre, 0.5f);
		Texte(Dollars(Car.Richesse()), O.X, O.Y - R - 30.f, 24.f, Accent, Gras, 0.5f);
		Texte(TEXT("RÉPUTATION"), O.X + 216.f, O.Y + R * 0.5f + 36.f, 30.f, Blanc, Titre, 0.5f);
		Texte(Car.NomRang(false), O.X + 216.f, O.Y + R * 0.5f + 68.f, 24.f, Accent, Gras, 0.5f, 260.f);
		Texte(TEXT("POUVOIR"), O.X - 216.f, O.Y + R * 0.5f + 36.f, 30.f, Blanc, Titre, 0.5f);
		Texte(FString::Printf(TEXT("%d / 100"), FMath::RoundToInt(Car.JaugePouvoir() * 100.f)), O.X - 216.f, O.Y + R * 0.5f + 68.f, 24.f, Accent, Gras, 0.5f);
		Texte(FString::Printf(TEXT("Plans réussis %d · ratés %d"), Car.GetPlansReussis(), Car.GetPlansRates()), O.X, CarY + CarH - 46.f, 23.f, Doux, Normal, 0.5f);
	}
	else
	{
		EnTete(TEXT("TON MÉRITE"), CarX + 30.f, CarY + 40.f, 640.f, 34.f);
		Texte(Milliers(FMath::RoundToInt64(Car.GetMerite())), CarX + 360.f, CarY + 210.f, 130.f, Accent, Titre, 0.5f);
		Texte(TEXT("points de mérite"), CarX + 360.f, CarY + 300.f, 28.f, Doux, Normal, 0.5f);
		const float Pas = FMath::Max(1.f, Tables::Reglage(TEXT("medaille_merite"), 1000.f));
		Jauge(TEXT("Prochaine médaille (après le niveau 30)"), CarX + 110.f, CarY + 390.f, 500.f, FMath::Fmod(Car.GetMerite(), Pas) / Pas);
		Texte(TEXT("Arrête vivant, secours les civils, relève les scènes."), CarX + 360.f, CarY + 500.f, 25.f, Blanc, Normal, 0.5f, 640.f);
		Texte(TEXT("Un abus de force te coûte du mérite."), CarX + 360.f, CarY + 540.f, 25.f, Doux, Normal, 0.5f, 640.f);
	}

	// --- à droite : le rang
	const float X = CarX + 744.f, L = CarL - 744.f;
	const int32 Niveau = Salon->GetNiveau(bPolice), Legende = Car.Legende(bPolice);
	int32 NumeroRang = 0;
	const Tables::FRang* Suivant = nullptr;
	for (const Tables::FRang& R : Tables::Rangs())
	{
		if (!Tables::PourCamp(R.Camp, bPolice)) { continue; }
		if (Niveau >= R.NiveauMin) { ++NumeroRang; } else if (!Suivant) { Suivant = &R; }
	}
	Panneau(X, CarY, L, 250.f, Accent);
	Insigne(X + 88.f, CarY + 96.f, 62.f, NumeroRang, FMath::Max(Legende, bPolice ? 0 : Car.GetLegendesGardees()));
	const float LargeRang = Texte(Haut(Car.NomRang(bPolice)), X + 178.f, CarY + 52.f, 46.f, Blanc, Titre, 0.f, L - 360.f);
	if (bPolice) { Barrettes(X + 200.f + LargeRang, CarY + 52.f, 38.f, HotPointCarriereTables::NumeroGrade(Niveau)); }
	Texte(FString::Printf(TEXT("NIVEAU %d"), Niveau), X + L - 28.f, CarY + 52.f, 34.f, Accent, Titre, 1.f);
	const FString Porte = Car.TitrePorte();
	Texte(Porte.IsEmpty() ? FString(TEXT("Aucun titre porté")) : TEXT("« ") + Porte + TEXT(" »"), X + 178.f, CarY + 96.f, 25.f, Porte.IsEmpty() ? Faible : Accent, Gras, 0.f, L - 220.f);
	const int32 Max = FMath::RoundToInt(HotPointProgression::Reglage(TEXT("niveau_max"), 30.f));
	float Avance = PartNiveau(bPolice);
	FString Vers = Suivant ? FString::Printf(TEXT("Ensuite : %s, niveau %d"), *Suivant->NomAffiche, Suivant->NiveauMin) : FString(TEXT("Ensuite : Légende"));
	if (Niveau >= Max && !bPolice)
	{
		const int64 Palier = FMath::Max<int64>(1, FMath::RoundToInt64(HotPointProgression::Reglage(TEXT("reputation_palier_xp"), 10000.f)));
		Avance = static_cast<float>(FMath::Max<int64>(0, Salon->GetXp(false) - HotPointProgression::XpPourNiveau(Max)) % Palier) / static_cast<float>(Palier);
		Vers = TEXT("Ensuite : le prochain palier de Légende");
	}
	else if (Niveau >= Max) { Vers = TEXT("Ensuite : une médaille d'honneur"); Avance = 1.f; }
	Boite(X + 178.f, CarY + 134.f, L - 206.f, 12.f, FLinearColor(1.f, 1.f, 1.f, 0.14f));
	Boite(X + 178.f, CarY + 134.f, (L - 206.f) * Avance, 12.f, Accent);
	Texte(Vers, X + 178.f, CarY + 170.f, 23.f, Doux, Normal, 0.f, L - 206.f);
	const bool bAutreFerme = !bPolice && Salon->GetNiveau(false) < 12 && !Car.PoliceGardee();
	Texte(bAutreFerme ? FString(TEXT("Policier : s'ouvre au niveau 12 de voleur")) : FString::Printf(TEXT("%s : %s, niveau %d"), bPolice ? TEXT("Voleur") : TEXT("Policier"), *Car.NomRang(!bPolice), Salon->GetNiveau(!bPolice)),
		X + 28.f, CarY + 218.f, 21.f, Faible, Normal, 0.f, L - 56.f);

	// --- la notoriété
	float Y = CarY + 270.f;
	if (!bPolice)
	{
		Panneau(X, Y, L, 130.f);
		const Tables::FPalierNotoriete* P = Tables::PalierNotoriete(Car.GetNotoriete());
		Texte(TEXT("NOTORIÉTÉ"), X + 28.f, Y + 34.f, 28.f, Blanc, Titre);
		Texte(FString::Printf(TEXT("%s · %d %%"), P ? *P->NomAffiche : TEXT(""), FMath::RoundToInt(Car.GetNotoriete())), X + L - 28.f, Y + 34.f, 28.f, Accent, Titre, 1.f);
		Boite(X + 28.f, Y + 62.f, L - 56.f, 12.f, FLinearColor(1.f, 1.f, 1.f, 0.14f));
		Boite(X + 28.f, Y + 62.f, (L - 56.f) * FMath::Clamp(Car.GetNotoriete() / 100.f, 0.f, 1.f), 12.f, Accent);
		for (const Tables::FPalierNotoriete& Q : Tables::PaliersNotoriete())
		{
			if (Q.SeuilMin > 0.f) { Boite(X + 28.f + (L - 56.f) * Q.SeuilMin / 100.f - 1.f, Y + 56.f, 3.f, 24.f, Blanc); }
		}
		const TMap<FString, FString>* Ln = P ? Ligne(TEXT("Data/NotorietePaliers.csv"), TEXT("Name"), P->Nom) : nullptr;
		Texte(Ln ? HotPointUI::Chaine(*Ln, TEXT("description")) : FString(), X + 28.f, Y + 104.f, 21.f, Doux, Normal, 0.f, L - 56.f);
		Y += 150.f;
	}

	// --- le mobile, en court
	const FHotPointMobileCarriere& Mien = Car.GetMobile(bPolice);
	const Tables::FMotivation* Mo = Tables::Motivation(Mien.Mobile);
	Panneau(X, Y, L, 140.f);
	Texte(Mo ? Haut(Mo->NomAffiche) : FString(TEXT("POURQUOI TU JOUES ?")), X + 28.f, Y + 36.f, 30.f, Blanc, Titre, 0.f, L - 250.f);
	Bouton(Cle(TEXT("versmobile")), Mo ? TEXT("Voir") : TEXT("Choisir"), X + L - 198.f, Y + 14.f, 170.f, 44.f, false, true, [this]() { if (Maitre.IsValid()) { Maitre->Categorie = SousMobile; } }, 23.f);
	const Tables::FObjectif* Ob = Mo ? Tables::Objectif(Mo->Nom, Mien.PalierDe(Mo->Nom) + 1) : nullptr;
	if (Ob)
	{
		const double V = Mien.ValeurDe(Ob->Mesure);
		Jauge(FString::Printf(TEXT("« %s » : %s / %s"), *Ob->Titre, *Milliers(FMath::FloorToInt64(V)), *Milliers(FMath::RoundToInt64(Ob->Seuil))), X + 28.f, Y + 88.f, L - 56.f, static_cast<float>(V / Ob->Seuil));
	}
	else { Texte(Mo ? TEXT("Mobile mené au bout") : TEXT("Un mobile te donne un but et une petite aide"), X + 28.f, Y + 96.f, 23.f, Doux); }
	Y += 160.f;

	// --- Partir et revenir : proposé, jamais poussé
	if (!bPolice)
	{
		FString Non;
		const bool bPeut = Car.PeutPartir(&Non);
		const bool bSur = bPeut && M.Article == TEXT("PARTIR");
		Panneau(X, Y, L, CarY + CarH - Y, bSur ? Rouge : Trait);
		if (!bSur)
		{
			const FString Dit = bPeut ? FString(TEXT("Repars du niveau 1 et garde ton nom pour toujours")) : HotPointUI::Majuscules(Non.Left(1)) + Non.Mid(1);
			Texte(TEXT("PARTIR ET REVENIR"), X + 28.f, Y + 38.f, 28.f, bPeut ? Blanc : Faible, Titre);
			Texte(Dit, X + 28.f, Y + 80.f, 22.f, Doux, Normal, 0.f, L - 250.f);
			Bouton(Cle(TEXT("partir"), 0), TEXT("Voir"), X + L - 198.f, Y + 30.f, 170.f, 56.f, false, bPeut, [this]() { if (Maitre.IsValid()) { Maitre->Article = TEXT("PARTIR"); Maitre->Tenue = 0; } }, 24.f);
		}
		else
		{
			Texte(TEXT("Perdu : niveau, argent, réserve et voitures de voleur"), X + 28.f, Y + 26.f, 21.f, Rouge, Gras, 0.f, L - 56.f);
			Texte(TEXT("Gardé : insigne, titres, tenues, police, +2 places de sac"), X + 28.f, Y + 54.f, 21.f, Vert, Gras, 0.f, L - 56.f);
			const TFunction<void()> Partir = SurCarriere([](UHotPointCarriere& C2) { C2.DemanderPartir(); });
			Bouton(Cle(TEXT("partir"), 1), TEXT("REPARTIR"), X + 34.f, Y + 76.f, 320.f, 54.f, true, true, [this, Partir]() { Partir(); if (Maitre.IsValid()) { Maitre->Article = NAME_None; } }, 34.f);
			Bouton(Cle(TEXT("partir"), 2), TEXT("Rester"), X + L - 328.f, Y + 76.f, 300.f, 54.f, false, true, [this]() { if (Maitre.IsValid()) { Maitre->Article = NAME_None; } }, 26.f);
		}
	}
}

void CarriereMobile(UHotPointEcranLobby& M, UHotPointCarriere& Car, bool bPolice) const
{
	namespace Tables = HotPointCarriereTables;
	const FHotPointMobileCarriere& Mien = Car.GetMobile(bPolice);
	int32 I = 0;
	for (const Tables::FMotivation& Mo : Tables::Motivations())
	{
		if (!Tables::PourCamp(Mo.Camp, bPolice)) { continue; }
		const float X = CarX + (I % 3) * 506.f, Y = CarY + (I / 3) * 152.f;
		const bool bIci = Mien.Mobile == Mo.Nom;
		const FName Nom = Mo.Nom;
		const bool bSur = Mien.Mobile.IsNone() || M.Article == Nom;
		Case(Cle(TEXT("mobile"), Nom), X, Y, 490.f, 138.f, bIci, bIci ? TFunction<void()>([]() {}) : EnDeuxClics(Nom, bSur, SurCarriere([Nom](UHotPointCarriere& C2) { C2.DemanderMobile(Nom); })));
		Texte(Haut(Mo.NomAffiche), X + 24.f, Y + 36.f, 32.f, bIci ? Accent : Blanc, Titre, 0.f, 320.f);
		Texte(FString::Printf(TEXT("%d / 4"), Mien.PalierDe(Nom)), X + 466.f, Y + 36.f, 26.f, Doux, Gras, 1.f);
		Texte(Mo.Histoire, X + 24.f, Y + 82.f, 21.f, Doux, Normal, 0.f, 442.f);
		Texte(bIci ? TEXT("Ton mobile") : (M.Article == Nom ? TEXT("Clique encore pour changer") : TEXT("Choisir")), X + 24.f, Y + 114.f, 19.f, bIci ? Accent : (M.Article == Nom ? Rouge : Faible), Gras);
		++I;
	}
	const float Y0 = CarY + 318.f;
	const Tables::FMotivation* Mo = Tables::Motivation(Mien.Mobile);
	Panneau(CarX, Y0, CarL, CarH - 318.f);
	if (!Mo)
	{
		Texte(TEXT("Choisis pourquoi tu joues. Le premier choix et le premier changement sont gratuits."), CarX + CarL * 0.5f, Y0 + 190.f, 27.f, Blanc, Gras, 0.5f, CarL - 80.f);
		return;
	}
	EnTete(Haut(Mo->NomAffiche), CarX + 30.f, Y0 + 36.f, 500.f, 32.f);
	const int32 Cout = Mien.Changements < FMath::RoundToInt(Tables::Reglage(TEXT("mobile_changements_gratuits"), 1.f)) ? 0 : FMath::RoundToInt(Tables::Reglage(TEXT("mobile_change_cout_propre"), 300.f));
	Texte(Cout > 0 ? TEXT("Changer : ") + Dollars(Cout) + TEXT(" propres ; les compteurs repartent de zéro") : FString(TEXT("Changer : gratuit cette fois ; les compteurs repartent de zéro")),
		CarX + CarL - 30.f, Y0 + 36.f, 21.f, Faible, Normal, 1.f, 800.f);
	const bool bDette = Mo->Nom == TEXT("DETTE");
	const float Large = bDette ? 980.f : CarL - 60.f;
	for (int32 P = 1; P <= 4; ++P)
	{
		const Tables::FObjectif* O = Tables::Objectif(Mo->Nom, P);
		if (!O) { continue; }
		const float Y = Y0 + 80.f + (P - 1) * 78.f;
		const bool bFait = Mien.PalierDe(Mo->Nom) >= P, bEnCours = Mien.PalierDe(Mo->Nom) == P - 1;
		const double V = FMath::Min(O->Seuil, Mien.ValeurDe(O->Mesure));
		const TMap<FString, FString>* Me = Ligne(TEXT("Data/Mesures.csv"), TEXT("Name"), O->Mesure);
		Panneau(CarX + 30.f, Y, Large, 70.f, bEnCours ? Accent : Trait, 8.f, FondCase);
		Texte(FString::Printf(TEXT("« %s »"), *O->Titre), CarX + 52.f, Y + 24.f, 25.f, bFait ? Vert : (bEnCours ? Blanc : Faible), Gras, 0.f, 360.f);
		Texte(Me ? HotPointUI::Chaine(*Me, TEXT("affichage")) : FString(), CarX + 52.f, Y + 51.f, 18.f, Faible, Normal, 0.f, Large * 0.55f);
		Texte(bFait ? FString(TEXT("Fait")) : FString::Printf(TEXT("%s / %s"), *Milliers(bEnCours ? FMath::FloorToInt64(V) : 0), *Milliers(FMath::RoundToInt64(O->Seuil))), CarX + Large - 140.f, Y + 35.f, 25.f, bFait ? Vert : Blanc, Gras, 1.f);
		Texte(O->Recompense == TEXT("XP") ? FString::Printf(TEXT("+%d XP"), O->RecompenseValeur) : FString(TEXT("+1 point")), CarX + Large + 10.f, Y + 35.f, 24.f, Accent, Gras, 1.f);
	}
	if (bDette)
	{
		const float X = CarX + 1040.f;
		const int32 Reste = Car.GetDette();
		Texte(TEXT("TU DOIS ENCORE"), X, Y0 + 100.f, 26.f, Doux, Titre);
		Texte(Dollars(Reste), X, Y0 + 152.f, 56.f, Reste > 0 ? Rouge : Vert, Titre, 0.f, 420.f);
		Texte(TEXT("+1 % par jour d'absence, sauf si tu as versé"), X, Y0 + 204.f, 20.f, Faible, Normal, 0.f, 430.f);
		const int32 Propre = Salon->GetArgentPropre();
		Bouton(Cle(TEXT("payer"), 0), TEXT("Verser 500 $"), X, Y0 + 240.f, 210.f, 60.f, false, Reste > 0 && Propre >= 500, SurCarriere([](UHotPointCarriere& C2) { C2.DemanderRembourser(500); }), 24.f);
		Bouton(Cle(TEXT("payer"), 1), TEXT("Tout verser"), X + 222.f, Y0 + 240.f, 210.f, 60.f, false, Reste > 0 && Propre > 0, SurCarriere([](UHotPointCarriere& C2) { C2.DemanderRembourser(MAX_int32); }), 24.f);
		Texte(TEXT("Tu as ") + Dollars(Propre) + TEXT(" propres"), X, Y0 + 334.f, 22.f, Doux);
	}
}

/** Les flèches d'une liste longue ; rend la première ligne à montrer */
int32 FeuillesCarriere(UHotPointEcranLobby& M, int32 Total, int32 Par, float X, float Y) const
{
	const int32 Pages = FMath::Max(1, FMath::DivideAndRoundUp(Total, Par));
	const int32 Ici = FMath::Clamp(M.Feuille, 0, Pages - 1);
	if (Pages > 1)
	{
		Bouton(Cle(TEXT("feuille"), 0), TEXT("<"), X - 220.f, Y - 22.f, 60.f, 44.f, false, Ici > 0, [this, Ici]() { if (Maitre.IsValid()) { Maitre->Feuille = Ici - 1; } });
		Texte(FString::Printf(TEXT("%d / %d"), Ici + 1, Pages), X - 110.f, Y, 24.f, Blanc, Gras, 0.5f);
		Bouton(Cle(TEXT("feuille"), 1), TEXT(">"), X - 60.f, Y - 22.f, 60.f, 44.f, false, Ici < Pages - 1, [this, Ici]() { if (Maitre.IsValid()) { Maitre->Feuille = Ici + 1; } });
	}
	return Ici * Par;
}

static FString DateCourte(int64 Secondes)
{
	const FDateTime D = FDateTime::FromUnixTimestamp(Secondes) + (FDateTime::Now() - FDateTime::UtcNow());
	return FString::Printf(TEXT("%02d/%02d %02d:%02d"), D.GetDay(), D.GetMonth(), D.GetHour(), D.GetMinute());
}

void CarriereJournal(UHotPointEcranLobby& M, UHotPointCarriere& Car) const
{
	namespace Tables = HotPointCarriereTables;
	Panneau(CarX, CarY, CarL, CarH);
	EnTete(TEXT("TES DERNIÈRES PARTIES"), CarX + 30.f, CarY + 40.f, 800.f, 34.f);
	const TArray<FHotPointLigneJournal>& J = Car.GetJournal();
	if (J.Num() == 0)
	{
		Texte(TEXT("Ton histoire commence à ta première partie."), CarX + CarL * 0.5f, CarY + 360.f, 30.f, Doux, Gras, 0.5f);
		return;
	}
	const int32 Total = FMath::Min(J.Num(), FMath::RoundToInt(Tables::Reglage(TEXT("journal_ecran"), 30.f)));
	const int32 Debut = FeuillesCarriere(M, Total, 8, CarX + CarL - 30.f, CarY + 40.f);
	for (int32 I = 0; I < 8 && Debut + I < Total; ++I)
	{
		const FHotPointLigneJournal& A = J[J.Num() - 1 - Debut - I]; // la plus récente en haut
		const float Y = CarY + 88.f + I * 77.f;
		Panneau(CarX + 30.f, Y, CarL - 60.f, 69.f, Trait, 8.f, FondCase);
		Texte(DateCourte(A.Date), CarX + 52.f, Y + 24.f, 21.f, Doux, Gras);
		Texte(A.bPolice ? TEXT("Policier") : TEXT("Voleur"), CarX + 52.f, Y + 49.f, 18.f, Faible);
		const Tables::FBilan* B = Tables::Bilans().FindByPredicate([&A](const Tables::FBilan& Q) { return Q.Nom == A.Bilan; });
		Texte(B ? B->Titre : FString(), CarX + 230.f, Y + 24.f, 26.f, B && B->bPartieGagnee ? Accent : Blanc, Gras, 0.f, 300.f);
		const Tables::FPlan* P = Tables::Plans().FindByPredicate([&A](const Tables::FPlan& Q) { return Q.Nom == A.Plan; });
		Texte(P ? TEXT("Plan : ") + P->NomAffiche : FString(TEXT("Sans plan")), CarX + 230.f, Y + 49.f, 18.f, Faible, Normal, 0.f, 300.f);
		FString Faits;
		for (const FName F : A.Faits)
		{
			const TMap<FString, FString>* E = Ligne(TEXT("Data/ActesNoms.csv"), TEXT("Name"), F);
			if (E) { Faits += (Faits.IsEmpty() ? TEXT("") : TEXT(" · ")) + HotPointUI::Chaine(*E, TEXT("nom")); }
		}
		Texte(Faits, CarX + 560.f, Y + 35.f, 21.f, Doux, Normal, 0.f, 420.f);
		Texte(Dollars(A.Dollars), CarX + 1140.f, Y + 35.f, 25.f, Blanc, Gras, 1.f);
		Texte(FString::Printf(TEXT("+%s XP"), *Milliers(A.Xp)), CarX + 1290.f, Y + 35.f, 23.f, Doux, Gras, 1.f);
		const FString Renom = A.bPolice ? FString::Printf(TEXT("%+.0f mérite"), A.Renom) : FString::Printf(TEXT("%+.0f %%"), A.Renom);
		Texte(Renom, CarX + CarL - 52.f, Y + 35.f, 23.f, A.Renom < 0.f ? Rouge : Accent, Gras, 1.f, 140.f);
	}
}

void CarriereSignatures(UHotPointEcranLobby& M, UHotPointCarriere& Car) const
{
	namespace Tables = HotPointCarriereTables;
	Texte(TEXT("Laisse ta marque : la ville parle de toi, et la police te reconnaît aussi."), CarX, CarY + 16.f, 25.f, Doux, Normal, 0.f, CarL);
	int32 I = 0;
	for (const Tables::FSignature& A : Tables::Signatures())
	{
		const float X = CarX + (I % 3) * 506.f, Y = CarY + 48.f + (I / 3) * 340.f;
		const bool bMoi = Car.PossedeSignature(A.Nom), bIci = Car.GetSignature() == A.Nom;
		const bool bNiveau = Salon->GetNiveau(false) >= A.NiveauMin;
		const FName Nom = A.Nom;
		Case(Cle(TEXT("signature"), Nom), X, Y, 490.f, 326.f, bIci, EnDeuxClics(Nom, bMoi || !bNiveau || M.Article == Nom, SurCarriere([Nom](UHotPointCarriere& C2) { C2.DemanderSignature(Nom); })));
		DessinSignature(I, X + 245.f, Y + 104.f, bMoi || bNiveau ? (bIci ? Accent : Blanc) : Faible);
		Texte(A.NomAffiche, X + 245.f, Y + 212.f, 32.f, Blanc, Titre, 0.5f, 440.f);
		Texte(A.Description, X + 245.f, Y + 248.f, 20.f, Doux, Normal, 0.5f, 440.f);
		const FString Dit = bIci ? FString(TEXT("Portée")) : (bMoi ? FString(TEXT("Porter")) : (bNiveau ? Dollars(A.Cout) + (A.bSale ? TEXT(" sales") : TEXT(" propres")) : FString::Printf(TEXT("Niveau %d"), A.NiveauMin)));
		const bool bDemande = M.Article == Nom && !bMoi;
		Texte(bDemande ? TEXT("Clique encore : ") + Dollars(A.Cout) : Dit, X + 245.f, Y + 290.f, 25.f, bDemande ? Rouge : bIci || bMoi ? Accent : (bNiveau ? Blanc : Faible), Gras, 0.5f);
		++I;
	}
}

/** Les six marques, en traits (inventées ; des images pourront les remplacer) */
void DessinSignature(int32 N, float X, float Y, const FLinearColor& Couleur) const
{
	const auto Trace = [&](std::initializer_list<FVector2f> Points)
	{
		TArray<FVector2f> Q;
		for (const FVector2f& A : Points) { Q.Add(FVector2f(X + A.X, Y + A.Y)); }
		Ligne2(Q, Couleur, 5.f);
	};
	const auto Rond = [&](float Cx, float Cy, float R)
	{
		TArray<FVector2f> Q;
		for (int32 I = 0; I <= 24; ++I) { const float A = I * UE_TWO_PI / 24.f; Q.Add(FVector2f(X + Cx + FMath::Cos(A) * R, Y + Cy + FMath::Sin(A) * R)); }
		Ligne2(Q, Couleur, 5.f);
	};
	switch (N)
	{
	case 0: // la clé tordue
		Rond(-48.f, -14.f, 26.f);
		Trace({ { -24.f, -4.f }, { 14.f, 12.f }, { 62.f, -26.f } });
		Trace({ { 40.f, -8.f }, { 54.f, 10.f } });
		Trace({ { 54.f, -20.f }, { 68.f, -2.f } });
		break;
	case 1: // la plume
		Trace({ { -56.f, 58.f }, { 44.f, -54.f } });
		Trace({ { -34.f, 34.f }, { -34.f, -6.f }, { 44.f, -54.f }, { 26.f, 22.f }, { -20.f, 30.f } });
		Trace({ { -12.f, 10.f }, { -12.f, -20.f } });
		Trace({ { 8.f, -13.f }, { 32.f, -10.f } });
		break;
	case 2: // l'œil
		Trace({ { -74.f, 0.f }, { -38.f, -34.f }, { 0.f, -44.f }, { 38.f, -34.f }, { 74.f, 0.f }, { 38.f, 34.f }, { 0.f, 44.f }, { -38.f, 34.f }, { -74.f, 0.f } });
		Rond(0.f, 0.f, 24.f);
		Rond(0.f, 0.f, 7.f);
		break;
	case 3: // le cœur de verre
		Trace({ { 0.f, 62.f }, { -60.f, -2.f }, { -56.f, -40.f }, { -28.f, -54.f }, { 0.f, -28.f }, { 28.f, -54.f }, { 56.f, -40.f }, { 60.f, -2.f }, { 0.f, 62.f } });
		Trace({ { 0.f, -28.f }, { -14.f, 2.f }, { 12.f, 18.f }, { 0.f, 62.f } });
		break;
	case 4: // le renard
		Trace({ { 0.f, 60.f }, { -46.f, 8.f }, { -58.f, -56.f }, { -22.f, -26.f }, { 22.f, -26.f }, { 58.f, -56.f }, { 46.f, 8.f }, { 0.f, 60.f } });
		Trace({ { -28.f, 2.f }, { -10.f, 10.f } });
		Trace({ { 28.f, 2.f }, { 10.f, 10.f } });
		break;
	default: // la couronne fendue
		Trace({ { -6.f, 40.f }, { -62.f, 40.f }, { -72.f, -34.f }, { -36.f, 0.f }, { -12.f, -50.f }, { -2.f, -14.f }, { -14.f, 8.f }, { -6.f, 40.f } });
		Trace({ { 10.f, 40.f }, { 62.f, 40.f }, { 72.f, -34.f }, { 36.f, 0.f }, { 14.f, -46.f }, { 10.f, -14.f }, { 0.f, 10.f }, { 10.f, 40.f } });
		break;
	}
}

void CarriereTitres(UHotPointEcranLobby& M, UHotPointCarriere& Car) const
{
	const float L = 860.f;
	Panneau(CarX, CarY, L, CarH);
	EnTete(TEXT("TES TITRES"), CarX + 30.f, CarY + 40.f, 400.f, 34.f);
	const TArray<TPair<FName, FString>> T = Car.Titres();
	const FString Porte = Car.TitrePorte();
	if (T.Num() == 0) { Texte(TEXT("Atteins un palier de ton mobile pour gagner un titre."), CarX + L * 0.5f, CarY + 340.f, 26.f, Doux, Normal, 0.5f, L - 80.f); }
	const int32 Debut = FeuillesCarriere(M, T.Num(), 16, CarX + L - 30.f, CarY + 40.f);
	for (int32 I = 0; I < 16 && Debut + I < T.Num(); ++I)
	{
		const TPair<FName, FString>& A = T[Debut + I];
		const float X = CarX + 30.f + (I % 2) * 404.f, Y = CarY + 92.f + (I / 2) * 76.f;
		const bool bIci = A.Value == Porte;
		const FName Nom = bIci ? FName() : A.Key;
		Case(Cle(TEXT("titre"), A.Key), X, Y, 394.f, 66.f, bIci, SurCarriere([Nom](UHotPointCarriere& C2) { C2.DemanderTitre(Nom); }));
		Texte(A.Value, X + 24.f, Y + 33.f, 26.f, bIci ? Accent : Blanc, Gras, 0.f, 270.f);
		Texte(bIci ? TEXT("Retirer") : TEXT("Porter"), X + 374.f, Y + 33.f, 20.f, Faible, Gras, 1.f);
	}

	const float X = CarX + L + 24.f, Lr = CarL - L - 24.f;
	Panneau(X, CarY, Lr, CarH);
	EnTete(TEXT("TES RIVAUX"), X + 30.f, CarY + 40.f, 400.f, 34.f);
	const TArray<FHotPointRival>& R = Car.GetRivaux();
	if (R.Num() == 0) { Texte(TEXT("Personne ne t'a encore trahi, tué ou volé."), X + Lr * 0.5f, CarY + 340.f, 24.f, Doux, Normal, 0.5f, Lr - 60.f); }
	for (int32 I = 0; I < FMath::Min(R.Num(), 8); ++I)
	{
		const FHotPointRival& A = R[R.Num() - 1 - I];
		const float Y = CarY + 92.f + I * 76.f;
		Panneau(X + 30.f, Y, Lr - 60.f, 66.f, A.Battu > 0 ? Trait : Rouge * FLinearColor(1.f, 1.f, 1.f, 0.6f), 8.f, FondCase);
		Texte(A.Nom, X + 52.f, Y + 24.f, 25.f, Blanc, Gras, 0.f, Lr - 260.f);
		const TCHAR* Quoi = A.Raison == TEXT("TRAHI") ? TEXT("T'a trahi") : (A.Raison == TEXT("TUE") ? TEXT("T'a tué") : TEXT("T'a volé"));
		Texte(A.Fois > 1 ? FString::Printf(TEXT("%s, %d fois"), Quoi, A.Fois) : FString(Quoi), X + 52.f, Y + 49.f, 18.f, Doux);
		Texte(A.Battu > 0 ? TEXT("Battu") : TEXT("À battre"), X + Lr - 52.f, Y + 33.f, 24.f, A.Battu > 0 ? Vert : Rouge, Gras, 1.f);
	}
}

void CarriereArticles(bool bPolice) const
{
	const int32 N = Salon->GetNiveau(bPolice);
	Panneau(CarX, CarY, CarL, CarH);
	EnTete(TEXT("PROCHAINS ARTICLES"), CarX + 30.f, CarY + 40.f, 700.f, 34.f);
	TArray<const FHotPointArticle*> Suite;
	for (const FHotPointArticle& A : HotPointBoutique::Articles())
	{
		if (A.PourCamp(bPolice) && A.NiveauPour(bPolice) > N) { Suite.Add(&A); }
	}
	Suite.StableSort([bPolice](const FHotPointArticle& A, const FHotPointArticle& B) { return A.NiveauPour(bPolice) < B.NiveauPour(bPolice); });
	if (Suite.Num() == 0) { Texte(TEXT("Tout est ouvert."), CarX + CarL * 0.5f, CarY + 360.f, 30.f, Doux, Gras, 0.5f); }
	for (int32 J = 0; J < Suite.Num() && J < 16; ++J)
	{
		const float X = CarX + 30.f + (J % 2) * 726.f, Y = CarY + 92.f + (J / 2) * 76.f;
		Panneau(X, Y, 716.f, 68.f, Trait, 8.f, FondCase);
		DessinArticle(*Suite[J], X + 16.f, Y + 6.f, 100.f, 56.f, Doux);
		Texte(NomCourt(*Suite[J]), X + 142.f, Y + 34.f, 25.f, Blanc, Gras, 0.f, 400.f);
		Texte(HotPointCarriereTables::LibelleNiveau(bPolice, Suite[J]->NiveauPour(bPolice)), X + 696.f, Y + 34.f, 24.f, Accent, Gras, 1.f);
	}
}
