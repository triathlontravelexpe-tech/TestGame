#include "System/Combat/Core/CombatSystemCore.h"
#include "Kismet/GameplayStatics.h"

UCombatSystemCore::UCombatSystemCore()
{
	// UCombatSystemCore n'est pas un composant, pas de tick
}

void UCombatSystemCore::InitializeCombatStats(const FCombatStats& InStats)
{
	CombatStats = InStats;

	// Cache les valeurs les plus utilisées pour éviter les lookups répétés
	CachedCritChance = CombatStats.CriticalChance;
	CachedAttackPower = CombatStats.AttackPower;

#if UE_BUILD_DEBUG
	UE_LOG(LogTemp, Warning, TEXT("CombatSystemCore initialized - Health: %.1f, Stamina: %.1f"),
		CombatStats.CurrentHealth, CombatStats.CurrentStamina);
#endif
}

void UCombatSystemCore::ApplyDamage(FDamageData& DamageData)
{
	if (!CombatStats.IsAlive())
	{
		return;
	}

	// Copier le dégât de base
	DamageData.ModifiedDamage = DamageData.BaseDamage * CachedAttackPower;

	// Appliquer le modificateur de défense
	float DefenseModifier = CalculateDamageModifier(DamageData.DamageType, CombatStats.DefensePower);
	DamageData.ModifiedDamage *= DefenseModifier;

	// Vérifier coup critique
	if (RollCriticalHit(CachedCritChance))
	{
		DamageData.bCriticalHit = true;
		DamageData.CriticalMultiplier = CombatStats.CriticalDamage;
	}

	// Appliquer le dégât final à la santé
	float FinalDamage = DamageData.GetFinalDamage();
	CombatStats.CurrentHealth = FMath::Max(0.0f, CombatStats.CurrentHealth - FinalDamage);

	// Appliquer le knockback si fourni
	if (DamageData.Knockback > 0.0f && DamageData.DamageCauser)
	{
		// Sera géré au niveau du personnage via la direction fournie
	}

	// Appliquer les stun si fourni
	if (DamageData.StunDuration > 0.0f)
	{
		// Sera géré au niveau du CombatHandler
	}

#if UE_BUILD_DEBUG
	if (DamageData.bCriticalHit)
	{
		UE_LOG(LogTemp, Warning, TEXT("CRITICAL HIT! Damage: %.1f"), FinalDamage);
	}
#endif
}

float UCombatSystemCore::CalculateDamageModifier(EDamageType DamageType, float DefenseValue)
{
	float Modifier = 1.0f;

	// Appliquer les résistances selon le type de dégât
	switch (DamageType)
	{
	case EDamageType::Fire:
		Modifier *= (1.0f - FMath::Clamp(CombatStats.FireResistance, 0.0f, 1.0f));
		break;
	case EDamageType::Ice:
		Modifier *= (1.0f - FMath::Clamp(CombatStats.IceResistance, 0.0f, 1.0f));
		break;
	case EDamageType::Lightning:
		Modifier *= (1.0f - FMath::Clamp(CombatStats.LightningResistance, 0.0f, 1.0f));
		break;
	case EDamageType::Bleed:
		Modifier *= (1.0f - FMath::Clamp(CombatStats.BleedResistance, 0.0f, 1.0f));
		break;
	case EDamageType::Physical:
	case EDamageType::Stun:
	default:
		break;
	}

	// Appliquer la défense du personnage
	Modifier *= (1.0f / (1.0f + (DefenseValue * 0.1f)));

	return FMath::Clamp(Modifier, 0.0f, 2.0f); // Limiter entre 0 et 2x
}

bool UCombatSystemCore::RollCriticalHit(float CriticalChance)
{
	return FMath::FRand() < CriticalChance;
}

bool UCombatSystemCore::TryConsumeStamina(float Amount)
{
	if (!CombatStats.HasStamina(Amount))
	{
		return false;
	}

	CombatStats.CurrentStamina -= Amount;
	StaminaRegenDelay = BaseStaminaRegenDelay;

	return true;
}

void UCombatSystemCore::RegenerateStamina(float DeltaTime)
{
	if (!CombatStats.IsAlive())
	{
		return;
	}

	// Décrémenter le délai avant regen
	if (StaminaRegenDelay > 0.0f)
	{
		StaminaRegenDelay -= DeltaTime;
		return;
	}

	// Régénérer la stamina
	if (CombatStats.CurrentStamina < CombatStats.MaxStamina)
	{
		CombatStats.CurrentStamina = FMath::Min(
			CombatStats.CurrentStamina + (CombatStats.StaminaRegenRate * DeltaTime),
			CombatStats.MaxStamina
		);
	}
}

void UCombatSystemCore::SetStaminaRegenDelay(float Delay)
{
	StaminaRegenDelay = FMath::Max(Delay, 0.0f);
}

void UCombatSystemCore::BeginDestroy()
{
	// Nettoyer les ressources si nécessaire
	Super::BeginDestroy();
}