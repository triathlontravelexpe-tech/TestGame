// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "System/Combat/Core/CombatSystemCore.h"
#include "EnemyCombatHandler.generated.h"

class AAdventureCharacter;
class AEnemyAICombat;
class UHitboxDetectionSystem;
class UAnimMontage;

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class TESTGAME_API UEnemyCombatHandler : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UEnemyCombatHandler();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// ============= INITIALIZATION =============

	UFUNCTION(BlueprintCallable, Category = "Combat|Setup")
	void SetupCombatHandlerEnemy(AEnemyAICombat* InEnemy, UCombatSystemCore* InCombatCore);

	// ============= COMBO MANAGEMENT =============

	UFUNCTION(BlueprintCallable, Category = "Combat|Combo")
	bool TryStartAttack(EComboState RequestedCombo);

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
	EComboState GetCurrentComboState() const { return CurrentCombo; }

	// ============= ATTACK EXECUTION =============

	UFUNCTION(BlueprintCallable, Category = "Combat|Attack")
	void ExecuteAttack(const FComboData& AttackData);

	UFUNCTION(BlueprintCallable, Category = "Combat|Attack")
	void PerformHitDetection(const FComboData& AttackData);

	// === NOUVELLE FONCTION : Callback pour les hitboxes ===
	// Signature adaptée au délégué: (AActor*, FVector, FDamageData)
	UFUNCTION()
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
	bool IsInCombat() const { return CurrentCombo != EComboState::Idle; }

	UFUNCTION(BlueprintPure, Category = "Combat|Info")
	bool CanAttack() const;

	UFUNCTION(BlueprintPure, Category = "Combat|Info")
	float GetComboWindowTimeRemaining() const;

	UFUNCTION(BlueprintPure, Category = "Combat|Info")
	FORCEINLINE UCombatSystemCore* GetCombatCore() const { return CombatCore; }

	// === NOUVELLE FONCTION : Getter pour HitboxSystem ===
	UFUNCTION(BlueprintPure, Category = "Combat|Info")
	FORCEINLINE class UHitboxDetectionSystem* GetHitboxSystem() const { return HitboxSystem; }

	// === NOUVELLE FONCTION : Récupérer les données de combo ===
	UFUNCTION(BlueprintPure, Category = "Combat|Combo")
	FComboData GetComboData(EComboState ComboState) const;

protected:
	// ============= REFERENCES =============

	UPROPERTY(VisibleAnywhere, Category = "Combat|References")
	TObjectPtr<AEnemyAICombat> OwnerEnemy;

	UPROPERTY(VisibleAnywhere, Category = "Combat|References")
	TObjectPtr<UCombatSystemCore> CombatCore;

	// === NOUVELLE RÉFÉRENCE : HitboxDetectionSystem ===
	UPROPERTY(VisibleAnywhere, Category = "Combat|References")
	TObjectPtr<class UHitboxDetectionSystem> HitboxSystem;

	// ============= COMBO STATE =============

	UPROPERTY(VisibleAnywhere, Category = "Combat|State")
	EComboState CurrentCombo = EComboState::Idle;

	UPROPERTY(VisibleAnywhere, Category = "Combat|State")
	EComboState NextComboState = EComboState::Idle;

	UPROPERTY(VisibleAnywhere, Category = "Combat|State")
	float ComboWindowTimer = 0.0f;

	UPROPERTY(VisibleAnywhere, Category = "Combat|State")
	FComboData CurrentComboData;

	UPROPERTY(VisibleAnywhere, Category = "Combat|State")
	float AttackCooldownTimer = 0.0f;

	// === NOUVELLE VARIABLE : Attaque en cours d'exécution ===
	UPROPERTY(VisibleAnywhere, Category = "Combat|State")
	FComboData CurrentExecutingAttack;

	// === NOUVELLE VARIABLE : Tracking des ennemis hités ===
	UPROPERTY(VisibleAnywhere, Category = "Combat|State")
	TArray<AActor*> HitActorsThisAttack;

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
	TMap<EComboState, UAnimMontage*> ComboAnimations;

	UPROPERTY(EditAnywhere, Category = "Combat|Animation")
	float AnimationPlayRate = 1.0f;

	// ============= INTERNAL FUNCTIONS =============

	void UpdateComboWindow(float DeltaTime);
	void UpdateDodge(float DeltaTime);
	void ChangeComboState(EComboState NewState);
	void CacheComboData(const FComboData& InData);

	// ============= Montage =============

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
	class UAnimMontage* ParryMontage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
	class UAnimMontage* DodgeMontage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
	class UAnimMontage* AttackMontageLight;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
	class UAnimMontage* AttackMontageHeavy;

	// ============= TIMERS =============

	FTimerHandle ComboWindowTimerHandle;
	FTimerHandle ExecutionTimerHandle;
	FTimerHandle DodgeTimerHandle;

	// === NOUVEAU TIMER : Pour la parade ===
	FTimerHandle ParryTimerHandle;		
};