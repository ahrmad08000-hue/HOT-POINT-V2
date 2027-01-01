// T15 (25/12) : l'onglet PLANQUE du voleur, COMMISSARIAT du policier (fiche TASKS/T13-T15-competences-planque.md ; GDD 05).
// Inclus DANS la classe SEcranLobby (HotPointEcranLobby.cpp). L'écran montre et demande (UHotPointPlanque) ; le serveur décide.
// Maitre->Categorie : 0 installations, 1 blanchir, 2 chez toi ; Maitre->Article : l'installation regardée.

/** Une condition, avec sa pastille verte ou rouge */
float Condition(const UHotPointPlanque::FCondition& Q, float X, float Y, float Max) const
{
	Boite(X, Y - 6.f, 12.f, 12.f, Q.bOk ? Vert : Rouge, 6.f);
	return Texte(HotPointUI::Majuscules(Q.Texte.Left(1)) + Q.Texte.Mid(1), X + 24.f, Y, 24.f, Q.bOk ? Blanc : Doux, Q.bOk ? Gras : Normal, 0.f, Max) + 24.f;
}

void PagePlanque(UHotPointEcranLobby& M) const
{
	UHotPointPlanque* Pl = UHotPointPlanque::De(Canal->EtatJoueur);
	if (!Pl) { Texte(TEXT("Ta planque arrive…"), 960.f, 460.f, 34.f, Doux, Titre, 0.5f); return; }
	const bool bPolice = Salon->EstPolicier();
	const int32 Ou = bPolice ? 0 : FMath::Clamp(M.Categorie, 0, 2);
	int32 Posables = 0;
	for (const HotPointPlanque::FModule& Q : HotPointPlanque::Modules()) { Posables += Q.bPolice ? 0 : 1; }
	const FString Places = bPolice ? FString::FromInt(Pl->Installations(true)) : FString::Printf(TEXT("%d/%d"), Pl->Installations(false), FMath::Min(Pl->Logement().Installations, Posables));
	Rubrique(TEXT("planque"), 0, TEXT("Installations"), Places, CarY, Ou == 0);
	float Y = CarY + 76.f;
	if (!bPolice)
	{
		Rubrique(TEXT("planque"), 1, TEXT("Blanchir"), FString::Printf(TEXT("-%d %%"), Pl->FraisPct()), Y, Ou == 1);
		Rubrique(TEXT("planque"), 2, Pl->Logement().NomAffiche, FString(), Y + 76.f, Ou == 2);
		Y += 152.f;
	}
	if (const int32 N = Pl->Chantiers(bPolice); N > 0)
	{
		Texte(FString::Printf(TEXT("Travaux : %d sur %d"), N, Pl->ChantiersMax()), 46.f, Y + 26.f, 24.f, Blanc, Gras);
		Paragraphe(TEXT("Ils avancent à chaque partie jouée."), 46.f, Y + 58.f, 21.f, Doux, 296.f, 2);
		Y += 110.f;
	}
	MotDuServeur(M, Pl->GetMessage(), Y + 30.f);
	if (Ou == 1) { PlanqueBlanchir(*Pl); }
	else if (Ou == 2) { PlanqueLogement(*Pl); }
	else { PlanqueInstallations(M, *Pl, bPolice); }
}

/** Une demande sur sa planque : le serveur tranche */
TFunction<void()> SurPlanque(TFunction<void(UHotPointPlanque&)> Quoi) const
{
	TWeakObjectPtr<UHotPointPlanque> Pl(UHotPointPlanque::De(Canal->EtatJoueur));
	return [Pl, Quoi]() { if (Pl.IsValid()) { Quoi(*Pl); } };
}

