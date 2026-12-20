#include "UI/HotPointEcranRegles.h"

#include "HotPoint.h"
#include "UI/HotPointInterfaceJeu.h"
#include "UI/HotPointTextes.h"

namespace
{
	struct FReglesLues
	{
		bool bLu = false;
		TMap<FString, float> Valeurs;
	};

	FReglesLues& ReglesLues()
	{
		static FReglesLues R;
		return R;
	}
}

void FHotPointEcranRegles::Recharger()
{
	ReglesLues() = FReglesLues();
}

float FHotPointEcranRegles::Reglage(const TCHAR* Nom, float ParDefaut)
{
	FReglesLues& R = ReglesLues();
	if (!R.bLu)
	{
		R.bLu = true;
		TArray<TMap<FString, FString>> Lignes;
		if (!HotPointUI::LireCsv(TEXT("Data/Interface/RegleEcran.csv"), Lignes))
		{
			UE_LOG(LogHotPoint, Warning, TEXT("Règle d'écran : Data/Interface/RegleEcran.csv absent, valeurs de secours"));
		}
		for (const TMap<FString, FString>& L : Lignes)
		{
			R.Valeurs.Add(L.FindRef(TEXT("Name")), HotPointUI::Nombre(L, TEXT("valeur")));
		}
	}
	const float* V = R.Valeurs.Find(Nom);
	return V ? *V : ParDefaut;
}

void FHotPointEcranRegles::MettreAJour(const FHotPointEtatInterface& E, float DeltaTime, bool bBouge, bool bConsulte)
{
	const float Allume = Reglage(TEXT("allume_s"), 4.f);
	const auto Baisser = [DeltaTime](float& S) { S = FMath::Max(0.f, S - DeltaTime); };
	for (float* S : { &CombatS, &VieS, &BouclierS, &QuartierS, &CasesS, &PartieS, &RecherchesS }) { Baisser(*S); }

	// ce qui vient de changer s'allume ; à l'arrivée en jeu, tout s'allume une fois
	const bool bBlesse = !bPremier && (E.Vie < VieVue - 0.5f || E.Bouclier < BouclierVu - 0.5f);
	// changer d'arme change aussi le chargeur : ce n'est pas un tir
	const bool bTir = !bPremier && E.bArmeEnMain && E.CaseActive == CaseVue && E.Chargeur < ChargeurVu;
	if (bBlesse || bTir || E.MarqueTouche > 0.01f || E.CoupsRecus.Num() > 0 || E.Reperage > 0.01f) { CombatS = Reglage(TEXT("combat_s"), 8.f); }
	if (bPremier || FMath::Abs(E.Vie - VieVue) > 0.5f) { VieS = Allume; }
	if (bPremier || FMath::Abs(E.Bouclier - BouclierVu) > 0.5f) { BouclierS = Allume; }
	if (bPremier || E.Quartier != QuartierVu) { QuartierS = Allume; }
	if (bPremier || E.CaseActive != CaseVue || E.NombreArmes != NombreVu || E.bArmePrincipale != bPrincipaleVue) { CasesS = Allume; }
	if (bPremier || E.MomentTexte != MomentVu || E.Vies != ViesVues) { PartieS = Allume; }
	if (bPremier || E.NbRecherches != RecherchesVues) { RecherchesS = Allume; }
	bPremier = false;
	VieVue = E.Vie; BouclierVu = E.Bouclier; ChargeurVu = E.Chargeur; CaseVue = E.CaseActive; NombreVu = E.NombreArmes; bPrincipaleVue = E.bArmePrincipale;
	QuartierVu = E.Quartier; MomentVu = E.MomentTexte; ViesVues = E.Vies; RecherchesVues = E.NbRecherches;
	ArretS = bBouge ? 0.f : ArretS + DeltaTime;

	const float Repos = Reglage(TEXT("opacite_repos_pct"), 35.f) * 0.01f;
	const float Seuil = Reglage(TEXT("seuil_vie_pct"), 50.f) * 0.01f;
	const auto Jauge = [&](float Valeur, float Max, float Reste) { return CombatS > 0.f || Reste > 0.f || Valeur < Max * Seuil ? 1.f : Repos; };
	// recherché : la carte montre où la police le cherche, elle ne s'estompe pas
	const bool bCarteUtile = E.Chaleur > 0.f || E.bRecherche || E.PisteOff.Num() > 0;
	const float CarteBouge = Reglage(TEXT("opacite_carte_pct"), 50.f) * 0.01f;

	FHotPointOpacites But;
	But.Vie = Jauge(E.Vie, E.VieMax, VieS);
	But.Bouclier = Jauge(E.Bouclier, E.BouclierMax, BouclierS);
	But.Chaleur = E.Chaleur > 0.f || E.bRecherche ? 1.f : 0.f;
	But.Carte = ArretS < Reglage(TEXT("arret_s"), 3.f) || bCarteUtile ? CarteBouge : Reglage(TEXT("opacite_arret_pct"), 15.f) * 0.01f;
	But.Quartier = QuartierS > 0.f ? 1.f : 0.f;
	But.Cases = CasesS > 0.f ? 1.f : 0.f;
	But.Partie = PartieS > 0.f ? 1.f : 0.f;
	But.Recherches = RecherchesS > 0.f ? 1.f : (E.NbRecherches > 0 ? Repos : 0.f);
	But.Details = 0.f;
	if (bConsulte) { But = FHotPointOpacites(); }

	const float Pas = DeltaTime / FMath::Max(0.01f, Reglage(TEXT("fondu_s"), 0.25f));
	const auto Aller = [Pas](float& A, float Vers) { A += FMath::Clamp(Vers - A, -Pas, Pas); };
	Aller(Opa.Vie, But.Vie);
	Aller(Opa.Bouclier, But.Bouclier);
	Aller(Opa.Chaleur, But.Chaleur);
	Aller(Opa.Carte, But.Carte);
	Aller(Opa.Quartier, But.Quartier);
	Aller(Opa.Cases, But.Cases);
	Aller(Opa.Partie, But.Partie);
	Aller(Opa.Recherches, But.Recherches);
	Aller(Opa.Details, But.Details);

	AvancerMessages(DeltaTime);
}

