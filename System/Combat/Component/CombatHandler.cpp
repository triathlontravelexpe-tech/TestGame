// ============================================================================
// CombatHandler.cpp - SYSTÈME DE COMBAT REFACTORISÉ
// ============================================================================

#include "System/Combat/Component/CombatHandler.h"
#include "Player/AdventureCharacter.h"
#include "System/Combat/Core/CombatSystemCore.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "System/Enemie/Component/EnemyHealthComponent.h"
#include "System/Combat/Player/EnemyAICombat.h"
#include "System/Combat/Component/HitboxDetectionSystem.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

// ============================================================================
// CONSTRUCTEUR
// ============================================================================

UCombatHandler::UCombatHandler()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.016f; // 60 FPS
}

// ============================================================================
// INITIALIZATION
// ============================================================================

void UCombatHandler::BeginPlay()
{
	Super::BeginPlay();

	UE_LOG(LogTemp, Warning,
		TEXT("[CombatHandler] BeginPlay | Owner=%s"),
		*GetOwner()->GetName()
	);
}

void UCombatHandler::SetupCombatHandler(ACharacter* InCharacter, UCombatSystemCore* InCombatCore)
{
	if (!InCharacter)
	{
		UE_LOG(LogTemp, Error, TEXT("SetupCombatHandler: InCharacter is nullptr!"));
		return;
	}

	OwnerCharacter = Cast<AAdventureCharacter>(InCharacter);
	if (!OwnerCharacter)
	{
		UE_LOG(LogTemp, Error, TEXT("SetupCombatHandler: Cast to AAdventureCharacter failed!"));
		return;
	}

	CombatCore = InCombatCore;
	if (!CombatCore)
	{
		UE_LOG(LogTemp, Error, TEXT("SetupCombatHandler: CombatCore is nullptr!"));
		return;
	}

	// Récupérer HitboxDetectionSystem
	HitboxSystem = OwnerCharacter->FindComponentByClass<UHitboxDetectionSystem>();
	if (!HitboxSystem)
	{
		UE_LOG(LogTemp, Error, TEXT("CombatHandler: HitboxDetectionSystem NOT FOUND on %s"),
			*OwnerCharacter->GetName());
		return;
	}

	// Bind au delegate de hitbox
	if (HitboxSystem->OnHitboxHit.IsBound())
	{
		HitboxSystem->OnHitboxHit.RemoveDynamic(this, &UCombatHandler::OnHitDetected);
	}

	HitboxSystem->OnHitboxHit.AddDynamic(this, &UCombatHandler::OnHitDetected);

	UE_LOG(LogTemp, Warning, TEXT("✓ CombatHandler fully initialized for %s"),
		*OwnerCharacter->GetName());
}

// ============================================================================
// TICK COMPONENT
// ============================================================================

void UCombatHandler::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!OwnerCharacter || !CombatCore)
	{
		return;
	}

	// Mettre à jour les systèmes
	UpdateComboWindow(DeltaTime);

	if (bIsCharging)
	{
		UpdateChargeAttack(DeltaTime);
	}

	if (bIsDodging)
	{
		UpdateDodge(DeltaTime);
	}

	// Regenerate stamina
	CombatCore->RegenerateStamina(DeltaTime);

	// Update invulnerability timer
	if (bIsInvulnerable)
	{
		InvulnerabilityTimer -= DeltaTime;
		if (InvulnerabilityTimer <= 0.0f)
		{
			bIsInvulnerable = false;
		}
	}
}

// ============================================================================
// ATTAQUES - LOGIQUE PRINCIPALE
// ============================================================================

