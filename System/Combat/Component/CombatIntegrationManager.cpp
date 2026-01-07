// ============================================================================
// CombatIntegrationManager.cpp - FIXED Memory Management
// ============================================================================

#include "System/Combat/Component/CombatIntegrationManager.h"
#include "GameFramework/Character.h"
#include "System/Combat/Core/CombatSystemCore.h"
#include "System/Combat/Component/CombatHandler.h"
#include "System/Combat/Component/HitboxDetectionSystem.h"
#include "Player/AdventureCharacter.h"
#include "System/Combat/Player/EnemyAICombat.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "EngineUtils.h"

UCombatIntegrationManager::UCombatIntegrationManager()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.016f; // 60 FPS
}

void UCombatIntegrationManager::BeginPlay()
{
	Super::BeginPlay();

	PlayerCharacter = Cast<ACharacter>(GetOwner());
	if (!PlayerCharacter)
	{
		UE_LOG(LogTemp, Error, TEXT("CombatIntegrationManager must be attached to ACharacter"));
		return;
	}
}

void UCombatIntegrationManager::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	UpdateAttackHoldTime(DeltaTime);
}

void UCombatIntegrationManager::InitializeCombatSystem(ACharacter* InCharacter)
{
	if (!InCharacter)
	{
		UE_LOG(LogTemp, Error, TEXT("CombatIntegrationManager::InitializeCombatSystem - Invalid character"));
		return;
	}

	PlayerCharacter = InCharacter;

	UE_LOG(LogTemp, Warning, TEXT("============================================"));
	UE_LOG(LogTemp, Warning, TEXT("Initializing CombatIntegrationManager for %s"), *PlayerCharacter->GetName());
	UE_LOG(LogTemp, Warning, TEXT("============================================"));

	UWorld* World = PlayerCharacter->GetWorld();
	if (!World)
	{
		UE_LOG(LogTemp, Error, TEXT("CombatIntegrationManager::InitializeCombatSystem - Invalid world"));
		return;
	}

	// ================= ÉTAPE 1 : Créer CombatCore =================
	CombatCore = NewObject<UCombatSystemCore>(PlayerCharacter);
	if (CombatCore)
	{
		CombatCore->InitializeCombatStats(DefaultPlayerStats);
		UE_LOG(LogTemp, Warning, TEXT("✓ CombatCore créé"));
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("✗ Impossible de créer CombatCore!"));
		return;
	}

	// ================= ÉTAPE 2 : Créer HitboxDetectionSystem =================
	HitboxSystem = NewObject<UHitboxDetectionSystem>(PlayerCharacter, UHitboxDetectionSystem::StaticClass(), TEXT("HitboxSystem"));
	if (HitboxSystem)
	{
		HitboxSystem->RegisterComponent();
		UE_LOG(LogTemp, Warning, TEXT("✓ HitboxDetectionSystem créé et enregistré"));
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("✗ Impossible de créer HitboxDetectionSystem!"));
		return;
	}

	// ================= ÉTAPE 3 : Créer CombatHandler =================
	CombatHandler = NewObject<UCombatHandler>(PlayerCharacter, UCombatHandler::StaticClass(), TEXT("CombatHandler"));
	if (CombatHandler)
	{
		CombatHandler->RegisterComponent();
		UE_LOG(LogTemp, Warning, TEXT("✓ CombatHandler créé et enregistré"));
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("✗ Impossible de créer CombatHandler!"));
		return;
	}

	// ================= ÉTAPE 4 : Setup CombatHandler =================
	// Retarde le setup si le personnage n'a pas encore BeginPlay
	if (PlayerCharacter->HasActorBegunPlay())
	{
		CombatHandler->SetupCombatHandler(PlayerCharacter, CombatCore);
	}
	else
	{
		// Execute à la prochaine tick pour garantir que le personnage est ready
		World->GetTimerManager().SetTimerForNextTick([this]()
			{
				if (CombatHandler && PlayerCharacter)
				{
					CombatHandler->SetupCombatHandler(PlayerCharacter, CombatCore);
				}
			});
	}

	// ================= ÉTAPE 5 : Initialiser le système de combos =================
	InitializeComboSystem();

	UE_LOG(LogTemp, Warning, TEXT("============================================"));
	UE_LOG(LogTemp, Warning, TEXT("CombatIntegrationManager initialization COMPLÈTE"));
	UE_LOG(LogTemp, Warning, TEXT("============================================"));

