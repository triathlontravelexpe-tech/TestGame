// Fill out your copyright notice in the Description page of Project Settings.


#include "System/Inventory/UI/WB_InventoryItemInfo.h"

void UWB_InventoryItemInfo::NativeConstruct()
{
    Super::NativeConstruct();
}

void UWB_InventoryItemInfo::UpdateItemInfo(FText ItemName, FText ItemDescription, UTexture2D* ItemImage)
{
    // Vérifier si les informations sont valides
    bool bIsEmpty = ItemName.IsEmpty();

    if (WS_ItemInfoSwitcher)
    {
        int32 Index = bIsEmpty ? 1 : 0;
        WS_ItemInfoSwitcher->SetActiveWidgetIndex(Index);
    }

    if (!bIsEmpty)
    {
        if (Txt_ItemName)
        {
            Txt_ItemName->SetText(ItemName);
        }

        if (Txt_ItemDescription)
        {
            Txt_ItemDescription->SetText(ItemDescription);
        }

        if (IMG_ItemImage && ItemImage)
        {
            IMG_ItemImage->SetBrushFromTexture(ItemImage);
        }
    }
}