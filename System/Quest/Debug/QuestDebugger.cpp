#if WITH_EDITOR

#include "System/Quest/Debug/QuestDebugger.h"
#include "System/Quest/Core/QuestInstance.h"
#include "System/Quest/Component/QuestManager.h"

void FQuestDebugger::LogQuestState(const UQuestInstance* Quest)
{
	if (!Quest) return;

	UE_LOG(LogTemp, Warning, TEXT("=== QUEST STATE ==="));
	if (Quest->QuestDefinition)
	{
		UE_LOG(LogTemp, Warning, TEXT("Quest ID: %s"), *Quest->QuestDefinition->QuestID.ToString());
		UE_LOG(LogTemp, Warning, TEXT("Quest Title: %s"), *Quest->QuestDefinition->QuestTitle.ToString());
	}
	UE_LOG(LogTemp, Warning, TEXT("Status: %d"), (int32)Quest->CurrentStatus);
	UE_LOG(LogTemp, Warning, TEXT("Progress: %.2f%%"), Quest->GetProgressPercent() * 100.0f);
	UE_LOG(LogTemp, Warning, TEXT("Elapsed Time: %.2f"), Quest->ElapsedTime);
}

void FQuestDebugger::LogAllQuests(const UQuestManager* Manager)
{
	if (!Manager) return;

	UE_LOG(LogTemp, Warning, TEXT("=== ALL QUESTS ==="));
	UE_LOG(LogTemp, Warning, TEXT("Active Quests: %d"), Manager->ActiveQuests.Num());
	UE_LOG(LogTemp, Warning, TEXT("Completed Quests: %d"), Manager->CompletedQuests.Num());
	UE_LOG(LogTemp, Warning, TEXT("Failed Quests: %d"), Manager->FailedQuests.Num());
}

void FQuestDebugger::ValidateQuestChain(const TArray<FQuestChainNode>& QuestChain)
{
	TArray<FQuestChainNode> ChainCopy = QuestChain;
	TSet<FName> Visited;

	for (const FQuestChainNode& Node : ChainCopy)
	{
		CheckForCircularDependencies(Node, ChainCopy, Visited);
	}

	UE_LOG(LogTemp, Warning, TEXT("Quest Chain Validation Complete - %d quests checked"), QuestChain.Num());
}

void FQuestDebugger::CheckForCircularDependencies(const FQuestChainNode& Node, const TArray<FQuestChainNode>& Chain, TSet<FName>& Visited)
{
	if (Visited.Contains(Node.QuestID))
	{
		UE_LOG(LogTemp, Error, TEXT("CIRCULAR DEPENDENCY DETECTED: %s"), *Node.QuestID.ToString());
		return;
	}

	Visited.Add(Node.QuestID);

	for (const FName& NextID : Node.NextQuestIDs)
	{
		for (const FQuestChainNode& NextNode : Chain)
		{
			if (NextNode.QuestID == NextID)
			{
				CheckForCircularDependencies(NextNode, Chain, Visited);
				break;
			}
		}
	}

	Visited.Remove(Node.QuestID);
}

#endif