void UCombatHandler::TryStartAttack(EComboState RequestedCombo)
{
	if (!CanAttack())
	{
		UE_LOG(LogTemp, Warning, TEXT("Cannot attack - CanAttack() returned false"));
		return;
	}

	// Récupérer les données d'attaque
	FComboData AttackData = GetComboData(RequestedCombo);

	// Vérifier la stamina
	if (!CombatCore->TryConsumeStamina(AttackData.StaminaCost))
	{
		UE_LOG(LogTemp, Warning, TEXT("Not enough stamina for attack!"));
		return;
	}

	// Mettre à jour l'état
	CurrentComboState = RequestedCombo;
	ComboStartTime = GetWorld()->GetTimeSeconds();
	CurrentComboData = AttackData;
	HitActorsThisAttack.Empty();

	// Essayer de jouer le montage d'animation
	bool bHasAnimation = PlayAttackMontage(RequestedCombo);

	if (bHasAnimation)
	{
		// Animation disponible : les hitboxes seront créées par AnimNotify
		UE_LOG(LogTemp, Warning, TEXT("Attack with animation: %s"), *AttackData.ComboID.ToString());

		// ★ IMPORTANT: Nettoyer le timer précédent
		if (AttackTimerHandle.IsValid())
		{
			GetWorld()->GetTimerManager().ClearTimer(AttackTimerHandle);
		}

		// ★ NOUVEAU: Timer fallback pour le chaînage automatique
		// Si OnMontageEnded ne se déclenche pas, ce timer s'en chargera
		GetWorld()->GetTimerManager().SetTimer(
			AttackTimerHandle,
			[this]()
			{
				UE_LOG(LogTemp, Warning, TEXT("★ TIMER-BASED COMBO CHAINING (montage callback failed)"));

				// L'animation est finie, on peut chaîner
				if (NextComboState != EComboState::Idle)
				{
					UE_LOG(LogTemp, Warning, TEXT("✓ Chaining to combo: %d"),
						static_cast<int32>(NextComboState));

					EComboState ComboToChain = NextComboState;
					NextComboState = EComboState::Idle;

					// Démarrer l'attaque suivante
					TryStartAttack(ComboToChain);
				}
				else
				{
					// Pas de chaînage, retour à idle
					UE_LOG(LogTemp, Warning, TEXT("✗ No next combo, going to idle"));
					ChangeComboState(EComboState::Idle);
					ClearAllHitboxes();
				}
			},
			AttackData.ExecutionTime,  // Durée de l'attaque
			false  // Ne pas boucler
		);

		UE_LOG(LogTemp, Warning, TEXT("✓ Timer-based combo fallback set for %.2f sec"),
			AttackData.ExecutionTime);
	}
	else
	{
		// Pas d'animation : créer les hitboxes immédiatement (fallback)
		UE_LOG(LogTemp, Warning, TEXT("Attack WITHOUT animation (fallback): %s"),
			*AttackData.ComboID.ToString());

		CreateAttackHitboxes(AttackData);

		// Timer pour finir l'attaque automatiquement
		if (AttackTimerHandle.IsValid())
		{
			GetWorld()->GetTimerManager().ClearTimer(AttackTimerHandle);
		}

		GetWorld()->GetTimerManager().SetTimer(
			AttackTimerHandle,
			[this]()
			{
				OnComboAnimationEnd();
			},
			AttackData.ExecutionTime,
			false
		);
	}

	OnComboChanged.Broadcast(EComboState::Idle, RequestedCombo, CurrentComboData);
}

bool UCombatHandler::PlayAttackMontage(EComboState ComboState)
{
	if (!OwnerCharacter || !OwnerCharacter->GetMesh())
	{
		UE_LOG(LogTemp, Error, TEXT("PlayAttackMontage: No mesh!"));
		return false;
	}

	UAnimInstance* AnimInstance = OwnerCharacter->GetMesh()->GetAnimInstance();
	if (!AnimInstance)
	{
		UE_LOG(LogTemp, Warning, TEXT("No AnimInstance found!"));
		return false;
	}

	UAnimMontage** MontagePtr = AttackMontages.Find(ComboState);
	if (!MontagePtr || !*MontagePtr)
	{
		UE_LOG(LogTemp, Log, TEXT("No montage for combo state %d"), static_cast<int32>(ComboState));
		return false;
	}

	CurrentMontage = *MontagePtr;

	// ========== DEBUG BINDING ==========
	UE_LOG(LogTemp, Error, TEXT("━━━━━━ Binding Montage Callbacks ━━━━━━"));
	UE_LOG(LogTemp, Error, TEXT("CurrentMontage: %s"), *CurrentMontage->GetName());
	UE_LOG(LogTemp, Error, TEXT("AnimInstance: %s"), *AnimInstance->GetClass()->GetName());

	// ★ IMPORTANT: Vérifier que le montage a une section!
	if (CurrentMontage->GetNumSections() == 0)
	{
		UE_LOG(LogTemp, Error, TEXT("❌ MONTAGE HAS NO SECTIONS! Will not play correctly"));
	}

	// Bind les callbacks du montage
	FOnMontageEnded EndDelegate;
	EndDelegate.BindUObject(this, &UCombatHandler::OnMontageEnded);
	AnimInstance->Montage_SetEndDelegate(EndDelegate, CurrentMontage);

	UE_LOG(LogTemp, Error, TEXT("✓ End delegate bound"));

	FOnMontageBlendingOutStarted BlendOutDelegate;
	BlendOutDelegate.BindUObject(this, &UCombatHandler::OnMontageBlendOut);
	AnimInstance->Montage_SetBlendingOutDelegate(BlendOutDelegate, CurrentMontage);

	UE_LOG(LogTemp, Error, TEXT("✓ Blend out delegate bound"));

	// Jouer le montage
	float PlayLength = AnimInstance->Montage_Play(CurrentMontage, 1.0f);

	UE_LOG(LogTemp, Error, TEXT("✓ Montage playing | Length: %.2f sec"), PlayLength);
	UE_LOG(LogTemp, Error, TEXT("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"));

	return true;
}

