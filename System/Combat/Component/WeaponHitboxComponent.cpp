// Fill out your copyright notice in the Description page of Project Settings.


#include "System/Combat/Component/WeaponHitboxComponent.h"

UWeaponHitboxComponent::UWeaponHitboxComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.016f;
}

void UWeaponHitboxComponent::BeginPlay()
{
	Super::BeginPlay();

	// Récupérer le mesh du propriétaire
	AActor* Owner = GetOwner();
	if (Owner)
	{
		OwnerMesh = Owner->FindComponentByClass<USkeletalMeshComponent>();
		if (!OwnerMesh)
		{
			UE_LOG(LogTemp, Error, TEXT("WeaponHitboxComponent: No SkeletalMeshComponent found on owner!"));
		}
	}
}

void UWeaponHitboxComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	// Code ici
}

void UWeaponHitboxComponent::EnableHitbox()
{
	bHitboxActive = true;
	LastWeaponPosition = GetWeaponTipLocation();
	CurrentWeaponPosition = LastWeaponPosition;
}

void UWeaponHitboxComponent::DisableHitbox()
{
	bHitboxActive = false;
}

void UWeaponHitboxComponent::RefreshHitboxPosition()
{
	if (!OwnerMesh)
	{
		return;
	}

	LastWeaponPosition = CurrentWeaponPosition;
	CurrentWeaponPosition = GetWeaponTipLocation();
}

FVector UWeaponHitboxComponent::GetWeaponTipLocation() const
{
	if (!OwnerMesh)
	{
		return FVector::ZeroVector;
	}

	return OwnerMesh->GetSocketLocation(WeaponSocketName);
}