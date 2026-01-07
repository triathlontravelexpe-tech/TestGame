// QuestManager.h - VERSION CORRIGÉE
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "../../../../Data/QuestDefinition.h"
#include "../../../../Data/QuestDatabaseAsset.h"
#include "QuestManager.generated.h"

class AAdventureCharacter;
class UQuestInstance;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnActiveQuestChanged, FName, ActiveQuestID);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class TESTGAME_API UQuestManager : public UActorComponent
{
	GENERATED_BODY()

public:
	UQuestManager();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Quest|Management")
	void InitializeWithDatabase(UQuestDatabaseAsset* InDatabase);

	// CORE QUEST MANAGEMENT
	UFUNCTION(BlueprintCallable, Category = "Quest|Management")
	bool StartQuest(FName QuestID);

	UFUNCTION(BlueprintCallable, Category = "Quest|Management")
	bool CompleteQuest(FName QuestID);

	UFUNCTION(BlueprintCallable, Category = "Quest|Management")
	bool FailQuest(FName QuestID);

	UFUNCTION(BlueprintCallable, Category = "Quest|Management")
	bool AbandonQuest(FName QuestID);

	UFUNCTION(BlueprintCallable, Category = "Quest|Management")
	bool PauseQuest(FName QuestID);

	UFUNCTION(BlueprintCallable, Category = "Quest|Management")
	bool ResumeQuest(FName QuestID);

	// OBJECTIVE MANAGEMENT
	UFUNCTION(BlueprintCallable, Category = "Quest|Objectives")
	void UpdateObjectiveProgress(FName QuestID, FName ObjectiveID, int32 ProgressDelta);

	UFUNCTION(BlueprintCallable, Category = "Quest|Objectives")
	void SetObjectiveProgress(FName QuestID, FName ObjectiveID, int32 NewProgress);

	// QUEST QUERIES
	UFUNCTION(BlueprintPure, Category = "Quest|Query")
	UQuestInstance* GetQuestInstance(FName QuestID) const;

	UFUNCTION(BlueprintPure, Category = "Quest|Query")
	EQuestStatus GetQuestStatus(FName QuestID) const;

	UFUNCTION(BlueprintPure, Category = "Quest|Query")
	bool IsQuestActive(FName QuestID) const;

	UFUNCTION(BlueprintPure, Category = "Quest|Query")
	bool IsQuestCompleted(FName QuestID) const;

	UFUNCTION(BlueprintPure, Category = "Quest|Query")
	TArray<UQuestInstance*> GetActiveQuests() const;

	UFUNCTION(BlueprintPure, Category = "Quest|Query")
	TArray<UQuestInstance*> GetQuestsByType(EQuestType QuestType) const;

	UFUNCTION(BlueprintPure, Category = "Quest|Query")
	TArray<UQuestInstance*> GetQuestsByPriority(EQuestPriority Priority) const;

	UFUNCTION(BlueprintCallable, Category = "Quest|Query")
	FName GetTrackedQuestID() const { return TrackedQuestID; }

	UFUNCTION(BlueprintCallable, Category = "Quest|Tracking")
	void SetTrackedQuest(FName QuestID);

	// ============= DATABASE REFERENCE =============
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Database")
	UQuestDatabaseAsset* QuestDatabase;

	// DATA ACCESS
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Quest|Data")
	TMap<FName, TObjectPtr<UQuestInstance>> ActiveQuests;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Quest|Data")
	TMap<FName, TObjectPtr<UQuestInstance>> CompletedQuests;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Quest|Data")
	TMap<FName, TObjectPtr<UQuestInstance>> FailedQuests;

	UPROPERTY(BlueprintAssignable, Category = "Quest|Events")
	FOnActiveQuestChanged OnActiveQuestChanged;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Settings")
	bool bAutoSaveProgress = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Settings")
	float AutoSaveInterval = 30.0f;

protected:
	UPROPERTY(BlueprintReadOnly, Category = "Quest|Tracking")
	FName TrackedQuestID = NAME_None;

	UPROPERTY(BlueprintReadOnly, Category = "Quest|Data")
	TObjectPtr<AAdventureCharacter> OwningCharacter;

private:
	float AutoSaveTimer = 0.0f;
	bool bNeedsSave = false;

	void AutoSaveQuestData();

	void SaveQuestProgress(FName QuestID);
	void LoadQuestProgress(FName QuestID);
};