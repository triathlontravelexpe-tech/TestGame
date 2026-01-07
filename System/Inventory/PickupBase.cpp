#include "System/Inventory/PickupBase.h"
#include "../data/ItemDefinition.h"
#include "TestGame/Data/ItemData.h"
#include "System/Inventory/Component/InventoryComponent.h"
#include "System/Quest/Core/QuestHelper.h"
#include "System/Quest/Component/QuestManager.h"
#include "System/Inventory/Core/EquippableToolDefinition.h"

APickupBase::APickupBase()
{
	PrimaryActorTick.bCanEverTick = true;

	PickupMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PickupMesh"));
	check(PickupMeshComponent != nullptr);
	SetRootComponent(PickupMeshComponent);

	SphereComponent = CreateDefaultSubobject<USphereComponent>(TEXT("SphereComponent"));
	check(SphereComponent != nullptr);
	SphereComponent->SetupAttachment(PickupMeshComponent);
	SphereComponent->SetSphereRadius(32.f);

	SphereComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void APickupBase::BeginPlay()
{
	Super::BeginPlay();
	InitializePickup();
}

void APickupBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void APickupBase::InitializePickup()
{
	if (!PickupDataTable || PickupItemID.IsNone())
	{
		UE_LOG(LogTemp, Warning, TEXT("PickupDataTable or PickupItemID invalid"));
		return;
	}

	const FItemData* ItemDataRow =
		PickupDataTable->FindRow<FItemData>(PickupItemID, PickupItemID.ToString());

	if (!ItemDataRow)
	{
		UE_LOG(LogTemp, Error, TEXT("Item ID %s not found in DataTable"), *PickupItemID.ToString());
		return;
	}

	if (!ItemDataRow->ItemBase)
	{
		UE_LOG(LogTemp, Error, TEXT("ItemBase is NULL for item %s"), *PickupItemID.ToString());
		return;
	}

	UItemDefinition* TempItemDefinition = ItemDataRow->ItemBase.Get();
	if (!TempItemDefinition)
	{
		UE_LOG(LogTemp, Error, TEXT("TempItemDefinition invalid"));
		return;
	}

	Item = FInventorySlot();
	Item.ItemDefinition = ItemDataRow->ItemBase;
	Item.ItemData = *ItemDataRow;
	Item.Quantity = ItemQuantity > 0 ? ItemQuantity : 1;
	Item.SlotIndex = INDEX_NONE;

	UE_LOG(LogTemp, Warning, TEXT("Pickup initialized: %s"), *ItemDataRow->ItemBase->Name.ToString());

	// Charger le mesh
	if (TempItemDefinition->WorldMesh.IsValid())
	{
		PickupMeshComponent->SetStaticMesh(TempItemDefinition->WorldMesh.Get());
	}
	else
	{
		UStaticMesh* WorldMesh = TempItemDefinition->WorldMesh.LoadSynchronous();
		PickupMeshComponent->SetStaticMesh(WorldMesh);
	}

	PickupMeshComponent->SetVisibility(true);

	SphereComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SphereComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	SphereComponent->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
}

void APickupBase::InitializeFromItemDefinition(UItemDefinition* ItemDef, int32 InQuantity)
{
	if (!ItemDef)
	{
		UE_LOG(LogTemp, Error, TEXT("ItemDef is null in InitializeFromItemDefinition"));
		return;
	}

	Item.ItemDefinition = ItemDef;
	ItemQuantity = FMath::Max(1, InQuantity);

	UE_LOG(LogTemp, Warning, TEXT("InitializeFromItemDefinition: Item Name = %s, ID = %s, Quantity = %d"),
		*Item.ItemDefinition->Name.ToString(), *Item.ItemDefinition->ID.ToString(), ItemQuantity);

	if (ItemDef->WorldMesh.IsValid())
	{
		PickupMeshComponent->SetStaticMesh(ItemDef->WorldMesh.Get());
	}
	else
	{
		UStaticMesh* WorldMesh = ItemDef->WorldMesh.LoadSynchronous();
		if (WorldMesh)
		{
			PickupMeshComponent->SetStaticMesh(WorldMesh);
		}
	}

	PickupMeshComponent->SetVisibility(true);
	SphereComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
}

void APickupBase::AttemptPickup(AAdventureCharacter* Character)
{
	if (!Character || !Character->InventoryComponent)
	{
		UE_LOG(LogTemp, Warning, TEXT("Invalid character for pickup"));
		return;
	}

	if (!Item.ItemDefinition)
	{
		UE_LOG(LogTemp, Error, TEXT("Item.ItemDefinition is null!"));
		return;
	}

	bool bSuccess = false;

	switch (Item.ItemDefinition->ItemType)
	{
	case EItemType::Tool:
	{
		UItemDefinition* RealItemDef = Item.ItemDefinition.Get();
		UEquippableToolDefinition* ToolDef = Cast<UEquippableToolDefinition>(RealItemDef);
		if (ToolDef && !Character->IsToolAlreadyOwned(ToolDef))
		{
			Character->GiveItem(Item);
			bSuccess = true;
		}
		else
		{
			GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Orange, TEXT("Tool already owned or invalid"));
		}
		break;
	}

	case EItemType::Consumable:
	{
		UE_LOG(LogTemp, Warning, TEXT("Attempting to add consumable %s x%d to inventory"),
			*Item.ItemDefinition->Name.ToString(), ItemQuantity);

		bSuccess = Character->InventoryComponent->AddItem(Item, ItemQuantity);

		if (bSuccess)
		{
			UE_LOG(LogTemp, Warning, TEXT("Successfully added %d x %s to inventory"),
				ItemQuantity, *Item.ItemDefinition->Name.ToString());

			GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Green,
				FString::Printf(TEXT("Added %d x %s to inventory"),
					ItemQuantity, *Item.ItemDefinition->Name.ToString()));

			// Vérifier le Quest Manager
			UQuestManager* QuestMan = Character->QuestManager;
			if (!QuestMan)
			{
				UE_LOG(LogTemp, Warning, TEXT("Character has no QuestManager!"));
			}
			else
			{
				UE_LOG(LogTemp, Warning, TEXT("QuestManager found. Checking for quest %s"), *QuestID.ToString());

				UQuestInstance* QuestInstance = QuestMan->GetQuestInstance(QuestID);
				if (!QuestInstance)
				{
					UE_LOG(LogTemp, Warning, TEXT("Quest %s not active for character"), *QuestID.ToString());
				}
				else
				{
					UE_LOG(LogTemp, Warning, TEXT("Quest %s is active"), *QuestID.ToString());

					if (Item.ItemDefinition)
					{
						FName ItemID = Item.ItemDefinition->ObjectiveID;
						UE_LOG(LogTemp, Warning, TEXT("Checking if ItemID %s matches ObjectiveID %s"),
							*ItemID.ToString(), *ObjectiveID.ToString());

						if (ItemID == ObjectiveID)
						{
							UE_LOG(LogTemp, Warning, TEXT("Item matches quest objective! Updating progress by %d"), ItemQuantity);

							UQuestHelper::UpdateQuestProgress(
								Character,
								QuestID,
								ObjectiveID,
								ItemQuantity
							);
						}
						else
						{
							UE_LOG(LogTemp, Warning, TEXT("Item does not match objective"));
						}
					}
					else
					{
						UE_LOG(LogTemp, Error, TEXT("Item.ItemDefinition is null!"));
					}
				}
			}
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("Failed to add %d x %s to inventory. Inventory may be full"),
				ItemQuantity, *Item.ItemDefinition->Name.ToString());

			GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Red, TEXT("Inventory full!"));
		}

		break;
	}


	case EItemType::Resources:
	{
		bSuccess = Character->InventoryComponent->AddItem(Item, ItemQuantity);

		if (bSuccess)
		{
			GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Green,
				FString::Printf(TEXT("Added %d x %s to inventory"),
					ItemQuantity, *Item.ItemDefinition->Name.ToString()));

			UQuestManager* QuestMan = Character->QuestManager;

			if (QuestMan && QuestMan->GetQuestInstance(QuestID))
			{
				if (Item.ItemDefinition)
				{
					FName ItemID = Item.ItemDefinition->ObjectiveID;

					// Exemple: Si c'est une mushroom
					if (ItemID == ObjectiveID)
					{
						UQuestHelper::UpdateQuestProgress(
							Character,
							QuestID,
							ObjectiveID,
							ItemQuantity
						);
					}
				}
			}
			
		}
		else
		{
			GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Red, TEXT("Inventory full!"));
		}
		break;
	}

	default:
		GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Red, TEXT("Unknown item type"));
		break;
	}

	// Si succès, cacher et respawner si nécessaire
	if (bSuccess)
	{
		PickupMeshComponent->SetVisibility(false);
		SphereComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);

		if (bShouldRespawn)
		{
			GetWorldTimerManager().SetTimer(RespawnTimerHandle, this,
				&APickupBase::RespawnPickup, RespawnTime, false, 0);
		}
		else
		{
			SetLifeSpan(0.5f);
		}
	}
}

void APickupBase::RespawnPickup()
{
	if (Item.ItemDefinition)
	{
		InitializeFromItemDefinition(Item.ItemDefinition.Get(), ItemQuantity);
	}
	else if (!PickupItemID.IsNone() && PickupDataTable)
	{
		InitializePickup();
	}
}

#if WITH_EDITOR
void APickupBase::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	const FName ChangedPropertyName = PropertyChangedEvent.Property ?
		PropertyChangedEvent.Property->GetFName() : NAME_None;

	if (ChangedPropertyName == GET_MEMBER_NAME_CHECKED(APickupBase, Item.ItemData.ID) && PickupDataTable)
	{
		if (const FItemData* ItemDataRow = PickupDataTable->FindRow<FItemData>(Item.ItemData.ID, Item.ItemData.ID.ToString()))
		{
			UItemDefinition* TempItemDefinition = ItemDataRow->ItemBase;

			if (TempItemDefinition)
			{
				PickupMeshComponent->SetStaticMesh(TempItemDefinition->WorldMesh.Get());
				SphereComponent->SetSphereRadius(32.f);
			}
		}
	}
}
#endif