// EnemyAICombat.h

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "System/Enemie/Component/EnemyCombatHandler.h"
#include "System/Combat/Core/CombatSystemCore.h"
#include "System/Enemie/Component/EnemyHealthComponent.h"
#include "System/Enemie/Data/EnemyConfig.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "EnemyAICombat.generated.h"

class AAdventureCharacter;
class UEnemyConfig;
class UEnemyHealthWidget;

UENUM(BlueprintType)
enum class EEnemyAIState : uint8
{
	Idle,
	Patrolling,
	Pursuing,
	Attacking,
	Parrying,
	Dodging,
	Stunned,
	Dead,
	Fleeing
};

USTRUCT(BlueprintType)
struct FAIBehaviorData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float DetectionRange = 2000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float AttackRange = 300.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float StoppingDistance = 150.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float ParryChance = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float DodgeChance = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float SpecialAttackChance = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float AttackCooldown = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float DecisionInterval = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float ReactionTime = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float AccuracyMultiplier = 1.0f;
};

UCLASS()
class TESTGAME_API AEnemyAICombat : public ACharacter
{
	GENERATED_BODY()

public:
	AEnemyAICombat();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void Destroyed() override;

	// ============= CONFIGURATION =============

	UFUNCTION(BlueprintCallable, Category = "Enemy|Setup")
	void InitializeWithConfig(UEnemyConfig* InConfig);

	UFUNCTION(BlueprintCallable, Category = "Enemy|Setup")
	void InitializeEnemy(const FCombatStats& InStats, const FAIBehaviorData& InBehavior);

	UFUNCTION(BlueprintCallable, Category = "Enemy|Setup")
	void SetupBehaviorTree(UBehaviorTree* BehaviorTree);

	// ============= COMBAT ACTIONS =============

	UFUNCTION(BlueprintCallable, Category = "Enemy|Combat")
	void SelectAndExecuteAction();

	UFUNCTION(BlueprintCallable, Category = "Enemy|Combat")
	void AttackTarget(AAdventureCharacter* Target);

	UFUNCTION(BlueprintCallable, Category = "Enemy|Combat")
	void StopAttacking();

	// ============= DEFENSIVE ACTIONS =============

	UFUNCTION(BlueprintCallable, Category = "Enemy|Defense")
	void TryParryIncoming(AActor* Attacker);

	UFUNCTION(BlueprintCallable, Category = "Enemy|Defense")
	void TryDodgeAttack(FVector AttackDirection);

	// ============= AI STATE MANAGEMENT =============

	UFUNCTION(BlueprintCallable, Category = "Enemy|State")
	void ChangeAIState(EEnemyAIState NewState);

	UFUNCTION(BlueprintPure, Category = "Enemy|State")
	EEnemyAIState GetAIState() const { return CurrentAIState; }

	UFUNCTION(BlueprintCallable, Category = "Enemy|State")
	void OnTargetDetected(AAdventureCharacter* NewTarget);

	UFUNCTION(BlueprintCallable, Category = "Enemy|State")
	void OnTargetLost();

	// ============= DAMAGE HANDLING =============

	UFUNCTION(BlueprintCallable, Category = "Enemy|Damage")
	void OnDamageTaken(float DamageAmount, const FDamageData& DamageData);

	UFUNCTION(BlueprintCallable, Category = "Enemy|Damage")
	void OnStunned(float StunDuration);

	// ============= GETTERS =============

	UFUNCTION(BlueprintPure, Category = "Enemy|Info")
	AAdventureCharacter* GetCurrentTarget() const { return CurrentTarget; }

	UFUNCTION(BlueprintPure, Category = "Enemy|Info")
	float GetDistanceToTarget() const;

	UFUNCTION(BlueprintPure, Category = "Enemy|Info")
	bool IsInCombat() const { return CurrentTarget != nullptr; }

	UFUNCTION(BlueprintPure, Category = "Enemy|Info")
	FORCEINLINE UCombatSystemCore* GetCombatCore() const { return CombatCore; }

	UFUNCTION(BlueprintPure, Category = "Enemy|Info")
	FORCEINLINE UEnemyCombatHandler* GetCombatHandler() const { return EnemyCombatHandler; }

	UFUNCTION(BlueprintPure, Category = "Enemy|Info")
	FORCEINLINE UEnemyConfig* GetConfig() const { return CurrentConfig; }