void UCombatHandler::StopCurrentMontage()
{
	if (!OwnerCharacter || !CurrentMontage)
	{
		return;
	}

	UAnimInstance* AnimInstance = OwnerCharacter->GetMesh()->GetAnimInstance();
	if (AnimInstance && AnimInstance->Montage_IsPlaying(CurrentMontage))
	{
		AnimInstance->Montage_Stop(0.2f, CurrentMontage);
	}

	CurrentMontage = nullptr;
}

// ============================================================================
// CALLBACKS D'ANIMATION
// ============================================================================

void UCombatHandler::OnMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	UE_LOG(LogTemp, Error, TEXT("━━━━━━ OnMontageEnded CALLED ━━━━━━"));
	UE_LOG(LogTemp, Error, TEXT("Montage: %s"), Montage ? *Montage->GetName() : TEXT("NULL"));
	UE_LOG(LogTemp, Error, TEXT("CurrentMontage: %s"), CurrentMontage ? *CurrentMontage->GetName() : TEXT("NULL"));
	UE_LOG(LogTemp, Error, TEXT("bInterrupted: %s"), bInterrupted ? TEXT("YES") : TEXT("NO"));
	UE_LOG(LogTemp, Error, TEXT("NextComboState: %d"), static_cast<int32>(NextComboState));

	if (Montage != CurrentMontage)
	{
		UE_LOG(LogTemp, Error, TEXT("❌ MONTAGE MISMATCH! Ignoring callback"));
		return;
	}

	UE_LOG(LogTemp, Warning, TEXT("Montage ended: %s (Interrupted: %s)"),
		*Montage->GetName(),
		bInterrupted ? TEXT("Yes") : TEXT("No"));

	CurrentMontage = nullptr;

	if (!bInterrupted && NextComboState != EComboState::Idle)
	{
		UE_LOG(LogTemp, Warning, TEXT("✓ Chaining to next combo: %d"), static_cast<int32>(NextComboState));
		TryStartAttack(NextComboState);
		NextComboState = EComboState::Idle;
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("✗ Combo ended, going to idle"));
		OnComboAnimationEnd();
	}
}

void UCombatHandler::OnMontageBlendOut(UAnimMontage* Montage, bool bInterrupted)
{
	// Désactiver les hitboxes à la fin du blend out
	ClearAllHitboxes();
}

// ============================================================================
// GESTION DU COMBO WINDOW
// ============================================================================

void UCombatHandler::UpdateComboWindow(float DeltaTime)
{
	if (CurrentComboState == EComboState::Idle)
	{
		return;
	}

	float ElapsedTime = GetWorld()->GetTimeSeconds() - ComboStartTime;

	// Vérifier si la fenêtre de combo est expirée
	if (ElapsedTime > CurrentComboData.ComboWindowDuration && NextComboState == EComboState::Idle)
	{
		UE_LOG(LogTemp, Log, TEXT("Combo window expired"));
		ChangeComboState(EComboState::Idle);
		ClearAllHitboxes();
	}
}

void UCombatHandler::TryCombo(EComboState NextCombo)
{
	if (!CanCombo() || CurrentComboState == EComboState::Idle)
	{
		return;
	}

	if (!CurrentComboData.bCanCombo)
	{
		return;
	}

	float ElapsedTime = GetWorld()->GetTimeSeconds() - ComboStartTime;
	if (ElapsedTime > CurrentComboData.ComboWindowDuration)
	{
		CancelCombo();
		return;
	}

	// Queue le prochain combo
	NextComboState = NextCombo;
}

void UCombatHandler::OnComboAnimationEnd()
{
	if (NextComboState != EComboState::Idle)
	{
		ChangeComboState(NextComboState);
		NextComboState = EComboState::Idle;
	}
	else
	{
		ChangeComboState(EComboState::Idle);
		ClearAllHitboxes();
	}
}

void UCombatHandler::CancelCombo()
{
	UE_LOG(LogTemp, Warning, TEXT("Combo cancelled"));

	// Nettoyer TOUS les timers associés au combo
	if (AttackTimerHandle.IsValid())
	{
		GetWorld()->GetTimerManager().ClearTimer(AttackTimerHandle);
	}

	// Arrêter le montage
	StopCurrentMontage();

	// Reset l'état
	ChangeComboState(EComboState::Idle);
	NextComboState = EComboState::Idle;
	ComboStartTime = 0.0f;

	// Nettoyer les hitboxes
	ClearAllHitboxes();
}

bool UCombatHandler::CanCombo() const
{
	return CurrentComboState != EComboState::Idle &&
		CurrentComboState != EComboState::Stunned &&
		!bIsCharging &&
		!bIsDodging &&
		!bIsParrying;
}

