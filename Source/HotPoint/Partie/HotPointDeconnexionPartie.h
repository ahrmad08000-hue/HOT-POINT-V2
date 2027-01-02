// La déconnexion et le retour (atelier B, lot 01 n° 14 ; règles : TASKS/PRODUCTION-AAA/01_partie-et-horloge.md B11, socle L10 ;
// méthode : fiche TASKS/TR1-regles-atelier-b.md, chose 11).
//
//   - Un joueur qui part pendant la partie jouée, avec un camp et encore en jeu (en jeu ou en attente de retour), devient ABSENT :
//     sa place est gardée reconnexion_s (120 s, depuis son départ). S'il était TENU (plaqué, à terre, menotté : crochet
//     FournisseurTenu, posé par le lot 02), c'est d'abord une arrestation confirmée. Un éliminé, un voleur parti avec le convoi ou
//     un joueur hors partie part simplement (OnJoueurParti de UHotPointPartie, comme avant).
//   - Son personnage reste deconnexion_sur_place_s (30 s) sur place sans contrôle (lot 08) ; pendant ce temps, ServeurAbsentTenu
//     (lot 02) compte une arrestation confirmée. À 30 s, OnDisparu : le corps disparaît, son sac tombe (lots 05 et 08).
//   - Revenu à temps (même identité : l'identifiant en ligne, sinon le nom), il retrouve son camp, ses vies, son compteur, son
//     expérience et sa chaleur, et réapparaît par la règle normale, sans vie perdue ni écran de retour. Sinon, à 120 s, au bilan,
//     ou à 0 vie : OnAbsenceFinie (« partie quittée » : comme « pas sorti », lot 05), place libérée.
//   - Chaque service range les données de l'absent sous son identité (OnAbsent) et les rend au nouveau joueur (OnRevenu) :
//     les références faibles vers des objets détruits sont égales entre elles (WeakObjectPtr.h:166), on ne peut donc pas
//     retrouver un absent par son ancien APlayerState.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Partie/HotPointPartieTypes.h"
#include "Core/HotPointEtatJoueur.h"
#include "HotPointDeconnexionPartie.generated.h"

class APlayerState;

/** Un joueur absent (parti pendant la partie, sa place gardée) */
struct FHotPointAbsence
{
	/** L'identifiant en ligne, sinon le nom du joueur */
	FString Identite;
	FHotPointService Service;
	FString Nom;
	EHotPointEquipe Camp = EHotPointEquipe::Aucune;
	/** Heure de la partie à son départ [s] */
	float DepuisS = 0.f;
	/** Temps de présence acquis au départ, hors absences précédentes. */
	float TempsEnVilleS = 0.f;
	/** Ses 30 s sur place sont passées (corps disparu, sac tombé) */
	bool bDisparu = false;
	/** Policier : l'IA a pris sa place pendant l'absence (elle la lui rend s'il revient) */
	bool bPlaceIA = false;
};

DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointSurAbsent, APlayerState* /*Joueur, encore là*/, const FHotPointAbsence& /*Absence*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FHotPointSurAbsence, const FHotPointAbsence& /*Absence*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointSurAbsenceFinie, const FHotPointAbsence& /*Absence*/, bool /*bElimine*/);

UCLASS()
class UHotPointDeconnexionPartie : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointDeconnexionPartie* Get(const UObject* Contexte);

	/** Crochet du lot 02 : ce joueur est-il tenu (plaqué, à terre, menotté) ? Sans crochet : personne */
	static TFunction<bool(const APlayerState*)>& FournisseurTenu();
	/** L'identité d'un joueur : son identifiant en ligne, sinon son nom */
	static FString Identite(const APlayerState* Joueur);

	/** UHotPointPartie, au départ d'un joueur (avant de le retirer) : vrai si sa place est gardée (il devient absent) */
	bool ServeurGarderPlace(APlayerState* Joueur, EHotPointEquipe Camp);
	/** UHotPointPartie, à l'inscription : vrai si c'est un absent qui revient à temps ; Camp : le sien */
	bool ServeurPreparerRetour(APlayerState* Joueur, EHotPointEquipe& Camp) const;
	/** UHotPointPartie, une fois le joueur réinscrit (son camp fixé) : les services lui rendent ses données (OnRevenu) */
	void ServeurConfirmerRetour(APlayerState* Joueur);
	/** Lot 02 : l'absent est plaqué ou mis à terre pendant ses 30 s sur place → arrestation confirmée ; faux sinon */
	bool ServeurAbsentTenu(const FString& Identite);
	/** UHotPointViesPartie : l'IA a pris la place de ce policier absent */
	void ServeurMarquerPlaceIA(const FString& Identite);
	/** Fin d'une absence (plus de vie, bilan) ; faux si elle n'existe pas */
	bool ServeurFinirAbsence(const FString& Identite, bool bElimine);

	/** Les absents de ce camp (places gardées) */
	int32 NbAbsents(EHotPointEquipe Camp) const;
	const FHotPointAbsence* TrouverAbsent(const FString& Identite) const;
	const TArray<FHotPointAbsence>& GetAbsents() const { return Absents; }

	/** Serveur : il vient de partir (il existe encore : son corps reste 30 s, lot 08) ; chaque service range ses données */
	FHotPointSurAbsent OnAbsent;
	/** Serveur : ses 30 s sur place sont passées (corps disparu, sac tombé au sol : lots 05 et 08) */
	FHotPointSurAbsence OnDisparu;
	/** Serveur : l'absent est tenu pendant ses 30 s sur place (arrestation confirmée ; UHotPointViesPartie retire une vie) */
	FHotPointSurAbsence OnAbsentTenu;
	/** Serveur : il revient à temps (Joueur : le nouveau) ; chaque service lui rend ses données */
	FHotPointSurAbsent OnRevenu;
	/** Serveur : son absence finit sans retour (« partie quittée ») ou il est éliminé pendant l'absence ; sa place est libérée */
	FHotPointSurAbsenceFinie OnAbsenceFinie;

	//~ Begin USubsystem
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	//~ End

private:
	bool EstServeur() const;
	void SurAvance(float Avant, float Apres);
	void SurMoment(EHotPointMomentPartie Ancien, EHotPointMomentPartie Nouveau);

	TArray<FHotPointAbsence> Absents;
	FDelegateHandle HAvance, HMoment;
};
