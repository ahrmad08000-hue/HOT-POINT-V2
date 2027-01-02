// Accès aux tableaux de réglage du jeu : voir HotPointTablesJeu.h

#include "Data/HotPointTablesJeu.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Data/HotPointTableCsv.h"
#include "Data/HotPointTablesLieux.h"
#include "Engine/DataTable.h"

namespace
{
	/** Les noms de toutes les lignes d'une table, dans l'ordre du CSV */
	TArray<FName> NomsDe(FHotPointTableCsv& Table)
	{
		return Table.NomsLignes();
	}

	/** Toutes les lignes d'une table, copiées */
	template <typename TLigne>
	TArray<TLigne> LignesDe(FHotPointTableCsv& Table)
	{
		TArray<TLigne> Resultat;
		for (const FName Nom : Table.NomsLignes())
		{
			TLigne Ligne;
			if (Table.TrouverLigne(Nom, &Ligne))
			{
				Resultat.Add(Ligne);
			}
		}
		return Resultat;
	}
}

FHotPointTableCsv& HotPointTablesJeu::Armes()
{
	static FHotPointTableCsv Instance(TEXT("/Game/Donnees/DT_Armes.DT_Armes"), TEXT("Data/Armes.csv"), &FHotPointLigneArme::StaticStruct);
	return Instance;
}

FHotPointTableCsv& HotPointTablesJeu::Munitions()
{
	static FHotPointTableCsv Instance(TEXT("/Game/Donnees/DT_Munitions.DT_Munitions"), TEXT("Data/Munitions.csv"), &FHotPointLigneMunitions::StaticStruct);
	return Instance;
}

FHotPointTableCsv& HotPointTablesJeu::Butin()
{
	static FHotPointTableCsv Instance(TEXT("/Game/Donnees/DT_Butin.DT_Butin"), TEXT("Data/Butin.csv"), &FHotPointLigneButin::StaticStruct);
	return Instance;
}

FHotPointTableCsv& HotPointTablesJeu::Chaleur()
{
	static FHotPointTableCsv Instance(TEXT("/Game/Donnees/DT_Chaleur.DT_Chaleur"), TEXT("Data/Chaleur.csv"), &FHotPointLignePalierChaleur::StaticStruct);
	return Instance;
}

FHotPointTableCsv& HotPointTablesJeu::ChaleurActes()
{
	static FHotPointTableCsv Instance(TEXT("/Game/Donnees/DT_ChaleurActes.DT_ChaleurActes"), TEXT("Data/ChaleurActes.csv"), &FHotPointLigneActeChaleur::StaticStruct);
	return Instance;
}

FHotPointTableCsv& HotPointTablesJeu::Oubli()
{
	static FHotPointTableCsv Instance(TEXT("/Game/Donnees/DT_Oubli.DT_Oubli"), TEXT("Data/Oubli.csv"), &FHotPointLigneOubli::StaticStruct);
	return Instance;
}

FHotPointTableCsv& HotPointTablesJeu::Sante()
{
	static FHotPointTableCsv Instance(TEXT("/Game/Donnees/DT_Sante.DT_Sante"), TEXT("Data/Sante.csv"), &FHotPointLigneSante::StaticStruct);
	return Instance;
}

FHotPointTableCsv& HotPointTablesJeu::Police()
{
	static FHotPointTableCsv Instance(TEXT("/Game/Donnees/DT_Police.DT_Police"), TEXT("Data/Police.csv"), &FHotPointLignePolice::StaticStruct);
	return Instance;
}

FHotPointTableCsv& HotPointTablesJeu::Tir()
{
	static FHotPointTableCsv Instance(TEXT("/Game/Donnees/DT_Tir.DT_Tir"), TEXT("Data/Tir.csv"), &FHotPointLigneTir::StaticStruct);
	return Instance;
}

TArray<HotPointTablesJeu::FDescription> HotPointTablesJeu::Toutes()
{
	return {
		{ TEXT("Armes"), &Armes, &FHotPointLigneArme::StaticStruct },
		{ TEXT("Munitions"), &Munitions, &FHotPointLigneMunitions::StaticStruct },
		{ TEXT("Butin"), &Butin, &FHotPointLigneButin::StaticStruct },
		{ TEXT("Chaleur"), &Chaleur, &FHotPointLignePalierChaleur::StaticStruct },
		{ TEXT("ChaleurActes"), &ChaleurActes, &FHotPointLigneActeChaleur::StaticStruct },
		{ TEXT("Oubli"), &Oubli, &FHotPointLigneOubli::StaticStruct },
		{ TEXT("Sante"), &Sante, &FHotPointLigneSante::StaticStruct },
		{ TEXT("Police"), &Police, &FHotPointLignePolice::StaticStruct },
		{ TEXT("Tir"), &Tir, &FHotPointLigneTir::StaticStruct },
		// T06a (fouille) : les lieux, leurs types et les réglages de la fouille (Data/HotPointTablesLieux.h)
		{ TEXT("Lieux"), &HotPointTablesLieux::Lieux, &FHotPointLigneLieu::StaticStruct },
		{ TEXT("TypesLieux"), &HotPointTablesLieux::TypesLieux, &FHotPointLigneTypeLieu::StaticStruct },
		{ TEXT("Fouille"), &HotPointTablesLieux::Fouille, &FHotPointLigneFouille::StaticStruct },
	};
}

