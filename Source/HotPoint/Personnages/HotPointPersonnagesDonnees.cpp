// Personnalisation des personnages joueurs : les données. Voir HotPointPersonnagesDonnees.h

#include "Personnages/HotPointPersonnagesDonnees.h"
#include "Data/HotPointTableCsv.h"
#include "Engine/DataTable.h"

namespace
{
	/** Toutes les lignes d'une table, copiées, avec leur nom ; dans l'ordre du CSV */
	template <typename TLigne>
	// nom propre au module des personnages : un « LignesDe » existe aussi dans Data/HotPointTablesJeu.cpp, et les deux se
	// retrouvent dans le même fichier de compilation groupée (unity build) selon les fichiers modifiés (erreur C2995 du 06/11)
	TArray<TLigne> LignesPersonnages(FHotPointTableCsv& Table)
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

	/** Une ligne par son nom, sans message d'erreur si elle manque (un identifiant inconnu venant d'un client n'est pas une panne) */
	template <typename TLigne>
	bool LigneSiPresente(FHotPointTableCsv& Table, FName Nom, TLigne& LigneOut)
	{
		if (Nom.IsNone() || !Table.NomsLignes().Contains(Nom))
		{
			return false;
		}
		if (!Table.TrouverLigne(Nom, &LigneOut))
		{
			return false;
		}
		LigneOut.Nom = Nom;
		return true;
	}

	bool EstPieceDuCorps(const FHotPointLignePiece& Piece)
	{
		return Piece.emplacement.ToString().StartsWith(TEXT("Corps_"));
	}
}

// ---- Tables ----

FHotPointTableCsv& HotPointPersonnages::Pieces()
{
	static FHotPointTableCsv Instance(TEXT("/Game/Personnages/Donnees/DT_Pieces.DT_Pieces"), TEXT("Data/Personnages/Pieces.csv"), &FHotPointLignePiece::StaticStruct);
	return Instance;
}

FHotPointTableCsv& HotPointPersonnages::Tenues()
{
	static FHotPointTableCsv Instance(TEXT("/Game/Personnages/Donnees/DT_Tenues.DT_Tenues"), TEXT("Data/Personnages/Tenues.csv"), &FHotPointLigneTenue::StaticStruct);
	return Instance;
}

FHotPointTableCsv& HotPointPersonnages::Peaux()
{
	static FHotPointTableCsv Instance(TEXT("/Game/Personnages/Donnees/DT_Peaux.DT_Peaux"), TEXT("Data/Personnages/Peaux.csv"), &FHotPointLignePeau::StaticStruct);
	return Instance;
}

FHotPointTableCsv& HotPointPersonnages::PointsArme()
{
	static FHotPointTableCsv Instance(TEXT("/Game/Personnages/Donnees/DT_PointsArme.DT_PointsArme"), TEXT("Data/Personnages/PointsArme.csv"), &FHotPointLignePointArme::StaticStruct);
	return Instance;
}

FHotPointTableCsv& HotPointPersonnages::MatieresPeau()
{
	static FHotPointTableCsv Instance(TEXT("/Game/Personnages/Donnees/DT_MatieresPeau.DT_MatieresPeau"), TEXT("Data/Personnages/MatieresPeau.csv"), &FHotPointLigneMatierePeau::StaticStruct);
	return Instance;
}

FHotPointTableCsv& HotPointPersonnages::CouleursCheveux()
{
	static FHotPointTableCsv Instance(TEXT("/Game/Personnages/Donnees/DT_CouleursCheveux.DT_CouleursCheveux"), TEXT("Data/Personnages/CouleursCheveux.csv"), &FHotPointLigneCouleurCheveux::StaticStruct);
	return Instance;
}

TArray<HotPointPersonnages::FDescription> HotPointPersonnages::Toutes()
{
	return {
		{ TEXT("Pieces"), &Pieces, &FHotPointLignePiece::StaticStruct },
		{ TEXT("Tenues"), &Tenues, &FHotPointLigneTenue::StaticStruct },
		{ TEXT("Peaux"), &Peaux, &FHotPointLignePeau::StaticStruct },
		{ TEXT("PointsArme"), &PointsArme, &FHotPointLignePointArme::StaticStruct },
		{ TEXT("MatieresPeau"), &MatieresPeau, &FHotPointLigneMatierePeau::StaticStruct },
		{ TEXT("CouleursCheveux"), &CouleursCheveux, &FHotPointLigneCouleurCheveux::StaticStruct },
	};
}

// ---- Lecture ----

