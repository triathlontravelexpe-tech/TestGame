// CombatUIManager.h

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "System/Combat/Component/CombatIntegrationManager.h"
#include "System/Combat/Core/CombatSystemCore.h"
#include "CombatUIManager.generated.h"

class AAdventureCharacter;
class AEnemyAICombat;

/**
 * UI Manager pour afficher les informations de combat du joueur
 * (Health bar, stamina, combo counter, etc.)
 *
 * NOTE: Les barres de santé des ennemis sont gérées directement par AEnemyAICombat
 */
UCLASS()
class TESTGAME_API ACombatUIManager : public AActor
{
	GENERATED_BODY()

public:
	ACombatUIManager();

	virtual void BeginPlay() override;

	// ============= INITIALIZATION =============

	UFUNCTION(BlueprintCallable, Category = "CombatUI|Setup")
	void Initialize(UCombatIntegrationManager* CombatManager);

	// ============= PLAYER UI =============

	UFUNCTION(BlueprintCallable, Category = "CombatUI|Player")
	void UpdatePlayerHealthBar(float CurrentHealth, float MaxHealth);

	UFUNCTION(BlueprintCallable, Category = "CombatUI|Player")
	void UpdatePlayerStaminaBar(float CurrentStamina, float MaxStamina);

	// ============= COMBAT UI =============

	UFUNCTION(BlueprintCallable, Category = "CombatUI|Combo")
	void UpdateComboCounter(EComboState CurrentCombo, float WindowTimeRemaining);

	UFUNCTION(BlueprintCallable, Category = "CombatUI|Combo")
	void UpdateComboChain(int32 ComboCount);

	// ============= DAMAGE & FEEDBACK =============

	UFUNCTION(BlueprintCallable, Category = "CombatUI|Damage")
	void ShowDamageNumber(float DamageAmount, FVector WorldLocation, bool bIsCritical = false);

	UFUNCTION(BlueprintCallable, Category = "CombatUI|Feedback")
	void ShowParrySuccess(FVector WorldLocation);

	UFUNCTION(BlueprintCallable, Category = "CombatUI|Feedback")
	void ShowDodgeSuccess();

	// ============= VISUAL EFFECTS =============

	UFUNCTION(BlueprintCallable, Category = "CombatUI|Effects")
	void PlayHitScreenShake(float Intensity = 1.0f);

	UFUNCTION(BlueprintCallable, Category = "CombatUI|Effects")
	void PlayCriticalHitEffect(FVector Location);

	UFUNCTION(BlueprintCallable, Category = "CombatUI|Effects")
	void PlayParryEffect(FVector Location);

	UFUNCTION(BlueprintCallable, Category = "CombatUI|Effects")
	void PlayComboIndicator(int32 ComboLevel);

protected:

	// ============= REFERENCES =============

	UPROPERTY(VisibleAnywhere, Category = "CombatUI|References")
	TObjectPtr<UCombatIntegrationManager> CombatManager;

	// ============= WIDGET CLASSES =============

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CombatUI|Config")
	TSubclassOf<class UUserWidget> PlayerHealthBarWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CombatUI|Config")
	TSubclassOf<class UUserWidget> ComboCounterWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CombatUI|Config")
	TSubclassOf<class UUserWidget> DamageNumberWidgetClass;

	// ============= INTERNAL FUNCTIONS =============

private:
	void SetupPlayerHealthBar();
	void SetupComboCounter();
	void BindCombatEvents();
};