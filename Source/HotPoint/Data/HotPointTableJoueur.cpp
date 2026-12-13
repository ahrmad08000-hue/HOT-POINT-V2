// Accès à la table du joueur : voir HotPointTableJoueur.h

#include "Data/HotPointTableJoueur.h"
#include "Data/HotPointTableCsv.h"

namespace
{
	FHotPointTableCsv& TableJoueur()
	{
		static FHotPointTableCsv Instance(TEXT("/Game/Joueur/DT_Joueur.DT_Joueur"), TEXT("Data/Joueur.csv"), &FHotPointLigneJoueur::StaticStruct);
		return Instance;
	}
}

const TCHAR* HotPointTableJoueur::CheminTable()
{
	return TableJoueur().CheminTable();
}

FString HotPointTableJoueur::CheminCsv()
{
	return TableJoueur().CheminCsv();
}

bool HotPointTableJoueur::Trouver(FHotPointLigneJoueur& LigneOut)
{
	return TableJoueur().TrouverLigne(NomLigne(), &LigneOut);
}

bool HotPointTableJoueur::Enregistrer(const FHotPointLigneJoueur& Ligne, FString& Erreur)
{
	return TableJoueur().EnregistrerLigne(NomLigne(), &Ligne, Erreur);
}

#if WITH_EDITOR
bool HotPointTableJoueur::MettreAJourTableLivree(FString& Erreur)
{
	return TableJoueur().MettreAJourTableLivree(Erreur);
}
#endif
