// WB_HealthBar.h - VERSION AMÉLIORÉE

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "System/Health/Component/BaseHealthComponent.h"
#include "WB_HealthBar.generated.h"

class UProgressBar;
class UTextBlock;
class UImage;

UCLASS()
class TESTGAME_API UWB_HealthBar : public UUserWidget
{
	GENERATED_BODY()

protected:
	// ============= WIDGET BINDINGS =============

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UProgressBar> HealthProgressBar;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UProgressBar> ArmorProgressBar;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UImage> LowHealthWarning;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UImage> InvulnerabilityIndicator;

	// ============= SETTINGS =============

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Health|Display")
	bool bShowHealthText = true;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Health|Display")
	bool bShowArmorText = true;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Health|Display")
	bool bAnimateHealthChange = true;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Health|Display")
	float HealthChangeAnimSpeed = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health|Colors")
	FLinearColor HealthyColor = FLinearColor::Green;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health|Colors")
	FLinearColor DamagedColor = FLinearColor::Yellow;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health|Colors")
	FLinearColor CriticalColor = FLinearColor::Red;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health|Thresholds")
	float CriticalThreshold = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health|Thresholds")
	float DamagedThreshold = 0.7f;

	// ============= PROTECTED FUNCTIONS =============

	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UFUNCTION()
	void OnHealthChanged(float NewHealth, float MaxHealth);

	UFUNCTION()
	void OnArmorChanged(float NewArmor, float MaxArmor);

	UFUNCTION()
	void OnHealthStateChanged(EHealthState NewState);

	void UpdateHealthColor(float HealthPercent);
	void UpdateLowHealthWarning(float HealthPercent);
	void UpdateInvulnerabilityIndicator();

public:
	// ============= PUBLIC FUNCTIONS =============

	UFUNCTION(BlueprintCallable, Category = "Health|UI")
	void SetTargetHealthComponent(UBaseHealthComponent* NewHealthComponent);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Health|UI")
	UBaseHealthComponent* GetTargetHealthComponent() const;

	UFUNCTION(BlueprintCallable, Category = "Health|UI")
	void ShowDamageFlash();

	UFUNCTION(BlueprintImplementableEvent, Category = "Health|UI")
	void OnDamageTaken(float DamageAmount);

	UFUNCTION(BlueprintImplementableEvent, Category = "Health|UI")
	void OnPlayerDeath();

private:
	// ============= PRIVATE VARIABLES =============

	TWeakObjectPtr<UBaseHealthComponent> TargetHealthComponent;

	// Pour l'animation smooth
	float CurrentDisplayedHealth = 1.0f;
	float TargetDisplayedHealth = 1.0f;

	FTimerHandle LowHealthPulseHandle;
	bool bLowHealthPulseState = false;
};