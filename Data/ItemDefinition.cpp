#include "ItemDefinition.h"

UItemDefinition* UItemDefinition::CreateItemCopy() const
{
	UItemDefinition* ItemCopy = NewObject<UItemDefinition>(GetTransientPackage(), StaticClass());

	// Copier TOUS les champs
	ItemCopy->ID = this->ID;
	ItemCopy->Name = this->Name;
	ItemCopy->Description = this->Description;
	ItemCopy->Thumbnail = this->Thumbnail;
	ItemCopy->ItemType = this->ItemType;
	ItemCopy->ItemText = this->ItemText;
	ItemCopy->WorldMesh = this->WorldMesh;
	ItemCopy->bIsStackable = this->bIsStackable;
	ItemCopy->MaxStackSize = this->MaxStackSize;

	return ItemCopy;
}

FName UItemDefinition::GetItemID_Implementation()
{
	return ID;
}

FStackableResult UItemDefinition::IsItemStackable_Implementation()
{
	return FStackableResult(bIsStackable, bIsStackable ? MaxStackSize : 1);
}

UItemDefinition* UItemDefinition::GetItemAsset_Implementation()
{
	return this;
}