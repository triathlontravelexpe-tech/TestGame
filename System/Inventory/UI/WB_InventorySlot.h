// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "System/Inventory/Component/InventoryComponent.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/SizeBox.h"
#include "Components/Border.h"
#include "Components/Overlay.h"
#include "WB_InventorySlot.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSlotFocused, int32, SlotIndex);

UCLASS()
class TESTGAME_API UWB_InventorySlot : public UUserWidget
{
	GENERATED_BODY()
	
public:
    // Widgets liés
    UPROPERTY(meta = (BindWidget))
    UBorder* Background;

    UPROPERTY(meta = (BindWidget))
    UImage* IMG_Icon;

    UPROPERTY(meta = (BindWidget))
    UTextBlock* TXT_CurrentAmount;

    UPROPERTY(meta = (BindWidget))
    USizeBox* SizeBox;

    UPROPERTY(meta = (BindWidget))
    UOverlay* Overlay;

    // Propriétés
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
    bool SlotHasItem;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
    int32 Quantity;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
    FInventorySlot ItemSlot;

    UPROPERTY(BlueprintAssignable, Category = "Events")
    FOnSlotFocused OnFocused;

    // Fonctions
    UFUNCTION(BlueprintCallable, Category = "Inventory")
    void UpdateSlot(const FInventorySlot& InSlot);

protected:
    virtual void NativeConstruct() override;
    virtual void NativeOnAddedToFocusPath(const FFocusEvent& InFocusEvent) override;
    virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
    virtual FReply NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
    virtual void NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation) override;
    virtual bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

private:
    void LoadItemDefinition(TSoftObjectPtr<UItemDefinition> ItemDefinitionPtr);
    void OnItemDefinitionLoaded(UItemDefinition* LoadedDefinition);
    void UpdateVisibility();
};
