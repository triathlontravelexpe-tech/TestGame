// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/UserWidget.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Components/WidgetSwitcher.h"
#include "WB_InventoryItemInfo.generated.h"

/**
 * 
 */
UCLASS()
class TESTGAME_API UWB_InventoryItemInfo : public UUserWidget
{
	GENERATED_BODY()
	
public:
    UPROPERTY(meta = (BindWidget))
    UTextBlock* Txt_ItemName;

    UPROPERTY(meta = (BindWidget))
    UTextBlock* Txt_ItemDescription;

    UPROPERTY(meta = (BindWidget))
    UImage* IMG_ItemImage;

    UPROPERTY(meta = (BindWidget))
    UWidgetSwitcher* WS_ItemInfoSwitcher;

    UFUNCTION(BlueprintCallable, Category = "Inventory")
    void UpdateItemInfo(FText ItemName, FText ItemDescription, UTexture2D* ItemImage);

protected:
    virtual void NativeConstruct() override;
};
