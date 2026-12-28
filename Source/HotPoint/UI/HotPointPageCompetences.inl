// T13 (25/12) : l'onglet COMPÉTENCES du salon (fiche TASKS/T13-T15-competences-planque.md ; règles : Docs/GDD-COMPLET/06).
// Inclus DANS la classe SEcranLobby (HotPointEcranLobby.cpp). L'écran montre et demande (UHotPointCompetences) ; le serveur décide.
// Une compétence dont l'effet n'existe pas encore dans le jeu ne se montre pas. Maitre->Categorie : la branche ; Maitre->Article : la compétence.

/** Le message du serveur, sous la colonne de gauche */
void MotDuServeur(UHotPointEcranLobby& M, const FString& T, float Y) const
{
	if (M.MotOnglet != M.Onglet) { M.MotOnglet = M.Onglet; M.MotAvant = T; }
	if (!T.IsEmpty() && T != M.MotAvant) { Paragraphe(HotPointUI::Majuscules(T.Left(1)) + T.Mid(1), 46.f, Y, 22.f, Accent, 296.f, 4); }
}

/** Un bouton de la colonne de gauche (une sous-page) */
void Rubrique(const TCHAR* Quoi, int32 I, const FString& Nom, const FString& Droite, float Y, bool bIci) const
{
	const uint32 K = Cle(Quoi, I);
	Panneau(46.f, Y, 296.f, 66.f, bIci || EstTenue(K) ? Accent : Trait, 8.f, bIci ? FondActif : FondCase, bIci ? 2.5f : 1.5f);
	Texte(Nom, 70.f, Y + 33.f, 27.f, bIci ? Accent : Blanc, Gras, 0.f, Droite.IsEmpty() ? 250.f : 196.f);
	Texte(Droite, 322.f, Y + 33.f, 25.f, bIci ? Accent : Doux, Titre, 1.f);
	Zone(K, 46.f, Y, 296.f, 66.f, [this, I]() { if (Maitre.IsValid()) { Maitre->Categorie = I; Maitre->Article = NAME_None; Maitre->Feuille = 0; } });
}

/** Ce que ce rang donne, en une phrase par effet */
static FString EffetsAuRang(const HotPointCompetences::FCompetence& Q, int32 Rang)
{
	TArray<FString> L;
	for (const HotPointCompetences::FBonus& B : Q.Bonus)
	{
		if (Rang > 0 && B.Valeurs.IsValidIndex(Rang - 1) && B.Valeurs[Rang - 1] > 0.f) { L.Add(HotPointCompetences::Phrase(B.Effet, B.Valeurs[Rang - 1])); }
	}
	return FString::Join(L, TEXT(". "));
}

