#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "../../../../Data/QuestDefinition.h"
#include "QuestNPC.generated.h"

class UQuestManager;
class AAdventureCharacter;

UINTERFACE(MinimalAPI, Blueprintable)
class UInteractableInterface : public UInterface
{
	GENERATED_BODY()
};

class IInteractableInterface
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	void Interact(AAdventureCharacter* Character);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	bool CanInteract(AAdventureCharacter* Character) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	FText GetInteractionPrompt() const;
};

UCLASS()
class TESTGAME_API AQuestNPC : public ACharacter, public IInteractableInterface
{
	GENERATED_BODY()

public:
	AQuestNPC();

	// Liste des quêtes proposées par ce PNJ
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|NPC")
	TArray<FName> QuestIDs;

	// Quête principale si applicable
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|NPC")
	FName MainQuestID = NAME_None;

	// Rayon d'interaction
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	float InteractionRadius = 300.0f;

	// Dialogue
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|NPC")
	FText NPCName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|NPC")
	FText GreetingText;

	virtual void BeginPlay() override;

	// Interface IInteractableInterface
	virtual void Interact_Implementation(AAdventureCharacter* Character) override;
	virtual bool CanInteract_Implementation(AAdventureCharacter* Character) const override;
	virtual FText GetInteractionPrompt_Implementation() const override;

protected:
	UPROPERTY()
	UQuestManager* CachedQuestManager;

	UFUNCTION(BlueprintCallable, Category = "Quest|NPC")
	void OfferQuest(AAdventureCharacter* Character, FName QuestID);

	UFUNCTION(BlueprintCallable, Category = "Quest|NPC")
	void CompleteQuestDialogue(AAdventureCharacter* Character, FName QuestID);

	UFUNCTION(BlueprintCallable, Category = "Quest|NPC")
	bool HasCompletedQuest(AAdventureCharacter* Character, FName QuestID) const;

public:
	UFUNCTION(BlueprintPure, Category = "Quest|NPC")
	const TArray<FName>& GetAvailableQuests() const { return QuestIDs; }
};
