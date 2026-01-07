// Fill out your copyright notice in the Description page of Project Settings.


#include "System/Combat/Component/HitboxDetectionSystem.h"
#include "Player/AdventureCharacter.h"
#include "System/Combat/Component/CombatHandler.h"
#include "System/Health/Core/DamageableInterface.h"
#include "System/Combat/Core/CombatSystemCore.h"
#include "DrawDebugHelpers.h"
#include "Kismet/KismetSystemLibrary.h"

UHitboxDetectionSystem::UHitboxDetectionSystem()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.016f; // 60 FPS
	TraceChannel = ECC_Pawn;
}

void UHitboxDetectionSystem::BeginPlay()
{
	Super::BeginPlay();

	OwnerCharacter = Cast<AAdventureCharacter>(GetOwner());
	if (!OwnerCharacter)
	{
		UE_LOG(LogTemp, Error, TEXT("HitboxDetectionSystem must be attached to AAdventureCharacter"));
	}

	CombatHandler = OwnerCharacter ? OwnerCharacter->FindComponentByClass<UCombatHandler>() : nullptr;
	UE_LOG(LogTemp, Warning, TEXT("HitboxDetectionSystem initialized | TraceChannel=%d"),
		static_cast<int32>(TraceChannel));
}

void UHitboxDetectionSystem::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	UpdateHitboxes(DeltaTime);
}

void UHitboxDetectionSystem::CreateSphereHitbox(FVector Center, float Radius, float Duration, const FComboData& AttackData)
{
	if (ActiveHitboxes.Num() >= MaxConcurrentHitboxes)
	{
		UE_LOG(LogTemp, Warning, TEXT("Max concurrent hitboxes reached!"));
		return;
	}

	FActiveHitbox NewHitbox;
	NewHitbox.Center = Center;
	NewHitbox.Radius = Radius;
	NewHitbox.RemainingLifetime = Duration;
	NewHitbox.bIsCapsule = false;

	ActiveHitboxes.Add(NewHitbox);

	CachedAttackData = AttackData;
	CachedHitboxIndex = ActiveHitboxes.Num() - 1;
}

void UHitboxDetectionSystem::CreateCapsuleHitbox(FVector Start, FVector End, float Radius, float Duration, const FComboData& AttackData)
{
	if (ActiveHitboxes.Num() >= MaxConcurrentHitboxes)
	{
		UE_LOG(LogTemp, Warning, TEXT("Max concurrent hitboxes reached!"));
		return;
	}

	FActiveHitbox NewHitbox;
	NewHitbox.Center = (Start + End) / 2.0f;
	NewHitbox.Radius = Radius;
	NewHitbox.HalfHeight = FVector::Dist(Start, End) / 2.0f;
	NewHitbox.RemainingLifetime = Duration;
	NewHitbox.bIsCapsule = true;

	ActiveHitboxes.Add(NewHitbox);

	CachedAttackData = AttackData;
	CachedHitboxIndex = ActiveHitboxes.Num() - 1;
}

void UHitboxDetectionSystem::CreateBoxHitbox(FVector Center, FVector Extents, float Duration, const FComboData& AttackData)
{
	if (ActiveHitboxes.Num() >= MaxConcurrentHitboxes)
	{
		UE_LOG(LogTemp, Warning, TEXT("Max concurrent hitboxes reached!"));
		return;
	}

	FActiveHitbox NewHitbox;
	NewHitbox.Center = Center;
	NewHitbox.Radius = Extents.X;
	NewHitbox.HalfHeight = Extents.Z;
	NewHitbox.RemainingLifetime = Duration;
	NewHitbox.bIsCapsule = false;

	ActiveHitboxes.Add(NewHitbox);

	CachedAttackData = AttackData;
	CachedHitboxIndex = ActiveHitboxes.Num() - 1;
}

void UHitboxDetectionSystem::ClearAllHitboxes()
{
	ActiveHitboxes.Empty();
	CachedHitboxIndex = -1;
}

