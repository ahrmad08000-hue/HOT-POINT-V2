// Le contenu d'un sac : voir HotPointSacContenu.h

#include "Sac/HotPointSacContenu.h"
#include "Acces/HotPointCles.h"

bool FHotPointContenuSac::EstVide() const
{
	return Argent <= 0 && Cases.Num() == 0 && PocheSure.EstVide() && Cles.IsEmpty();
}

bool FHotPointContenuSac::ContientButin() const
{
	if (Argent > 0)
	{
		return true;
	}
	for (const FHotPointCaseSac& Case : Cases)
	{
		if (!Case.EstVide() && Case.bButin)
		{
			return true;
		}
	}
	return false;
}

int32 FHotPointContenuSac::ValeurButin() const
{
	int64 Total = FMath::Max(0, Argent);
	for (const FHotPointCaseSac& Case : Cases)
	{
		if (Case.bButin)
		{
			Total += Case.Valeur();
		}
	}
	return static_cast<int32>(FMath::Min<int64>(Total, MAX_int32));
}

float FHotPointContenuSac::Charge(const FHotPointLigneSac& Reglages) const
{
	float Total = static_cast<float>(FMath::Max(0, Argent)) / 1000.f * Reglages.charge_par_1000;
	for (const FHotPointCaseSac& Case : Cases)
	{
		if (!Case.EstVide())
		{
			Total += Case.Quantite * Case.Charge;
		}
	}
	if (!PocheSure.EstVide())
	{
		Total += PocheSure.Quantite * PocheSure.Charge;
	}
	return Total;
}

int32 FHotPointContenuSac::Combien(FName Objet) const
{
	int32 Total = 0;
	for (const FHotPointCaseSac& Case : Cases)
	{
		if (Case.Objet == Objet)
		{
			Total += Case.Quantite;
		}
	}
	if (PocheSure.Objet == Objet)
	{
		Total += PocheSure.Quantite;
	}
	return Total;
}

bool FHotPointContenuSac::PeutRecevoir(FName Objet, int32 Pile) const
{
	if (Objet.IsNone())
	{
		return false;
	}
	for (const FHotPointCaseSac& Case : Cases)
	{
		if (Case.Objet == Objet && Case.Quantite < FMath::Max(1, Pile))
		{
			return true;
		}
	}
	return EmplacementsLibres() > 0;
}

int32 FHotPointContenuSac::Palier(float Charge, const FHotPointLigneSac& Reglages)
{
	if (Charge >= Reglages.charge_tres_lourd)
	{
		return HotPointSacPalier::TresLourd;
	}
	if (Charge >= Reglages.charge_lourd)
	{
		return HotPointSacPalier::Lourd;
	}
	if (Charge >= Reglages.charge_moyen)
	{
		return HotPointSacPalier::Moyen;
	}
	return HotPointSacPalier::Leger;
}

int32 FHotPointContenuSac::Taille(int32 ValeurButin, const FHotPointLigneSac& Reglages)
{
	if (ValeurButin <= Reglages.butin_visible_min)
	{
		return 0;
	}
	if (ValeurButin <= Reglages.taille_1_max)
	{
		return 1;
	}
	if (ValeurButin <= Reglages.taille_2_max)
	{
		return 2;
	}
	if (ValeurButin <= Reglages.taille_3_max)
	{
		return 3;
	}
	return 4;
}

void FHotPointContenuSac::AjouterArgent(int32 Montant, bool bChaud)
{
	if (Montant <= 0)
	{
		return;
	}
	Argent = static_cast<int32>(FMath::Min<int64>(static_cast<int64>(Argent) + Montant, MAX_int32));
	if (bChaud)
	{
		ArgentChaud = static_cast<int32>(FMath::Min<int64>(static_cast<int64>(ArgentChaud) + Montant, Argent));
	}
}

int32 FHotPointContenuSac::AjouterCase(const FHotPointCaseSac& Modele, int32 Quantite)
{
	if (Modele.Objet.IsNone() || Quantite <= 0)
	{
		return FMath::Max(0, Quantite);
	}
	const int32 Pile = FMath::Max(1, Modele.Pile);
	int32 Reste = Quantite;
	// d'abord les piles du même objet (à la même valeur : deux montres tirées à des valeurs différentes restent deux cases)
	for (FHotPointCaseSac& Case : Cases)
	{
		if (Reste <= 0)
		{
			break;
		}
		if (Case.Objet == Modele.Objet && Case.ValeurUnitaire == Modele.ValeurUnitaire && Case.Quantite < Pile)
		{
			const int32 Place = Pile - Case.Quantite;
			const int32 Mis = FMath::Min(Place, Reste);
			Case.Quantite += Mis;
			Reste -= Mis;
		}
	}
	// puis les emplacements libres
	while (Reste > 0 && Cases.Num() < NbEmplacements)
	{
		FHotPointCaseSac Nouvelle = Modele;
		Nouvelle.Pile = Pile;
		Nouvelle.Quantite = FMath::Min(Pile, Reste);
		Reste -= Nouvelle.Quantite;
		Cases.Add(Nouvelle);
	}
	return Reste;
}

int32 FHotPointContenuSac::Retirer(FName Objet, int32 Quantite)
{
	int32 Retire = 0;
	for (int32 i = Cases.Num() - 1; i >= 0 && Retire < Quantite; --i)
	{
		FHotPointCaseSac& Case = Cases[i];
		if (Case.Objet != Objet)
		{
			continue;
		}
		const int32 Pris = FMath::Min(Case.Quantite, Quantite - Retire);
		Case.Quantite -= Pris;
		Retire += Pris;
		if (Case.Quantite <= 0)
		{
			Cases.RemoveAt(i);
		}
	}
	return Retire;
}

