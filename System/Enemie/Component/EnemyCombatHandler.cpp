// Fill out your copyright notice in the Description page of Project Settings.


#include "System/Enemie/Component/EnemyCombatHandler.h"
#include "System/Combat/Player/EnemyAICombat.h"
#include "Player/AdventureCharacter.h"
#include "System/Combat/Core/CombatSystemCore.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "System/Enemie/Component/EnemyHealthComponent.h"
#include "System/Combat/Component/HitboxDetectionSystem.h"
#include "System/Health/Component/HealthComponent.h"
#include "Animation/AnimMontage.h"
#include "TimerManager.h"
#include "Engine/World.h"

UEnemyCombatHandler::UEnemyCombatHandler()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.016f;
}

void UEnemyCombatHandler::BeginPlay()
{
	Super::BeginPlay();

	// Ton code ici (ou laisse vide si rien à faire)
}

void UEnemyCombatHandler::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// Mettre à jour les timers
	if (ComboWindowTimer > 0.0f)
	{
		ComboWindowTimer -= DeltaTime;
	}

	if (AttackCooldownTimer > 0.0f)
	{
		AttackCooldownTimer -= DeltaTime;
	}
}

void UEnemyCombatHandler::SetupCombatHandlerEnemy(AEnemyAICombat* InEnemy, UCombatSystemCore* InCombatCore)
{
	OwnerEnemy = InEnemy;
	CombatCore = InCombatCore;

	if (!OwnerEnemy || !CombatCore)
	{
		UE_LOG(LogTemp, Error, TEXT("EnemyCombatHandler setup failed - Invalid references!"));
		return;
	}

	// Récupérer HitboxSystem
	HitboxSystem = OwnerEnemy->FindComponentByClass<UHitboxDetectionSystem>();
	if (HitboxSystem)
	{
		HitboxSystem->OnHitboxHit.AddDynamic(this, &UEnemyCombatHandler::OnHitDetected);
		UE_LOG(LogTemp, Warning, TEXT("Enemy %s: Hitbox delegate bound!"), *OwnerEnemy->GetName());
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Enemy %s: No HitboxDetectionSystem found!"), *OwnerEnemy->GetName());
	}
}

// ============= ATTACK SYSTEM =============

bool UEnemyCombatHandler::TryStartAttack(EComboState RequestedCombo)
{
	// Vérifications basiques
	if (!CanAttack() || !CombatCore || CurrentCombo != EComboState::Idle)
	{
		return false;
	}

	// Vérifier stamina
	if (!CombatCore->TryConsumeStamina(20.0f))
	{
		UE_LOG(LogTemp, Log, TEXT("Enemy %s cannot attack - not enough stamina"), *OwnerEnemy->GetName());
		return false;
	}

	// Annuler l'attaque précédente si en cours
	if (CurrentCombo != EComboState::Idle)
	{
		CancelCombo();
	}

	// Récupérer les données de l'attaque
	FComboData ComboData = GetComboData(RequestedCombo);
	if (ComboData.AnimationMontage == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("Enemy %s: No animation montage for combo state %d"),
			*OwnerEnemy->GetName(), static_cast<int32>(RequestedCombo));
		return false;
	}

	// Jouer le montage d'animation
	//if (!PlayAttackMontage(ComboData.AnimationMontage))
	//{
	//	return false;
	//}

	// Créer les hitboxes
	CreateAttackHitboxes(ComboData);

	// Mettre à jour l'état de combo
	CurrentCombo = RequestedCombo;
	ComboWindowTimer = ComboData.ComboWindowDuration;
	AttackCooldownTimer = ComboData.ComboWindowDuration;

	// Clear les targets hit cette attaque
	HitActorsThisAttack.Empty();

	FTimerHandle StaggerHandle;

	// Démarger le timer pour finir l'attaque
	GetWorld()->GetTimerManager().SetTimer(
		StaggerHandle,
		this,
		&UEnemyCombatHandler::OnComboAnimationEnd,
		ComboData.ComboWindowDuration,
		false
	);

	UE_LOG(LogTemp, Warning, TEXT("Enemy %s started attack: %d"),
		*OwnerEnemy->GetName(), static_cast<int32>(RequestedCombo));

	return true;
}

//bool UEnemyCombatHandler::PlayAttackMontage(UAnimMontage* Montage)
//{
//	if (!Montage || !OwnerEnemy)
//	{
//		return false;
//	}
//
//	UAnimInstance* AnimInst = OwnerEnemy->GetMesh()->GetAnimInstance();
//	if (!AnimInst)
//	{
//		UE_LOG(LogTemp, Warning, TEXT("Enemy %s: No AnimInstance found!"), *OwnerEnemy->GetName());
//		return false;
//	}
//
//	AnimInst->Montage_Play(Montage);
//	return true;
//}

