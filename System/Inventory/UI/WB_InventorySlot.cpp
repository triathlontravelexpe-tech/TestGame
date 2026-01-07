#include "System/Inventory/UI/WB_InventorySlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Kismet/GameplayStatics.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "System/Inventory/Component/InventoryComponent.h"
#include "Components/SizeBox.h"
#include "Components/Border.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Overlay.h"
#include "GameFramework/PlayerController.h"

void UWB_InventorySlot::NativeConstruct()
{
    Super::NativeConstruct();

    // Rend le widget focusable
    SetIsFocusable(true);

    if (!Background) UE_LOG(LogTemp, Warning, TEXT("B_Background est NULL !"));
    if (!IMG_Icon) UE_LOG(LogTemp, Warning, TEXT("IMG_Icon est NULL !"));
    if (!TXT_CurrentAmount) UE_LOG(LogTemp, Warning, TEXT("TXT_CurrentAmount est NULL !"));
    if (!Overlay) UE_LOG(LogTemp, Warning, TEXT("Overlay est NULL !"));
    if (!SizeBox) UE_LOG(LogTemp, Warning, TEXT("SizeBox est NULL !"));

    if (Background)
        Background->SetVisibility(ESlateVisibility::Visible);
    if (Overlay)
        Overlay->SetVisibility(ESlateVisibility::Visible);
    if (SizeBox)
        SizeBox->SetVisibility(ESlateVisibility::Visible);
}

void UWB_InventorySlot::UpdateSlot(const FInventorySlot& InSlot)
{
    ItemSlot = InSlot;
    Quantity = InSlot.Quantity;

    SlotHasItem = ItemSlot.ItemDefinition.IsValid();

    UE_LOG(LogTemp, Log, TEXT("UpdateSlot called for SlotIndex %d: SlotHasItem=%s, Quantity=%d"),
        ItemSlot.SlotIndex, SlotHasItem ? TEXT("Yes") : TEXT("No"), Quantity);

    if (!SlotHasItem)
    {
        if (IMG_Icon)
        {
            IMG_Icon->SetBrushFromTexture(nullptr);
            UE_LOG(LogTemp, Log, TEXT("Slot %d: IMG_Icon cleared"), ItemSlot.SlotIndex);
        }

        if (TXT_CurrentAmount)
        {
            TXT_CurrentAmount->SetText(FText::GetEmpty());
            UE_LOG(LogTemp, Log, TEXT("Slot %d: TXT_CurrentAmount cleared"), ItemSlot.SlotIndex);
        }

        UpdateVisibility();
        return;
    }
    else
    {
        if (ItemSlot.ItemDefinition.IsValid())
        {
            UItemDefinition* ItemDef = ItemSlot.ItemDefinition.Get(); // récupérer le pointeur réel
            if (ItemDef && IMG_Icon)
            {
                IMG_Icon->SetBrushFromTexture(ItemDef->Thumbnail);
            }
        }

        if (TXT_CurrentAmount)
        {
            TXT_CurrentAmount->SetText(FText::AsNumber(Quantity));
        }
    }

    LoadItemDefinition(ItemSlot.ItemDefinition);
}

void UWB_InventorySlot::LoadItemDefinition(TSoftObjectPtr<UItemDefinition> ItemDefinitionPtr)
{
    if (ItemDefinitionPtr.IsNull())
    {
        UE_LOG(LogTemp, Warning, TEXT("Slot %d: ItemDefinition is not valid"), ItemSlot.SlotIndex);
        return;
    }

    UE_LOG(LogTemp, Log, TEXT("Slot %d: Loading ItemDefinition..."), ItemSlot.SlotIndex);

    ItemDefinitionPtr.LoadSynchronous();
    UItemDefinition* LoadedDefinition = ItemDefinitionPtr.Get();

    if (LoadedDefinition)
    {
        UE_LOG(LogTemp, Log, TEXT("Slot %d: ItemDefinition loaded successfully"), ItemSlot.SlotIndex);
        OnItemDefinitionLoaded(LoadedDefinition);
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("Slot %d: Failed to load ItemDefinition"), ItemSlot.SlotIndex);
    }
}

