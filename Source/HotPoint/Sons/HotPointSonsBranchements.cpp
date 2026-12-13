// Les branchements des cibles déjà écrites : voir HotPointSonsBranchements.h

#include "Sons/HotPointSonsBranchements.h"
#include "Crime/Lieux/HotPointObjectif.h"
#include "Player/HotPointPorte.h"

namespace HotPointSonsBranchementsNoms
{
	const FName Porte(TEXT("PORTE"));
	const FName Ouverte(TEXT("OUVERTE"));
	const FName Fermee(TEXT("FERMEE"));
	const FName Crochetage(TEXT("CROCHETAGE"));
	const FName Forcage(TEXT("FORCAGE"));
	const FName Repos(TEXT("REPOS"));
}

FHotPointEtatSonore HotPointSonsBranchements::Lire(const AActor* Cible)
{
	using namespace HotPointSonsBranchementsNoms;
	FHotPointEtatSonore Etat;
	if (const AHotPointPorte* P = Cast<AHotPointPorte>(Cible))
	{
		Etat.Objet = Porte;
		Etat.Etat = P->EstOuverte() ? Ouverte : Fermee;
		return Etat;
	}
	if (const AHotPointObjectif* O = Cast<AHotPointObjectif>(Cible))
	{
		Etat.Objet = O->GetTypeObjectif();
		if (const APawn* Occupant = O->GetOccupant())
		{
			Etat.Etat = O->EstForceEnCours() ? Forcage : Crochetage;
			Etat.Acteur = Occupant;
			Etat.FinS = O->GetDureeMaintienS() > 0.f ? O->GetDebutMaintienS() + O->GetDureeMaintienS() : 0.0;
		}
		else
		{
			Etat.Etat = Repos;
		}
		return Etat;
	}
	return Etat;
}

FHotPointEtatSonore HotPointSonsBranchements::EtatDe(const AActor* Cible)
{
	if (const IHotPointInteractif* Interactif = Cast<IHotPointInteractif>(Cible))
	{
		FHotPointEtatSonore Propre = Interactif->DonnerEtatSonore();
		if (!Propre.EstMuet())
		{
			return Propre;
		}
	}
	return Lire(Cible);
}

bool HotPointSonsBranchements::ASuivre(const AActor* Cible)
{
	return Cible && (Cible->GetClass()->ImplementsInterface(UHotPointInteractif::StaticClass()));
}