void UEnemyCombatHandler::TryCombo(EComboState NextCombo)
{
	// Vérifier si on est dans la fenêtre de combo
	if (ComboWindowTimer <= 0.0f)
	{
		UE_LOG(LogTemp, Log, TEXT("Enemy %s: Combo window expired"), *OwnerEnemy->GetName());
		return;
	}

	TryStartAttack(NextCombo);
}

void UEnemyCombatHandler::CancelCombo()
{
	if (CurrentCombo == EComboState::Idle)
	{
		return;
	}

	// Arrêter le montage
	UAnimInstance* AnimInst = OwnerEnemy->GetMesh()->GetAnimInstance();
	if (AnimInst)
	{
		AnimInst->Montage_Stop(0.2f);  // Blend out en 0.2s
	}

	// Effacer les hitboxes
	ClearAllHitboxes();

	// Reset combo
	CurrentCombo = EComboState::Idle;
	ComboWindowTimer = 0.0f;

	UE_LOG(LogTemp, Log, TEXT("Enemy %s: Combo cancelled"), *OwnerEnemy->GetName());
}

void UEnemyCombatHandler::OnComboAnimationEnd()
{
	CurrentCombo = EComboState::Idle;
	ComboWindowTimer = 0.0f;

	UE_LOG(LogTemp, Log, TEXT("Enemy %s: Attack animation ended"), *OwnerEnemy->GetName());
}

bool UEnemyCombatHandler::CanAttack() const
{
	return OwnerEnemy && CombatCore && CombatCore->IsAlive() && AttackCooldownTimer <= 0.0f;
}

// ============= HITBOX & DAMAGE =============

void UEnemyCombatHandler::CreateAttackHitboxes(const FComboData& AttackData)
{
	if (!HitboxSystem)
	{
		return;
	}

	// Créer les hitboxes selon les données de l'attaque
	// À implémenter selon votre système de hitbox
	UE_LOG(LogTemp, Log, TEXT("Enemy %s: Creating hitboxes for attack"), *OwnerEnemy->GetName());

	// Exemple:
	// HitboxSystem->CreateHitbox(AttackData.HitboxData);
}

void UEnemyCombatHandler::ClearAllHitboxes()
{
	if (!HitboxSystem)
	{
		return;
	}

	// Désactiver tous les hitboxes actifs
	// HitboxSystem->ClearAllHitboxes();
}

void UEnemyCombatHandler::OnHitDetected(AActor* HitTarget, FVector& HitLocation, FDamageData& DamageData)
{
	// ★ Signature modifiée: FDamageData& au lieu de const FDamageData& ★

	if (!HitTarget || !CombatCore || !OwnerEnemy)
	{
		UE_LOG(LogTemp, Error, TEXT("OnHitDetected: Invalid references!"));
		return;
	}

	// Vérifier que c'est bien le joueur
	AAdventureCharacter* Player = Cast<AAdventureCharacter>(HitTarget);
	if (!Player)
	{
		return;
	}

	// Vérifier qu'on ne l'a pas déjà hit cette attaque
	if (HitActorsThisAttack.Contains(HitTarget))
	{
		return;
	}

	// Marquer comme hit
	HitActorsThisAttack.Add(HitTarget);

	// ============= CONSTRUIRE LES DÉGÂTS FINAUX =============
	DamageData.DamageCauser = OwnerEnemy;

	// Appliquer le modificateur du système de combat
	CombatCore->ApplyDamage(DamageData);

	// ============= APPLIQUER LES DÉGÂTS AU JOUEUR =============
	UPlayerHealthComponent* PlayerHealth = Player->GetHealthComponent();
	if (!PlayerHealth)
	{
		UE_LOG(LogTemp, Error, TEXT("Player has no HealthComponent!"));
		return;
	}

	// Déterminer le type de stagger selon les dégâts
	EStaggerType StaggerType = EStaggerType::Light;
	float FinalDamageAmount = DamageData.GetFinalDamage();

	if (FinalDamageAmount > 40.0f)
	{
		StaggerType = EStaggerType::Heavy;
	}
	else if (FinalDamageAmount > 20.0f)
	{
		StaggerType = EStaggerType::Medium;
	}

	// === MOMENT CLEF: APPLIQUER LES DÉGÂTS ===
	PlayerHealth->TakeDamage_Implementation(FinalDamageAmount, OwnerEnemy, StaggerType);

	// Appliquer le stagger si c'est un hit fort
	if (StaggerType != EStaggerType::Light)
	{
		// TODO: Stagger le joueur
	}

	// ============= KNOCKBACK =============
	if (ACharacter* HitCharacter = Cast<ACharacter>(HitTarget))
	{
		FVector KnockbackVector = DamageData.HitDirection * DamageData.Knockback;
		HitCharacter->GetCharacterMovement()->Velocity += KnockbackVector;
	}

#if UE_BUILD_DEBUG
	UE_LOG(LogTemp, Warning, TEXT("★ ENEMY HIT! %s"), *Player->GetName());
	UE_LOG(LogTemp, Warning, TEXT("  BaseDamage: %.1f → FinalDamage: %.1f"),
		DamageData.BaseDamage, FinalDamageAmount);
	UE_LOG(LogTemp, Warning, TEXT("  Player Health: %.1f / %.1f"),
		PlayerHealth->GetCurrentHealth(), PlayerHealth->GetMaxHealth());

	DrawDebugSphere(GetWorld(), HitLocation, 20.0f, 16, FColor::Cyan, false, 0.5f);
#endif
}

