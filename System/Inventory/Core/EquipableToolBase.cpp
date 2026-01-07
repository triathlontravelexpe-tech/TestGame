// Fill out your copyright notice in the Description page of Project Settings.


#include "System/Inventory/Core/EquipableToolBase.h"
#include "Player/AdventureCharacter.h"

AEquipableToolBase::AEquipableToolBase()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	// Create this tool's mesh component
	ToolMeshComponent = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("ToolMesh"));
	check(ToolMeshComponent != nullptr);
	RootComponent = ToolMeshComponent;

}

// Called when the game starts or when spawned
void AEquipableToolBase::BeginPlay()
{
	Super::BeginPlay();

}

void AEquipableToolBase::Use()
{
}

void AEquipableToolBase::BindInputAction(const UInputAction* ActionToBind)
{
}

// Called every frame
void AEquipableToolBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

