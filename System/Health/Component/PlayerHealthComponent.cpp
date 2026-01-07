// PlayerHealthComponent.cpp - VERSION COMPLÈTE ET CORRIGÉE

#include "System/Health/Component/PlayerHealthComponent.h"
#include "Player/AdventureCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimInstance.h"
#include "TimerManager.h"
#include "Engine/World.h"

UPlayerHealthComponent::UPlayerHealthComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.016f;

	// Valeurs par défaut du joueur
	MaxHealth = 100.0f;
	Health = MaxHealth;

	// Armor settings
	bHasArmor = false;
	MaxArmor = 50.0f;
	Armor = 0.0f;
	ArmorDamageMultiplier = 0.5f;
	ArmorRegenRate = 5.0f;
	ArmorRegenDelay = 3.0f;

	// Invulnerability settings
	InvulnerabilityDuration = 0.5f;
	MinDamageForIFrames = 10.0f;

	// Stagger settings
	MaxStaggerAmount = 100.0f;
	StaggerRegenRate = 40.0f;  // Plus rapide pour le joueur
}

void UPlayerHealthComponent::BeginPlay()
{
	Super::BeginPlay();

	OwnerCharacter = Cast<AAdventureCharacter>(GetOwner());
	if (!OwnerCharacter)
	{
		UE_LOG(LogTemp, Error, TEXT("PlayerHealthComponent must be attached to AAdventureCharacter!"));
	}

	DeathState = EPlayerDeathState::Alive;

#if UE_BUILD_DEBUG
	UE_LOG(LogTemp, Warning, TEXT("PlayerHealthComponent initialized - Health: %.1f/%.1f, Armor: %.1f/%.1f"),
		Health, MaxHealth, Armor, MaxArmor);
#endif
}

void UPlayerHealthComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// Décrémenter le timer d'invulnérabilité
	if (InvulnerabilityTimer > 0.0f)
	{
		InvulnerabilityTimer -= DeltaTime;
		if (InvulnerabilityTimer <= 0.0f)
		{
			InvulnerabilityTimer = 0.0f;
		}
	}
}

// ============= DAMAGE SYSTEM =============

void UPlayerHealthComponent::TakeDamage_Implementation(float DamageAmount, AActor* DamageCauser, EStaggerType StaggerType)
{
	// Vérifier invulnérabilité
	if (InvulnerabilityTimer > 0.0f)
	{
		UE_LOG(LogTemp, Log, TEXT("Player is invulnerable! Damage blocked (%.1f seconds remaining)"),
			InvulnerabilityTimer);
		return;
	}

	if (!bCanTakeDamage || !IsAlive() || DamageAmount <= 0.0f)
	{
		return;
	}

	// Appeler l'implémentation de base qui gère armor et santé
	Super::TakeDamage_Implementation(DamageAmount, DamageCauser, StaggerType);

	// Activer i-frames si assez de dégâts
	if (DamageAmount >= MinDamageForIFrames)
	{
		StartInvulnerability(InvulnerabilityDuration);
	}

	// Feedback visuel/audio (à implémenter)
	PlayHitReaction();
}

void UPlayerHealthComponent::PlayHitReaction()
{
	if (!OwnerCharacter)
	{
		return;
	}

	// TODO: Ajouter feedback visuel
	// - Flash rouge sur le personnage
	// - Shake de caméra
	// - Particules de sang/impact
	// - Son de douleur

#if UE_BUILD_DEBUG
	UE_LOG(LogTemp, Warning, TEXT("Player hit! Health: %.1f/%.1f"), Health, MaxHealth);
#endif
}

// ============= STAGGER SYSTEM =============

void UPlayerHealthComponent::ApplyStagger_Implementation(EStaggerType Type, float Duration)
{
	if (Type == EStaggerType::None || !OwnerCharacter)
	{
		return;
	}

	Super::ApplyStagger_Implementation(Type, Duration);

	// Désactiver le mouvement du joueur pendant le stagger
	if (OwnerCharacter->GetCharacterMovement())
	{
		OwnerCharacter->GetCharacterMovement()->DisableMovement();
	}

	// Jouer animation de stagger selon le type
	PlayStaggerAnimation(Type);

	// Réactiver après le stagger
	FTimerHandle ReenableHandle;
	GetWorld()->GetTimerManager().SetTimer(
		ReenableHandle,
		[this]()
		{
			if (OwnerCharacter && OwnerCharacter->GetCharacterMovement())
			{
				OwnerCharacter->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
			}
		},
		Duration,
		false
	);

#if UE_BUILD_DEBUG
	UE_LOG(LogTemp, Warning, TEXT("Player staggered! Type: %s, Duration: %.2f"),
		*UEnum::GetValueAsString(Type), Duration);
#endif
}

