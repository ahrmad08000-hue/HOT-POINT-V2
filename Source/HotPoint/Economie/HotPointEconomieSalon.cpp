// T102 à T107 : le garage qui coûte, la revente et la facture de fin de partie (fiche TASKS/T102-economie.md).
// Suite de HotPointSalon.cpp : même composant, serveur seulement. Les chiffres : HotPointEconomie (Data/Economie/Regles.csv).

#include "Economie/HotPointEconomie.h"

#include "Carriere/HotPointCarriere.h"
#include "HotPoint.h"
#include "Partie/HotPointPartieTypes.h"
#include "Planque/HotPointPlanque.h"
#include "Progression/HotPointProgression.h"
#include "Salon/HotPointBoutique.h"
#include "Salon/HotPointSalon.h"
#include "Vehicles/Degats/HotPointDegatsVoiture.h"
#include "Vehicles/Voiture/HotPointVoiture.h"

const FHotPointStock* UHotPointSalon::EnReserve(FName Article) const { return Reserve.FindByPredicate([Article](const FHotPointStock& S) { return S.Article == Article; }); }

int32 UHotPointSalon::Facturer(const FHotPointArticle& Article, bool bExpress) const
{
	const int32 Prix = PrixPour(Article);
	return Article.Categorie != EHotPointCategorieArticle::Voiture ? Prix : Prix + HotPointEconomie::Immatriculation(Prix) + (bExpress ? HotPointEconomie::Express(Prix) : 0);
}

int32 UHotPointSalon::PrixReparation(FName Article) const
{
	const FHotPointArticle* A = HotPointBoutique::Trouver(Article);
	const FHotPointStock* S = EnReserve(Article);
	if (!A || !S || !S->bAbimee) { return 0; }
	// un profil d'avant T104 ne sait pas pourquoi elle est arrêtée : le moins cher
	return HotPointEconomie::Reparation(HotPointEconomie::PrixVoiture(A->Prix), S->Etat == EHotPointEtatGarage::Bonne ? EHotPointEtatGarage::Abimee : S->Etat, S->bCouverte);
}

int32 UHotPointSalon::PrixRevente(FName Article) const
{
	const FHotPointArticle* A = HotPointBoutique::Trouver(Article);
	const FHotPointStock* S = EnReserve(Article);
	if (!A || !S || A->bKit || !A->PourCamp(EstPolicier())) { return 0; }
	// sur ce qu'il l'a payé au moins cher (Carnet d'adresses compris) : acheter puis revendre perd toujours
	const int32 Prix = PrixPour(*A);
	if (A->Categorie == EHotPointCategorieArticle::Voiture) { return HotPointEconomie::Reprise(Prix, S->bAbimee); }
	// ce qui se consomme ne se reprend pas ; le matériel de police appartient au service
	if (EstPolicier() || A->Categorie == EHotPointCategorieArticle::Munitions || A->Categorie == EHotPointCategorieArticle::Soin) { return 0; }
	return HotPointEconomie::Part(Prix, HotPointEconomie::Regle(TEXT("revente_equipement_pct"), 40.f));
}

bool UHotPointSalon::ServeurRevendre(FName Article, FString* Raison)
{
	if (!GetOwner() || !GetOwner()->HasAuthority()) { return false; }
	const FHotPointArticle* A = HotPointBoutique::Trouver(Article);
	const int32 Prix = PrixRevente(Article);
	if (!A || Prix <= 0 || !Retirer(Article, 1))
	{
		Repondre(false, TEXT("ça ne se revend pas"), Raison);
		return false;
	}
	(A->bSale && !EstPolicier() ? ArgentSale : ArgentPropre) += Prix;
	// T16 : plus aucune arme de ce modèle : ses accessoires reviennent dans la réserve
	if (A->Categorie == EHotPointCategorieArticle::Arme && !PossedeArme(A->Objet)) { DemonterTout(A->Objet); }
	ServeurEcourterChoix(); // elle n'est plus à lui : elle sort de l'équipement préparé
	Repondre(true, FString::Printf(TEXT("revendu : %s, %d $"), *A->NomAffiche, Prix), Raison);
	ServeurSauver();
	return true;
}

