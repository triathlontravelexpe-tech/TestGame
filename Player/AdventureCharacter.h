// Fill out your copyright notice in the Description page of Project Settings.
#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/Character.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h" 
#include "InputActionValue.h"
#include "System/Inventory/Component/InventoryComponent.h"
#include "System/Combat/Component/CombatHandler.h"
#include "System/Health/Component/PlayerHealthComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "System/Health/Core/DamageableInterface.h"
#include "System/Quest/Component/QuestManager.h"
#include "System/Quest/Component/QuestMarkerComponent.h"
#include "System/Quest/Component/QuestProgressionManager.h"
#include "System/Combat/Component/CombatIntegrationManager.h"
#include "AdventureCharacter.generated.h"

class AEquipableToolBase;
class APickupBase;
class UAnimBlueprint;
class UEquippableToolDefinition;
class UInputMappingContext;
class UInputAction;
class UInputComponent;
class UItemDefinition;
class UInventoryComponent;
class UWB_PickupInfo;
class IDamageableInterface;

UCLASS()
class TESTGAME_API AAdventureCharacter : public ACharacter, public IDamageableInterface
{
	GENERATED_BODY()

public:
	AAdventureCharacter();

protected:
	virtual void BeginPlay() override;

	// ============= INPUT MAPPING CONTEXTS =============
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> LookContext;