void UPlayerHealthComponent::PlayStaggerAnimation(EStaggerType Type)
{
	if (!OwnerCharacter)
	{
		return;
	}

	UAnimInstance* AnimInst = OwnerCharacter->GetMesh()->GetAnimInstance();
	if (!AnimInst)
	{
		return;
	}

	// TODO: Ajouter des montages de stagger selon le type
	// Light: Légère réaction
	// Medium: Recul modéré
	// Heavy: Knockback important
	// Unblockable: Projection au sol
}

// ============= INVULNERABILITY =============

void UPlayerHealthComponent::StartInvulnerability(float Duration)
{
	InvulnerabilityTimer = Duration;

	// Clear le timer précédent
	GetWorld()->GetTimerManager().ClearTimer(InvulnerabilityHandle);

	// Feedback visuel d'invulnérabilité
	StartInvulnerabilityFeedback();

	// Set nouveau timer
	GetWorld()->GetTimerManager().SetTimer(
		InvulnerabilityHandle,
		this,
		&UPlayerHealthComponent::EndInvulnerability,
		Duration,
		false
	);

#if UE_BUILD_DEBUG
	UE_LOG(LogTemp, Log, TEXT("Player invulnerable for %.2f seconds"), Duration);
#endif
}

void UPlayerHealthComponent::EndInvulnerability()
{
	InvulnerabilityTimer = 0.0f;

	// Arrêter le feedback visuel
	StopInvulnerabilityFeedback();

#if UE_BUILD_DEBUG
	UE_LOG(LogTemp, Log, TEXT("Player invulnerability ended"));
#endif
}

void UPlayerHealthComponent::StartInvulnerabilityFeedback()
{
	if (!OwnerCharacter)
	{
		return;
	}

	// TODO: Faire clignoter le personnage
	// Option 1: Animer l'opacité du mesh
	// Option 2: Changer la couleur du material
	// Option 3: Activer un effect de post-process
}

void UPlayerHealthComponent::StopInvulnerabilityFeedback()
{
	if (!OwnerCharacter)
	{
		return;
	}

	// TODO: Restaurer l'apparence normale
}

// ============= DEATH SYSTEM =============

void UPlayerHealthComponent::OnDeath(AActor* KilledBy)
{
	if (DeathState != EPlayerDeathState::Alive)
	{
		return;  // Déjà mort
	}

	Super::OnDeath(KilledBy);

	DeathState = EPlayerDeathState::Dying;

	// Désactiver le contrôle du joueur
	if (OwnerCharacter)
	{
		if (APlayerController* PC = Cast<APlayerController>(OwnerCharacter->GetController()))
		{
			PC->DisableInput(PC);
		}

		// Arrêter le mouvement
		if (OwnerCharacter->GetCharacterMovement())
		{
			OwnerCharacter->GetCharacterMovement()->DisableMovement();
		}
	}

	// Jouer animation de mort
	PlayDeathAnimation();

#if UE_BUILD_DEBUG
	UE_LOG(LogTemp, Error, TEXT("PLAYER DIED! Killed by: %s"),
		KilledBy ? *KilledBy->GetName() : TEXT("Unknown"));
#endif
}

void UPlayerHealthComponent::PlayDeathAnimation()
{
	if (!DeathMontage || !OwnerCharacter)
	{
		// Pas d'animation, passer directement à Dead
		OnDeathAnimationComplete();
		return;
	}

	UAnimInstance* AnimInst = OwnerCharacter->GetMesh()->GetAnimInstance();
	if (!AnimInst)
	{
		OnDeathAnimationComplete();
		return;
	}

	// Jouer le montage
	float MontageLength = AnimInst->Montage_Play(DeathMontage);

	if (MontageLength <= 0.0f)
	{
		OnDeathAnimationComplete();
		return;
	}

	// Callback après l'animation
	FTimerHandle DeathHandle;
	GetWorld()->GetTimerManager().SetTimer(
		DeathHandle,
		this,
		&UPlayerHealthComponent::OnDeathAnimationComplete,
		MontageLength,
		false
	);

#if UE_BUILD_DEBUG
	UE_LOG(LogTemp, Warning, TEXT("Death animation playing (%.2f seconds)"), MontageLength);
#endif
}

