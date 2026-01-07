// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "System/Inventory/Core/EquipableToolBase.h"
#include "EquippableItemBase.generated.h"

UCLASS()
class TESTGAME_API AEquippableItemBase : public AEquipableToolBase
{
	GENERATED_BODY()

public:
	AEquippableItemBase();

	// Slot d'équipement pour identifier où cet équipement se place
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment")
	FString EquipmentSlot;  // "Head", "Chest", "Legs", "Hands", etc.

	// Fonction virtuelle à override dans les sous-classes
	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable, Category = "Equipment")
	void OnEquipped();

	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable, Category = "Equipment")
	void OnUnequipped();

	virtual void BeginPlay() override;
};
