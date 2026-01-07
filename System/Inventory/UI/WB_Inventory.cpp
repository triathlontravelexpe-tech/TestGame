// WB_Inventory.cpp
#include "System/Inventory/UI/WB_Inventory.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Components/Button.h"
#include "Kismet/GameplayStatics.h"
#include "System/Inventory/Component/InventoryComponent.h"

void UWB_Inventory::NativeConstruct()
{
    Super::NativeConstruct();

    UE_LOG(LogTemp, Warning, TEXT("=== WB_Inventory NativeConstruct ==="));

    // Vérifier les widgets bindés
    if (!UGP_InventoryGridPanel)
    {
        UE_LOG(LogTemp, Error, TEXT("UGP_InventoryGridPanel is NULL! Check widget binding name!"));
    }

    if (!BTN_Back)
    {
        UE_LOG(LogTemp, Error, TEXT("BTN_Back is NULL! Check widget binding name!"));
    }
    else
    {
        BTN_Back->OnClicked.AddDynamic(this, &UWB_Inventory::OnBackButtonClicked);
    }

    if (!WB_InventoryItemInfo)
    {
        UE_LOG(LogTemp, Error, TEXT("WB_InventoryItemInfo is NULL! Check widget binding name!"));
    }

    // Vérifier la classe du slot
    if (!InventorySlotClass)
    {
        UE_LOG(LogTemp, Error, TEXT("InventorySlotClass is not set! Set it in the Blueprint!"));
    }

    UpdateInventory();
}

void UWB_Inventory::UpdateInventory()
{
    UE_LOG(LogTemp, Warning, TEXT("=== UpdateInventory Called ==="));

    APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
    if (!PC)
    {
        UE_LOG(LogTemp, Error, TEXT("PlayerController is NULL"));
        return;
    }

    APawn* PlayerPawn = PC->GetPawn();
    if (!PlayerPawn)
    {
        UE_LOG(LogTemp, Error, TEXT("PlayerPawn is NULL"));
        return;
    }

    UInventoryComponent* InventoryComp = PlayerPawn->FindComponentByClass<UInventoryComponent>();
    if (!InventoryComp)
    {
        UE_LOG(LogTemp, Error, TEXT("InventoryComponent not found on player"));
        return;
    }

    UE_LOG(LogTemp, Warning, TEXT("InventoryComponent found with %d slots"), InventoryComp->InventorySlots.Num());

    // Bind to event
    if (!InventoryComp->OnInventoryUpdated.IsAlreadyBound(this, &UWB_Inventory::OnSlotChanged))
    {
        InventoryComp->OnInventoryUpdated.AddDynamic(this, &UWB_Inventory::OnSlotChanged);
        UE_LOG(LogTemp, Log, TEXT("Bound to OnInventoryUpdated"));
    }

    ClearInventoryGrid();
    PopulateInventoryGrid();
}

void UWB_Inventory::ClearInventoryGrid()
{
    UE_LOG(LogTemp, Log, TEXT("=== ClearInventoryGrid ==="));

    if (UGP_InventoryGridPanel)
    {
        UGP_InventoryGridPanel->ClearChildren();
        UE_LOG(LogTemp, Log, TEXT("Grid cleared"));
    }

    AllSlots.Empty();
}