void UCombatHandler::ChangeComboState(EComboState NewState)
{
	EComboState OldState = CurrentComboState;
	CurrentComboState = NewState;

	// Clear les hits si on passe à une nouvelle attaque
	if (NewState != OldState &&
		(NewState == EComboState::FirstAttack ||
			NewState == EComboState::SecondAttack ||
			NewState == EComboState::ThirdAttack ||
			NewState == EComboState::ChargedAttack ||
			NewState == EComboState::SpecialAttack))
	{
		HitActorsThisAttack.Empty();
	}

	OnComboChanged.Broadcast(OldState, NewState, CurrentComboData);
}

// ============================================================================
// CRÉATION ET GESTION DES HITBOXES
// ============================================================================

void UCombatHandler::CreateAttackHitboxes(const FComboData& AttackData)
{
	if (!HitboxSystem || !OwnerCharacter)
	{
		return;
	}

	// Calculer la position de la hitbox (devant le joueur)
	FVector CharacterLocation = OwnerCharacter->GetActorLocation();
	FVector ForwardVector = OwnerCharacter->GetActorForwardVector();

	FVector HitboxCenter = CharacterLocation + (ForwardVector * 120.0f) + FVector(0, 0, 80.0f);
	float HitboxRadius = 80.0f;
	float HitboxDuration = 0.1f;

	// Créer la hitbox via le système de détection
	HitboxSystem->CreateSphereHitbox(HitboxCenter, HitboxRadius, HitboxDuration, AttackData);

	CurrentExecutingAttack = AttackData;

	UE_LOG(LogTemp, Warning,
		TEXT("Hitbox created - Center: (%.0f, %.0f, %.0f), Radius: %.0f"),
		HitboxCenter.X, HitboxCenter.Y, HitboxCenter.Z, HitboxRadius);
}

void UCombatHandler::ClearAllHitboxes()
{
	if (HitboxSystem)
	{
		HitboxSystem->ClearAllHitboxes();
		HitActorsThisAttack.Empty();
	}
}

// ============================================================================
// CALLBACKS DEPUIS ANIMNOTIFY
// ============================================================================

void UCombatHandler::ActivateHitboxForCurrentFrame()
{
	UE_LOG(LogTemp, Error, TEXT("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"));
	UE_LOG(LogTemp, Error, TEXT("ActivateHitboxForCurrentFrame CALLED"));
	UE_LOG(LogTemp, Error, TEXT("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"));

	// Son de swing
	PlaySwingEffect();

	// Créer la hitbox
	if (!CurrentComboData.ComboID.IsNone())
	{
		CreateAttackHitboxes(CurrentComboData);
		UE_LOG(LogTemp, Error, TEXT("✓✓✓ HITBOX WINDOW STARTED ✓✓✓"));
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("✗ CurrentComboData is empty!"));
	}
}

void UCombatHandler::DeactivateHitbox()
{
	UE_LOG(LogTemp, Warning, TEXT("DeactivateHitbox called"));
	ClearAllHitboxes();
}

// ============================================================================
// HIT DETECTION - CALLBACK DEPUIS HITBOX SYSTEM
// ============================================================================

void UCombatHandler::OnHitDetected(AActor* HitTarget, FVector& HitLocation, FDamageData& DamageData)
{
	if (!HitTarget || !CombatCore || !OwnerCharacter)
	{
		UE_LOG(LogTemp, Error, TEXT("OnHitDetected: Invalid references!"));
		return;
	}

	// Vérifier que c'est un ennemi
	AEnemyAICombat* Enemy = Cast<AEnemyAICombat>(HitTarget);
	if (!Enemy)
	{
		UE_LOG(LogTemp, Warning, TEXT("OnHitDetected: Target is not an AEnemyAICombat"));
		return;
	}

	// Vérifier qu'on ne l'a pas déjà hit
	if (HitActorsThisAttack.Contains(HitTarget))
	{
		UE_LOG(LogTemp, Log, TEXT("OnHitDetected: %s already hit this attack"),
			*Enemy->GetName());
		return;
	}

	// Marquer comme hit
	HitActorsThisAttack.Add(HitTarget);

	UE_LOG(LogTemp, Warning, TEXT("★ HIT DETECTED! %s - Total hits this attack: %d"),
		*Enemy->GetName(), HitActorsThisAttack.Num());

	// ============= CONSTRUIRE LES DONNÉES DE DÉGÂT =============
	DamageData.DamageCauser = OwnerCharacter;

	// Appliquer le modificateur du système de combat
	CombatCore->ApplyDamage(DamageData);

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

	// ============= APPLIQUER LES DÉGÂTS À L'ENNEMI =============
	UEnemyHealthComponent* EnemyHealth = Enemy->GetHealthComponent();
	if (!EnemyHealth)
	{
		UE_LOG(LogTemp, Error, TEXT("Enemy %s has no HealthComponent!"), *Enemy->GetName());
		return;
	}

	EnemyHealth->TakeDamage(FinalDamageAmount, OwnerCharacter, StaggerType);

	UE_LOG(LogTemp, Warning, TEXT("✓ DAMAGE APPLIED:"));
	UE_LOG(LogTemp, Warning, TEXT("  BaseDamage: %.1f → FinalDamage: %.1f"),
		DamageData.BaseDamage, FinalDamageAmount);
	UE_LOG(LogTemp, Warning, TEXT("  Stagger: %d (0=Light, 1=Medium, 2=Heavy)"),
		static_cast<int32>(StaggerType));
	UE_LOG(LogTemp, Warning, TEXT("  Enemy Health: %.1f / %.1f"),
		EnemyHealth->GetCurrentHealth(), EnemyHealth->GetMaxHealth());

	// ============= KNOCKBACK =============
	if (ACharacter* HitCharacter = Cast<ACharacter>(HitTarget))
	{
		FVector KnockbackVector = DamageData.HitDirection * DamageData.Knockback;
		HitCharacter->GetCharacterMovement()->Velocity += KnockbackVector;

		UE_LOG(LogTemp, Log, TEXT("  → Knockback: %.1f units"), DamageData.Knockback);
	}

	// ============= FEEDBACK VISUEL/AUDIO =============
	PlayHitEffects(HitLocation, DamageData.bCriticalHit);

	if (DamageData.bCriticalHit)
	{
		ApplyHitstop(0.15f);
	}
	else
	{
		ApplyHitstop(0.05f);
	}

	// ============= BROADCASTER L'ÉVÉNEMENT =============
	OnComboHit.Broadcast(HitTarget, DamageData);

#if UE_BUILD_DEBUG
	DrawDebugSphere(GetWorld(), HitLocation, 20.0f, 16, FColor::Cyan, false, 0.5f);
#endif
}

