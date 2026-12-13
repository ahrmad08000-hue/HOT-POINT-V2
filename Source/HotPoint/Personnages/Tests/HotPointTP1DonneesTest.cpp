// Tests automatiques de TP1 (personnalisation des joueurs), tâche 2 : les données (fiche TASKS/TP1-personnages-bandits.md).
//   HotPoint.TP1.Donnees.Tables     : chaque CSV se lit, ses colonnes sont celles de sa structure ; pièces, tenues, peaux cohérentes
//   HotPoint.TP1.Donnees.Livrees    : les tables livrées (/Game/Personnages/Donnees/DT_*) sont identiques aux CSV
//   HotPoint.TP1.Donnees.Regles     : ce que le serveur accepte ou refuse (Valider, ParDefaut, AccorderAuCamp)
//   HotPoint.TP1.Donnees.Corpulence : l'octet du réseau et les poids des deux morphs
//   HotPoint.TP1.Donnees.Armes      : chaque tenue laisse une place à chaque arme ; 2 armes au plus, couteau compris (règle du 06/11)
//   Atelier.CreerTablesPersonnages  : outil : crée ou met à jour les tables livrées d'après les CSV

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "AssetToolsModule.h"
#include "Engine/DataTable.h"
#include "Engine/SkeletalMesh.h"
#include "Factories/DataTableFactory.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "UObject/UnrealType.h"
#include "Data/HotPointTableCsv.h"
#include "Data/HotPointTablesJeu.h"
#include "Personnages/HotPointPersonnagesDonnees.h"

namespace HotPointTP1
{
	/** Les colonnes d'un CSV, sans la première (le nom de la ligne) */
	static TArray<FString> ColonnesDuCsv(const FString& Chemin)
	{
		FString Texte;
		TArray<FString> Colonnes;
		if (FFileHelper::LoadFileToString(Texte, *Chemin))
		{
			TArray<FString> Lignes;
			Texte.ParseIntoArrayLines(Lignes, true);
			if (Lignes.Num() > 0)
			{
				Lignes[0].ParseIntoArray(Colonnes, TEXT(","), false);
				if (Colonnes.Num() > 0)
				{
					Colonnes.RemoveAt(0);
				}
			}
		}
		return Colonnes;
	}

	/** Les champs d'une structure de ligne (sans ceux de FTableRowBase) */
	static TArray<FString> ChampsDe(const UScriptStruct* Structure)
	{
		TArray<FString> Champs;
		for (TFieldIterator<FProperty> It(Structure, EFieldIteratorFlags::ExcludeSuper); It; ++It)
		{
			Champs.Add(It->GetName());
		}
		return Champs;
	}

