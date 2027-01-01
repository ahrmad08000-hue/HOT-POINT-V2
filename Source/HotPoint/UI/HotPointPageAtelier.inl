// T16 : « ACCESSOIRES », sous-page d'ÉQUIPEMENT : l'atelier d'armes (fiche TASKS/T16-atelier-armes.md).
// Inclus DANS la classe SEcranLobby (HotPointEcranLobby.cpp). L'écran montre et demande (EHotPointDemandeLobby::Monter) ; le serveur décide.

/** La page d'ÉQUIPEMENT de l'atelier, et la catégorie des accessoires au marché et en réserve */
static constexpr int32 CategorieAtelier = 6;

/** Le nom à l'écran d'une arme (Data/Armes.csv), dans son camp */
static FString NomArme(FName Arme, bool bPolice)
{
	for (const FHotPointArticle& A : HotPointBoutique::Articles())
	{
		if (A.Categorie == EHotPointCategorieArticle::Arme && A.Objet == Arme && A.PourCamp(bPolice)) { return NomCourt(A); }
	}
	return Arme.ToString();
}

/** Les armes à lui qui acceptent un accessoire, une par modèle */
TArray<const FHotPointArticle*> ArmesAtelier() const
{
	const bool bPolice = Salon->EstPolicier();
	TArray<const FHotPointArticle*> R;
	TSet<FName> Vues;
	for (const FHotPointArticle& A : HotPointBoutique::Articles())
	{
		if (A.Categorie != EHotPointCategorieArticle::Arme || !A.PourCamp(bPolice) || !Tenable(A) || Vues.Contains(A.Objet) || Salon->Possede(A.Nom) <= 0) { continue; }
		if (!HotPointMods::Liste().ContainsByPredicate([&A](const HotPointMods::FMod& M) { return M.Armes.Contains(A.Objet); })) { continue; }
		Vues.Add(A.Objet);
		R.Add(&A);
	}
	return R;
}

/** Ce que vaut une arme avec ces accessoires */
struct FChiffresArme { float Degats = 0.f, Recul = 1.f, Bruit = 1.f, ViseeS = 0.f, Hanche = 0.f, EnVisant = 0.f, Chargeur = 0.f, RechargeS = 0.f; };

FChiffresArme Chiffres(FName Arme, const TArray<FName>& Mods) const
{
	FChiffresArme Res;
	const FHotPointEffetsMods E = HotPointMods::Cumuler(Mods);
	if (const TMap<FString, FString>* T = Ligne(TEXT("Data/Armes.csv"), TEXT("Name"), Arme))
	{
		Res.Degats = HotPointUI::Nombre(*T, TEXT("degats")) * E.Degats;
		Res.Chargeur = HotPointMods::Chargeur(FMath::RoundToInt(HotPointUI::Nombre(*T, TEXT("chargeur"))), E);
		Res.RechargeS = HotPointUI::Nombre(*T, TEXT("rechargement_s")) * E.Recharge;
	}
	FHotPointLigneArmeTir Tir;
	if (HotPointArmesDonnees::TrouverTir(Arme, Tir))
	{
		const float Somme = Tir.recul_vertical_deg + Tir.recul_horizontal_deg;
		Res.Recul = Somme > 0.f ? (Tir.recul_vertical_deg * E.ReculV + Tir.recul_horizontal_deg * E.ReculH) / Somme : 1.f;
		Res.ViseeS = Tir.visee_duree_s * E.MiseEnJoue;
		Res.Hanche = Tir.dispersion_hanche_deg * E.Hanche * E.Dispersion;
		Res.EnVisant = Tir.dispersion_visee_deg * E.Visee * E.Dispersion;
	}
	Res.Bruit = E.Bruit;
	return Res;
}

static FString Virgule(float V, int32 Decimales = 1)
{
	if (FMath::IsNearlyEqual(V, FMath::RoundToFloat(V), 0.005f)) { return FString::FromInt(FMath::RoundToInt(V)); }
	return FString::Printf(TEXT("%.*f"), Decimales, V).Replace(TEXT("."), TEXT(","));
}

