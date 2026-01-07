#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "../../../../Data/QuestDefinition.h"
#include "QuestLog.generated.h"

class UQuestManager;
class UScrollBox;
class UButton;

UCLASS()
class TESTGAME_API UWB_QuestLog : public UUserWidget
{
	GENERATED_BODY()

public:

	// ============= LISTE (LEFT SIDE) =============

	UPROPERTY(meta = (BindWidget))
	UScrollBox* SB_QuestList;

	// ============= DÉTAILS (RIGHT SIDE) =============

	UPROPERTY(meta = (BindWidget))
	class UTextBlock* TXT_QuestTitle;

	UPROPERTY(meta = (BindWidget))
	class UTextBlock* TXT_QuestDescription;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* TXT_RewardsText;

	UPROPERTY(meta = (BindWidget))
	class UProgressBar* PB_QuestProgress;

	UPROPERTY(meta = (BindWidget))
	class UVerticalBox* VB_ObjectivesList;

	// ============= BOUTONS =============

	UPROPERTY(meta = (BindWidget))
	UButton* BTN_TrackQuest;

	UPROPERTY(meta = (BindWidget))
	UButton* BTN_AbandonQuest;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|UI")
	TSubclassOf<class UWB_QuestLogEntry> QuestLogEntryClass;

	UFUNCTION(BlueprintCallable, Category = "Quest|UI")
	void UpdateQuestLog();

	UFUNCTION(BlueprintCallable, Category = "Quest|UI")
	void SelectQuest(FName QuestID);

	UFUNCTION(BlueprintCallable, Category = "Quest|UI")
	void FilterByType(EQuestType QuestType);

	UFUNCTION(BlueprintCallable, Category = "Quest|UI")
	void FilterByStatus(EQuestStatus Status);

protected:
	virtual void NativeConstruct() override;

	UFUNCTION()
	void OnTrackQuestClicked();

	UFUNCTION()
	void OnAbandonQuestClicked();

	UFUNCTION()
	void OnQuestEntryClicked(FName QuestID);

	UPROPERTY()
	UQuestManager* CachedQuestManager;

	UPROPERTY()
	FName SelectedQuestID;

	TArray<FName> FilteredQuests;

private:
	void UpdateRewardsDisplay(UQuestDefinition* QuestDef);
};

UCLASS()
class TESTGAME_API UWB_QuestLogEntry : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(meta = (BindWidget))
	class UButton* BTN_Entry;

	UPROPERTY(meta = (BindWidget))
	class UTextBlock* TXT_QuestTitle;

	UPROPERTY(meta = (BindWidget))
	class UTextBlock* TXT_QuestType;

	UPROPERTY(meta = (BindWidget))
	class UImage* IMG_QuestIcon;

	UPROPERTY(meta = (BindWidget))
	class UBorder* BorderBackground;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|UI")
	FName AssignedQuestID;

	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnQuestEntryClicked, FName, QuestID);

	UPROPERTY(BlueprintAssignable, Category = "Quest|UI")
	FOnQuestEntryClicked OnEntryClicked;

	UFUNCTION(BlueprintCallable, Category = "Quest|UI")
	void SetQuestData(FName InQuestID, UQuestDefinition* QuestDef);

	void ApplyQuestTypeColor(EQuestType QuestType);

	UFUNCTION(BlueprintCallable, Category = "Quest|UI")
	void UpdateVisualState(EQuestStatus Status);

protected:
	virtual void NativeConstruct() override;

	UFUNCTION()
	void OnButtonClicked();
};