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

	const FBox2f Vue = E.VueVille;
	const FVector2f Part = Vue.GetSize();
	const FBox2f Cadre = HotPointGrandeCarte::Cadre(T);
	const FVector2f Coin = Cadre.Min;
	const float H = Cadre.GetSize().Y, L = Cadre.GetSize().X;
	const float Panneau = 290.f * S;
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
		const FVector2f Point = Ici(Place);
		if (!Cadre.IsInsideOrOn(Point)) { return; }
		FHotPointNomCarte& N = Noms.AddDefaulted_GetRef();
		N.Point = Point;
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
	const FVector2f Souris = Coin + E.SurvolVille * FVector2f(L, H);
	const FHotPointLieuCarte* Survol = nullptr;
	float Proche = FMath::Square(14.f * S);
	const float Grossissement = HotPointGrandeCarte::Fenetre().GetSize().X / Part.X;
	for (const FHotPointLieuCarte& Lieu : HotPointGrandeCarte::Lieux())
	{
		if (Lieu.bVoleurSeul && E.bPolice) { continue; }
		const FVector2f Point = Ici(Lieu.Place);
		if (!Cadre.IsInsideOrOn(Point)) { continue; }
		const float Distance = (Point - Souris).SizeSquared();
		if (Distance < Proche && Cadre.IsInsideOrOn(Souris)) { Survol = &Lieu; Proche = Distance; }
		// Les petites boutiques des Halles se découvrent en zoomant ou en les survolant.
		if (Lieu.Rang >= 3 && Grossissement < 1.8f)
		{
			const float R = 2.4f * S;
			P.Boite(Point.X - R, Point.Y - R, 2.f * R, 2.f * R, TeinteCarte(Lieu.Teinte), R, Encre, S);
			continue;
		}
		Ajouter(Lieu.Nom, Lieu.Place, Lieu.Rang == 1 ? 18.f : (Lieu.Rang == 2 ? 15.f : 13.f), TeinteCarte(Lieu.Teinte), Lieu.Rang == 1 ? 6.f : (Lieu.Rang == 2 ? 4.5f : 3.5f));
	}
	for (const TPair<FString, FVector2D>& Q : HotPointGrandeCarte::Quartiers())
	{
		// 01/01 (DA10) : la carte est en relief et en couleurs : les noms de quartier en blanc franc, cernés comme les lieux
		Ajouter(Q.Key, Q.Value, 21.f, Couleur(0xFF, 0xFF, 0xFF, 0.88f), 0.f);
	}
	HotPointGrandeCarte::Placer(Noms, FBox2f(Cadre.Min + FVector2f(6.f * S), Cadre.Max - FVector2f(6.f * S)));
	for (int32 I = 0; I < Noms.Num(); ++I)
	{
		const FMot& M = Mots[I];
		const float R = M.Rond * S;
		if (R > 0.f) { P.Boite(Noms[I].Point.X - R, Noms[I].Point.Y - R, 2.f * R, 2.f * R, M.Teinte, R, Encre, 1.5f * S); }
		if (!Noms[I].bLisible) { continue; }
		P.Texte(M.Texte, Noms[I].Coin.X, Noms[I].Coin.Y, M.Haut * S, M.Teinte, "BoldCondensed", 0, true);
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
	if (E.RepereCm.IsSet())
	{
		const FVector2f C = Ici(E.RepereCm.GetValue());
		const FPeintre Marque{ Sortie, Geo, Couche + 3 };
		const FVector2f DX(10.f * S, 0.f), DY(0.f, 12.f * S);
		const TArray<FVector2f> Losange = { C, C - DY + DX, C - DY * 2.f, C - DY - DX, C };
		Marque.Lignes(Losange, Encre, 7.f * S);
		Marque.Lignes(Losange, Couleur(255, 123, 75), 4.f * S);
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
	if (Survol)
	{
		const FPeintre Info{ Sortie, Geo, Couche + 5 };
		const FVector2f Point = Ici(Survol->Place);
		const FString Texte = FString::Printf(TEXT("%s   ·   %.0f m"), *Survol->Nom, FVector2D::Distance(E.MoiCm, Survol->Place) * .01);
		const float Largeur = Info.Mesure(Texte, 18.f * S, "BoldCondensed").X + 28.f * S;
		const float Gauche = FMath::Clamp(Point.X - Largeur * .5f, Cadre.Min.X + S, Cadre.Max.X - Largeur - S);
		const float Haut = Point.Y - Cadre.Min.Y > 62.f * S ? Point.Y - 56.f * S : Point.Y + 17.f * S;
		Info.Boite(Gauche, Haut, Largeur, 36.f * S, Encre, 5.f * S, Alerte, 1.f * S);
		Info.Texte(Texte, Gauche + 14.f * S, Haut + 7.f * S, 18.f * S, Blanc, "BoldCondensed");
		Info.Boite(Point.X - 6.f * S, Point.Y - 6.f * S, 12.f * S, 12.f * S, Alerte, 6.f * S, Encre, S);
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
	const float Zoom = HotPointGrandeCarte::Fenetre().GetSize().X / Part.X;
	const FLinearColor Corail = Couleur(255, 123, 75);
	const FString Cible = E.RepereCm.IsSet() ? FString::Printf(TEXT("MON REPÈRE    %.0f m"), FVector2D::Distance(E.MoiCm, E.RepereCm.GetValue()) * .01) : FString(TEXT("VILLE-NEUVE"));
	P.Texte(Cible, X, Cadre.Max.Y - 177.f * S, 19.f * S, E.RepereCm.IsSet() ? Corail : Or);
	P.Lignes({ FVector2f(X, Cadre.Max.Y - 149.f * S), FVector2f(X + Panneau, Cadre.Max.Y - 149.f * S) }, Voile(Blanc, .25f), S);
	P.Texte(FString::Printf(TEXT("Molette   Zoom  ×%.1f"), Zoom), X, Cadre.Max.Y - 140.f * S, 17.f * S, Blanc);
	P.Texte(TEXT("Glisser   Déplacer la carte"), X, Cadre.Max.Y - 119.f * S, 17.f * S, Blanc);
	P.Texte(TEXT("Clic gauche   Placer un repère"), X, Cadre.Max.Y - 98.f * S, 17.f * S, Blanc);
	P.Texte(TEXT("Clic droit   Effacer le repère"), X, Cadre.Max.Y - 77.f * S, 17.f * S, Doux);
	P.Texte(TEXT("LA PARTIE CONTINUE"), X, Cadre.Max.Y - 48.f * S, 15.f * S, Doux);
	P.Texte(FString::Printf(TEXT("%s : RANGER LA CARTE"), *E.ToucheCarte), X, Cadre.Max.Y - 28.f * S, 19.f * S, Blanc);
	return Couche + 6;
}