// ============================================================================
// ATTAQUES CHARGÉES
// ============================================================================

void UCombatHandler::StartChargeAttack()
{
	UE_LOG(LogTemp, Warning, TEXT("StartChargeAttack called"));

	if (CurrentComboState != EComboState::Idle)
	{
		UE_LOG(LogTemp, Warning, TEXT("Cannot start charge - not idle"));
		return;
	}

	bIsCharging = true;
	CurrentChargeAmount = 0.0f;
	ChangeComboState(EComboState::ChargedAttack);

	PlayChargeMontage();
}

void UCombatHandler::UpdateChargeAttack(float DeltaTime)
{
	if (!bIsCharging)
	{
		return;
	}

	CurrentChargeAmount = FMath::Min(
		CurrentChargeAmount + (ChargeRate * DeltaTime),
		MaxChargeAmount
	);

	// Debug visuel
	if (GEngine)
	{
		float ChargePercent = (CurrentChargeAmount / MaxChargeAmount) * 100.0f;
		GEngine->AddOnScreenDebugMessage(
			1,
			0.016f,
			FColor::Yellow,
			FString::Printf(TEXT("Charging: %.0f%%"), ChargePercent)
		);
	}
}

void UCombatHandler::ReleaseChargeAttack()
{
	if (!bIsCharging)
	{
		return;
	}

	UE_LOG(LogTemp, Warning, TEXT("Releasing charge: %.2f / %.2f"),
		CurrentChargeAmount, MaxChargeAmount);

	// Vérifier la charge minimale
	if (CurrentChargeAmount < MinChargeForRelease)
	{
		UE_LOG(LogTemp, Warning, TEXT("Charge too low, cancelling"));
		bIsCharging = false;
		CurrentChargeAmount = 0.0f;
		ChangeComboState(EComboState::Idle);
		StopChargeMontage();
		return;
	}

	// Récupérer l'attaque chargée
	FComboData ChargedAttack = GetComboData(EComboState::ChargedAttack);

	// Augmenter les dégâts selon la charge
	float ChargeMultiplier = 1.0f + (CurrentChargeAmount / MaxChargeAmount);
	ChargedAttack.BaseDamage *= ChargeMultiplier;
	ChargedAttack.Knockback *= ChargeMultiplier * 0.75f;

	// Vérifier la stamina
	if (!CombatCore->TryConsumeStamina(ChargedAttack.StaminaCost))
	{
		UE_LOG(LogTemp, Warning, TEXT("Not enough stamina for charged attack"));
		bIsCharging = false;
		CurrentChargeAmount = 0.0f;
		ChangeComboState(EComboState::Idle);
		StopChargeMontage();
		return;
	}

	// Mettre à jour l'état
	CurrentComboData = ChargedAttack;
	HitActorsThisAttack.Empty();
	ComboStartTime = GetWorld()->GetTimeSeconds();

	bool bHasReleaseAnimation = PlayChargedAttackReleaseMontage();

	if (bHasReleaseAnimation)
	{
		UE_LOG(LogTemp, Warning, TEXT("Charged attack with release animation"));
	}
	else
	{
		// Pas d'animation : créer hitbox immédiatement
		UE_LOG(LogTemp, Warning, TEXT("Charged attack without animation (fallback)"));
		CreateAttackHitboxes(ChargedAttack);

		if (AttackTimerHandle.IsValid())
		{
			GetWorld()->GetTimerManager().ClearTimer(AttackTimerHandle);
		}

		GetWorld()->GetTimerManager().SetTimer(
			AttackTimerHandle,
			[this]()
			{
				OnComboAnimationEnd();
			},
			ChargedAttack.ExecutionTime,
			false
		);
	}

	// Reset charge
	bIsCharging = false;
	CurrentChargeAmount = 0.0f;

	OnComboChanged.Broadcast(EComboState::ChargedAttack, EComboState::ChargedAttack, ChargedAttack);
}