void UHitboxDetectionSystem::UpdateHitboxes(float DeltaTime)
{
	for (int32 i = ActiveHitboxes.Num() - 1; i >= 0; --i)
	{
		FActiveHitbox& Hitbox = ActiveHitboxes[i];

		// Décrémenter la durée de vie
		Hitbox.RemainingLifetime -= DeltaTime;

		// Vérifier les hits pendant que la hitbox est active
		if (Hitbox.RemainingLifetime > 0.0f)
		{
			UE_LOG(LogTemp, Warning, TEXT("Hitbox %d active, checking for hits..."), i);
			UE_LOG(LogTemp, Warning, TEXT("   Position: (%.1f, %.1f, %.1f)"), Hitbox.Center.X, Hitbox.Center.Y, Hitbox.Center.Z);
			UE_LOG(LogTemp, Warning, TEXT("   Radius: %.1f, RemainingLifetime: %.2f sec"), Hitbox.Radius, Hitbox.RemainingLifetime);

			PerformHitDetection(Hitbox, CachedAttackData);
		}

		// Visualiser en debug
		if (bDebugVisualizeHitboxes)
		{
			FColor DebugColor = Hitbox.RemainingLifetime > 0.0f ? FColor::Green : FColor::Red;

			if (Hitbox.bIsCapsule)
			{
				DrawDebugCapsule(GetWorld(), Hitbox.Center, Hitbox.HalfHeight, Hitbox.Radius,
					Hitbox.Rotation.Quaternion(), DebugColor, false, DebugHitboxDuration);
			}
			else
			{
				DrawDebugSphere(GetWorld(), Hitbox.Center, Hitbox.Radius, 16, DebugColor, false, DebugHitboxDuration);
			}
		}

		// Supprimer si la durée est écoulée
		if (Hitbox.RemainingLifetime <= 0.0f)
		{
			UE_LOG(LogTemp, Warning, TEXT("□ Hitbox %d expired"), i);
			ActiveHitboxes.RemoveAt(i);
		}
	}
}

void UHitboxDetectionSystem::PerformHitDetection(FActiveHitbox& Hitbox, FComboData& AttackData)
{
	TArray<FHitResult> HitResults;
	bool bHitFound = false;

	UE_LOG(LogTemp, Error, TEXT("━━━ PERFORMING HIT DETECTION ━━━"));
	UE_LOG(LogTemp, Warning, TEXT("Center: (%.0f, %.0f, %.0f) | Radius: %.0f"),
		Hitbox.Center.X, Hitbox.Center.Y, Hitbox.Center.Z, Hitbox.Radius);

	// ★ TRACE AMÉLIORÉ ★
	if (Hitbox.bIsCapsule)
	{
		bHitFound = CapsuleTrace(
			Hitbox.Center,
			Hitbox.Center + FVector(0.f, 0.f, Hitbox.HalfHeight),
			Hitbox.Radius,
			HitResults
		);
	}
	else
	{
		bHitFound = SphereTrace(
			Hitbox.Center,
			Hitbox.Radius,
			HitResults
		);
	}

	UE_LOG(LogTemp, Error, TEXT("→ Trace result: %s | Hits: %d"),
		bHitFound ? TEXT("HIT") : TEXT("MISS"),
		HitResults.Num());

	if (!bHitFound || HitResults.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("No hits detected"));
		return;
	}

	// ★ TRAITER TOUS LES HITS ★
	for (FHitResult& Hit : HitResults)
	{
		AActor* HitActor = Hit.GetActor();

		if (!HitActor)
		{
			UE_LOG(LogTemp, Warning, TEXT("  → Ignored: Actor is NULL"));
			continue;
		}

		if (HitActor == OwnerCharacter)
		{
			UE_LOG(LogTemp, Warning, TEXT("  → Ignored: Actor is owner"));
			continue;
		}

		// ★ VÉRIFIER SI C'EST UN ENNEMI (plus permissif) ★
		bool bIsEnemy = HitActor->GetClass()->GetName().Contains(TEXT("Enemy")) ||
			HitActor->ActorHasTag(FName("Enemy")) ||
			HitActor->Implements<UDamageableInterface>();

		if (!bIsEnemy)
		{
			UE_LOG(LogTemp, Warning, TEXT("  → Ignored: Not an enemy"));
			UE_LOG(LogTemp, Warning, TEXT("     Class: %s"), *HitActor->GetClass()->GetName());
			UE_LOG(LogTemp, Warning, TEXT("     Has DamageableInterface: %s"),
				HitActor->Implements<UDamageableInterface>() ? TEXT("YES") : TEXT("NO"));
			continue;
		}

		// Vérifier si déjà hit
		if (Hitbox.AlreadyHitActors.Contains(HitActor))
		{
			continue;
		}

		Hitbox.AlreadyHitActors.Add(HitActor);

		UE_LOG(LogTemp, Error, TEXT("✓✓✓ VALID HIT ON %s ✓✓✓"), *HitActor->GetName());

		ProcessHit(HitActor, Hit.ImpactPoint, AttackData);
	}
}