/** Huit chiffres avant / après ; en vert ce qu'on gagne, en rouge ce qu'on perd */
void AvantApres(FName Arme, const TArray<FName>& Avant, const TArray<FName>& Apres, float X, float Y, float L) const
{
	const FChiffresArme A = Chiffres(Arme, Avant), B = Chiffres(Arme, Apres);
	static constexpr float Pas = 44.f;
	auto Rang = [this, X, Y, L](int32 I, const TCHAR* Nom, const FString& Valeur, float Part, float Reference)
	{
		JaugeComparee(Nom, Valeur, X, Y + I * Pas, L, Part, Reference);
	};
	auto Ecart = [](float Facteur) { return FMath::IsNearlyEqual(Facteur, 1.f, 0.005f) ? FString(TEXT("normal")) : FString::Printf(TEXT("%+.0f %%"), (Facteur - 1.f) * 100.f); };
	const float Base = FMath::Max(1.f, Chiffres(Arme, {}).Degats);
	Rang(0, TEXT("Dégâts"), Virgule(B.Degats), B.Degats / Base * 0.7f, A.Degats / Base * 0.7f);
	Rang(1, TEXT("Recul"), Ecart(B.Recul), 1.5f - B.Recul, 1.5f - A.Recul);
	Rang(2, TEXT("Bruit du coup"), Ecart(B.Bruit), 1.3f - B.Bruit, 1.3f - A.Bruit);
	Rang(3, TEXT("Mise en joue"), Virgule(B.ViseeS, 2) + TEXT(" s"), 1.f - B.ViseeS, 1.f - A.ViseeS);
	// la dispersion : la barre dit la précision (plus long = plus précis)
	const float Large = FMath::Max(0.1f, Chiffres(Arme, {}).Hanche), Serre = FMath::Max(0.1f, Chiffres(Arme, {}).EnVisant);
	Rang(4, TEXT("Écart à la hanche"), Virgule(B.Hanche) + TEXT("°"), 1.5f - B.Hanche / Large, 1.5f - A.Hanche / Large);
	Rang(5, TEXT("Écart en visant"), Virgule(B.EnVisant, 2) + TEXT("°"), 1.5f - B.EnVisant / Serre, 1.5f - A.EnVisant / Serre);
	Rang(6, TEXT("Chargeur"), Virgule(B.Chargeur), B.Chargeur / 150.f, A.Chargeur / 150.f);
	Rang(7, TEXT("Rechargement"), Virgule(B.RechargeS) + TEXT(" s"), 1.f - B.RechargeS / 7.f, 1.f - A.RechargeS / 7.f);
}

