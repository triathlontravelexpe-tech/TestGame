// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "../../../../Data/ItemDefinition.h"
#include "EquippableToolDefinition.generated.h"

class AEquipableToolBase;
class UInputMappingContext;

UCLASS(BlueprintType, Blueprintable)
class TESTGAME_API UEquippableToolDefinition : public UItemDefinition
{
	GENERATED_BODY()
	

public:

	// The tool asset associated with this item
	UPROPERTY(EditDefaultsOnly)
	TSubclassOf<AEquipableToolBase> ToolAsset;

	// Create and return a copy of this item
	UFUNCTION()
	virtual UEquippableToolDefinition* CreateItemCopy() const override;
};
