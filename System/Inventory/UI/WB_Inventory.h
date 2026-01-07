// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/UniformGridPanel.h"
#include "Components/Button.h"
#include "WB_InventorySlot.h"
#include "WB_InventoryItemInfo.h"
#include "WB_Inventory.generated.h"

/**
 * 
 */
UCLASS()
class TESTGAME_API UWB_Inventory : public UUserWidget
{
	GENERATED_BODY()
	
public:
    UPROPERTY(meta = (BindWidget))
    UUniformGridPanel* UGP_InventoryGridPanel;

    UPROPERTY(meta = (BindWidget))
    UButton* BTN_Back;

    UPROPERTY(meta = (BindWidget))
    UWB_InventoryItemInfo* WB_InventoryItemInfo;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
    TSubclassOf<UWB_InventorySlot> InventorySlotClass;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
    TArray<UWB_InventorySlot*> AllSlots;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
    int32 SlotPadding = 5;

    UFUNCTION(BlueprintCallable, Category = "Inventory")
    void UpdateInventory();

    UFUNCTION(BlueprintCallable, Category = "Inventory")
    void ToggleInventory();

protected:
    virtual void NativeConstruct() override;

private:
    UFUNCTION()
    void OnBackButtonClicked();

    UFUNCTION()
    void OnSlotFocused(int32 SlotIndex);

    UFUNCTION()
    void OnSlotChanged(int32 SlotIndex, const FInventorySlot& InSlot);

    void ClearInventoryGrid();
    void PopulateInventoryGrid();
};
