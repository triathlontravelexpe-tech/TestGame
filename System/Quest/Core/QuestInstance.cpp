// Fill out your copyright notice in the Description page of Project Settings.


#include "System/Quest/Core/QuestInstance.h"
#include "../../../../Data/QuestDefinition.h"

UQuestInstance::UQuestInstance()
{
}

void UQuestInstance::InitializeQuest(UQuestDefinition* InDefinition)
{
	if (!InDefinition) return;

	QuestDefinition = InDefinition;
	CurrentStatus = EQuestStatus::NotStarted;
	ElapsedTime = 0.0f;

	ObjectiveProgress.Empty();
	for (UQuestObjective* Objective : InDefinition->Objectives)
	{
		if (Objective)
		{
			FObjectiveProgress Progress;
			Progress.TargetProgress = Objective->TargetProgress;
			Progress.bIsOptional = Objective->bIsOptional;
			Progress.Status = EObjectiveStatus::NotStarted;
			ObjectiveProgress.Add(Objective->ObjectiveID, Progress);
		}
	}
}

void UQuestInstance::StartQuest()
{
	if (CurrentStatus != EQuestStatus::NotStarted) return;

	CurrentStatus = EQuestStatus::Active;
	ElapsedTime = 0.0f;

	for (auto& Pair : ObjectiveProgress)
	{
		Pair.Value.Status = EObjectiveStatus::InProgress;
		Pair.Value.CurrentProgress = 0;
	}

	OnQuestStatusChanged.Broadcast(QuestDefinition->QuestID, EQuestStatus::Active);
}

void UQuestInstance::CompleteQuest()
{
	if (CurrentStatus == EQuestStatus::Completed) return;

	CurrentStatus = EQuestStatus::Completed;
	OnQuestStatusChanged.Broadcast(QuestDefinition->QuestID, EQuestStatus::Completed);
	OnQuestCompleted.Broadcast(QuestDefinition->QuestID);
}

void UQuestInstance::FailQuest()
{
	if (CurrentStatus == EQuestStatus::Failed || !QuestDefinition->bCanFail) return;

	CurrentStatus = EQuestStatus::Failed;
	OnQuestStatusChanged.Broadcast(QuestDefinition->QuestID, EQuestStatus::Failed);
}

void UQuestInstance::AbandonQuest()
{
	if (CurrentStatus == EQuestStatus::Abandoned || !QuestDefinition->bCanBeAbandoned) return;

	CurrentStatus = EQuestStatus::Abandoned;
	OnQuestStatusChanged.Broadcast(QuestDefinition->QuestID, EQuestStatus::Abandoned);
}

void UQuestInstance::PauseQuest()
{
	if (CurrentStatus != EQuestStatus::Active) return;

	CurrentStatus = EQuestStatus::Paused;
	OnQuestStatusChanged.Broadcast(QuestDefinition->QuestID, EQuestStatus::Paused);
}

void UQuestInstance::ResumeQuest()
{
	if (CurrentStatus != EQuestStatus::Paused) return;

	CurrentStatus = EQuestStatus::Active;
	OnQuestStatusChanged.Broadcast(QuestDefinition->QuestID, EQuestStatus::Active);
}

void UQuestInstance::UpdateObjectiveProgress(FName ObjectiveID, int32 ProgressDelta)
{
	if (FObjectiveProgress* Progress = ObjectiveProgress.Find(ObjectiveID))
	{
		Progress->CurrentProgress = FMath::Min(Progress->CurrentProgress + ProgressDelta, Progress->TargetProgress);
		Progress->Status = Progress->IsCompleted() ? EObjectiveStatus::Completed : EObjectiveStatus::InProgress;

		OnObjectiveUpdated.Broadcast(ObjectiveID, *Progress);
		CheckQuestCompletion();
	}
}

void UQuestInstance::SetObjectiveProgress(FName ObjectiveID, int32 NewProgress)
{
	if (FObjectiveProgress* Progress = ObjectiveProgress.Find(ObjectiveID))
	{
		Progress->CurrentProgress = FMath::Min(NewProgress, Progress->TargetProgress);
		Progress->Status = Progress->IsCompleted() ? EObjectiveStatus::Completed : EObjectiveStatus::InProgress;

		OnObjectiveUpdated.Broadcast(ObjectiveID, *Progress);
		CheckQuestCompletion();
	}
}

float UQuestInstance::GetProgressPercent() const
{
	if (ObjectiveProgress.Num() == 0) return 0.0f;

	int32 CompletedCount = 0;
	int32 MandatoryCount = 0;

	for (const auto& Pair : ObjectiveProgress)
	{
		if (!Pair.Value.bIsOptional)
		{
			MandatoryCount++;
			if (Pair.Value.IsCompleted())
			{
				CompletedCount++;
			}
		}
	}

	return MandatoryCount > 0 ? (float)CompletedCount / MandatoryCount : 0.0f;
}

bool UQuestInstance::HasOptionalObjectives() const
{
	for (const auto& Pair : ObjectiveProgress)
	{
		if (Pair.Value.bIsOptional) return true;
	}
	return false;
}

bool UQuestInstance::AreAllMandatoryObjectivesComplete() const
{
	for (const auto& Pair : ObjectiveProgress)
	{
		if (!Pair.Value.bIsOptional && !Pair.Value.IsCompleted())
		{
			return false;
		}
	}
	return true;
}

bool UQuestInstance::IsTimeExpired() const
{
	return QuestDefinition && QuestDefinition->TimeLimit > 0.0f && ElapsedTime >= QuestDefinition->TimeLimit;
}

float UQuestInstance::GetTimeRemaining() const
{
	if (!QuestDefinition || QuestDefinition->TimeLimit <= 0.0f) return -1.0f;
	return FMath::Max(0.0f, QuestDefinition->TimeLimit - ElapsedTime);
}

void UQuestInstance::Tick(float DeltaTime)
{
	if (CurrentStatus != EQuestStatus::Active) return;

	ElapsedTime += DeltaTime;

	if (IsTimeExpired())
	{
		FailQuest();
	}
}

void UQuestInstance::CheckQuestCompletion()
{
	if (!AreAllMandatoryObjectivesComplete()) return;

	CompleteQuest();
}