#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/Image.h"
#include "System/Quest/Component/QuestMarkerComponent.h"
#include "QuestCompass.generated.h"

class AAdventureCharacter;

UCLASS()
class TESTGAME_API UWB_QuestCompass : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(meta = (BindWidget))
	UImage* IMG_CompassBg;

	UPROPERTY(meta = (BindWidget))
	UImage* IMG_CompassNeedle;

	UPROPERTY(meta = (BindWidget))
	class UHorizontalBox* HB_MarkerIcons;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|UI")
	float CompassUpdateRate = 0.05f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|UI")
	float MaxCompassDistance = 5000.0f;

	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "Quest|UI")
	void UpdateCompass();

private:
	UPROPERTY()
	UQuestMarkerComponent* CachedMarkerComponent;

	UPROPERTY()
	AAdventureCharacter* OwningCharacter;

	float CompassUpdateTimer = 0.0f;

	UFUNCTION()
	void UpdateNeedleRotation();

	UFUNCTION()
	void UpdateMarkerIcons();

	UFUNCTION()
	void AddMarkerIcon(const FQuestMarker& Marker);
};