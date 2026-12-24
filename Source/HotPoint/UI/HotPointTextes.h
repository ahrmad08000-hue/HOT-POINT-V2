// Les textes de l'interface en cinq langues (S14, fiche TASKS/TU1-interface.md, décision D9) : français (langue d'origine), anglais,
// chinois simplifié, russe, espagnol. Source : Data/Interface_Textes.csv, une ligne par texte (colonne « cle »), une colonne par langue.
//
// La langue de l'interface est À NOUS : on ne change pas la culture d'Unreal (FInternationalization::SetCurrentCulture), qui changerait
// aussi la langue de l'éditeur pendant un essai dans l'éditeur (avertissement d'Internationalization.h l.49). Les nombres sont écrits
// selon la langue choisie (FText::AsNumber avec la culture de cette langue).
// Les messages venus d'autres systèmes, écrits en français (« E — Monter ») : lignes « fr:<message> » du même CSV (TraduireMessage).

#pragma once

#include "CoreMinimal.h"
#include "Internationalization/Culture.h"

namespace HotPointUI
{
	/** Lit un CSV (virgules, champs entre guillemets possibles) : une table par ligne, colonne → valeur ; renvoie faux si le fichier manque */
	bool LireCsv(const FString& CheminDepuisProjet, TArray<TMap<FString, FString>>& Lignes);

	/** Un nombre lu dans une cellule (0 si vide ou faux) */
	float Nombre(const TMap<FString, FString>& Ligne, const TCHAR* Colonne, float ParDefaut = 0.f);
	FString Chaine(const TMap<FString, FString>& Ligne, const TCHAR* Colonne);

	/** En majuscules, accents compris (« MUSÉE ») : FString::ToUpper ne change que les lettres sans accent */
	inline FString Majuscules(const FString& T) { return FText::FromString(T).ToUpper().ToString(); }

	/** Un réglage de l'interface : ligne `Nom` de Data/Interface.csv (colonnes Name, valeur) ; `ParDefaut` s'il manque */
	float Reglage(const TCHAR* Nom, float ParDefaut);

	/** Relit Data/Interface.csv (essais) */
	void RechargerReglages();
}

class FHotPointTextes
{
public:
	/** Les codes des langues, dans l'ordre : fr, en, zh-Hans, ru, es */
	static const TArray<FString>& Langues();

	/** Le nom d'une langue écrit dans cette langue (Français, English, 简体中文, Русский, Español) */
	static FText NomLangue(const FString& Code);

	/** La langue en service */
	static const FString& Langue();

	/** Change la langue (sans redémarrer) ; faux si ce n'est pas une des cinq */
	static bool DefinirLangue(const FString& Code);

	/** La langue de Windows ramenée à une des cinq (anglais si elle n'y est pas) */
	static FString LangueDuSysteme();

	/** Le texte d'une clé dans la langue en service ; à défaut le français, à défaut « [clé] » */
	static FText T(const FString& Cle);

	/** Avec des valeurs {0}, {1}… */
	static FText F(const FString& Cle, const FFormatOrderedArguments& Valeurs);

	/** Un nombre écrit selon la langue (1 250 en français, 1,250 en anglais) */
	static FText Nombre(int64 Valeur);

	/** Un temps « m:ss » (toujours deux chiffres pour les secondes) */
	static FText Temps(float Secondes);

	/** Un message venu d'un autre système, écrit en français : sa traduction s'il y en a une, sinon le message tel quel */
	static FText TraduireMessage(const FText& Message);

	// ---- Essais ----

	/** Le texte brut d'une clé dans une langue ; vide s'il manque */
	static FString Brut(const FString& Cle, const FString& Code);
	static TArray<FString> Cles();
	static void Recharger();

	/** Change à chaque changement de langue : les écrans se reconstruisent quand il change */
	static uint32 Version();

private:
	static void Assurer();
};
