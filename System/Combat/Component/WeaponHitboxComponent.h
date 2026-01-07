// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "System/Combat/Core/CombatSystemCore.h"
#include "WeaponHitboxComponent.generated.h"

class AAdventureCharacter;
class UCombatHandler;

/**
 * Composant attaché aux armes pour gérer les hitboxes d'attaque
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class TESTGAME_API UWeaponHitboxComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UWeaponHitboxComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(
		float DeltaTime,
		ELevelTick TickType,
		FActorComponentTickFunction* ThisTickFunction
	) override;

	// ============= SOCKET MANAGEMENT =============

	UFUNCTION(BlueprintCallable, Category = "WeaponHitbox")
	void SetWeaponSocket(FName SocketName) { WeaponSocketName = SocketName; }

	UFUNCTION(BlueprintCallable, Category = "WeaponHitbox")
	void EnableHitbox();

	UFUNCTION(BlueprintCallable, Category = "WeaponHitbox")
	void DisableHitbox();

	UFUNCTION(BlueprintCallable, Category = "WeaponHitbox")
	void RefreshHitboxPosition();

	// ============= GETTERS =============

	UFUNCTION(BlueprintPure, Category = "WeaponHitbox")
	bool IsHitboxActive() const { return bHitboxActive; }

	UFUNCTION(BlueprintPure, Category = "WeaponHitbox")
	FVector GetWeaponTipLocation() const;

protected:
	UPROPERTY(EditAnywhere, Category = "WeaponHitbox")
	FName WeaponSocketName = FName("WeaponTip");

	UPROPERTY(EditAnywhere, Category = "WeaponHitbox")
	float HitboxRadius = 50.0f;

	UPROPERTY(EditAnywhere, Category = "WeaponHitbox")
	float HitboxLength = 150.0f;

	UPROPERTY(VisibleAnywhere, Category = "WeaponHitbox")
	bool bHitboxActive = false;

	UPROPERTY(VisibleAnywhere, Category = "WeaponHitbox")
	FVector LastWeaponPosition = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, Category = "WeaponHitbox")
	FVector CurrentWeaponPosition = FVector::ZeroVector;

	// Cache pour éviter les lookups répétés
	TObjectPtr<USkeletalMeshComponent> OwnerMesh;
	FName CachedSocketName;
};