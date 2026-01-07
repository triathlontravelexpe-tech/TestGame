// Fill out your copyright notice in the Description page of Project Settings.


#include "System/Quest/UI/QuestCompass.h"
#include "System/Quest/Component/QuestMarkerComponent.h"
#include "Player/AdventureCharacter.h"
#include "Components/Image.h"
#include "Components/HorizontalBox.h"

void UWB_QuestCompass::NativeConstruct()
{
	Super::NativeConstruct();

	// Récupérer le marker component
	if (APlayerController* PC = GetOwningPlayer())
	{
		if (AAdventureCharacter* Character = Cast<AAdventureCharacter>(PC->GetPawn()))
		{
			CachedMarkerComponent = Character->QuestMarkerComponent;
			OwningCharacter = Character;
		}
	}
}

void UWB_QuestCompass::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	CompassUpdateTimer += InDeltaTime;
	if (CompassUpdateTimer >= CompassUpdateRate)
	{
		UpdateCompass();
		CompassUpdateTimer = 0.0f;
	}
}

void UWB_QuestCompass::UpdateCompass()
{
	if (!CachedMarkerComponent || !OwningCharacter)
	{
		return;
	}

	UpdateNeedleRotation();
	UpdateMarkerIcons();
}

void UWB_QuestCompass::UpdateNeedleRotation()
{
	if (!IMG_CompassNeedle || !CachedMarkerComponent || !OwningCharacter)
	{
		return;
	}

	// Obtenir le marqueur le plus proche
	FQuestMarker ClosestMarker = CachedMarkerComponent->GetClosestMarker();
	if (ClosestMarker.MarkerID == NAME_None)
	{
		return;
	}

	// Calculer la direction vers le marqueur
	FVector PlayerPos = OwningCharacter->GetActorLocation();
	FVector DirectionToMarker = (ClosestMarker.Location - PlayerPos).GetSafeNormal();
	FVector PlayerForward = OwningCharacter->GetActorForwardVector();

	// Calculer l'angle entre la direction du joueur et le marqueur
	float DotProduct = FVector::DotProduct(PlayerForward, DirectionToMarker);
	float Angle = FMath::Acos(FMath::Clamp(DotProduct, -1.0f, 1.0f));

	// Déterminer si c'est à gauche ou à droite
	FVector CrossProduct = FVector::CrossProduct(PlayerForward, DirectionToMarker);
	if (CrossProduct.Z < 0)
	{
		Angle = -Angle;
	}

	// Convertir en degrés et appliquer la rotation
	float AngleDegrees = FMath::RadiansToDegrees(Angle);
	IMG_CompassNeedle->SetRenderTransformAngle(AngleDegrees);
}

void UWB_QuestCompass::UpdateMarkerIcons()
{
	if (!HB_MarkerIcons || !CachedMarkerComponent)
	{
		return;
	}

	HB_MarkerIcons->ClearChildren();

	TArray<FQuestMarker> NearbyMarkers = CachedMarkerComponent->GetNearbyMarkers(MaxCompassDistance);

	for (const FQuestMarker& Marker : NearbyMarkers)
	{
		AddMarkerIcon(Marker);
	}
}

void UWB_QuestCompass::AddMarkerIcon(const FQuestMarker& Marker)
{
	if (!HB_MarkerIcons)
	{
		return;
	}

	// Créer une icône pour le marqueur
	UImage* MarkerIcon = NewObject<UImage>(this);
	if (MarkerIcon)
	{
		// TODO: Définir l'image selon le type de marqueur
		HB_MarkerIcons->AddChild(MarkerIcon);
	}
}