void PageCompetences(UHotPointEcranLobby& M) const
{
	namespace Co = HotPointCompetences;
	UHotPointCompetences* Mes = UHotPointCompetences::De(Canal->EtatJoueur);
	if (!Mes) { Texte(TEXT("Tes compétences arrivent…"), 960.f, 460.f, 34.f, Doux, Titre, 0.5f); return; }
	const bool bPolice = Salon->EstPolicier();
	TArray<const Co::FBranche*> Branches;
	for (const Co::FBranche& B : Co::Branches()) { if (B.bPolice == bPolice) { Branches.Add(&B); } }
	if (Branches.IsEmpty()) { return; }
	const int32 Ou = FMath::Clamp(M.Categorie, 0, Branches.Num() - 1);
	const int32 Libres = Mes->PointsLibres(bPolice);

	// --- à gauche : ses points, les branches, tout reprendre
	Panneau(46.f, CarY, 296.f, 128.f, Libres > 0 ? Accent : Trait);
	Texte(FString::FromInt(Libres), 100.f, CarY + 64.f, 84.f, Libres > 0 ? Accent : Faible, Titre, 0.5f, 90.f);
	Texte(Libres > 1 ? TEXT("points à placer") : TEXT("point à placer"), 160.f, CarY + 48.f, 24.f, Blanc, Gras, 0.f, 170.f);
	Texte(TEXT("+3 par niveau"), 160.f, CarY + 82.f, 21.f, Doux, Normal, 0.f, 170.f);
	float Y = CarY + 146.f;
	for (int32 I = 0; I < Branches.Num(); ++I)
	{
		Rubrique(TEXT("branche"), I, Branches[I]->NomAffiche, FString::FromInt(Mes->PointsDansBranche(Branches[I]->Nom)), Y, I == Ou);
		Y += 76.f;
	}
	const FName Reprendre(TEXT("REPRENDRE"));
	const int32 Prix = Mes->PrixReprise(bPolice), Mis = Mes->PointsMis(bPolice);
	const bool bSur = M.Article == Reprendre;
	TWeakObjectPtr<UHotPointCompetences> Lui(Mes);
	Bouton(Cle(TEXT("reprendre")), bSur ? TEXT("Clique encore : ") + (Prix > 0 ? Dollars(Prix) : FString(TEXT("gratuit"))) : FString(TEXT("Reprendre mes points")), 46.f, Y + 8.f, 296.f, 54.f, false,
		Mis > 0 && Salon->GetArgentPropre() >= Prix, EnDeuxClics(Reprendre, bSur, [Lui, bPolice]() { if (Lui.IsValid()) { Lui->DemanderReprendre(bPolice); } }), 23.f);
	if (Mis > 0 && !bSur) { Texte(Prix > 0 ? Dollars(Prix) + TEXT(" propres") : FString(TEXT("Gratuit cette fois")), 194.f, Y + 80.f, 20.f, Prix > 0 && Salon->GetArgentPropre() < Prix ? Rouge : Doux, Normal, 0.5f); }
	MotDuServeur(M, Mes->GetMessage(), Y + 116.f);

	// --- la branche
	const Co::FBranche& B = *Branches[Ou];
	const int32 Dedans = Mes->PointsDansBranche(B.Nom);
	const float Lt = Texte(Haut(B.NomAffiche), CarX, CarY + 24.f, 46.f, Blanc, Titre);
	Texte(B.Phrase, CarX + Lt + 28.f, CarY + 28.f, 25.f, Doux);
	const FName Role = Mes->Role(bPolice);
	if (const Co::FBranche* R = Co::Branche(Role)) { Texte(TEXT("Ton rôle : ") + R->Role, CarX + CarL, CarY + 28.f, 26.f, Accent, Gras, 1.f); }

	TArray<const Co::FCompetence*> Rangees[2];
	for (const Co::FCompetence& Q : Co::Toutes()) { if (Q.Branche == B.Nom && Q.bPret) { Rangees[Q.Porte() ? 1 : 0].Add(&Q); } }
	const Co::FCompetence* Vue = Co::Trouver(M.Article);
	if (!Vue || Vue->Branche != B.Nom || !Vue->bPret) { Vue = Rangees[0].Num() ? Rangees[0][0] : nullptr; }
	constexpr float L = 366.f, H = 190.f;
	for (int32 G = 0; G < 2; ++G)
	{
		const float Yr = G == 0 ? CarY + 62.f : CarY + 296.f;
		if (G == 1 && Rangees[1].Num() > 0)
		{
			const int32 Porte = Co::Porte(*Rangees[1][0]);
			const bool bOuverte = Dedans >= Porte;
			Boite(CarX, Yr - 27.f, CarL, 2.f, bOuverte ? Accent : Trait);
			const FString Dit = bOuverte ? FString(TEXT("  Ouvert  ")) : FString::Printf(TEXT("  S'ouvre avec %d points dans %s (%d mis)  "), Porte, *B.NomAffiche, Dedans);
			Boite(CarX + CarL * 0.5f - 250.f, Yr - 40.f, 500.f, 28.f, FLinearColor(0.f, 0.f, 0.f, 0.9f), 6.f);
			Texte(Dit, CarX + CarL * 0.5f, Yr - 26.f, 21.f, bOuverte ? Accent : Doux, Gras, 0.5f, 480.f);
		}
		for (int32 I = 0; I < Rangees[G].Num(); ++I)
		{
			const Co::FCompetence& Q = *Rangees[G][I];
			const float X = CarX + I * (L + 12.f);
			const int32 Rang = Mes->Rang(Q.Nom);
			const bool bPorteOk = Dedans >= Co::Porte(Q) || Rang > 0;
			const FName Nom = Q.Nom;
			Case(Cle(TEXT("competence"), Nom), X, Yr, L, H, &Q == Vue, [this, Nom]() { if (Maitre.IsValid()) { Maitre->Article = Nom; } });
			if (Q.Maitrise()) { Texte(TEXT("MAÎTRISE"), X + L - 20.f, Yr + 30.f, 19.f, Accent, Titre, 1.f); }
			Texte(Q.NomAffiche, X + 20.f, Yr + 30.f, 29.f, bPorteOk ? Blanc : Faible, Titre, 0.f, Q.Maitrise() ? 220.f : 325.f);
			for (int32 K = 0; K < Q.RangMax(); ++K)
			{
				const float Lp = Q.Maitrise() ? 326.f : 58.f;
				Boite(X + 20.f + K * 67.f, Yr + 54.f, Lp, 9.f, K < Rang ? Accent : FLinearColor(1.f, 1.f, 1.f, 0.15f), 3.f);
			}
			Paragraphe(EffetsAuRang(Q, FMath::Max(1, Rang)), X + 20.f, Yr + 88.f, 21.f, Rang > 0 ? Blanc : (bPorteOk ? Doux : Faible), L - 40.f, 3);
			const int32 Cout = Rang < Q.RangMax() ? Co::Cout(Q, Rang + 1) : 0;
			const FString Bas = Rang >= Q.RangMax() ? FString(TEXT("Au maximum")) : (!bPorteOk ? FString::Printf(TEXT("%d points dans la branche"), Co::Porte(Q)) : FString::Printf(TEXT("Rang %d : %d point%s"), Rang + 1, Cout, Cout > 1 ? TEXT("s") : TEXT("")));
			Texte(Bas, X + 20.f, Yr + H - 20.f, 20.f, Rang >= Q.RangMax() ? Accent : (bPorteOk && Cout <= Libres ? Vert : Faible), Gras, 0.f, L - 40.f);
		}
	}

	// --- celle qu'il regarde
	if (!Vue) { return; }
	const float Yd = CarY + 506.f, Hd = CarH - 506.f;
	Panneau(CarX, Yd, CarL, Hd, Accent);
	const int32 Rang = Mes->Rang(Vue->Nom);
	Texte(Haut(Vue->NomAffiche), CarX + 30.f, Yd + 42.f, 40.f, Blanc, Titre, 0.f, 700.f);
	Texte(Vue->Maitrise() ? (Rang > 0 ? TEXT("Acquise") : TEXT("Une seule fois")) : *FString::Printf(TEXT("Rang %d sur %d"), Rang, Vue->RangMax()), CarX + 950.f, Yd + 42.f, 25.f, Doux, Gras, 1.f);
	Texte(TEXT("Maintenant"), CarX + 30.f, Yd + 92.f, 21.f, Faible, Gras);
	Texte(Rang > 0 ? EffetsAuRang(*Vue, Rang) : FString(TEXT("Rien encore")), CarX + 170.f, Yd + 92.f, 25.f, Rang > 0 ? Blanc : Faible, Normal, 0.f, 800.f);
	if (Rang < Vue->RangMax())
	{
		Texte(TEXT("Ensuite"), CarX + 30.f, Yd + 142.f, 21.f, Faible, Gras);
		Texte(EffetsAuRang(*Vue, Rang + 1), CarX + 170.f, Yd + 142.f, 25.f, Accent, Gras, 0.f, 800.f);
		FString Non;
		const bool bPeut = Mes->PeutApprendre(Vue->Nom, &Non);
		const int32 Cout = Co::Cout(*Vue, Rang + 1);
		const FName Nom = Vue->Nom;
		Bouton(Cle(TEXT("apprendre")), FString::Printf(TEXT("APPRENDRE · %d POINT%s"), Cout, Cout > 1 ? TEXT("S") : TEXT("")), CarX + 1010.f, Yd + 54.f, 460.f, 82.f, true, bPeut,
			[Lui, Nom]() { if (Lui.IsValid()) { Lui->DemanderApprendre(Nom); } }, 38.f);
		if (!bPeut) { Texte(HotPointUI::Majuscules(Non.Left(1)) + Non.Mid(1), CarX + 1240.f, Yd + 166.f, 22.f, Doux, Normal, 0.5f, 450.f); }
	}
	else { Texte(TEXT("AU MAXIMUM"), CarX + 1240.f, Yd + 96.f, 38.f, Accent, Titre, 0.5f); }
}
