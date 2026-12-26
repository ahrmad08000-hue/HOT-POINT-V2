// Les lieux posés d'une carte, leurs repères et la règle « dedans » : voir HotPointLieuxGeometrie.h

#include "Data/HotPointLieuxGeometrie.h"
#include "Data/HotPointTablesLieux.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/Csv/CsvParser.h"

DEFINE_LOG_CATEGORY(LogHotPointLieux);

namespace
{
	/** Les cellules d'un CSV, avec l'index de chaque colonne (lecture par le nom de colonne, comme les Data Tables) */
	struct FTableTexteLieux
	{
		TMap<FString, int32> Colonnes;
		TArray<TArray<FString>> Lignes;

		FString Cellule(const TArray<FString>& Ligne, const TCHAR* Colonne) const
		{
			const int32* Index = Colonnes.Find(Colonne);
			return Index && Ligne.IsValidIndex(*Index) ? Ligne[*Index] : FString();
		}

		float Nombre(const TArray<FString>& Ligne, const TCHAR* Colonne) const
		{
			return FCString::Atof(*Cellule(Ligne, Colonne));
		}
	};

	FTableTexteLieux LireTableTexteLieux(const FString& Texte)
	{
		FTableTexteLieux Table;
		const FCsvParser Parseur(Texte);
		const FCsvParser::FRows& Rangs = Parseur.GetRows();
		for (int32 R = 0; R < Rangs.Num(); ++R)
		{
			TArray<FString> Cellules;
			for (const TCHAR* Cellule : Rangs[R])
			{
				Cellules.Add(FString(Cellule).TrimStartAndEnd());
			}
			if (R == 0)
			{
				for (int32 I = 0; I < Cellules.Num(); ++I)
				{
					Table.Colonnes.Add(Cellules[I], I);
				}
			}
			else if (Cellules.Num() > 1)
			{
				Table.Lignes.Add(MoveTemp(Cellules));
			}
		}
		return Table;
	}

	/** Un CSV de Data/, relu seulement quand il change (date et taille, comme HotPointTableCsv) */
	struct FFichierCsvLieux
	{
		FString Chemin;
		FDateTime Date = FDateTime::MinValue();
		int64 Taille = -2;
		FTableTexteLieux Table;

		const FTableTexteLieux& Lire()
		{
			IFileManager& Fichiers = IFileManager::Get();
			const FDateTime NouvelleDate = Fichiers.GetTimeStamp(*Chemin);
			const int64 NouvelleTaille = Fichiers.FileSize(*Chemin);
			if (NouvelleDate != Date || NouvelleTaille != Taille)
			{
				FString Texte;
				FFileHelper::LoadFileToString(Texte, *Chemin);
				Table = LireTableTexteLieux(Texte);
				Date = NouvelleDate;
				Taille = NouvelleTaille;
			}
			return Table;
		}
	};

	/** Chaque fichier garde sa place (TUniquePtr) : une référence rendue reste valable quand un autre fichier est ajouté */
	const FTableTexteLieux& FichierLieuxGeometrie(const TCHAR* Relatif)
	{
		static TMap<FString, TUniquePtr<FFichierCsvLieux>> Fichiers;
		TUniquePtr<FFichierCsvLieux>& Fichier = Fichiers.FindOrAdd(Relatif);
		if (!Fichier)
		{
			Fichier = MakeUnique<FFichierCsvLieux>();
			Fichier->Chemin = FPaths::Combine(FPaths::ProjectDir(), Relatif);
		}
		return Fichier->Lire();
	}

	FTransform RepereLieuGeometrie(float XM, float YM, float ZM, float LacetDeg)
	{
		return FTransform(FRotator(0.0, LacetDeg, 0.0), FVector(XM, YM, ZM) * 100.0);
	}

