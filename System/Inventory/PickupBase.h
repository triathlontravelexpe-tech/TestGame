#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Player/AdventureCharacter.h"
#include "Components/SphereComponent.h"
#include "System/Inventory/Component/InventoryComponent.h"
#include "PickupBase.generated.h"

class UItemDefinition;

UCLASS(BlueprintType, Blueprintable)
class TESTGAME_API APickupBase : public AActor
{
	GENERATED_BODY()

public:
	APickupBase();

	void InitializePickup();

	UFUNCTION(BlueprintCallable, Category = "Pickup")
	void InitializeFromItemDefinition(UItemDefinition* ItemDef, int32 InQuantity = 1);

	UFUNCTION(BlueprintCallable, Category = "Pickup")
	void AttemptPickup(AAdventureCharacter* Character);

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditInstanceOnly, Category = "Pickup | Item Table")
	FName PickupItemID;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	FName QuestID = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	FName ObjectiveID = NAME_None;

	UPROPERTY(EditInstanceOnly, Category = "Pickup | Item Table")
	TSoftObjectPtr<UDataTable> PickupDataTable;

	UPROPERTY(VisibleAnywhere, Category = "Pickup | Reference Item")
	FInventorySlot Item;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pickup | Item")
	int32 ItemQuantity = 1;

	UPROPERTY(VisibleDefaultsOnly, Category = "Pickup | Mesh")
	TObjectPtr<UStaticMeshComponent> PickupMeshComponent;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup | Components")
	TObjectPtr<USphereComponent> SphereComponent;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup | Respawn")
	bool bShouldRespawn;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup | Respawn")
	float RespawnTime = 4.0f;

	FTimerHandle RespawnTimerHandle;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

public:
	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "Pickup")
	UItemDefinition* GetItemDefinition() const { return Item.ItemDefinition.Get(); }

	UFUNCTION(BlueprintCallable, Category = "Pickup")
	int32 GetItemQuantity() const { return ItemQuantity; }

	UFUNCTION(BlueprintCallable, Category = "Pickup")
	bool IsPickupAvailable() const { return !Item.IsEmpty() && PickupMeshComponent->IsVisible(); }

private:
	void RespawnPickup();

};