#if UE_BUILD_DEBUG
	UE_LOG(LogTemp, Warning, TEXT("Combat System Summary:"));
	UE_LOG(LogTemp, Warning, TEXT("  - CombatCore: %s"), CombatCore ? TEXT("✓") : TEXT("✗"));
	UE_LOG(LogTemp, Warning, TEXT("  - HitboxSystem: %s"), HitboxSystem ? TEXT("✓") : TEXT("✗"));
	UE_LOG(LogTemp, Warning, TEXT("  - CombatHandler: %s"), CombatHandler ? TEXT("✓") : TEXT("✗"));
#endif
}

void UCombatIntegrationManager::SetupCombatInput()
{
	if (!PlayerCharacter)
	{
		return;
	}

	// L'assignement des inputs se fait dans le SetupPlayerInputComponent du personnage
}

void UCombatIntegrationManager::OnLightAttackPressed()
{
	if (!CombatHandler)
	{
		return;
	}
	bLightAttackHeld = true;
	LightAttackHoldTime = 0.0f;

	// Immédiatement essayer une attaque
	if (CombatHandler->CanAttack())
	{
		CombatHandler->TryStartAttack(EComboState::FirstAttack);
	}
}

void UCombatIntegrationManager::OnLightAttackReleased()
{
	bLightAttackHeld = false;
	LightAttackHoldTime = 0.0f;
}

void UCombatIntegrationManager::OnHeavyAttackPressed()
{
	if (!CombatHandler)
	{
		return;
	}

	bHeavyAttackHeld = true;
	HeavyAttackHoldTime = 0.0f;

	// Commencer à charger l'attaque
	CombatHandler->StartChargeAttack();
}

void UCombatIntegrationManager::OnHeavyAttackReleased()
{
	if (!CombatHandler)
	{
		return;
	}

	bHeavyAttackHeld = false;

	// Relâcher l'attaque chargée
	CombatHandler->ReleaseChargeAttack();

	HeavyAttackHoldTime = 0.0f;
}

void UCombatIntegrationManager::OnSpecialAttackPressed()
{
	if (!CombatHandler || !CombatHandler->CanAttack())
	{
		return;
	}

	CombatHandler->TryStartAttack(EComboState::SpecialAttack);
}

void UCombatIntegrationManager::OnParryPressed()
{
	if (!CombatHandler)
	{
		return;
	}

	CombatHandler->TryParry(FDamageData());
}

void UCombatIntegrationManager::OnDodgePressed()
{
	if (!CombatHandler)
	{
		return;
	}

	CombatHandler->TryDodge();
}

void UCombatIntegrationManager::InitializeComboSystem()
{
	// Définir les attaques par défaut
	CreateDefaultComboAttacks();
}

void UCombatIntegrationManager::RegisterComboAttack(EComboState ComboState, const FComboData& AttackData)
{
	if (ComboState == EComboState::Idle || ComboState == EComboState::Dead)
	{
		UE_LOG(LogTemp, Warning, TEXT("Cannot register combo for Idle or Dead state"));
		return;
	}

	ComboAttacks.Add(ComboState, AttackData);

#if UE_BUILD_DEBUG
	UE_LOG(LogTemp, Warning, TEXT("Combo registered: %s"), *AttackData.ComboID.ToString());
#endif
}

FComboData UCombatIntegrationManager::GetComboAttackData(EComboState ComboState) const
{
	if (const FComboData* AttackData = ComboAttacks.Find(ComboState))
	{
		return *AttackData;
	}

	// Retourner une attaque par défaut
	return FComboData();
}