bool UHotPointSalon::ServeurAssurer(FName Article, bool bAssurer, FString* Raison)
{
	if (!GetOwner() || !GetOwner()->HasAuthority()) { return false; }
	const FHotPointArticle* A = HotPointBoutique::Trouver(Article);
	FHotPointStock* S = Reserve.FindByPredicate([Article](const FHotPointStock& X) { return X.Article == Article; });
	if (!A || !S || A->Categorie != EHotPointCategorieArticle::Voiture || EstPolicier() || !A->PourCamp(false))
	{
		Repondre(false, TEXT("rien à assurer ici"), Raison);
		return false;
	}
	S->bAssuree = bAssurer; // ce qui est déjà arrivé garde sa couverture d'alors (bCouverte)
	Repondre(true, FString::Printf(TEXT("%s : %s"), *A->NomAffiche, bAssurer ? TEXT("assurée") : TEXT("plus assurée")), Raison);
	ServeurSauver();
	return true;
}

void UHotPointSalon::ServeurAvancerLivraisons()
{
	if (!GetOwner() || !GetOwner()->HasAuthority()) { return; }
	for (FHotPointStock& S : Reserve)
	{
		const FHotPointArticle* A = S.Attente > 0 ? HotPointBoutique::Trouver(S.Article) : nullptr;
		if (S.Attente > 0 && --S.Attente == 0 && A) { Facture.Add({ FString::Printf(TEXT("Livrée : %s"), *A->NomAffiche), 0 }); }
	}
}

void UHotPointSalon::ServeurEssaiSortie(FName Voiture)
{
	if (!GetOwner() || !GetOwner()->HasAuthority()) { return; }
	ArticleVoitureDePartie = Voiture;
	bApplique = true;
	bVoitureFigee = false;
	EtatService = EHotPointEtatGarage::Bonne;
}

void UHotPointSalon::ServeurFigerVoiture()
{
	const AHotPointVoiture* Voiture = VoitureDePartie.Get();
	if (bVoitureFigee) { return; }
	if (Voiture && Voiture->EstMoteurCasse()) { ServeurVoitureAbimee(EHotPointEtatGarage::Detruite); }
	else if (const UHotPointDegatsVoiture* D = Voiture ? Voiture->FindComponentByClass<UHotPointDegatsVoiture>() : nullptr;
		D && D->GetPartVie() * 100.f < HotPointEconomie::Regle(TEXT("abimee_vie_pct"), 60.f)) { ServeurVoitureAbimee(EHotPointEtatGarage::Abimee); }
	bVoitureFigee = true;
}

