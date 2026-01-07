#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "QuestMarkerComponent.generated.h"

class AAdventureCharacter;

UENUM(BlueprintType)
enum class EMarkerType : uint8
{
	Objective,
	NPC,
	Location,
	Enemy,
	Item
};

USTRUCT(BlueprintType)
struct FQuestMarker
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	FName MarkerID;

	UPROPERTY(BlueprintReadWrite)
	FVector Location;

	UPROPERTY(BlueprintReadWrite)
	EMarkerType MarkerType = EMarkerType::Objective;

	UPROPERTY(BlueprintReadWrite)
	FText MarkerLabel;

	UPROPERTY(BlueprintReadWrite)
	bool bIsActive = true;

	UPROPERTY(BlueprintReadWrite)
	float DistanceToPlayer = 0.0f;

	UPROPERTY(BlueprintReadWrite)
	bool bIsInFront = false; // Pour l'affichage du compass
};

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class TESTGAME_API UQuestMarkerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UQuestMarkerComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Quest|Markers")
	void AddMarker(const FQuestMarker& InMarker);

	UFUNCTION(BlueprintCallable, Category = "Quest|Markers")
	void RemoveMarker(FName MarkerID);

	UFUNCTION(BlueprintCallable, Category = "Quest|Markers")
	void UpdateMarkerLocation(FName MarkerID, FVector NewLocation);

	UFUNCTION(BlueprintCallable, Category = "Quest|Markers")
	void SetMarkerActive(FName MarkerID, bool bActive);

	UFUNCTION(BlueprintPure, Category = "Quest|Markers")
	FQuestMarker GetMarker(FName MarkerID) const;

	UFUNCTION(BlueprintPure, Category = "Quest|Markers")
	const TArray<FQuestMarker>& GetAllMarkers() const { return QuestMarkers; }

	UFUNCTION(BlueprintPure, Category = "Quest|Markers")
	TArray<FQuestMarker> GetNearbyMarkers(float Radius = 5000.0f) const;

	UFUNCTION(BlueprintPure, Category = "Quest|Markers")
	FQuestMarker GetClosestMarker() const;

private:
	UPROPERTY()
	TArray<FQuestMarker> QuestMarkers;

	UPROPERTY()
	AAdventureCharacter* OwningCharacter;

	void UpdateMarkerDistances();
};