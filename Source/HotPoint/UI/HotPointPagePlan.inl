// T23 (20/12) : « PLAN DU COUP », sous-page d'ÉQUIPEMENT (fiche TASKS/T23-plan-du-coup.md ; règles : Docs/GDD-COMPLET/05 §11, 01 §6).
// Inclus DANS la classe SEcranLobby (HotPointEcranLobby.cpp). L'écran montre et demande (UHotPointCarriere::DemanderPlan) ; le serveur décide.

/** La page d'ÉQUIPEMENT qui n'est pas une catégorie d'articles */
static constexpr int32 CategoriePlan = 5;

void BoutonPlan(UHotPointEcranLobby& M) const
{
	const uint32 K = Cle(TEXT("plan"), -1);
	const bool bIci = M.Categorie == CategoriePlan;
	// sous les six catégories (T16 : « Accessoires » a pris une place)
	Panneau(48.f, 548.f, 264.f, 52.f, bIci || EstTenue(K) ? Accent : Trait, 8.f, FondCase, bIci ? 2.5f : 1.5f);
	if (bIci) { Boite(48.f, 555.f, 5.f, 38.f, Accent); }
	Texte(TEXT("Plan du coup"), 78.f, 574.f, 26.f, bIci ? Accent : Blanc, Titre);
	Zone(K, 48.f, 548.f, 264.f, 52.f, [this]() { if (Maitre.IsValid()) { Maitre->Categorie = CategoriePlan; Maitre->Article = NAME_None; Maitre->Feuille = 0; } });
}

static FString RecompensePlan(const HotPointCarriereTables::FPlan& P)
{
	TArray<FString> R;
	if (P.BonusXpPct > 0.f) { R.Add(FString::Printf(TEXT("+%.0f %% d'XP"), P.BonusXpPct)); }
	if (P.BonusNotorietePct > 0.f) { R.Add(FString::Printf(TEXT("+%.0f %% de notoriété gagnée"), P.BonusNotorietePct)); }
	if (P.NotorietePlus > 0.f) { R.Add(FString::Printf(TEXT("+%.0f de notoriété"), P.NotorietePlus)); }
	if (P.PrixPct > 0.f) { R.Add(FString::Printf(TEXT("objet payé +%.0f %%"), P.PrixPct)); }
	if (!P.Titre.IsEmpty()) { R.Add(TEXT("titre « ") + P.Titre + TEXT(" »")); }
	return FString::Join(R, TEXT(" · "));
}

