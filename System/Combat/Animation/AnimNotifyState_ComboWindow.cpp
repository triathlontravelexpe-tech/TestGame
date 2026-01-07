// Fill out your copyright notice in the Description page of Project Settings.


#include "System/Combat/Animation/AnimNotifyState_ComboWindow.h"
#include "Player/AdventureCharacter.h"
#include "System/Combat/Component/CombatHandler.h"

void UAnimNotifyState_ComboWindow::NotifyBegin(USkeletalMeshComponent* MeshComp,
    UAnimSequenceBase* Animation,
    float TotalDuration,
    const FAnimNotifyEventReference& EventReference)
{
    Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

    if (!MeshComp || !MeshComp->GetOwner())
        return;

    AAdventureCharacter* Character = Cast<AAdventureCharacter>(MeshComp->GetOwner());
    if (!Character)
        return;

    UCombatHandler* CombatHandler = Character->FindComponentByClass<UCombatHandler>();
    if (CombatHandler)
    {
        UE_LOG(LogTemp, Warning, TEXT("✓ Combo window OPEN - player can chain now"));
    }
}

void UAnimNotifyState_ComboWindow::NotifyEnd(USkeletalMeshComponent* MeshComp,
    UAnimSequenceBase* Animation,
    const FAnimNotifyEventReference& EventReference)
{
    Super::NotifyEnd(MeshComp, Animation, EventReference);

    UE_LOG(LogTemp, Warning, TEXT("✗ Combo window CLOSED - no more chaining"));
}