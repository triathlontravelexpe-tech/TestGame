#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "../../../../Data/QuestDefinition.h"
#include "QuestOptimizer.generated.h"

class UQuestInstance;
class UQuestManager;

/**
 * Cache system pour éviter les lookups répétés
 */
class FQuestCache
{
public:
	FQuestCache();

	void CacheQuestDefinition(UQuestDefinition* QuestDef);
	UQuestDefinition* GetCachedDefinition(FName QuestID) const;
	void ClearCache();

	int32 GetCacheSize() const { return CachedDefinitions.Num(); }

private:
	TMap<FName, UQuestDefinition*> CachedDefinitions;
};

/**
 * Object Pool pour les instances de quêtes
 */
class FQuestInstancePool
{
public:
	FQuestInstancePool(int32 InitialPoolSize = 32);
	~FQuestInstancePool();

	UQuestInstance* AcquireInstance();
	void ReleaseInstance(UQuestInstance* Instance);

	int32 GetPoolSize() const { return PooledInstances.Num(); }
	int32 GetActiveInstances() const { return ActiveInstances.Num(); }

private:
	TArray<UQuestInstance*> PooledInstances;
	TArray<UQuestInstance*> ActiveInstances;
	int32 CurrentPoolSize = 0;
	const int32 MaxPoolSize;
};

UCLASS()
class TESTGAME_API UQuestOptimizer : public UObject
{
	GENERATED_BODY()

public:
	UQuestOptimizer();

	static UQuestOptimizer* Get();

	UFUNCTION(BlueprintCallable, Category = "Quest|Optimization")
	static void WarmupCache(const TArray<UQuestDefinition*>& QuestDefinitions);

	UFUNCTION(BlueprintCallable, Category = "Quest|Optimization")
	static void ClearCache();

	UFUNCTION(BlueprintPure, Category = "Quest|Optimization")
	static int32 GetCacheSize();

	UFUNCTION(BlueprintCallable, Category = "Quest|Optimization")
	static void OptimizeQuestManager(UQuestManager* Manager);

	// Pool management
	static UQuestInstance* CreatePooledQuestInstance();
	static void ReturnPooledQuestInstance(UQuestInstance* InInstance);

private:
	FQuestCache QuestCache;
	FQuestInstancePool* InstancePool;

	static UQuestOptimizer* OptimzerInstance;
};