void PlanqueInstallations(UHotPointEcranLobby& M, UHotPointPlanque& Pl, bool bPolice) const
{
	namespace Pq = HotPointPlanque;
	TArray<const Pq::FModule*> Liste;
	for (const Pq::FModule& Q : Pq::Modules()) { if (Q.bPolice == bPolice) { Liste.Add(&Q); } }
	const Pq::FModule* Vu = Pq::Trouver(M.Article);
	if ((!Vu || Vu->bPolice != bPolice) && Liste.Num() > 0) { Vu = Liste[0]; }
	// toujours deux rangées : la fiche de celle qu'on regarde prend la place en dessous
	const int32 Par = FMath::Max(bPolice ? 3 : 4, FMath::DivideAndRoundUp(Liste.Num(), 2));
	const float L = (CarL - 12.f * (Par - 1)) / Par, H = 196.f;
	for (int32 I = 0; I < Liste.Num(); ++I)
	{
		const Pq::FModule& Q = *Liste[I];
		const float X = CarX + (I % Par) * (L + 12.f), Y = CarY + (I / Par) * (H + 12.f);
		const int32 N = Pl.Niveau(Q.Nom), Actif = Pl.NiveauActif(Q.Nom), Reste = Pl.Chantier(Q.Nom);
		const FName Nom = Q.Nom;
		const Pq::FNiveau* Suite = Pl.Suivant(Nom);
		const bool bNiveau = !Suite || Salon->GetNiveau(bPolice) >= Suite->NiveauJoueur;
		Case(Cle(TEXT("module"), Nom), X, Y, L, H, &Q == Vu, [this, Nom]() { if (Maitre.IsValid()) { Maitre->Article = Nom; } });
		Texte(Q.NomAffiche, X + 20.f, Y + 32.f, 28.f, N > 0 || bNiveau ? Blanc : Faible, Titre, 0.f, L - 40.f);
		for (int32 K = 0; K < Q.Niveaux.Num(); ++K)
		{
			Boite(X + 20.f + K * 67.f, Y + 56.f, 58.f, 9.f, K < Actif ? Accent : (K < N ? OrSombre : (K == N && Reste > 0 ? FLinearColor(1.f, 1.f, 1.f, 0.5f) : FLinearColor(1.f, 1.f, 1.f, 0.15f))), 3.f);
		}
		const float Montre = Q.Niveaux.IsEmpty() ? 0.f : Q.Niveaux[FMath::Max(0, N - 1)].Valeur;
		Paragraphe(HotPointCompetences::Phrase(Q.Effet, Montre), X + 20.f, Y + 92.f, 21.f, N > 0 ? Blanc : Doux, L - 40.f, 3);
		FString Bas;
		FLinearColor Cb = Doux;
		if (Reste > 0) { Bas = FString::Printf(TEXT("Travaux : encore %d partie%s"), Reste, Reste > 1 ? TEXT("s") : TEXT("")); Cb = Accent; }
		else if (N > Actif) { Bas = FString::Printf(TEXT("En sommeil jusqu'au niveau %d"), Q.Niveaux[Actif].NiveauJoueur); Cb = Rouge; }
		else if (!Suite) { Bas = TEXT("Au maximum"); Cb = Accent; }
		else if (!bNiveau) { Bas = HotPointCarriereTables::LibelleNiveau(bPolice, Suite->NiveauJoueur); Cb = Faible; }
		else
		{
			const bool bPeut = Pl.PeutConstruire(Nom);
			Bas = Dollars(Pl.PrixDe(*Suite)) + (Suite->bSale ? TEXT(" sales") : TEXT(" propres"));
			Cb = bPeut ? Vert : Doux;
		}
		Texte(Bas, X + 20.f, Y + H - 22.f, 21.f, Cb, Gras, 0.f, L - 40.f);
		if (Pl.GetProjet() == Nom) { Texte(TEXT("PROJET"), X + L - 20.f, Y + H - 22.f, 20.f, Accent, Titre, 1.f); }
	}
	if (!Vu) { return; }

	// --- celle qu'il regarde
	const float Yd = CarY + 2.f * (H + 12.f), Hd = CarH - 2.f * (H + 12.f);
	Panneau(CarX, Yd, CarL, Hd, Accent);
	const int32 N = Pl.Niveau(Vu->Nom), Reste = Pl.Chantier(Vu->Nom);
	const Pq::FNiveau* Suite = Pl.Suivant(Vu->Nom);
	const FName Nom = Vu->Nom;
	Texte(Haut(Vu->NomAffiche), CarX + 30.f, Yd + 40.f, 40.f, Blanc, Titre, 0.f, 620.f);
	Texte(N > 0 ? FString::Printf(TEXT("Niveau %d"), N) : FString(TEXT("Pas encore construit")), CarX + 950.f, Yd + 40.f, 25.f, Doux, Gras, 1.f);
	Texte(Vu->Phrase, CarX + 30.f, Yd + 84.f, 23.f, Doux, Normal, 0.f, 900.f);
	if (!Suite)
	{
		Texte(HotPointCompetences::Phrase(Vu->Effet, Vu->Niveaux.Last().Valeur), CarX + 30.f, Yd + 134.f, 26.f, Accent, Gras, 0.f, 900.f);
		Texte(TEXT("AU MAXIMUM"), CarX + 1240.f, Yd + 120.f, 40.f, Accent, Titre, 0.5f);
		return;
	}
	Texte(FString::Printf(TEXT("Niveau %d : "), Suite->Niveau) + HotPointCompetences::Phrase(Vu->Effet, Suite->Valeur), CarX + 30.f, Yd + 128.f, 26.f, Accent, Gras, 0.f, 920.f);
	const float Xb = CarX + 1010.f;
	if (Reste > 0)
	{
		Texte(FString::Printf(TEXT("Les travaux finissent dans %d partie%s."), Reste, Reste > 1 ? TEXT("s") : TEXT("")), CarX + 30.f, Yd + 186.f, 26.f, Blanc, Gras);
		const int32 Prix = Pl.PrixFinir(Nom);
		const bool bBourse = (Suite->bSale ? Salon->GetArgentSale() : Salon->GetArgentPropre()) >= Prix;
		Bouton(Cle(TEXT("finir")), TEXT("FINIR TOUT DE SUITE"), Xb, Yd + 74.f, 460.f, 82.f, true, bBourse, SurPlanque([Nom](UHotPointPlanque& P2) { P2.DemanderFinir(Nom); }), 36.f);
		Texte(Dollars(Prix) + (Suite->bSale ? TEXT(" sales") : TEXT(" propres")), Xb + 230.f, Yd + 184.f, 24.f, bBourse ? (Suite->bSale ? Accent : Vert) : Rouge, Gras, 0.5f);
		return;
	}
	TArray<UHotPointPlanque::FCondition> Conditions;
	const bool bPeut = Pl.PeutConstruire(Nom, &Conditions);
	for (int32 I = 0; I < Conditions.Num() && I < 6; ++I) { Condition(Conditions[I], CarX + 30.f + (I % 3) * 310.f, Yd + 184.f + (I / 3) * 44.f, 275.f); }
	Texte(FString::Printf(TEXT("Travaux : %d partie%s"), Suite->Parties, Suite->Parties > 1 ? TEXT("s") : TEXT("")), CarX + 30.f, Yd + Hd - 24.f, 21.f, Faible);
	Bouton(Cle(TEXT("construire")), (N > 0 ? TEXT("AMÉLIORER · ") : TEXT("CONSTRUIRE · ")) + Dollars(Pl.PrixDe(*Suite)), Xb, Yd + 60.f, 460.f, 82.f, true, bPeut, SurPlanque([Nom](UHotPointPlanque& P2) { P2.DemanderConstruire(Nom); }), 38.f);
	const bool bManque = Suite->Objets.ContainsByPredicate([&Pl](const TPair<FName, int32>& O) { return Pl.Objets(O.Key) < O.Value; });
	if (bManque)
	{
		const bool bProjet = Pl.GetProjet() == Nom;
		Bouton(Cle(TEXT("projet")), bProjet ? TEXT("Ne plus garder ces objets") : TEXT("Garder ces objets à ma prochaine sortie"), Xb, Yd + 164.f, 460.f, 54.f, false, true, SurPlanque([Nom](UHotPointPlanque& P2) { P2.DemanderProjet(Nom); }), 23.f);
		Texte(bProjet ? TEXT("Tu les gardes au lieu de les vendre") : TEXT("Sinon le receleur les achète avec le reste"), Xb + 230.f, Yd + 246.f, 20.f, bProjet ? Accent : Faible, Normal, 0.5f, 450.f);
	}
}

