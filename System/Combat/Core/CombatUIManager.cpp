// CombatUIManager.cpp

#include "System/Combat/Core/CombatUIManager.h"
#include "System/Combat/Component/CombatIntegrationManager.h"
#include "System/Combat/Player/EnemyAICombat.h"
#include "Blueprint/UserWidget.h"

ACombatUIManager::ACombatUIManager()
{
	PrimaryActorTick.bCanEverTick = false;
}

void ACombatUIManager::BeginPlay()
{
	Super::BeginPlay();

	// Setup des UI du joueur
	SetupPlayerHealthBar();
	SetupComboCounter();

	UE_LOG(LogTemp, Log, TEXT("CombatUIManager initialized"));
}

void ACombatUIManager::Initialize(UCombatIntegrationManager* InCombatManager)
{
	CombatManager = InCombatManager;

	if (!CombatManager)
	{
		UE_LOG(LogTemp, Error, TEXT("CombatUIManager::Initialize - Invalid CombatManager"));
		return;
	}

	BindCombatEvents();

	UE_LOG(LogTemp, Log, TEXT("CombatUIManager initialized with CombatManager"));
}

// ============= PLAYER UI =============

void ACombatUIManager::UpdatePlayerHealthBar(float CurrentHealth, float MaxHealth)
{
	if (MaxHealth <= 0.0f)
	{
		return;
	}

	float HealthPercent = CurrentHealth / MaxHealth;

	UE_LOG(LogTemp, Log, TEXT("Player Health: %.1f%% (%.1f / %.1f)"),
		HealthPercent * 100.0f, CurrentHealth, MaxHealth);
}

void ACombatUIManager::UpdatePlayerStaminaBar(float CurrentStamina, float MaxStamina)
{
	if (MaxStamina <= 0.0f)
	{
		return;
	}

	float StaminaPercent = CurrentStamina / MaxStamina;

	UE_LOG(LogTemp, Log, TEXT("Player Stamina: %.1f%% (%.1f / %.1f)"),
		StaminaPercent * 100.0f, CurrentStamina, MaxStamina);
}

// ============= COMBAT UI =============

void ACombatUIManager::UpdateComboCounter(EComboState CurrentCombo, float WindowTimeRemaining)
{
	FString ComboNames[] = {
		TEXT("Idle"),
		TEXT("First Attack"),
		TEXT("Second Attack"),
		TEXT("Third Attack"),
		TEXT("Charged Attack"),
		TEXT("Special Attack"),
		TEXT("Parrying"),
		TEXT("Dodging"),
		TEXT("Stunned"),
		TEXT("Dead")
	};

	int32 ComboIndex = static_cast<int32>(CurrentCombo);
	if (ComboIndex >= 0 && ComboIndex < 10)
	{
		UE_LOG(LogTemp, Log, TEXT("Combo: %s (Window: %.2fs)"),
			*ComboNames[ComboIndex], WindowTimeRemaining);
	}
}

void ACombatUIManager::UpdateComboChain(int32 ComboCount)
{
	UE_LOG(LogTemp, Log, TEXT("Combo Chain: x%d"), ComboCount);
}

// ============= DAMAGE & FEEDBACK =============

void ACombatUIManager::ShowDamageNumber(float DamageAmount, FVector WorldLocation, bool bIsCritical)
{
	FString DamageText = FString::Printf(TEXT("%.0f"), DamageAmount);

	UE_LOG(LogTemp, Log, TEXT("Damage: %s %s at (%.0f, %.0f, %.0f)"),
		bIsCritical ? TEXT("[CRIT]") : TEXT(""),
		*DamageText,
		WorldLocation.X, WorldLocation.Y, WorldLocation.Z);
}

void ACombatUIManager::ShowParrySuccess(FVector WorldLocation)
{
	UE_LOG(LogTemp, Warning, TEXT("Parry successful at (%.0f, %.0f, %.0f)!"),
		WorldLocation.X, WorldLocation.Y, WorldLocation.Z);
}

void ACombatUIManager::ShowDodgeSuccess()
{
	UE_LOG(LogTemp, Warning, TEXT("Dodge successful!"));
}

// ============= VISUAL EFFECTS =============

void ACombatUIManager::PlayHitScreenShake(float Intensity)
{
	if (!GetWorld())
	{
		return;
	}

	APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	if (!PlayerController || !PlayerController->PlayerCameraManager)
	{
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("Screen shake: %.2f"), Intensity);

	// À implémenter : appliquer le camera shake
	// Exemple: PlayerController->PlayerCameraManager->PlayCameraShake(...)
}

void ACombatUIManager::PlayCriticalHitEffect(FVector Location)
{
	UE_LOG(LogTemp, Warning, TEXT("Critical hit effect at (%.0f, %.0f, %.0f)"),
		Location.X, Location.Y, Location.Z);

	// À implémenter : spawner un effet VFX
}

void ACombatUIManager::PlayParryEffect(FVector Location)
{
	UE_LOG(LogTemp, Warning, TEXT("Parry effect at (%.0f, %.0f, %.0f)"),
		Location.X, Location.Y, Location.Z);

	// À implémenter : spawner un effet VFX
}

void ACombatUIManager::PlayComboIndicator(int32 ComboLevel)
{
	switch (ComboLevel)
	{
	case 1:
		UE_LOG(LogTemp, Log, TEXT("Combo Level 1 - Single Hit"));
		break;
	case 2:
		UE_LOG(LogTemp, Log, TEXT("Combo Level 2 - Double Hit"));
		break;
	case 3:
		UE_LOG(LogTemp, Log, TEXT("Combo Level 3 - Triple Hit!"));
		break;
	default:
		UE_LOG(LogTemp, Warning, TEXT("Combo Level %d - ULTRA COMBO!!!"), ComboLevel);
		break;
	}
}

// ============= INTERNAL FUNCTIONS =============

void ACombatUIManager::SetupPlayerHealthBar()
{
	if (!PlayerHealthBarWidgetClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("CombatUIManager: PlayerHealthBarWidgetClass not set"));
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("CombatUIManager: Player health bar setup"));
}

void ACombatUIManager::SetupComboCounter()
{
	if (!ComboCounterWidgetClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("CombatUIManager: ComboCounterWidgetClass not set"));
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("CombatUIManager: Combo counter setup"));
}

void ACombatUIManager::BindCombatEvents()
{
	if (!CombatManager)
	{
		UE_LOG(LogTemp, Warning, TEXT("CombatUIManager: CombatManager not set"));
		return;
	}

	// Bind les événements du combat au UI manager
	// À compléter selon vos événements existants
	UE_LOG(LogTemp, Log, TEXT("CombatUIManager: Combat events bound"));
}