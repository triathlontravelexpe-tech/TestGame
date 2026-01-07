// ============================================================================
// FICHIER 1: BaseHealthComponent.h - VERSION CORRIGÉE
// ============================================================================

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BaseHealthComponent.generated.h"

// Énums partagés
UENUM(BlueprintType)
enum class EHealthState : uint8
{
	Healthy = 0,
	Damaged = 1,
	Critical = 2,
	Staggered = 3,
	Dead = 4
};

UENUM(BlueprintType)
enum class EStaggerType : uint8
{
	None = 0,
	Light = 1,
	Medium = 2,
	Heavy = 3,
	Unblockable = 4
};

UENUM(BlueprintType)
enum class EStatusEffect : uint8
{
	None = 0,
	Bleeding = 1,
	Burning = 2,
	Frozen = 3,
	Poisoned = 4
};

// Delegates - NOTE: Pas de OneParam, utiliser TwoParams avec dummy param si needed
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnHealthChanged, float, NewHealth, float, MaxHealth);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnArmorChanged, float, NewArmor, float, MaxArmor);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHealthStateChanged, EHealthState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnStaggerChanged, bool, bIsStaggered, EStaggerType, StaggerType);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnDamageTaken, float, DamageAmount, AActor*, DamageCauser);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDead, AActor*, KilledBy);

UCLASS(ClassGroup = (Combat), meta = (BlueprintSpawnableComponent))
class TESTGAME_API UBaseHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBaseHealthComponent();

	// ============= CORE HEALTH =============
	UPROPERTY(BlueprintReadWrite, Category = "Health")
	float Health = 100.0f;

	UPROPERTY(BlueprintReadWrite, Category = "Health")
	float MaxHealth = 100.0f;

	UPROPERTY(BlueprintReadWrite, Category = "Health")
	float HealthRegenRate = 5.0f;

	// ============= ARMOR SYSTEM =============
	UPROPERTY(BlueprintReadWrite, Category = "Armor")
	bool bHasArmor = false;

	UPROPERTY(BlueprintReadWrite, Category = "Armor")
	float Armor = 0.0f;

	UPROPERTY(BlueprintReadWrite, Category = "Armor")
	float MaxArmor = 50.0f;

	UPROPERTY(BlueprintReadWrite, Category = "Armor")
	float ArmorDamageMultiplier = 0.5f;

	UPROPERTY(BlueprintReadWrite, Category = "Armor")
	float ArmorRegenRate = 3.0f;

	UPROPERTY(BlueprintReadWrite, Category = "Armor")
	float ArmorRegenDelay = 2.0f;

	// ============= STAGGER SYSTEM =============
	UPROPERTY(BlueprintReadWrite, Category = "Stagger")
	float MaxStaggerAmount = 100.0f;

	UPROPERTY(BlueprintReadWrite, Category = "Stagger")
	float CurrentStaggerAmount = 0.0f;

	UPROPERTY(BlueprintReadWrite, Category = "Stagger")
	float StaggerRegenRate = 30.0f;

	UPROPERTY(BlueprintReadWrite, Category = "Stagger")
	float CriticalHealthThreshold = 0.3f;

	UPROPERTY(BlueprintReadWrite, Category = "Stagger")
	float DamagedHealthThreshold = 0.7f;

	// ============= EVENTS =============
	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnHealthChanged OnHealthChanged;

	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnArmorChanged OnArmorChanged;

	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnHealthStateChanged OnHealthStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnStaggerChanged OnStaggerChanged;

	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnDamageTaken OnDamageTaken;

	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnDead OnDead;

	// ============= VIRTUAL FUNCTIONS =============
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// Core functions - NativeEvent pour permettre l'override dans les enfants
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Health")
	void TakeDamage(float DamageAmount, AActor* DamageCauser, EStaggerType StaggerType);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Health")
	void ApplyHealing(float HealAmount);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Health")
	void ApplyStagger(EStaggerType Type, float Duration);

	// Health queries
	UFUNCTION(BlueprintCallable, Category = "Health")
	bool IsAlive() const { return Health > 0.0f; }

	UFUNCTION(BlueprintCallable, Category = "Health")
	float GetHealthPercent() const { return MaxHealth > 0.0f ? Health / MaxHealth : 0.0f; }

	UFUNCTION(BlueprintCallable, Category = "Health")
	float GetStaggerPercent() const { return MaxStaggerAmount > 0.0f ? CurrentStaggerAmount / MaxStaggerAmount : 0.0f; }

	UFUNCTION(BlueprintCallable, Category = "Health")
	EHealthState GetCurrentHealthState() const { return CurrentHealthState; }

	// *** FONCTIONS MANQUANTES - AJOUTÉES ***
	UFUNCTION(BlueprintCallable, Category = "Health")
	float GetCurrentHealth() const { return Health; }

	UFUNCTION(BlueprintCallable, Category = "Health")
	float GetMaxHealth() const { return MaxHealth; }

	UFUNCTION(BlueprintCallable, Category = "Health")
	float GetHealthBarValue() const { return MaxHealth > 0.0f ? Health / MaxHealth : 0.0f; }

	UFUNCTION(BlueprintCallable, Category = "Armor")
	float GetArmorBarValue() const { return MaxArmor > 0.0f ? Armor / MaxArmor : 0.0f; }

	UFUNCTION(BlueprintCallable, Category = "Health")
	float GetStaggerProgress() const { return GetStaggerPercent(); }

	// Armor functions
	UFUNCTION(BlueprintCallable, Category = "Armor")
	void AddMaxHealth(float ValueToAdd, float& OutNewMaxHealth);

	UFUNCTION(BlueprintCallable, Category = "Armor")
	void ReduceMaxHealth(float ValueToReduce, float& OutNewMaxHealth);

	UFUNCTION(BlueprintCallable, Category = "Armor")
	void SetCurrentArmor(float NewArmor);

	UFUNCTION(BlueprintCallable, Category = "Armor")
	float GetCurrentArmor() const { return Armor; }

	UFUNCTION(BlueprintCallable, Category = "Armor")
	float GetArmorPercent() const { return MaxArmor > 0.0f ? Armor / MaxArmor : 0.0f; }

protected:
	// ============= PROTECTED VARIABLES =============
	UPROPERTY(BlueprintReadOnly, Category = "Health")
	EHealthState CurrentHealthState = EHealthState::Healthy;

	UPROPERTY(BlueprintReadOnly, Category = "Stagger")
	EStaggerType CurrentStaggerType = EStaggerType::None;

	UPROPERTY(BlueprintReadOnly, Category = "Stagger")
	float StaggerTimer = 0.0f;

	float ArmorRegenTimer = 0.0f;
	float LastDamageTime = 0.0f;

	// ============= PROTECTED FUNCTIONS =============
	virtual void UpdateHealthState();
	virtual void UpdateStagger(float DeltaTime);
	virtual void UpdateArmorRegeneration(float DeltaTime);

	virtual void OnDeath(AActor* KilledBy);
	virtual void OnTakeDamage(float DamageAmount, AActor* DamageCauser);
	virtual void OnHealthStateChange(EHealthState NewState);

private:
	void ResetArmorRegenTimer();
};