void UHitboxDetectionSystem::ProcessHit(AActor* HitActor, FVector& HitLocation, FComboData& AttackData)
{
	if (!HitActor || !CombatHandler)
	{
		UE_LOG(LogTemp, Error, TEXT("ProcessHit: NULL refs!"));
		return;
	}

	UE_LOG(LogTemp, Error, TEXT("━━━ PROCESSING HIT ━━━"));
	UE_LOG(LogTemp, Error, TEXT("Actor: %s"), *HitActor->GetName());
	UE_LOG(LogTemp, Error, TEXT("Location: (%.0f, %.0f, %.0f)"),
		HitLocation.X, HitLocation.Y, HitLocation.Z);

	// Construire les données de dégât
	FDamageData DamageData;
	DamageData.BaseDamage = AttackData.BaseDamage;
	DamageData.DamageType = AttackData.DamageType;
	DamageData.DamageCauser = OwnerCharacter;
	DamageData.HitLocation = HitLocation;
	DamageData.HitDirection = (HitActor->GetActorLocation() - OwnerCharacter->GetActorLocation()).GetSafeNormal();
	DamageData.Knockback = AttackData.Knockback;
	DamageData.StunDuration = AttackData.StunDuration;

	UE_LOG(LogTemp, Error, TEXT("Broadcasting OnHitboxHit..."));

	// ★ BROADCASTER LE HIT ★
	OnHitboxHit.Broadcast(HitActor, HitLocation, DamageData);

	UE_LOG(LogTemp, Error, TEXT("✓ ProcessHit complete"));
}

bool UHitboxDetectionSystem::SphereTrace(const FVector& Center, float Radius, TArray<FHitResult>& OutHits) const
{
	FCollisionShape SphereShape = FCollisionShape::MakeSphere(Radius);

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(OwnerCharacter);
	QueryParams.TraceTag = FName("CombatTrace");
	QueryParams.bTraceComplex = false;  // Simple collision
	QueryParams.bReturnPhysicalMaterial = false;

	DrawDebugSphere(
		GetWorld(),
		Center,
		Radius,
		32,  // Plus de segments pour mieux voir
		FColor::Orange,
		false,
		0.5f,  // Durée plus longue
		0,
		3.0f   // Épaisseur
	);

	bool bHit = GetWorld()->SweepMultiByChannel(
		OutHits,
		Center,
		Center,
		FQuat::Identity,
		ECC_Pawn,  // Canal principal
		SphereShape,
		QueryParams
	);

	if (!bHit || OutHits.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("SphereTrace on ECC_Pawn: NO HIT"));

		// ★ FALLBACK: Essayer avec Visibility ★
		OutHits.Empty();
		bHit = GetWorld()->SweepMultiByChannel(
			OutHits,
			Center,
			Center,
			FQuat::Identity,
			ECC_Visibility,
			SphereShape,
			QueryParams
		);

		if (bHit && OutHits.Num() > 0)
		{
			UE_LOG(LogTemp, Warning, TEXT("SphereTrace on ECC_Visibility: HIT! (%d)"), OutHits.Num());
		}
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("SphereTrace: HIT! (%d actors)"), OutHits.Num());
	}

	return bHit && OutHits.Num() > 0;
}

bool UHitboxDetectionSystem::CapsuleTrace(const FVector& Start, const FVector& End, float Radius, TArray<FHitResult>& OutHits) const
{
	float Distance = FVector::Dist(Start, End);
	FCollisionShape CapsuleShape = FCollisionShape::MakeCapsule(Radius, Distance / 2.0f);

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(OwnerCharacter);

	return GetWorld()->SweepMultiByChannel(
		OutHits,
		Start,
		End,
		FQuat::Identity,
		TraceChannel,
		CapsuleShape,
		QueryParams
	);
}

bool UHitboxDetectionSystem::BoxTrace(const FVector& Center, const FVector& Extents, const FRotator& Rotation, TArray<FHitResult>& OutHits) const
{
	FCollisionShape BoxShape = FCollisionShape::MakeBox(Extents);

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(OwnerCharacter);

	return GetWorld()->SweepMultiByChannel(
		OutHits,
		Center,
		Center,
		Rotation.Quaternion(),
		TraceChannel,
		BoxShape,
		QueryParams
	);
}