void PlanqueBlanchir(UHotPointPlanque& Pl) const
{
	Panneau(CarX, CarY, CarL, CarH);
	EnTete(TEXT("BLANCHIR TON ARGENT"), CarX + 30.f, CarY + 44.f, 900.f, 40.f);
	Texte(TEXT("Tes sorties rapportent de l'argent sale. Soins, gilets et voitures se paient en argent propre."), CarX + 30.f, CarY + 106.f, 26.f, Doux, Normal, 0.f, CarL - 60.f);
	const int32 Sale = Salon->GetArgentSale(), Pct = Pl.FraisPct();
	const float Xc = CarX + CarL * 0.5f;
	Texte(TEXT("ARGENT SALE"), Xc - 380.f, CarY + 220.f, 28.f, Doux, Titre, 0.5f);
	Texte(Dollars(Sale), Xc - 380.f, CarY + 288.f, 76.f, Accent, Titre, 0.5f, 460.f);
	Texte(FString::Printf(TEXT("-%d %%"), Pct), Xc, CarY + 262.f, 44.f, Rouge, Titre, 0.5f);
	Ligne2({ { Xc - 70.f, CarY + 306.f }, { Xc + 70.f, CarY + 306.f }, { Xc + 48.f, CarY + 290.f } }, Doux, 3.f);
	Ligne2({ { Xc + 70.f, CarY + 306.f }, { Xc + 48.f, CarY + 322.f } }, Doux, 3.f);
	Texte(TEXT("ARGENT PROPRE"), Xc + 380.f, CarY + 220.f, 28.f, Doux, Titre, 0.5f);
	Texte(TEXT("+") + Dollars(static_cast<int64>(Sale) * (100 - Pct) / 100), Xc + 380.f, CarY + 288.f, 76.f, Vert, Titre, 0.5f, 460.f);
	Bouton(Cle(TEXT("blanchir"), 0), TEXT("500 $"), Xc - 470.f, CarY + 420.f, 260.f, 76.f, false, Sale >= 500, SurPlanque([](UHotPointPlanque& P2) { P2.DemanderBlanchir(500); }), 30.f);
	Bouton(Cle(TEXT("blanchir"), 1), TEXT("2 000 $"), Xc - 190.f, CarY + 420.f, 260.f, 76.f, false, Sale >= 2000, SurPlanque([](UHotPointPlanque& P2) { P2.DemanderBlanchir(2000); }), 30.f);
	Bouton(Cle(TEXT("blanchir"), 2), TEXT("TOUT BLANCHIR"), Xc + 100.f, CarY + 420.f, 370.f, 76.f, true, Sale >= 2, SurPlanque([](UHotPointPlanque& P2) { P2.DemanderBlanchir(MAX_int32); }), 36.f);
	Texte(TEXT("Une salle de blanchiment et la compétence Blanchisseur font baisser la part perdue."), Xc, CarY + 590.f, 24.f, Doux, Normal, 0.5f, CarL - 80.f);
}

