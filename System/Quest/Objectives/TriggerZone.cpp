// TriggerZone.cpp
#include "System/Quest/Objectives/TriggerZone.h"
#include "Components/BoxComponent.h"
#include "Player/AdventureCharacter.h"
#include "System/Quest/Core/QuestHelper.h"

ATriggerZone::ATriggerZone()
{
    PrimaryActorTick.bCanEverTick = false;

    // Créer la collision
    TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
    SetRootComponent(TriggerBox);
    TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    TriggerBox->SetGenerateOverlapEvents(true);
    TriggerBox->SetCollisionObjectType(ECC_WorldStatic);
    TriggerBox->SetCollisionResponseToAllChannels(ECR_Ignore);
    TriggerBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
}

void ATriggerZone::BeginPlay()
{
    Super::BeginPlay();

    // Bind à l'événement de collision
    TriggerBox->OnComponentBeginOverlap.AddDynamic(
        this,
        &ATriggerZone::OnBeginOverlap);
}

void ATriggerZone::OnBeginOverlap(
    UPrimitiveComponent* OverlappedComponent,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComp,
    int32 OtherBodyIndex,
    bool bFromSweep,
    const FHitResult& SweepResult)
{
    AAdventureCharacter* Character = Cast<AAdventureCharacter>(OtherActor);
    if (!Character || QuestID == NAME_None || ObjectiveID == NAME_None)
    {
        return;
    }

    // Marquer comme exploré (100%)
    UQuestHelper::SetQuestProgress(
        Character,
        QuestID,
        ObjectiveID,
        1  // 1/1 = complet
    );

    // Afficher un message
    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Yellow,
            FString::Printf(TEXT("📍 Location Discovered!")));
    }
}