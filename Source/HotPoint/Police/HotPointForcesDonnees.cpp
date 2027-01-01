// Les forces de l'ordre : les données. Voir HotPointForcesDonnees.h

#include "Police/HotPointForcesDonnees.h"
#include "Data/HotPointTableCsv.h"
#include "Partie/HotPointPartieDonnees.h"

namespace
{
	/** Toutes les lignes d'une table, copiées, avec leur nom ; dans l'ordre du CSV (nom propre à ce fichier : unity build) */
	template <typename TLigne>
	TArray<TLigne> LignesForces(FHotPointTableCsv& Table)
	{
		TArray<TLigne> Resultat;
		for (const FName Nom : Table.NomsLignes())
		{
			TLigne Ligne;
			if (Table.TrouverLigne(Nom, &Ligne))
			{
				Ligne.Nom = Nom;
				Resultat.Add(Ligne);
			}
		}
		return Resultat;
	}

	/** Une ligne par son nom, sans message si elle manque */
	template <typename TLigne>
	bool LigneForcesSiPresente(FHotPointTableCsv& Table, FName Nom, TLigne& LigneOut)
	{
		if (Nom.IsNone() || !Table.NomsLignes().Contains(Nom) || !Table.TrouverLigne(Nom, &LigneOut))
		{
			return false;
		}
		LigneOut.Nom = Nom;
		return true;
	}
}

FHotPointTableCsv& HotPointForcesDonnees::Forces()
{
	static FHotPointTableCsv Instance(TEXT("/Game/Police/Donnees/DT_PoliceForces.DT_PoliceForces"), TEXT("Data/PoliceForces.csv"), &FHotPointLigneForce::StaticStruct);
	return Instance;
}

FHotPointTableCsv& HotPointForcesDonnees::Tenues()
{
	static FHotPointTableCsv Instance(TEXT("/Game/Police/Donnees/DT_PoliceTenues.DT_PoliceTenues"), TEXT("Data/PoliceTenues.csv"), &FHotPointLigneTenueForce::StaticStruct);
	return Instance;
}

FHotPointTableCsv& HotPointForcesDonnees::Pieces()
{
	static FHotPointTableCsv Instance(TEXT("/Game/Police/Donnees/DT_PolicePieces.DT_PolicePieces"), TEXT("Data/PolicePieces.csv"), &FHotPointLignePieceForce::StaticStruct);
	return Instance;
}

FHotPointTableCsv& HotPointForcesDonnees::Commissariat()
{
	static FHotPointTableCsv Instance(TEXT("/Game/Police/Donnees/DT_PoliceCommissariat.DT_PoliceCommissariat"), TEXT("Data/PoliceCommissariat.csv"), &FHotPointLigneCommissariat::StaticStruct);
	return Instance;
}

FHotPointTableCsv& HotPointForcesDonnees::Points()
{
	static FHotPointTableCsv Instance(TEXT("/Game/Police/Donnees/DT_PoliceCommissariat_Points.DT_PoliceCommissariat_Points"), TEXT("Data/PoliceCommissariat_Points.csv"), &FHotPointLignePointCommissariat::StaticStruct);
	return Instance;
}

TArray<HotPointForcesDonnees::FTable> HotPointForcesDonnees::Toutes()
{
	return {
		{ TEXT("PoliceForces"), &Forces, &FHotPointLigneForce::StaticStruct },
		{ TEXT("PoliceTenues"), &Tenues, &FHotPointLigneTenueForce::StaticStruct },
		{ TEXT("PolicePieces"), &Pieces, &FHotPointLignePieceForce::StaticStruct },
		{ TEXT("PoliceCommissariat"), &Commissariat, &FHotPointLigneCommissariat::StaticStruct },
		{ TEXT("PoliceCommissariat_Points"), &Points, &FHotPointLignePointCommissariat::StaticStruct },
	};
}

FName HotPointForcesDonnees::NomForce(EHotPointForce Force)
{
	switch (Force)
	{
	case EHotPointForce::Police: return TEXT("POLICE");
	case EHotPointForce::Swat: return TEXT("SWAT");
	case EHotPointForce::Militaire: return TEXT("MILITAIRE");
	default: return NAME_None;
	}
}

EHotPointForce HotPointForcesDonnees::ForceDuNom(FName Nom)
{
	for (const EHotPointForce Force : { EHotPointForce::Police, EHotPointForce::Swat, EHotPointForce::Militaire })
	{
		if (NomForce(Force) == Nom)
		{
			return Force;
		}
	}
	return EHotPointForce::Aucune;
}

bool HotPointForcesDonnees::TrouverForce(EHotPointForce Force, FHotPointLigneForce& LigneOut)
{
	if (!LigneForcesSiPresente(Forces(), NomForce(Force), LigneOut)) return false;
	// La table de force décrit l'unité. Le calendrier de la partie décide de son intervention,
	// y compris dans la version livrée où l'ancienne table binaire donne toujours 40/44/45.
	using namespace HotPointPartieDonnees;
	if (Force == EHotPointForce::Swat)
	{
		LigneOut.entree_partie_s = Debut(EHotPointMomentPartie::Swat);
		if (const auto* A = Annonce(TEXT("SWAT_BIENTOT")))
			LigneOut.annonce_s = FMath::Max(0.f, LigneOut.entree_partie_s - A->Instant());
	}
	else if (Force == EHotPointForce::Militaire)
	{
		LigneOut.entree_partie_s = Debut(EHotPointMomentPartie::Armee);
		LigneOut.fin_partie_s = Debut(EHotPointMomentPartie::Bilan);
	}
	return true;
}

bool HotPointForcesDonnees::TrouverTenue(FName Nom, FHotPointLigneTenueForce& LigneOut)
{
	return LigneForcesSiPresente(Tenues(), Nom, LigneOut);
}

bool HotPointForcesDonnees::TrouverPiece(FName Nom, FHotPointLignePieceForce& LigneOut)
{
	return LigneForcesSiPresente(Pieces(), Nom, LigneOut);
}

bool HotPointForcesDonnees::TrouverCommissariat(FHotPointLigneCommissariat& LigneOut)
{
	return LigneForcesSiPresente(Commissariat(), TEXT("COMMISSARIAT"), LigneOut);
}

TArray<FHotPointLigneTenueForce> HotPointForcesDonnees::TenuesDe(EHotPointForce Force)
{
	const FName Nom = NomForce(Force);
	TArray<FHotPointLigneTenueForce> Resultat;
	for (const FHotPointLigneTenueForce& Tenue : LignesForces<FHotPointLigneTenueForce>(Tenues()))
	{
		if (Tenue.force == Nom)
		{
			Resultat.Add(Tenue);
		}
	}
	return Resultat;
}

TArray<FHotPointLignePieceForce> HotPointForcesDonnees::ToutesLesPieces()
{
	return LignesForces<FHotPointLignePieceForce>(Pieces());
}

TArray<FHotPointLignePointCommissariat> HotPointForcesDonnees::TousLesPoints()
{
	return LignesForces<FHotPointLignePointCommissariat>(Points());
}

TArray<FName> HotPointForcesDonnees::Liste(const FString& Texte)
{
	TArray<FString> Morceaux;
	Texte.ParseIntoArray(Morceaux, TEXT("|"), true);
	TArray<FName> Resultat;
	for (FString& Morceau : Morceaux)
	{
		Morceau.TrimStartAndEndInline();
		if (Morceau == TEXT("-"))
		{
			Resultat.Add(NAME_None);
		}
		else if (!Morceau.IsEmpty())
		{
			Resultat.Add(FName(*Morceau));
		}
	}
	return Resultat;
}
