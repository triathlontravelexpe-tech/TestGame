// HelmetBase.h
#pragma once
#include "CoreMinimal.h"
#include "System/Inventory/Equipment/EquippableItemBase.h"
#include "HelmetBase.generated.h"

class AAdventureCharacter;

/**
 * Classe de base pour tous les helmets équippables
 * Hérite de AEquippableItemBase qui hérite d'AEquipableToolBase
 */
UCLASS(BlueprintType, Blueprintable)
class TESTGAME_API AHelmetBase : public AEquippableItemBase
{
	GENERATED_BODY()

public:
	AHelmetBase();

	// ===== STATS =====
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Helmet|Stats")
	float ArmorBonus = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Helmet|Stats")
	float HealthBonus = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Helmet|Stats")
	float DamageReduction = 0.1f;  // 10% de réduction des dégâts

	// ===== EFFETS VISUELS =====
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Helmet|Effects")
	class UParticleSystemComponent* HelmetEffects;

	// ===== FONCTIONS D'ÉQUIPEMENT =====
	virtual void BeginPlay() override;

	// Applique les bonus du helmet au personnage
	UFUNCTION(BlueprintCallable, Category = "Helmet")
	void ApplyHelmetBonuses();

	// Retire les bonus du helmet du personnage
	UFUNCTION(BlueprintCallable, Category = "Helmet")
	void RemoveHelmetBonuses();

	// Événement Blueprint appelé quand le helmet est équipé
	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable, Category = "Helmet")
	void OnHelmetEquipped();

	// Événement Blueprint appelé quand le helmet est déséquipé
	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable, Category = "Helmet")
	void OnHelmetUnequipped();

	// Override de Use() car un helmet ne peut pas être utilisé
	virtual void Use() override { /* Helmets can't be used */ }
};