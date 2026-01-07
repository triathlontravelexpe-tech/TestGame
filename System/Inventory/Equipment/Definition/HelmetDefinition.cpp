// Fill out your copyright notice in the Description page of Project Settings.


#include "System/Inventory/Equipment/Definition/HelmetDefinition.h"

UEquippableToolDefinition* UHelmetDefinition::CreateItemCopy() const
{
    UHelmetDefinition* ItemCopy = NewObject<UHelmetDefinition>(StaticClass());
    ItemCopy->ID = this->ID;
    ItemCopy->ItemType = this->ItemType;
    ItemCopy->ItemText = this->ItemText;
    ItemCopy->WorldMesh = this->WorldMesh;
    ItemCopy->ToolAsset = this->ToolAsset;
    ItemCopy->ArmorBonus = this->ArmorBonus;
    ItemCopy->HealthBonus = this->HealthBonus;
    ItemCopy->DamageReduction = this->DamageReduction;
    ItemCopy->HelmetDescription = this->HelmetDescription;
    return ItemCopy;
}