FHotPointContenuSac FHotPointContenuSac::SortirButin()
{
	FHotPointContenuSac Sorti;
	Sorti.NbEmplacements = MAX_int32;
	Sorti.Argent = Argent;
	Sorti.ArgentChaud = ArgentChaud;
	Argent = 0;
	ArgentChaud = 0;
	for (int32 i = Cases.Num() - 1; i >= 0; --i)
	{
		if (Cases[i].bButin)
		{
			Sorti.Cases.Insert(Cases[i], 0);
			Cases.RemoveAt(i);
		}
	}
	return Sorti;
}

FHotPointContenuSac FHotPointContenuSac::SortirPourArrestation(int32 PartGardeePct, FHotPointContenuSac& Garde)
{
	const int32 Part = FMath::Clamp(PartGardeePct, 0, 100);
	FHotPointContenuSac Saisi;
	Saisi.NbEmplacements = MAX_int32;
	Garde.NbEmplacements = MAX_int32;
	const int32 ArgentGarde = static_cast<int32>(static_cast<int64>(FMath::Max(0, Argent)) * Part / 100);
	const int32 ChaudGarde = FMath::Min(ArgentGarde, static_cast<int32>(static_cast<int64>(FMath::Max(0, ArgentChaud)) * Part / 100));
	Garde.AjouterArgent(ArgentGarde, false);
	Garde.ArgentChaud = ChaudGarde;
	Saisi.AjouterArgent(Argent - ArgentGarde, false);
	Saisi.ArgentChaud = FMath::Max(0, ArgentChaud - ChaudGarde);
	for (const FHotPointCaseSac& Case : Cases)
	{
		const int32 Garde1 = Case.bButin ? Case.Quantite * Part / 100 : 0;
		if (Garde1 > 0)
		{
			Garde.AjouterCase(Case, Garde1);
		}
		if (Case.Quantite - Garde1 > 0)
		{
			Saisi.AjouterCase(Case, Case.Quantite - Garde1);
		}
	}
	Garde.PocheSure = PocheSure;
	Saisi.Cles = SortirCles(false);
	Garde.Cles = SortirCles(true);
	Vider();
	return Saisi;
}

FHotPointContenuSac FHotPointContenuSac::SortirTout(bool bGarderPocheSure)
{
	FHotPointContenuSac Sorti;
	Sorti.NbEmplacements = MAX_int32;
	Sorti.Argent = Argent;
	Sorti.ArgentChaud = ArgentChaud;
	Sorti.Cases = MoveTemp(Cases);
	Sorti.Cles = SortirCles(!bGarderPocheSure);
	Cases.Reset();
	Argent = 0;
	ArgentChaud = 0;
	if (!bGarderPocheSure)
	{
		Sorti.PocheSure = PocheSure;
		PocheSure = FHotPointCaseSac();
	}
	return Sorti;
}

bool FHotPointContenuSac::Verser(FHotPointContenuSac& Source)
{
	bool bBouge = false;
	const int32 ClesAvant = Source.Cles.Num();
	Source.Cles.RemoveAll([this](const FHotPointCle& C) { return HotPointCles::Ranger(Cles, C, PlacesCles); });
	bBouge |= Source.Cles.Num() != ClesAvant;
	if (Source.Argent > 0)
	{
		AjouterArgent(Source.Argent, false);
		ArgentChaud = FMath::Min(Argent, ArgentChaud + Source.ArgentChaud);
		Source.Argent = 0;
		Source.ArgentChaud = 0;
		bBouge = true;
	}
	for (int32 i = 0; i < Source.Cases.Num();)
	{
		FHotPointCaseSac& Case = Source.Cases[i];
		const int32 Avant = Case.Quantite;
		const int32 Reste = AjouterCase(Case, Case.Quantite);
		if (Reste != Avant)
		{
			bBouge = true;
		}
		if (Reste <= 0)
		{
			Source.Cases.RemoveAt(i);
		}
		else
		{
			Case.Quantite = Reste;
			++i;
		}
	}
	if (!Source.PocheSure.EstVide())
	{
		if (PocheSure.EstVide())
		{
			PocheSure = Source.PocheSure;
			Source.PocheSure = FHotPointCaseSac();
			bBouge = true;
		}
		else
		{
			// la poche sûre de ce sac est prise : l'objet va dans un emplacement s'il en reste
			const int32 Reste = AjouterCase(Source.PocheSure, Source.PocheSure.Quantite);
			if (Reste != Source.PocheSure.Quantite)
			{
				bBouge = true;
			}
			Source.PocheSure.Quantite = Reste;
			if (Reste <= 0)
			{
				Source.PocheSure = FHotPointCaseSac();
			}
		}
	}
	return bBouge;
}

TArray<FHotPointCle> FHotPointContenuSac::SortirCles(bool bTout)
{
	TArray<FHotPointCle> Sorties;
	Cles.RemoveAll([&Sorties, bTout](const FHotPointCle& C) { if (!bTout && C.bSure) { return false; } Sorties.Add(C); return true; });
	return Sorties;
}

void FHotPointContenuSac::Vider()
{
	Cles.Reset();
	Argent = 0;
	ArgentChaud = 0;
	Cases.Reset();
	PocheSure = FHotPointCaseSac();
}
