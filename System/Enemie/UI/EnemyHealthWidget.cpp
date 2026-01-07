// EnemyHealthWidget.cpp

#include "System/Enemie/UI/EnemyHealthWidget.h"
#include "System/Enemie/Component/EnemyHealthComponent.h"
#include "System/Combat/Player/EnemyAICombat.h"

void UEnemyHealthWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// Bind au health component si déjà setté
	if (TargetEnemy && TargetEnemy->GetHealthComponent())
	{
		HealthComponent = TargetEnemy->GetHealthComponent();

		HealthComponent->OnHealthChanged.AddDynamic(this, &UEnemyHealthWidget::HandleHealthChanged);
		HealthComponent->OnStaggerChanged.AddDynamic(this, &UEnemyHealthWidget::HandleStaggerChanged);
		HealthComponent->OnHealthStateChanged.AddDynamic(this, &UEnemyHealthWidget::HandleHealthStateChanged);
	}

	// Récupère les widgets UMG par leurs noms
	HealthBar = Cast<UProgressBar>(GetWidgetFromName(FName("HealthBar")));
	HealthBarBackground = Cast<UProgressBar>(GetWidgetFromName(FName("HealthBarBackground")));
	StaggerBar = Cast<UProgressBar>(GetWidgetFromName(FName("StaggerBar")));
	StaggerBarGlow = Cast<UImage>(GetWidgetFromName(FName("StaggerBarGlow")));
	CriticalIndicatorLeft = Cast<UImage>(GetWidgetFromName(FName("CriticalIndicatorLeft")));
	CriticalIndicatorRigth = Cast<UImage>(GetWidgetFromName(FName("CriticalIndicatorRigth")));
	MainContainer = Cast<UCanvasPanel>(GetWidgetFromName(FName("MainContainer")));

	// Setup initial
	UpdateHealthBar();
	UpdateStaggerBar();
}

void UEnemyHealthWidget::NativeDestruct()
{
	if (HealthComponent)
	{
		HealthComponent->OnHealthChanged.RemoveDynamic(this, &UEnemyHealthWidget::HandleHealthChanged);
		HealthComponent->OnStaggerChanged.RemoveDynamic(this, &UEnemyHealthWidget::HandleStaggerChanged);
		HealthComponent->OnHealthStateChanged.RemoveDynamic(this, &UEnemyHealthWidget::HandleHealthStateChanged);
	}

	Super::NativeDestruct();
}

void UEnemyHealthWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!HealthComponent || !TargetEnemy)
		return;

	// Smooth animation de la barre health
	CurrentHealthPercent = FMath::FInterpTo(
		CurrentHealthPercent,
		HealthComponent->GetHealthPercent(),
		InDeltaTime,
		HealthBarAnimationSpeed
	);

	// Smooth animation du background (bleed effect)
	CurrentHealthBarBackground = FMath::FInterpTo(
		CurrentHealthBarBackground,
		TargetHealthBarBackground,
		InDeltaTime,
		HealthBarBackgroundLagSpeed
	);

	if (HealthBar)
	{
		HealthBar->SetPercent(CurrentHealthPercent);
	}

	if (HealthBarBackground)
	{
		HealthBarBackground->SetPercent(CurrentHealthBarBackground);
	}

	// Update stagger bar
	CurrentStaggerPercent = HealthComponent->GetStaggerProgress();
	if (StaggerBar)
	{
		StaggerBar->SetPercent(CurrentStaggerPercent);
	}

	// Update timers pour les flash effects
	if (DamageFlashTimer > 0.0f)
	{
		DamageFlashTimer -= InDeltaTime;
		PlayDamageFlash();
	}

	if (StaggerFlashTimer > 0.0f)
	{
		StaggerFlashTimer -= InDeltaTime;
		PlayStaggerFlash();
	}
}

void UEnemyHealthWidget::InitializeWithEnemy(AEnemyAICombat* InTargetEnemy)
{
	if (!InTargetEnemy)
		return;

	TargetEnemy = InTargetEnemy;
	HealthComponent = TargetEnemy->GetHealthComponent();

	if (!HealthComponent)
	{
		UE_LOG(LogTemp, Warning, TEXT("EnemyHealthWidget: TargetEnemy has no HealthComponent!"));
		return;
	}

	// Bind les delegues
	HealthComponent->OnHealthChanged.AddDynamic(this, &UEnemyHealthWidget::HandleHealthChanged);
	HealthComponent->OnStaggerChanged.AddDynamic(this, &UEnemyHealthWidget::HandleStaggerChanged);
	HealthComponent->OnHealthStateChanged.AddDynamic(this, &UEnemyHealthWidget::HandleHealthStateChanged);

	UpdateHealthBar();
	UpdateStaggerBar();
}