// ============= DEFENSE SYSTEM =============

bool UEnemyCombatHandler::TryParry(const FDamageData& IncomingDamage)
{
	if (!OwnerEnemy || !CombatCore)
	{
		return false;
	}

	// Vérifier la stamina
	if (!CombatCore->TryConsumeStamina(25.0f))
	{
		return false;
	}

	// Jouer animation de parry
	UAnimInstance* AnimInst = OwnerEnemy->GetMesh()->GetAnimInstance();
	if (AnimInst && ParryMontage)
	{
		AnimInst->Montage_Play(ParryMontage);
	}

	CurrentCombo = EComboState::Parrying;
	ComboWindowTimer = 1.0f;  // Fenêtre de riposte

	UE_LOG(LogTemp, Warning, TEXT("Enemy %s: PARRY SUCCESS!"), *OwnerEnemy->GetName());

	// Stun l'attaquant si possible (riposte)
	// À implémenter selon votre système de riposte

	return true;
}

bool UEnemyCombatHandler::TryDodge()
{
	if (!OwnerEnemy || !CombatCore)
	{
		return false;
	}

	// Vérifier la stamina
	if (!CombatCore->TryConsumeStamina(20.0f))
	{
		return false;
	}

	// Jouer animation d'esquive
	UAnimInstance* AnimInst = OwnerEnemy->GetMesh()->GetAnimInstance();
	if (AnimInst && DodgeMontage)
	{
		AnimInst->Montage_Play(DodgeMontage);
	}

	CurrentCombo = EComboState::Dodging;
	OnDodgeStart();

	UE_LOG(LogTemp, Warning, TEXT("Enemy %s: DODGE!"), *OwnerEnemy->GetName());

	// Déplacer le personnage
	if (OwnerEnemy->GetCharacterMovement())
	{
		FVector DodgeDirection = FMath::VRand();
		DodgeDirection.Z = 0;
		DodgeDirection.Normalize();
		OwnerEnemy->GetCharacterMovement()->Velocity += DodgeDirection * 500.0f;
	}

	FTimerHandle StaggerHandle;

	GetWorld()->GetTimerManager().SetTimer(
		StaggerHandle,
		this,
		&UEnemyCombatHandler::OnDodgeEnd,
		0.5f,
		false
	);

	return true;
}

void UEnemyCombatHandler::OnDodgeStart()
{
	// À implémenter: Invulnérabilité temporaire pendant le dodge
}

void UEnemyCombatHandler::OnDodgeEnd()
{
	CurrentCombo = EComboState::Idle;
	// À implémenter: Fin de l'invulnérabilité
}

// ============= UNIMPLEMENTED (À FAIRE PLUS TARD) =============

void UEnemyCombatHandler::ExecuteAttack(const FComboData& AttackData) {}
void UEnemyCombatHandler::PerformHitDetection(const FComboData& AttackData) {}
void UEnemyCombatHandler::StartChargeAttack() {}
void UEnemyCombatHandler::UpdateChargeAttack(float DeltaTime) {}
void UEnemyCombatHandler::ReleaseChargeAttack() {}
void UEnemyCombatHandler::OnParrySuccess(AActor* Attacker, const FDamageData& DamageData) {}

bool UEnemyCombatHandler::CanCombo() const { return ComboWindowTimer > 0.0f; }
float UEnemyCombatHandler::GetComboWindowTimeRemaining() const { return ComboWindowTimer; }
FComboData UEnemyCombatHandler::GetComboData(EComboState ComboState) const { return FComboData(); }