void PageAtelier(UHotPointEcranLobby& M) const
{
	const bool bPolice = Salon->EstPolicier();
	Panneau(350.f, 114.f, 1000.f, 740.f);
	Panneau(1370.f, 114.f, 520.f, 740.f);
	EnTete(TEXT("ATELIER D'ARMES"), 378.f, 152.f, 620.f, 38.f);
	const int32 Places = Salon->PlacesEtabli();
	const TCHAR* Lieu = bPolice ? TEXT("au commissariat") : TEXT("dans ta planque");
	Texte(Places > 0 ? FString::Printf(TEXT("Ton établi monte %d accessoire%s par arme, un par emplacement."), Places, Places > 1 ? TEXT("s") : TEXT(""))
		: FString::Printf(TEXT("Construis d'abord l'établi %s pour monter des accessoires."), Lieu), 378.f, 200.f, 23.f, Places > 0 ? Doux : Accent, Normal, 0.f, 720.f);
	Bouton(Cle(TEXT("atelier_etabli")), Places >= 3 ? TEXT("L'ÉTABLI") : (Places > 0 ? TEXT("AMÉLIORER L'ÉTABLI") : TEXT("CONSTRUIRE L'ÉTABLI")), 1080.f, 130.f, 248.f, 52.f, Places == 0, true,
		[this]() { Aller(EHotPointOngletLobby::Planque); }, 22.f);

	const TArray<const FHotPointArticle*> Armes = ArmesAtelier();
	const FHotPointArticle* Arme = nullptr;
	const FHotPointArticle* Emportee = HotPointBoutique::Trouver(Salon->GetChoix().Arme);
	const FName Voulue = !M.ArmeAtelier.IsNone() ? M.ArmeAtelier : (Emportee ? Emportee->Objet : FName(TEXT("PISTOLET")));
	for (const FHotPointArticle* A : Armes) { if (A->Objet == Voulue) { Arme = A; } }
	if (!Arme && Armes.Num() > 0) { Arme = Armes[0]; }
	if (!Arme)
	{
		Texte(TEXT("Aucune arme à équiper pour l'instant."), 850.f, 460.f, 30.f, Doux, Normal, 0.5f);
		return;
	}
	const FName Id = Arme->Objet;
	const TArray<FName> Montes = Salon->ModsDe(Id);

	for (int32 I = 0; I < Armes.Num() && I < 10; ++I)
	{
		const FHotPointArticle& A = *Armes[I];
		const FName Objet = A.Objet;
		const float X = 372.f + (I % 5) * 192.f, Y = 228.f + (I / 5) * 92.f;
		Case(Cle(TEXT("atelier_arme"), Objet), X, Y, 184.f, 84.f, Objet == Id, [this, Objet]() { if (Maitre.IsValid()) { Maitre->ArmeAtelier = Objet; Maitre->Article = NAME_None; } });
		DessinArticle(A, X + 32.f, Y + 5.f, 120.f, 50.f, Blanc);
		const int32 Nb = Salon->ModsDe(Objet).Num();
		Texte(NomCourt(A) + (Nb > 0 ? FString::Printf(TEXT(" · %d"), Nb) : FString()), X + 92.f, Y + 68.f, 19.f, Nb > 0 ? Accent : Blanc, Gras, 0.5f, 172.f);
	}

	// les trois emplacements : ce qui se monte sur CETTE arme
	const HotPointMods::FMod* Choisi = HotPointMods::Trouver(M.Article);
	if (Choisi && !Choisi->Armes.Contains(Id)) { Choisi = nullptr; }
	const HotPointMods::EEmplacement Emplacements[] = { HotPointMods::EEmplacement::Bouche, HotPointMods::EEmplacement::Optique, HotPointMods::EEmplacement::Crosse };
	const TCHAR* const Titres[] = { TEXT("BOUCHE DU CANON"), TEXT("VISÉE"), TEXT("CROSSE ET CHARGEUR") };
	for (int32 C0 = 0; C0 < 3; ++C0)
	{
		const float X = 372.f + C0 * 322.f;
		Texte(Titres[C0], X, 428.f, 25.f, Blanc, Titre, 0.f, 312.f);
		Boite(X, 446.f, 312.f, 2.f, Trait);
		int32 R = 0;
		for (const HotPointMods::FMod& Mod : HotPointMods::Liste())
		{
			const FHotPointArticle* A = HotPointBoutique::Trouver(Mod.Nom);
			if (Mod.Emplacement != Emplacements[C0] || !Mod.Armes.Contains(Id) || !A || !A->PourCamp(bPolice)) { continue; }
			const float Y = 456.f + R++ * 54.f;
			const FName Nom = Mod.Nom;
			const bool bMonte = Montes.Contains(Nom), bNiveau = Salon->GetNiveau(bPolice) >= A->NiveauPour(bPolice);
			const int32 Libres = Salon->Possede(Nom);
			Case(Cle(TEXT("atelier_mod"), Nom), X, Y, 312.f, 50.f, Choisi == &Mod, [this, Nom]() { if (Maitre.IsValid()) { Maitre->Article = Nom; } });
			if (bMonte) { Boite(X, Y + 8.f, 5.f, 34.f, Vert); }
			DessinArticle(*A, X + 10.f, Y + 5.f, 46.f, 40.f, bMonte || Libres > 0 || bNiveau ? Blanc : Faible);
			Texte(NomCourt(*A), X + 64.f, Y + 25.f, 20.f, bMonte ? Vert : (Libres > 0 || bNiveau ? Blanc : Faible), Gras, 0.f, 160.f);
			const FString Marque = bMonte ? FString(TEXT("Monté")) : (Libres > 0 ? FString::Printf(TEXT("× %d"), Libres) : (bNiveau ? Dollars(Salon->PrixPour(*A)) : HotPointCarriereTables::LibelleNiveau(bPolice, A->NiveauPour(bPolice))));
			Texte(Marque, X + 302.f, Y + 25.f, bMonte || bNiveau || Libres > 0 ? 20.f : 17.f, bMonte ? Vert : (Libres > 0 ? Accent : (bNiveau ? Doux : Faible)), Gras, 1.f, 96.f);
		}
		if (R == 0) { Texte(TEXT("Rien sur cette arme"), X, 486.f, 20.f, Faible); }
	}

	// à droite : l'arme, et ce que ça change
	Texte(GrandNom(*Arme), 1630.f, 154.f, 36.f, Blanc, Titre, 0.5f, 490.f);
	if (!Presenter(M, *Arme, 1430.f, 172.f, 400.f, Blanc)) { DessinArticle(*Arme, 1470.f, 190.f, 320.f, 190.f, Blanc); }
	TArray<FName> Avant, Apres = Montes;
	FString Titre2 = Montes.Num() > 0 ? FString(TEXT("Avec tes accessoires")) : FString(TEXT("Arme nue"));
	const FHotPointArticle* ArticleChoisi = Choisi ? HotPointBoutique::Trouver(Choisi->Nom) : nullptr;
	if (ArticleChoisi)
	{
		if (Montes.Contains(Choisi->Nom))
		{
			Avant = Montes;
			Avant.Remove(Choisi->Nom);
			Titre2 = TEXT("Monté : ") + NomCourt(*ArticleChoisi);
		}
		else
		{
			Avant = Montes;
			Apres.RemoveAll([Choisi](FName N) { const HotPointMods::FMod* X = HotPointMods::Trouver(N); return X && X->Emplacement == Choisi->Emplacement; });
			Apres.Add(Choisi->Nom);
			Titre2 = TEXT("Avec : ") + NomCourt(*ArticleChoisi);
		}
	}
	Texte(Titre2, 1394.f, 428.f, 22.f, Accent, Gras, 0.f, 470.f);
	AvantApres(Id, Avant, Apres, 1394.f, 462.f, 470.f);

	if (!ArticleChoisi)
	{
		Texte(TEXT("Choisis un accessoire pour voir ce qu'il change."), 1630.f, 900.f, 22.f, Doux, Normal, 0.5f, 500.f);
		return;
	}
	Texte(Choisi->Phrase, 1630.f, 830.f, 19.f, Doux, Normal, 0.5f, 490.f);
	const FName Mod = Choisi->Nom;
	const FName Demandee = FName(*(Id.ToString() + TEXT("|") + Mod.ToString()));
	if (Montes.Contains(Mod))
	{
		Bouton(Cle(TEXT("atelier_action")), TEXT("DÉMONTER"), 1430.f, 866.f, 400.f, 72.f, false, true, Demande(EHotPointDemandeLobby::Demonter, Demandee), 36.f);
	}
	else if (Salon->Possede(Mod) > 0)
	{
		FString Pourquoi;
		const bool bPeut = Salon->PeutMonter(Id, Mod, Pourquoi);
		Bouton(Cle(TEXT("atelier_action")), TEXT("MONTER"), 1430.f, 866.f, 400.f, 72.f, true, bPeut, Demande(EHotPointDemandeLobby::Monter, Demandee), 40.f);
		if (!bPeut) { Texte(HotPointUI::Majuscules(Pourquoi.Left(1)) + Pourquoi.Mid(1), 1630.f, 966.f, 21.f, Rouge, Gras, 0.5f, 520.f); }
	}
	else if (Salon->GetNiveau(bPolice) >= ArticleChoisi->NiveauPour(bPolice))
	{
		const int32 Prix = Salon->PrixPour(*ArticleChoisi), Bourse = ArticleChoisi->bSale ? Salon->GetArgentSale() : Salon->GetArgentPropre();
		Bouton(Cle(TEXT("atelier_action")), TEXT("ACHETER · ") + Dollars(Prix), 1430.f, 866.f, 400.f, 72.f, true, Bourse >= Prix, Demande(EHotPointDemandeLobby::Acheter, Mod), 34.f);
		if (Bourse < Prix) { Texte((ArticleChoisi->bSale ? TEXT("Il te manque (argent sale) ") : TEXT("Il te manque ")) + Dollars(Prix - Bourse), 1630.f, 966.f, 21.f, Rouge, Gras, 0.5f, 520.f); }
	}
	else
	{
		Bouton(Cle(TEXT("atelier_action")), HotPointUI::Majuscules(HotPointCarriereTables::LibelleNiveau(bPolice, ArticleChoisi->NiveauPour(bPolice))), 1430.f, 866.f, 400.f, 72.f, false, false, []() {}, 28.f);
	}
}

/** Au marché : où se monte l'accessoire et sur quelles armes ; rend la hauteur prise */
float FicheMod(const FHotPointArticle& A, float X, float Y, float L) const
{
	const HotPointMods::FMod* Mod = HotPointMods::Trouver(A.Objet);
	if (!Mod) { return 0.f; }
	const TCHAR* const Ou[] = { TEXT("À la bouche du canon"), TEXT("Sur le dessus, pour viser"), TEXT("Crosse, poignée ou chargeur") };
	Texte(Ou[static_cast<int32>(Mod->Emplacement)], X, Y, 25.f, Blanc, Gras, 0.f, L);
	Texte(TEXT("Se monte sur :"), X, Y + 40.f, 21.f, Doux);
	for (int32 I = 0; I < Mod->Armes.Num() && I < 8; ++I)
	{
		Texte(NomArme(Mod->Armes[I], Salon->EstPolicier()), X + (I % 2) * L * 0.5f, Y + 74.f + (I / 2) * 30.f, 20.f, Blanc, Normal, 0.f, L * 0.5f - 12.f);
	}
	return 74.f + FMath::DivideAndRoundUp(FMath::Min(Mod->Armes.Num(), 8), 2) * 30.f;
}
