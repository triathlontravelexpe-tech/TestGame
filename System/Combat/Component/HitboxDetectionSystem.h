// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "System/Combat/Core/CombatSystemCore.h"
#include "HitboxDetectionSystem.generated.h"

class AAdventureCharacter;
class UCombatHandler;

/**
 * Hitbox actif pour une attaque en cours
 */
USTRUCT()
struct FActiveHitbox
{
	GENERATED_BODY()

	FVector Center = FVector::ZeroVector;
	float Radius = 100.0f;
	float HalfHeight = 100.0f;
	FRotator Rotation = FRotator::ZeroRotator;
	bool bIsCapsule = false;

	// Optimisation : cache les hits pour éviter les doubles coups
	TSet<AActor*> AlreadyHitActors;

	// Durée active de la hitbox
	float RemainingLifetime = 0.2f;
};

/**
 * Système de détection de collision ultra-optimisé
 * Utilise des requêtes Unreal Engine natives pour minimiser le coût CPU
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class TESTGAME_API UHitboxDetectionSystem : public UActorComponent
{
	GENERATED_BODY()

public:
	UHitboxDetectionSystem();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// ============= HITBOX CREATION =============

	UFUNCTION(BlueprintCallable, Category = "Hitbox|Creation")
	void CreateSphereHitbox(FVector Center, float Radius, float Duration, const FComboData& AttackData);

	UFUNCTION(BlueprintCallable, Category = "Hitbox|Creation")
	void CreateCapsuleHitbox(FVector Start, FVector End, float Radius, float Duration, const FComboData& AttackData);

	UFUNCTION(BlueprintCallable, Category = "Hitbox|Creation")
	void CreateBoxHitbox(FVector Center, FVector Extents, float Duration, const FComboData& AttackData);

	// ============= DETECTION & CALLBACKS =============

	DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnHitboxHit, AActor*, HitActor, FVector&, HitLocation, FDamageData&, DamageData);

	UPROPERTY(BlueprintAssignable, Category = "Hitbox|Events")
	FOnHitboxHit OnHitboxHit;

	// ============= GETTERS =============

	UFUNCTION(BlueprintPure, Category = "Hitbox|Info")
	int32 GetActiveHitboxCount() const { return ActiveHitboxes.Num(); }

	UFUNCTION(BlueprintCallable, Category = "Hitbox|Cleanup")
	void ClearAllHitboxes();

	void SetDebugVisualize(bool bEnable)
	{
		bDebugVisualizeHitboxes = bEnable;
	}

protected:
	// ============= REFERENCES =============

	UPROPERTY(VisibleAnywhere, Category = "Hitbox|References")
	TObjectPtr<AAdventureCharacter> OwnerCharacter;

	UPROPERTY(VisibleAnywhere, Category = "Hitbox|References")
	TObjectPtr<UCombatHandler> CombatHandler;

	// ============= ACTIVE HITBOXES =============

	UPROPERTY(VisibleAnywhere, Category = "Hitbox|State")
	TArray<FActiveHitbox> ActiveHitboxes;

	// ============= CONFIGURATION =============

	UPROPERTY(EditAnywhere, Category = "Hitbox|Config")
	bool bDebugVisualizeHitboxes = false;

	UPROPERTY(EditAnywhere, Category = "Hitbox|Config")
	float DebugHitboxDuration = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hitbox|Config")
	TEnumAsByte<ECollisionChannel> TraceChannel = ECC_Pawn;

	// ============= PERFORMANCE =============

	UPROPERTY(EditAnywhere, Category = "Hitbox|Performance")
	int32 MaxConcurrentHitboxes = 10;

	UPROPERTY(EditAnywhere, Category = "Hitbox|Performance")
	bool bUseMultilineTraces = true;

	// ============= INTERNAL FUNCTIONS =============

private:
	void UpdateHitboxes(float DeltaTime);
	void PerformHitDetection(FActiveHitbox& Hitbox, FComboData& AttackData);
	void ProcessHit(AActor* HitActor, FVector& HitLocation, FComboData& AttackData);

	// Utilitaires de détection
	bool SphereTrace(const FVector& Center, float Radius, TArray<FHitResult>& OutHits) const;
	bool CapsuleTrace(const FVector& Start, const FVector& End, float Radius, TArray<FHitResult>& OutHits) const;
	bool BoxTrace(const FVector& Center, const FVector& Extents, const FRotator& Rotation, TArray<FHitResult>& OutHits) const;

	// Cache pour l'attaque actuelle
	FComboData CachedAttackData;
	int32 CachedHitboxIndex = -1;
};