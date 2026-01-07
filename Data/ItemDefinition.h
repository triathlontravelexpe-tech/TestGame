#pragma once
#include "CoreMinimal.h"
#include "ItemData.h"
#include "System/Inventory/Core/InventoryAssetInterface.h"
#include "ItemDefinition.generated.h"

UCLASS(BlueprintType, Blueprintable)
class TESTGAME_API UItemDefinition : public UDataAsset, public IInventoryAssetInterface
{
	GENERATED_BODY()

public:
	// The ID name of this item for referencing in a table row.
	UPROPERTY(EditAnywhere, Category = "Item Data")
	FName ID;

	UPROPERTY(EditAnywhere, Category = "Item Data")
	FName ObjectiveID;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "General")
	FName Name;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "General")
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "General")
	UTexture2D* Thumbnail;

	// The type of this item.
	UPROPERTY(EditAnywhere, Category = "Item Data")
	EItemType ItemType;

	// Text struct including the item name and description.
	UPROPERTY(EditAnywhere, Category = "Item Data")
	FItemText ItemText;

	// The Static Mesh used to display this item in the world.
	UPROPERTY(EditAnywhere, Category = "Item Data")
	TSoftObjectPtr<UStaticMesh> WorldMesh;

	// Whether this item can be stacked in inventory.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item Data")
	bool bIsStackable = false;

	// Maximum quantity per stack (only relevant if bIsStackable is true).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item Data", meta = (EditCondition = "bIsStackable", ClampMin = "1"))
	int32 MaxStackSize = 1;

	virtual UItemDefinition* CreateItemCopy() const;

public:
	virtual FName GetItemID_Implementation() override;
	virtual FStackableResult IsItemStackable_Implementation() override;
	virtual UItemDefinition* GetItemAsset_Implementation() override;
};