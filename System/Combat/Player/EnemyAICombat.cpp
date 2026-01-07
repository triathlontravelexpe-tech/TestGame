// EnemyAICombat.cpp

#include "System/Combat/Player/EnemyAICombat.h"
#include "System/Combat/Core/CombatSystemCore.h"
#include "System/Enemie/Component/EnemyCombatHandler.h"
#include "System/Combat/Component/HitboxDetectionSystem.h"
#include "Player/AdventureCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "System/Enemie/Component/EnemyHealthComponent.h"
#include "System/Enemie/UI/EnemyHealthWidget.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Sight.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Blueprint/UserWidget.h"

AEnemyAICombat::AEnemyAICombat()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.016f;

	GetCharacterMovement()->GravityScale = 1.0f;
	GetCharacterMovement()->MaxWalkSpeed = 600.0f;
}

void AEnemyAICombat::BeginPlay()
{
	Super::BeginPlay();

	// Créer les composants de combat
	CombatCore = NewObject<UCombatSystemCore>(this);

	EnemyCombatHandler = NewObject<UEnemyCombatHandler>(this);
	if (EnemyCombatHandler)
	{
		EnemyCombatHandler->RegisterComponent();
	}

	HealthComponent = NewObject<UEnemyHealthComponent>(this);
	if (HealthComponent)
	{
		HealthComponent->RegisterComponent();
		HealthComponent->MaxHealth = CurrentConfig->HealthConfig.MaxHealth;
		HealthComponent->Health = CurrentConfig->HealthConfig.MaxHealth;
		HealthComponent->MaxStaggerAmount = CurrentConfig->HealthConfig.MaxStaggerAmount;
		HealthComponent->CurrentStaggerAmount = 0.0f;
	}

	if (CurrentConfig)
	{
		InitializeWithConfig(CurrentConfig);
	}

	if (HealthWidgetClass)
	{
		UUserWidget* BaseWidget = CreateWidget<UUserWidget>(GetWorld(), HealthWidgetClass);
		if (BaseWidget)
		{
			HealthWidget = Cast<UEnemyHealthWidget>(BaseWidget);
			if (HealthWidget)
			{
				HealthWidget->InitializeWithEnemy(this);
				HealthWidget->AddToViewport(100);
				UE_LOG(LogTemp, Log, TEXT("Enemy %s created health widget"), *GetName());
			}
			else
			{
				UE_LOG(LogTemp, Error, TEXT("Enemy %s widget is not UEnemyHealthWidget!"), *GetName());
			}
		}
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Enemy %s has no HealthWidgetClass assigned"), *GetName());
	}
}

void AEnemyAICombat::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!CombatCore || !CombatCore->IsAlive())
	{
		return;
	}

	UpdateTimers(DeltaTime);
	UpdateAIDecisions(DeltaTime);

	if (HealthWidget)
	{
		UpdateHealthWidgetPosition();
	}

	if (CurrentTarget)
	{
		CachedDistanceToTarget = GetDistanceToTarget();
	}
}

void AEnemyAICombat::Destroyed()
{
	Super::Destroyed();

	if (HealthWidget)
	{
		HealthWidget->RemoveFromParent();
		HealthWidget = nullptr;
	}
}

void AEnemyAICombat::UpdateHealthWidgetPosition()
{
	if (!HealthWidget)
		return;

	APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	if (!PlayerController)
		return;

	APawn* Player = PlayerController->GetPawn();
	if (!Player)
		return;

	// Détection de distance simple
	float Distance = FVector::Dist(Player->GetActorLocation(), GetActorLocation());

	if (Distance > 500.0)
	{
		HealthWidget->SetVisibility(ESlateVisibility::Hidden);
		return;
	}

	HealthWidget->SetVisibility(ESlateVisibility::Visible);

	// Récupère la tête (ou socket)
	FVector HeadLocation = GetActorLocation() + FVector(0.0f, 0.0f, 100.0f);

	USkeletalMeshComponent* MeshComponent = GetMesh();
	if (MeshComponent && MeshComponent->DoesSocketExist(FName("head")))
	{
		HeadLocation = MeshComponent->GetSocketLocation(FName("head"));
	}

	// Ajouter un offset au-dessus
	HeadLocation += FVector(0.0f, 0.0f, 50.0f);

	DrawDebugSphere(
		GetWorld(),
		HeadLocation,
		8.0f,
		12,
		FColor::Red,
		false,
		0.1f
	);
	// Convertir world → screen
	FVector2D ScreenLocation = FVector2D::ZeroVector;
	bool bOnScreen = PlayerController->ProjectWorldLocationToScreen(HeadLocation, ScreenLocation);

	if (bOnScreen)
	{
		HealthWidget->SetVisibility(ESlateVisibility::Visible);
		HealthWidget->SetPositionInViewport(ScreenLocation, true);
	}
	else
	{
		HealthWidget->SetVisibility(ESlateVisibility::Hidden);
	}
}