bool UCombatHandler::PlayChargeMontage()
{
	if (!OwnerCharacter || !OwnerCharacter->GetMesh())
	{
		return false;
	}

	UAnimInstance* AnimInstance = OwnerCharacter->GetMesh()->GetAnimInstance();
	if (!AnimInstance)
	{
		return false;
	}

	UAnimMontage** MontagePtr = AttackMontages.Find(EComboState::ChargedAttack);
	if (!MontagePtr || !*MontagePtr)
	{
		return false;
	}

	ChargeMontage = *MontagePtr;
	AnimInstance->Montage_Play(ChargeMontage, 1.0f);
	AnimInstance->Montage_SetPlayRate(ChargeMontage, 0.5f);

	UE_LOG(LogTemp, Log, TEXT("Playing charge montage"));
	return true;
}

void UCombatHandler::StopChargeMontage()
{
	if (!ChargeMontage || !OwnerCharacter)
	{
		return;
	}

	UAnimInstance* AnimInstance = OwnerCharacter->GetMesh()->GetAnimInstance();
	if (AnimInstance && AnimInstance->Montage_IsPlaying(ChargeMontage))
	{
		AnimInstance->Montage_Stop(0.2f, ChargeMontage);
	}

	ChargeMontage = nullptr;
}

bool UCombatHandler::PlayChargedAttackReleaseMontage()
{
	return PlayAttackMontage(EComboState::ChargedAttack);
}

// ============================================================================
// DÉFENSE - PARRY & DODGE
// ============================================================================

bool UCombatHandler::TryParry(const FDamageData& IncomingDamage)
{
	if (bIsParrying || !CombatCore->TryConsumeStamina(ParryStaminaCost))
	{
		return false;
	}

	bIsParrying = true;
	ChangeComboState(EComboState::Parrying);

	// Timer pour la fenêtre de parry
	if (ParryTimerHandle.IsValid())
	{
		GetWorld()->GetTimerManager().ClearTimer(ParryTimerHandle);
	}

	GetWorld()->GetTimerManager().SetTimer(
		ParryTimerHandle,
		[this]()
		{
			bIsParrying = false;
			ChangeComboState(EComboState::Idle);
		},
		ParryWindow,
		false
	);

	UE_LOG(LogTemp, Warning, TEXT("Parry started!"));
	return true;
}

void UCombatHandler::OnParrySuccess(AActor* Attacker, const FDamageData& DamageData)
{
	if (!Attacker)
	{
		return;
	}

	// Knockback l'attaquant en arrière
	if (ACharacter* AttackingCharacter = Cast<ACharacter>(Attacker))
	{
		FVector KnockbackVector = (Attacker->GetActorLocation() - OwnerCharacter->GetActorLocation())
			.GetSafeNormal() * DamageData.Knockback * -0.5f;
		AttackingCharacter->GetCharacterMovement()->Velocity += KnockbackVector;
	}

	UE_LOG(LogTemp, Warning, TEXT("Parry successful on %s!"), *Attacker->GetName());
}

bool UCombatHandler::TryDodge()
{
	if (bIsDodging || !CombatCore->TryConsumeStamina(DodgeStaminaCost))
	{
		return false;
	}

	bIsDodging = true;
	bIsInvulnerable = true;
	InvulnerabilityTimer = DodgeDuration;

	ChangeComboState(EComboState::Dodging);
	DodgeTimer = DodgeDuration;

	// Jouer animation de dodge si existe
	PlayDodgeAnimation();

	UE_LOG(LogTemp, Warning, TEXT("Dodge started! Invulnerable for %.2f sec"), DodgeDuration);

	return true;
}

void UCombatHandler::PlayDodgeAnimation()
{
	if (!OwnerCharacter || !OwnerCharacter->GetMesh())
	{
		return;
	}

	UAnimInstance* AnimInstance = OwnerCharacter->GetMesh()->GetAnimInstance();
	if (!AnimInstance)
	{
		return;
	}

	// À implémenter selon vos animations
	// AnimInstance->Montage_Play(DodgeMontage);
}

