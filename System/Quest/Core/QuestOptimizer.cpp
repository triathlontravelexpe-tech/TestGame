// QuestOptimizer.cpp - VERSION CORRIGÉE
#include "System/Quest/Core/QuestOptimizer.h"
#include "System/Quest/Core/QuestInstance.h"
#include "System/Quest/Component/QuestManager.h"

UQuestOptimizer* UQuestOptimizer::OptimzerInstance = nullptr;

FQuestCache::FQuestCache()
{
}

void FQuestCache::CacheQuestDefinition(UQuestDefinition* QuestDef)
{
	if (QuestDef)
	{
		CachedDefinitions.Add(QuestDef->QuestID, QuestDef);
	}
}

UQuestDefinition* FQuestCache::GetCachedDefinition(FName QuestID) const
{
	UQuestDefinition* const* DefPtr = CachedDefinitions.Find(QuestID);
	return DefPtr ? *DefPtr : nullptr;
}

void FQuestCache::ClearCache()
{
	CachedDefinitions.Empty();
}

FQuestInstancePool::FQuestInstancePool(int32 InitialPoolSize)
	: MaxPoolSize(InitialPoolSize)
{
	for (int32 i = 0; i < InitialPoolSize; ++i)
	{
		UQuestInstance* NewInstance = NewObject<UQuestInstance>();
		PooledInstances.Add(NewInstance);
		CurrentPoolSize++;
	}
}

FQuestInstancePool::~FQuestInstancePool()
{
	for (auto& Instance : PooledInstances)
	{
		if (Instance)
		{
			Instance->MarkAsGarbage();
		}
	}
	PooledInstances.Empty();
	ActiveInstances.Empty();
}

UQuestInstance* FQuestInstancePool::AcquireInstance()
{
	if (PooledInstances.Num() > 0)
	{
		UQuestInstance* Instance = PooledInstances.Pop();
		ActiveInstances.Add(Instance);
		return Instance;
	}

	UQuestInstance* NewInstance = NewObject<UQuestInstance>();
	ActiveInstances.Add(NewInstance);
	CurrentPoolSize++;
	return NewInstance;
}

void FQuestInstancePool::ReleaseInstance(UQuestInstance* Instance)
{
	if (!Instance) return;

	ActiveInstances.Remove(Instance);
	if (CurrentPoolSize < MaxPoolSize)
	{
		PooledInstances.Add(Instance);
	}
	else
	{
		Instance->MarkAsGarbage();
	}
}

UQuestOptimizer::UQuestOptimizer()
	: InstancePool(nullptr)
{
	InstancePool = new FQuestInstancePool(32);
}

UQuestOptimizer* UQuestOptimizer::Get()
{
	if (!OptimzerInstance)
	{
		OptimzerInstance = NewObject<UQuestOptimizer>();
		OptimzerInstance->AddToRoot();
	}
	return OptimzerInstance;
}

void UQuestOptimizer::WarmupCache(const TArray<UQuestDefinition*>& QuestDefinitions)
{
	UQuestOptimizer* Optimizer = Get();
	for (UQuestDefinition* QuestDef : QuestDefinitions)
	{
		Optimizer->QuestCache.CacheQuestDefinition(QuestDef);
	}
}

void UQuestOptimizer::ClearCache()
{
	if (OptimzerInstance)
	{
		OptimzerInstance->QuestCache.ClearCache();
	}
}

int32 UQuestOptimizer::GetCacheSize()
{
	UQuestOptimizer* Optimizer = Get();
	return Optimizer->QuestCache.GetCacheSize();
}

void UQuestOptimizer::OptimizeQuestManager(UQuestManager* Manager)
{
	if (!Manager) return;

	//FIX: QuestDatabase est maintenant un UQuestDatabaseAsset*, pas un TMap!
	if (!Manager->QuestDatabase)
	{
		return;
	}

	TArray<UQuestDefinition*> Defs;

	// Collecter toutes les définitions de la database
	Defs.Append(Manager->QuestDatabase->MainQuests);
	Defs.Append(Manager->QuestDatabase->SideQuests);
	Defs.Append(Manager->QuestDatabase->EventQuests);
	Defs.Append(Manager->QuestDatabase->BountyQuests);
	Defs.Append(Manager->QuestDatabase->RecurringQuests);

	WarmupCache(Defs);

	Manager->PrimaryComponentTick.TickInterval = 0.1f;
}

UQuestInstance* UQuestOptimizer::CreatePooledQuestInstance()
{
	return Get()->InstancePool->AcquireInstance();
}

void UQuestOptimizer::ReturnPooledQuestInstance(UQuestInstance* InInstance)
{
	if (Get()->InstancePool && InInstance)
	{
		Get()->InstancePool->ReleaseInstance(InInstance);
	}
}