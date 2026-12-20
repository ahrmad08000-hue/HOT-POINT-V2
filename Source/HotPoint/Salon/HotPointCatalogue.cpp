#include "Salon/HotPointCatalogue.h"

#include "HotPoint.h"
#include "Misc/Paths.h"
#include "Salon/HotPointBoutique.h"
#include "UI/HotPointTextes.h"

namespace HotPointCatalogue
{
	namespace CatalogueInterne
	{
		using FLigne = TMap<FString, FString>;

		struct FTout
		{
			bool bLu = false;
			TMap<FName, FObjet> Objets;
			TMap<FName, FRecette> Recettes;
			TSet<FName> Matieres;
			/** Valeur minimale, unités ; de la plus petite à la plus grande */
			TArray<TPair<int32, int32>> Demontage;
			TArray<FString> Erreurs;
		};

		FTout& Donnees()
		{
			static FTout T;
			return T;
		}

		FString Texte(const FLigne& L, const TCHAR* C) { return HotPointUI::Chaine(L, C).TrimStartAndEnd(); }
		FName Nom(const FLigne& L, const TCHAR* C) { const FString S = Texte(L, C); return S.IsEmpty() ? NAME_None : FName(*S); }
		int32 Entier(const FLigne& L, const TCHAR* C) { return FMath::RoundToInt(HotPointUI::Nombre(L, C)); }

		TArray<FLigne> Lire(FTout& T, const TCHAR* Table)
		{
			TArray<FLigne> Lignes;
			const FString Chemin = FString::Printf(TEXT("Data/Catalogue/%s.csv"), Table);
			if (!HotPointUI::LireCsv(Chemin, Lignes) || Lignes.Num() == 0)
			{
				T.Erreurs.Add(FString::Printf(TEXT("%s absent ou vide"), *Chemin));
			}
			return Lignes;
		}

		/** « A:1;B:2 » ou « a=1;b=2 » */
		template <typename TypeValeur>
		TMap<FName, TypeValeur> Paires(const FString& S, const TCHAR* Separateur)
		{
			TMap<FName, TypeValeur> R;
			TArray<FString> Morceaux;
			S.ParseIntoArray(Morceaux, TEXT(";"));
			for (const FString& M : Morceaux)
			{
				FString Cle, Valeur;
				if (M.Split(Separateur, &Cle, &Valeur)) { R.Add(FName(*Cle.TrimStartAndEnd()), static_cast<TypeValeur>(FCString::Atof(*Valeur))); }
			}
			return R;
		}

		FTout& Lues()
		{
			FTout& T = Donnees();
			if (T.bLu)
			{
				return T;
			}
			T = FTout();
			T.bLu = true;
			for (const FLigne& L : Lire(T, TEXT("Objets")))
			{
				FObjet O;
				O.Nom = Nom(L, TEXT("Name"));
				O.Famille = Nom(L, TEXT("famille"));
				O.NomAffiche = Texte(L, TEXT("nom"));
				O.Effet = Texte(L, TEXT("effet"));
				O.Niveau = Entier(L, TEXT("niveau"));
				O.bEnJeu = Texte(L, TEXT("etat")) == TEXT("JEU");
				O.TableJeu = Texte(L, TEXT("table_jeu"));
				O.LigneJeu = Nom(L, TEXT("ligne_jeu"));
				O.Tache = Texte(L, TEXT("tache"));
				O.bModele3D = Entier(L, TEXT("modele3d")) != 0;
				if (O.Nom.IsNone() || T.Objets.Contains(O.Nom))
				{
					T.Erreurs.Add(FString::Printf(TEXT("Objets : nom vide ou en double (%s)"), *O.Nom.ToString()));
					continue;
				}
				T.Objets.Add(O.Nom, MoveTemp(O));
			}
			for (const FLigne& L : Lire(T, TEXT("Chiffres")))
			{
				const FName Cle = Nom(L, TEXT("cle"));
				FObjet* O = T.Objets.Find(Nom(L, TEXT("objet")));
				if (!O || Cle.IsNone() || O->Chiffres.Contains(Cle) || !Texte(L, TEXT("valeur")).IsNumeric())
				{
					T.Erreurs.Add(FString::Printf(TEXT("Chiffres : ligne fausse (%s, %s)"), *Texte(L, TEXT("objet")), *Cle.ToString()));
					continue;
				}
				O->Chiffres.Add(Cle, HotPointUI::Nombre(L, TEXT("valeur")));
			}
			TSet<FName> AvecUsage;
			for (const FLigne& L : Lire(T, TEXT("Usages")))
			{
				FObjet* O = T.Objets.Find(Nom(L, TEXT("Name")));
				if (!O || AvecUsage.Contains(O->Nom))
				{
					T.Erreurs.Add(FString::Printf(TEXT("Usages : objet inconnu ou en double (%s)"), *Texte(L, TEXT("Name"))));
					continue;
				}
				AvecUsage.Add(O->Nom);
				O->Usage = Texte(L, TEXT("usage"));
				O->Detournements = Texte(L, TEXT("detournements"));
				O->Trace = Texte(L, TEXT("trace"));
				O->Matiere = Nom(L, TEXT("matiere"));
				O->Unites = Entier(L, TEXT("unites"));
			}
			for (const FLigne& L : Lire(T, TEXT("Matieres"))) { T.Matieres.Add(Nom(L, TEXT("Name"))); }
			for (const FLigne& L : Lire(T, TEXT("Demontage"))) { T.Demontage.Emplace(Entier(L, TEXT("valeur_min")), Entier(L, TEXT("unites"))); }
			T.Demontage.Sort([](const TPair<int32, int32>& A, const TPair<int32, int32>& B) { return A.Key < B.Key; });
			for (const FLigne& L : Lire(T, TEXT("Recettes")))
			{
				FRecette R;
				R.Nom = Nom(L, TEXT("Name"));
				R.NomAffiche = Texte(L, TEXT("nom"));
				R.Ingredients = Paires<int32>(Texte(L, TEXT("ingredients")), TEXT(":"));
				R.Donne = Nom(L, TEXT("donne"));
				R.Chiffres = Paires<float>(Texte(L, TEXT("chiffres")), TEXT("="));
				T.Recettes.Add(R.Nom, MoveTemp(R));
			}
			return T;
		}