void FHotPointEcranRegles::Annoncer(FHotPointMessageEcran Message)
{
	if (Message.EstVide()) { return; }
	// 0 (tenu) reste 0 ; les autres ne dépassent jamais la durée de la règle
	Message.DureeS = FMath::Clamp(Message.DureeS, 0.f, Reglage(TEXT("message_s"), 4.f));
	if (!Message.Cle.IsNone()) { Attente.RemoveAll([&Message](const FHotPointMessageEcran& M) { return M.Cle == Message.Cle; }); }
	// du plus important au moins important ; à égalité, le premier arrivé
	int32 Place = 0;
	while (Attente.IsValidIndex(Place) && Attente[Place].Priorite >= Message.Priorite) { ++Place; }
	Attente.Insert(MoveTemp(Message), Place);
	if (Attente.Num() > FMath::Max(1, FMath::RoundToInt(Reglage(TEXT("message_attente_max"), 3.f))))
	{
		UE_LOG(LogHotPoint, Warning, TEXT("MESSAGE ECRAN : trop de messages, jeté : %s"), *Attente.Last().Texte);
		Attente.Pop();
	}
}

void FHotPointEcranRegles::AvancerMessages(float DeltaTime)
{
	CourantAge += DeltaTime;
	if (!Courant.EstVide())
	{
		const bool bFini = Courant.DureeS > 0.f ? CourantAge >= Courant.DureeS : (Attente.Num() > 0 && CourantAge > 1.f);
		const bool bCoupe = Attente.Num() > 0 && Attente[0].Priorite > Courant.Priorite && CourantAge >= Reglage(TEXT("message_coupe_s"), 1.5f);
		if (bFini || bCoupe) { Courant = FHotPointMessageEcran(); }
	}
	if (Courant.EstVide() && Attente.Num() > 0)
	{
		Courant = Attente[0];
		Attente.RemoveAt(0);
		CourantAge = 0.f;
		UE_LOG(LogHotPoint, Warning, TEXT("FLASH ECRAN : affiche %s « %s » (partie %s, %.0f s)"), *Courant.Cartouche, *Courant.Texte, *Courant.Heure, Courant.DureeS);
	}
}

float FHotPointEcranRegles::GetMessageOpacite() const
{
	if (Courant.EstVide()) { return 0.f; }
	const float Entree = CourantAge / 0.15f;
	return FMath::Clamp(Courant.DureeS > 0.f ? FMath::Min(Entree, (Courant.DureeS - CourantAge) / 0.15f) : Entree, 0.f, 1.f);
}
