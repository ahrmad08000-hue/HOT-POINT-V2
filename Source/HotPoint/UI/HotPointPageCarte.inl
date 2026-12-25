// T89 : le dessin de la carte de la ville (touche M). Inclus dans UI/HotPointInterfaceJeu.cpp, après FPeintre.
// À gauche la ville, le nord en haut, avec le nom de chaque lieu ; à droite l'heure, où je suis, les sorties, ce que veulent dire les couleurs.

FLinearColor TeinteCarte(const FName Teinte)
{
	if (Teinte == TEXT("OR")) { return Couleur(0xFF, 0xC8, 0x3D); }
	if (Teinte == TEXT("BLEU")) { return Couleur(0x5C, 0xB4, 0xFF); }
	if (Teinte == TEXT("VERT")) { return Couleur(0x3D, 0xDC, 0x84); }
	return Couleur(0xE6, 0xEB, 0xF5);
}

int32 PeindreGrandeCarte(const FHotPointEtatInterface& E, FSlateWindowElementList& Sortie, const FGeometry& Ecran, const FGeometry& Geo, int32 Couche)
{
	const FVector2f TE = Ecran.GetLocalSize();
	const FVector2f T = Geo.GetLocalSize();
	const float S = FMath::Min(T.Y / 900.f, T.X / 1600.f);
	const FPeintre Fond0{ Sortie, Ecran, Couche };
	const FPeintre P{ Sortie, Geo, Couche + 2 };
	Fond0.Boite(0.f, 0.f, TE.X, TE.Y, FLinearColor(0.012f, 0.016f, 0.028f, 0.95f));

	const FBox2f Vue = HotPointGrandeCarte::Fenetre();
	const FVector2f Part = Vue.GetSize();
	const float H = 800.f * S;
	const float L = H * Part.X / Part.Y;
	const float Panneau = 290.f * S;
	const FVector2f Coin((T.X - L - Panneau - 24.f * S) * 0.5f, (T.Y - H) * 0.5f);
	const FBox2f Cadre(Coin, Coin + FVector2f(L, H));
	const auto Ici = [&](const FVector2D& PlaceCm)
	{
		return Coin + (HotPointGrandeCarte::DansImage(PlaceCm, E.CarteOrigineCm, E.CarteCoteCm) - Vue.Min) / Part * FVector2f(L, H);
	};
	Sortie.PushClip(FSlateClippingZone(Geo.ToPaintGeometry(FVector2f(L, H), FSlateLayoutTransform(Coin))));
	FSlateDrawElement::MakeBox(Sortie, Couche + 1, Geo.ToPaintGeometry(FVector2f(L, H), FSlateLayoutTransform(Coin)), E.ImageVille, ESlateDrawEffect::None, FLinearColor::White);

	// où la police cherche (ce que le serveur a envoyé à ce joueur, comme sur la mini-carte)
	for (int32 I = 0; I < E.PisteCentreCm.Num() && I < E.PisteRayonCm.Num() && I < E.PisteTeinte.Num(); ++I)
	{
		const FVector2f C = Ici(E.PisteCentreCm[I]);
		const float R = FMath::Max(5.f * S, E.PisteRayonCm[I] / E.CarteCoteCm / Part.X * L);
		TArray<FVector2f> Rond;
		for (int32 K = 0; K <= 64; ++K)
		{
			const float A = 2.f * UE_PI * K / 64.f;
			Rond.Add(C + FVector2f(FMath::Cos(A), FMath::Sin(A)) * R);
		}
		P.Boite(C.X - R, C.Y - R, 2.f * R, 2.f * R, Voile(E.PisteTeinte[I], 0.16f), R);
		P.Lignes(Rond, E.PisteTeinte[I], 2.5f * S);
	}

	// les noms : d'abord les sorties ouvertes, puis les lieux du plus grand au plus petit, puis les quartiers
	struct FMot { FString Texte; float Haut; FLinearColor Teinte; float Rond; };
	TArray<FMot> Mots;
	TArray<FHotPointNomCarte> Noms;
	const auto Ajouter = [&](const FString& Texte, const FVector2D& Place, float Haut, const FLinearColor& Teinte, float Rond)
	{
		FHotPointNomCarte& N = Noms.AddDefaulted_GetRef();
		N.Point = Ici(Place);
		N.Taille = P.Mesure(Texte, Haut * S, "BoldCondensed");
		N.Ecart = Rond > 0.f ? Rond * S + 2.f * S : 0.f;
		N.bCentre = Rond <= 0.f;
		Mots.Add({ Texte, Haut, Teinte, Rond });
	};
	for (const FHotPointMarqueExtraction& X : E.Extractions)
	{
		const TCHAR* Quoi = X.Genre == EHotPointGenreSortie::NavetteAttendue ? TEXT("NAVETTE DANS") : X.Genre == EHotPointGenreSortie::NavetteLa ? TEXT("NAVETTE LÀ")
			: X.Genre == EHotPointGenreSortie::FourgonEnRoute ? TEXT("FOURGON DANS") : X.Genre == EHotPointGenreSortie::FourgonLa ? TEXT("FOURGON LÀ") : TEXT("EXTRACTION");
		Ajouter(FString::Printf(TEXT("%s %d:%02d"), Quoi, X.ResteS / 60, X.ResteS % 60), X.PlaceCm, 18.f, X.bEnCours ? Danger : (X.bZone ? Bleu : Vert), 10.f);
	}
	for (const FHotPointLieuCarte& Lieu : HotPointGrandeCarte::Lieux())
	{
		if (Lieu.bVoleurSeul && E.bPolice) { continue; }
		Ajouter(Lieu.Nom, Lieu.Place, Lieu.Rang == 1 ? 18.f : (Lieu.Rang == 2 ? 15.f : 13.f), TeinteCarte(Lieu.Teinte), Lieu.Rang == 1 ? 6.f : (Lieu.Rang == 2 ? 4.5f : 3.5f));
	}
	for (const TPair<FString, FVector2D>& Q : HotPointGrandeCarte::Quartiers())
	{
		Ajouter(Q.Key, Q.Value, 21.f, Couleur(0xC9, 0xD1, 0xE0, 0.42f), 0.f);
	}
	HotPointGrandeCarte::Placer(Noms, FBox2f(Cadre.Min + FVector2f(6.f * S), Cadre.Max - FVector2f(6.f * S)));
	for (int32 I = 0; I < Noms.Num(); ++I)
	{
		const FMot& M = Mots[I];
		const float R = M.Rond * S;
		if (R > 0.f) { P.Boite(Noms[I].Point.X - R, Noms[I].Point.Y - R, 2.f * R, 2.f * R, M.Teinte, R, Encre, 1.5f * S); }
		P.Texte(M.Texte, Noms[I].Coin.X, Noms[I].Coin.Y, M.Haut * S, M.Teinte, "BoldCondensed", 0, R > 0.f);
	}
	// les médecins clandestins (voleurs) : mêmes croix que la mini-carte
	const auto Croix = [&P, S](const FVector2f& C, const FLinearColor& Teinte)
	{
		const float D = 7.f * S;
		P.Boite(C.X - D - 2.f * S, C.Y - D - 2.f * S, 2.f * D + 4.f * S, 2.f * D + 4.f * S, Encre, 3.f * S);
		P.Boite(C.X - D, C.Y - D * 0.33f, 2.f * D, D * 0.66f, Teinte, 1.f * S);
		P.Boite(C.X - D * 0.33f, C.Y - D, D * 0.66f, 2.f * D, Teinte, 1.f * S);
	};
	for (int32 I = 0; I < E.MedecinsCarte.Num() && I < E.MedecinsCarteEtat.Num(); ++I)
	{
		Croix(Ici(FVector2D(E.MedecinsCarte[I])), E.MedecinsCarteEtat[I] == 0 ? Couleur(0x3D, 0xDC, 0x84) : (E.MedecinsCarteEtat[I] == 1 ? Couleur(0xFF, 0xB0, 0x3D) : Couleur(0x9A, 0x9A, 0x9A)));
	}
	// moi : la flèche tourne avec le personnage
	{
		const FPeintre PM{ Sortie, Geo, Couche + 4 };
		const FVector2f C = Ici(E.MoiCm);
		const float R = FMath::DegreesToRadians(E.CapPerso);
		const auto Tourne = [&](float X, float Y) { return C + FVector2f(X * FMath::Cos(R) - Y * FMath::Sin(R), X * FMath::Sin(R) + Y * FMath::Cos(R)) * 1.25f * S; };
		const TArray<FVector2f> Fleche = { Tourne(0, -11), Tourne(9, 10), Tourne(0, 5), Tourne(-9, 10), Tourne(0, -11) };
		PM.Lignes(Fleche, Encre, 7.f * S);
		PM.Lignes({ Tourne(0, -9), Tourne(0, 4) }, Alerte, 8.f * S);
		PM.Lignes(Fleche, Alerte, 3.5f * S);
	}
	Sortie.PopClip();
	P.Lignes({ Cadre.Min, FVector2f(Cadre.Max.X, Cadre.Min.Y), Cadre.Max, FVector2f(Cadre.Min.X, Cadre.Max.Y), Cadre.Min }, Couleur(0xFF, 0xC8, 0x3D, 0.55f), 2.f * S);

	// ---- le panneau de droite
	const float X = Cadre.Max.X + 24.f * S;
	float Y = Cadre.Min.Y;
	const FLinearColor Or = Couleur(0xFF, 0xC8, 0x3D);
	if (!E.Chrono.IsEmpty())
	{
		P.Texte(E.Chrono, X, Y - 8.f * S, 44.f * S, Blanc);
		Y += 48.f * S;
		P.Texte(E.MomentTexte, X, Y, 18.f * S, Or);
		Y += 24.f * S;
		P.Texte(E.Prochain, X, Y, 16.f * S, Doux);
		Y += 40.f * S;
	}
	P.Texte(TEXT("TU ES ICI"), X, Y, 15.f * S, Doux);
	P.Texte(E.Quartier.IsEmpty() ? FString(TEXT("HORS DES QUARTIERS")) : HotPointUI::Majuscules(E.Quartier), X, Y + 18.f * S, 22.f * S, Alerte);
	Y += 66.f * S;
	if (!E.Extractions.IsEmpty())
	{
		P.Texte(E.Extractions[0].Genre == EHotPointGenreSortie::Depart ? TEXT("SORTIES OUVERTES") : TEXT("SORTIR DE LA VILLE"), X, Y, 15.f * S, Doux);
		Y += 20.f * S;
		for (const FHotPointMarqueExtraction& M : E.Extractions)
		{
			const FString Heure = M.Genre == EHotPointGenreSortie::Depart ? FString() : FString::Printf(TEXT(" · %s%d:%02d"),
				M.Genre == EHotPointGenreSortie::NavetteLa || M.Genre == EHotPointGenreSortie::FourgonLa ? TEXT("LÀ ") : TEXT(""), M.ResteS / 60, M.ResteS % 60);
			P.Texte(HotPointUI::Majuscules(M.Nom) + Heure, X, Y, 19.f * S, M.bEnCours ? Danger : (M.bZone ? Bleu : Vert));
			P.Texte(FString::Printf(TEXT("%.0f m"), FVector2D::Distance(M.PlaceCm, E.MoiCm) * 0.01), X + Panneau, Y, 19.f * S, Blanc, "BoldCondensed", 2);
			Y += 25.f * S;
		}
		Y += 20.f * S;
	}
	const auto Legende = [&](const TCHAR* Texte, const FLinearColor& Teinte)
	{
		P.Boite(X + 2.f * S, Y + 5.f * S, 11.f * S, 11.f * S, Teinte, 5.5f * S, Encre, 1.f * S);
		P.Texte(Texte, X + 24.f * S, Y, 17.f * S, Blanc);
		Y += 25.f * S;
	};
	Legende(TEXT("Gros butin"), TeinteCarte(TEXT("OR")));
	Legende(TEXT("Commerces et repères"), TeinteCarte(TEXT("BLANC")));
	Legende(TEXT("Police"), TeinteCarte(TEXT("BLEU")));
	if (!E.bPolice) { Legende(TEXT("Planque"), TeinteCarte(TEXT("VERT"))); }
	if (!E.MedecinsCarte.IsEmpty())
	{
		Croix(FVector2f(X + 8.f * S, Y + 11.f * S), Couleur(0x3D, 0xDC, 0x84));
		P.Texte(TEXT("Médecin clandestin"), X + 24.f * S, Y, 17.f * S, Blanc);
	}
	P.Texte(TEXT("LA PARTIE CONTINUE"), X, Cadre.Max.Y - 48.f * S, 15.f * S, Doux);
	P.Texte(FString::Printf(TEXT("%s : RANGER LA CARTE"), *E.ToucheCarte), X, Cadre.Max.Y - 28.f * S, 19.f * S, Blanc);
	return Couche + 6;
}
