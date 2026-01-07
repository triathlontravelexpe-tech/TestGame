// QuestNPC.cpp - VERSION AMÉLIORÉE (OPTIONNEL)
#include "System/Quest/Player/QuestNPC.h"
#include "System/Quest/Component/QuestManager.h"
#include "Player/AdventureCharacter.h"

AQuestNPC::AQuestNPC()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AQuestNPC::BeginPlay()
{
	Super::BeginPlay();
}

void AQuestNPC::Interact_Implementation(AAdventureCharacter* Character)
{
	if (!Character || QuestIDs.Num() == 0)
	{
		return;
	}

	// VERSION AMÉLIORÉE: Vérifier toutes les quêtes et proposer la première disponible
	for (const FName& QuestID : QuestIDs)
	{
		if (!Character->QuestManager)
		{
			continue;
		}

		// Vérifier si la quête est déjà active ou complétée
		bool bIsAlreadyActive = Character->QuestManager->IsQuestActive(QuestID);
		bool bIsCompleted = Character->QuestManager->IsQuestCompleted(QuestID);

		// Si déjà complétée, proposer une autre récompense (future)
		if (bIsCompleted)
		{
			if (GEngine)
			{
				GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Yellow,
					FString::Printf(TEXT("%s: You already completed this quest!"), *NPCName.ToString()));
			}
			continue;
		}

		// Si déjà active, ne pas la reproposer
		if (bIsAlreadyActive)
		{
			if (GEngine)
			{
				GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Yellow,
					FString::Printf(TEXT("%s: You're already on this quest!"), *NPCName.ToString()));
			}
			continue;
		}

		// Sinon, offrir la quête
		OfferQuest(Character, QuestID);
		return;  // Arrêter après avoir proposé UNE quête
	}

	// Si toutes les quêtes sont complétées ou actives
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Yellow,
			FString::Printf(TEXT("%s: I have nothing more for you."), *NPCName.ToString()));
	}
}

bool AQuestNPC::CanInteract_Implementation(AAdventureCharacter* Character) const
{
	return Character != nullptr && QuestIDs.Num() > 0;
}

FText AQuestNPC::GetInteractionPrompt_Implementation() const
{
	return FText::FromString(FString::Printf(TEXT("Talk to %s"), *NPCName.ToString()));
}

void AQuestNPC::OfferQuest(AAdventureCharacter* Character, FName QuestID)
{
	if (!Character)
	{
		return;
	}

	if (UQuestManager* QuestManager = Character->QuestManager)
	{
		if (QuestManager->StartQuest(QuestID))
		{
			if (GEngine)
			{
				GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Green,
					FString::Printf(TEXT("%s: Quest accepted!"), *NPCName.ToString()));
			}
		}
		else
		{
			if (GEngine)
			{
				GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Orange,
					FString::Printf(TEXT("%s: You can't accept this quest right now."), *NPCName.ToString()));
			}
		}
	}
}

void AQuestNPC::CompleteQuestDialogue(AAdventureCharacter* Character, FName QuestID)
{
	if (!Character)
	{
		return;
	}

	if (UQuestManager* QuestManager = Character->QuestManager)
	{
		if (QuestManager->CompleteQuest(QuestID))
		{
			if (GEngine)
			{
				GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Green,
					FString::Printf(TEXT("%s: Quest completed! Well done!"), *NPCName.ToString()));
			}
		}
	}
}

bool AQuestNPC::HasCompletedQuest(AAdventureCharacter* Character, FName QuestID) const
{
	if (!Character)
	{
		return false;
	}

	if (UQuestManager* QuestManager = Character->QuestManager)
	{
		return QuestManager->IsQuestCompleted(QuestID);
	}

	return false;
}