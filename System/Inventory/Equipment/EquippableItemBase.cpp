// Fill out your copyright notice in the Description page of Project Settings.


#include "System/Inventory/Equipment/EquippableItemBase.h"

AEquippableItemBase::AEquippableItemBase()
{
	PrimaryActorTick.bCanEverTick = false;
	EquipmentSlot = TEXT("Unknown");
}

void AEquippableItemBase::BeginPlay()
{
	Super::BeginPlay();

	if (OwningCharacter)
	{
		GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Blue,
			FString::Printf(TEXT("Equipment '%s' equipped in slot '%s'"),
				*EquipmentSlot, *EquipmentSlot));
	}
}