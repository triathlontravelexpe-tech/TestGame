// Fill out your copyright notice in the Description page of Project Settings.


#include "System/Health/Component/BaseHealthComponent.h"
#include "TimerManager.h"
#include "Engine/World.h"

UBaseHealthComponent::UBaseHealthComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.016f;  // 60 FPS
	bEditableWhenInherited = true;
}

void UBaseHealthComponent::BeginPlay()
{
	Super::BeginPlay();

	Health = MaxHealth;
	CurrentStaggerAmount = 0.0f;
	CurrentHealthState = EHealthState::Healthy;
	ResetArmorRegenTimer();

#if UE_BUILD_DEBUG
	UE_LOG(LogTemp, Warning, TEXT("%s Health initialized - Max: %.1f, Armor: %.1f/%.1f"),
		*GetOwner()->GetName(), MaxHealth, Armor, MaxArmor);
#endif
}

void UBaseHealthComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!IsAlive())
	{
		PrimaryComponentTick.TickInterval = 0.0f;
		return;
	}

	// Mise à jour des systèmes secondaires
	UpdateStagger(DeltaTime);
	UpdateArmorRegeneration(DeltaTime);
}

// ============= DAMAGE & HEALING =============

void UBaseHealthComponent::TakeDamage_Implementation(float DamageAmount, AActor* DamageCauser, EStaggerType StaggerType)
{
	if (!IsAlive() || DamageAmount <= 0.0f)
	{
		return;
	}

	float ActualDamage = DamageAmount;

	// Appliquer armor
	if (bHasArmor && Armor > 0.0f)
	{
		float ArmorAbsorption = DamageAmount * ArmorDamageMultiplier;

		if (Armor >= ArmorAbsorption)
		{
			// L'armor absorbe tous les dégâts
			Armor -= ArmorAbsorption;
			OnArmorChanged.Broadcast(Armor, MaxArmor);

			UE_LOG(LogTemp, Log, TEXT("%s: Damage absorbed by armor. Armor remaining: %.1f"),
				*GetOwner()->GetName(), Armor);
			return;
		}
		else
		{
			// L'armor absorbe partiellement
			float RemainingDamage = DamageAmount - (Armor / ArmorDamageMultiplier);
			Armor = 0.0f;
			ActualDamage = RemainingDamage;

			OnArmorChanged.Broadcast(Armor, MaxArmor);
		}
	}

	// Appliquer dégâts à la santé
	Health = FMath::Max(0.0f, Health - ActualDamage);

	// Appliquer stagger si fourni
	if (StaggerType != EStaggerType::None)
	{
		CurrentStaggerAmount = FMath::Min(CurrentStaggerAmount + ActualDamage, MaxStaggerAmount);

		// Si stagger plein, appliquer le stagger
		if (CurrentStaggerAmount >= MaxStaggerAmount)
		{
			ApplyStagger(StaggerType, 5.0f);
		}
	}

	// Mettre à jour l'état de santé
	UpdateHealthState();

	// Broadcaster les événements
	OnHealthChanged.Broadcast(Health, MaxHealth);
	OnDamageTaken.Broadcast(ActualDamage, DamageCauser);

	// Callback virtuel pour les héritiers
	OnTakeDamage(ActualDamage, DamageCauser);

	// Reset armor regen timer
	ResetArmorRegenTimer();

	// Mort?
	if (Health <= 0.0f)
	{
		OnDeath(DamageCauser);
	}

#if UE_BUILD_DEBUG
	UE_LOG(LogTemp, Warning, TEXT("%s took %.1f damage (actual: %.1f) - Health: %.1f/%.1f (State: %s)"),
		*GetOwner()->GetName(),
		DamageAmount,
		ActualDamage,
		Health,
		MaxHealth,
		*UEnum::GetValueAsString(CurrentHealthState));
#endif
}

void UBaseHealthComponent::ApplyHealing_Implementation(float HealAmount)
{
	if (!IsAlive() || HealAmount <= 0.0f)
	{
		return;
	}

	float OldHealth = Health;
	Health = FMath::Min(Health + HealAmount, MaxHealth);

	float ActualHealing = Health - OldHealth;

	OnHealthChanged.Broadcast(Health, MaxHealth);

#if UE_BUILD_DEBUG
	UE_LOG(LogTemp, Warning, TEXT("%s healed %.1f - Health: %.1f/%.1f"),
		*GetOwner()->GetName(), ActualHealing, Health, MaxHealth);
#endif
}

// ============= STAGGER SYSTEM =============

void UBaseHealthComponent::ApplyStagger_Implementation(EStaggerType Type, float Duration)
{
	if (Type == EStaggerType::None)
	{
		return;
	}

	CurrentStaggerType = Type;
	StaggerTimer = Duration;
	CurrentStaggerAmount = MaxStaggerAmount;  // Fill la barre

	OnStaggerChanged.Broadcast(true, Type);

#if UE_BUILD_DEBUG
	UE_LOG(LogTemp, Warning, TEXT("%s staggered! Type: %s, Duration: %.1f"),
		*GetOwner()->GetName(),
		*UEnum::GetValueAsString(Type),
		Duration);
#endif
}