bool HotPointTablesJeu::TrouverSante(FHotPointLigneSante& LigneOut)
{
	return Sante().TrouverLigne(TEXT("SANTE"), &LigneOut);
}

bool HotPointTablesJeu::TrouverPolice(FHotPointLignePolice& LigneOut)
{
	if (!Police().TrouverLigne(TEXT("POLICE"), &LigneOut)) return false;
	// La table de patrouille peut encore décrire les paliers à sept. La capacité
	// de la partie prime, y compris dans une version avec DT_Police déjà cuite.
	LigneOut.places_police = FMath::Max(0, FMath::RoundToInt(HotPointPartieDonnees::Reglage(TEXT("places_forces"), 5.f)));
	LigneOut.ia_palier_1 = FMath::Min(LigneOut.ia_palier_1, LigneOut.places_police);
	LigneOut.ia_palier_2 = FMath::Min(LigneOut.ia_palier_2, LigneOut.places_police);
	LigneOut.ia_palier_3 = FMath::Min(LigneOut.ia_palier_3, LigneOut.places_police);
	LigneOut.ia_palier_4 = FMath::Min(LigneOut.ia_palier_4, LigneOut.places_police);
	return true;
}

FName HotPointTablesJeu::NomCouteau() { return TEXT("COUTEAU"); }
FName HotPointTablesJeu::NomPistolet() { return TEXT("PISTOLET"); }
FName HotPointTablesJeu::NomMitraillette() { return TEXT("MITRAILLETTE"); }
FName HotPointTablesJeu::NomMitrailleuse() { return TEXT("MITRAILLEUSE"); }

bool HotPointTablesJeu::TrouverArme(FName Nom, FHotPointLigneArme& LigneOut)
{
	return Armes().TrouverLigne(Nom, &LigneOut);
}

TArray<FName> HotPointTablesJeu::NomsArmes()
{
	return NomsDe(Armes());
}

bool HotPointTablesJeu::TrouverMunitions(FName Calibre, FHotPointLigneMunitions& LigneOut)
{
	return Munitions().TrouverLigne(Calibre, &LigneOut);
}

TArray<FHotPointLigneButin> HotPointTablesJeu::ButinDuLieu(FName Lieu)
{
	return TousLesButins().FilterByPredicate([Lieu](const FHotPointLigneButin& Ligne) { return Ligne.lieu == Lieu; });
}

TArray<FHotPointLigneButin> HotPointTablesJeu::TousLesButins()
{
	return LignesDe<FHotPointLigneButin>(Butin());
}

const TArray<FHotPointLignePalierChaleur>& HotPointTablesJeu::Paliers()
{
	// refaite seulement quand la table change : lue à chaque image pour chaque voleur recherché
	static TArray<FHotPointLignePalierChaleur> Liste;
	static TWeakObjectPtr<const UDataTable> Lue;
	const UDataTable* DT = Chaleur().Charger();
	if (Liste.Num() > 0 && Lue.IsValid() && Lue.Get() == DT) { return Liste; }
	Lue = DT;
	Liste = LignesDe<FHotPointLignePalierChaleur>(Chaleur());
	Liste.Sort([](const FHotPointLignePalierChaleur& A, const FHotPointLignePalierChaleur& B) { return A.palier < B.palier; });
	return Liste;
}

bool HotPointTablesJeu::TrouverPalier(float ChaleurActuelle, FHotPointLignePalierChaleur& LigneOut)
{
	// la chaleur est un nombre réel : on l'arrondit vers le haut (0,5 est dans le palier 1 qui commence à 1 ; 25,01 est dans le palier 2)
	if (ChaleurActuelle <= 0.f)
	{
		return false;
	}
	const int32 Entiere = FMath::Clamp(FMath::CeilToInt(ChaleurActuelle), 1, 100);
	for (const FHotPointLignePalierChaleur& Palier : Paliers())
	{
		if (Entiere >= Palier.chaleur_min && Entiere <= Palier.chaleur_max)
		{
			LigneOut = Palier;
			return true;
		}
	}
	return false;
}

bool HotPointTablesJeu::TrouverActeChaleur(FName Acte, FHotPointLigneActeChaleur& LigneOut)
{
	return ChaleurActes().TrouverLigne(Acte, &LigneOut);
}

TArray<FName> HotPointTablesJeu::NomsActesChaleur()
{
	return NomsDe(ChaleurActes());
}

bool HotPointTablesJeu::TrouverOubli(FHotPointLigneOubli& LigneOut)
{
	return Oubli().TrouverLigne(TEXT("OUBLI"), &LigneOut);
}

bool HotPointTablesJeu::TrouverTir(FHotPointLigneTir& LigneOut)
{
	return Tir().TrouverLigne(TEXT("TIR"), &LigneOut);
}