	/** Boîte posée sur le sol de son repère : de −L/2 à +L/2, de −l/2 à +l/2, de 0 à H */
	bool DansBoiteLieuGeometrie(const FTransform& Repere, const FVector& TailleCm, const FVector& Position)
	{
		const FVector Locale = Repere.InverseTransformPosition(Position);
		return FMath::Abs(Locale.X) <= TailleCm.X * 0.5 && FMath::Abs(Locale.Y) <= TailleCm.Y * 0.5 && Locale.Z >= 0.0 && Locale.Z <= TailleCm.Z;
	}

	TArray<HotPointLieuxGeometrie::FHotPointRepere> ReperesDeTableLieux(const FTableTexteLieux& Table, FName NomLieu)
	{
		TArray<HotPointLieuxGeometrie::FHotPointRepere> Reperes;
		for (const TArray<FString>& Ligne : Table.Lignes)
		{
			if (FName(*Table.Cellule(Ligne, TEXT("lieu"))) != NomLieu)
			{
				continue;
			}
			HotPointLieuxGeometrie::FHotPointRepere Repere;
			Repere.Nom = FName(*Table.Cellule(Ligne, TEXT("nom")));
			Repere.PositionCm = FVector(Table.Nombre(Ligne, TEXT("x_m")), Table.Nombre(Ligne, TEXT("y_m")), Table.Nombre(Ligne, TEXT("z_m"))) * 100.0;
			Repere.LacetDeg = Table.Nombre(Ligne, TEXT("lacet_deg"));
			Reperes.Add(Repere);
		}
		return Reperes;
	}

	TArray<HotPointLieuxGeometrie::FHotPointBoiteVolume> VolumesDeTableLieux(const FTableTexteLieux& Table, FName NomLieu)
	{
		TArray<HotPointLieuxGeometrie::FHotPointBoiteVolume> Volumes;
		for (const TArray<FString>& Ligne : Table.Lignes)
		{
			if (FName(*Table.Cellule(Ligne, TEXT("lieu"))) != NomLieu || Table.Cellule(Ligne, TEXT("dedans")) != TEXT("1"))
			{
				continue;
			}
			HotPointLieuxGeometrie::FHotPointBoiteVolume Volume;
			Volume.Boite = FName(*Table.Cellule(Ligne, TEXT("boite")));
			Volume.Repere = RepereLieuGeometrie(Table.Nombre(Ligne, TEXT("x_m")), Table.Nombre(Ligne, TEXT("y_m")), Table.Nombre(Ligne, TEXT("z_m")), Table.Nombre(Ligne, TEXT("lacet_deg")));
			Volume.TailleCm = FVector(Table.Nombre(Ligne, TEXT("longueur_m")), Table.Nombre(Ligne, TEXT("largeur_m")), Table.Nombre(Ligne, TEXT("hauteur_m"))) * 100.0;
			Volumes.Add(Volume);
		}
		return Volumes;
	}
}

namespace HotPointLieuxGeometrie
{
	FName TypeDuRepere(FName NomRepere)
	{
		const FString Nom = NomRepere.ToString();
		int32 Position = INDEX_NONE;
		if (Nom.FindLastChar(TEXT('_'), Position) && Position + 1 < Nom.Len())
		{
			const FString Fin = Nom.Mid(Position + 1);
			bool bChiffres = true;
			for (const TCHAR C : Fin)
			{
				bChiffres &= FChar::IsDigit(C);
			}
			if (bChiffres)
			{
				return FName(*Nom.Left(Position));
			}
		}
		return NomRepere;
	}

	TArray<FHotPointRepere> LireReperes(const FString& TexteCsv, FName NomLieu)
	{
		return ReperesDeTableLieux(LireTableTexteLieux(TexteCsv), NomLieu);
	}

	TArray<FHotPointRepere> Reperes(FName NomLieu)
	{
		TArray<FHotPointRepere> Tous = ReperesDeTableLieux(FichierLieuxGeometrie(TEXT("Data/Reperes_Gris.csv")), NomLieu);
		Tous.Append(ReperesDeTableLieux(FichierLieuxGeometrie(TEXT("Data/Interieurs/Reperes_Interieurs.csv")), NomLieu));
		return Tous;
	}

