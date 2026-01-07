// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "QuestHelper.generated.h"

class AAdventureCharacter;

/**
 * Classe d'aide pour notifier le système de quête
 * À utiliser partout pour les progressions de quête
 */
UCLASS()
class TESTGAME_API UQuestHelper : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Notifie une progression d'objectif
	 * @param Character - Le personnage joueur
	 * @param QuestID - ID de la quête (ex: "HuntingBounty")
	 * @param ObjectiveID - ID de l'objectif (ex: "KillGoblins")
	 * @param ProgressAmount - Quantité de progrès à ajouter (ex: 1)
	 */
	UFUNCTION(BlueprintCallable, Category = "Quest|Helper")
	static void UpdateQuestProgress(
		AAdventureCharacter* Character,
		FName QuestID,
		FName ObjectiveID,
		int32 ProgressAmount = 1);

	/**
	 * Définit la progression d'un objectif (pour les objectifs uniques)
	 * @param Character - Le personnage joueur
	 * @param QuestID - ID de la quête
	 * @param ObjectiveID - ID de l'objectif
	 * @param NewProgress - Nouvelle valeur de progrès (ex: 1 pour complet)
	 */
	UFUNCTION(BlueprintCallable, Category = "Quest|Helper")
	static void SetQuestProgress(
		AAdventureCharacter* Character,
		FName QuestID,
		FName ObjectiveID,
		int32 NewProgress);

	/**
	 * Complète une quête manuellement
	 */
	UFUNCTION(BlueprintCallable, Category = "Quest|Helper")
	static void CompleteQuest(
		AAdventureCharacter* Character,
		FName QuestID);

	/**
	 * Échoue une quête manuellement
	 */
	UFUNCTION(BlueprintCallable, Category = "Quest|Helper")
	static void FailQuest(
		AAdventureCharacter* Character,
		FName QuestID);
};
