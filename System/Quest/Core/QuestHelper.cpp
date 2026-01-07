// Fill out your copyright notice in the Description page of Project Settings.


#include "System/Quest/Core/QuestHelper.h"
#include "Player/AdventureCharacter.h"
#include "System/Quest/Component/QuestManager.h"

void UQuestHelper::UpdateQuestProgress(
	AAdventureCharacter* Character,
	FName QuestID,
	FName ObjectiveID,
	int32 ProgressAmount)
{
	if (!Character || !Character->QuestManager)
	{
		UE_LOG(LogTemp, Warning, TEXT("UpdateQuestProgress: Invalid character or quest manager"));
		return;
	}

	Character->QuestManager->UpdateObjectiveProgress(QuestID, ObjectiveID, ProgressAmount);

	// Debug
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Green,
			FString::Printf(TEXT("Quest Progress: %s - %s +%d"),
				*QuestID.ToString(),
				*ObjectiveID.ToString(),
				ProgressAmount));
	}
}

void UQuestHelper::SetQuestProgress(
	AAdventureCharacter* Character,
	FName QuestID,
	FName ObjectiveID,
	int32 NewProgress)
{
	if (!Character || !Character->QuestManager)
	{
		UE_LOG(LogTemp, Warning, TEXT("SetQuestProgress: Invalid character or quest manager"));
		return;
	}

	Character->QuestManager->SetObjectiveProgress(QuestID, ObjectiveID, NewProgress);

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Cyan,
			FString::Printf(TEXT("Quest Progress Set: %s - %s = %d"),
				*QuestID.ToString(),
				*ObjectiveID.ToString(),
				NewProgress));
	}
}

void UQuestHelper::CompleteQuest(
	AAdventureCharacter* Character,
	FName QuestID)
{
	if (!Character || !Character->QuestManager)
	{
		UE_LOG(LogTemp, Warning, TEXT("CompleteQuest: Invalid character or quest manager"));
		return;
	}

	Character->QuestManager->CompleteQuest(QuestID);

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Green,
			FString::Printf(TEXT("Quest Completed: %s"),
				*QuestID.ToString()));
	}
}

void UQuestHelper::FailQuest(
	AAdventureCharacter* Character,
	FName QuestID)
{
	if (!Character || !Character->QuestManager)
	{
		UE_LOG(LogTemp, Warning, TEXT("FailQuest: Invalid character or quest manager"));
		return;
	}

	Character->QuestManager->FailQuest(QuestID);

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Red,
			FString::Printf(TEXT("Quest Failed: %s"),
				*QuestID.ToString()));
	}
}