void UEnemyHealthWidget::UpdateEnemyReference(AEnemyAICombat* NewEnemy)
{
	if (HealthComponent)
	{
		HealthComponent->OnHealthChanged.RemoveDynamic(this, &UEnemyHealthWidget::HandleHealthChanged);
		HealthComponent->OnStaggerChanged.RemoveDynamic(this, &UEnemyHealthWidget::HandleStaggerChanged);
		HealthComponent->OnHealthStateChanged.RemoveDynamic(this, &UEnemyHealthWidget::HandleHealthStateChanged);
	}

	InitializeWithEnemy(NewEnemy);
}

void UEnemyHealthWidget::HandleHealthChanged(float NewHealth, float MaxHP)
{
	UpdateHealthBar();
	TargetHealthBarBackground = NewHealth / MaxHP;
	DamageFlashTimer = DamageFlashDuration;
}

void UEnemyHealthWidget::HandleStaggerChanged(bool bIsStaggered, EStaggerType StaggerType)
{
	if (bIsStaggered && !bWasStaggered)
	{
		PlayStaggerPulse();
		StaggerFlashTimer = StaggerFlashDuration;
	}

	bWasStaggered = bIsStaggered;
	UpdateStaggerBar();

	if (StaggerBarGlow)
	{
		StaggerBarGlow->SetVisibility(bIsStaggered ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
	}
}

void UEnemyHealthWidget::HandleHealthStateChanged(EHealthState NewState)
{
	LastHealthState = NewState;
	UpdateHealthBarColor(NewState);

	if (CriticalIndicatorLeft && CriticalIndicatorRigth)
	{
		bool bIsCritical = NewState == EHealthState::Critical;
		if (bIsCritical)
		{
			// Passe en rouge
			CriticalIndicatorLeft->SetColorAndOpacity(FLinearColor::Red);
			CriticalIndicatorRigth->SetColorAndOpacity(FLinearColor::Red);

			// Reset après 2 secondes
			GetWorld()->GetTimerManager().ClearTimer(CriticalIndicatorColorTimer);
			GetWorld()->GetTimerManager().SetTimer(
				CriticalIndicatorColorTimer,
				this,
				&ThisClass::ResetCriticalIndicatorColor,
				2.0f,
				false
			);
		}
	}

	if (NewState == EHealthState::Critical)
	{
		PlayCriticalPulse();
	}
}

void UEnemyHealthWidget::ResetCriticalIndicatorColor()
{
	if (CriticalIndicatorLeft && CriticalIndicatorRigth)
	{
		CriticalIndicatorLeft->SetColorAndOpacity(FLinearColor::White);
		CriticalIndicatorRigth->SetColorAndOpacity(FLinearColor::White);
	}
}

void UEnemyHealthWidget::UpdateHealthBar()
{
	if (!HealthComponent || !HealthBar)
		return;

	float HealthPercent = HealthComponent->GetHealthPercent();
}

void UEnemyHealthWidget::UpdateStaggerBar()
{
	if (!HealthComponent || !StaggerBar)
		return;

	float StaggerProgress = HealthComponent->GetStaggerProgress();
	StaggerBar->SetPercent(StaggerProgress);
}

void UEnemyHealthWidget::UpdateHealthBarColor(EHealthState CurrentState)
{
	if (!HealthBar)
		return;

	FLinearColor TargetColor = HealthyColor;

	switch (CurrentState)
	{
	case EHealthState::Healthy:
		TargetColor = HealthyColor;
		break;
	case EHealthState::Damaged:
		TargetColor = DamagedColor;
		break;
	case EHealthState::Critical:
		TargetColor = CriticalColor;
		break;
	case EHealthState::Staggered:
		TargetColor = StaggerColor;
		break;
	case EHealthState::Dead:
		TargetColor = FLinearColor::Black;
		break;
	default:
		break;
	}

	HealthBar->SetFillColorAndOpacity(TargetColor);
}

void UEnemyHealthWidget::PlayCriticalPulse()
{
	if (CriticalPulseAnim)
	{
		PlayAnimation(CriticalPulseAnim, 0.0f, 0);
	}
}

void UEnemyHealthWidget::PlayStaggerPulse()
{
	if (StaggerPulseAnim)
	{
		PlayAnimation(StaggerPulseAnim, 0.0f, 0);
	}
}

void UEnemyHealthWidget::PlayDamageFlash()
{
	if (!HealthBar)
		return;

	float FlashIntensity = DamageFlashTimer / DamageFlashDuration;
	FLinearColor FlashColor = FMath::Lerp(
		LastHealthState == EHealthState::Critical ? CriticalColor : DamagedColor,
		FLinearColor::White,
		FlashIntensity
	);

	HealthBar->SetFillColorAndOpacity(FlashColor);
}

void UEnemyHealthWidget::PlayStaggerFlash()
{
	if (!StaggerBar)
		return;

	float PulseIntensity = FMath::Sin(StaggerFlashTimer * PI * 2.0f);
	FLinearColor PulseColor = FMath::Lerp(
		StaggerColor,
		FLinearColor::White,
		FMath::Max(0.0f, PulseIntensity)
	);

	StaggerBar->SetFillColorAndOpacity(PulseColor);
}