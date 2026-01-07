// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "System/Health/Component/BaseHealthComponent.h"
#include "EnemyHealthComponent.generated.h"

class AEnemyAICombat;

UENUM(BlueprintType)
enum class EEnemyDeathState : uint8
{
	Alive = 0,
	Dying = 1,
	Dead = 2
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnStatusEffectApplied, EStatusEffect, EffectType);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnStatusEffectRemoved, EStatusEffect, EffectType, bool, bWasCompleted);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class TESTGAME_API UEnemyHealthComponent : public UBaseHealthComponent
{
	GENERATED_BODY()

public:
	UEnemyHealthComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// ============= STATUS EFFECTS =============
	UPROPERTY(BlueprintReadWrite, Category = "StatusEffects")
	bool bIsBleeding = false;

	UPROPERTY(BlueprintReadWrite, Category = "StatusEffects")
	float BleedDamagePerSecond = 5.0f;

	UPROPERTY(BlueprintReadWrite, Category = "StatusEffects")
	float BleedDuration = 10.0f;

	UPROPERTY(BlueprintReadWrite, Category = "StatusEffects")
	bool bIsBurning = false;

	UPROPERTY(BlueprintReadWrite, Category = "StatusEffects")
	float BurnDamagePerSecond = 3.0f;

	UPROPERTY(BlueprintReadWrite, Category = "StatusEffects")
	float BurnDuration = 8.0f;

	UPROPERTY(BlueprintReadWrite, Category = "StatusEffects")
	bool bIsFrozen = false;

	UPROPERTY(BlueprintReadWrite, Category = "StatusEffects")
	float FreezeDuration = 3.0f;

	// ============= FINISHER =============
	UPROPERTY(BlueprintReadWrite, Category = "Finisher")
	bool bCanBeFinished = false;

	UPROPERTY(BlueprintReadWrite, Category = "Finisher")
	float FinisherHealthThreshold = 0.2f;  // Finishable si < 20% health

	// Animation de finisher
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
	class UAnimMontage* FinisherMontage;

	// ============= EVENTS =============
	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnStatusEffectApplied OnStatusEffectApplied;

	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnStatusEffectRemoved OnStatusEffectRemoved;

	// ============= FUNCTIONS =============
	UFUNCTION(BlueprintCallable, Category = "StatusEffects")
	void ApplyBleed(float DPS, float Duration);

	UFUNCTION(BlueprintCallable, Category = "StatusEffects")
	void ApplyBurn(float DPS, float Duration);

	UFUNCTION(BlueprintCallable, Category = "StatusEffects")
	void ApplyFreeze(float Duration);

	UFUNCTION(BlueprintCallable, Category = "StatusEffects")
	void RemoveAllStatusEffects();

	UFUNCTION(BlueprintCallable, Category = "Finisher")
	bool CanBeFinishedNow() const;

	UFUNCTION(BlueprintCallable, Category = "Finisher")
	void ExecuteFinisher(AActor* Finisher, float FinisherDamage);

protected:
	UPROPERTY()
	AEnemyAICombat* OwnerEnemy;

	// Timers pour les effets
	float BleedTimer = 0.0f;
	float BurnTimer = 0.0f;
	float FreezeTimer = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "State")
	EEnemyDeathState DeathState = EEnemyDeathState::Alive;

	virtual void TakeDamage_Implementation(float DamageAmount, AActor* DamageCauser, EStaggerType StaggerType) override;
	virtual void ApplyStagger_Implementation(EStaggerType Type, float Duration) override;

	virtual void OnDeath(AActor* KilledBy) override;
	virtual void OnTakeDamage(float DamageAmount, AActor* DamageCauser) override;
	virtual void OnHealthStateChange(EHealthState NewState) override;

	void UpdateStatusEffects(float DeltaTime);
	void ApplyBleedDamage(float DeltaTime);
	void ApplyBurnDamage(float DeltaTime);
	void UpdateFreezeState(float DeltaTime);
	void PlayStaggerAnimation(EStaggerType Type);
	void PlayDeathAnimation();
	void NotifyQuestOfDeath(AActor* KilledBy);
};