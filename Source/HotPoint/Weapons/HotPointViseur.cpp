// L'écran du tireur : voir HotPointViseur.h

#include "Weapons/HotPointViseur.h"
#include "Weapons/HotPointArmesVisuel.h"
#include "Fonts/SlateFontInfo.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

#define LOCTEXT_NAMESPACE "HotPointArmes"

void SHotPointViseur::Construct(const FArguments& Arguments)
{
	Visuel = Arguments._Visuel;
	SetVisibility(EVisibility::HitTestInvisible);
}

namespace
{
	void Trait(FSlateWindowElementList& Elements, int32 Couche, const FGeometry& G, const FVector2D& A, const FVector2D& B, const FLinearColor& Couleur, float Epaisseur)
	{
		TArray<FVector2D> Points{ A, B };
		FSlateDrawElement::MakeLines(Elements, Couche, G.ToPaintGeometry(), Points, ESlateDrawEffect::None, Couleur, true, Epaisseur);
	}

	/** Un trait blanc bordé de noir (lisible sur tous les fonds) */
	void TraitBorde(FSlateWindowElementList& Elements, int32 Couche, const FGeometry& G, const FVector2D& A, const FVector2D& B, const FLinearColor& Couleur, float Opacite)
	{
		Trait(Elements, Couche, G, A, B, FLinearColor(0.f, 0.f, 0.f, 0.55f * Opacite), 4.f);
		Trait(Elements, Couche + 1, G, A, B, Couleur.CopyWithNewOpacity(Couleur.A * Opacite), 2.f);
	}

	void Texte(FSlateWindowElementList& Elements, int32 Couche, const FGeometry& G, const FVector2D& Ou, const FText& T, int32 Taille, const FLinearColor& Couleur)
	{
		const FSlateFontInfo Police = FCoreStyle::GetDefaultFontStyle("Bold", Taille);
		// ombre puis texte
		FSlateDrawElement::MakeText(Elements, Couche, G.ToPaintGeometry(FVector2D(600.0, 80.0), FSlateLayoutTransform(Ou + FVector2D(2.0, 2.0))), T, Police, ESlateDrawEffect::None, FLinearColor(0.f, 0.f, 0.f, 0.7f));
		FSlateDrawElement::MakeText(Elements, Couche + 1, G.ToPaintGeometry(FVector2D(600.0, 80.0), FSlateLayoutTransform(Ou)), T, Police, ESlateDrawEffect::None, Couleur);
	}
}