bool HotPointPersonnages::TrouverPiece(FName Nom, FHotPointLignePiece& LigneOut) { return LigneSiPresente(Pieces(), Nom, LigneOut); }
bool HotPointPersonnages::TrouverTenue(FName Nom, FHotPointLigneTenue& LigneOut) { return LigneSiPresente(Tenues(), Nom, LigneOut); }
bool HotPointPersonnages::TrouverPointArme(FName Nom, FHotPointLignePointArme& LigneOut) { return LigneSiPresente(PointsArme(), Nom, LigneOut); }
TArray<FHotPointLignePiece> HotPointPersonnages::ToutesLesPieces() { return LignesPersonnages<FHotPointLignePiece>(Pieces()); }
TArray<FHotPointLigneTenue> HotPointPersonnages::ToutesLesTenues() { return LignesPersonnages<FHotPointLigneTenue>(Tenues()); }
TArray<FHotPointLignePeau> HotPointPersonnages::ToutesLesPeaux() { return LignesPersonnages<FHotPointLignePeau>(Peaux()); }
TArray<FHotPointLignePointArme> HotPointPersonnages::TousLesPointsArme() { return LignesPersonnages<FHotPointLignePointArme>(PointsArme()); }
bool HotPointPersonnages::TrouverMatierePeau(FName Emplacement, FHotPointLigneMatierePeau& LigneOut) { return LigneSiPresente(MatieresPeau(), Emplacement, LigneOut); }
TArray<FHotPointLigneMatierePeau> HotPointPersonnages::ToutesLesMatieresPeau() { return LignesPersonnages<FHotPointLigneMatierePeau>(MatieresPeau()); }
TArray<FHotPointLigneCouleurCheveux> HotPointPersonnages::ToutesLesCouleursCheveux() { return LignesPersonnages<FHotPointLigneCouleurCheveux>(CouleursCheveux()); }
FName HotPointPersonnages::EmplacementCheveux() { return TEXT("Cheveux"); }
FName HotPointPersonnages::EmplacementBarbe() { return TEXT("Barbe"); }

TArray<FName> HotPointPersonnages::PiecesDeLEmplacement(FName Emplacement)
{
	TArray<FName> Resultat;
	for (const FHotPointLignePiece& Piece : ToutesLesPieces())
	{
		if (Piece.emplacement == Emplacement)
		{
			Resultat.Add(Piece.Nom);
		}
	}
	return Resultat;
}

