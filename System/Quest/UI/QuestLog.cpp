// Fill out your copyright notice in the Description page of Project Settings.


#include "System/Quest/UI/QuestLog.h"
#include "System/Quest/Component/QuestManager.h"
#include "System/Quest/Core/QuestInstance.h"
#include "Components/ScrollBox.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/ProgressBar.h"
#include "Components/VerticalBox.h"
#include "Components/Border.h"
#include "Player/AdventureCharacter.h"

void UWB_QuestLog::NativeConstruct()
{
	Super::NativeConstruct();

	// Récupérer le Quest Manager
	if (APlayerController* PC = GetOwningPlayer())
	{
		if (AAdventureCharacter* Character = Cast<AAdventureCharacter>(PC->GetPawn()))
		{
			CachedQuestManager = Character->QuestManager;
		}
	}

	// Connecter les événements des boutons
	if (BTN_TrackQuest)
	{
		BTN_TrackQuest->OnClicked.AddDynamic(this, &UWB_QuestLog::OnTrackQuestClicked);
	}

	if (BTN_AbandonQuest)
	{
		BTN_AbandonQuest->OnClicked.AddDynamic(this, &UWB_QuestLog::OnAbandonQuestClicked);
	}

	UpdateQuestLog();
}

void UWB_QuestLog::UpdateQuestLog()
{
	if (!CachedQuestManager || !SB_QuestList)
	{
		return;
	}

	// Vider la liste
	SB_QuestList->ClearChildren();

	// Ajouter les quêtes actives
	TArray<UQuestInstance*> ActiveQuests = CachedQuestManager->GetActiveQuests();

	for (UQuestInstance* Quest : ActiveQuests)
	{
		if (!Quest || !Quest->QuestDefinition)
		{
			continue;
		}

		// Créer une entry
		if (QuestLogEntryClass)
		{
			UWB_QuestLogEntry* Entry = CreateWidget<UWB_QuestLogEntry>(GetWorld(), QuestLogEntryClass);
			if (Entry)
			{
				Entry->SetQuestData(Quest->QuestDefinition->QuestID, Quest->QuestDefinition);
				Entry->UpdateVisualState(Quest->CurrentStatus);
				Entry->OnEntryClicked.AddDynamic(this, &UWB_QuestLog::OnQuestEntryClicked);

				SB_QuestList->AddChild(Entry);
			}
		}
	}
}

void UWB_QuestLog::SelectQuest(FName QuestID)
{
	SelectedQuestID = QuestID;

	if (!CachedQuestManager)
	{
		return;
	}

	UQuestInstance* Quest = CachedQuestManager->GetQuestInstance(QuestID);
	if (!Quest || !Quest->QuestDefinition)
	{
		return;
	}

	UQuestDefinition* QuestDef = Quest->QuestDefinition;

	// ============= METTRE À JOUR LE TITRE =============
	if (TXT_QuestTitle)
	{
		TXT_QuestTitle->SetText(QuestDef->QuestTitle);
	}

	// ============= METTRE À JOUR LA DESCRIPTION =============
	if (TXT_QuestDescription)
	{
		TXT_QuestDescription->SetText(QuestDef->QuestDescription);
	}

	// ============= METTRE À JOUR LA BARRE DE PROGRESSION =============
	if (PB_QuestProgress)
	{
		PB_QuestProgress->SetPercent(Quest->GetProgressPercent());
	}

	// ============= AFFICHER LES OBJECTIFS =============
	if (VB_ObjectivesList)
	{
		VB_ObjectivesList->ClearChildren();

		for (const auto& Pair : Quest->ObjectiveProgress)
		{
			// Créer le texte de l'objectif
			FString ObjectiveText = FString::Printf(
				TEXT("✦ %s: %d/%d"),
				*Pair.Key.ToString(),
				Pair.Value.CurrentProgress,
				Pair.Value.TargetProgress
			);

			if (Pair.Value.bIsOptional)
			{
				ObjectiveText = TEXT("") + ObjectiveText;  // Marquer les optionnels
			}

			UTextBlock* ObjectiveLabel = NewObject<UTextBlock>(this);
			ObjectiveLabel->SetText(FText::FromString(ObjectiveText));

			// Styling
			FSlateFontInfo FontInfo = ObjectiveLabel->GetFont();
			FontInfo.Size = 14;
			ObjectiveLabel->SetFont(FontInfo);

			// Couleur selon le statut
			FSlateColor TextColor;
			if (Pair.Value.IsCompleted())
			{
				TextColor = FSlateColor(FLinearColor(0.2f, 0.9f, 0.2f, 1.0f));  // Vert
			}
			else
			{
				TextColor = FSlateColor(FLinearColor(0.8f, 0.7f, 0.5f, 1.0f));  // Cream
			}
			ObjectiveLabel->SetColorAndOpacity(TextColor);

			VB_ObjectivesList->AddChild(ObjectiveLabel);
		}
	}

	// ============= AFFICHER LES RÉCOMPENSES =============
	UpdateRewardsDisplay(QuestDef);
}

void UWB_QuestLog::UpdateRewardsDisplay(UQuestDefinition* QuestDef)
{
	if (!TXT_RewardsText || !QuestDef)
	{
		return;
	}

	FString RewardsText = FString::Printf(
		TEXT("XP: %d\nGold: %d"),
		QuestDef->Rewards.ExperienceReward,
		QuestDef->Rewards.GoldReward
	);

	if (QuestDef->Rewards.ItemRewards.Num() > 0)
	{
		RewardsText += TEXT("\nItems: ");
		for (const FName& ItemID : QuestDef->Rewards.ItemRewards)
		{
			RewardsText += ItemID.ToString() + TEXT(", ");
		}
	}

	TXT_RewardsText->SetText(FText::FromString(RewardsText));
}