void AEnemyAICombat::InitializeWithConfig(UEnemyConfig* InConfig)
{
	if (!InConfig)
	{
		UE_LOG(LogTemp, Error, TEXT("No config provided!"));
		return;
	}

	CurrentConfig = InConfig;

	if (!CombatCore)
	{
		CombatCore = NewObject<UCombatSystemCore>(this);
	}

	FCombatStats Stats;
	Stats.MaxHealth = InConfig->HealthConfig.MaxHealth;
	Stats.CurrentHealth = InConfig->HealthConfig.MaxHealth;
	Stats.AttackPower = InConfig->CombatConfig.AttackPower;
	Stats.DefensePower = InConfig->CombatConfig.DefensePower;
	Stats.CriticalChance = InConfig->CombatConfig.CriticalChance;
	Stats.StaminaRegenRate = 20.0f;

	CombatCore->InitializeCombatStats(Stats);

	if (!EnemyCombatHandler)
	{
		EnemyCombatHandler = NewObject<UEnemyCombatHandler>(this);
		EnemyCombatHandler->RegisterComponent();
	}
	EnemyCombatHandler->SetupCombatHandlerEnemy(this, CombatCore);

	if (!HealthComponent)
	{
		HealthComponent = NewObject<UEnemyHealthComponent>(this);
		HealthComponent->RegisterComponent();
	}

	HealthComponent->MaxHealth = CurrentConfig->HealthConfig.MaxHealth;
	HealthComponent->Health = CurrentConfig->HealthConfig.MaxHealth;
	HealthComponent->MaxStaggerAmount = CurrentConfig->HealthConfig.MaxStaggerAmount;
	HealthComponent->CurrentStaggerAmount = 0.0f;

	GetCharacterMovement()->MaxWalkSpeed = InConfig->CombatConfig.WalkSpeed;

	Stats.AttackPower *= InConfig->DifficultyRating;
	Stats.DefensePower *= InConfig->DifficultyRating;
	CombatCore->InitializeCombatStats(Stats);

	UE_LOG(LogTemp, Warning, TEXT("Enemy initialized with config: %s"), *InConfig->EnemyName);
}

void AEnemyAICombat::InitializeEnemy(const FCombatStats& InStats, const FAIBehaviorData& InBehavior)
{
	BehaviorData = InBehavior;

	if (CombatCore)
	{
		CombatCore->InitializeCombatStats(InStats);
	}

	if (EnemyCombatHandler)
	{
		EnemyCombatHandler->SetupCombatHandlerEnemy(this, CombatCore);
	}

	UE_LOG(LogTemp, Warning, TEXT("Enemy %s initialized with Health: %.1f"),
		*GetName(), InStats.MaxHealth);
}

void AEnemyAICombat::SetupBehaviorTree(UBehaviorTree* BehaviorTree)
{
	EnemyBehaviorTree = BehaviorTree;
}

void AEnemyAICombat::SelectAndExecuteAction()
{
	if (!CurrentTarget || !CombatCore->IsAlive())
	{
		ChangeAIState(EEnemyAIState::Idle);
		return;
	}

	float DistanceToTarget = GetDistanceToTarget();

	if (DistanceToTarget > BehaviorData.AttackRange)
	{
		ChangeAIState(EEnemyAIState::Pursuing);
		GetCharacterMovement()->MaxWalkSpeed = 600.0f;
		return;
	}

	float ActionRoll = FMath::FRand();

	if (ActionRoll < BehaviorData.ParryChance && ShouldParry())
	{
		EnemyCombatHandler->TryParry(FDamageData());
		ChangeAIState(EEnemyAIState::Parrying);
	}
	else if (ActionRoll < BehaviorData.ParryChance + BehaviorData.DodgeChance && ShouldDodge())
	{
		EnemyCombatHandler->TryDodge();
		ChangeAIState(EEnemyAIState::Dodging);
	}
	else if (ActionRoll < BehaviorData.ParryChance + BehaviorData.DodgeChance + BehaviorData.SpecialAttackChance)
	{
		EComboState SpecialAttack = EComboState::ChargedAttack;
		EnemyCombatHandler->TryStartAttack(SpecialAttack);
		ChangeAIState(EEnemyAIState::Attacking);
	}
	else
	{
		EComboState NormalAttack = SelectBestAttack();
		EnemyCombatHandler->TryStartAttack(NormalAttack);
		ChangeAIState(EEnemyAIState::Attacking);
	}

	AttackCooldownTimer = BehaviorData.AttackCooldown;
}

