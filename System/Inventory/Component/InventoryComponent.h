#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "../../../../Data/ItemDefinition.h"
#include "../../../../Data/ItemData.h"
#include "InventoryComponent.generated.h"

class UEquippableToolDefinition;

USTRUCT(BlueprintType)
struct FInventorySlot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSoftObjectPtr<UItemDefinition> ItemDefinition;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FItemData ItemData;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Quantity = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 SlotIndex;

	bool IsEmpty() const { return !ItemDefinition.IsValid() || Quantity <= 0; }
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSlotChanged, FInventorySlot, Slot);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnInventoryUpdated, int32, SlotIndex, const FInventorySlot&, UpdatedSlot);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class TESTGAME_API UInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UInventoryComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
	int32 MaxInventoryAmount = 20;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
	TArray<FInventorySlot> InventorySlots;

	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FOnInventoryUpdated OnInventoryUpdated;

	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FOnSlotChanged OnSlotChanged;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tools")
	TArray<UEquippableToolDefinition*> ToolInventory;

	UPROPERTY(BlueprintReadWrite, Category = "Inventory")
	int32 SelectedSlotIndex = -1;

protected:
	virtual void BeginPlay() override;

	UFUNCTION(BlueprintPure, Category = "Inventory|Validation")
	bool IsSlotEmpty(const FInventorySlot& Slot);

	UFUNCTION(BlueprintPure, Category = "Inventory|Validation")
	bool IsSlotNotEmpty(const FInventorySlot& Slot);

public:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Inventory|Getter/Setter")
	FInventorySlot SetQuantityAtSlot(FInventorySlot TargetSlot, int32 Quantity);

	UFUNCTION(BlueprintCallable, Category = "Inventory|Getter/Setter")
	void SetItem(int32 SlotIndex, const FInventorySlot& Item);

	UFUNCTION(BlueprintCallable, Category = "Inventory|Transfer")
	void SwapSlots(int32 SlotIndexA, int32 SlotIndexB);

	UFUNCTION(BlueprintPure, Category = "Inventory|Getter/Setter")
	bool GetSlot(int32 Index, FInventorySlot& OutSlot) const;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void NotifySlotChanged(const FInventorySlot& Slot);

	UFUNCTION(BlueprintCallable, Category = "Inventory|Search")
	bool FindEmptySlot(int32& OutIndex);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void SetupSlots(int32 NewInventorySlots);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool RemoveItemAtIndex(int32 Index);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool AddItem(FInventorySlot ItemToAdd, int32 Quantity = 1);

	UFUNCTION(BlueprintPure, Category = "Inventory")
	const TArray<FInventorySlot>& GetInventorySlots() const { return InventorySlots; }

	UFUNCTION(BlueprintCallable, Category = "Inventory|Consumption")
	bool ConsumeItemAtSlot(int32 SlotIndex, int32 Amount = 1);

	UFUNCTION(BlueprintCallable, Category = "Inventory|Transfer")
	bool SplitStack(int32 SourceSlotIndex, int32 DestSlotIndex, int32 AmountToMove);

	UFUNCTION(BlueprintCallable, Category = "Inventory|Search")
	bool FindItemByID(FName ItemID, int32& OutSlotIndex);

	UFUNCTION(BlueprintPure, Category = "Inventory|Query")
	int32 GetTotalItemCount(FName ItemID) const;

	UFUNCTION(BlueprintPure, Category = "Inventory|Query")
	bool HasEnoughOfItem(FName ItemID, int32 RequiredAmount) const;

	UFUNCTION(BlueprintCallable, Category = "Inventory|Selection")
	void SelectSlot(int32 SlotIndex);

	UFUNCTION(BlueprintCallable, Category = "Inventory|Selection")
	void ClearSelection();

	UFUNCTION(BlueprintPure, Category = "Inventory|Selection")
	bool HasSelectedSlot() const { return SelectedSlotIndex >= 0; }

	UFUNCTION(BlueprintCallable, Category = "Inventory|Transfer")
	bool MergeSlots(int32 SourceSlotIndex, int32 DestSlotIndex);

	UFUNCTION(BlueprintPure, Category = "Inventory|Validation")
	bool CanMergeSlots(int32 SlotIndexA, int32 SlotIndexB) const;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void ClearInventory();

	UFUNCTION(BlueprintPure, Category = "Inventory|Selection")
	bool GetSelectedSlot(FInventorySlot & OutSlot) const;
};