		/** Les noms d'une table vivante de Data/ (Name ou id) */
		TSet<FName> NomsTable(const FString& Table)
		{
			TSet<FName> R;
			TArray<FLigne> Lignes;
			HotPointUI::LireCsv(FString::Printf(TEXT("Data/%s.csv"), *Table), Lignes);
			for (const FLigne& L : Lignes) { R.Add(Nom(L, TEXT("Name"))); }
			return R;
		}
	}

	using namespace CatalogueInterne;

	const TMap<FName, FObjet>& Objets() { return Lues().Objets; }
	const FObjet* Trouver(FName Nom) { return Lues().Objets.Find(Nom); }
	const TMap<FName, FRecette>& Recettes() { return Lues().Recettes; }

	float Chiffre(FName Objet, FName Cle, float ParDefaut)
	{
		const FObjet* O = Trouver(Objet);
		const float* V = O ? O->Chiffres.Find(Cle) : nullptr;
		return V ? *V : ParDefaut;
	}

	int32 UnitesPour(int32 ValeurDollars)
	{
		int32 Unites = 0;
		for (const TPair<int32, int32>& P : Lues().Demontage)
		{
			if (ValeurDollars >= P.Key) { Unites = P.Value; }
		}
		return Unites;
	}

	void Recharger()
	{
		Donnees() = FTout();
		Lues();
	}

