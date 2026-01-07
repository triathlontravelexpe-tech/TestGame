#include "System/Inventory/Component/InventoryComponent.h"

#define INV_LOG(Verbosity, Format, ...) \
	UE_LOG(LogTemp, Verbosity, TEXT("[Inventory] " Format), ##__VA_ARGS__)

UInventoryComponent::UInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UInventoryComponent::BeginPlay()
{
	Super::BeginPlay();

	if (InventorySlots.IsEmpty())
	{
		SetupSlots(MaxInventoryAmount);
	}
}

void UInventoryComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

FInventorySlot UInventoryComponent::SetQuantityAtSlot_Implementation(FInventorySlot TargetSlot, int32 Quantity)
{
	if (!InventorySlots.IsValidIndex(TargetSlot.SlotIndex))
	{
		return FInventorySlot();
	}

	FInventorySlot& Slot = InventorySlots[TargetSlot.SlotIndex];
	Slot.Quantity = FMath::Max(0, Quantity);

	NotifySlotChanged(Slot);
	return Slot;
}

void UInventoryComponent::SetItem(int32 SlotIndex, const FInventorySlot& Item)
{
	if (!InventorySlots.IsValidIndex(SlotIndex))
	{
		INV_LOG(Error, TEXT("SetItem FAILED - Invalid slot %d"), SlotIndex);
		return;
	}

	FInventorySlot& Slot = InventorySlots[SlotIndex];

	Slot.ItemDefinition = Item.ItemDefinition;
	Slot.ItemData = Item.ItemData;
	Slot.Quantity = Item.Quantity;
	Slot.SlotIndex = SlotIndex;

	INV_LOG(Warning,
		TEXT("SetItem : Slot %d | Item: %s | Qty: %d"),
		SlotIndex,
		Slot.ItemDefinition.IsValid() ? *Slot.ItemDefinition->Name.ToString() : TEXT("None"),
		Slot.Quantity
	);

	NotifySlotChanged(Slot);
	OnInventoryUpdated.Broadcast(SlotIndex, Slot);

	INV_LOG(Warning, TEXT("SetItem Broadcasted Slot %d"), SlotIndex);
}


void UInventoryComponent::SwapSlots(int32 SlotIndexA, int32 SlotIndexB)
{
	if (!InventorySlots.IsValidIndex(SlotIndexA) || !InventorySlots.IsValidIndex(SlotIndexB))
	{
		return;
	}

	FInventorySlot TempSlot = InventorySlots[SlotIndexA];
	InventorySlots[SlotIndexA] = InventorySlots[SlotIndexB];
	InventorySlots[SlotIndexB] = TempSlot;

	InventorySlots[SlotIndexA].SlotIndex = SlotIndexA;
	InventorySlots[SlotIndexB].SlotIndex = SlotIndexB;

	NotifySlotChanged(InventorySlots[SlotIndexA]);
	NotifySlotChanged(InventorySlots[SlotIndexB]);
}

bool UInventoryComponent::IsSlotEmpty(const FInventorySlot& Slot)
{
	return Slot.IsEmpty();
}

bool UInventoryComponent::IsSlotNotEmpty(const FInventorySlot& Slot)
{
	return !IsSlotEmpty(Slot);
}

bool UInventoryComponent::FindEmptySlot(int32& OutIndex)
{
	for (int32 i = 0; i < InventorySlots.Num(); ++i)
	{
		if (IsSlotEmpty(InventorySlots[i]))
		{
			OutIndex = i;
			return true;
		}
	}
	return false;
}

void UInventoryComponent::NotifySlotChanged(const FInventorySlot& Slot)
{
	OnSlotChanged.Broadcast(Slot);
}

bool UInventoryComponent::GetSlot(int32 Index, FInventorySlot& OutSlot) const
{
	if (InventorySlots.IsValidIndex(Index))
	{
		OutSlot = InventorySlots[Index];
		return true;
	}
	return false;
}

void UInventoryComponent::SetupSlots(int32 NewInventorySlots)
{
	MaxInventoryAmount = FMath::Max(1, NewInventorySlots);
	InventorySlots.Empty();

	for (int32 i = 0; i < MaxInventoryAmount; ++i)
	{
		FInventorySlot NewSlot;
		NewSlot.SlotIndex = i;
		InventorySlots.Add(NewSlot);
	}
}

bool UInventoryComponent::RemoveItemAtIndex(int32 Index)
{
	if (!InventorySlots.IsValidIndex(Index))
	{
		return false;
	}

	FInventorySlot& Slot = InventorySlots[Index];
	Slot.ItemDefinition = nullptr;
	Slot.Quantity = 0;

	NotifySlotChanged(Slot);
	return true;
}

bool UInventoryComponent::AddItem(FInventorySlot ItemToAdd, int32 Quantity)
{
	if (!ItemToAdd.ItemDefinition || Quantity <= 0)
	{
		INV_LOG(Error, TEXT("AddItem FAILED - Invalid input"));
		return false;
	}

	INV_LOG(Warning,
		TEXT("=== ADD ITEM START | %s x%d ==="),
		*ItemToAdd.ItemDefinition->Name.ToString(),
		Quantity
	);

	int32 RemainingQuantity = Quantity;
	FStackableResult StackResult = ItemToAdd.ItemDefinition->IsItemStackable_Implementation();

	INV_LOG(Warning,
		TEXT("Stackable: %s | MaxStack: %d"),
		StackResult.isStackable ? TEXT("YES") : TEXT("NO"),
		StackResult.StackSize
	);

	// Stack existants
	if (StackResult.isStackable)
	{
		for (int32 i = 0; i < InventorySlots.Num() && RemainingQuantity > 0; ++i)
		{
			FInventorySlot& Slot = InventorySlots[i];

			if (Slot.ItemDefinition.IsValid() &&
				Slot.ItemDefinition->GetItemID_Implementation() ==
				ItemToAdd.ItemDefinition->GetItemID_Implementation() &&
				Slot.Quantity < StackResult.StackSize)
			{
				int32 Space = StackResult.StackSize - Slot.Quantity;
				int32 Added = FMath::Min(RemainingQuantity, Space);

				Slot.Quantity += Added;
				RemainingQuantity -= Added;

				INV_LOG(Warning,
					TEXT("Stacked → Slot %d | Added %d | New Qty %d"),
					i, Added, Slot.Quantity
				);

				NotifySlotChanged(Slot);
				OnInventoryUpdated.Broadcast(i, Slot);
			}
		}
	}

	// Nouveaux slots
	while (RemainingQuantity > 0)
	{
		int32 EmptySlotIndex;
		if (!FindEmptySlot(EmptySlotIndex))
		{
			INV_LOG(Error, TEXT("Inventory FULL | Remaining: %d"), RemainingQuantity);
			return false;
		}

		int32 QuantityThisSlot = FMath::Min(RemainingQuantity, StackResult.StackSize);

		FInventorySlot NewSlot;
		NewSlot.ItemDefinition = ItemToAdd.ItemDefinition;
		NewSlot.ItemData = ItemToAdd.ItemData;
		NewSlot.Quantity = QuantityThisSlot;
		NewSlot.SlotIndex = EmptySlotIndex;

		SetItem(EmptySlotIndex, NewSlot);
		RemainingQuantity -= QuantityThisSlot;
	}

	INV_LOG(Warning, TEXT("=== ADD ITEM SUCCESS ==="));
	return true;
}

bool UInventoryComponent::ConsumeItemAtSlot(int SlotIndex, int Amount)
{
	if (!InventorySlots.IsValidIndex(SlotIndex) || Amount <= 0)
		return false;

	FInventorySlot& Slot = InventorySlots[SlotIndex];
	if (Slot.IsEmpty())
		return false;

	Slot.Quantity = FMath::Max(0, Slot.Quantity - Amount);

	if (Slot.Quantity == 0)
	{
		Slot.ItemDefinition = nullptr;
	}

	NotifySlotChanged(Slot);
	OnInventoryUpdated.Broadcast(SlotIndex, Slot);

	INV_LOG(Warning, TEXT("ConsumeItemAtSlot: Slot %d consumed %d | Remaining: %d"),
		SlotIndex, Amount, Slot.Quantity);

	return true;
}

bool UInventoryComponent::SplitStack(int32 SourceSlotIndex, int32 DestSlotIndex, int32 AmountToMove)
{
	if (!InventorySlots.IsValidIndex(SourceSlotIndex) ||
		!InventorySlots.IsValidIndex(DestSlotIndex) ||
		AmountToMove <= 0)
	{
		return false;
	}

	FInventorySlot& SourceSlot = InventorySlots[SourceSlotIndex];
	FInventorySlot& DestSlot = InventorySlots[DestSlotIndex];

	// Source slot must have item
	if (SourceSlot.IsEmpty())
	{
		return false;
	}

	// Si destination vide, créer le même item
	if (DestSlot.IsEmpty())
	{
		FInventorySlot NewSlot;
		NewSlot.ItemDefinition = SourceSlot.ItemDefinition;
		NewSlot.ItemData = SourceSlot.ItemData;
		NewSlot.Quantity = FMath::Min(AmountToMove, SourceSlot.Quantity);
		NewSlot.SlotIndex = DestSlotIndex;

		SourceSlot.Quantity -= NewSlot.Quantity;
		SetItem(DestSlotIndex, NewSlot);

		NotifySlotChanged(SourceSlot);
		return true;
	}

	// Si destination a le même item, merge
	if (DestSlot.ItemDefinition->GetItemID_Implementation() ==
		SourceSlot.ItemDefinition->GetItemID_Implementation())
	{
		return MergeSlots(SourceSlotIndex, DestSlotIndex);
	}

	return false;
}

bool UInventoryComponent::FindItemByID(FName ItemID, int& OutSlotIndex)
{
	return false;
}

int UInventoryComponent::GetTotalItemCount(FName ItemID) const
{
	return 0;
}

bool UInventoryComponent::HasEnoughOfItem(FName ItemID, int Amount) const
{
	return false;
}

void UInventoryComponent::SelectSlot(int32 SlotIndex)
{
	if (!InventorySlots.IsValidIndex(SlotIndex))
	{
		ClearSelection();
		return;
	}

	SelectedSlotIndex = SlotIndex;
	INV_LOG(Warning, TEXT("Slot %d selected"), SlotIndex);
}

void UInventoryComponent::ClearSelection()
{
	SelectedSlotIndex = -1;
	INV_LOG(Log, TEXT("Slot selection cleared"));
}

bool UInventoryComponent::MergeSlots(int FromSlot, int ToSlot)
{
	return false;
}

bool UInventoryComponent::CanMergeSlots(int FromSlot, int ToSlot) const
{
	return false;
}

void UInventoryComponent::ClearInventory()
{
}

bool UInventoryComponent::GetSelectedSlot(FInventorySlot& OutSlot) const
{
	if (HasSelectedSlot() && InventorySlots.IsValidIndex(SelectedSlotIndex))
	{
		OutSlot = InventorySlots[SelectedSlotIndex];
		return true;
	}
	return false;
}