void UWB_QuestLog::FilterByType(EQuestType QuestType)
{
	if (!CachedQuestManager)
	{
		return;
	}

	TArray<UQuestInstance*> QuestsByType = CachedQuestManager->GetQuestsByType(QuestType);
	// TODO: Mettre à jour l'UI avec les quêtes filtrées
}

void UWB_QuestLog::FilterByStatus(EQuestStatus Status)
{
	// TODO: Implémenter le filtrage par statut
}

void UWB_QuestLog::OnTrackQuestClicked()
{
	if (CachedQuestManager && SelectedQuestID != NAME_None)
	{
		CachedQuestManager->SetTrackedQuest(SelectedQuestID);
	}
}

void UWB_QuestLog::OnAbandonQuestClicked()
{
	if (CachedQuestManager && SelectedQuestID != NAME_None)
	{
		CachedQuestManager->AbandonQuest(SelectedQuestID);
		UpdateQuestLog();
		SelectedQuestID = NAME_None;
	}
}

void UWB_QuestLog::OnQuestEntryClicked(FName QuestID)
{
	SelectQuest(QuestID);
}


void UWB_QuestLogEntry::NativeConstruct()
{
	Super::NativeConstruct();

	if (BTN_Entry)
	{
		BTN_Entry->OnClicked.AddDynamic(this, &UWB_QuestLogEntry::OnButtonClicked);
	}
}

void UWB_QuestLogEntry::SetQuestData(FName InQuestID, UQuestDefinition* QuestDef)
{
	AssignedQuestID = InQuestID;

	if (!QuestDef)
	{
		return;
	}

	if (TXT_QuestTitle)
	{
		TXT_QuestTitle->SetText(QuestDef->QuestTitle);
	}

	if (TXT_QuestType)
	{
		FString TypeString;
		switch (QuestDef->QuestType)
		{
		case EQuestType::MainQuest:
			TypeString = TEXT("Main Quest");
			break;
		case EQuestType::SideQuest:
			TypeString = TEXT("Side Quest");
			break;
		case EQuestType::EventQuest:
			TypeString = TEXT("Event Quest");
			break;
		case EQuestType::BountyQuest:
			TypeString = TEXT("Bounty");
			break;
		case EQuestType::TimedQuest:
			TypeString = TEXT("Timed Quest");
			break;
		case EQuestType::RecurringQuest:
			TypeString = TEXT("Daily Quest");
			break;
		default:
			TypeString = TEXT("Unknown");
		}
		TXT_QuestType->SetText(FText::FromString(TypeString));
	}

	ApplyQuestTypeColor(QuestDef->QuestType);
}

void UWB_QuestLogEntry::ApplyQuestTypeColor(EQuestType QuestType)
{
	if (!BorderBackground)
	{
		return;
	}

	FLinearColor BorderColor;

	switch (QuestType)
	{
	case EQuestType::MainQuest:
		BorderColor = FLinearColor(1.0f, 0.7f, 0.0f, 1.0f);  // Or brillant
		break;

	case EQuestType::SideQuest:
		BorderColor = FLinearColor(0.2f, 0.5f, 0.9f, 1.0f);  // Bleu clair
		break;

	case EQuestType::EventQuest:
		BorderColor = FLinearColor(0.8f, 0.3f, 0.8f, 1.0f);  // Violet
		break;

	case EQuestType::BountyQuest:
		BorderColor = FLinearColor(1.0f, 0.8f, 0.0f, 1.0f);  // Jaune brillant
		break;

	case EQuestType::TimedQuest:
		BorderColor = FLinearColor(1.0f, 0.5f, 0.2f, 1.0f);  // Orange vif
		break;

	case EQuestType::RecurringQuest:
		BorderColor = FLinearColor(0.3f, 0.8f, 0.3f, 1.0f);  // Vert
		break;

	default:
		BorderColor = FLinearColor(0.5f, 0.5f, 0.5f, 1.0f);  // Gris par défaut
		break;
	}

	BorderBackground->SetBrushColor(BorderColor);
}

void UWB_QuestLogEntry::UpdateVisualState(EQuestStatus Status)
{
	if (!BorderBackground)
	{
		return;
	}

	FLinearColor StatusColor = BorderBackground->GetBrushColor();

	switch (Status)
	{
	case EQuestStatus::Active:
		// Quête active = Couleur normale (100% opacité)
		StatusColor.A = 1.0f;
		break;

	case EQuestStatus::Completed:
		// Quête complétée = Vert brillant
		StatusColor = FLinearColor(0.2f, 0.9f, 0.2f, 1.0f);
		break;

	case EQuestStatus::Failed:
		// Quête échouée = Rouge
		StatusColor = FLinearColor(0.9f, 0.2f, 0.2f, 1.0f);
		break;

	case EQuestStatus::Abandoned:
		// Quête abandonnée = Grisée avec transparence
		StatusColor = FLinearColor(0.5f, 0.5f, 0.5f, 0.5f);
		break;

	case EQuestStatus::Paused:
		// Quête en pause = Moins opaque
		StatusColor.A = 0.6f;
		break;

	default:
		StatusColor.A = 1.0f;
		break;
	}

	BorderBackground->SetBrushColor(StatusColor);
}

void UWB_QuestLogEntry::OnButtonClicked()
{
	OnEntryClicked.Broadcast(AssignedQuestID);
}