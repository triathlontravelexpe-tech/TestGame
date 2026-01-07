// Fill out your copyright notice in the Description page of Project Settings.


#include "System/Quest/Component/QuestProgressionManager.h"
#include "System/Quest/Component/QuestManager.h"

UQuestProgressionManager::UQuestProgressionManager()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UQuestProgressionManager::BeginPlay()
{
	Super::BeginPlay();
	AActor* Owner = GetOwner();
	if (Owner)
	{
		CachedQuestManager = Owner->FindComponentByClass<UQuestManager>();
	}
}

TArray<FName> UQuestProgressionManager::GetAvailableQuests() const
{
	TArray<FName> AvailableQuests;

	for (const auto& Pair : QuestChain)
	{
		if (ArePrerequisitesMet(Pair.Key))
		{
			AvailableQuests.Add(Pair.Key);
		}
	}

	return AvailableQuests;
}

TArray<FName> UQuestProgressionManager::GetNextQuests(FName QuestID) const
{
	const FQuestChainNode* Node = QuestChain.Find(QuestID);
	return Node ? Node->NextQuestIDs : TArray<FName>();
}

bool UQuestProgressionManager::ArePrerequisitesMet(FName QuestID) const
{
	if (!CachedQuestManager) return true;

	const FQuestChainNode* Node = QuestChain.Find(QuestID);
	if (!Node) return true;

	for (const FName& PrereqID : Node->PrerequisiteQuestIDs)
	{
		if (!CachedQuestManager->IsQuestCompleted(PrereqID))
		{
			return false;
		}
	}

	return true;
}

float UQuestProgressionManager::GetProgressionCompletion() const
{
	if (!CachedQuestManager || QuestChain.Num() == 0) return 0.0f;

	int32 CompletedCount = 0;
	for (const auto& Pair : QuestChain)
	{
		if (CachedQuestManager->IsQuestCompleted(Pair.Key))
		{
			CompletedCount++;
		}
	}

	return (float)CompletedCount / QuestChain.Num();
}

int32 UQuestProgressionManager::GetMainlineProgress() const
{
	if (!CachedQuestManager) return 0;

	int32 Progress = 0;
	for (const FName& QuestID : MainlineQuestChain)
	{
		if (CachedQuestManager->IsQuestCompleted(QuestID))
		{
			Progress++;
		}
		else
		{
			break;
		}
	}

	return Progress;
}

void UQuestProgressionManager::RegisterQuestChain(const FQuestChainNode& ChainNode)
{
	QuestChain.Add(ChainNode.QuestID, ChainNode);

	if (ChainNode.bIsMainlineQuest)
	{
		MainlineQuestChain.AddUnique(ChainNode.QuestID);
	}
}