void UCombatHandler::UpdateDodge(float DeltaTime)
{
	DodgeTimer -= DeltaTime;

	if (DodgeTimer <= 0.0f)
	{
		bIsDodging = false;
		// Invulnérabilité reste active jusqu'à InvulnerabilityTimer
		ChangeComboState(EComboState::Idle);

		UE_LOG(LogTemp, Warning, TEXT("Dodge finished"));
	}
}

// ============================================================================
// UTILITAIRES
// ============================================================================

bool UCombatHandler::CanAttack() const
{
	// Vérifications basiques
	if (!CombatCore || !CombatCore->IsAlive())
	{
		return false;
	}

	// Ne pas pouvoir attaquer si:
	// - En parry
	// - En dodge
	// - Invulnérable
	if (bIsParrying || bIsDodging || bIsInvulnerable)
	{
		return false;
	}

	// ★ IMPORTANT: Permettre les attaques en chaînage!
	// Si on est en train d'attaquer mais dans la fenêtre de chaînage, c'est OK
	if (CurrentComboState == EComboState::Idle)
	{
		// Pas en combat, on peut commencer
		return true;
	}

	// ★ NOUVEAU: Vérifier si on est dans la fenêtre de combo
	// Si oui, on peut chaîner l'attaque
	float ElapsedTime = GetWorld()->GetTimeSeconds() - ComboStartTime;
	if (ElapsedTime <= CurrentComboData.ComboWindowDuration)
	{
		// Dans la fenêtre de combo, on peut chaîner
		UE_LOG(LogTemp, Log, TEXT("CanAttack: YES - In combo window (%.2f/%.2f sec)"),
			ElapsedTime, CurrentComboData.ComboWindowDuration);
		return true;
	}

	// Hors de la fenêtre de combo
	return false;
}

float UCombatHandler::GetComboWindowTimeRemaining() const
{
	if (ComboStartTime <= 0.0f)
	{
		return 0.0f;
	}

	float ElapsedTime = GetWorld()->GetTimeSeconds() - ComboStartTime;
	return FMath::Max(0.0f, CurrentComboData.ComboWindowDuration - ElapsedTime);
}

FComboData UCombatHandler::GetComboData(EComboState ComboState) const
{
	FComboData DefaultAttack;

	switch (ComboState)
	{
	case EComboState::FirstAttack:
		DefaultAttack.ComboID = TEXT("FirstAttack");
		DefaultAttack.BaseDamage = 15.0f;
		DefaultAttack.StaminaCost = 12.0f;
		DefaultAttack.ExecutionTime = 0.7f;
		DefaultAttack.Knockback = 200.0f;
		DefaultAttack.bCanCombo = true;
		DefaultAttack.ComboWindowDuration = 1.0f;
		break;

	case EComboState::SecondAttack:
		DefaultAttack.ComboID = TEXT("SecondAttack");
		DefaultAttack.BaseDamage = 25.0f;
		DefaultAttack.StaminaCost = 18.0f;
		DefaultAttack.ExecutionTime = 0.8f;
		DefaultAttack.Knockback = 300.0f;
		DefaultAttack.bCanCombo = true;
		DefaultAttack.ComboWindowDuration = 1.2f;
		break;

	case EComboState::ThirdAttack:
		DefaultAttack.ComboID = TEXT("ThirdAttack");
		DefaultAttack.BaseDamage = 35.0f;
		DefaultAttack.StaminaCost = 25.0f;
		DefaultAttack.ExecutionTime = 1.0f;
		DefaultAttack.Knockback = 500.0f;
		DefaultAttack.bCanCombo = false;
		DefaultAttack.ComboWindowDuration = 1.5f;
		break;

	case EComboState::ChargedAttack:
		DefaultAttack.ComboID = TEXT("ChargedAttack");
		DefaultAttack.BaseDamage = 50.0f;
		DefaultAttack.StaminaCost = 40.0f;
		DefaultAttack.ExecutionTime = 1.2f;
		DefaultAttack.Knockback = 800.0f;
		DefaultAttack.bCanCombo = false;
		DefaultAttack.ComboWindowDuration = 1.8f;
		DefaultAttack.StunDuration = 0.3f;
		break;

	case EComboState::SpecialAttack:
		DefaultAttack.ComboID = TEXT("SpecialAttack");
		DefaultAttack.BaseDamage = 60.0f;
		DefaultAttack.StaminaCost = 50.0f;
		DefaultAttack.ExecutionTime = 1.5f;
		DefaultAttack.Knockback = 1000.0f;
		DefaultAttack.bCanCombo = false;
		DefaultAttack.ComboWindowDuration = 2.0f;
		DefaultAttack.StunDuration = 0.5f;
		break;

	default:
		DefaultAttack.ComboID = TEXT("DefaultAttack");
		DefaultAttack.BaseDamage = 10.0f;
		DefaultAttack.StaminaCost = 5.0f;
		DefaultAttack.ExecutionTime = 0.5f;
		break;
	}

	return DefaultAttack;
}

