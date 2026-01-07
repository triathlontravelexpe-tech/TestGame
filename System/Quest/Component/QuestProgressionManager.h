#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "../../../../Data/QuestDefinition.h"
#include "QuestProgressionManager.generated.h"

class UQuestManager;

USTRUCT(BlueprintType)
struct FQuestChainNode
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName QuestID;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FName> NextQuestIDs;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FName> PrerequisiteQuestIDs;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bIsMainlineQuest = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ChainIndex = -1;
};

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class TESTGAME_API UQuestProgressionManager : public UActorComponent
{
	GENERATED_BODY()

public:
	UQuestProgressionManager();

	virtual void BeginPlay() override;

	// Chaînes de quêtes
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Progression")
	TMap<FName, FQuestChainNode> QuestChain;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Progression")
	TArray<FName> MainlineQuestChain;

	UFUNCTION(BlueprintCallable, Category = "Quest|Progression")
	TArray<FName> GetAvailableQuests() const;

	UFUNCTION(BlueprintCallable, Category = "Quest|Progression")
	TArray<FName> GetNextQuests(FName QuestID) const;

	UFUNCTION(BlueprintCallable, Category = "Quest|Progression")
	bool ArePrerequisitesMet(FName QuestID) const;

	UFUNCTION(BlueprintCallable, Category = "Quest|Progression")
	float GetProgressionCompletion() const;

	UFUNCTION(BlueprintCallable, Category = "Quest|Progression")
	int32 GetMainlineProgress() const;

	UFUNCTION(BlueprintCallable, Category = "Quest|Progression")
	int32 GetTotalMainlineQuests() const { return MainlineQuestChain.Num(); }

	UFUNCTION(BlueprintCallable, Category = "Quest|Progression")
	void RegisterQuestChain(const FQuestChainNode& ChainNode);

protected:
	UPROPERTY()
	UQuestManager* CachedQuestManager;
};