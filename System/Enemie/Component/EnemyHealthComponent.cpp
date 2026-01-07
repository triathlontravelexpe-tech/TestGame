// Fill out your copyright notice in the Description page of Project Settings.


#include "System/Enemie/Component/EnemyHealthComponent.h"
#include "System/Combat/Player/EnemyAICombat.h"
#include "Player/AdventureCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Animation/AnimMontage.h"
#include "Kismet/GameplayStatics.h"
#include "System/Quest/Core/QuestHelper.h"

UEnemyHealthComponent::UEnemyHealthComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.016f;
}

void UEnemyHealthComponent::BeginPlay()
{
	Super::BeginPlay();

	OwnerEnemy = Cast<AEnemyAICombat>(GetOwner());
	if (!OwnerEnemy)
	{
		UE_LOG(LogTemp, Warning, TEXT("EnemyHealthComponent must be attached to AEnemyAICombat!"));
	}

	DeathState = EEnemyDeathState::Alive;
}

void UEnemyHealthComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!IsAlive())
	{
		return;
	}

	UpdateStatusEffects(DeltaTime);
}

// ============= OVERRIDE CORE FUNCTIONS =============

void UEnemyHealthComponent::TakeDamage_Implementation(float DamageAmount, AActor* DamageCauser, EStaggerType StaggerType)
{
	if (!IsAlive() || DamageAmount <= 0.0f)
	{
		return;
	}

	// Appeler l'implémentation de base (qui gère armor et stagger)
	Super::TakeDamage_Implementation(DamageAmount, DamageCauser, StaggerType);

	// Mettre à jour le seuil de finisher
	bCanBeFinished = (GetHealthPercent() <= FinisherHealthThreshold);

	OnTakeDamage(DamageAmount, DamageCauser);
}

void UEnemyHealthComponent::ApplyStagger_Implementation(EStaggerType Type, float Duration)
{
	Super::ApplyStagger_Implementation(Type, Duration);

	// Jouer animation de stagger
	PlayStaggerAnimation(Type);

	// Désactiver l'IA pendant le stagger
	if (OwnerEnemy)
	{
		OwnerEnemy->OnStunned(Duration);
	}
}

// ============= STATUS EFFECTS =============

void UEnemyHealthComponent::ApplyBleed(float DPS, float Duration)
{
	if (bIsBleeding && BleedTimer > Duration)
	{
		return;  // Ne pas reappliquer si plus long
	}

	bIsBleeding = true;
	BleedDamagePerSecond = DPS;
	BleedTimer = Duration;

	OnStatusEffectApplied.Broadcast(EStatusEffect::Bleeding);

	UE_LOG(LogTemp, Warning, TEXT("%s applied BLEED: %.1f DPS for %.1f sec"),
		*GetOwner()->GetName(), DPS, Duration);
}

void UEnemyHealthComponent::ApplyBurn(float DPS, float Duration)
{
	if (bIsBurning && BurnTimer > Duration)
	{
		return;
	}

	bIsBurning = true;
	BurnDamagePerSecond = DPS;
	BurnTimer = Duration;

	OnStatusEffectApplied.Broadcast(EStatusEffect::Burning);

	UE_LOG(LogTemp, Warning, TEXT("%s applied BURN: %.1f DPS for %.1f sec"),
		*GetOwner()->GetName(), DPS, Duration);
}

void UEnemyHealthComponent::ApplyFreeze(float Duration)
{
	bIsFrozen = true;
	FreezeTimer = Duration;

	OnStatusEffectApplied.Broadcast(EStatusEffect::Frozen);

	// Stagger automatique
	ApplyStagger(EStaggerType::Medium, Duration);

	UE_LOG(LogTemp, Warning, TEXT("%s applied FREEZE for %.1f sec"),
		*GetOwner()->GetName(), Duration);
}

void UEnemyHealthComponent::RemoveAllStatusEffects()
{
	if (bIsBleeding)
	{
		bIsBleeding = false;
		OnStatusEffectRemoved.Broadcast(EStatusEffect::Bleeding, false);
	}
	if (bIsBurning)
	{
		bIsBurning = false;
		OnStatusEffectRemoved.Broadcast(EStatusEffect::Burning, false);
	}
	if (bIsFrozen)
	{
		bIsFrozen = false;
		OnStatusEffectRemoved.Broadcast(EStatusEffect::Frozen, false);
	}

	BleedTimer = 0.0f;
	BurnTimer = 0.0f;
	FreezeTimer = 0.0f;
}

void UEnemyHealthComponent::UpdateStatusEffects(float DeltaTime)
{
	// Update Bleed
	if (bIsBleeding)
	{
		BleedTimer -= DeltaTime;
		if (BleedTimer <= 0.0f)
		{
			bIsBleeding = false;
			OnStatusEffectRemoved.Broadcast(EStatusEffect::Bleeding, true);
			UE_LOG(LogTemp, Log, TEXT("%s bleed effect ended"), *GetOwner()->GetName());
		}
		else
		{
			ApplyBleedDamage(DeltaTime);
		}
	}

	// Update Burn
	if (bIsBurning)
	{
		BurnTimer -= DeltaTime;
		if (BurnTimer <= 0.0f)
		{
			bIsBurning = false;
			OnStatusEffectRemoved.Broadcast(EStatusEffect::Burning, true);
			UE_LOG(LogTemp, Log, TEXT("%s burn effect ended"), *GetOwner()->GetName());
		}
		else
		{
			ApplyBurnDamage(DeltaTime);
		}
	}

	// Update Freeze
	if (bIsFrozen)
	{
		UpdateFreezeState(DeltaTime);
	}
}

