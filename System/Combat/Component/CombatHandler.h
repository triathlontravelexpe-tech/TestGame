// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "System/Combat/Core/CombatSystemCore.h"
#include "CombatHandler.generated.h"

class AAdventureCharacter;
class AEnemyAICombat;
class UHitboxDetectionSystem;
class UAnimMontage;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnComboChanged, EComboState, OldState, EComboState, NewState, const FComboData&, ComboData);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnDamageApplied, float, DamageAmount, const FDamageData&, DamageInfo);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnStaminaChanged, float, NewStamina);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnComboHit, AActor*, HitTarget, const FDamageData&, DamageData);

/**
 * Gère la logique de combo et d'attaque en temps réel
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class TESTGAME_API UCombatHandler : public UActorComponent
{
	GENERATED_BODY()

public:
	UCombatHandler();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// ============= DELEGATES =============
	UPROPERTY(BlueprintAssignable, Category = "Combat|Events")
	FOnComboChanged OnComboChanged;

	UPROPERTY(BlueprintAssignable, Category = "Combat|Events")
	FOnDamageApplied OnDamageApplied;

	UPROPERTY(BlueprintAssignable, Category = "Combat|Events")
	FOnStaminaChanged OnStaminaChanged;

	UPROPERTY(BlueprintAssignable, Category = "Combat|Events")
	FOnComboHit OnComboHit;

	// ============= INITIALIZATION =============

	UFUNCTION(BlueprintCallable, Category = "Combat|Setup")
	void SetupCombatHandler(ACharacter* InCharacter, UCombatSystemCore* InCombatCore);

	// ============= COMBO MANAGEMENT =============

	UFUNCTION(BlueprintCallable, Category = "Combat|Combo")
	void TryStartAttack(EComboState RequestedCombo);

	UFUNCTION(BlueprintCallable, Category = "Combat|Combo")
	void TryCombo(EComboState NextCombo);

	UFUNCTION(BlueprintCallable, Category = "Combat|Combo")
	void CancelCombo();

	UFUNCTION(BlueprintCallable, Category = "Combat|Combo")
	void OnComboAnimationEnd();

	UFUNCTION(BlueprintCallable, Category = "Combat|Combo")
	bool CanCombo() const;

	UFUNCTION(BlueprintCallable, Category = "Combat|Combo")
	void CreateAttackHitboxes(const FComboData& AttackData);

	UFUNCTION(BlueprintCallable, Category = "Combat|Combo")
	void ClearAllHitboxes();

	UFUNCTION(BlueprintPure, Category = "Combat|Combo")
	EComboState GetCurrentComboState() const { return CurrentComboState; }

	// ============= ATTACK EXECUTION =============

	UFUNCTION(BlueprintCallable, Category = "Combat|Attack")
	void ExecuteAttack(const FComboData& AttackData);

	UFUNCTION(BlueprintCallable, Category = "Combat|Attack")
	void PerformHitDetection(const FComboData& AttackData);

	// Callback pour les hitboxes
	UFUNCTION(BlueprintCallable, Category = "Combat|Attack")
	void OnHitDetected(AActor* HitTarget, FVector& HitLocation, FDamageData& DamageData);

	// ============= CHARGED ATTACKS =============

	UFUNCTION(BlueprintCallable, Category = "Combat|ChargedAttack")
	void StartChargeAttack();

	UFUNCTION(BlueprintCallable, Category = "Combat|ChargedAttack")
	void UpdateChargeAttack(float DeltaTime);

	UFUNCTION(BlueprintCallable, Category = "Combat|ChargedAttack")
	void ReleaseChargeAttack();

	UFUNCTION(BlueprintPure, Category = "Combat|ChargedAttack")
	float GetChargeProgress() const { return CurrentChargeAmount / MaxChargeAmount; }

	// ============= DEFENSE & PARRY =============

	UFUNCTION(BlueprintCallable, Category = "Combat|Defense")
	bool TryParry(const FDamageData& IncomingDamage);

	UFUNCTION(BlueprintCallable, Category = "Combat|Defense")
	void OnParrySuccess(AActor* Attacker, const FDamageData& DamageData);

	UFUNCTION(BlueprintCallable, Category = "Combat|Defense")
	bool TryDodge();

	UFUNCTION(BlueprintCallable, Category = "Combat|Defense")
	void OnDodgeStart();

	UFUNCTION(BlueprintCallable, Category = "Combat|Defense")
	void OnDodgeEnd();

	// ============= GETTERS =============

	UFUNCTION(BlueprintPure, Category = "Combat|Info")
	bool IsInCombat() const { return CurrentComboState != EComboState::Idle; }

	UFUNCTION(BlueprintPure, Category = "Combat|Info")
	bool CanAttack() const;

	UFUNCTION(BlueprintPure, Category = "Combat|Info")
	float GetComboWindowTimeRemaining() const;

	UFUNCTION(BlueprintPure, Category = "Combat|Info")
	FORCEINLINE UCombatSystemCore* GetCombatCore() const { return CombatCore; }

	UFUNCTION(BlueprintPure, Category = "Combat|Info")
	FORCEINLINE class UHitboxDetectionSystem* GetHitboxSystem() const { return HitboxSystem; }

	UFUNCTION(BlueprintPure, Category = "Combat|Combo")
	FComboData GetComboData(EComboState ComboState) const;

	// ============= Animation =============

	void ActivateHitboxForCurrentFrame();
	void DeactivateHitbox();

	bool PlayAttackMontage(EComboState ComboState);
	void StopCurrentMontage();
	bool PlayChargeMontage();
	void StopChargeMontage();
	bool PlayChargedAttackReleaseMontage();
	void PlayDodgeAnimation();

	// ============= Effets visuels =============

	UPROPERTY(EditDefaultsOnly, Category = "Combat|VFX")
	UParticleSystem* SlashEffect;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|VFX")
	UParticleSystem* HitSparkEffect;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|VFX")
	UParticleSystem* CriticalHitEffect;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|VFX")
	TSubclassOf<UCameraShakeBase> HitCameraShake;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|VFX")
	TSubclassOf<UCameraShakeBase> CriticalHitCameraShake;

	// ============= Sons =============

	UPROPERTY(EditDefaultsOnly, Category = "Combat|Audio")
	USoundBase* SwingSound;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|Audio")
	USoundBase* HitSound;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|Audio")
	USoundBase* CriticalHitSound;

protected:
	// ============= REFERENCES =============

	UPROPERTY(VisibleAnywhere, Category = "Combat|References")
	TObjectPtr<AAdventureCharacter> OwnerCharacter;

	UPROPERTY(VisibleAnywhere, Category = "Combat|References")
	TObjectPtr<UCombatSystemCore> CombatCore;

	UPROPERTY(VisibleAnywhere, Category = "Combat|References")
	TObjectPtr<class UHitboxDetectionSystem> HitboxSystem;

	// ============= COMBO STATE =============

	UPROPERTY(VisibleAnywhere, Category = "Combat|State")
	EComboState CurrentComboState = EComboState::Idle;

	UPROPERTY(VisibleAnywhere, Category = "Combat|State")
	EComboState NextComboState = EComboState::Idle;

	UPROPERTY(VisibleAnywhere, Category = "Combat|State")
	FComboData CurrentComboData;

	UPROPERTY(VisibleAnywhere, Category = "Combat|State")
	FComboData CurrentExecutingAttack;

	UPROPERTY(VisibleAnywhere, Category = "Combat|State")
	TArray<AActor*> HitActorsThisAttack;

	// === NOUVEAU: Timestamp du début du combo ===
	UPROPERTY(VisibleAnywhere, Category = "Combat|State")
	float ComboStartTime = 0.0f;

	// ============= CHARGE STATE =============

	UPROPERTY(VisibleAnywhere, Category = "Combat|Charge")
	float CurrentChargeAmount = 0.0f;

	UPROPERTY(EditAnywhere, Category = "Combat|Charge")
	float MaxChargeAmount = 100.0f;

	UPROPERTY(EditAnywhere, Category = "Combat|Charge")
	float ChargeRate = 50.0f;

	UPROPERTY(EditAnywhere, Category = "Combat|Charge")
	float MinChargeForRelease = 30.0f;

	UPROPERTY(VisibleAnywhere, Category = "Combat|Charge")
	bool bIsCharging = false;

	// ============= DODGE STATE =============

	UPROPERTY(VisibleAnywhere, Category = "Combat|Dodge")
	bool bIsDodging = false;

	// === NOUVEAU: Invulnérabilité pendant le dodge ===
	UPROPERTY(VisibleAnywhere, Category = "Combat|Dodge")
	bool bIsInvulnerable = false;

	UPROPERTY(VisibleAnywhere, Category = "Combat|Dodge")
	float InvulnerabilityTimer = 0.0f;

	UPROPERTY(EditAnywhere, Category = "Combat|Dodge")
	float DodgeDuration = 0.5f;

	UPROPERTY(EditAnywhere, Category = "Combat|Dodge")
	float DodgeStaminaCost = 20.0f;

	UPROPERTY(EditAnywhere, Category = "Combat|Dodge")
	float DodgeDistance = 600.0f;

	UPROPERTY(VisibleAnywhere, Category = "Combat|Dodge")
	float DodgeTimer = 0.0f;

	// ============= PARRY STATE =============

	UPROPERTY(EditAnywhere, Category = "Combat|Parry")
	float ParryWindow = 0.3f;

	UPROPERTY(EditAnywhere, Category = "Combat|Parry")
	float ParryStaminaCost = 15.0f;

	UPROPERTY(EditAnywhere, Category = "Combat|Parry")
	float ParryCounterDamageMultiplier = 1.5f;

	UPROPERTY(VisibleAnywhere, Category = "Combat|Parry")
	bool bIsParrying = false;

	// ============= ANIMATION & TIMING =============

	UPROPERTY(EditAnywhere, Category = "Combat|Animation")
	TMap<EComboState, UAnimMontage*> AttackMontages;

	UPROPERTY(EditAnywhere, Category = "Combat|Animation")
	float AnimationPlayRate = 1.0f;

	// ============= Montages =============
	UPROPERTY()
	UAnimMontage* CurrentMontage;

	UPROPERTY()
	UAnimMontage* ChargeMontage;

	// Callbacks des montages
	UFUNCTION()
	void OnMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	UFUNCTION()
	void OnMontageBlendOut(UAnimMontage* Montage, bool bInterrupted);

	// ============= INTERNAL FUNCTIONS =============

	void UpdateComboWindow(float DeltaTime);
	void UpdateDodge(float DeltaTime);
	void ChangeComboState(EComboState NewState);
	void CacheComboData(const FComboData& InData);
	void PlayHitEffects(const FVector& HitLocation, bool bIsCritical);
	void PlaySwingEffect();
	void ApplyHitstop(float Duration);

	// ============= TIMERS =============

	FTimerHandle AttackTimerHandle;
	FTimerHandle ParryTimerHandle;

public:
	virtual void BeginDestroy() override;
};