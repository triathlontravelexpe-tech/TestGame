// Fill out your copyright notice in the Description page of Project Settings.


#include "System/Inventory/Equipment/HelmetBase.h"
#include "Particles/ParticleSystemComponent.h"
#include "Player/AdventureCharacter.h"

AHelmetBase::AHelmetBase()
{
    PrimaryActorTick.bCanEverTick = false;

    // Créer le composant d'effets (optionnel)
    HelmetEffects = CreateDefaultSubobject<UParticleSystemComponent>(TEXT("HelmetEffects"));
    if (HelmetEffects && ToolMeshComponent)
    {
        HelmetEffects->SetupAttachment(ToolMeshComponent);
    }
}

void AHelmetBase::BeginPlay()
{
    Super::BeginPlay();

    if (OwningCharacter)
    {
        // Appliquer les bonus au personnage
        ApplyHelmetBonuses();

        // Déclencher l'événement Blueprint
        OnHelmetEquipped();

        GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Green,
            FString::Printf(TEXT("Helmet equipped! +%.0f Armor, %.0f%% Damage Reduction"),
                ArmorBonus, DamageReduction * 100.0f));
    }
}

void AHelmetBase::ApplyHelmetBonuses()
{
    if (!OwningCharacter)
        return;

    // Ici vous pouvez ajouter la logique d'application des bonus
    // Exemples :
    // - Augmenter la santé max du personnage
    // - Augmenter la défense
    // - Modifier la vitesse
    // - Appliquer des buffs

    // Pour l'instant, on affiche juste un message
    GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Yellow,
        TEXT("Helmet bonuses applied!"));
}

void AHelmetBase::RemoveHelmetBonuses()
{
    if (!OwningCharacter)
        return;

    // Retirer les bonus quand le helmet est enlevé
    GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Yellow,
        TEXT("Helmet bonuses removed!"));
}