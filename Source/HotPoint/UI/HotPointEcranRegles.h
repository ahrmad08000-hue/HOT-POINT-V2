// T86 (20/12) : la règle d'écran (fiche TASKS/T86-regle-ecran.md ; Docs/GDD-COMPLET/15 §2, §3.1, §5) : le monde d'abord.
// Ce qui est plein et au repos pâlit, ce qui ne sert pas s'efface, un seul message à la fois. TAB maintenu rallume tout.
// Cette classe ne dessine rien et ne décide d'aucune règle de jeu : elle regarde l'état affiché et tient des opacités.
// Chiffres : Data/Interface/RegleEcran.csv.

#pragma once

#include "CoreMinimal.h"

struct FHotPointEtatInterface;

/** L'opacité de chaque bloc, de 0 (pas dessiné) à 1 */
struct FHotPointOpacites
{
	float Vie = 1.f;
	float Bouclier = 1.f;
	float Chaleur = 1.f;
	/** Boussole et mini-carte */
	float Carte = 1.f;
	float Quartier = 1.f;
	float Cases = 1.f;
	/** Heure, camps, balance, vies : pas de minuterie permanente */
	float Partie = 1.f;
	/** Police : recherchés en ville */
	float Recherches = 1.f;
	/** Fil du central, renfort, « ce qui t'a trahi » : à la demande */
	float Details = 1.f;
};

/** Un message : une ligne, en haut au centre */
struct FHotPointMessageEcran
{
	/** Même clé qu'un message en attente : il le remplace (seul le plus frais compte) */
	FName Cle;
	FString Cartouche;
	FString Texte;
	FString Heure;
	FLinearColor Couleur = FLinearColor::White;
	/** 0 : reste jusqu'à ce qu'un autre attende */
	float DureeS = 4.f;
	int32 Priorite = 1;

	bool EstVide() const { return Texte.IsEmpty(); }
};

class FHotPointEcranRegles
{
public:
	static float Reglage(const TCHAR* Nom, float ParDefaut);
	static void Recharger();

	/** Une fois par image, après lecture de l'état */
	void MettreAJour(const FHotPointEtatInterface& E, float DeltaTime, bool bBouge, bool bConsulte);
	void Annoncer(FHotPointMessageEcran Message);

	const FHotPointOpacites& GetOpacites() const { return Opa; }
	const FHotPointMessageEcran& GetMessage() const { return Courant; }
	/** Fondu du message (0 à 1) */
	float GetMessageOpacite() const;
	int32 GetEnAttente() const { return Attente.Num(); }

private:
	void AvancerMessages(float DeltaTime);

	FHotPointOpacites Opa;
	bool bPremier = true;
	float CombatS = 0.f, VieS = 0.f, BouclierS = 0.f, ArretS = 0.f, QuartierS = 0.f, CasesS = 0.f, PartieS = 0.f, RecherchesS = 0.f;
	float VieVue = 0.f, BouclierVu = 0.f;
	int32 ChargeurVu = 0, CaseVue = 0, NombreVu = 0, ViesVues = -1, RecherchesVues = 0;
	bool bPrincipaleVue = false;
	FString QuartierVu, MomentVu;

	FHotPointMessageEcran Courant;
	float CourantAge = 0.f;
	TArray<FHotPointMessageEcran> Attente;
};
