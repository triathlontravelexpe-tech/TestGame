// WB_HealthBar.cpp - VERSION AMÉLIORÉE

#include "System/Health/UI/WB_HealthBar.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "System/Health/Component/PlayerHealthComponent.h"
#include "TimerManager.h"

void UWB_HealthBar::NativeConstruct()
{
	Super::NativeConstruct();

	// Initialiser les valeurs d'animation
	CurrentDisplayedHealth = 1.0f;
	TargetDisplayedHealth = 1.0f;

	// Cacher les indicateurs par défaut
	if (LowHealthWarning)
	{
		LowHealthWarning->SetVisibility(ESlateVisibility::Hidden);
	}

	if (InvulnerabilityIndicator)
	{
		InvulnerabilityIndicator->SetVisibility(ESlateVisibility::Hidden);
	}
}

void UWB_HealthBar::NativeDestruct()
{
	if (TargetHealthComponent.IsValid())
	{
		TargetHealthComponent->OnHealthChanged.RemoveAll(this);
		TargetHealthComponent->OnArmorChanged.RemoveAll(this);
		TargetHealthComponent->OnHealthStateChanged.RemoveAll(this);
	}

	// Nettoyer les timers
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(LowHealthPulseHandle);
	}

	Super::NativeDestruct();
}

void UWB_HealthBar::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// Animer le changement de santé
	if (bAnimateHealthChange && HealthProgressBar)
	{
		if (FMath::Abs(CurrentDisplayedHealth - TargetDisplayedHealth) > 0.001f)
		{
			CurrentDisplayedHealth = FMath::FInterpTo(
				CurrentDisplayedHealth,
				TargetDisplayedHealth,
				InDeltaTime,
				HealthChangeAnimSpeed
			);

			HealthProgressBar->SetPercent(CurrentDisplayedHealth);
		}
	}

	// Mettre à jour l'indicateur d'invulnérabilité
	UpdateInvulnerabilityIndicator();
}

void UWB_HealthBar::SetTargetHealthComponent(UBaseHealthComponent* NewHealthComponent)
{
	// Unbind des anciens delegates
	if (TargetHealthComponent.IsValid())
	{
		TargetHealthComponent->OnHealthChanged.RemoveAll(this);
		TargetHealthComponent->OnArmorChanged.RemoveAll(this);
		TargetHealthComponent->OnHealthStateChanged.RemoveAll(this);
	}

	// Set le nouveau component
	TargetHealthComponent = NewHealthComponent;

	if (TargetHealthComponent.IsValid())
	{
		// Bind les nouveaux delegates
		TargetHealthComponent->OnHealthChanged.AddDynamic(
			this, &UWB_HealthBar::OnHealthChanged
		);
		TargetHealthComponent->OnArmorChanged.AddDynamic(
			this, &UWB_HealthBar::OnArmorChanged
		);
		TargetHealthComponent->OnHealthStateChanged.AddDynamic(
			this, &UWB_HealthBar::OnHealthStateChanged
		);

		// Initialiser l'UI avec les valeurs actuelles
		OnHealthChanged(
			TargetHealthComponent->GetCurrentHealth(),
			TargetHealthComponent->GetMaxHealth()
		);

		OnArmorChanged(
			TargetHealthComponent->GetCurrentArmor(),
			TargetHealthComponent->MaxArmor
		);
	}
}

UBaseHealthComponent* UWB_HealthBar::GetTargetHealthComponent() const
{
	return TargetHealthComponent.Get();
}

// ============= CALLBACKS =============

void UWB_HealthBar::OnHealthChanged(float NewHealth, float MaxHealth)
{
	if (!TargetHealthComponent.IsValid())
	{
		return;
	}

	float HealthPercent = MaxHealth > 0.f ? NewHealth / MaxHealth : 0.f;

	// Mise à jour de la barre de santé
	if (HealthProgressBar)
	{
		if (bAnimateHealthChange)
		{
			TargetDisplayedHealth = HealthPercent;
		}
		else
		{
			CurrentDisplayedHealth = HealthPercent;
			TargetDisplayedHealth = HealthPercent;
			HealthProgressBar->SetPercent(HealthPercent);
		}

		// Mettre à jour la couleur
		UpdateHealthColor(HealthPercent);
	}

	// Avertissement santé basse
	UpdateLowHealthWarning(HealthPercent);

	// Événement Blueprint
	ShowDamageFlash();
}

