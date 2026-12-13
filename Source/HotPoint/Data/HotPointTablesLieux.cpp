// Accès aux tableaux des lieux et de la fouille : voir HotPointTablesLieux.h

#include "Data/HotPointTablesLieux.h"
#include "Data/HotPointTableCsv.h"
#include "Data/HotPointTablesJeu.h"

namespace
{
	/** Le type d'un lieu ; une ligne vide (valeurs à 0) si le type manque : l'essai HotPoint.T06a.Tables le refuse */
	FHotPointLigneTypeLieu TypeDuLieuFouille(const FHotPointLigneLieu& Lieu)
	{
		FHotPointLigneTypeLieu Type;
		HotPointTablesLieux::TrouverTypeLieu(Lieu.type, Type);
		return Type;
	}

	/** La valeur du lieu si elle est positive, sinon celle du type */
	float ValeurOuTypeFouille(float DuLieu, float DuType)
	{
		return DuLieu > 0.f ? DuLieu : DuType;
	}
}

FHotPointTableCsv& HotPointTablesLieux::Lieux()
{
	static FHotPointTableCsv Instance(TEXT("/Game/Donnees/DT_Lieux.DT_Lieux"), TEXT("Data/Lieux.csv"), &FHotPointLigneLieu::StaticStruct);
	return Instance;
}

FHotPointTableCsv& HotPointTablesLieux::TypesLieux()
{
	static FHotPointTableCsv Instance(TEXT("/Game/Donnees/DT_TypesLieux.DT_TypesLieux"), TEXT("Data/TypesLieux.csv"), &FHotPointLigneTypeLieu::StaticStruct);
	return Instance;
}

FHotPointTableCsv& HotPointTablesLieux::Fouille()
{
	static FHotPointTableCsv Instance(TEXT("/Game/Donnees/DT_Fouille.DT_Fouille"), TEXT("Data/Fouille.csv"), &FHotPointLigneFouille::StaticStruct);
	return Instance;
}

TArray<FName> HotPointTablesLieux::NomsLieux()
{
	return Lieux().NomsLignes();
}

bool HotPointTablesLieux::TrouverLieu(FName Nom, FHotPointLigneLieu& LigneOut)
{
	return Lieux().TrouverLigne(Nom, &LigneOut);
}

TArray<FName> HotPointTablesLieux::NomsTypesLieux()
{
	return TypesLieux().NomsLignes();
}

bool HotPointTablesLieux::TrouverTypeLieu(FName Type, FHotPointLigneTypeLieu& LigneOut)
{
	return TypesLieux().TrouverLigne(Type, &LigneOut);
}

bool HotPointTablesLieux::TrouverReglages(FHotPointLigneFouille& LigneOut)
{
	return Fouille().TrouverLigne(TEXT("REGLAGES"), &LigneOut);
}

TArray<FName> HotPointTablesLieux::Liste(const FString& Texte)
{
	TArray<FString> Morceaux;
	Texte.ParseIntoArray(Morceaux, TEXT(";"), true);
	TArray<FName> Resultat;
	for (FString& Morceau : Morceaux)
	{
		Morceau.TrimStartAndEndInline();
		if (!Morceau.IsEmpty())
		{
			Resultat.Add(FName(*Morceau));
		}
	}
	return Resultat;
}

TArray<FName> HotPointTablesLieux::Objectifs(const FHotPointLigneLieu& Lieu)
{
	const TArray<FName> DuLieu = Liste(Lieu.objectifs);
	return DuLieu.Num() > 0 ? DuLieu : Liste(TypeDuLieuFouille(Lieu).objectifs);
}

float HotPointTablesLieux::Hauteur(const FHotPointLigneLieu& Lieu)
{
	return ValeurOuTypeFouille(Lieu.hauteur_m, TypeDuLieuFouille(Lieu).hauteur_m);
}

float HotPointTablesLieux::DureeForcer(const FHotPointLigneLieu& Lieu)
{
	return ValeurOuTypeFouille(Lieu.fouille_rapide_s, TypeDuLieuFouille(Lieu).fouille_rapide_s);
}

float HotPointTablesLieux::DureeCrocheter(const FHotPointLigneLieu& Lieu)
{
	return ValeurOuTypeFouille(Lieu.fouille_discrete_s, TypeDuLieuFouille(Lieu).fouille_discrete_s);
}

float HotPointTablesLieux::Recharge(const FHotPointLigneLieu& Lieu)
{
	return ValeurOuTypeFouille(Lieu.restock_s, TypeDuLieuFouille(Lieu).restock_s);
}

bool HotPointTablesLieux::Horaires(const FHotPointLigneLieu& Lieu, float& DeOut, float& AOut)
{
	const FString De = Lieu.ouvert_de_h.TrimStartAndEnd();
	const FString A = Lieu.ouvert_a_h.TrimStartAndEnd();
	if (De.IsEmpty() && A.IsEmpty())
	{
		return false;
	}
	DeOut = FCString::Atof(*De);
	AOut = FCString::Atof(*A);
	return true;
}

TArray<FHotPointLigneButin> HotPointTablesLieux::ButinDeLObjectif(FName TypeLieu, FName Objectif)
{
	return HotPointTablesJeu::ButinDuLieu(TypeLieu).FilterByPredicate([Objectif](const FHotPointLigneButin& Ligne) { return Ligne.objectif == Objectif; });
}