	// ============= INPUT ACTIONS =============
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move|Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move|Input")
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move|Input")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action|Input")
	TObjectPtr<UInputAction> InteractAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action|Input")
	TObjectPtr<UInputAction> SwitchToolAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action|Input")
	TObjectPtr<UInputAction> UseAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory|Input")
	TObjectPtr<UInputAction> ToggleInventoryAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest|Input")
	TObjectPtr<UInputAction> ToggleQuestAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory|Input")
	TObjectPtr<UInputAction> UseInventoryItemAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory|Input")
	TObjectPtr<UInputAction> DropItemAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Input")
	TObjectPtr<class UInputAction> LightAttackAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Input")
	TObjectPtr<class UInputAction> HeavyAttackAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Input")
	TObjectPtr<class UInputAction> SpecialAttackAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Input")
	TObjectPtr<class UInputAction> ParryAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Input")
	TObjectPtr<class UInputAction> DodgeAction;

	// ============= ANIMATIONS =============
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Animation)
	UAnimBlueprint* ThirdPersonDefaultAnim;

	// ============= TOOLS =============
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Tools)
	TObjectPtr<AEquipableToolBase> EquippedTool;

	// ============= CAMERA =============
	UPROPERTY(VisibleAnywhere, Category = Camera)
	USpringArmComponent* ThirdPersonSpringArmComponent;

	UPROPERTY(VisibleAnywhere, Category = Camera)
	UCameraComponent* ThirdPersonCameraComponent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	float InteractionDistance = 300.0f;

	// ============= Pickup =============
	UPROPERTY(BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<APickupBase> NearbyPickup;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|UI")
	TSubclassOf<UUserWidget> PickupInfoWidgetClass;

	UPROPERTY(BlueprintReadOnly, Category = "Interaction|UI")
	TObjectPtr<UWB_PickupInfo> PickupInfoWidget;

public:
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	// ============= MOVEMENT =============
	UFUNCTION()
	void Move(const FInputActionValue& Value);

	UFUNCTION()
	void Look(const FInputActionValue& Value);

	// ============= TOOL MANAGEMENT =============
	UFUNCTION()
	void AttachTool(UEquippableToolDefinition* ToolDefinition);

	UFUNCTION()
	void GiveItem(FInventorySlot ItemDefinition);

	UFUNCTION()
	bool IsToolAlreadyOwned(UEquippableToolDefinition* ToolDefinition);

	// ============= INVENTORY FUNCTIONS =============

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void UseSelectedInventoryItem();

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void EquipToolFromInventory(int32 SlotIndex);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void UnequipCurrentTool();

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void ConsumeItem(int32 SlotIndex);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void DropItem(int32 SlotIndex, int32 Amount = 1);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void DropSelectedItem(int32 Amount = 1);

	UFUNCTION()
	void DropSelectedItemSingle();

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void DropSelectedItemStack();

	UFUNCTION(BlueprintCallable, Category = "Inventory|UI")
	void ToggleInventory();

	// ============= Quest FUNCTIONS =============

	UFUNCTION(BlueprintCallable, Category = "Quest|UI")
	void ToggleQuest();

	// ============= Health FUNCTIONS =============

	UFUNCTION(BlueprintPure)
	UPlayerHealthComponent* GetHealthComponent() const { return HealthComponent; }

	// ============= Combat FUNCTIONS =============

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void OnLightAttackPressed();

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void OnLightAttackReleased();

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void OnHeavyAttackPressed();

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void OnHeavyAttackReleased();

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void OnSpecialAttackPressed();

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void OnParryPressed();

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void OnDodgePressed();

		// Implémentation de l'interface IDamageableInterface
	virtual void TakeDamage_Implementation(float DamageAmount, AActor* DamageCauser) override;
	virtual void Heal_Implementation(float HealAmount) override;
	virtual bool IsDead_Implementation() const override;
	virtual float GetCurrentHealth_Implementation() const override;
	virtual float GetMaxHealth_Implementation() const override;

protected:
	/**
	 * Spawn un item dans le monde
	 */
	UFUNCTION()
	void SpawnItemInWorld(UItemDefinition* ItemDef, int32 Quantity, FVector Location);

	/** Effectue un scan chaque frame pour détecter les pickups proches */
	UFUNCTION()
	void UpdateNearbyPickups();

	/** Appelée quand le joueur appuie sur E */
	UFUNCTION()
	void OnInteractPressed();

	/** Met à jour l'affichage du widget d'info pickup */
	UFUNCTION()
	void UpdatePickupInfoDisplay();

	/** Cache le widget d'info pickup */
	UFUNCTION()
	void HidePickupInfo();

public:
	// ============= COMPONENTS =============

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UCameraComponent> ThirdtPersonCameraComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Inventory)
	TObjectPtr<UInventoryComponent> InventoryComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Health")
	TObjectPtr<UPlayerHealthComponent> HealthComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Health")
	TObjectPtr<UCombatHandler> CombatComponent;

	// ============= INVENTORY UI =============

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory|UI")
	TSubclassOf<UUserWidget> InventoryWidgetClass;

	UPROPERTY(BlueprintReadOnly, Category = "Inventory|UI")
	TObjectPtr<UUserWidget> InventoryWidget;

	UPROPERTY(BlueprintReadOnly, Category = "Inventory|UI")
	bool bIsInventoryOpen = false;

	// ============= Health UI =============

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health|UI")
	TSubclassOf<UUserWidget> HealthBarWidgetClass;

	// ============= Quest System =============

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Quest")
	class UQuestManager* QuestManager;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Quest")
	class UQuestMarkerComponent* QuestMarkerComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Quest")
	class UQuestProgressionManager* ProgressionManager;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|UI")
	TSubclassOf<UUserWidget> QuestWidgetClass;

	UPROPERTY(BlueprintReadOnly, Category = "Quest|UI")
	TObjectPtr<UUserWidget> QuestWidget;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|UI")
	TSubclassOf<UUserWidget> CompasWidgetClass;

	UPROPERTY(BlueprintReadOnly, Category = "Quest|UI")
	TObjectPtr<UUserWidget> CompasWidget;

	UPROPERTY(BlueprintReadOnly, Category = "Inventory|UI")
	bool bIsQuestOpen = false;

	// ============= Combat System =============

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	TObjectPtr<UCombatIntegrationManager> CombatIntegrationManager;

	// ============= FONCTIONS DEBUG (À ajouter dans la section public) =============

// Toujours déclarer les UFUNCTION pour UHT
	UFUNCTION(Exec, Category = "Debug|Health")
	void DebugTakeDamage(float Amount);

	UFUNCTION(Exec, Category = "Debug|Health")
	void DebugHeal(float Amount);

	UFUNCTION(Exec, Category = "Debug|Health")
	void DebugKillPlayer();

	UFUNCTION(Exec, Category = "Debug|Health")
	void DebugToggleInvulnerability();

};