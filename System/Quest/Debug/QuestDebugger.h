#pragma once

#include "CoreMinimal.h"
#include "../../../../Data/QuestDefinition.h"
#include "System/Quest/Component/QuestProgressionManager.h"

class UQuestInstance;
class UQuestManager;

#if WITH_EDITOR

class FQuestDebugger
{
public:
	static void LogQuestState(const UQuestInstance* Quest);
	static void LogAllQuests(const UQuestManager* Manager);
	static void ValidateQuestChain(const TArray<FQuestChainNode>& QuestChain);

private:
	static void CheckForCircularDependencies(const FQuestChainNode& Node, const TArray<FQuestChainNode>& Chain, TSet<FName>& Visited);
};

#endif // WITH_EDITOR
