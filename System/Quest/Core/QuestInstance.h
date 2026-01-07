#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "../../../../Data/QuestDefinition.h"
#include "../../../../Data/QuestObjective.h"
#include "QuestInstance.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnQuestStatusChanged, FName, QuestID, EQuestStatus, NewStatus);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnObjectiveUpdated, FName, ObjectiveID, const FObjectiveProgress&, Progress);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnQuestCompleted, FName, QuestID);

UCLASS(BlueprintType, Blueprintable)
class TESTGAME_API UQuestInstance : public UObject
{
	GENERATED_BODY()

public:
	UQuestInstance();

	UPROPERTY(BlueprintReadOnly, Category = "Quest")
	TObjectPtr<UQuestDefinition> QuestDefinition;

	UPROPERTY(BlueprintReadOnly, Category = "Quest")
	EQuestStatus CurrentStatus = EQuestStatus::NotStarted;

	UPROPERTY(BlueprintReadOnly, Category = "Quest")
	float ElapsedTime = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Quest")
	TMap<FName, FObjectiveProgress> ObjectiveProgress;

	UPROPERTY(BlueprintAssignable, Category = "Quest|Events")
	FOnQuestStatusChanged OnQuestStatusChanged;

	UPROPERTY(BlueprintAssignable, Category = "Quest|Events")
	FOnObjectiveUpdated OnObjectiveUpdated;

	UPROPERTY(BlueprintAssignable, Category = "Quest|Events")
	FOnQuestCompleted OnQuestCompleted;

	void InitializeQuest(UQuestDefinition* InDefinition);
	void StartQuest();
	void CompleteQuest();
	void FailQuest();
	void AbandonQuest();
	void PauseQuest();
	void ResumeQuest();

	void UpdateObjectiveProgress(FName ObjectiveID, int32 ProgressDelta);
	void SetObjectiveProgress(FName ObjectiveID, int32 NewProgress);

	UFUNCTION(BlueprintPure, Category = "Quest")
	float GetProgressPercent() const;

	UFUNCTION(BlueprintPure, Category = "Quest")
	bool IsQuestCompleted() const { return CurrentStatus == EQuestStatus::Completed; }

	UFUNCTION(BlueprintPure, Category = "Quest")
	bool IsQuestActive() const { return CurrentStatus == EQuestStatus::Active; }

	UFUNCTION(BlueprintPure, Category = "Quest")
	bool HasOptionalObjectives() const;

	UFUNCTION(BlueprintPure, Category = "Quest")
	bool AreAllMandatoryObjectivesComplete() const;

	UFUNCTION(BlueprintPure, Category = "Quest")
	bool IsTimeExpired() const;

	UFUNCTION(BlueprintPure, Category = "Quest")
	float GetTimeRemaining() const;

	UFUNCTION(BlueprintCallable, Category = "Quest")
	void Tick(float DeltaTime);

private:
	void CheckQuestCompletion();
};