TArray<FName> HotPointPersonnages::Liste(const FString& Texte)
{
	TArray<FString> Morceaux;
	Texte.ParseIntoArray(Morceaux, TEXT("|"), true);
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

// ---- Règles ----

bool HotPointPersonnages::TenuePermise(const FHotPointLigneTenue& Tenue, EHotPointEquipe Equipe)
{
	if (Tenue.camp == TEXT("Tous"))
	{
		return true;
	}
	const TCHAR* Camp = Equipe == EHotPointEquipe::Police ? TEXT("Police") : TEXT("Bandit");
	return Tenue.camp == Camp;
}

bool HotPointPersonnages::Valider(const FHotPointApparence& Apparence, EHotPointEquipe Equipe, FString& Raison)
{
	FHotPointLigneTenue Tenue;
	if (!TrouverTenue(Apparence.Tenue, Tenue))
	{
		Raison = FString::Printf(TEXT("Tenue inconnue : %s"), *Apparence.Tenue.ToString());
		return false;
	}
	if (!TenuePermise(Tenue, Equipe))
	{
		Raison = FString::Printf(TEXT("La tenue %s n'est pas permise à ce camp"), *Apparence.Tenue.ToString());
		return false;
	}
	const int32 NombrePeaux = Peaux().NomsLignes().Num();
	if (Apparence.Peau >= NombrePeaux)
	{
		Raison = FString::Printf(TEXT("Teinte de peau inconnue : %d (il y en a %d)"), Apparence.Peau, NombrePeaux);
		return false;
	}
	if (!Apparence.Cheveux.IsNone() && !PiecesDeLEmplacement(EmplacementCheveux()).Contains(Apparence.Cheveux))
	{
		Raison = FString::Printf(TEXT("Coupe inconnue : %s"), *Apparence.Cheveux.ToString());
		return false;
	}
	if (!Apparence.Barbe.IsNone() && !PiecesDeLEmplacement(EmplacementBarbe()).Contains(Apparence.Barbe))
	{
		Raison = FString::Printf(TEXT("Barbe inconnue : %s"), *Apparence.Barbe.ToString());
		return false;
	}
	const int32 NombreCouleurs = CouleursCheveux().NomsLignes().Num();
	if (Apparence.CouleurCheveux >= NombreCouleurs)
	{
		Raison = FString::Printf(TEXT("Couleur de cheveux inconnue : %d (il y en a %d)"), Apparence.CouleurCheveux, NombreCouleurs);
		return false;
	}
	// toute corpulence de 0 à 255 est permise (curseur libre)
	Raison.Reset();
	return true;
}

FHotPointApparence HotPointPersonnages::ParDefaut(EHotPointEquipe Equipe)
{
	FHotPointApparence Apparence;
	for (const FHotPointLigneTenue& Tenue : ToutesLesTenues())
	{
		if (Tenue.defaut == 1 && Tenue.camp != TEXT("Tous") && TenuePermise(Tenue, Equipe))
		{
			Apparence.Tenue = Tenue.Nom;
			break;
		}
	}
	const TArray<FName> Coupes = PiecesDeLEmplacement(EmplacementCheveux());
	Apparence.Cheveux = Coupes.Num() > 0 ? Coupes[0] : NAME_None;
	return Apparence;
}

FHotPointApparence HotPointPersonnages::AccorderAuCamp(const FHotPointApparence& Apparence, EHotPointEquipe Equipe)
{
	FHotPointApparence Resultat = Apparence;
	FHotPointLigneTenue Tenue;
	if (!TrouverTenue(Apparence.Tenue, Tenue) || !TenuePermise(Tenue, Equipe))
	{
		Resultat.Tenue = ParDefaut(Equipe).Tenue;
	}
	const int32 NombrePeaux = Peaux().NomsLignes().Num();
	if (NombrePeaux > 0 && Resultat.Peau >= NombrePeaux)
	{
		Resultat.Peau = 0;
	}
	if (!Resultat.Cheveux.IsNone() && !PiecesDeLEmplacement(EmplacementCheveux()).Contains(Resultat.Cheveux))
	{
		Resultat.Cheveux = NAME_None;
	}
	if (!Resultat.Barbe.IsNone() && !PiecesDeLEmplacement(EmplacementBarbe()).Contains(Resultat.Barbe))
	{
		Resultat.Barbe = NAME_None;
	}
	const int32 NombreCouleurs = CouleursCheveux().NomsLignes().Num();
	if (NombreCouleurs > 0 && Resultat.CouleurCheveux >= NombreCouleurs)
	{
		Resultat.CouleurCheveux = 0;
	}
	return Resultat;
}

// ---- Corpulence ----

float HotPointPersonnages::Curseur(uint8 Corpulence)
{
	return static_cast<float>(Corpulence) / 255.f * 2.f - 1.f;
}

uint8 HotPointPersonnages::Octet(float CurseurValeur)
{
	const float Borne = FMath::Clamp(CurseurValeur, -1.f, 1.f);
	return static_cast<uint8>(FMath::RoundToInt((Borne + 1.f) * 0.5f * 255.f));
}

void HotPointPersonnages::PoidsMorphs(uint8 Corpulence, float& Mince, float& Fort)
{
	float Valeur = Curseur(Corpulence);
	// le milieu (127 ou 128) est neutre : sinon un morph à 0,004 resterait actif sur chaque pièce (seuil de SetMorphTarget)
	if (FMath::Abs(Valeur) < 1.f / 127.f)
	{
		Valeur = 0.f;
	}
	Mince = FMath::Max(0.f, -Valeur);
	Fort = FMath::Max(0.f, Valeur);
}

FName HotPointPersonnages::NomMorphMince() { return TEXT("Corpulence_Mince"); }
FName HotPointPersonnages::NomMorphFort() { return TEXT("Corpulence_Fort"); }

// ---- Pièces ----

TArray<FHotPointLignePiece> HotPointPersonnages::PiecesDe(const FHotPointApparence& Apparence)
{
	TArray<FHotPointLignePiece> Resultat;
	FHotPointLigneTenue Tenue;
	if (!TrouverTenue(Apparence.Tenue, Tenue))
	{
		return Resultat;
	}

	TSet<FName> Caches;
	for (const FName NomPiece : Liste(Tenue.pieces))
	{
		FHotPointLignePiece Piece;
		if (TrouverPiece(NomPiece, Piece))
		{
			Caches.Append(Liste(Piece.cache));
			Resultat.Add(Piece);
		}
	}
	// la coupe et la barbe choisies, sauf sous ce qui les cache (casquette : cheveux ; cagoule : cheveux et barbe)
	for (const FName Choisie : { Apparence.Cheveux, Apparence.Barbe })
	{
		FHotPointLignePiece Piece;
		if (!Choisie.IsNone() && TrouverPiece(Choisie, Piece) && !Caches.Contains(Piece.emplacement))
		{
			Resultat.Add(Piece);
		}
	}
	TArray<FHotPointLignePiece> Corps;
	for (const FHotPointLignePiece& Piece : ToutesLesPieces())
	{
		if (EstPieceDuCorps(Piece) && !Caches.Contains(Piece.emplacement))
		{
			Corps.Add(Piece);
		}
	}
	// une pièce du corps visible peut en cacher d'autres : les bras entiers (mains comprises) cachent les mains seules, qui ne
	// servent que sous une manche longue
	TSet<FName> CachesParLeCorps;
	for (const FHotPointLignePiece& Piece : Corps)
	{
		CachesParLeCorps.Append(Liste(Piece.cache));
	}
	for (const FHotPointLignePiece& Piece : Corps)
	{
		if (!CachesParLeCorps.Contains(Piece.emplacement))
		{
			Resultat.Add(Piece);
		}
	}
	return Resultat;
}

// ---- Points d'arme ----

FName HotPointPersonnages::PointMain()
{
	return TEXT("MAIN_DROITE");
}

TArray<FName> HotPointPersonnages::PointsDeRangement(FName Arme)
{
	TArray<FName> Points;
	for (const FHotPointLignePointArme& Point : TousLesPointsArme())
	{
		if (Liste(Point.armes).Contains(Arme))
		{
			Points.Add(Point.Nom);
		}
	}
	return Points;
}

FName HotPointPersonnages::PointDeRangement(FName Arme)
{
	const TArray<FName> Points = PointsDeRangement(Arme);
	return Points.Num() > 0 ? Points[0] : NAME_None;
}

bool HotPointPersonnages::PlacerArmes(FName Tenue, FName ArmeEnMain, const TArray<FName>& ArmesRangees, TArray<FHotPointPlaceArme>& PlacesOut, FString& Raison)
{
	PlacesOut.Reset();
	const int32 Nombre = ArmesRangees.Num() + (ArmeEnMain.IsNone() ? 0 : 1);
	if (Nombre > ArmesMax)
	{
		Raison = FString::Printf(TEXT("%d armes : on en porte %d au plus, couteau compris"), Nombre, ArmesMax);
		return false;
	}

	// (arme, points voulus dans l'ordre) : la main d'abord, puis les armes rangées
	TArray<TPair<FName, TArray<FName>>> Demandes;
	if (!ArmeEnMain.IsNone())
	{
		Demandes.Emplace(ArmeEnMain, TArray<FName>{ PointMain() });
	}
	for (const FName Arme : ArmesRangees)
	{
		const TArray<FName> Points = PointsDeRangement(Arme);
		if (Points.Num() == 0)
		{
			Raison = FString::Printf(TEXT("L'arme %s n'a pas de place où se ranger"), *Arme.ToString());
			return false;
		}
		Demandes.Emplace(Arme, Points);
	}

	// chaque arme prend le premier de ses points (ou son remplacement) dont la zone est encore libre
	for (int32 I = 0; I < Demandes.Num(); ++I)
	{
		for (int32 J = I + 1; J < Demandes.Num(); ++J)
		{
			if (Demandes[I].Key == Demandes[J].Key)
			{
				Raison = FString::Printf(TEXT("L'arme %s est comptée deux fois"), *Demandes[I].Key.ToString());
				return false;
			}
		}
	}

	TSet<FName> Zones;
	for (const TPair<FName, TArray<FName>>& Demande : Demandes)
	{
		FName Choisi = NAME_None;
		for (const FName Voulu : Demande.Value)
		{
			const FName Point = PointArmeEffectif(Tenue, Voulu);
			FHotPointLignePointArme Ligne;
			if (!Point.IsNone() && TrouverPointArme(Point, Ligne) && !Zones.Contains(Ligne.zone))
			{
				Choisi = Point;
				Zones.Add(Ligne.zone);
				break;
			}
		}
		if (Choisi.IsNone())
		{
			Raison = FString::Printf(TEXT("Aucune place libre pour %s avec la tenue %s"), *Demande.Key.ToString(), *Tenue.ToString());
			return false;
		}
		PlacesOut.Add({ Demande.Key, Choisi });
	}
	Raison.Reset();
	return true;
}

FName HotPointPersonnages::PointArmeEffectif(FName NomTenue, FName Point)
{
	FHotPointLigneTenue Tenue;
	if (!TrouverTenue(NomTenue, Tenue))
	{
		return NAME_None;
	}
	TSet<FName> Occupees;
	for (const FName NomPiece : Liste(Tenue.pieces))
	{
		FHotPointLignePiece Piece;
		if (TrouverPiece(NomPiece, Piece))
		{
			Occupees.Append(Liste(Piece.zones));
		}
	}

	// au plus quelques sauts (un point, son remplacement…) ; une boucle dans le tableau s'arrête là
	FName Courant = Point;
	for (int32 Saut = 0; Saut < 4; ++Saut)
	{
		FHotPointLignePointArme Ligne;
		if (!TrouverPointArme(Courant, Ligne))
		{
			return NAME_None;
		}
		if (!Occupees.Contains(Ligne.zone))
		{
			return Courant;
		}
		Courant = Ligne.remplacement;
	}
	return NAME_None;
}