	static FName PremiereTenueDuCamp(const TCHAR* Camp)
	{
		for (const FHotPointLigneTenue& Tenue : HotPointPersonnages::ToutesLesTenues())
		{
			if (Tenue.camp == Camp)
			{
				return Tenue.Nom;
			}
		}
		return NAME_None;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTP1TablesTest, "HotPoint.TP1.Donnees.Tables", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointTP1TablesTest::RunTest(const FString& Parameters)
{
	using namespace HotPointPersonnages;

	for (const FDescription& Description : Toutes())
	{
		FHotPointTableCsv& Csv = Description.Table();
		TestNotNull(FString::Printf(TEXT("%s : le CSV se lit (%s)"), Description.Nom, *Csv.CheminCsv()), Csv.Charger());
		TestEqual(FString::Printf(TEXT("%s : colonnes du CSV = champs de la structure"), Description.Nom),
			HotPointTP1::ColonnesDuCsv(Csv.CheminCsv()), HotPointTP1::ChampsDe(Description.Structure()));
	}

	// 8 teintes, chacune de 0 à 1
	const TArray<FHotPointLignePeau> Peaux = ToutesLesPeaux();
	TestEqual(TEXT("8 teintes de peau"), Peaux.Num(), 8);
	for (const FHotPointLignePeau& Peau : Peaux)
	{
		const bool bDansLesBornes = Peau.melange >= 0.f && Peau.melange <= 1.f && Peau.r >= 0.f && Peau.r <= 1.f && Peau.g >= 0.f && Peau.g <= 1.f && Peau.b >= 0.f && Peau.b <= 1.f;
		TestTrue(FString::Printf(TEXT("Peau %s : mélange et couleur entre 0 et 1"), *Peau.Nom.ToString()), bDansLesBornes);
	}

	// chaque pièce : un maillage qui se charge, une matière qui se charge si elle est donnée ; les pièces du corps ont les deux
	// morphs de corpulence (tâche 6 : Tools/personnages/morphs.py, dans des copies de /Game/Personnages/Pieces)
	TSet<FName> NomsPieces;
	for (const FHotPointLignePiece& Piece : ToutesLesPieces())
	{
		NomsPieces.Add(Piece.Nom);
		const USkeletalMesh* Maillage = LoadObject<USkeletalMesh>(nullptr, *Piece.maillage);
		TestNotNull(FString::Printf(TEXT("Pièce %s : le maillage %s se charge"), *Piece.Nom.ToString(), *Piece.maillage), Maillage);
		if (Maillage && Piece.emplacement.ToString().StartsWith(TEXT("Corps_")))
		{
			TestTrue(FString::Printf(TEXT("Pièce du corps %s : morphs Corpulence_Fort et Corpulence_Mince"), *Piece.Nom.ToString()),
				Maillage->FindMorphTarget(NomMorphFort()) != nullptr && Maillage->FindMorphTarget(NomMorphMince()) != nullptr);
		}
		// toutes les pièces vivent dans /Game/Personnages (un seul dossier à emballer pour la version livrée)
		TestTrue(FString::Printf(TEXT("Pièce %s : copie dans /Game/Personnages/Pieces"), *Piece.Nom.ToString()), Piece.maillage.StartsWith(TEXT("/Game/Personnages/Pieces/")));
		if (!Piece.matiere.IsEmpty())
		{
			TestNotNull(FString::Printf(TEXT("Pièce %s : la matière %s se charge"), *Piece.Nom.ToString(), *Piece.matiere), LoadObject<UMaterialInterface>(nullptr, *Piece.matiere));
		}
	}

	// couleurs de cheveux : 8, de 0 à 1 ; des coupes et des barbes dans le tableau des pièces
	TestEqual(TEXT("8 couleurs de cheveux"), ToutesLesCouleursCheveux().Num(), 8);
	TestTrue(TEXT("Des coupes de cheveux"), PiecesDeLEmplacement(EmplacementCheveux()).Num() >= 3);
	TestTrue(TEXT("Des barbes"), PiecesDeLEmplacement(EmplacementBarbe()).Num() >= 3);

	// les matières de peau : une instance de M_Personnage_Peau par emplacement de peau
	TestEqual(TEXT("3 emplacements de peau (tête, bras, corps)"), ToutesLesMatieresPeau().Num(), 3);
	for (const FHotPointLigneMatierePeau& MatierePeau : ToutesLesMatieresPeau())
	{
		UMaterialInterface* Matiere = LoadObject<UMaterialInterface>(nullptr, *MatierePeau.matiere);
		TestTrue(FString::Printf(TEXT("Peau %s : %s se charge et vient de M_Personnage_Peau"), *MatierePeau.Nom.ToString(), *MatierePeau.matiere),
			Matiere && Matiere->GetBaseMaterial() && Matiere->GetBaseMaterial()->GetName() == TEXT("M_Personnage_Peau"));
	}

	// chaque tenue : un camp connu, des pièces connues, des emplacements tous différents
	int32 DefautsBandit = 0;
	int32 DefautsPolice = 0;
	for (const FHotPointLigneTenue& Tenue : ToutesLesTenues())
	{
		TestTrue(FString::Printf(TEXT("Tenue %s : camp Bandit, Police ou Tous (%s)"), *Tenue.Nom.ToString(), *Tenue.camp),
			Tenue.camp == TEXT("Bandit") || Tenue.camp == TEXT("Police") || Tenue.camp == TEXT("Tous"));
		TSet<FName> Emplacements;
		for (const FName NomPiece : Liste(Tenue.pieces))
		{
			FHotPointLignePiece Piece;
			if (TestTrue(FString::Printf(TEXT("Tenue %s : la pièce %s existe"), *Tenue.Nom.ToString(), *NomPiece.ToString()), TrouverPiece(NomPiece, Piece)))
			{
				TestFalse(FString::Printf(TEXT("Tenue %s : un seul %s"), *Tenue.Nom.ToString(), *Piece.emplacement.ToString()), Emplacements.Contains(Piece.emplacement));
				Emplacements.Add(Piece.emplacement);
			}
		}
		DefautsBandit += (Tenue.defaut == 1 && Tenue.camp == TEXT("Bandit")) ? 1 : 0;
		DefautsPolice += (Tenue.defaut == 1 && Tenue.camp == TEXT("Police")) ? 1 : 0;
	}
	TestEqual(TEXT("Une tenue par défaut pour les bandits"), DefautsBandit, 1);
	TestEqual(TEXT("Une tenue par défaut pour la police"), DefautsPolice, 1);

	// le corps nu : tête, mains (dans les bras), torse, jambes, pieds
	const FHotPointApparence Defaut = ParDefaut(EHotPointEquipe::Bandit);
	TestTrue(TEXT("La tenue par défaut des bandits donne des pièces"), PiecesDe(Defaut).Num() > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTP1LivreesTest, "HotPoint.TP1.Donnees.Livrees", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointTP1LivreesTest::RunTest(const FString& Parameters)
{
	for (const HotPointPersonnages::FDescription& Description : HotPointPersonnages::Toutes())
	{
		FHotPointTableCsv& Csv = Description.Table();
		const UDataTable* Source = Csv.Charger();
		const UDataTable* Livree = LoadObject<UDataTable>(nullptr, Csv.CheminTable());
		if (!TestNotNull(FString::Printf(TEXT("%s : la table livrée existe (%s ; lancer Atelier.CreerTablesPersonnages)"), Description.Nom, Csv.CheminTable()), Livree)
			|| !TestNotNull(FString::Printf(TEXT("%s : le CSV se lit"), Description.Nom), Source))
		{
			continue;
		}
		TestEqual(FString::Printf(TEXT("%s : même structure"), Description.Nom), Livree->GetRowStruct(), Source->GetRowStruct());
		TestEqual(FString::Printf(TEXT("%s : mêmes lignes, dans le même ordre"), Description.Nom), Livree->GetRowNames(), Source->GetRowNames());
		for (const FName RowName : Source->GetRowNames())
		{
			const uint8* A = Source->FindRowUnchecked(RowName);
			const uint8* B = Livree->FindRowUnchecked(RowName);
			TestTrue(FString::Printf(TEXT("%s : ligne %s identique"), Description.Nom, *RowName.ToString()),
				A && B && Source->GetRowStruct()->CompareScriptStruct(A, B, PPF_None));
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTP1ReglesTest, "HotPoint.TP1.Donnees.Regles", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointTP1ReglesTest::RunTest(const FString& Parameters)
{
	using namespace HotPointPersonnages;
	FString Raison;

	const FHotPointApparence DefautBandit = ParDefaut(EHotPointEquipe::Bandit);
	const FHotPointApparence DefautPolice = ParDefaut(EHotPointEquipe::Police);
	TestTrue(TEXT("Par défaut, un bandit a une tenue valable"), Valider(DefautBandit, EHotPointEquipe::Bandit, Raison));
	TestTrue(TEXT("Par défaut, un policier a une tenue valable"), Valider(DefautPolice, EHotPointEquipe::Police, Raison));
	TestTrue(TEXT("Le camp Aucune compte comme Bandit"), Valider(DefautBandit, EHotPointEquipe::Aucune, Raison));
	TestEqual(TEXT("Par défaut : corpulence au milieu"), DefautBandit.Corpulence, static_cast<uint8>(128));
	TestEqual(TEXT("Par défaut : première peau"), DefautBandit.Peau, static_cast<uint8>(0));

	FHotPointApparence Inconnue = DefautBandit;
	Inconnue.Tenue = TEXT("TENUE_QUI_N_EXISTE_PAS");
	TestFalse(TEXT("Tenue inconnue : refusée"), Valider(Inconnue, EHotPointEquipe::Bandit, Raison));
	TestFalse(TEXT("… avec une raison"), Raison.IsEmpty());

	FHotPointApparence Vide = DefautBandit;
	Vide.Tenue = NAME_None;
	TestFalse(TEXT("Aucune tenue : refusée"), Valider(Vide, EHotPointEquipe::Bandit, Raison));

	FHotPointApparence Uniforme = DefautBandit;
	Uniforme.Tenue = HotPointTP1::PremiereTenueDuCamp(TEXT("Police"));
	TestFalse(TEXT("L'uniforme demandé par un bandit : refusé"), Valider(Uniforme, EHotPointEquipe::Bandit, Raison));

	FHotPointApparence Civil = DefautPolice;
	Civil.Tenue = HotPointTP1::PremiereTenueDuCamp(TEXT("Bandit"));
	TestFalse(TEXT("Une tenue de bandit demandée par un policier : refusée"), Valider(Civil, EHotPointEquipe::Police, Raison));

	FHotPointApparence PeauHors = DefautBandit;
	PeauHors.Peau = 8;
	TestFalse(TEXT("Peau n° 8 (il y en a 8, de 0 à 7) : refusée"), Valider(PeauHors, EHotPointEquipe::Bandit, Raison));
	PeauHors.Peau = 7;
	TestTrue(TEXT("Peau n° 7 : acceptée"), Valider(PeauHors, EHotPointEquipe::Bandit, Raison));

	for (const int32 Corpulence : { 0, 1, 127, 128, 254, 255 })
	{
		FHotPointApparence C = DefautBandit;
		C.Corpulence = static_cast<uint8>(Corpulence);
		TestTrue(FString::Printf(TEXT("Corpulence %d : acceptée (curseur libre)"), Corpulence), Valider(C, EHotPointEquipe::Bandit, Raison));
	}

	// changement de camp : la tenue suit le camp, la peau et la corpulence restent
	FHotPointApparence Choix = DefautBandit;
	Choix.Peau = 5;
	Choix.Corpulence = 230;
	const FHotPointApparence Policier = AccorderAuCamp(Choix, EHotPointEquipe::Police);
	TestEqual(TEXT("Bandit devenu policier : tenue par défaut de la police"), Policier.Tenue, DefautPolice.Tenue);
	TestEqual(TEXT("… même peau"), Policier.Peau, Choix.Peau);
	TestEqual(TEXT("… même corpulence"), Policier.Corpulence, Choix.Corpulence);
	TestEqual(TEXT("Un choix valable reste tel quel"), AccorderAuCamp(Choix, EHotPointEquipe::Bandit), Choix);
	FHotPointApparence Abime = Choix;
	Abime.Tenue = TEXT("TENUE_RETIREE");
	Abime.Peau = 200;
	const FHotPointApparence Repare = AccorderAuCamp(Abime, EHotPointEquipe::Bandit);
	TestTrue(TEXT("Un profil abîmé (tenue retirée, peau hors liste) est rendu valable"), Valider(Repare, EHotPointEquipe::Bandit, Raison));

	// pièces : celles de la tenue, plus le corps qu'elle ne cache pas
	FHotPointLigneTenue Tenue;
	TestTrue(TEXT("La tenue par défaut des bandits existe"), TrouverTenue(DefautBandit.Tenue, Tenue));
	const TArray<FHotPointLignePiece> Pieces = PiecesDe(DefautBandit);
	TSet<FName> Caches;
	int32 PiecesDeTenue = 0;
	for (const FName NomPiece : Liste(Tenue.pieces))
	{
		FHotPointLignePiece Piece;
		if (TrouverPiece(NomPiece, Piece))
		{
			Caches.Append(Liste(Piece.cache));
			++PiecesDeTenue;
		}
	}
	for (const FHotPointLignePiece& Piece : Pieces)
	{
		TestFalse(FString::Printf(TEXT("%s : un emplacement caché par la tenue n'est pas construit"), *Piece.Nom.ToString()), Caches.Contains(Piece.emplacement));
	}
	TestTrue(TEXT("Toutes les pièces de la tenue sont construites"), Pieces.Num() >= PiecesDeTenue);
	TestEqual(TEXT("Tenue inconnue : aucune pièce"), PiecesDe(Inconnue).Num(), 0);

	// jamais deux pièces au même emplacement (les bras entiers et les mains seules, par exemple)
	for (const FHotPointLigneTenue& T : ToutesLesTenues())
	{
		FHotPointApparence A = DefautBandit;
		A.Tenue = T.Nom;
		TSet<FName> Vus;
		int32 Doublons = 0;
		for (const FHotPointLignePiece& P : PiecesDe(A))
		{
			Doublons += Vus.Contains(P.emplacement) ? 1 : 0;
			Vus.Add(P.emplacement);
		}
		TestEqual(FString::Printf(TEXT("Tenue %s : jamais deux pièces au même emplacement"), *T.Nom.ToString()), Doublons, 0);
		TestFalse(FString::Printf(TEXT("Tenue %s : pas les bras entiers et les mains seules à la fois"), *T.Nom.ToString()),
			Vus.Contains(TEXT("Corps_Bras")) && Vus.Contains(TEXT("Corps_Mains")));
		// Attention aux noms du pack police : SKM_Hands (pièce CORPS_MAINS, emplacement Corps_Mains) est le BRAS, de l'épaule au
		// poignet (hauteur 102 à 138 cm) ; SKM_Wrist (CORPS_POIGNETS, Corps_Poignets) est la MAIN (89 à 106 cm). Le 06/11, le bras
		// laissé sous le pull dépassait au dos des coudes (taches couleur peau, photos Saved/Claude/TP1/photos/drapeau/).
		// Tous nos hauts ont des manches longues : sous un haut, ni torse ni bras du corps ; sous des gants, pas de main.
		if (Vus.Contains(TEXT("Haut")))
		{
			TestFalse(FString::Printf(TEXT("Tenue %s : manches longues : aucun torse ni bras du corps dessous"), *T.Nom.ToString()),
				Vus.Contains(TEXT("Corps_Torse")) || Vus.Contains(TEXT("Corps_Bras")) || Vus.Contains(TEXT("Corps_Mains")));
		}
		if (Vus.Contains(TEXT("Mains")))
		{
			TestFalse(FString::Printf(TEXT("Tenue %s : gants : aucune main du corps dessous"), *T.Nom.ToString()),
				Vus.Contains(TEXT("Corps_Poignets")));
		}
	}

	// cheveux et barbe (demande du créateur, 06/11)
	const TArray<FName> Coupes = PiecesDeLEmplacement(EmplacementCheveux());
	const TArray<FName> Barbes = PiecesDeLEmplacement(EmplacementBarbe());
	TestFalse(TEXT("Par défaut : une coupe"), DefautBandit.Cheveux.IsNone());
	TestTrue(TEXT("Par défaut : sans barbe"), DefautBandit.Barbe.IsNone());
	FHotPointApparence Poils = DefautBandit;
	Poils.Cheveux = Coupes.Last();
	Poils.Barbe = Barbes.Last();
	Poils.CouleurCheveux = 7;
	TestTrue(TEXT("Une coupe, une barbe et la couleur n° 7 : acceptées"), Valider(Poils, EHotPointEquipe::Bandit, Raison));
	Poils.Cheveux = NAME_None;
	Poils.Barbe = NAME_None;
	TestTrue(TEXT("Rasé et sans barbe : accepté"), Valider(Poils, EHotPointEquipe::Bandit, Raison));
	FHotPointApparence MauvaisPoils = DefautBandit;
	MauvaisPoils.Cheveux = TEXT("COUPE_INCONNUE");
	TestFalse(TEXT("Coupe inconnue : refusée"), Valider(MauvaisPoils, EHotPointEquipe::Bandit, Raison));
	MauvaisPoils = DefautBandit;
	MauvaisPoils.Cheveux = Barbes[0];
	TestFalse(TEXT("Une barbe à la place des cheveux : refusée"), Valider(MauvaisPoils, EHotPointEquipe::Bandit, Raison));
	MauvaisPoils = DefautBandit;
	MauvaisPoils.Barbe = TEXT("PULL_SOLDAT");
	TestFalse(TEXT("Un vêtement à la place de la barbe : refusé"), Valider(MauvaisPoils, EHotPointEquipe::Bandit, Raison));
	MauvaisPoils = DefautBandit;
	MauvaisPoils.CouleurCheveux = 8;
	TestFalse(TEXT("Couleur de cheveux n° 8 : refusée"), Valider(MauvaisPoils, EHotPointEquipe::Bandit, Raison));
	MauvaisPoils.Cheveux = TEXT("COUPE_RETIREE");
	TestTrue(TEXT("Profil avec coupe retirée et couleur hors liste : rendu valable"), Valider(AccorderAuCamp(MauvaisPoils, EHotPointEquipe::Bandit), EHotPointEquipe::Bandit, Raison));

	// ce qui cache les cheveux et la barbe : casquette (cheveux), cagoule (cheveux et barbe) ; ailleurs, ils sont construits
	for (const FHotPointLigneTenue& T : ToutesLesTenues())
	{
		FHotPointApparence A = DefautBandit;
		A.Tenue = T.Nom;
		A.Cheveux = Coupes[0];
		A.Barbe = Barbes[0];
		TSet<FName> CachesTenue;
		for (const FName NomPiece : Liste(T.pieces))
		{
			FHotPointLignePiece P;
			if (TrouverPiece(NomPiece, P))
			{
				CachesTenue.Append(Liste(P.cache));
			}
		}
		TSet<FName> Construits;
		for (const FHotPointLignePiece& P : PiecesDe(A))
		{
			Construits.Add(P.Nom);
		}
		TestEqual(FString::Printf(TEXT("Tenue %s : cheveux construits seulement s'ils ne sont pas cachés"), *T.Nom.ToString()),
			Construits.Contains(Coupes[0]), !CachesTenue.Contains(EmplacementCheveux()));
		TestEqual(FString::Printf(TEXT("Tenue %s : barbe construite seulement si elle n'est pas cachée"), *T.Nom.ToString()),
			Construits.Contains(Barbes[0]), !CachesTenue.Contains(EmplacementBarbe()));
	}

	TestEqual(TEXT("Liste : espaces et vides ignorés"), Liste(TEXT(" a | b||c ")), TArray<FName>({ TEXT("a"), TEXT("b"), TEXT("c") }));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTP1CorpulenceTest, "HotPoint.TP1.Donnees.Corpulence", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointTP1CorpulenceTest::RunTest(const FString& Parameters)
{
	using namespace HotPointPersonnages;

	TestEqual(TEXT("Octet 0 = curseur -1 (mince)"), Curseur(0), -1.f);
	TestEqual(TEXT("Octet 255 = curseur +1 (fort)"), Curseur(255), 1.f);
	TestTrue(TEXT("Octet 128 ≈ milieu"), FMath::Abs(Curseur(128)) < 0.01f);

	float Mince = -1.f, Fort = -1.f;
	PoidsMorphs(0, Mince, Fort);
	TestEqual(TEXT("Octet 0 : Mince = 1"), Mince, 1.f);
	TestEqual(TEXT("Octet 0 : Fort = 0"), Fort, 0.f);
	PoidsMorphs(255, Mince, Fort);
	TestEqual(TEXT("Octet 255 : Mince = 0"), Mince, 0.f);
	TestEqual(TEXT("Octet 255 : Fort = 1"), Fort, 1.f);
	for (const int32 Milieu : { 127, 128 })
	{
		PoidsMorphs(static_cast<uint8>(Milieu), Mince, Fort);
		TestTrue(FString::Printf(TEXT("Octet %d (milieu) : aucun morph"), Milieu), Mince == 0.f && Fort == 0.f);
	}

	int32 Erreurs = 0;
	for (int32 N = 0; N <= 255; ++N)
	{
		PoidsMorphs(static_cast<uint8>(N), Mince, Fort);
		Erreurs += Octet(Curseur(static_cast<uint8>(N))) != N ? 1 : 0;
		Erreurs += (Mince > 0.f && Fort > 0.f) ? 1 : 0; // jamais les deux morphs à la fois
		Erreurs += (Mince < 0.f || Mince > 1.f || Fort < 0.f || Fort > 1.f) ? 1 : 0;
	}
	TestEqual(TEXT("Pour chaque octet : aller-retour exact, un seul morph, poids entre 0 et 1"), Erreurs, 0);
	TestEqual(TEXT("Curseur hors bornes ramené : -3 → 0"), Octet(-3.f), static_cast<uint8>(0));
	TestEqual(TEXT("Curseur hors bornes ramené : 3 → 255"), Octet(3.f), static_cast<uint8>(255));
	TestNotEqual(TEXT("Deux noms de morphs différents"), NomMorphMince(), NomMorphFort());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTP1ArmesDonneesTest, "HotPoint.TP1.Donnees.Armes", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointTP1ArmesDonneesTest::RunTest(const FString& Parameters)
{
	using namespace HotPointPersonnages;

	const TArray<FHotPointLignePointArme> Points = TousLesPointsArme();
	TSet<FName> NomsPoints;
	for (const FHotPointLignePointArme& Point : Points)
	{
		NomsPoints.Add(Point.Nom);
	}
	for (const TCHAR* Attendu : { TEXT("MAIN_DROITE"), TEXT("ETUI_PISTOLET"), TEXT("ETUI_COUTEAU"), TEXT("DOS"), TEXT("DOS_CROISE") })
	{
		TestTrue(FString::Printf(TEXT("Le point d'arme %s existe"), Attendu), NomsPoints.Contains(FName(Attendu)));
	}
	for (const FHotPointLignePointArme& Point : Points)
	{
		TestFalse(FString::Printf(TEXT("Point %s : un os"), *Point.Nom.ToString()), Point.os.IsNone());
		TestFalse(FString::Printf(TEXT("Point %s : une zone"), *Point.Nom.ToString()), Point.zone.IsNone());
		if (!Point.remplacement.IsNone())
		{
			TestTrue(FString::Printf(TEXT("Point %s : son remplacement %s existe"), *Point.Nom.ToString(), *Point.remplacement.ToString()), NomsPoints.Contains(Point.remplacement));
		}
	}

	// chaque tenue laisse une place à chaque arme (le point lui-même, ou son remplacement)
	for (const FHotPointLigneTenue& Tenue : ToutesLesTenues())
	{
		for (const TCHAR* Point : { TEXT("MAIN_DROITE"), TEXT("ETUI_PISTOLET"), TEXT("ETUI_COUTEAU"), TEXT("DOS") })
		{
			TestFalse(FString::Printf(TEXT("Tenue %s : une place pour l'arme au point %s"), *Tenue.Nom.ToString(), Point), PointArmeEffectif(Tenue.Nom, Point).IsNone());
		}
	}
	TestTrue(TEXT("Tenue inconnue : aucun point"), PointArmeEffectif(TEXT("TENUE_QUI_N_EXISTE_PAS"), TEXT("DOS")).IsNone());

	// règle du créateur (06/11) : 2 armes au plus, couteau compris ; chaque arme du jeu a une place rangée
	const TArray<FName> Armes = HotPointTablesJeu::NomsArmes();
	for (const FName Arme : Armes)
	{
		TestFalse(FString::Printf(TEXT("L'arme %s a une place où se ranger"), *Arme.ToString()), PointDeRangement(Arme).IsNone());
	}
	FString Raison;
	TArray<FHotPointPlaceArme> Places;
	for (const FHotPointLigneTenue& Tenue : ToutesLesTenues())
	{
		// au départ et à chaque réapparition : couteau et pistolet
		TestTrue(FString::Printf(TEXT("Tenue %s : couteau et pistolet rangés"), *Tenue.Nom.ToString()),
			PlacerArmes(Tenue.Nom, NAME_None, { TEXT("COUTEAU"), TEXT("PISTOLET") }, Places, Raison));
		for (const FName A : Armes)
		{
			for (const FName B : Armes)
			{
				if (A == B)
				{
					continue;
				}
				// chaque paire tient : les deux rangées, ou l'une en main et l'autre rangée ; jamais deux armes dans la même zone
				TestTrue(FString::Printf(TEXT("Tenue %s : %s et %s rangés (%s)"), *Tenue.Nom.ToString(), *A.ToString(), *B.ToString(), *Raison),
					PlacerArmes(Tenue.Nom, NAME_None, { A, B }, Places, Raison));
				TestTrue(FString::Printf(TEXT("Tenue %s : %s en main, %s rangé (%s)"), *Tenue.Nom.ToString(), *A.ToString(), *B.ToString(), *Raison),
					PlacerArmes(Tenue.Nom, A, { B }, Places, Raison) && Places.Num() == 2 && Places[0].Point == PointMain());
			}
		}
		TestFalse(FString::Printf(TEXT("Tenue %s : 3 armes refusées (2 au plus, couteau compris)"), *Tenue.Nom.ToString()),
			PlacerArmes(Tenue.Nom, TEXT("COUTEAU"), { TEXT("PISTOLET"), TEXT("MITRAILLETTE") }, Places, Raison));
		TestTrue(FString::Printf(TEXT("Tenue %s : jamais plus de 2 armes affichées"), *Tenue.Nom.ToString()), Places.Num() <= ArmesMax);
	}
	TestFalse(TEXT("La même arme en main et rangée : refusée"), PlacerArmes(ParDefaut(EHotPointEquipe::Bandit).Tenue, TEXT("PISTOLET"), { TEXT("PISTOLET") }, Places, Raison));

	// chaque zone occupée par une pièce est une zone de point d'arme (sinon « jamais deux armes au même endroit » ne tiendrait
	// qu'aux noms : relecture du 06/11)
	TSet<FName> ZonesDesPoints;
	for (const FHotPointLignePointArme& Point : Points)
	{
		ZonesDesPoints.Add(Point.zone);
	}
	for (const FHotPointLignePiece& Piece : ToutesLesPieces())
	{
		for (const FName Zone : Liste(Piece.zones))
		{
			TestTrue(FString::Printf(TEXT("Pièce %s : sa zone %s est une zone d'arme"), *Piece.Nom.ToString(), *Zone.ToString()), ZonesDesPoints.Contains(Zone));
		}
	}

	TestFalse(TEXT("Une arme sans place est refusée"), PlacerArmes(ParDefaut(EHotPointEquipe::Bandit).Tenue, NAME_None, { TEXT("ARME_INCONNUE") }, Places, Raison));
	TestTrue(TEXT("Point inconnu : aucun point"), PointArmeEffectif(ParDefaut(EHotPointEquipe::Bandit).Tenue, TEXT("POINT_INCONNU")).IsNone());
	return true;
}

// ---- Outil d'atelier ----

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointOutilTablesPersonnages, "Atelier.CreerTablesPersonnages", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHotPointOutilTablesPersonnages::RunTest(const FString& Parameters)
{
	bool bToutBon = true;
	for (const HotPointPersonnages::FDescription& Description : HotPointPersonnages::Toutes())
	{
		FHotPointTableCsv& Csv = Description.Table();
		const FString Chemin = Csv.CheminTable();
		const FString NomAsset = FPackageName::ObjectPathToObjectName(Chemin);
		const FString Dossier = FPackageName::GetLongPackagePath(FPackageName::ObjectPathToPackageName(Chemin));

		UDataTable* Table = LoadObject<UDataTable>(nullptr, *Chemin);
		if (!Table)
		{
			IAssetTools& Outils = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();
			UDataTableFactory* Fabrique = NewObject<UDataTableFactory>();
			Fabrique->Struct = Description.Structure();
			Table = Cast<UDataTable>(Outils.CreateAsset(NomAsset, Dossier, UDataTable::StaticClass(), Fabrique));
		}
		if (!TestNotNull(FString::Printf(TEXT("%s existe"), *NomAsset), Table))
		{
			bToutBon = false;
			continue;
		}

		FString Erreur;
		if (!TestTrue(FString::Printf(TEXT("%s remplie d'après %s et enregistrée"), *NomAsset, *Csv.CheminCsv()), Csv.MettreAJourTableLivree(Erreur)))
		{
			AddError(Erreur);
			bToutBon = false;
			continue;
		}
		AddInfo(FString::Printf(TEXT("%s : %d ligne(s)"), *NomAsset, Table->GetRowNames().Num()));
	}
	return bToutBon;
}

#endif
