// Fill out your copyright notice in the Description page of Project Settings.


#include "System/Combat/Animation/AnimNotify_ActivateHitbox.h"
#include "Player/AdventureCharacter.h"
#include "System/Combat/Component/CombatHandler.h"

void UAnimNotify_ActivateHitbox::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
    Super::Notify(MeshComp, Animation, EventReference);

    UE_LOG(LogTemp, Error, TEXT("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"));
    UE_LOG(LogTemp, Error, TEXT("AnimNotify_ActivateHitbox CALLED!"));
    UE_LOG(LogTemp, Error, TEXT("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"));

    if (!MeshComp)
    {
        UE_LOG(LogTemp, Error, TEXT("✗ MeshComp is NULL!"));
        return;
    }
    UE_LOG(LogTemp, Warning, TEXT("✓ MeshComp OK: %s"), *MeshComp->GetName());

    AActor* Owner = MeshComp->GetOwner();
    if (!Owner)
    {
        UE_LOG(LogTemp, Error, TEXT("✗ Owner is NULL!"));
        return;
    }
    UE_LOG(LogTemp, Warning, TEXT("✓ Owner OK: %s (Class: %s)"),
        *Owner->GetName(),
        *Owner->GetClass()->GetName());

    AAdventureCharacter* Character = Cast<AAdventureCharacter>(Owner);
    if (!Character)
    {
        UE_LOG(LogTemp, Error, TEXT("✗ Cast to AAdventureCharacter FAILED!"));
        UE_LOG(LogTemp, Error, TEXT("   Owner class: %s"), *Owner->GetClass()->GetName());
        return;
    }
    UE_LOG(LogTemp, Warning, TEXT("✓ Character cast OK: %s"), *Character->GetName());

    // ★ MÉTHODE 1: Via CombatComponent directement ★
    UCombatHandler* CombatHandler = Character->CombatComponent;
    if (CombatHandler)
    {
        UE_LOG(LogTemp, Warning, TEXT("✓ CombatHandler found via CombatComponent!"));
        CombatHandler->ActivateHitboxForCurrentFrame();
        UE_LOG(LogTemp, Error, TEXT("✓✓✓ HITBOX ACTIVATED! ✓✓✓"));
        return;
    }

    // ★ MÉTHODE 2: Via FindComponentByClass (fallback) ★
    UE_LOG(LogTemp, Warning, TEXT("Trying FindComponentByClass..."));
    CombatHandler = Character->FindComponentByClass<UCombatHandler>();
    if (CombatHandler)
    {
        UE_LOG(LogTemp, Warning, TEXT("✓ CombatHandler found via FindComponentByClass!"));
        CombatHandler->ActivateHitboxForCurrentFrame();
        UE_LOG(LogTemp, Error, TEXT("✓✓✓ HITBOX ACTIVATED! ✓✓✓"));
        return;
    }

    // ★ SI ON ARRIVE ICI, ON A UN PROBLÈME ★
    UE_LOG(LogTemp, Error, TEXT("✗✗✗ COMBAT HANDLER NOT FOUND! ✗✗✗"));

    // Debug: Lister TOUS les components
    TArray<UActorComponent*> Components;
    Character->GetComponents(Components);
    UE_LOG(LogTemp, Error, TEXT("Character has %d components:"), Components.Num());
    for (UActorComponent* Comp : Components)
    {
        UE_LOG(LogTemp, Error, TEXT("  - %s (%s)"),
            *Comp->GetName(),
            *Comp->GetClass()->GetName());
    }
}