// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "System/Inventory/Core/EquippableToolDefinition.h"
#include "HelmetDefinition.generated.h"

class AHelmetBase;

UCLASS(BlueprintType, Blueprintable)
class TESTGAME_API UHelmetDefinition : public UEquippableToolDefinition
{
    GENERATED_BODY()

public:
    // Stats spécifiques au helmet
    UPROPERTY(EditDefaultsOnly, Category = "Helmet|Stats")
    float ArmorBonus = 10.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Helmet|Stats")
    float HealthBonus = 0.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Helmet|Stats")
    float DamageReduction = 0.1f;

    // Vous pouvez ajouter d'autres propriétés
    UPROPERTY(EditDefaultsOnly, Category = "Helmet|Description")
    FText HelmetDescription;

    virtual UEquippableToolDefinition* CreateItemCopy() const override;

    UPROPERTY(EditDefaultsOnly, Category = "Helmet|Transform")
    FVector HelmetScale = FVector(18.5f, 18.5f, 18.5f);
};