// Fill out your copyright notice in the Description page of Project Settings.


#include "QuestDatabaseAsset.h"
#include "../../../../Data/QuestDefinition.h"

void UQuestDatabaseAsset::InitializeDatabase()
{
    QuestMap.Empty();

    // Ajouter toutes les quêtes principales
    for (UQuestDefinition* Quest : MainQuests)
    {
        if (Quest)
        {
            QuestMap.Add(Quest->QuestID, Quest);
        }
    }

    // Ajouter toutes les quêtes secondaires
    for (UQuestDefinition* Quest : SideQuests)
    {
        if (Quest)
        {
            QuestMap.Add(Quest->QuestID, Quest);
        }
    }

    // Ajouter toutes les quêtes d'événements
    for (UQuestDefinition* Quest : EventQuests)
    {
        if (Quest)
        {
            QuestMap.Add(Quest->QuestID, Quest);
        }
    }

    // Ajouter toutes les quêtes de primes
    for (UQuestDefinition* Quest : BountyQuests)
    {
        if (Quest)
        {
            QuestMap.Add(Quest->QuestID, Quest);
        }
    }

    // Ajouter toutes les quêtes récurrentes
    for (UQuestDefinition* Quest : RecurringQuests)
    {
        if (Quest)
        {
            QuestMap.Add(Quest->QuestID, Quest);
        }
    }

    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Green,
            FString::Printf(TEXT("Quest Database Initialized: %d quests loaded"), QuestMap.Num()));
    }
}

UQuestDefinition* UQuestDatabaseAsset::GetQuestByID(FName QuestID) const
{
    UQuestDefinition* const* QuestPtr = QuestMap.Find(QuestID);
    return QuestPtr ? *QuestPtr : nullptr;
}

TArray<UQuestDefinition*> UQuestDatabaseAsset::GetQuestsByType(EQuestType QuestType) const
{
    TArray<UQuestDefinition*> Result;

    for (const auto& Pair : QuestMap)
    {
        if (Pair.Value && Pair.Value->QuestType == QuestType)
        {
            Result.Add(Pair.Value);
        }
    }

    return Result;
}

TArray<UQuestDefinition*> UQuestDatabaseAsset::GetQuestsByPriority(EQuestPriority Priority) const
{
    TArray<UQuestDefinition*> Result;

    for (const auto& Pair : QuestMap)
    {
        if (Pair.Value && Pair.Value->Priority == Priority)
        {
            Result.Add(Pair.Value);
        }
    }

    return Result;
}

void UQuestDatabaseAsset::ValidateDatabase()
{
    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Yellow, TEXT("Validating Quest Database..."));
    }

    TSet<FName> SeenIDs;
    int32 ErrorCount = 0;

    // Vérifier les doublons et les références invalides
    for (const auto& Pair : QuestMap)
    {
        // Vérifier les ID dupliqués
        if (SeenIDs.Contains(Pair.Key))
        {
            if (GEngine)
            {
                GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Red,
                    FString::Printf(TEXT("ERROR: Duplicate Quest ID: %s"), *Pair.Key.ToString()));
            }
            ErrorCount++;
        }
        SeenIDs.Add(Pair.Key);

        // Vérifier les pointeurs null
        if (!Pair.Value)
        {
            if (GEngine)
            {
                GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Red,
                    FString::Printf(TEXT("ERROR: Null Quest reference for ID: %s"), *Pair.Key.ToString()));
            }
            ErrorCount++;
        }

        // Vérifier les objectifs
        if (Pair.Value && Pair.Value->Objectives.Num() == 0)
        {
            if (GEngine)
            {
                GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Yellow,
                    FString::Printf(TEXT("WARNING: Quest %s has no objectives"), *Pair.Key.ToString()));
            }
        }
    }

    if (GEngine)
    {
        if (ErrorCount == 0)
        {
            GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Green,
                TEXT("Quest Database validation: OK"));
        }
        else
        {
            GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Red,
                FString::Printf(TEXT("Quest Database validation: %d errors found"), ErrorCount));
        }
    }
}

#if WITH_EDITOR
void UQuestDatabaseAsset::RebuildDatabase()
{
    InitializeDatabase();
    ValidateDatabase();
}
#endif