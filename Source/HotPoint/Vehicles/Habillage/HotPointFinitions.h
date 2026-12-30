// Finitions des vingt modèles jouables. Valeurs optiques et largeur du pneu uniquement.
// Les points de contact, les débattements de suspension et les performances ne changent pas.
#pragma once
#include "CoreMinimal.h"

namespace HotPointFinitions
{
	enum class EContraste : uint8 { Uni, Capot, Aero, Patrouille, Rapide, Historique };
	struct FSerie
	{
		float Metal, Satin, Vernis, Grain;
		float LargeurAV, LargeurAR;
		FColor Alliage, Accent;
		EContraste Contraste;
		bool bKit;
	};

	inline const FSerie* Serie(FName Ensemble)
	{
		using enum EContraste;
		static const TMap<FName,FSerie> Series = {
			//                   métal  base vernis grain  avant arrière   jantes            seconde teinte
			{TEXT("DA_Volute_Vrille"),    {.36f,.31f,.13f,.18f,1.02f,1.05f,{203,206,200},{46,46,51},Capot,true}},
			{TEXT("DA_Violane_Riff"),     {.26f,.35f,.15f,.08f,1.01f,1.04f,{196,162,112},{55,46,43},Uni,true}},
			{TEXT("DA_Violane_Tremolo"),  {.22f,.33f,.14f,.10f,1.02f,1.06f,{93,91,88},{56,54,49},Aero,true}},
			{TEXT("DA_Volute_Rebond"),    {.40f,.28f,.12f,.19f,1.03f,1.04f,{172,177,183},{32,49,47},Aero,true}},
			{TEXT("DA_Volute_Boucle"),    {.30f,.29f,.12f,.15f,1.02f,1.05f,{79,82,89},{39,41,46},Aero,true}},
			{TEXT("DA_Garrick_Boucan"),   {.41f,.34f,.15f,.21f,1.01f,1.06f,{202,180,133},{226,222,193},Uni,false}},
			{TEXT("DA_Garrick_Fournaise"),{.45f,.32f,.14f,.20f,1.02f,1.07f,{162,158,153},{36,36,39},Capot,true}},
			{TEXT("DA_Embrun_Frisson"),   {.48f,.30f,.13f,.24f,1.03f,1.06f,{188,162,121},{31,33,43},Aero,true}},
			{TEXT("DA_Violane_Toccata"),  {.28f,.29f,.12f,.13f,1.01f,1.04f,{201,203,197},{33,32,37},Aero,true}},
			{TEXT("DA_Kestrane_Alibi"),   {.35f,.30f,.11f,.18f,1.02f,1.04f,{82,92,104},{31,39,50},Aero,true}},
			{TEXT("DA_Volute_Quadrille"), {.31f,.31f,.14f,.12f,1.03f,1.04f,{183,191,202},{28,65,112},Patrouille,false}},
			{TEXT("DA_Volute_Schuss"),    {.39f,.33f,.16f,.16f,1.02f,1.06f,{158,171,182},{32,80,133},Patrouille,false}},
			{TEXT("DA_Embrun_Furet"),     {.37f,.32f,.14f,.16f,1.02f,1.05f,{183,189,193},{27,57,95},Patrouille,false}},
			{TEXT("DA_Kestrane_Cordon"),  {.36f,.33f,.16f,.15f,1.04f,1.04f,{174,187,190},{37,64,100},Patrouille,false}},
			{TEXT("DA_Violane_Fanfare"),  {.20f,.36f,.18f,.06f,1.01f,1.06f,{207,204,192},{225,225,209},Historique,false}},
			{TEXT("DA_Embrun_Fauve"),     {.43f,.31f,.13f,.17f,1.03f,1.05f,{140,152,170},{32,56,94},Rapide,false}},
			{TEXT("DA_Kestrane_Vigie"),   {.37f,.30f,.14f,.19f,1.03f,1.04f,{155,168,184},{35,76,121},Patrouille,false}},
			{TEXT("DA_Garrick_Molosse"),  {.44f,.33f,.15f,.19f,1.03f,1.07f,{159,163,173},{38,53,76},Rapide,false}},
			{TEXT("DA_Embrun_Masque"),    {.52f,.37f,.20f,.23f,1.01f,1.04f,{101,109,118},{47,53,65},Uni,false}},
			{TEXT("DA_Kestrane_Verdict"), {.48f,.30f,.12f,.20f,1.04f,1.05f,{154,166,185},{26,51,90},Rapide,false}}
		};
		return Series.Find(Ensemble);
	}

	inline bool PrepareeAuGarage(const FString& Nom)
	{
		const auto* S = Serie(FName(*(TEXT("DA_")+Nom)));
		return S && S->bKit;
	}
}