void UCombatIntegrationManager::CreateDefaultComboAttacks()
{
	// === ATTAQUES PREMIÈRE COMBO ===
	FComboData FirstAttack;
	FirstAttack.ComboID = FName("Light_First");
	FirstAttack.BaseDamage = 15.0f;
	FirstAttack.StaminaCost = 12.0f;
	FirstAttack.ExecutionTime = 0.7f;
	FirstAttack.Knockback = 200.0f;
	FirstAttack.DamageType = EDamageType::Physical;
	FirstAttack.bCanCombo = true;
	FirstAttack.ComboWindowDuration = 1.0f;
	FirstAttack.StunDuration = 0.0f;
	ComboAttacks.Add(EComboState::FirstAttack, FirstAttack);

	// === ATTAQUES DEUXIÈME COMBO ===
	FComboData SecondAttack;
	SecondAttack.ComboID = FName("Light_Second");
	SecondAttack.BaseDamage = 25.0f;
	SecondAttack.StaminaCost = 18.0f;
	SecondAttack.ExecutionTime = 0.8f;
	SecondAttack.Knockback = 300.0f;
	SecondAttack.DamageType = EDamageType::Physical;
	SecondAttack.bCanCombo = true;
	SecondAttack.ComboWindowDuration = 1.2f;
	SecondAttack.StunDuration = 0.0f;
	ComboAttacks.Add(EComboState::SecondAttack, SecondAttack);

	// === ATTAQUES TROISIÈME COMBO ===
	FComboData ThirdAttack;
	ThirdAttack.ComboID = FName("Light_Third");
	ThirdAttack.BaseDamage = 35.0f;
	ThirdAttack.StaminaCost = 25.0f;
	ThirdAttack.ExecutionTime = 1.0f;
	ThirdAttack.Knockback = 500.0f;
	ThirdAttack.DamageType = EDamageType::Physical;
	ThirdAttack.bCanCombo = false;
	ThirdAttack.ComboWindowDuration = 1.5f;
	ThirdAttack.StunDuration = 0.0f;
	ComboAttacks.Add(EComboState::ThirdAttack, ThirdAttack);

	// === ATTAQUE CHARGÉE ===
	FComboData ChargedAttack;
	ChargedAttack.ComboID = FName("Heavy_Charged");
	ChargedAttack.BaseDamage = 50.0f;
	ChargedAttack.StaminaCost = 40.0f;
	ChargedAttack.ExecutionTime = 1.2f;
	ChargedAttack.Knockback = 800.0f;
	ChargedAttack.DamageType = EDamageType::Physical;
	ChargedAttack.bCanCombo = false;
	ChargedAttack.ComboWindowDuration = 1.8f;
	ChargedAttack.StunDuration = 0.3f;
	ComboAttacks.Add(EComboState::ChargedAttack, ChargedAttack);

	// === ATTAQUE SPÉCIALE ===
	FComboData SpecialAttack;
	SpecialAttack.ComboID = FName("Special_Attack");
	SpecialAttack.BaseDamage = 60.0f;
	SpecialAttack.StaminaCost = 50.0f;
	SpecialAttack.ExecutionTime = 1.5f;
	SpecialAttack.Knockback = 1000.0f;
	SpecialAttack.DamageType = EDamageType::Physical;
	SpecialAttack.bCanCombo = false;
	SpecialAttack.ComboWindowDuration = 2.0f;
	SpecialAttack.StunDuration = 0.5f;
	ComboAttacks.Add(EComboState::SpecialAttack, SpecialAttack);

#if UE_BUILD_DEBUG
	UE_LOG(LogTemp, Warning, TEXT("Default combo attacks initialized (%d total)"), ComboAttacks.Num());
#endif
}

