#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "WB_PickupInfo.generated.h"

class UItemDefinition;

UCLASS()
class TESTGAME_API UWB_PickupInfo : public UUserWidget
{
    GENERATED_BODY()

public:
    UPROPERTY(meta = (BindWidget))
    UImage* IMG_ItemIcon;

    UPROPERTY(meta = (BindWidget))
    UTextBlock* TXT_ItemName;

    UPROPERTY(meta = (BindWidget))
    UTextBlock* TXT_ItemQuantity;

    UPROPERTY(meta = (BindWidget))
    UTextBlock* TXT_InteractHint;

    UFUNCTION(BlueprintCallable, Category = "Pickup")
    void UpdatePickupInfo(UItemDefinition* ItemDef, int32 Quantity);

    UFUNCTION(BlueprintCallable, Category = "Pickup")
    void HideInfo();

protected:
    virtual void NativeConstruct() override;
};