void PagePlan(UHotPointEcranLobby& M) const
{
	namespace Tables = HotPointCarriereTables;
	UHotPointCarriere* Car = UHotPointCarriere::De(Canal->EtatJoueur);
	Panneau(350.f, 114.f, 1000.f, 740.f);
	if (!Car) { Texte(TEXT("Ta carrière arrive…"), 850.f, 460.f, 34.f, Doux, Titre, 0.5f); return; }
	EnTete(TEXT("TON PLAN, AVANT DE PARTIR"), 378.f, 152.f, 900.f, 36.f);
	Texte(TEXT("Réussi, il compte même si la partie est perdue. Raté, il ne coûte rien."), 378.f, 206.f, 23.f, Doux, Normal, 0.f, 940.f);

	// --- les plans : « sans plan » d'abord
	TArray<const Tables::FPlan*> Liste = { nullptr };
	for (const Tables::FPlan& P : Tables::Plans()) { if (UHotPointCarriere::PlanOuvert(P.Nom) && Tables::PourCamp(P.Camp, false)) { Liste.Add(&P); } }
	const Tables::FPlan* Vu = nullptr;
	for (int32 I = 0; I < Liste.Num(); ++I)
	{
		const Tables::FPlan* P = Liste[I];
		const FName Nom = P ? P->Nom : NAME_None;
		const bool bMien = Car->GetPlan() == Nom;
		const uint32 K = Cle(TEXT("plan"), I);
		const float X = 378.f + (I % 3) * 318.f, Y = 240.f + (I / 3) * 200.f;
		Panneau(X, Y, 304.f, 188.f, bMien || EstTenue(K) ? Accent : Trait, 10.f, bMien ? FondActif : FondCase, bMien ? 2.5f : 1.5f);
		Texte(P ? P->NomAffiche : FString(TEXT("Sans plan")), X + 18.f, Y + 34.f, 29.f, bMien ? Accent : Blanc, Titre, 0.f, 270.f);
		Paragraphe(P ? ButPlan(*P) : FString(TEXT("Faire le maximum")), X + 18.f, Y + 74.f, 21.f, Doux, 268.f, 3);
		if (P) { Texte(RecompensePlan(*P), X + 18.f, Y + 164.f, 20.f, Vert, Gras, 0.f, 262.f); }
		const bool bVise = P && (P->Condition == TEXT("COMMANDE_LIVREE") || P->Condition == TEXT("TROPHEE_GARDE"));
		// un plan qui vise un objet : le clic ouvre le choix de l'objet, à droite
		Zone(K, X, Y, 304.f, 188.f, [this, Nom, bVise, Car = TWeakObjectPtr<UHotPointCarriere>(Car)]()
		{
			if (Maitre.IsValid()) { Maitre->Article = bVise ? Nom : NAME_None; }
			if (!bVise && Car.IsValid()) { Car->DemanderPlan(Nom, NAME_None); }
		});
		if (P && (M.Article == Nom || (M.Article.IsNone() && bMien && bVise))) { Vu = P; }
	}

	// --- à droite : l'objet visé, puis ce qu'il risque
	Panneau(1370.f, 114.f, 520.f, 740.f);
	if (Vu)
	{
		EnTete(TEXT("QUEL OBJET ?"), 1394.f, 152.f, 470.f, 32.f);
		int32 I = 0;
		for (const Tables::FCommande& O : Tables::Commandes())
		{
			FString Raison;
			const bool bPeut = Car->PeutViser(Vu->Nom, O.Nom, &Raison);
			if (!bPeut && !Raison.Contains(TEXT("niveau"))) { continue; }
			const bool bMien = Car->GetPlan() == Vu->Nom && Car->GetCible() == O.Nom;
			const uint32 K = Cle(TEXT("cible"), I);
			const float Y = 196.f + I++ * 46.f;
			Panneau(1394.f, Y, 472.f, 42.f, bMien || (bPeut && EstTenue(K)) ? Accent : Trait, 6.f, FondCase, bMien ? 2.5f : 1.5f);
			Texte(O.NomAffiche, 1410.f, Y + 21.f, 22.f, bMien ? Accent : (bPeut ? Blanc : Faible), Gras, 0.f, 350.f);
			if (!bPeut) { Texte(FString::Printf(TEXT("Niveau %d"), O.NiveauMin), 1852.f, Y + 21.f, 20.f, Faible, Normal, 1.f); continue; }
			Zone(K, 1394.f, Y, 472.f, 42.f, SurCarriere([Plan = Vu->Nom, Cible = O.Nom](UHotPointCarriere& X) { X.DemanderPlan(Plan, Cible); }));
		}
	}
	else
	{
		EnTete(TEXT("TON CHOIX"), 1394.f, 152.f, 470.f, 32.f);
		const Tables::FPlan* Mien = nullptr;
		for (const Tables::FPlan* P : Liste) { if (P && P->Nom == Car->GetPlan()) { Mien = P; } }
		Texte(Mien ? Mien->NomAffiche : FString(TEXT("Sans plan")), 1394.f, 222.f, 40.f, Accent, Titre, 0.f, 470.f);
		Paragraphe(Mien ? ButPlan(*Mien) : FString(TEXT("Tu pars faire le maximum.")), 1394.f, 274.f, 24.f, Blanc, 470.f, 4);
		Texte(FString::Printf(TEXT("Plans réussis %d · ratés %d"), Car->GetPlansReussis(), Car->GetPlansRates()), 1394.f, 440.f, 23.f, Doux, Normal, 0.f, 470.f);
		if (Car->GetVitrine().Num() > 0) { Texte(FString::Printf(TEXT("Trophées gardés : %d"), Car->GetVitrine().Num()), 1394.f, 474.f, 23.f, Doux, Normal); }
	}
	Panneau(1394.f, 612.f, 472.f, 200.f, FLinearColor(Rouge.R, Rouge.G, Rouge.B, 0.55f), 10.f, FondCase);
	Risques(1416.f, 642.f);
}

/** Le but du plan, avec le chiffre de SON niveau */
FString ButPlan(const HotPointCarriereTables::FPlan& P) const
{
	return P.Condition == TEXT("DOLLARS_EXTRAITS") ? TEXT("Extraire au moins ") + Dollars(FMath::RoundToInt(P.SeuilPour(Salon->GetNiveau(false)))) : P.Description;
}

/** Un texte coupé aux espaces, sur plusieurs lignes */
void Paragraphe(const FString& T, float X, float Y, float Taille, const FLinearColor& Couleur, float Largeur, int32 LignesMax) const
{
	const int32 Max = FMath::Max(8, FMath::FloorToInt(Largeur / (Taille * 0.46f)));
	TArray<FString> Mots, Lignes = { FString() };
	T.ParseIntoArray(Mots, TEXT(" "));
	for (const FString& Mot : Mots)
	{
		if (!Lignes.Last().IsEmpty() && Lignes.Last().Len() + 1 + Mot.Len() > Max) { Lignes.AddDefaulted(); }
		Lignes.Last() += (Lignes.Last().IsEmpty() ? TEXT("") : TEXT(" ")) + Mot;
	}
	for (int32 I = 0; I < FMath::Min(Lignes.Num(), LignesMax); ++I) { Texte(Lignes[I], X, Y + I * Taille * 1.25f, Taille, Couleur, Normal, 0.f, Largeur); }
}
