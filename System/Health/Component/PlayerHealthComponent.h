// PlayerHealthComponent.h - VERSION COMPLÈTE

#pragma once

#include "CoreMinimal.h"
#include "System/Health/Component/BaseHealthComponent.h"
#include "PlayerHealthComponent.generated.h"

class AAdventureCharacter;
class UAnimMontage;

UENUM(BlueprintType)
enum class EPlayerDeathState : uint8
{
	Alive = 0,
	Dying = 1,
	Dead = 2
};

UCLASS(ClassGroup = (Health), meta = (BlueprintSpawnableComponent))
class TESTGAME_API UPlayerHealthComponent : public UBaseHealthComponent
{
	GENERATED_BODY()

public:
	UPlayerHealthComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// ============= PLAYER-SPECIFIC PROPERTIES =============

	UPROPERTY(BlueprintReadWrite, Category = "Player|Damage")
	bool bCanTakeDamage = true;

	UPROPERTY(BlueprintReadOnly, Category = "Player|Death")
	EPlayerDeathState DeathState = EPlayerDeathState::Alive;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player|Invulnerability")
	float InvulnerabilityDuration = 0.5f;

	UPROPERTY(BlueprintReadOnly, Category = "Player|Invulnerability")
	float InvulnerabilityTimer = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player|Invulnerability")
	float MinDamageForIFrames = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player|Animation")
	UAnimMontage* DeathMontage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player|Animation")
	UAnimMontage* LightStaggerMontage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player|Animation")
	UAnimMontage* HeavyStaggerMontage;

	// ============= OVERRIDES =============

	virtual void TakeDamage_Implementation(float DamageAmount, AActor* DamageCauser, EStaggerType StaggerType) override;
	virtual void ApplyStagger_Implementation(EStaggerType Type, float Duration) override;

	// ============= INVULNERABILITY SYSTEM =============

	UFUNCTION(BlueprintCallable, Category = "Player|Invulnerability")
	void StartInvulnerability(float Duration);

	UFUNCTION()
	void EndInvulnerability();

	UFUNCTION(BlueprintPure, Category = "Player|Invulnerability")
	bool IsInvulnerable() const;

	UFUNCTION(BlueprintPure, Category = "Player|Invulnerability")
	float GetInvulnerabilityTimeRemaining() const;

	// ============= DEATH SYSTEM =============

	UFUNCTION(BlueprintCallable, Category = "Player|Death")
	void PlayDeathAnimation();

	UFUNCTION()
	void OnDeathAnimationComplete();

	UFUNCTION(BlueprintCallable, Category = "Player|Death")
	void Respawn(FVector RespawnLocation, FRotator RespawnRotation);

	// ============= ARMOR MANAGEMENT =============

	UFUNCTION(BlueprintCallable, Category = "Player|Armor")
	void EnableArmor(float InitialArmor, float NewMaxArmor);

	UFUNCTION(BlueprintCallable, Category = "Player|Armor")
	void DisableArmor();

	// ============= GETTERS =============

	UFUNCTION(BlueprintPure, Category = "Player|State")
	bool IsStaggered() const;

	UFUNCTION(BlueprintPure, Category = "Player|State")
	bool IsCritical() const;

	UFUNCTION(BlueprintPure, Category = "Player|State")
	EPlayerDeathState GetDeathState() const { return DeathState; }

protected:
	// ============= PROTECTED VARIABLES =============

	UPROPERTY()
	AAdventureCharacter* OwnerCharacter;

	FTimerHandle InvulnerabilityHandle;
	FTimerHandle DeathAnimationHandle;

	// ============= VIRTUAL CALLBACKS =============

	virtual void OnDeath(AActor* KilledBy) override;
	virtual void OnTakeDamage(float DamageAmount, AActor* DamageCauser) override;
	virtual void OnHealthStateChange(EHealthState NewState) override;

	// ============= FEEDBACK FUNCTIONS =============

	void PlayHitReaction();
	void PlayStaggerAnimation(EStaggerType Type);
	void StartInvulnerabilityFeedback();
	void StopInvulnerabilityFeedback();
};