void UEnemyHealthComponent::ApplyBleedDamage(float DeltaTime)
{
	float BleedDamage = BleedDamagePerSecond * DeltaTime;
	Health = FMath::Max(0.0f, Health - BleedDamage);
	OnHealthChanged.Broadcast(Health, MaxHealth);

	if (Health <= 0.0f)
	{
		OnDeath(nullptr);
	}
}

void UEnemyHealthComponent::ApplyBurnDamage(float DeltaTime)
{
	float BurnDamage = BurnDamagePerSecond * DeltaTime;
	Health = FMath::Max(0.0f, Health - BurnDamage);
	OnHealthChanged.Broadcast(Health, MaxHealth);

	if (Health <= 0.0f)
	{
		OnDeath(nullptr);
	}
}

void UEnemyHealthComponent::UpdateFreezeState(float DeltaTime)
{
	FreezeTimer -= DeltaTime;

	if (FreezeTimer <= 0.0f)
	{
		bIsFrozen = false;
		OnStatusEffectRemoved.Broadcast(EStatusEffect::Frozen, true);
		UE_LOG(LogTemp, Log, TEXT("%s freeze effect ended"), *GetOwner()->GetName());
	}
}

// ============= FINISHER =============

bool UEnemyHealthComponent::CanBeFinishedNow() const
{
	return IsAlive() && (GetHealthPercent() <= FinisherHealthThreshold);
}

void UEnemyHealthComponent::ExecuteFinisher(AActor* Finisher, float FinisherDamage)
{
	if (!CanBeFinishedNow())
	{
		UE_LOG(LogTemp, Warning, TEXT("%s cannot be finished! Health: %.1f%%"),
			*GetOwner()->GetName(), GetHealthPercent() * 100.0f);
		return;
	}

	// Appliquer les dégâts finaux
	Health = 0.0f;
	OnHealthChanged.Broadcast(Health, MaxHealth);

	// Jouer animation de finisher
	PlayDeathAnimation();

	// Notifier des quests
	NotifyQuestOfDeath(Finisher);

	OnDeath(Finisher);

	UE_LOG(LogTemp, Warning, TEXT("FINISHER executed on %s by %s!"),
		*GetOwner()->GetName(),
		Finisher ? *Finisher->GetName() : TEXT("Unknown"));
}

// ============= VIRTUAL CALLBACKS =============

void UEnemyHealthComponent::OnDeath(AActor* KilledBy)
{
	if (DeathState != EEnemyDeathState::Alive)
	{
		return;
	}

	DeathState = EEnemyDeathState::Dying;
	Super::OnDeath(KilledBy);

	// Désactiver le combat
	if (OwnerEnemy)
	{
		OwnerEnemy->StopAttacking();
		OwnerEnemy->GetCharacterMovement()->DisableMovement();
	}

	// Notifier les quests
	NotifyQuestOfDeath(KilledBy);

	// Jouer animation de mort
	PlayDeathAnimation();
}

void UEnemyHealthComponent::OnTakeDamage(float DamageAmount, AActor* DamageCauser)
{
	Super::OnTakeDamage(DamageAmount, DamageCauser);

	// À implémenter: Feedback visuel
	// - Flash du mesh
	// - Particle effect
	// - Sound effect
}

void UEnemyHealthComponent::OnHealthStateChange(EHealthState NewState)
{
	Super::OnHealthStateChange(NewState);

	// À implémenter:
	// - Changer couleur health bar widget
	// - Intensifier musique de combat si critical
}

void UEnemyHealthComponent::PlayStaggerAnimation(EStaggerType Type)
{
	if (!OwnerEnemy)
	{
		return;
	}

	UAnimInstance* AnimInst = OwnerEnemy->GetMesh()->GetAnimInstance();
	if (!AnimInst)
	{
		return;
	}

	// À implémenter: Monter différents montages selon le type de stagger
	FString StaggerNames[] = { TEXT("None"), TEXT("Light"), TEXT("Medium"), TEXT("Heavy"), TEXT("Unblockable") };
	UE_LOG(LogTemp, Log, TEXT("Playing stagger animation: %s"), *StaggerNames[static_cast<int32>(Type)]);

	// Exemple:
	// UAnimMontage* MontageToPlay = StaggerMontages[Type];
	// if (MontageToPlay) AnimInst->Montage_Play(MontageToPlay);
}

void UEnemyHealthComponent::PlayDeathAnimation()
{
	if (!OwnerEnemy || !FinisherMontage)
	{
		return;
	}

	UAnimInstance* AnimInst = OwnerEnemy->GetMesh()->GetAnimInstance();
	if (!AnimInst)
	{
		return;
	}

	AnimInst->Montage_Play(FinisherMontage);
	DeathState = EEnemyDeathState::Dead;

	UE_LOG(LogTemp, Log, TEXT("Death animation played for %s"), *GetOwner()->GetName());
}

void UEnemyHealthComponent::NotifyQuestOfDeath(AActor* KilledBy)
{
	AAdventureCharacter* Player = Cast<AAdventureCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));

	if (Player && OwnerEnemy && OwnerEnemy->QuestID != NAME_None)
	{
		UQuestHelper::SetQuestProgress(
			Player,
			OwnerEnemy->QuestID,
			OwnerEnemy->ObjectiveID,
			1
		);

		UE_LOG(LogTemp, Log, TEXT("Quest updated: %s (Enemy killed)"),
			*OwnerEnemy->QuestID.ToString()
		);
	}
}