	bool PoserLigne(FName Nom, const FHotPointLigneLieu& Ligne, FHotPointLieuPose& PoseOut, FString& RaisonOut)
	{
		RaisonOut.Reset();
		FHotPointLigneTypeLieu Type;
		// le nom d'abord : un type inconnu est une erreur de la ligne (écrite par l'appelant), pas une erreur de la table des types
		if (Ligne.type.IsNone() || !HotPointTablesLieux::NomsTypesLieux().Contains(Ligne.type) || !HotPointTablesLieux::TrouverTypeLieu(Ligne.type, Type))
		{
			RaisonOut = FString::Printf(TEXT("type inconnu « %s »"), *Ligne.type.ToString());
			return false;
		}

		float X = Ligne.x_m, Y = Ligne.y_m, Z = Ligne.z_m, Lacet = Ligne.lacet_deg, Longueur = Ligne.longueur_m, Largeur = Ligne.largeur_m;
		if (Ligne.carte == TEXT("L_VilleNeuve") && Longueur <= 0.f && Largeur <= 0.f)
		{
			// ville neuve : la position et la taille sont dans le fichier de la session carte, sous le même Name
			const FTableTexteLieux& VilleNeuve = FichierLieuxGeometrie(TEXT("Data/VilleNeuve/Lieux_VilleNeuve.csv"));
			for (const TArray<FString>& Rang : VilleNeuve.Lignes)
			{
				if (FName(*VilleNeuve.Cellule(Rang, TEXT("Name"))) == Nom)
				{
					X = VilleNeuve.Nombre(Rang, TEXT("x_m"));
					Y = VilleNeuve.Nombre(Rang, TEXT("y_m"));
					Z = VilleNeuve.Nombre(Rang, TEXT("z_m"));
					Lacet = VilleNeuve.Nombre(Rang, TEXT("lacet_deg"));
					// repère d'un lot de la session carte (S9, 13/11) : +x vers la rue, +y le long de la rue ; longueur_m = la façade
					// (le long de y), largeur_m = la profondeur (le long de x : la porte est à x = largeur/2, Batiments_VilleNeuve.csv)
					Longueur = VilleNeuve.Nombre(Rang, TEXT("largeur_m"));
					Largeur = VilleNeuve.Nombre(Rang, TEXT("longueur_m"));
					break;
				}
			}
		}

		const bool bPorteur = !Ligne.porteur.IsNone();
		const float Hauteur = HotPointTablesLieux::Hauteur(Ligne);
		if (!bPorteur && (Longueur <= 0.f || Largeur <= 0.f || Hauteur <= 0.f))
		{
			RaisonOut = FString::Printf(TEXT("taille nulle (%.1f × %.1f × %.1f m)"), Longueur, Largeur, Hauteur);
			return false;
		}

		PoseOut.Nom = Nom;
		PoseOut.Ligne = Ligne;
		PoseOut.Type = Type;
		PoseOut.Repere = RepereLieuGeometrie(X, Y, Z, Lacet);
		PoseOut.TailleCm = FVector(Longueur, Largeur, Hauteur) * 100.0;
		return true;
	}

	TArray<FHotPointLieuPose> LieuxDeLaCarte(const FString& NomCarte)
	{
		TArray<FHotPointLieuPose> Poses;
		for (const FName Nom : HotPointTablesLieux::NomsLieux())
		{
			FHotPointLigneLieu Ligne;
			if (!HotPointTablesLieux::TrouverLieu(Nom, Ligne) || Ligne.carte.IsNone() || !NomCarte.EndsWith(Ligne.carte.ToString()))
			{
				continue;
			}
			FHotPointLieuPose Pose;
			FString Raison;
			if (PoserLigne(Nom, Ligne, Pose, Raison))
			{
				Poses.Add(MoveTemp(Pose));
			}
			else
			{
				UE_LOG(LogHotPointLieux, Warning, TEXT("Lieu %s non posé : %s"), *Nom.ToString(), *Raison);
			}
		}
		return Poses;
	}

