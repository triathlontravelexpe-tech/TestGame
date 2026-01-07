// Fill out your copyright notice in the Description page of Project Settings.


#include "System/Inventory/UI/WB_PickupInfo.h"
#include "../../../../Data/ItemDefinition.h"

void UWB_PickupInfo::NativeConstruct()
{
    Super::NativeConstruct();

    if (!IMG_ItemIcon)
    {
        UE_LOG(LogTemp, Warning, TEXT("IMG_ItemIcon not bound!"));
    }
    if (!TXT_ItemName)
    {
        UE_LOG(LogTemp, Warning, TEXT("TXT_ItemName not bound!"));
    }
    if (!TXT_ItemQuantity)
    {
        UE_LOG(LogTemp, Warning, TEXT("TXT_ItemQuantity not bound!"));
    }
    if (!TXT_InteractHint)
    {
        UE_LOG(LogTemp, Warning, TEXT("TXT_InteractHint not bound!"));
    }

    SetVisibility(ESlateVisibility::Hidden);
}

void UWB_PickupInfo::UpdatePickupInfo(UItemDefinition* ItemDef, int32 Quantity)
{
    if (!ItemDef)
    {
        HideInfo();
        return;
    }

    if (TXT_ItemName)
    {
        TXT_ItemName->SetText(FText::FromName(ItemDef->Name));
    }

    if (TXT_ItemQuantity)
    {
        FText QuantityText = FText::Format(
            FText::FromString(TEXT("x{0}")),
            FText::AsNumber(Quantity)
        );
        TXT_ItemQuantity->SetText(QuantityText);
    }

    if (IMG_ItemIcon && ItemDef->Thumbnail)
    {
        IMG_ItemIcon->SetBrushFromTexture(ItemDef->Thumbnail);
    }

    if (TXT_InteractHint)
    {
        TXT_InteractHint->SetText(FText::FromString(TEXT("Press E to pickup")));
    }

    SetVisibility(ESlateVisibility::Visible);
}

void UWB_PickupInfo::HideInfo()
{
    SetVisibility(ESlateVisibility::Hidden);
}