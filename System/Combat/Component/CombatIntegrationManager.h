// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "System/Combat/Component/HitboxDetectionSystem.h"
#include "System/Combat/Component/CombatHandler.h"
#include "System/Combat/Core/CombatSystemCore.h"
#include "CombatIntegrationManager.generated.h"


class AAdventureCharacter;
class AEquipableToolBase;
class AEnemyAICombat;

/**
 * Manager central qui intègre tous les systèmes de combat
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class TESTGAME_API UCombatIntegrationManager : public UActorComponent
{
	GENERATED_BODY()

public:
	UCombatIntegrationManager();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void SetupPlayerInputComponent(class UEnhancedInputComponent* EnhancedInputComponent);

	// ============= INITIALIZATION =============

	UFUNCTION(BlueprintCallable, Category = "CombatIntegration|Setup")
	void InitializeCombatSystem(ACharacter* InCharacter);

	UFUNCTION(BlueprintCallable, Category = "CombatIntegration|Setup")
	void SetupCombatInput();

	// ============= ATTACK INPUT =============

	UFUNCTION()
	void OnLightAttackPressed();

	UFUNCTION()
	void OnLightAttackReleased();

	UFUNCTION()
	void OnHeavyAttackPressed();

	UFUNCTION()
	void OnHeavyAttackReleased();

	UFUNCTION()
	void OnSpecialAttackPressed();

	UFUNCTION()
	void OnParryPressed();

	UFUNCTION()
	void OnDodgePressed();

	// ============= COMBO ATTACKS DEFINITION =============

	UFUNCTION(BlueprintCallable, Category = "CombatIntegration|Combos")
	void InitializeComboSystem();

	UFUNCTION(BlueprintCallable, Category = "CombatIntegration|Combos")
	void RegisterComboAttack(EComboState ComboState, const FComboData& AttackData);

	UFUNCTION(BlueprintPure, Category = "CombatIntegration|Combos")
	FComboData GetComboAttackData(EComboState ComboState) const;

	// ============= WEAPON MANAGEMENT =============

	UFUNCTION(BlueprintCallable, Category = "CombatIntegration|Weapon")
	void OnWeaponEquipped(AEquipableToolBase* NewWeapon);

	UFUNCTION(BlueprintCallable, Category = "CombatIntegration|Weapon")
	void OnWeaponUnequipped();

	UFUNCTION(BlueprintPure, Category = "CombatIntegration|Weapon")
	AEquipableToolBase* GetCurrentWeapon() const { return CurrentWeapon; }

	// ============= TARGET MANAGEMENT =============

	UFUNCTION(BlueprintCallable, Category = "CombatIntegration|Targeting")
	void AcquireTarget(AEnemyAICombat* NewTarget);

	UFUNCTION(BlueprintCallable, Category = "CombatIntegration|Targeting")
	void LoseTarget();

	UFUNCTION(BlueprintCallable, Category = "CombatIntegration|Targeting")
	void SwitchTarget(AEnemyAICombat* NewTarget);

	UFUNCTION(BlueprintCallable, Category = "CombatIntegration|Targeting")
	AEnemyAICombat* FindNearestEnemy(float SearchRadius = 2000.0f);

	UFUNCTION(BlueprintPure, Category = "CombatIntegration|Targeting")
	AEnemyAICombat* GetCurrentTarget() const { return CurrentTarget; }

	UFUNCTION(BlueprintPure, Category = "CombatIntegration|Targeting")
	bool HasTarget() const { return CurrentTarget != nullptr; }

	// ============= GETTERS =============

	UFUNCTION(BlueprintPure, Category = "CombatIntegration|Info")
	FORCEINLINE UCombatSystemCore* GetCombatCore() const { return CombatCore; }

	UFUNCTION(BlueprintPure, Category = "CombatIntegration|Info")
	FORCEINLINE UCombatHandler* GetCombatHandler() const { return CombatHandler; }

	UFUNCTION(BlueprintPure, Category = "CombatIntegration|Info")
	FORCEINLINE UHitboxDetectionSystem* GetHitboxSystem() const { return HitboxSystem; }

	// ============= DEBUG =============

	UFUNCTION(BlueprintCallable, Category = "CombatIntegration|Debug")
	void ToggleDebugMode();

	UFUNCTION(BlueprintCallable, Category = "CombatIntegration|Debug")
	void PrintCombatStats() const;

	// ============= COMPONENTS =============

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CombatIntegration|Components")
	TObjectPtr<UCombatSystemCore> CombatCore;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CombatIntegration|Components")
	TObjectPtr<UCombatHandler> CombatHandler;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CombatIntegration|Components")
	TObjectPtr<UHitboxDetectionSystem> HitboxSystem;

protected:

	// ============= REFERENCES =============

	UPROPERTY(VisibleAnywhere, Category = "CombatIntegration|References")
	ACharacter* PlayerCharacter;

	UPROPERTY(VisibleAnywhere, Category = "CombatIntegration|References")
	TObjectPtr<AEquipableToolBase> CurrentWeapon;

	UPROPERTY(VisibleAnywhere, Category = "CombatIntegration|References")
	TObjectPtr<AEnemyAICombat> CurrentTarget;

	// ============= COMBAT DEFINITIONS =============

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CombatIntegration|Combos")
	TMap<EComboState, FComboData> ComboAttacks;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CombatIntegration|Balance")
	FCombatStats DefaultPlayerStats;

	// ============= INPUT TRACKING =============

	UPROPERTY(VisibleAnywhere, Category = "CombatIntegration|Input")
	bool bLightAttackHeld = false;

	UPROPERTY(VisibleAnywhere, Category = "CombatIntegration|Input")
	bool bHeavyAttackHeld = false;

	UPROPERTY(VisibleAnywhere, Category = "CombatIntegration|Input")
	float LightAttackHoldTime = 0.0f;

	UPROPERTY(VisibleAnywhere, Category = "CombatIntegration|Input")
	float HeavyAttackHoldTime = 0.0f;

	// ============= DEBUG =============

	UPROPERTY(VisibleAnywhere, Category = "CombatIntegration|Debug")
	bool bDebugMode = false;

	// ============= INTERNAL FUNCTIONS =============

private:
	void CreateDefaultComboAttacks();
	void SetupInputCallbacks();
	void UpdateAttackHoldTime(float DeltaTime);
};