int32 UHotPointSalon::ServeurFacturer(bool bPolice, int32 Gain, const FHotPointXpPartie& Feuille, const FHotPointLigneBilan* Ligne, bool bVraiePartie)
{
	Facture.Reset();
	GainNet = 0;
	if (!GetOwner() || !GetOwner()->HasAuthority()) { return 0; }
	ServeurFigerVoiture();
	namespace Eco = HotPointEconomie;
	const FHotPointArticle* A = HotPointBoutique::Trouver(ArticleVoitureDePartie);
	const FHotPointStock* Mienne = A && !A->bKit && bApplique && A->PourCamp(bPolice) ? EnReserve(A->Nom) : nullptr;
	const int32 PrixV = Mienne ? Eco::PrixVoiture(A->Prix) : 0;
	const bool bDebutant = Eco::EstDebutant(GetNiveau(bPolice));
	const float Molette = Eco::Regle(TEXT("gain_pct"), 100.f);
	int32 Net = 0;
	// une dépense : jamais plus que ce plafond, jamais plus que ce qui reste du gain de la partie
	const auto Payer = [this, &Net](const FString& Texte, int32 Montant, int32& Reste)
	{
		const int32 Paye = FMath::Clamp(Montant, 0, FMath::Min(FMath::Max(0, Reste), Net));
		if (Paye <= 0) { return; }
		Net -= Paye;
		Reste -= Paye;
		Facture.Add({ Texte, -Paye });
	};
	if (bPolice)
	{
		const FHotPointLigneXp* Temps = Feuille.Lignes.FindByPredicate([](const FHotPointLigneXp& L) { return L.Cle == TEXT("TEMPS"); });
		const int32 Minutes = Temps ? Temps->Nombre : 0, Arrestations = Ligne ? Ligne->Arrestations : 0, Saisies = Ligne ? Ligne->Dollars : 0;
		const float Pct = Molette * (1.f + (Ligne ? Ligne->RenfortPct : 0) / 100.f) * (1.f - FMath::Clamp(Feuille.MalusPct, 0, 100) / 100.f);
		const auto Gagner = [&](const FString& Texte, int32 Brut) { if (const int32 G = Eco::Part(Brut, Pct); G > 0) { Net += G; Facture.Add({ Texte, G }); } };
		Gagner(FString::Printf(TEXT("Solde : %d min de service"), FMath::Clamp(Minutes, 0, 45)), Eco::Solde(Minutes, 0, 0));
		Gagner(FString::Printf(TEXT("Primes : %d arrestation%s"), Arrestations, Arrestations > 1 ? TEXT("s") : TEXT("")), Eco::Solde(0, Arrestations, 0));
		Gagner(FString::Printf(TEXT("Ta part des saisies (%d $)"), Saisies), Eco::Solde(0, 0, Saisies));
		int32 Reste = Eco::Part(Net, Eco::Regle(TEXT("police_retenue_max_pct"), 30.f));
		const UHotPointCarriere* C = GetOwner()->FindComponentByClass<UHotPointCarriere>();
		Payer(TEXT("Retenue : bavures"), (C ? C->GetBavuresEnJeu() : 0) * FMath::RoundToInt(Eco::Regle(TEXT("police_retenue_bavure"), 200.f)), Reste);
		if (PrixV > 0 && !bDebutant)
		{
			Payer(TEXT("Entretien de ta voiture"), Eco::Entretien(PrixV), Reste);
			Payer(TEXT("Réparation de ta voiture"), Eco::Reparation(PrixV, EtatService, false), Reste);
		}
	}
	else
	{
		const int32 Avant = Eco::Part(Gain, Molette);
		Net = Eco::GrosLot(Avant);
		if (Avant > 0) { Facture.Add({ TEXT("Payé par le réseau"), Avant }); }
		if (Net < Avant) { Facture.Add({ TEXT("Trop gros pour une seule personne"), Net - Avant }); }
		int32 Reste = Eco::Part(Net, Eco::Regle(TEXT("frais_max_pct"), 25.f)), Charges = Eco::Part(Net, Eco::Regle(TEXT("charges_max_pct"), 10.f)), Tout = Net;
		if (!bDebutant)
		{
			Payer(TEXT("Entretien de la voiture"), Eco::Entretien(PrixV), Reste);
			if (Mienne && Mienne->bAssuree) { Payer(TEXT("Assurance de la voiture"), Eco::Assurance(PrixV), Reste); }
			for (const FHotPointStock& R : RendusFin)
			{
				const FHotPointArticle* B = HotPointBoutique::Trouver(R.Article);
				if (B && B->Categorie == EHotPointCategorieArticle::Arme) { Payer(TEXT("Entretien de l'arme"), Eco::Part(B->Prix, Eco::Regle(TEXT("entretien_arme_pct"), 2.f)), Tout); }
				if (B && B->Categorie == EHotPointCategorieArticle::Gilet && bGiletAbime) { Payer(TEXT("Réparation du gilet"), Eco::Part(B->Prix, Eco::Regle(TEXT("gilet_reparation_pct"), 20.f)), Tout); }
			}
			if (const UHotPointPlanque* P = GetOwner()->FindComponentByClass<UHotPointPlanque>()) { Payer(TEXT("Charges du logement"), P->Logement().Charges, Charges); }
		}
		if (Mienne && Mienne->bAbimee)
		{
			Facture.Add({ FString::Printf(TEXT("%s : %s, %d $ à payer au garage"), *A->NomAffiche, Mienne->Etat == EHotPointEtatGarage::Saisie ? TEXT("à la fourrière")
				: (Mienne->Etat == EHotPointEtatGarage::Detruite ? TEXT("moteur cassé") : TEXT("abîmée")), PrixReparation(A->Nom)), 0 });
		}
	}
	if (bVraiePartie) { ServeurAvancerLivraisons(); }
	GainNet = Net;
	for (const FHotPointLigneFacture& L : Facture) { UE_LOG(LogHotPoint, Display, TEXT("FACTURE : %s : %s %+d $"), *CaseSauvegarde(), *L.Texte, L.Montant); }
	return Net;
}