	UFUNCTION(BlueprintPure, Category = "Enemy|Info")
	FORCEINLINE UEnemyHealthComponent* GetHealthComponent() const { return HealthComponent; }

	// ============= QUEST =============

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	FName QuestID = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	FName ObjectiveID = NAME_None;

	// ============= UI =============

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|UI")
	TSubclassOf<class UUserWidget> HealthWidgetClass;

	UPROPERTY(VisibleAnywhere, Category = "Enemy|UI")
	class UEnemyHealthWidget* HealthWidget = nullptr;

protected:

	// ============= CONFIGURATION =============

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Config")
	TObjectPtr<UEnemyConfig> CurrentConfig;

	// ============= COMPONENTS =============

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Components")
	TObjectPtr<UCombatSystemCore> CombatCore;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Components")
	TObjectPtr<UEnemyCombatHandler> EnemyCombatHandler;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Components")
	TObjectPtr<UBlackboardComponent> Blackboard;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Components")
	TObjectPtr<UEnemyHealthComponent> HealthComponent;

	// ============= AI STATE =============

	UPROPERTY(VisibleAnywhere, Category = "Enemy|State")
	EEnemyAIState CurrentAIState = EEnemyAIState::Idle;

	UPROPERTY(VisibleAnywhere, Category = "Enemy|State")
	TObjectPtr<AAdventureCharacter> CurrentTarget;

	// ============= BEHAVIOR DATA =============

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Behavior")
	FAIBehaviorData BehaviorData;

	// ============= TIMERS & COOLDOWNS =============

	UPROPERTY(VisibleAnywhere, Category = "Enemy|Internal")
	float AttackCooldownTimer = 0.0f;

	UPROPERTY(VisibleAnywhere, Category = "Enemy|Internal")
	float DecisionTimer = 0.0f;

	UPROPERTY(VisibleAnywhere, Category = "Enemy|Internal")
	float StunTimer = 0.0f;

	UPROPERTY(VisibleAnywhere, Category = "Enemy|Internal")
	float ReactionTimer = 0.0f;

	// ============= CACHE =============

	UPROPERTY(VisibleAnywhere, Category = "Enemy|Internal")
	float CachedDistanceToTarget = 0.0f;

	UPROPERTY(VisibleAnywhere, Category = "Enemy|Internal")
	float CachedHealthPercent = 1.0f;

	// ============= BEHAVIOR TREE =============

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|BehaviorTree")
	TObjectPtr<UBehaviorTree> EnemyBehaviorTree;

	// ============= INTERNAL FUNCTIONS =============

private:
	void UpdateAIDecisions(float DeltaTime);
	void UpdateTimers(float DeltaTime);
	void UpdateHealthWidgetPosition();

	// Décisions IA
	EComboState SelectBestAttack();
	bool ShouldParry();
	bool ShouldDodge();
	bool ShouldFlee();

	// Utilitaires
	float EvaluateTargetThreat();
	FVector GetBestDodgeDirection();
};

UCLASS()
class TESTGAME_API AEnemyCombatManager : public AActor
{
	GENERATED_BODY()

public:
	AEnemyCombatManager();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "EnemyManager")
	void RegisterEnemy(AEnemyAICombat* Enemy);

	UFUNCTION(BlueprintCallable, Category = "EnemyManager")
	void UnregisterEnemy(AEnemyAICombat* Enemy);

	UFUNCTION(BlueprintCallable, Category = "EnemyManager")
	void SetDifficulty(float DifficultyMultiplier);

	UFUNCTION(BlueprintPure, Category = "EnemyManager")
	int32 GetActiveEnemyCount() const { return ActiveEnemies.Num(); }

	UFUNCTION(BlueprintPure, Category = "EnemyManager")
	float GetCurrentDifficulty() const { return CurrentDifficultyMultiplier; }

protected:
	UPROPERTY(VisibleAnywhere, Category = "EnemyManager")
	TArray<TObjectPtr<AEnemyAICombat>> ActiveEnemies;

	UPROPERTY(EditAnywhere, Category = "EnemyManager")
	float CurrentDifficultyMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, Category = "EnemyManager")
	float DifficultyScalingRate = 0.1f;

	void UpdateDifficultyScaling();
};