void UPlayerHealthComponent::OnDeathAnimationComplete()
{
	DeathState = EPlayerDeathState::Dead;

	// TODO: Afficher l'écran de Game Over
	// TODO: Sauvegarder les statistiques
	// TODO: Proposer de respawn ou retourner au menu

	if (OwnerCharacter)
	{
		// Optionnel: Cacher le personnage ou le ragdoll
		// OwnerCharacter->SetActorHiddenInGame(true);
	}

#if UE_BUILD_DEBUG
	UE_LOG(LogTemp, Error, TEXT("Player is now DEAD"));
#endif
}

// ============= RESPAWN SYSTEM =============

void UPlayerHealthComponent::Respawn(FVector RespawnLocation, FRotator RespawnRotation)
{
	if (DeathState == EPlayerDeathState::Alive)
	{
		return;  // Déjà vivant
	}

	// Réinitialiser la santé
	Health = MaxHealth;
	Armor = bHasArmor ? MaxArmor : 0.0f;
	CurrentStaggerAmount = 0.0f;
	DeathState = EPlayerDeathState::Alive;
	CurrentHealthState = EHealthState::Healthy;

	// Téléporter le joueur
	if (OwnerCharacter)
	{
		OwnerCharacter->SetActorLocationAndRotation(RespawnLocation, RespawnRotation);
		OwnerCharacter->SetActorHiddenInGame(false);

		// Réactiver le mouvement
		if (OwnerCharacter->GetCharacterMovement())
		{
			OwnerCharacter->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		}

		// Réactiver les inputs
		if (APlayerController* PC = Cast<APlayerController>(OwnerCharacter->GetController()))
		{
			PC->EnableInput(PC);
		}
	}

	// Broadcaster les événements
	OnHealthChanged.Broadcast(Health, MaxHealth);
	OnArmorChanged.Broadcast(Armor, MaxArmor);
	OnHealthStateChanged.Broadcast(CurrentHealthState);

#if UE_BUILD_DEBUG
	UE_LOG(LogTemp, Warning, TEXT("Player respawned at %s"), *RespawnLocation.ToString());
#endif
}

// ============= ARMOR MANAGEMENT =============

void UPlayerHealthComponent::EnableArmor(float InitialArmor, float NewMaxArmor)
{
	bHasArmor = true;
	MaxArmor = NewMaxArmor;
	Armor = FMath::Min(InitialArmor, MaxArmor);

	OnArmorChanged.Broadcast(Armor, MaxArmor);

#if UE_BUILD_DEBUG
	UE_LOG(LogTemp, Log, TEXT("Armor enabled: %.1f/%.1f"), Armor, MaxArmor);
#endif
}

void UPlayerHealthComponent::DisableArmor()
{
	bHasArmor = false;
	Armor = 0.0f;

	OnArmorChanged.Broadcast(Armor, MaxArmor);

#if UE_BUILD_DEBUG
	UE_LOG(LogTemp, Log, TEXT("Armor disabled"));
#endif
}

// ============= CALLBACKS VIRTUELS =============

void UPlayerHealthComponent::OnTakeDamage(float DamageAmount, AActor* DamageCauser)
{
	Super::OnTakeDamage(DamageAmount, DamageCauser);

	// TODO: Implémenter feedback spécifique au joueur
	// - Rumble de manette
	// - UI de direction du dégât
	// - Effets de sang/particules
}

void UPlayerHealthComponent::OnHealthStateChange(EHealthState NewState)
{
	Super::OnHealthStateChange(NewState);

	// TODO: Implémenter feedback selon l'état
	switch (NewState)
	{
	case EHealthState::Healthy:
		// Couleur UI normale
		break;

	case EHealthState::Damaged:
		// Couleur UI jaune
		break;

	case EHealthState::Critical:
		// Couleur UI rouge + heartbeat sound
		// Vignette rouge sur les bords de l'écran
		break;

	case EHealthState::Staggered:
		// Effect de flou
		break;

	case EHealthState::Dead:
		// Fade to black
		break;
	}

#if UE_BUILD_DEBUG
	UE_LOG(LogTemp, Warning, TEXT("Health state changed: %s"), *UEnum::GetValueAsString(NewState));
#endif
}

// ============= GETTERS =============

bool UPlayerHealthComponent::IsInvulnerable() const
{
	return InvulnerabilityTimer > 0.0f;
}

float UPlayerHealthComponent::GetInvulnerabilityTimeRemaining() const
{
	return InvulnerabilityTimer;
}

bool UPlayerHealthComponent::IsStaggered() const
{
	return CurrentStaggerType != EStaggerType::None;
}

bool UPlayerHealthComponent::IsCritical() const
{
	return CurrentHealthState == EHealthState::Critical;
}