	void Verifier(TArray<FString>& Erreurs)
	{
		const FTout& T = Lues();
		Erreurs.Append(T.Erreurs);
		auto Faux = [&Erreurs](FName Qui, const FString& Quoi) { Erreurs.Add(FString::Printf(TEXT("%s : %s"), *Qui.ToString(), *Quoi)); };

		// ---- Les objets ----
		const TSet<FName> ArmesAVenir = NomsTable(TEXT("Catalogue/Armes"));
		TMap<FString, TSet<FName>> Vivantes;
		for (const TPair<FName, FObjet>& P : T.Objets)
		{
			const FObjet& O = P.Value;
			if (O.NomAffiche.IsEmpty()) { Faux(O.Nom, TEXT("sans nom affiché")); }
			if (O.Niveau < 1 || O.Niveau > 30) { Faux(O.Nom, FString::Printf(TEXT("niveau %d hors de 1 à 30"), O.Niveau)); }
			if (O.Detournements.IsEmpty()) { Faux(O.Nom, TEXT("aucun usage dans Usages.csv (document 10 : chaque objet a sa ligne)")); }
			if ((O.Unites > 0) != !O.Matiere.IsNone() || (!O.Matiere.IsNone() && !T.Matieres.Contains(O.Matiere))) { Faux(O.Nom, TEXT("matière et unités ne vont pas ensemble")); }
			if (O.bEnJeu)
			{
				if (!FPaths::FileExists(FPaths::ProjectDir() / TEXT("Data") / (O.TableJeu + TEXT(".csv")))) { Faux(O.Nom, TEXT("en jeu, mais sa table n'existe pas : ") + O.TableJeu); continue; }
				if (!Vivantes.Contains(O.TableJeu)) { Vivantes.Add(O.TableJeu, NomsTable(O.TableJeu)); }
				if (!O.LigneJeu.IsNone() && !Vivantes[O.TableJeu].Contains(O.LigneJeu)) { Faux(O.Nom, FString::Printf(TEXT("ligne %s absente de Data/%s.csv"), *O.LigneJeu.ToString(), *O.TableJeu)); }
				continue;
			}
			if (!O.Tache.StartsWith(TEXT("T"))) { Faux(O.Nom, TEXT("pas en jeu, et aucune tâche ne le construit")); }
			if (O.Chiffres.Num() == 0) { Faux(O.Nom, TEXT("aucun chiffre")); }
			if (O.Famille == TEXT("ARME") && !ArmesAVenir.Contains(O.Nom)) { Faux(O.Nom, TEXT("absente de Data/Catalogue/Armes.csv")); }
		}

		// ---- La boutique : l'en jeu et l'à venir ne se mélangent pas, chaque prix est tenable ----
		const float PartMax = HotPointBoutique::Reglage(TEXT("valeur_part_max_pct"), 60.f) / 100.f;
		TArray<FLigne> Boutique;
		HotPointUI::LireCsv(TEXT("Data/Boutique.csv"), Boutique);
		TSet<FName> Vus;
		for (const FLigne& L : Boutique)
		{
			const FName A = Nom(L, TEXT("Name"));
			const FName Objet = Nom(L, TEXT("objet"));
			const int32 Niveau = Entier(L, TEXT("niveau")), Prix = Entier(L, TEXT("prix")), Valeur = Entier(L, TEXT("valeur"));
			const bool bPret = Entier(L, TEXT("pret")) != 0;
			if (Vus.Contains(A)) { Faux(A, TEXT("deux fois dans la boutique")); }
			Vus.Add(A);
			if (Niveau < 1 || Niveau > 30) { Faux(A, TEXT("niveau hors de 1 à 30")); }
			if (Valeur > HotPointBoutique::Plafond(Niveau)) { Faux(A, FString::Printf(TEXT("achetable au niveau %d mais impossible à emporter (%d $, plafond %d $)"), Niveau, Valeur, HotPointBoutique::Plafond(Niveau))); }
			const FString Camp = Texte(L, TEXT("camp"));
			if (Camp != TEXT("VOLEUR") && Camp != TEXT("POLICE") && Camp != TEXT("TOUS")) { Faux(A, TEXT("camp inconnu")); }
			if (Camp == TEXT("POLICE") && Texte(L, TEXT("monnaie")) == TEXT("SALE")) { Faux(A, TEXT("la police n'a pas d'argent sale")); }
			if (bPret)
			{
				continue; // vérifié par HotPoint.TL1.Donnees
			}
			const FObjet* O = T.Objets.Find(Objet);
			if (!O || O->bEnJeu) { Faux(A, TEXT("« pret = 0 » mais absent du catalogue, ou déjà en jeu")); continue; }
			if (Prix <= 0) { Faux(A, TEXT("sans prix")); }
			if (O->Niveau != Niveau) { Faux(A, TEXT("le niveau n'est pas celui du catalogue")); }
			if (Valeur > FMath::CeilToInt(PartMax * HotPointBoutique::Plafond(Niveau))) { Faux(A, TEXT("prend trop du plafond à lui seul")); }
		}

		// ---- Les recettes ----
		for (const TPair<FName, FRecette>& P : T.Recettes)
		{
			const FRecette& R = P.Value;
			if (R.Ingredients.Num() == 0 || (R.Donne.IsNone() && R.Chiffres.Num() == 0)) { Faux(R.Nom, TEXT("recette sans ingrédient ou sans résultat")); }
			if (!R.Donne.IsNone() && !T.Objets.Contains(R.Donne)) { Faux(R.Nom, TEXT("donne un objet inconnu")); }
			for (const TPair<FName, int32>& I : R.Ingredients)
			{
				if (!Vivantes.Contains(TEXT("SacObjets"))) { Vivantes.Add(TEXT("SacObjets"), NomsTable(TEXT("SacObjets"))); }
				if (I.Value < 1 || (!T.Objets.Contains(I.Key) && !T.Matieres.Contains(I.Key) && !Vivantes[TEXT("SacObjets")].Contains(I.Key))) { Faux(R.Nom, TEXT("ingrédient inconnu : ") + I.Key.ToString()); }
			}
		}
	}
}