void UCombatHandler::CacheComboData(const FComboData& InData)
{
	CurrentComboData = InData;
}

// ============================================================================
// EFFETS VISUELS & SONORES
// ============================================================================

void UCombatHandler::PlayHitEffects(const FVector& HitLocation, bool bIsCritical)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// Particules
	UParticleSystem* EffectToSpawn = bIsCritical ? CriticalHitEffect : HitSparkEffect;
	if (EffectToSpawn)
	{
		UGameplayStatics::SpawnEmitterAtLocation(
			World,
			EffectToSpawn,
			HitLocation,
			FRotator::ZeroRotator,
			FVector(1.5f),
			true,
			EPSCPoolMethod::AutoRelease
		);
	}

	// Son
	USoundBase* SoundToPlay = bIsCritical ? CriticalHitSound : HitSound;
	if (SoundToPlay)
	{
		UGameplayStatics::PlaySoundAtLocation(
			World,
			SoundToPlay,
			HitLocation,
			1.0f,
			1.0f
		);
	}

	// Camera shake
	if (APlayerController* PC = World->GetFirstPlayerController())
	{
		TSubclassOf<UCameraShakeBase> ShakeClass = bIsCritical ?
			CriticalHitCameraShake : HitCameraShake;

		if (ShakeClass)
		{
			PC->ClientStartCameraShake(ShakeClass);
		}
	}

#if UE_BUILD_DEBUG
	DrawDebugSphere(
		World,
		HitLocation,
		30.0f,
		16,
		bIsCritical ? FColor::Yellow : FColor::Red,
		false,
		1.0f
	);
#endif
}

void UCombatHandler::PlaySwingEffect()
{
	if (!OwnerCharacter || !SwingSound)
	{
		return;
	}

	UGameplayStatics::PlaySoundAtLocation(
		GetWorld(),
		SwingSound,
		OwnerCharacter->GetActorLocation()
	);
}

void UCombatHandler::ApplyHitstop(float Duration)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// Ralentir le temps globalement
	UGameplayStatics::SetGlobalTimeDilation(World, 0.05f);

	// Restaurer après la durée
	FTimerHandle HitstopTimer;
	World->GetTimerManager().SetTimer(
		HitstopTimer,
		[World]()
		{
			if (World)
			{
				UGameplayStatics::SetGlobalTimeDilation(World, 1.0f);
			}
		},
		Duration,
		false
	);
}

// ============================================================================
// DESTRUCTION & CLEANUP
// ============================================================================

void UCombatHandler::BeginDestroy()
{
	if (UWorld* World = GetWorld())
	{
		FTimerManager& TimerManager = World->GetTimerManager();

		if (AttackTimerHandle.IsValid())
		{
			TimerManager.ClearTimer(AttackTimerHandle);
		}

		if (ParryTimerHandle.IsValid())
		{
			TimerManager.ClearTimer(ParryTimerHandle);
		}
	}

	// Nettoyer les delegates
	if (IsValid(HitboxSystem))
	{
		HitboxSystem->OnHitboxHit.RemoveDynamic(this, &UCombatHandler::OnHitDetected);
	}

	Super::BeginDestroy();
}


void UCombatHandler::ExecuteAttack(const FComboData& AttackData)
{
	// Cette fonction est appelée par le système de combat
	// Pour l'instant, elle est gérée par TryStartAttack + AnimNotify

	if (!CombatCore->TryConsumeStamina(AttackData.StaminaCost))
	{
		UE_LOG(LogTemp, Warning, TEXT("ExecuteAttack: Not enough stamina!"));
		CancelCombo();
		return;
	}

	CacheComboData(AttackData);

	UE_LOG(LogTemp, Warning, TEXT("ExecuteAttack: %s executed"), *AttackData.ComboID.ToString());
}

void UCombatHandler::PerformHitDetection(const FComboData& AttackData)
{
	// La détection réelle se fait via HitboxDetectionSystem
	// Cette fonction peut être utilisée pour du debug

	if (!OwnerCharacter || !HitboxSystem)
	{
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("PerformHitDetection: Checking for hits with attack %s"),
		*AttackData.ComboID.ToString());
}

void UCombatHandler::OnDodgeStart()
{
	// Appelé au début du dodge
	// Peut être utilisé pour des effets spéciaux

	if (!OwnerCharacter)
	{
		return;
	}

	UE_LOG(LogTemp, Warning, TEXT("OnDodgeStart: Player is now invulnerable for %.2fs"), DodgeDuration);
}

void UCombatHandler::OnDodgeEnd()
{
	// Appelé à la fin du dodge

	if (!OwnerCharacter)
	{
		return;
	}

	bIsDodging = false;
	ChangeComboState(EComboState::Idle);

	UE_LOG(LogTemp, Warning, TEXT("OnDodgeEnd: Dodge finished, back to idle"));
}