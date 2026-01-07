// Fill out your copyright notice in the Description page of Project Settings.

#include "System/Quest/Component/QuestManager.h"
#include "Player/AdventureCharacter.h"
#include "../../../../Data/QuestDatabaseAsset.h"
#include "System/Quest/Core/QuestInstance.h"

UQuestManager::UQuestManager()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.1f;
}

void UQuestManager::BeginPlay()
{
	Super::BeginPlay();

	OwningCharacter = Cast<AAdventureCharacter>(GetOwner());
}

void UQuestManager::TickComponent(
	float DeltaTime,
	ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// Tick des quêtes actives
	for (auto& Pair : ActiveQuests)
	{
		if (Pair.Value)
		{
			Pair.Value->Tick(DeltaTime);
		}
	}

	// Auto-save
	if (bAutoSaveProgress)
	{
		AutoSaveTimer += DeltaTime;
		if (AutoSaveTimer >= AutoSaveInterval)
		{
			AutoSaveQuestData();
			AutoSaveTimer = 0.f;
		}
	}
}

void UQuestManager::InitializeWithDatabase(UQuestDatabaseAsset* InDatabase)
{
	if (!InDatabase)
	{
		UE_LOG(LogTemp, Error, TEXT("Quest Database is null!"));
		return;
	}

	QuestDatabase = InDatabase;
	QuestDatabase->InitializeDatabase();

	// Remplir le QuestDatabase du manager
	for (const auto& Pair : QuestDatabase->QuestMap)
	{
		if (Pair.Value)
		{
			// Ancienne façon: ActiveQuests.Add(Pair.Key, Pair.Value);
			// Nouvellement: Les quêtes sont référencées à la demande
		}
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Green,
			FString::Printf(TEXT("QuestManager initialized with %d quests"),
				QuestDatabase->GetTotalQuestCount()));
	}
}

bool UQuestManager::StartQuest(FName QuestID)
{
	if (!QuestDatabase)
	{
		UE_LOG(LogTemp, Error, TEXT("Quest Database not initialized!"));
		return false;
	}

	// Utiliser la database pour récupérer la quête
	UQuestDefinition* QuestDef = QuestDatabase->GetQuestByID(QuestID);
	if (!QuestDef)
	{
		UE_LOG(LogTemp, Warning, TEXT("Quest not found: %s"), *QuestID.ToString());
		return false;
	}

	// Vérifier si déjà active
	if (ActiveQuests.Contains(QuestID))
	{
		return false;
	}

	// Vérifier les prérequis
	for (const FName& LinkedQuest : QuestDef->LinkedQuests)
	{
		if (!CompletedQuests.Contains(LinkedQuest))
		{
			UE_LOG(LogTemp, Warning, TEXT("Quest prerequisites not met: %s"), *QuestID.ToString());
			return false;
		}
	}

	// Créer l'instance
	UQuestInstance* NewQuest = NewObject<UQuestInstance>(this);
	NewQuest->InitializeQuest(QuestDef);
	NewQuest->StartQuest();

	ActiveQuests.Add(QuestID, NewQuest);
	bNeedsSave = true;

	return true;
}

bool UQuestManager::CompleteQuest(FName QuestID)
{
	TObjectPtr<UQuestInstance>* QuestPtr = ActiveQuests.Find(QuestID);
	if (!QuestPtr || !QuestPtr->Get())
	{
		return false;
	}

	UQuestInstance* Quest = QuestPtr->Get();
	Quest->CompleteQuest();

	// TODO : Récompenses
	if (OwningCharacter && Quest->QuestDefinition)
	{
	}

	ActiveQuests.Remove(QuestID);
	CompletedQuests.Add(QuestID, Quest);
	bNeedsSave = true;

	return true;
}

bool UQuestManager::FailQuest(FName QuestID)
{
	TObjectPtr<UQuestInstance>* QuestPtr = ActiveQuests.Find(QuestID);
	if (!QuestPtr || !QuestPtr->Get())
	{
		return false;
	}

	QuestPtr->Get()->FailQuest();
	ActiveQuests.Remove(QuestID);
	FailedQuests.Add(QuestID, QuestPtr->Get());
	bNeedsSave = true;

	return true;
}

bool UQuestManager::AbandonQuest(FName QuestID)
{
	TObjectPtr<UQuestInstance>* QuestPtr = ActiveQuests.Find(QuestID);
	if (!QuestPtr || !QuestPtr->Get())
	{
		return false;
	}

	QuestPtr->Get()->AbandonQuest();
	ActiveQuests.Remove(QuestID);
	bNeedsSave = true;

	return true;
}