void UWB_HealthBar::OnArmorChanged(float NewArmor, float MaxArmor)
{
	if (!ArmorProgressBar)
	{
		return;
	}

	float ArmorPercent = MaxArmor > 0.f ? NewArmor / MaxArmor : 0.f;
	ArmorProgressBar->SetPercent(ArmorPercent);

	// Cacher la barre d'armor si pas d'armor
	if (MaxArmor <= 0.0f)
	{
		ArmorProgressBar->SetVisibility(ESlateVisibility::Hidden);
	}
	else
	{
		ArmorProgressBar->SetVisibility(ESlateVisibility::Visible);
	}
}

void UWB_HealthBar::OnHealthStateChanged(EHealthState NewState)
{
	// Réagir aux changements d'état
	switch (NewState)
	{
	case EHealthState::Dead:
		OnPlayerDeath();
		break;

	case EHealthState::Critical:
		// Démarrer l'effet de pulsation
		if (LowHealthWarning && !LowHealthPulseHandle.IsValid())
		{
			GetWorld()->GetTimerManager().SetTimer(
				LowHealthPulseHandle,
				[this]()
				{
					if (LowHealthWarning)
					{
						bLowHealthPulseState = !bLowHealthPulseState;
						LowHealthWarning->SetOpacity(bLowHealthPulseState ? 1.0f : 0.3f);
					}
				},
				0.5f,
				true
			);
		}
		break;

	default:
		// Arrêter l'effet de pulsation
		if (LowHealthPulseHandle.IsValid())
		{
			GetWorld()->GetTimerManager().ClearTimer(LowHealthPulseHandle);
			LowHealthPulseHandle.Invalidate();
		}
		break;
	}

#if UE_BUILD_DEBUG
	UE_LOG(LogTemp, Log, TEXT("Health State Changed: %s"),
		*UEnum::GetValueAsString(NewState));
#endif
}

// ============= VISUAL FEEDBACK =============

void UWB_HealthBar::UpdateHealthColor(float HealthPercent)
{
	if (!HealthProgressBar)
	{
		return;
	}

	FLinearColor NewColor;

	if (HealthPercent <= CriticalThreshold)
	{
		NewColor = CriticalColor;
	}
	else if (HealthPercent <= DamagedThreshold)
	{
		// Interpoler entre Damaged et Critical
		float Alpha = (HealthPercent - CriticalThreshold) / (DamagedThreshold - CriticalThreshold);
		NewColor = FMath::Lerp(CriticalColor, DamagedColor, Alpha);
	}
	else
	{
		// Interpoler entre Healthy et Damaged
		float Alpha = (HealthPercent - DamagedThreshold) / (1.0f - DamagedThreshold);
		NewColor = FMath::Lerp(DamagedColor, HealthyColor, Alpha);
	}

	HealthProgressBar->SetFillColorAndOpacity(NewColor);
}

void UWB_HealthBar::UpdateLowHealthWarning(float HealthPercent)
{
	if (!LowHealthWarning)
	{
		return;
	}

	if (HealthPercent <= CriticalThreshold)
	{
		LowHealthWarning->SetVisibility(ESlateVisibility::Visible);
	}
	else
	{
		LowHealthWarning->SetVisibility(ESlateVisibility::Hidden);
	}
}

void UWB_HealthBar::UpdateInvulnerabilityIndicator()
{
	if (!InvulnerabilityIndicator || !TargetHealthComponent.IsValid())
	{
		return;
	}

	UPlayerHealthComponent* PlayerHealth = Cast<UPlayerHealthComponent>(TargetHealthComponent.Get());
	if (!PlayerHealth)
	{
		return;
	}

	if (PlayerHealth->IsInvulnerable())
	{
		InvulnerabilityIndicator->SetVisibility(ESlateVisibility::Visible);

		// Faire clignoter l'indicateur
		float TimeRemaining = PlayerHealth->GetInvulnerabilityTimeRemaining();
		float Alpha = FMath::Sin(GetWorld()->GetTimeSeconds() * 10.0f) * 0.5f + 0.5f;
		InvulnerabilityIndicator->SetOpacity(Alpha);
	}
	else
	{
		InvulnerabilityIndicator->SetVisibility(ESlateVisibility::Hidden);
	}
}

void UWB_HealthBar::ShowDamageFlash()
{
	// Cette fonction peut être implémentée en Blueprint pour un effet visuel
	// Exemple: Flash rouge, shake de l'UI, etc.
	OnDamageTaken(0.0f);  // Appeler l'événement Blueprint
}