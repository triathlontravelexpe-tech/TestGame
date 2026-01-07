// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TriggerZone.generated.h"

UCLASS()
class TESTGAME_API ATriggerZone : public AActor
{
    GENERATED_BODY()

public:
    ATriggerZone();

    virtual void BeginPlay() override;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
    FName QuestID = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
    FName ObjectiveID = NAME_None;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    class UBoxComponent* TriggerBox;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
    bool bDestroyAfterTrigger = true;  // Se détruire après avoir été découvert

private:
    UFUNCTION()
    void OnBeginOverlap(class UPrimitiveComponent* OverlappedComponent,
        AActor* OtherActor,
        class UPrimitiveComponent* OtherComp,
        int32 OtherBodyIndex,
        bool bFromSweep,
        const FHitResult& SweepResult);
};