void UBaseHealthComponent::UpdateStagger(float DeltaTime)
{
	if (CurrentStaggerType == EStaggerType::None)
	{
		return;
	}

	// Décrémenter le timer
	StaggerTimer -= DeltaTime;

	if (StaggerTimer <= 0.0f)
	{
		// Fin du stagger
		CurrentStaggerType = EStaggerType::None;
		CurrentStaggerAmount = 0.0f;
		OnStaggerChanged.Broadcast(false, EStaggerType::None);
		UpdateHealthState();
	}
	else
	{
		// Régénérer le stagger lentement
		CurrentStaggerAmount = FMath::Max(0.0f, CurrentStaggerAmount - (StaggerRegenRate * DeltaTime));
	}
}

// ============= ARMOR REGENERATION =============

void UBaseHealthComponent::UpdateArmorRegeneration(float DeltaTime)
{
	if (!bHasArmor || Armor >= MaxArmor)
	{
		return;
	}

	// Attendre le délai après le dernier dégât
	if (GetWorld()->GetTimeSeconds() - LastDamageTime < ArmorRegenDelay)
	{
		return;
	}

	// Régénérer l'armor
	Armor = FMath::Min(Armor + (ArmorRegenRate * DeltaTime), MaxArmor);
	OnArmorChanged.Broadcast(Armor, MaxArmor);
}

// ============= HEALTH STATE =============

void UBaseHealthComponent::UpdateHealthState()
{
	EHealthState NewState = EHealthState::Healthy;

	if (Health <= 0.0f)
	{
		NewState = EHealthState::Dead;
	}
	else if (CurrentStaggerType != EStaggerType::None)
	{
		NewState = EHealthState::Staggered;
	}
	else if (GetHealthPercent() <= CriticalHealthThreshold)
	{
		NewState = EHealthState::Critical;
	}
	else if (GetHealthPercent() <= DamagedHealthThreshold)
	{
		NewState = EHealthState::Damaged;
	}
	else
	{
		NewState = EHealthState::Healthy;
	}

	if (NewState != CurrentHealthState)
	{
		CurrentHealthState = NewState;
		OnHealthStateChanged.Broadcast(NewState);
		OnHealthStateChange(NewState);
	}
}

// ============= ARMOR FUNCTIONS =============

void UBaseHealthComponent::AddMaxHealth(float ValueToAdd, float& OutNewMaxHealth)
{
	MaxHealth += ValueToAdd;
	OutNewMaxHealth = MaxHealth;
	OnHealthChanged.Broadcast(Health, MaxHealth);

#if UE_BUILD_DEBUG
	UE_LOG(LogTemp, Log, TEXT("%s Max Health increased to %.1f"), *GetOwner()->GetName(), MaxHealth);
#endif
}

void UBaseHealthComponent::ReduceMaxHealth(float ValueToReduce, float& OutNewMaxHealth)
{
	MaxHealth = FMath::Max(1.0f, MaxHealth - ValueToReduce);

	// Si la santé actuelle dépasse la nouvelle max, la réduire
	if (Health > MaxHealth)
	{
		Health = MaxHealth;
	}

	OutNewMaxHealth = MaxHealth;
	OnHealthChanged.Broadcast(Health, MaxHealth);

#if UE_BUILD_DEBUG
	UE_LOG(LogTemp, Log, TEXT("%s Max Health reduced to %.1f"), *GetOwner()->GetName(), MaxHealth);
#endif
}

void UBaseHealthComponent::SetCurrentArmor(float NewArmor)
{
	Armor = FMath::Clamp(NewArmor, 0.0f, MaxArmor);
	OnArmorChanged.Broadcast(Armor, MaxArmor);
}

// ============= VIRTUAL CALLBACKS =============

void UBaseHealthComponent::OnDeath(AActor* KilledBy)
{
	if (CurrentHealthState == EHealthState::Dead)
	{
		return;
	}

	UpdateHealthState();  // Force à Dead state
	OnDead.Broadcast(KilledBy);

#if UE_BUILD_DEBUG
	UE_LOG(LogTemp, Error, TEXT("%s died! Killed by: %s"),
		*GetOwner()->GetName(),
		KilledBy ? *KilledBy->GetName() : TEXT("Unknown"));
#endif
}

void UBaseHealthComponent::OnTakeDamage(float DamageAmount, AActor* DamageCauser)
{
	// À override dans les héritiers pour du comportement spécifique
	// Ex: Jouer une animation de pain, générer des particles, etc.
}

void UBaseHealthComponent::OnHealthStateChange(EHealthState NewState)
{
	// À override dans les héritiers
	// Ex: Changer la couleur du UI, jouer un son, etc.
}

void UBaseHealthComponent::ResetArmorRegenTimer()
{
}
