#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "EnemyConfig.generated.h"

/**
 * Configuration complète d'un ennemi
 * À créer en tant que DataAsset et assigner au Blueprint
 */
USTRUCT(BlueprintType)
struct FEnemyHealthConfig
{
	GENERATED_BODY()

	// ============= HEALTH =============
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health")
	float MaxHealth = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health")
	float HealthRegenRate = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health")
	float CriticalHealthThreshold = 0.2f; // 20%

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health")
	float DamagedHealthThreshold = 0.5f; // 50%

	// ============= STAGGER =============
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stagger")
	float MaxStaggerAmount = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stagger")
	float StaggerRegenRate = 10.0f;
};

USTRUCT(BlueprintType)
struct FEnemyCombatConfig
{
	GENERATED_BODY()

	// ============= ATTACK =============
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Attack")
	float AttackPower = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Attack")
	float AttackDamage = 15.0f;

	// ============= DEFENSE =============
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Defense")
	float DefensePower = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Defense")
	float CriticalChance = 0.15f;

	// ============= MOVEMENT =============
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Movement")
	float WalkSpeed = 600.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Movement")
	float SprintSpeed = 1000.0f;
};

USTRUCT(BlueprintType)
struct FEnemyAIConfig
{
	GENERATED_BODY()

	// ============= DETECTION =============
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Detection")
	float DetectionRange = 2000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Detection")
	float AttackRange = 300.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Detection")
	float StoppingDistance = 150.0f;

	// ============= BEHAVIOR =============
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Behavior")
	float ParryChance = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Behavior")
	float DodgeChance = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Behavior")
	float SpecialAttackChance = 0.2f;

	// ============= TIMING =============
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Timing")
	float AttackCooldown = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Timing")
	float DecisionInterval = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Timing")
	float ReactionTime = 0.2f;

	// ============= DIFFICULTY =============
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Difficulty")
	float AccuracyMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Difficulty")
	float DifficultyMultiplier = 1.0f;
};

/**
 * Asset de configuration d'ennemi
 * Permet de créer différents types d'ennemis facilement
 */
UCLASS(BlueprintType, Blueprintable)
class TESTGAME_API UEnemyConfig : public UDataAsset
{
	GENERATED_BODY()

public:
	// ============= ENEMY INFO =============
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy")
	FString EnemyName = "Basic Enemy";

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy")
	float DifficultyRating = 1.0f; // 1.0 = normal, 0.5 = easy, 2.0 = hard

	// ============= CONFIGURATIONS =============
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy")
	FEnemyHealthConfig HealthConfig;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy")
	FEnemyCombatConfig CombatConfig;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy")
	FEnemyAIConfig AIConfig;

	// ============= VISUALS (optionnel) =============
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visuals")
	class USkeletalMesh* EnemyMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visuals")
	class UAnimBlueprint* AnimationBlueprint;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visuals")
	FLinearColor HealthBarColor = FLinearColor::Red;
};