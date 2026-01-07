// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "CombatSystemCore.generated.h"

// ============= ENUMS & STRUCTS =============

UENUM(BlueprintType)
enum class EComboState : uint8
{
	Idle,
	FirstAttack,
	SecondAttack,
	ThirdAttack,
	ChargedAttack,
	SpecialAttack,
	Parrying,
	Dodging,
	Stunned,
	Dead
};

UENUM(BlueprintType)
enum class EDamageType : uint8
{
	Physical,
	Fire,
	Ice,
	Lightning,
	Bleed,
	Stun
};

UENUM(BlueprintType)
enum class EWeaponType : uint8
{
	Axe,
	Sword,
	Spear,
	Shield,
	Unarmed
};

/**
 * Structure optimisée pour les données de combo
 */
USTRUCT(BlueprintType)
struct FComboData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName ComboID;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float BaseDamage = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float StaminaCost = 15.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float ExecutionTime = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Knockback = 500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EDamageType DamageType = EDamageType::Physical;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bCanCombo = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bCanBeInterrupted = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float ComboWindowDuration = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float StunDuration = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FVector> HitboxOffsets;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float HitboxRadius = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	UAnimMontage* AnimationMontage;
};

/**
 * Structure optimisée pour les données de dégâts
 */
USTRUCT(BlueprintType)
struct FDamageData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	float BaseDamage = 0.0f;

	UPROPERTY(BlueprintReadWrite)
	float ModifiedDamage = 0.0f;

	UPROPERTY(BlueprintReadWrite)
	EDamageType DamageType = EDamageType::Physical;

	UPROPERTY(BlueprintReadWrite)
	AActor* DamageCauser = nullptr;

	UPROPERTY(BlueprintReadWrite)
	FVector HitLocation = FVector::ZeroVector;

	UPROPERTY(BlueprintReadWrite)
	FVector HitDirection = FVector::ZeroVector;

	UPROPERTY(BlueprintReadWrite)
	float Knockback = 0.0f;

	UPROPERTY(BlueprintReadWrite)
	float StunDuration = 0.0f;

	UPROPERTY(BlueprintReadWrite)
	bool bCriticalHit = false;

	UPROPERTY(BlueprintReadWrite)
	float CriticalMultiplier = 1.0f;

	// Calcul rapide du dégât final
	FORCEINLINE float GetFinalDamage() const
	{
		return bCriticalHit ? ModifiedDamage * CriticalMultiplier : ModifiedDamage;
	}
};

/**
 * Structure pour les statistiques de combat
 */
USTRUCT(BlueprintType)
struct FCombatStats
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float MaxHealth = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float CurrentHealth = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float MaxStamina = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float CurrentStamina = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float AttackPower = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float DefensePower = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float CriticalChance = 0.15f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float CriticalDamage = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float StaminaRegenRate = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float FireResistance = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float IceResistance = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float LightningResistance = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float BleedResistance = 0.0f;

	FORCEINLINE bool IsAlive() const { return CurrentHealth > 0.0f; }
	FORCEINLINE bool HasStamina(float Required) const { return CurrentStamina >= Required; }
	FORCEINLINE float GetHealthPercent() const { return CurrentHealth / MaxHealth; }
	FORCEINLINE float GetStaminaPercent() const { return CurrentStamina / MaxStamina; }
};

/**
 * Classe core du système de combat
 */
UCLASS(Blueprintable, BlueprintType)
class TESTGAME_API UCombatSystemCore : public UObject
{
	GENERATED_BODY()

public:
	UCombatSystemCore();

	// ============= INITIALISATION =============

	UFUNCTION(BlueprintCallable, Category = "Combat|Initialization")
	void InitializeCombatStats(const FCombatStats& InStats);

	// ============= GESTION DES DÉGÂTS =============

	UFUNCTION(BlueprintCallable, Category = "Combat|Damage")
	void ApplyDamage(FDamageData& DamageData);

	UFUNCTION(BlueprintCallable, Category = "Combat|Damage")
	float CalculateDamageModifier(EDamageType DamageType, float DefenseValue);

	UFUNCTION(BlueprintCallable, Category = "Combat|Damage")
	bool RollCriticalHit(float CriticalChance);

	// ============= GESTION DE LA STAMINA =============

	UFUNCTION(BlueprintCallable, Category = "Combat|Stamina")
	bool TryConsumeStamina(float Amount);

	UFUNCTION(BlueprintCallable, Category = "Combat|Stamina")
	void RegenerateStamina(float DeltaTime);

	UFUNCTION(BlueprintCallable, Category = "Combat|Stamina")
	void SetStaminaRegenDelay(float Delay);

	// ============= GETTERS =============

	UFUNCTION(BlueprintPure, Category = "Combat|Stats")
	FCombatStats GetCombatStats() const
	{
		return CombatStats;
	}

	UFUNCTION(BlueprintPure, Category = "Combat|Stats")
	FORCEINLINE float GetCurrentHealth() const { return CombatStats.CurrentHealth; }

	UFUNCTION(BlueprintPure, Category = "Combat|Stats")
	FORCEINLINE float GetMaxHealth() const { return CombatStats.MaxHealth; }

	UFUNCTION(BlueprintPure, Category = "Combat|Stats")
	FORCEINLINE float GetCurrentStamina() const { return CombatStats.CurrentStamina; }

	UFUNCTION(BlueprintPure, Category = "Combat|Stats")
	FORCEINLINE float GetMaxStamina() const { return CombatStats.MaxStamina; }

	UFUNCTION(BlueprintPure, Category = "Combat|Stats")
	FORCEINLINE bool IsAlive() const { return CombatStats.IsAlive(); }

protected:
	UPROPERTY(VisibleAnywhere, Category = "Combat|Stats")
	FCombatStats CombatStats;

	UPROPERTY(VisibleAnywhere, Category = "Combat|Internal")
	float StaminaRegenDelay = 0.0f;

	UPROPERTY(EditAnywhere, Category = "Combat|Balance")
	float BaseStaminaRegenDelay = 0.3f;

	// Cache pour optimisation
	UPROPERTY(VisibleAnywhere, Category = "Combat|Cache")
	float CachedCritChance = 0.15f;

	UPROPERTY(VisibleAnywhere, Category = "Combat|Cache")
	float CachedAttackPower = 1.0f;

	virtual void BeginDestroy() override;
};