void AEnemyAICombat::AttackTarget(AAdventureCharacter* Target)
{
	if (!Target)
	{
		return;
	}

	OnTargetDetected(Target);
	SelectAndExecuteAction();
}

void AEnemyAICombat::StopAttacking()
{
	EnemyCombatHandler->CancelCombo();
	ChangeAIState(EEnemyAIState::Idle);
}

void AEnemyAICombat::TryParryIncoming(AActor* Attacker)
{
	if (!EnemyCombatHandler || !Attacker)
	{
		return;
	}

	FDamageData IncomingDamage;
	IncomingDamage.DamageCauser = Attacker;

	EnemyCombatHandler->TryParry(IncomingDamage);
}

void AEnemyAICombat::TryDodgeAttack(FVector AttackDirection)
{
	if (!EnemyCombatHandler)
	{
		return;
	}

	EnemyCombatHandler->TryDodge();
}

void AEnemyAICombat::ChangeAIState(EEnemyAIState NewState)
{
	CurrentAIState = NewState;

	FString StateNames[] = { TEXT("Idle"), TEXT("Patrolling"), TEXT("Pursuing"), TEXT("Attacking"),
							 TEXT("Parrying"), TEXT("Dodging"), TEXT("Stunned"), TEXT("Dead"), TEXT("Fleeing") };
	//if (NewState < 9)
	//{
	//	UE_LOG(LogTemp, Log, TEXT("Enemy %s changed state to: %s"), *GetName(), *StateNames[static_cast<int32>(NewState)]);
	//}
}

void AEnemyAICombat::OnTargetDetected(AAdventureCharacter* NewTarget)
{
	CurrentTarget = NewTarget;
	ChangeAIState(EEnemyAIState::Pursuing);
}

void AEnemyAICombat::OnTargetLost()
{
	CurrentTarget = nullptr;
	EnemyCombatHandler->CancelCombo();
	ChangeAIState(EEnemyAIState::Patrolling);
}

void AEnemyAICombat::OnDamageTaken(float DamageAmount, const FDamageData& DamageData)
{
	if (!CombatCore)
	{
		return;
	}

	if (DamageData.DamageCauser && DamageData.DamageCauser != CurrentTarget)
	{
		AAdventureCharacter* NewTarget = Cast<AAdventureCharacter>(DamageData.DamageCauser);
		if (NewTarget)
		{
			OnTargetDetected(NewTarget);
		}
	}

	FDamageData DamageToApply = DamageData;
	CombatCore->ApplyDamage(DamageToApply);

	ReactionTimer = BehaviorData.ReactionTime;
}

void AEnemyAICombat::OnStunned(float StunDuration)
{
	if (!EnemyCombatHandler)
	{
		return;
	}

	ChangeAIState(EEnemyAIState::Stunned);
	StunTimer = StunDuration;
	EnemyCombatHandler->CancelCombo();
}

void AEnemyAICombat::UpdateAIDecisions(float DeltaTime)
{
	if (!CurrentTarget || !CombatCore->IsAlive())
	{
		return;
	}

	if (CurrentAIState == EEnemyAIState::Stunned)
	{
		return;
	}

	DecisionTimer -= DeltaTime;

	if (DecisionTimer <= 0.0f)
	{
		SelectAndExecuteAction();
		DecisionTimer = BehaviorData.DecisionInterval;
	}
}

