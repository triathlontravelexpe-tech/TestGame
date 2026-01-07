// Fill out your copyright notice in the Description page of Project Settings.


#include "System/Combat/Animation/AnimNotifyState_HitboxActive.h"
#include "Player/AdventureCharacter.h"
#include "System/Combat/Component/CombatHandler.h"

void UAnimNotifyState_HitboxActive::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
    Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

    UE_LOG(LogTemp, Error, TEXT("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"));
    UE_LOG(LogTemp, Error, TEXT("AnimNotifyState BEGIN!"));
    UE_LOG(LogTemp, Error, TEXT("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"));

    if (!MeshComp || !MeshComp->GetOwner())
    {
        UE_LOG(LogTemp, Error, TEXT("✗ MeshComp or Owner NULL"));
        return;
    }

    AAdventureCharacter* Character = Cast<AAdventureCharacter>(MeshComp->GetOwner());
    if (!Character)
    {
        UE_LOG(LogTemp, Error, TEXT("✗ Cast to AAdventureCharacter failed"));
        return;
    }

    // Méthode 1: Direct
    UCombatHandler* CombatHandler = Character->CombatComponent;

    // Méthode 2: Fallback
    if (!CombatHandler)
    {
        CombatHandler = Character->FindComponentByClass<UCombatHandler>();
    }

    if (CombatHandler)
    {
        CombatHandler->ActivateHitboxForCurrentFrame();
        UE_LOG(LogTemp, Error, TEXT("✓✓✓ HITBOX WINDOW STARTED ✓✓✓"));
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("✗✗✗ COMBAT HANDLER NOT FOUND ✗✗✗"));
    }
}

void UAnimNotifyState_HitboxActive::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
    Super::NotifyEnd(MeshComp, Animation, EventReference);

    UE_LOG(LogTemp, Warning, TEXT("AnimNotifyState END"));

    if (!MeshComp || !MeshComp->GetOwner())
    {
        return;
    }

    AAdventureCharacter* Character = Cast<AAdventureCharacter>(MeshComp->GetOwner());
    if (!Character)
    {
        return;
    }

    UCombatHandler* CombatHandler = Character->CombatComponent;
    if (!CombatHandler)
    {
        CombatHandler = Character->FindComponentByClass<UCombatHandler>();
    }

    if (CombatHandler)
    {
        CombatHandler->DeactivateHitbox();
        UE_LOG(LogTemp, Warning, TEXT("✓ Hitbox window ended"));
    }
}