void UWB_InventorySlot::OnItemDefinitionLoaded(UItemDefinition* LoadedDefinition)
{
    if (!LoadedDefinition || !IMG_Icon)
    {
        UE_LOG(LogTemp, Warning, TEXT("Slot %d: OnItemDefinitionLoaded called but LoadedDefinition or IMG_Icon is null"), ItemSlot.SlotIndex);
        return;
    }

    IMG_Icon->SetBrushFromTexture(LoadedDefinition->Thumbnail);
    UE_LOG(LogTemp, Log, TEXT("Slot %d: IMG_Icon updated with Thumbnail"), ItemSlot.SlotIndex);

    if (TXT_CurrentAmount)
    {
        FText AmountText = Quantity > 1 ? FText::AsNumber(Quantity) : FText::GetEmpty();
        TXT_CurrentAmount->SetText(AmountText);
        UE_LOG(LogTemp, Log, TEXT("Slot %d: TXT_CurrentAmount updated to %s"), ItemSlot.SlotIndex, *AmountText.ToString());
    }

    UpdateVisibility();
}

void UWB_InventorySlot::UpdateVisibility()
{
    if (!TXT_CurrentAmount)
    {
        return;
    }

    ESlateVisibility NewVisibility = SlotHasItem ? ESlateVisibility::Visible : ESlateVisibility::Collapsed;
    TXT_CurrentAmount->SetVisibility(NewVisibility);

    UE_LOG(LogTemp, Log, TEXT("Slot %d: TXT_CurrentAmount visibility set to %s"), ItemSlot.SlotIndex, *UEnum::GetValueAsString(NewVisibility));
}

void UWB_InventorySlot::NativeOnAddedToFocusPath(const FFocusEvent& InFocusEvent)
{
    Super::NativeOnAddedToFocusPath(InFocusEvent);
    OnFocused.Broadcast(ItemSlot.SlotIndex);

    UE_LOG(LogTemp, Log, TEXT("Slot %d: Added to focus path"), ItemSlot.SlotIndex);
}

void UWB_InventorySlot::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
    Super::NativeOnMouseEnter(InGeometry, InMouseEvent);

    APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
    if (PC)
    {
        SetKeyboardFocus();
        UE_LOG(LogTemp, Log, TEXT("Slot %d: Mouse entered, keyboard focus set"), ItemSlot.SlotIndex);
    }
}

FReply UWB_InventorySlot::NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
    if (!SlotHasItem)
    {
        UE_LOG(LogTemp, Log, TEXT("Slot %d: Mouse down ignored, SlotHasItem=false"), ItemSlot.SlotIndex);
        return FReply::Handled();
    }

    APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
    if (!PC) return FReply::Handled();

    APawn* PlayerPawn = PC->GetPawn();
    if (!PlayerPawn) return FReply::Handled();

    UInventoryComponent* InventoryComp = PlayerPawn->FindComponentByClass<UInventoryComponent>();
    if (!InventoryComp)
    {
        UE_LOG(LogTemp, Warning, TEXT("Slot %d: Inventory Component is not valid"), ItemSlot.SlotIndex);
        return FReply::Handled();
    }

    if (InMouseEvent.IsMouseButtonDown(EKeys::LeftMouseButton))
    {
        FEventReply Reply;
        Reply.NativeReply = FReply::Handled();

        UWidgetBlueprintLibrary::DetectDragIfPressed(InMouseEvent, this, EKeys::LeftMouseButton);

        UE_LOG(LogTemp, Log, TEXT("Slot %d: Drag detected"), ItemSlot.SlotIndex);
        return Reply.NativeReply;
    }

    return FReply::Handled();
}

void UWB_InventorySlot::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
    Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);

    UDragDropOperation* DragDropOp = NewObject<UDragDropOperation>();
    if (DragDropOp)
    {
        UWB_InventorySlot* DragVisual = CreateWidget<UWB_InventorySlot>(GetOwningPlayer(), StaticClass());
        if (DragVisual)
        {
            DragVisual->UpdateSlot(ItemSlot);
            DragDropOp->DefaultDragVisual = DragVisual;
            DragDropOp->Pivot = EDragPivot::CenterCenter;

            UE_LOG(LogTemp, Log, TEXT("Slot %d: Drag operation created with visual"), ItemSlot.SlotIndex);
        }

        OutOperation = DragDropOp;
    }
}

bool UWB_InventorySlot::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
    Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);

    UE_LOG(LogTemp, Log, TEXT("Slot %d: OnDrop called"), ItemSlot.SlotIndex);

    return true;
}