void AEnemyAICombat::UpdateTimers(float DeltaTime)
{
	if (AttackCooldownTimer > 0.0f)
	{
		AttackCooldownTimer -= DeltaTime;
	}

	if (StunTimer > 0.0f)
	{
		StunTimer -= DeltaTime;
		if (StunTimer <= 0.0f)
		{
			ChangeAIState(EEnemyAIState::Idle);
		}
	}

	if (ReactionTimer > 0.0f)
	{
		ReactionTimer -= DeltaTime;
	}
}

EComboState AEnemyAICombat::SelectBestAttack()
{
	if (CachedHealthPercent > 0.6f)
	{
		return EComboState::FirstAttack;
	}
	else if (CachedHealthPercent > 0.3f)
	{
		return EComboState::SecondAttack;
	}
	else
	{
		return EComboState::ChargedAttack;
	}
}

bool AEnemyAICombat::ShouldParry()
{
	return CombatCore->GetCurrentStamina() > 30.0f &&
		EvaluateTargetThreat() > 0.4f;
}

bool AEnemyAICombat::ShouldDodge()
{
	return (CachedHealthPercent < 0.5f || EvaluateTargetThreat() > 0.7f) &&
		CombatCore->GetCurrentStamina() > 25.0f;
}

bool AEnemyAICombat::ShouldFlee()
{
	return CachedHealthPercent < 0.1f && EvaluateTargetThreat() > 0.9f;
}

float AEnemyAICombat::EvaluateTargetThreat()
{
	if (!CurrentTarget || !CurrentTarget->GetHealthComponent())
	{
		return 0.0f;
	}

	float HealthThreat = 1.0f - (CurrentTarget->GetHealthComponent()->GetCurrentHealth() /
		CurrentTarget->GetHealthComponent()->GetMaxHealth());
	float DistanceThreat = FMath::Max(0.0f, 1.0f - (CachedDistanceToTarget / BehaviorData.DetectionRange));

	return (HealthThreat * 0.5f) + (DistanceThreat * 0.5f);
}

FVector AEnemyAICombat::GetBestDodgeDirection()
{
	if (!CurrentTarget)
	{
		return FVector::RightVector;
	}

	FVector ToTarget = (CurrentTarget->GetActorLocation() - GetActorLocation()).GetSafeNormal();
	return FVector::CrossProduct(ToTarget, FVector::UpVector).GetSafeNormal();
}

float AEnemyAICombat::GetDistanceToTarget() const
{
	if (!CurrentTarget)
	{
		return 99999.0f;
	}

	return FVector::Dist(GetActorLocation(), CurrentTarget->GetActorLocation());
}

// ============= AEnemyCombatManager =============

AEnemyCombatManager::AEnemyCombatManager()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.1f;
}

void AEnemyCombatManager::BeginPlay()
{
	Super::BeginPlay();
}

void AEnemyCombatManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UpdateDifficultyScaling();
}

void AEnemyCombatManager::RegisterEnemy(AEnemyAICombat* Enemy)
{
	if (!Enemy)
	{
		return;
	}

	if (!ActiveEnemies.Contains(Enemy))
	{
		ActiveEnemies.Add(Enemy);

		UE_LOG(LogTemp, Warning, TEXT("Enemy registered: %s (Total: %d)"), *Enemy->GetName(), ActiveEnemies.Num());
	}
}

void AEnemyCombatManager::UnregisterEnemy(AEnemyAICombat* Enemy)
{
	if (!Enemy)
	{
		return;
	}

	ActiveEnemies.Remove(Enemy);

	UE_LOG(LogTemp, Warning, TEXT("Enemy unregistered: %s (Total: %d)"), *Enemy->GetName(), ActiveEnemies.Num());
}

void AEnemyCombatManager::SetDifficulty(float DifficultyMultiplier)
{
	CurrentDifficultyMultiplier = FMath::Clamp(DifficultyMultiplier, 0.5f, 3.0f);

	for (AEnemyAICombat* Enemy : ActiveEnemies)
	{
		if (Enemy && Enemy->GetCombatCore())
		{
			FCombatStats Stats = Enemy->GetCombatCore()->GetCombatStats();
			Stats.AttackPower *= CurrentDifficultyMultiplier;
			Stats.DefensePower *= CurrentDifficultyMultiplier;
			Enemy->GetCombatCore()->InitializeCombatStats(Stats);
		}
	}
}

void AEnemyCombatManager::UpdateDifficultyScaling()
{
	// À implémenter selon vos besoins
}