void UCombatIntegrationManager::AcquireTarget(AEnemyAICombat* NewTarget)
{
	CurrentTarget = NewTarget;

#if UE_BUILD_DEBUG
	if (CurrentTarget)
	{
		UE_LOG(LogTemp, Warning, TEXT("Target acquired: %s"), *NewTarget->GetName());
	}
#endif
}

void UCombatIntegrationManager::LoseTarget()
{
	CurrentTarget = nullptr;

#if UE_BUILD_DEBUG
	UE_LOG(LogTemp, Warning, TEXT("Target lost"));
#endif
}

void UCombatIntegrationManager::SwitchTarget(AEnemyAICombat* NewTarget)
{
	CurrentTarget = NewTarget;
}

AEnemyAICombat* UCombatIntegrationManager::FindNearestEnemy(float SearchRadius)
{
	if (!PlayerCharacter)
	{
		return nullptr;
	}

	AEnemyAICombat* NearestEnemy = nullptr;
	float NearestDistance = SearchRadius;

	// Chercher tous les ennemis dans le monde
	for (TActorIterator<AEnemyAICombat> ActorItr(GetWorld()); ActorItr; ++ActorItr)
	{
		AEnemyAICombat* Enemy = *ActorItr;
		if (Enemy && Enemy->GetCombatCore() && Enemy->GetCombatCore()->IsAlive())
		{
			float Distance = FVector::Dist(PlayerCharacter->GetActorLocation(), Enemy->GetActorLocation());
			if (Distance < NearestDistance)
			{
				NearestDistance = Distance;
				NearestEnemy = Enemy;
			}
		}
	}

	return NearestEnemy;
}

void UCombatIntegrationManager::ToggleDebugMode()
{
	bDebugMode = !bDebugMode;

	if (HitboxSystem)
	{
		HitboxSystem->SetDebugVisualize(bDebugMode);
	}

#if UE_BUILD_DEBUG
	UE_LOG(LogTemp, Warning, TEXT("Debug mode: %s"), bDebugMode ? TEXT("ON") : TEXT("OFF"));
#endif
}

void UCombatIntegrationManager::PrintCombatStats() const
{
	if (!CombatCore)
	{
		return;
	}

	const FCombatStats& Stats = CombatCore->GetCombatStats();

	UE_LOG(LogTemp, Warning, TEXT("=== COMBAT STATS ==="));
	UE_LOG(LogTemp, Warning, TEXT("Health: %.1f / %.1f"), Stats.CurrentHealth, Stats.MaxHealth);
	UE_LOG(LogTemp, Warning, TEXT("Stamina: %.1f / %.1f"), Stats.CurrentStamina, Stats.MaxStamina);
	UE_LOG(LogTemp, Warning, TEXT("Attack Power: %.2f"), Stats.AttackPower);
	UE_LOG(LogTemp, Warning, TEXT("Defense Power: %.2f"), Stats.DefensePower);
	UE_LOG(LogTemp, Warning, TEXT("Critical Chance: %.2f%%"), Stats.CriticalChance * 100.0f);
	UE_LOG(LogTemp, Warning, TEXT("===================="));
}

void UCombatIntegrationManager::UpdateAttackHoldTime(float DeltaTime)
{
	if (bLightAttackHeld)
	{
		LightAttackHoldTime += DeltaTime;
	}

	if (bHeavyAttackHeld)
	{
		HeavyAttackHoldTime += DeltaTime;
	}
}

void UCombatIntegrationManager::OnWeaponEquipped(AEquipableToolBase* NewWeapon)
{
	CurrentWeapon = NewWeapon;
}

void UCombatIntegrationManager::OnWeaponUnequipped()
{
	CurrentWeapon = nullptr;
}

void UCombatIntegrationManager::SetupPlayerInputComponent(class UEnhancedInputComponent* EnhancedInputComponent)
{
	// Cette fonction est appelée depuis le SetupPlayerInputComponent du personnage
	if (!EnhancedInputComponent)
	{
		return;
	}

	// Les bindings d'inputs se font dans le SetupPlayerInputComponent du personnage
}