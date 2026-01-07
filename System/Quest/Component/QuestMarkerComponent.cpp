// Fill out your copyright notice in the Description page of Project Settings.


#include "System/Quest/Component/QuestMarkerComponent.h"
#include "Player/AdventureCharacter.h"

UQuestMarkerComponent::UQuestMarkerComponent()
{
	PrimaryComponentTick.TickInterval = 0.1f;
	PrimaryComponentTick.bCanEverTick = true;
}

void UQuestMarkerComponent::BeginPlay()
{
	Super::BeginPlay();
	OwningCharacter = Cast<AAdventureCharacter>(GetOwner());
}

void UQuestMarkerComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	UpdateMarkerDistances();
}

void UQuestMarkerComponent::AddMarker(const FQuestMarker& InMarker)
{
	QuestMarkers.Add(InMarker);
}

void UQuestMarkerComponent::RemoveMarker(FName MarkerID)
{
	QuestMarkers.RemoveAll([MarkerID](const FQuestMarker& Marker) { return Marker.MarkerID == MarkerID; });
}

void UQuestMarkerComponent::UpdateMarkerLocation(FName MarkerID, FVector NewLocation)
{
	for (FQuestMarker& Marker : QuestMarkers)
	{
		if (Marker.MarkerID == MarkerID)
		{
			Marker.Location = NewLocation;
			break;
		}
	}
}

void UQuestMarkerComponent::SetMarkerActive(FName MarkerID, bool bActive)
{
	for (FQuestMarker& Marker : QuestMarkers)
	{
		if (Marker.MarkerID == MarkerID)
		{
			Marker.bIsActive = bActive;
			break;
		}
	}
}

FQuestMarker UQuestMarkerComponent::GetMarker(FName MarkerID) const
{
	for (const FQuestMarker& Marker : QuestMarkers)
	{
		if (Marker.MarkerID == MarkerID) return Marker;
	}
	return FQuestMarker();
}

TArray<FQuestMarker> UQuestMarkerComponent::GetNearbyMarkers(float Radius) const
{
	TArray<FQuestMarker> NearbyMarkers;
	if (!OwningCharacter) return NearbyMarkers;

	FVector PlayerPos = OwningCharacter->GetActorLocation();
	for (const FQuestMarker& Marker : QuestMarkers)
	{
		if (Marker.bIsActive && FVector::Dist(PlayerPos, Marker.Location) <= Radius)
		{
			NearbyMarkers.Add(Marker);
		}
	}
	return NearbyMarkers;
}

FQuestMarker UQuestMarkerComponent::GetClosestMarker() const
{
	if (QuestMarkers.Num() == 0) return FQuestMarker();
	if (!OwningCharacter) return FQuestMarker();

	FVector PlayerPos = OwningCharacter->GetActorLocation();
	const FQuestMarker* ClosestMarker = &QuestMarkers[0];
	float ClosestDistance = FVector::Dist(PlayerPos, ClosestMarker->Location);

	for (const FQuestMarker& Marker : QuestMarkers)
	{
		if (!Marker.bIsActive) continue;
		float Distance = FVector::Dist(PlayerPos, Marker.Location);
		if (Distance < ClosestDistance)
		{
			ClosestMarker = &Marker;
			ClosestDistance = Distance;
		}
	}

	return *ClosestMarker;
}

void UQuestMarkerComponent::UpdateMarkerDistances()
{
	if (!OwningCharacter) return;

	FVector PlayerPos = OwningCharacter->GetActorLocation();
	for (FQuestMarker& Marker : QuestMarkers)
	{
		Marker.DistanceToPlayer = FVector::Dist(PlayerPos, Marker.Location);
	}
}