	bool EstDansPose(const FHotPointLieuPose& Pose, const FVector& PositionMonde)
	{
		return DansBoiteLieuGeometrie(Pose.Repere, Pose.TailleCm, PositionMonde);
	}

	TArray<FHotPointBoiteVolume> LireVolumes(const FString& TexteCsv, FName NomLieu)
	{
		return VolumesDeTableLieux(LireTableTexteLieux(TexteCsv), NomLieu);
	}

	TArray<FHotPointBoiteVolume> Boites(FName NomLieu, const TCHAR* Prefixe)
	{
		TArray<FHotPointBoiteVolume> Resultat;
		const FTableTexteLieux& Table = FichierLieuxGeometrie(TEXT("Data/Interieurs/Volumes_Interieurs.csv"));
		for (const TArray<FString>& Ligne : Table.Lignes)
		{
			const FString Nom = Table.Cellule(Ligne, TEXT("boite"));
			if (FName(*Table.Cellule(Ligne, TEXT("lieu"))) == NomLieu && Nom.StartsWith(Prefixe))
			{
				FHotPointBoiteVolume Volume;
				Volume.Boite = FName(*Nom);
				Volume.Repere = RepereLieuGeometrie(Table.Nombre(Ligne, TEXT("x_m")), Table.Nombre(Ligne, TEXT("y_m")), Table.Nombre(Ligne, TEXT("z_m")), Table.Nombre(Ligne, TEXT("lacet_deg")));
				Volume.TailleCm = FVector(Table.Nombre(Ligne, TEXT("longueur_m")), Table.Nombre(Ligne, TEXT("largeur_m")), Table.Nombre(Ligne, TEXT("hauteur_m"))) * 100.0;
				Resultat.Add(Volume);
			}
		}
		return Resultat;
	}

	bool EstDansVolumes(const FHotPointLieuPose& Pose, const TArray<FHotPointBoiteVolume>& Volumes, const FVector& PositionMonde)
	{
		const FVector DansLieu = Pose.Repere.InverseTransformPosition(PositionMonde);
		for (const FHotPointBoiteVolume& Volume : Volumes)
		{
			if (DansBoiteLieuGeometrie(Volume.Repere, Volume.TailleCm, DansLieu))
			{
				return true;
			}
		}
		return false;
	}

	bool LieuA(const FString& NomCarte, const FVector& PositionMonde, FHotPointLieuPose& LieuOut)
	{
		const FTableTexteLieux& TableVolumes = FichierLieuxGeometrie(TEXT("Data/Interieurs/Volumes_Interieurs.csv"));
		for (FHotPointLieuPose& Pose : LieuxDeLaCarte(NomCarte))
		{
			const TArray<FHotPointBoiteVolume> Volumes = VolumesDeTableLieux(TableVolumes, Pose.Nom);
			if (Volumes.Num() > 0 ? EstDansVolumes(Pose, Volumes, PositionMonde) : EstDansPose(Pose, PositionMonde))
			{
				LieuOut = MoveTemp(Pose);
				return true;
			}
		}
		return false;
	}

	bool EstDedans(const FString& NomCarte, const FVector& PositionMonde)
	{
		FHotPointLieuPose Lieu;
		return LieuA(NomCarte, PositionMonde, Lieu);
	}

	bool LieuA(const UWorld* Monde, const FVector& PositionMonde, FHotPointLieuPose& LieuOut)
	{
		return Monde && LieuA(Monde->GetMapName(), PositionMonde, LieuOut);
	}

	bool EstDedans(const UWorld* Monde, const FVector& PositionMonde)
	{
		return Monde && EstDedans(Monde->GetMapName(), PositionMonde);
	}
}