void PlanqueLogement(UHotPointPlanque& Pl) const
{
	namespace Pq = HotPointPlanque;
	const UHotPointCarriere* Car = UHotPointCarriere::De(Canal->EtatJoueur);
	const int64 Fortune = Car ? Car->Richesse() : 0;
	const TArray<Pq::FLogement>& Tous = Pq::Logements();
	const float L = (CarL - 12.f * (Tous.Num() - 1)) / FMath::Max(1, Tous.Num());
	int32 Ici = 0;
	for (int32 I = 0; I < Tous.Num(); ++I) { Ici = Tous[I].Nom == Pl.Logement().Nom ? I : Ici; }
	for (int32 I = 0; I < Tous.Num(); ++I)
	{
		const Pq::FLogement& Q = Tous[I];
		const float X = CarX + I * (L + 12.f);
		const bool bIci = I == Ici, bPasse = I < Ici;
		Panneau(X, CarY, L, 230.f, bIci ? Accent : Trait, 10.f, bIci ? FondActif : FondCase, bIci ? 2.5f : 1.5f);
		Texte(Haut(Q.NomAffiche), X + L * 0.5f, CarY + 40.f, 34.f, bIci ? Accent : (bPasse ? Doux : Blanc), Titre, 0.5f, L - 30.f);
		Paragraphe(Q.Phrase, X + 20.f, CarY + 82.f, 21.f, Doux, L - 40.f, 2);
		Texte((Q.Installations > 20 ? FString(TEXT("Toutes")) : FString::Printf(TEXT("%d installations"), Q.Installations)) + (Q.Charges > 0 ? TEXT(" · ") + Dollars(Q.Charges) + TEXT(" par partie") : FString()), X + 20.f, CarY + 154.f, 22.f, Blanc, Gras, 0.f, L - 40.f);
		Texte(bIci ? FString(TEXT("Tu habites ici")) : (bPasse ? FString() : TEXT("Fortune ") + Dollars(Q.FortuneMin)), X + 20.f, CarY + 196.f, 22.f, bIci ? Accent : (Fortune >= Q.FortuneMin ? Vert : Faible), Gras, 0.f, L - 40.f);
	}
	// --- déménager
	const float Yb = CarY + 246.f, Hb = CarH - 246.f;
	Panneau(CarX, Yb, 720.f, Hb);
	EnTete(TEXT("DÉMÉNAGER"), CarX + 30.f, Yb + 40.f, 600.f, 34.f);
	if (const Pq::FLogement* Suite = Pl.LogementSuivant())
	{
		Texte(TEXT("Prochaine adresse : ") + Suite->NomAffiche, CarX + 30.f, Yb + 108.f, 28.f, Blanc, Gras, 0.f, 660.f);
		Jauge(FString::Printf(TEXT("Ta fortune : %s sur %s"), *Milliers(Fortune), *Dollars(Suite->FortuneMin)), CarX + 30.f, Yb + 160.f, 660.f, static_cast<float>(Fortune) / FMath::Max<int64>(1, Suite->FortuneMin));
		Texte(TEXT("Argent, voitures, réserve et travaux comptent dans ta fortune."), CarX + 30.f, Yb + 214.f, 21.f, Faible, Normal, 0.f, 660.f);
		FString Non;
		const bool bPeut = Pl.PeutDemenager(&Non);
		Bouton(Cle(TEXT("demenager")), TEXT("DÉMÉNAGER · ") + Dollars(Suite->Prix), CarX + 130.f, Yb + 262.f, 460.f, 82.f, true, bPeut, SurPlanque([](UHotPointPlanque& P2) { P2.DemanderDemenager(); }), 38.f);
		if (!bPeut) { Texte(HotPointUI::Majuscules(Non.Left(1)) + Non.Mid(1), CarX + 360.f, Yb + 376.f, 23.f, Doux, Normal, 0.5f, 640.f); }
	}
	else { Texte(TEXT("Tu as la plus belle adresse de la ville."), CarX + 360.f, Yb + 230.f, 28.f, Accent, Gras, 0.5f, 640.f); }
	// --- le butin gardé
	const float Xb = CarX + 744.f, Lb = CarL - 744.f;
	Panneau(Xb, Yb, Lb, Hb);
	EnTete(TEXT("GARDÉ POUR TES TRAVAUX"), Xb + 30.f, Yb + 40.f, 600.f, 34.f);
	const TArray<FHotPointStock>& Butin = Pl.GetButin();
	if (Butin.IsEmpty())
	{
		Paragraphe(TEXT("Choisis une installation qui demande un objet, et garde-le à ta prochaine sortie au lieu de le vendre."), Xb + 30.f, Yb + 150.f, 25.f, Doux, Lb - 60.f, 3);
	}
	for (int32 I = 0; I < Butin.Num() && I < 6; ++I)
	{
		const float Y = Yb + 86.f + I * 60.f;
		const FName Nom = Butin[I].Article;
		Texte(Pq::NomObjet(Nom), Xb + 30.f, Y + 26.f, 26.f, Blanc, Gras, 0.f, 360.f);
		Texte(FString::Printf(TEXT("×%d"), Butin[I].Quantite), Xb + 470.f, Y + 26.f, 26.f, Doux, Gras, 1.f);
		Bouton(Cle(TEXT("vendrebutin"), Nom), TEXT("Vendre ") + Dollars(Pl.PrixButin(Nom)), Xb + 500.f, Y + 2.f, Lb - 530.f, 48.f, false, true, SurPlanque([Nom](UHotPointPlanque& P2) { P2.DemanderVendre(Nom); }), 23.f);
	}
}