int32 SHotPointViseur::OnPaint(const FPaintArgs& Args, const FGeometry& Geometrie, const FSlateRect& Decoupe, FSlateWindowElementList& Elements,
	int32 Couche, const FWidgetStyle& Style, bool bParentActif) const
{
	const UHotPointArmesVisuel* V = Visuel.Get();
	if (!V)
	{
		return Couche;
	}
	const FHotPointEtatViseur& E = V->GetEtatViseur();
	if (!E.bVisible)
	{
		return Couche;
	}
	const FVector2D Taille = Geometrie.GetLocalSize();
	const FVector2D Centre = Taille * 0.5;
	const FLinearColor Blanc(1.f, 1.f, 1.f, 0.9f);
	const FLinearColor Orange(1.f, 0.55f, 0.1f, 1.f);
	const FSlateBrush* Plein = FCoreStyle::Get().GetBrush("WhiteBrush");

	// la lunette : tout noir sauf un disque, avec une croix fine
	if (E.bLunette)
	{
		const double Rayon = Taille.Y * 0.42;
		const double Gauche = Centre.X - Rayon;
		const double Droite = Centre.X + Rayon;
		const FLinearColor Noir(0.f, 0.f, 0.f, 1.f);
		FSlateDrawElement::MakeBox(Elements, Couche, Geometrie.ToPaintGeometry(FVector2D(FMath::Max(0.0, Gauche), Taille.Y), FSlateLayoutTransform(FVector2D::ZeroVector)), Plein, ESlateDrawEffect::None, Noir);
		FSlateDrawElement::MakeBox(Elements, Couche, Geometrie.ToPaintGeometry(FVector2D(FMath::Max(0.0, Taille.X - Droite), Taille.Y), FSlateLayoutTransform(FVector2D(Droite, 0.0))), Plein, ESlateDrawEffect::None, Noir);
		// les coins du carré central, couverts par un anneau épais
		TArray<FVector2D> Anneau;
		const double RayonAnneau = Rayon + Taille.Y * 0.2;
		for (int32 I = 0; I <= 72; ++I)
		{
			const double A = 2.0 * PI * I / 72.0;
			Anneau.Add(Centre + FVector2D(FMath::Cos(A), FMath::Sin(A)) * RayonAnneau);
		}
		FSlateDrawElement::MakeLines(Elements, Couche, Geometrie.ToPaintGeometry(), Anneau, ESlateDrawEffect::None, Noir, true, static_cast<float>(Taille.Y * 0.4));
		Trait(Elements, Couche + 1, Geometrie, Centre - FVector2D(Rayon, 0.0), Centre + FVector2D(Rayon, 0.0), FLinearColor(0.f, 0.f, 0.f, 0.9f), 1.5f);
		Trait(Elements, Couche + 1, Geometrie, Centre - FVector2D(0.0, Rayon), Centre + FVector2D(0.0, Rayon), FLinearColor(0.f, 0.f, 0.f, 0.9f), 1.5f);
	}
	else if (E.bArmeAFeu && !E.bVisee)
	{
		// le réticule : 4 traits qui s'écartent avec la dispersion
		const double Ecart = 6.0 + E.DispersionPx;
		const double Long = 9.0;
		TraitBorde(Elements, Couche, Geometrie, Centre + FVector2D(Ecart, 0.0), Centre + FVector2D(Ecart + Long, 0.0), Blanc, 1.f);
		TraitBorde(Elements, Couche, Geometrie, Centre - FVector2D(Ecart, 0.0), Centre - FVector2D(Ecart + Long, 0.0), Blanc, 1.f);
		TraitBorde(Elements, Couche, Geometrie, Centre + FVector2D(0.0, Ecart), Centre + FVector2D(0.0, Ecart + Long), Blanc, 1.f);
		TraitBorde(Elements, Couche, Geometrie, Centre - FVector2D(0.0, Ecart), Centre - FVector2D(0.0, Ecart + Long), Blanc, 1.f);
	}
	else if (!E.bArmeAFeu)
	{
		// couteau : un point
		TraitBorde(Elements, Couche, Geometrie, Centre - FVector2D(1.5, 0.0), Centre + FVector2D(1.5, 0.0), Blanc, 1.f);
	}

	// le marqueur de touche : 4 traits en diagonale, rouges si la cible est tombée
	if (E.Marqueur > 0.f)
	{
		const FLinearColor Couleur = E.bMarqueurATerre ? FLinearColor(1.f, 0.15f, 0.1f, 1.f) : FLinearColor(1.f, 1.f, 1.f, 1.f);
		const double D1 = 8.0;
		const double D2 = 16.0;
		for (const FVector2D& Dir : { FVector2D(1.0, 1.0), FVector2D(-1.0, 1.0), FVector2D(1.0, -1.0), FVector2D(-1.0, -1.0) })
		{
			const FVector2D U = Dir.GetSafeNormal();
			TraitBorde(Elements, Couche + 2, Geometrie, Centre + U * D1, Centre + U * D2, Couleur, E.Marqueur);
		}
	}

	// la barre de rechargement, sous le centre
	if (E.bRecharge)
	{
		const FVector2D Coin = Centre + FVector2D(-40.0, 34.0);
		FSlateDrawElement::MakeBox(Elements, Couche + 2, Geometrie.ToPaintGeometry(FVector2D(80.0, 4.0), FSlateLayoutTransform(Coin)), Plein, ESlateDrawEffect::None, FLinearColor(0.f, 0.f, 0.f, 0.5f));
		FSlateDrawElement::MakeBox(Elements, Couche + 3, Geometrie.ToPaintGeometry(FVector2D(80.0 * E.AvancementRecharge, 4.0), FSlateLayoutTransform(Coin)), Plein, ESlateDrawEffect::None, Orange);
	}

	// en bas à droite : munitions, nom de l'arme, les deux emplacements
	const FVector2D Bas(Taille.X - 300.0, Taille.Y - 150.0);
	if (E.bArmeAFeu)
	{
		const FLinearColor CouleurChargeur = E.Chargeur == 0 ? FLinearColor(1.f, 0.2f, 0.15f, 1.f) : Blanc;
		Texte(Elements, Couche + 4, Geometrie, Bas, FText::AsNumber(E.Chargeur), 30, CouleurChargeur);
		Texte(Elements, Couche + 4, Geometrie, Bas + FVector2D(78.0, 10.0), FText::Format(LOCTEXT("Reserve", "| {0}"), FText::AsNumber(E.Reserve)), 20, FLinearColor(1.f, 1.f, 1.f, 0.75f));
	}
	Texte(Elements, Couche + 4, Geometrie, Bas + FVector2D(0.0, 46.0), E.NomArme, 16, Orange);
	for (int32 I = 0; I < 2; ++I)
	{
		if (E.Emplacements[I].IsEmpty())
		{
			continue;
		}
		const bool bEnMain = E.EnMain == I;
		const FText Ligne = FText::Format(LOCTEXT("Emplacement", "{0}  {1}"), FText::AsNumber(I + 1), E.Emplacements[I]);
		Texte(Elements, Couche + 4, Geometrie, Bas + FVector2D(I * 140.0, 76.0), Ligne, 13, bEnMain ? Blanc : FLinearColor(1.f, 1.f, 1.f, 0.45f));
	}
	return Couche + 6;
}

#undef LOCTEXT_NAMESPACE
