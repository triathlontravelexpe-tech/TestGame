// EnemyHealthWidget.h

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/CanvasPanel.h"
#include "Components/Image.h"
#include "Animation/WidgetAnimation.h"
#include "System/Enemie/Component/EnemyHealthComponent.h"
#include "System/Combat/Core/CombatSystemCore.h"
#include "EnemyHealthWidget.generated.h"

class AEnemyAICombat;
class UEnemyHealthComponent;

/**
 * Widget de santé style God of War
 * Affiche la barre de vie et de stagger au-dessus de la tête de l'ennemi
 */
UCLASS()
class TESTGAME_API UEnemyHealthWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	// ============= INITIALIZATION =============

	UFUNCTION(BlueprintCallable, Category = "EnemyHealth|Setup")
	void InitializeWithEnemy(AEnemyAICombat* TargetEnemy);

	UFUNCTION(BlueprintCallable, Category = "EnemyHealth|Setup")
	void UpdateEnemyReference(AEnemyAICombat* NewEnemy);

protected:

	// ============= CALLBACKS =============

	UFUNCTION()
	void HandleHealthChanged(float NewHealth, float MaxHP);

	UFUNCTION()
	void HandleStaggerChanged(bool bIsStaggered, EStaggerType StaggerType);

	UFUNCTION()
	void HandleHealthStateChanged(EHealthState NewState);

	UFUNCTION()
	void ResetCriticalIndicatorColor();

	// ============= UPDATE FUNCTIONS =============

	void UpdateHealthBar();
	void UpdateStaggerBar();
	void UpdateHealthBarColor(EHealthState CurrentState);
	void PlayCriticalPulse();
	void PlayStaggerPulse();
	void PlayDamageFlash();
	void PlayStaggerFlash();

	// ============= WIDGET REFERENCES =============

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> HealthBar;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> HealthBarBackground;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> StaggerBar;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> StaggerBarGlow;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> CriticalIndicatorLeft;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> CriticalIndicatorRigth;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCanvasPanel> MainContainer;

	// ============= ANIMATIONS =============

	UPROPERTY()
	TObjectPtr<UWidgetAnimation> CriticalPulseAnim;

	UPROPERTY()
	TObjectPtr<UWidgetAnimation> StaggerPulseAnim;

	UPROPERTY()
	TObjectPtr<UWidgetAnimation> DamageFlashAnim;

	UPROPERTY()
	TObjectPtr<UWidgetAnimation> StaggerFlashAnim;

	// ============= ENEMY REFERENCE =============

	UPROPERTY()
	TObjectPtr<AEnemyAICombat> TargetEnemy;

	UPROPERTY()
	TObjectPtr<UEnemyHealthComponent> HealthComponent;

	// ============= STATE =============

	UPROPERTY(VisibleAnywhere, Category = "EnemyHealth|State")
	float CurrentHealthPercent = 1.0f;

	UPROPERTY(VisibleAnywhere, Category = "EnemyHealth|State")
	float CurrentStaggerPercent = 0.0f;

	UPROPERTY(VisibleAnywhere, Category = "EnemyHealth|State")
	EHealthState LastHealthState = EHealthState::Healthy;

	UPROPERTY(VisibleAnywhere, Category = "EnemyHealth|State")
	bool bWasStaggered = false;

	UPROPERTY(VisibleAnywhere, Category = "EnemyHealth|State")
	float TargetHealthBarBackground = 1.0f;

	UPROPERTY(VisibleAnywhere, Category = "EnemyHealth|State")
	float CurrentHealthBarBackground = 1.0f;

	// ============= TIMERS =============

	UPROPERTY(VisibleAnywhere, Category = "EnemyHealth|Internal")
	float DamageFlashTimer = 0.0f;

	UPROPERTY(EditAnywhere, Category = "EnemyHealth|Internal")
	float DamageFlashDuration = 0.15f;

	UPROPERTY(VisibleAnywhere, Category = "EnemyHealth|Internal")
	float StaggerFlashTimer = 0.0f;

	UPROPERTY(EditAnywhere, Category = "EnemyHealth|Internal")
	float StaggerFlashDuration = 0.2f;

	FTimerHandle CriticalIndicatorColorTimer;

	// ============= CONFIGURATION =============

	UPROPERTY(EditAnywhere, Category = "EnemyHealth|Config")
	float HealthBarAnimationSpeed = 0.15f;

	UPROPERTY(EditAnywhere, Category = "EnemyHealth|Config")
	float HealthBarBackgroundLagSpeed = 0.05f;

	UPROPERTY(EditAnywhere, Category = "EnemyHealth|Config")
	float CriticalThreshold = 0.2f;

	UPROPERTY(EditAnywhere, Category = "EnemyHealth|Config")
	float DamagedThreshold = 0.5f;

	// ============= COLORS =============

	UPROPERTY(EditAnywhere, Category = "EnemyHealth|Colors")
	FLinearColor HealthyColor = FLinearColor(0.2f, 0.8f, 0.2f, 1.0f);

	UPROPERTY(EditAnywhere, Category = "EnemyHealth|Colors")
	FLinearColor DamagedColor = FLinearColor(1.0f, 0.8f, 0.2f, 1.0f);

	UPROPERTY(EditAnywhere, Category = "EnemyHealth|Colors")
	FLinearColor CriticalColor = FLinearColor(1.0f, 0.2f, 0.2f, 1.0f);

	UPROPERTY(EditAnywhere, Category = "EnemyHealth|Colors")
	FLinearColor StaggerColor = FLinearColor(0.8f, 0.4f, 1.0f, 1.0f);
};