bool UQuestManager::PauseQuest(FName QuestID)
{
	TObjectPtr<UQuestInstance>* QuestPtr = ActiveQuests.Find(QuestID);
	if (!QuestPtr || !QuestPtr->Get())
	{
		return false;
	}

	QuestPtr->Get()->PauseQuest();
	return true;
}

bool UQuestManager::ResumeQuest(FName QuestID)
{
	TObjectPtr<UQuestInstance>* QuestPtr = ActiveQuests.Find(QuestID);
	if (!QuestPtr || !QuestPtr->Get())
	{
		return false;
	}

	QuestPtr->Get()->ResumeQuest();
	return true;
}

void UQuestManager::UpdateObjectiveProgress(
	FName QuestID,
	FName ObjectiveID,
	int32 ProgressDelta)
{
	TObjectPtr<UQuestInstance>* QuestPtr = ActiveQuests.Find(QuestID);
	if (QuestPtr && QuestPtr->Get())
	{
		QuestPtr->Get()->UpdateObjectiveProgress(ObjectiveID, ProgressDelta);
		bNeedsSave = true;
	}
}

void UQuestManager::SetObjectiveProgress(
	FName QuestID,
	FName ObjectiveID,
	int32 NewProgress)
{
	TObjectPtr<UQuestInstance>* QuestPtr = ActiveQuests.Find(QuestID);
	if (QuestPtr && QuestPtr->Get())
	{
		QuestPtr->Get()->SetObjectiveProgress(ObjectiveID, NewProgress);
		bNeedsSave = true;
	}
}

UQuestInstance* UQuestManager::GetQuestInstance(FName QuestID) const
{
	const TObjectPtr<UQuestInstance>* QuestPtr = ActiveQuests.Find(QuestID);
	return QuestPtr ? QuestPtr->Get() : nullptr;
}

EQuestStatus UQuestManager::GetQuestStatus(FName QuestID) const
{
	if (const TObjectPtr<UQuestInstance>* QuestPtr = ActiveQuests.Find(QuestID))
	{
		if (QuestPtr->Get())
		{
			return QuestPtr->Get()->CurrentStatus;
		}
	}

	if (CompletedQuests.Contains(QuestID))
	{
		return EQuestStatus::Completed;
	}
	if (FailedQuests.Contains(QuestID))
	{
		return EQuestStatus::Failed;
	}

	return EQuestStatus::NotStarted;
}

bool UQuestManager::IsQuestActive(FName QuestID) const
{
	const TObjectPtr<UQuestInstance>* QuestPtr = ActiveQuests.Find(QuestID);
	return QuestPtr && QuestPtr->Get() && QuestPtr->Get()->IsQuestActive();
}

bool UQuestManager::IsQuestCompleted(FName QuestID) const
{
	return CompletedQuests.Contains(QuestID);
}

TArray<UQuestInstance*> UQuestManager::GetActiveQuests() const
{
	TArray<UQuestInstance*> Result;

	for (const auto& Pair : ActiveQuests)
	{
		if (Pair.Value)
		{
			Result.Add(Pair.Value);
		}
	}

	return Result;
}

TArray<UQuestInstance*> UQuestManager::GetQuestsByType(EQuestType QuestType) const
{
	TArray<UQuestInstance*> Result;

	for (const auto& Pair : ActiveQuests)
	{
		if (Pair.Value &&
			Pair.Value->QuestDefinition &&
			Pair.Value->QuestDefinition->QuestType == QuestType)
		{
			Result.Add(Pair.Value);
		}
	}

	return Result;
}

TArray<UQuestInstance*> UQuestManager::GetQuestsByPriority(EQuestPriority Priority) const
{
	TArray<UQuestInstance*> Result;

	for (const auto& Pair : ActiveQuests)
	{
		if (Pair.Value &&
			Pair.Value->QuestDefinition &&
			Pair.Value->QuestDefinition->Priority == Priority)
		{
			Result.Add(Pair.Value);
		}
	}

	Result.Sort([](const UQuestInstance& A, const UQuestInstance& B)
		{
			return A.GetProgressPercent() > B.GetProgressPercent();
		});

	return Result;
}

void UQuestManager::SetTrackedQuest(FName QuestID)
{
	if (!ActiveQuests.Contains(QuestID))
	{
		return;
	}

	TrackedQuestID = QuestID;
	OnActiveQuestChanged.Broadcast(QuestID);
}

void UQuestManager::AutoSaveQuestData()
{
	if (!bNeedsSave)
	{
		return;
	}

	for (const auto& Pair : ActiveQuests)
	{
		SaveQuestProgress(Pair.Key);
	}

	bNeedsSave = false;
}

void UQuestManager::SaveQuestProgress(FName QuestID)
{
	// TODO : Implémentation sauvegarde
}

void UQuestManager::LoadQuestProgress(FName QuestID)
{
	// TODO : Implémentation chargement
}
