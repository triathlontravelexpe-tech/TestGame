// Fill out your copyright notice in the Description page of Project Settings.


#include "System/Combat/Animation/AnimNotify_DeactivateHitbox.h"
#include "Player/AdventureCharacter.h"
#include "System/Combat/Component/CombatHandler.h"

void UAnimNotify_DeactivateHitbox::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
    Super::Notify(MeshComp, Animation, EventReference);

    UE_LOG(LogTemp, Warning, TEXT("AnimNotify_DeactivateHitbox CALLED"));

    if (!MeshComp || !MeshComp->GetOwner())
    {
        return;
    }

    AAdventureCharacter* Character = Cast<AAdventureCharacter>(MeshComp->GetOwner());
    if (!Character)
    {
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
        CombatHandler->DeactivateHitbox();
        UE_LOG(LogTemp, Warning, TEXT("✓ Hitbox deactivated"));
    }
}