// 07.24 (07/12, session Développement) : l'écran du lancement PENDANT le chargement (fiche 07, B11 ; seuil : titre à 15 s au plus).
//
// Mesure du 07/12 (vrai lanceur) : moteur prêt à 5 s, instance de jeu du pack et ses Blueprints jusqu'à 25 s, carte de 25 à 35,6 s,
// fin de l'initialisation à 37,5 s ; l'écran titre (lot 07.29) n'arrivait qu'à 45 s parce qu'il attendait la carte.
// Méthode du moteur (celle du jeu d'exemple Lyra d'Epic, CommonStartupLoadingScreen) : ce module, chargé dans la phase PreLoadingScreen,
// enregistre un écran de chargement du moteur (EngineLoadingScreen, PreLoadScreen/Public/PreLoadScreenBase.h) ; le moteur le montre
// dès ~5 s et jusqu'à la fin de l'initialisation (carte comprise) : Runtime/Launch/Private/LaunchEngineLoop.cpp l.3852 et l.4888.
// Il montre les deux logos (2 s chacun) puis l'image du titre avec « POINT CHAUD » et « CHARGEMENT » ; l'écran titre du jeu
// (UHotPointLanceur) prend la suite sans refaire les logos, le travelling continue au même point (horloge du processus).
// Seulement avec -Titre (Tools\Jouer.bat) : rien pour les outils, les essais ni le serveur.

#pragma once

#include "CoreMinimal.h"

namespace HotPointChargement
{
	/** Les logos ont été montrés pendant le chargement (l'écran titre du jeu commence alors au titre) */
	HOTPOINTCHARGEMENT_API bool LogosMontres();
	/** Secondes depuis le début du processus quand l'image du titre s'est montrée pendant le chargement (-1 : jamais) */
	HOTPOINTCHARGEMENT_API double TitreMontreS();
	/** Le chemin de l'image du titre (lue sur le disque : hors du dépôt tant que le quota LFS est dépassé) */
	HOTPOINTCHARGEMENT_API FString CheminImageTitre();
}