void UWB_Inventory::PopulateInventoryGrid()
{
    UE_LOG(LogTemp, Warning, TEXT("=== PopulateInventoryGrid START ==="));

    // Vérifications de sécurité
    if (!UGP_InventoryGridPanel)
    {
        UE_LOG(LogTemp, Error, TEXT("UGP_InventoryGridPanel is NULL! Cannot populate grid."));
        return;
    }

    if (!InventorySlotClass)
    {
        UE_LOG(LogTemp, Error, TEXT("InventorySlotClass is not set! Cannot create slot widgets."));
        return;
    }

    APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
    if (!PC)
    {
        UE_LOG(LogTemp, Error, TEXT("PlayerController not found"));
        return;
    }

    APawn* PlayerPawn = PC->GetPawn();
    if (!PlayerPawn)
    {
        UE_LOG(LogTemp, Error, TEXT("PlayerPawn not found"));
        return;
    }

    UInventoryComponent* InventoryComp = PlayerPawn->FindComponentByClass<UInventoryComponent>();
    if (!InventoryComp)
    {
        UE_LOG(LogTemp, Error, TEXT("InventoryComponent not found"));
        return;
    }

    const TArray<FInventorySlot>& Slots = InventoryComp->InventorySlots;
    UE_LOG(LogTemp, Warning, TEXT("Creating %d slot widgets..."), Slots.Num());

    for (int32 i = 0; i < Slots.Num(); i++)
    {
        // Créer le widget en utilisant la classe Blueprint
        UWB_InventorySlot* SlotWidget = CreateWidget<UWB_InventorySlot>(PC, InventorySlotClass);

        if (!SlotWidget)
        {
            UE_LOG(LogTemp, Error, TEXT("Failed to create SlotWidget %d"), i);
            continue;
        }

        UE_LOG(LogTemp, Log, TEXT("Created SlotWidget %d successfully"), i);

        // Configurer le slot
        FInventorySlot SlotCopy = Slots[i];
        SlotCopy.SlotIndex = i; // S'assurer que l'index est correct

        SlotWidget->UpdateSlot(SlotCopy);

        // Calculer position dans la grille
        const int32 ColumnsPerRow = 8;
        int32 Row = i / ColumnsPerRow;
        int32 Column = i % ColumnsPerRow;

        // Ajouter au grid
        UUniformGridSlot* GridSlot = UGP_InventoryGridPanel->AddChildToUniformGrid(
            SlotWidget,
            Row,
            Column
        );

        if (GridSlot)
        {

            UE_LOG(LogTemp, Log, TEXT("Added SlotWidget %d to grid [Row:%d, Col:%d]"), i, Row, Column);
        }
        else
        {
            UE_LOG(LogTemp, Error, TEXT("Failed to add SlotWidget %d to grid"), i);
        }

        // Bind l'événement focus si nécessaire
        if (!SlotWidget->OnFocused.IsAlreadyBound(this, &UWB_Inventory::OnSlotFocused))
        {
            SlotWidget->OnFocused.AddDynamic(this, &UWB_Inventory::OnSlotFocused);
        }

        AllSlots.Add(SlotWidget);
    }

    UE_LOG(LogTemp, Warning, TEXT("=== PopulateInventoryGrid COMPLETE: %d widgets created ==="), AllSlots.Num());

    // Focus sur le premier slot après un délai
    if (AllSlots.Num() > 0)
    {
        FTimerHandle TimerHandle;
        GetWorld()->GetTimerManager().SetTimer(
            TimerHandle,
            [this]()
            {
                if (AllSlots.IsValidIndex(0) && AllSlots[0])
                {
                    AllSlots[0]->SetKeyboardFocus();
                    UE_LOG(LogTemp, Log, TEXT("Focus set on first slot"));
                }
            },
            0.2f,
            false
        );
    }
}

void UWB_Inventory::OnSlotFocused(int32 SlotIndex)
{
    UE_LOG(LogTemp, Log, TEXT("OnSlotFocused: Slot %d"), SlotIndex);

    APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
    if (!PC) return;

    APawn* PlayerPawn = PC->GetPawn();
    if (!PlayerPawn) return;

    UInventoryComponent* InventoryComp = PlayerPawn->FindComponentByClass<UInventoryComponent>();
    if (!InventoryComp) return;

    if (!InventoryComp->InventorySlots.IsValidIndex(SlotIndex))
    {
        UE_LOG(LogTemp, Warning, TEXT("Invalid slot index: %d"), SlotIndex);
        return;
    }

    InventoryComp->SelectSlot(SlotIndex);

    const FInventorySlot& InSlot = InventoryComp->InventorySlots[SlotIndex];

    if (!InSlot.ItemDefinition.IsNull())
    {
        UItemDefinition* ItemDef = InSlot.ItemDefinition.LoadSynchronous();
        if (ItemDef && WB_InventoryItemInfo)
        {
            FText ItemName = FText::FromName(ItemDef->Name);
            WB_InventoryItemInfo->UpdateItemInfo(ItemName, ItemDef->Description, ItemDef->Thumbnail);

            UE_LOG(LogTemp, Log, TEXT("Updated item info for: %s"), *ItemName.ToString());
        }
    }
    else
    {
        if (WB_InventoryItemInfo)
        {
            WB_InventoryItemInfo->UpdateItemInfo(FText::GetEmpty(), FText::GetEmpty(), nullptr);
        }
    }
}

void UWB_Inventory::OnSlotChanged(int32 SlotIndex, const FInventorySlot& InSlot)
{
    UE_LOG(LogTemp, Log, TEXT("OnSlotChanged: Slot %d"), SlotIndex);

    if (AllSlots.IsValidIndex(SlotIndex) && AllSlots[SlotIndex])
    {
        AllSlots[SlotIndex]->UpdateSlot(InSlot);
        UE_LOG(LogTemp, Log, TEXT("Updated slot widget %d"), SlotIndex);
    }
}

void UWB_Inventory::OnBackButtonClicked()
{
    UE_LOG(LogTemp, Log, TEXT("Back button clicked"));
    ToggleInventory();
}

void UWB_Inventory::ToggleInventory()
{
    RemoveFromParent();

    // Restaurer le mode de jeu
    if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
    {
        FInputModeGameOnly InputMode;
        PC->SetInputMode(InputMode);
        PC->bShowMouseCursor = false;
    }
}