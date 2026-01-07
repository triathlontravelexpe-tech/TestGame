// Fill out your copyright notice in the Description page of Project Settings.

#include "Player/AdventureCharacter.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Camera/CameraComponent.h"
#include "EnhancedInputComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputSubsystems.h"
#include "System/Inventory/Core/EquipableToolBase.h"
#include "System/Inventory/Core/EquippableToolDefinition.h"
#include "System/Inventory/Equipment/HelmetBase.h"
#include "System/Inventory/PickupBase.h"
#include "../../Data/ItemDefinition.h"
#include "System/Inventory/Component/InventoryComponent.h"
#include "System/Combat/Component/CombatHandler.h"
#include "System/Health/Component/HealthComponent.h"
#include "Blueprint/UserWidget.h"
#include "System/Inventory/UI/WB_Inventory.h"
#include "System/Inventory/UI/WB_PickupInfo.h"
#include "System/Quest/UI/QuestLog.h"
#include "Kismet/GameplayStatics.h"
#include "System/Inventory/Equipment/Definition/HelmetDefinition.h"
#include "Kismet/KismetSystemLibrary.h"
#include "System/Quest/Player/QuestNPC.h"
#include "System/Quest/UI/QuestCompass.h"
#include "System/Health/UI/WB_HealthBar.h"
#include "EngineUtils.h"
#include "System/Combat/Component/CombatIntegrationManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogInteraction, Log, All);

AAdventureCharacter::AAdventureCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->MaxWalkSpeed = 600.0f;
	GetCharacterMovement()->MaxAcceleration = 2400.0f;

	ThirdPersonSpringArmComponent = CreateDefaultSubobject<USpringArmComponent>(TEXT("ThirdPersonSpringArm"));
	check(ThirdPersonSpringArmComponent != nullptr);
	ThirdPersonSpringArmComponent->SetupAttachment(RootComponent);
	ThirdPersonSpringArmComponent->TargetArmLength = 400.0f;
	ThirdPersonSpringArmComponent->SocketOffset = FVector(0.0f, 0.0f, 70.0f);
	ThirdPersonSpringArmComponent->bUsePawnControlRotation = true;
	ThirdPersonSpringArmComponent->bInheritPitch = true;
	ThirdPersonSpringArmComponent->bInheritYaw = true;
	ThirdPersonSpringArmComponent->bInheritRoll = false;
	ThirdPersonSpringArmComponent->bEnableCameraLag = true;
	ThirdPersonSpringArmComponent->CameraLagSpeed = 10.0f;
	ThirdPersonSpringArmComponent->bEnableCameraRotationLag = true;
	ThirdPersonSpringArmComponent->CameraRotationLagSpeed = 10.0f;

	ThirdPersonCameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("ThirdPersonCamera"));
	check(ThirdPersonCameraComponent != nullptr);
	ThirdPersonCameraComponent->SetupAttachment(ThirdPersonSpringArmComponent, USpringArmComponent::SocketName);
	ThirdPersonCameraComponent->bUsePawnControlRotation = false;

	InventoryComponent = CreateDefaultSubobject<UInventoryComponent>(TEXT("InventoryComponent"));

	HealthComponent = CreateDefaultSubobject<UPlayerHealthComponent>(TEXT("HealthComponent"));

	GetMesh()->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::FirstPerson;
}

void AAdventureCharacter::BeginPlay()
{
	Super::BeginPlay();

	check(GEngine != nullptr);

	if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
			ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(LookContext, 0);
		}
	}

	// Créer l'UI de l'inventaire
	if (InventoryWidgetClass)
	{
		InventoryWidget = CreateWidget<UUserWidget>(GetWorld(), InventoryWidgetClass);
		if (InventoryWidget)
		{
			InventoryWidget->AddToViewport();
			InventoryWidget->SetVisibility(ESlateVisibility::Hidden);
		}
	}

	if (PickupInfoWidgetClass)
	{
		PickupInfoWidget = CreateWidget<UWB_PickupInfo>(GetWorld(), PickupInfoWidgetClass);
		if (PickupInfoWidget)
		{
			PickupInfoWidget->AddToViewport(10);  // ZOrder = 10 (au-dessus de la majorité des éléments)
			PickupInfoWidget->SetVisibility(ESlateVisibility::Hidden);
			UE_LOG(LogTemp, Log, TEXT("PickupInfoWidget created successfully"));
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("Failed to create PickupInfoWidget - Check that PickupInfoWidgetClass is a UWB_PickupInfo!"));
		}
	}

	// ============= INITIALISER LA HEALTH BAR =============

	if (HealthBarWidgetClass && HealthComponent)
	{
		UWB_HealthBar* HealthBarWidget = CreateWidget<UWB_HealthBar>(GetWorld(), HealthBarWidgetClass);
		if (HealthBarWidget)
		{
			HealthBarWidget->AddToViewport(5);  // ZOrder = 5
			HealthBarWidget->SetTargetHealthComponent(HealthComponent);

#if UE_BUILD_DEBUG
			UE_LOG(LogTemp, Log, TEXT("Health Bar initialized successfully"));
#endif
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("Failed to create HealthBarWidget"));
		}
	}
	else
	{
		if (!HealthBarWidgetClass)
		{
			UE_LOG(LogTemp, Warning, TEXT("HealthBarWidgetClass not set in Blueprint"));
		}
		if (!HealthComponent)
		{
			UE_LOG(LogTemp, Error, TEXT("HealthComponent is null!"));
		}
	}

	// ============= INITIALISER LE QUEST MANAGER =============

	QuestManager = NewObject<UQuestManager>(this);
	QuestManager->RegisterComponent();

	// Charger la master database
	UQuestDatabaseAsset* MasterDatabase = LoadObject<UQuestDatabaseAsset>(
		nullptr,
		TEXT("/Game/Blueprints/System/Quests/Database/DA_QuestDatabase.DA_QuestDatabase"));

	if (MasterDatabase)
	{
		QuestManager->InitializeWithDatabase(MasterDatabase);
	}
	else
	{
		GEngine->AddOnScreenDebugMessage(-1, 10.0f, FColor::Red,
			TEXT("ERROR: Quest Database not found!"));
	}

	QuestMarkerComponent = NewObject<UQuestMarkerComponent>(this);
	QuestMarkerComponent->RegisterComponent();

	ProgressionManager = NewObject<UQuestProgressionManager>(this);
	ProgressionManager->RegisterComponent();

	// ============= CRÉER ET AFFICHER LE QUEST LOG WIDGET =============
	if (QuestWidgetClass)
	{
		QuestWidget = CreateWidget<UUserWidget>(GetWorld(), QuestWidgetClass);
		if (QuestWidget)
		{
			QuestWidget->AddToViewport();
			QuestWidget->SetVisibility(ESlateVisibility::Hidden);
		}
	}

	// ============= CRÉER ET AFFICHER LE COMPASS WIDGET (OPTIONNEL) =============
	if (CompasWidgetClass)
	{
		CompasWidget = CreateWidget<UUserWidget>(GetWorld(), CompasWidgetClass);
		if (CompasWidget)
		{
			CompasWidget->AddToViewport();
			CompasWidget->SetVisibility(ESlateVisibility::Hidden);
		}
	}

	// ============= INITIALISER LE COMBAT SYSTEM =============

    CombatIntegrationManager = NewObject<UCombatIntegrationManager>(this);
    if (CombatIntegrationManager)
    {
        CombatIntegrationManager->RegisterComponent();
        CombatIntegrationManager->InitializeCombatSystem(this);
    }

	CombatComponent = FindComponentByClass<UCombatHandler>();
	if (!CombatComponent)
	{
		UE_LOG(LogTemp, Error, TEXT("CombatComponent missing! Add it in Blueprint or in C++ constructor."));
		return;
	}

	GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Green, TEXT("Game ready!"));
}

void AAdventureCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateNearbyPickups();
}

void AAdventureCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	if (UEnhancedInputComponent* EnhancedInputComponent = CastChecked<UEnhancedInputComponent>(PlayerInputComponent))
	{
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AAdventureCharacter::Move);
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AAdventureCharacter::Look);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

		// Inventory actions
		if (ToggleInventoryAction)
		{
			EnhancedInputComponent->BindAction(ToggleInventoryAction, ETriggerEvent::Started,
				this, &AAdventureCharacter::ToggleInventory);
		}

		if (UseInventoryItemAction)
		{
			EnhancedInputComponent->BindAction(UseInventoryItemAction, ETriggerEvent::Started,
				this, &AAdventureCharacter::UseSelectedInventoryItem);
		}

		if (DropItemAction)
		{
			EnhancedInputComponent->BindAction(DropItemAction, ETriggerEvent::Started,
				this, &AAdventureCharacter::DropSelectedItemSingle);
		}

		if (InteractAction)
		{
			EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Started,
				this, &AAdventureCharacter::OnInteractPressed);
		}

		if (ToggleQuestAction)
		{
			EnhancedInputComponent->BindAction(ToggleQuestAction, ETriggerEvent::Started,
				this, &AAdventureCharacter::ToggleQuest);
		}

		if (LightAttackAction)
		{
			EnhancedInputComponent->BindAction(
				LightAttackAction,
				ETriggerEvent::Started,
				this,
				&AAdventureCharacter::OnLightAttackPressed
			);

			EnhancedInputComponent->BindAction(
				LightAttackAction,
				ETriggerEvent::Completed,
				this,
				&AAdventureCharacter::OnLightAttackReleased
			);

#if UE_BUILD_DEBUG
			UE_LOG(LogTemp, Warning, TEXT("Light Attack input bound"));
#endif
		}

		if (HeavyAttackAction)
		{
			EnhancedInputComponent->BindAction(
				HeavyAttackAction,
				ETriggerEvent::Started,
				this,
				&AAdventureCharacter::OnHeavyAttackPressed
			);

			EnhancedInputComponent->BindAction(
				HeavyAttackAction,
				ETriggerEvent::Completed,
				this,
				&AAdventureCharacter::OnHeavyAttackReleased
			);

#if UE_BUILD_DEBUG
			UE_LOG(LogTemp, Warning, TEXT("Heavy Attack input bound"));
#endif
		}

		if (SpecialAttackAction)
		{
			EnhancedInputComponent->BindAction(
				SpecialAttackAction,
				ETriggerEvent::Started,
				this,
				&AAdventureCharacter::OnSpecialAttackPressed
			);

#if UE_BUILD_DEBUG
			UE_LOG(LogTemp, Warning, TEXT("Special Attack input bound"));
#endif
		}

		if (ParryAction)
		{
			EnhancedInputComponent->BindAction(
				ParryAction,
				ETriggerEvent::Started,
				this,
				&AAdventureCharacter::OnParryPressed
			);

#if UE_BUILD_DEBUG
			UE_LOG(LogTemp, Warning, TEXT("Parry input bound"));
#endif
		}

		if (DodgeAction)
		{
			EnhancedInputComponent->BindAction(
				DodgeAction,
				ETriggerEvent::Started,
				this,
				&AAdventureCharacter::OnDodgePressed
			);

#if UE_BUILD_DEBUG
			UE_LOG(LogTemp, Warning, TEXT("Dodge input bound"));
#endif
		}
	}

#if UE_BUILD_DEBUG
	UE_LOG(LogTemp, Warning, TEXT("All inputs configured successfully"));
#endif
}

void AAdventureCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D MovementValue = Value.Get<FVector2D>();

	if (Controller)
	{
		if (MovementValue.Y != 0.0f)
		{
			const FVector Forward = GetActorForwardVector();
			AddMovementInput(Forward, MovementValue.Y);
		}

		if (MovementValue.X != 0.0f)
		{
			const FVector Right = GetActorRightVector();
			AddMovementInput(Right, MovementValue.X);
		}
	}
}

void AAdventureCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D LookAxisValue = Value.Get<FVector2D>();

	if (Controller)
	{
		AddControllerYawInput(LookAxisValue.X);
		AddControllerPitchInput(LookAxisValue.Y);
	}
}


bool AAdventureCharacter::IsToolAlreadyOwned(UEquippableToolDefinition* ToolDefinition)
{
	for (UEquippableToolDefinition* InventoryItem : InventoryComponent->ToolInventory)
	{
		if (ToolDefinition->ID == InventoryItem->ID)
		{
			GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Red, TEXT("Tool already in inventory!"));
			return true;
		}
	}

	GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Yellow, TEXT("This is a new tool"));
	return false;
}

void AAdventureCharacter::AttachTool(UEquippableToolDefinition* ToolDefinition)
{
	if (!ToolDefinition || !ToolDefinition->ToolAsset)
	{
		GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Red, TEXT("Invalid tool definition"));
		return;
	}

	if (IsToolAlreadyOwned(ToolDefinition))
	{
		return;
	}

	if (EquippedTool)
	{
		UnequipCurrentTool();
	}

	AEquipableToolBase* ToolToEquip = GetWorld()->SpawnActor<AEquipableToolBase>(
		ToolDefinition->ToolAsset,
		this->GetActorTransform()
	);

	if (!ToolToEquip)
	{
		GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Red, TEXT("Failed to spawn tool"));
		return;
	}

	FAttachmentTransformRules AttachmentRules(EAttachmentRule::SnapToTarget, true);

	AHelmetBase* Helmet = Cast<AHelmetBase>(ToolToEquip);
	FName SocketName;
	if (Helmet)
	{
		UHelmetDefinition* HelmetDef = Cast<UHelmetDefinition>(ToolDefinition);
		if (HelmetDef)
		{
			Helmet->ToolMeshComponent->SetRelativeScale3D(HelmetDef->HelmetScale);
		}
		SocketName = FName(TEXT("Head_Socket"));  // Socket sur le Head bone
	}
	else
	{
		SocketName = FName(TEXT("HandGrip_R"));   // Socket sur la main droite
	}
	ToolToEquip->AttachToComponent(GetMesh(), AttachmentRules, SocketName);
	ToolToEquip->OwningCharacter = this;

	InventoryComponent->ToolInventory.Add(ToolDefinition);

	if (ToolToEquip->ThirdPersonToolAnim)
	{
		GetMesh()->SetAnimInstanceClass(ToolToEquip->ThirdPersonToolAnim->GeneratedClass);
	}

	EquippedTool = ToolToEquip;

	if (Helmet && HealthComponent)
	{
		// Augmenter la santé max avec l'armor bonus du helmet
		float OutNewMaxHealth = 0.0f;
		HealthComponent->AddMaxHealth(Helmet->ArmorBonus, OutNewMaxHealth);

		// Activer l'armor si pas déjà activé
		if (!HealthComponent->bHasArmor)
		{
			HealthComponent->bHasArmor = true;
		}

		// Ajouter l'armor du helmet
		HealthComponent->SetCurrentArmor(Helmet->HealthBonus);

		GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Green,
			FString::Printf(TEXT("Helmet equipped! Armor: +%.0f, Max Health: %.0f"),
				Helmet->ArmorBonus, OutNewMaxHealth));
	}
	else if (Helmet)
	{
		GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Green,
			FString::Printf(TEXT("Helmet equipped! Armor: +%.0f, Damage Reduction: %.0f%%"),
				Helmet->ArmorBonus, Helmet->DamageReduction * 100.0f));
	}
	else
	{
		GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Green, TEXT("Tool equipped!"));
	}

	if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
			ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(ToolToEquip->ToolMappingContext, 1);
		}

		if (!Helmet)
		{
			ToolToEquip->BindInputAction(UseAction);
		}
	}
}

void AAdventureCharacter::GiveItem(FInventorySlot ItemDefinition)
{
	GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Yellow, TEXT("Character: Attempting to gain item"));

	switch (ItemDefinition.ItemDefinition->ItemType)
	{
	case EItemType::Tool:
	{
		GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Yellow, TEXT("Item to give is a tool"));
		UItemDefinition* RealItemDef = ItemDefinition.ItemDefinition.Get();
		UEquippableToolDefinition* ToolDefinition = Cast<UEquippableToolDefinition>(RealItemDef);
		if (ToolDefinition != nullptr)
		{
			AttachTool(ToolDefinition);
		}
		else
		{
			GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Red, TEXT("Cast to tool failed!"));
		}
		break;
	}
	case EItemType::Consumable:
	{
		GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Yellow, TEXT("Item to give is a consumable"));
		if (InventoryComponent)
		{
			InventoryComponent->AddItem(ItemDefinition, 1);
		}
		break;
	}
	default:
		GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Red, TEXT("Item is neither"));
		break;
	}
}

// =============== INVENTORY FUNCTIONS ===============

void AAdventureCharacter::UseSelectedInventoryItem()
{
	if (!InventoryComponent || !InventoryComponent->HasSelectedSlot())
	{
		return;
	}

	FInventorySlot SelectedSlot;
	if (!InventoryComponent->GetSelectedSlot(SelectedSlot) || SelectedSlot.IsEmpty())
	{
		return;
	}

	UItemDefinition* ItemDef = SelectedSlot.ItemDefinition.Get();
	if (!ItemDef)
	{
		return;
	}

	switch (ItemDef->ItemType)
	{
	case EItemType::Tool:
		EquipToolFromInventory(SelectedSlot.SlotIndex);
		break;

	case EItemType::Consumable:
		ConsumeItem(SelectedSlot.SlotIndex);
		break;

	default:
		GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Yellow, TEXT("Item type not usable"));
		break;
	}
}

void AAdventureCharacter::EquipToolFromInventory(int32 SlotIndex)
{
	if (!InventoryComponent)
	{
		return;
	}

	FInventorySlot Slot;
	if (!InventoryComponent->GetSlot(SlotIndex, Slot) || Slot.IsEmpty())
	{
		return;
	}

	UEquippableToolDefinition* ToolDef = Cast<UEquippableToolDefinition>(Slot.ItemDefinition.Get());
	if (!ToolDef)
	{
		GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Red, TEXT("Item is not a tool!"));
		return;
	}

	if (EquippedTool)
	{
		UnequipCurrentTool();
	}

	AttachTool(ToolDef);

	GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Green,
		FString::Printf(TEXT("Equipped: %s"), *ToolDef->Name.ToString()));
}

void AAdventureCharacter::UnequipCurrentTool()
{
	if (!EquippedTool)
	{
		return;
	}

	AHelmetBase* Helmet = Cast<AHelmetBase>(EquippedTool);
	if (Helmet && HealthComponent)
	{
		// Réduire la santé max
		float OutNewMaxHealth = 0.0f;
		HealthComponent->ReduceMaxHealth(Helmet->ArmorBonus, OutNewMaxHealth);

		// Retirer l'armor du helmet
		HealthComponent->SetCurrentArmor(0.0f);

		GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Yellow, TEXT("Helmet unequipped - Armor removed"));
	}

	if (APlayerController* PC = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
			ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			if (EquippedTool->ToolMappingContext)
			{
				Subsystem->RemoveMappingContext(EquippedTool->ToolMappingContext);
			}
		}
	}

	EquippedTool->Destroy();
	EquippedTool = nullptr;

	if (ThirdPersonDefaultAnim)
	{
		GetMesh()->SetAnimInstanceClass(ThirdPersonDefaultAnim->GeneratedClass);
	}

	GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Yellow, TEXT("Tool unequipped"));
}

void AAdventureCharacter::ConsumeItem(int32 SlotIndex)
{
	if (!InventoryComponent)
	{
		return;
	}

	FInventorySlot Slot;
	if (!InventoryComponent->GetSlot(SlotIndex, Slot) || Slot.IsEmpty())
	{
		return;
	}

	UItemDefinition* ItemDef = Slot.ItemDefinition.Get();
	if (!ItemDef || ItemDef->ItemType != EItemType::Consumable)
	{
		GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Red, TEXT("Item is not consumable!"));
		return;
	}

	// TODO: Implémenter les effets du consommable
	GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Green,
		FString::Printf(TEXT("Consumed: %s"), *ItemDef->Name.ToString()));

	InventoryComponent->ConsumeItemAtSlot(SlotIndex, 1);
}

void AAdventureCharacter::DropItem(int32 SlotIndex, int32 Amount)
{
	if (!InventoryComponent || Amount <= 0)
	{
		return;
	}

	FInventorySlot Slot;
	if (!InventoryComponent->GetSlot(SlotIndex, Slot) || Slot.IsEmpty())
	{
		return;
	}

	if (Slot.Quantity < Amount)
	{
		Amount = Slot.Quantity;
	}

	UItemDefinition* ItemDef = Slot.ItemDefinition.Get();
	if (!ItemDef)
	{
		return;
	}

	FVector DropLocation = GetActorLocation() + (GetActorForwardVector() * 150.0f);
	DropLocation.Z += 50.0f;

	SpawnItemInWorld(ItemDef, Amount, DropLocation);
	InventoryComponent->ConsumeItemAtSlot(SlotIndex, Amount);

	GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Yellow,
		FString::Printf(TEXT("Dropped %d x %s"), Amount, *ItemDef->Name.ToString()));
}

void AAdventureCharacter::DropSelectedItem(int32 Amount)
{
	if (!InventoryComponent || !InventoryComponent->HasSelectedSlot())
	{
		GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Orange, TEXT("No item selected"));
		return;
	}

	DropItem(InventoryComponent->SelectedSlotIndex, Amount);
}

void AAdventureCharacter::DropSelectedItemSingle()
{
	DropSelectedItem(1);
}

void AAdventureCharacter::DropSelectedItemStack()
{
	if (!InventoryComponent || !InventoryComponent->HasSelectedSlot())
	{
		return;
	}

	FInventorySlot SelectedSlot;
	if (InventoryComponent->GetSelectedSlot(SelectedSlot) && !SelectedSlot.IsEmpty())
	{
		DropItem(SelectedSlot.SlotIndex, SelectedSlot.Quantity);
	}
}

void AAdventureCharacter::SpawnItemInWorld(UItemDefinition* ItemDef, int32 Quantity, FVector Location)
{
	if (!ItemDef)
	{
		UE_LOG(LogTemp, Error, TEXT("ItemDef is null in SpawnItemInWorld"));
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride =
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	SpawnParams.Owner = this;

	FRotator SpawnRotation = FRotator(0.0f, FMath::RandRange(0.0f, 360.0f), 0.0f);

	APickupBase* DroppedPickup = GetWorld()->SpawnActor<APickupBase>(
		APickupBase::StaticClass(),
		Location,
		SpawnRotation,
		SpawnParams
	);

	if (DroppedPickup)
	{
		DroppedPickup->InitializeFromItemDefinition(ItemDef, Quantity);

		if (UStaticMeshComponent* MeshComp = DroppedPickup->FindComponentByClass<UStaticMeshComponent>())
		{
			MeshComp->SetSimulatePhysics(true);

			FVector ImpulseDirection = GetActorForwardVector() + FVector(0.0f, 0.0f, 0.5f);
			ImpulseDirection.Normalize();
			MeshComp->AddImpulse(ImpulseDirection * 300.0f, NAME_None, true);

			FTimerHandle PhysicsTimerHandle;
			GetWorld()->GetTimerManager().SetTimer(PhysicsTimerHandle,
				[MeshComp]()
				{
					if (MeshComp)
					{
						MeshComp->SetSimulatePhysics(false);
					}
				},
				1.0f, false);
		}
	}
}

void AAdventureCharacter::ToggleInventory()
{
	if (!InventoryWidget)
	{
		return;
	}

	bIsInventoryOpen = !bIsInventoryOpen;

	if (APlayerController* PC = Cast<APlayerController>(Controller))
	{
		if (bIsInventoryOpen)
		{
			InventoryWidget->SetVisibility(ESlateVisibility::Visible);

			if (UWB_Inventory* InvWidget = Cast<UWB_Inventory>(InventoryWidget))
			{
				UE_LOG(LogTemp, Log, TEXT("InventoryWidget cast successful. Updating inventory and setting focus."));

				InvWidget->UpdateInventory();
				InvWidget->SetKeyboardFocus();
			}
			else
			{
				UE_LOG(LogTemp, Warning, TEXT("InventoryWidget cast failed! Check that the widget is of type UWB_Inventory."));
			}

			FInputModeGameAndUI InputMode;
			InputMode.SetWidgetToFocus(InventoryWidget->TakeWidget());
			InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);

			PC->SetInputMode(InputMode);
			PC->bShowMouseCursor = true;
		}
		else
		{
			InventoryWidget->SetVisibility(ESlateVisibility::Hidden);

			FInputModeGameOnly InputMode;
			PC->SetInputMode(InputMode);
			PC->bShowMouseCursor = false;
		}
	}
}

void AAdventureCharacter::ToggleQuest()
{
	if (!QuestWidget)
	{
		return;
	}

	bIsQuestOpen = !bIsQuestOpen;

	if (APlayerController* PC = Cast<APlayerController>(Controller))
	{
		if (bIsQuestOpen)
		{
			QuestWidget->SetVisibility(ESlateVisibility::Visible);

			if (UWB_QuestLog* QueWidget = Cast<UWB_QuestLog>(QuestWidget))
			{
				UE_LOG(LogTemp, Log, TEXT("QuestWidget cast successful. Updating inventory and setting focus."));

				QueWidget->UpdateQuestLog();
				QueWidget->SetKeyboardFocus();
			}
			else
			{
				UE_LOG(LogTemp, Warning, TEXT("QuestWidget cast failed! Check that the widget is of type UWB_Inventory."));
			}

			FInputModeGameAndUI InputMode;
			InputMode.SetWidgetToFocus(QuestWidget->TakeWidget());
			InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);

			PC->SetInputMode(InputMode);
			PC->bShowMouseCursor = true;
		}
		else
		{
			QuestWidget->SetVisibility(ESlateVisibility::Hidden);

			FInputModeGameOnly InputMode;
			PC->SetInputMode(InputMode);
			PC->bShowMouseCursor = false;
		}
	}
}

// ============= COMBAT INPUTS =============

void AAdventureCharacter::OnLightAttackPressed()
{
	if (!CombatIntegrationManager)
	{
		return;
	}

	UCombatHandler* CombatHandler = CombatIntegrationManager->CombatHandler;
	if (!CombatHandler)
	{
		return;
	}

	// Si on est en train d'attaquer, chaîner au lieu de recommencer
	if (CombatHandler->IsInCombat())
	{
		// ★ NOUVEAU: Déterminer le prochain combo au lieu de toujours FirstAttack
		EComboState CurrentCombo = CombatHandler->GetCurrentComboState();
		EComboState NextCombo = EComboState::FirstAttack;  // Default

		switch (CurrentCombo)
		{
		case EComboState::FirstAttack:
			NextCombo = EComboState::SecondAttack;  // ← Chain to 2nd
			break;

		case EComboState::SecondAttack:
			NextCombo = EComboState::ThirdAttack;   // ← Chain to 3rd
			break;

		case EComboState::ThirdAttack:
			NextCombo = EComboState::FirstAttack;   // ← Loop back to 1st
			break;

		default:
			NextCombo = EComboState::FirstAttack;
			break;
		}

		UE_LOG(LogTemp, Warning, TEXT("✓ Attempting combo chain: %d → %d"),
			static_cast<int32>(CurrentCombo), static_cast<int32>(NextCombo));

		CombatHandler->TryCombo(NextCombo);
	}
	else
	{
		// Pas en combat, commencer une nouvelle attaque
		UE_LOG(LogTemp, Warning, TEXT("✓ Starting new attack: FirstAttack"));
		CombatIntegrationManager->OnLightAttackPressed();
	}
}

void AAdventureCharacter::OnLightAttackReleased()
{
	if (!CombatIntegrationManager)
	{
		return;
	}

	CombatIntegrationManager->OnLightAttackReleased();
}

void AAdventureCharacter::OnHeavyAttackPressed()
{
	if (!CombatIntegrationManager)
	{
		return;
	}

	CombatIntegrationManager->OnHeavyAttackPressed();
}

void AAdventureCharacter::OnHeavyAttackReleased()
{
	if (!CombatIntegrationManager)
	{
		return;
	}

	CombatIntegrationManager->OnHeavyAttackReleased();
}

void AAdventureCharacter::OnSpecialAttackPressed()
{
	if (!CombatIntegrationManager)
	{
		return;
	}

	CombatIntegrationManager->OnSpecialAttackPressed();
}

void AAdventureCharacter::OnParryPressed()
{
	if (!CombatIntegrationManager)
	{
		return;
	}

	CombatIntegrationManager->OnParryPressed();
}

void AAdventureCharacter::OnDodgePressed()
{
	if (!CombatIntegrationManager)
	{
		return;
	}

	CombatIntegrationManager->OnDodgePressed();
}

void AAdventureCharacter::TakeDamage_Implementation(float DamageAmount, AActor* DamageCauser)
{
	if (!HealthComponent || !HealthComponent->IsAlive())
	{
		return;
	}

	// Appeler TakeDamage sur le component avec un stagger par défaut
	HealthComponent->TakeDamage(DamageAmount, DamageCauser, EStaggerType::Light);

#if UE_BUILD_DEBUG
	UE_LOG(LogTemp, Warning, TEXT("Player took %.1f damage from %s"),
		DamageAmount,
		DamageCauser ? *DamageCauser->GetName() : TEXT("Unknown"));
#endif
}

void AAdventureCharacter::Heal_Implementation(float HealAmount)
{
	if (!HealthComponent)
	{
		return;
	}

	HealthComponent->ApplyHealing(HealAmount);

#if UE_BUILD_DEBUG
	UE_LOG(LogTemp, Log, TEXT("Player healed %.1f HP"), HealAmount);
#endif
}

bool AAdventureCharacter::IsDead_Implementation() const
{
	if (!HealthComponent)
	{
		return false;
	}

	return !HealthComponent->IsAlive();
}

float AAdventureCharacter::GetCurrentHealth_Implementation() const
{
	if (!HealthComponent)
	{
		return 0.0f;
	}

	return HealthComponent->GetCurrentHealth();
}

float AAdventureCharacter::GetMaxHealth_Implementation() const
{
	if (!HealthComponent)
	{
		return 0.0f;
	}

	return HealthComponent->GetMaxHealth();
}


void AAdventureCharacter::UpdateNearbyPickups()
{
	// Ignorer si inventaire ouvert
	if (bIsInventoryOpen)
	{
		HidePickupInfo();
		NearbyPickup = nullptr;
		return;
	}

	// Chercher TOUS les pickups dans la zone
	TArray<APickupBase*> PickupsInRange;

	for (TActorIterator<APickupBase> ActorItr(GetWorld()); ActorItr; ++ActorItr)
	{
		APickupBase* Pickup = *ActorItr;
		if (Pickup && Pickup->IsPickupAvailable())
		{
			float Distance = FVector::Dist(GetActorLocation(), Pickup->GetActorLocation());

			// DEBUG - Afficher les pickups en range
			if (Distance < InteractionDistance)
			{
				// Afficher une sphère autour du pickup en VERT
				DrawDebugSphere(
					GetWorld(),
					Pickup->GetActorLocation(),
					50.0f,
					16,
					FColor::Green,
					false,
					-1.0f
				);

				PickupsInRange.Add(Pickup);
			}
			else
			{
				// Afficher les pickups hors range en ROUGE
				DrawDebugSphere(
					GetWorld(),
					Pickup->GetActorLocation(),
					50.0f,
					16,
					FColor::Red,
					false,
					-1.0f
				);
			}
		}
	}

	// Trouver le pickup le plus proche
	APickupBase* ClosestPickup = nullptr;
	float ClosestDistance = InteractionDistance;

	for (APickupBase* Pickup : PickupsInRange)
	{
		float Distance = FVector::Dist(GetActorLocation(), Pickup->GetActorLocation());
		if (Distance < ClosestDistance)
		{
			ClosestDistance = Distance;
			ClosestPickup = Pickup;
		}
	}

	if (NearbyPickup != ClosestPickup)
	{
		NearbyPickup = ClosestPickup;

		if (NearbyPickup != nullptr)
		{
			UpdatePickupInfoDisplay();
		}
		else
		{
			HidePickupInfo();
		}
	}
}

void AAdventureCharacter::OnInteractPressed()
{
	// ============= MÉTHODE SIMPLE: Itérer sur TOUS les NPCs du niveau =============

	AQuestNPC* ClosestNPC = nullptr;
	float ClosestDistance = 300.0f;  // Rayon d'interaction

	// Chercher TOUS les NPCs du niveau
	for (TActorIterator<AQuestNPC> ActorItr(GetWorld()); ActorItr; ++ActorItr)
	{
		AQuestNPC* NPC = *ActorItr;
		if (!NPC) continue;

		float Distance = FVector::Dist(GetActorLocation(), NPC->GetActorLocation());

		// Vérifier si le NPC est dans le rayon et peut interagir
		if (Distance < ClosestDistance && NPC->CanInteract_Implementation(this))
		{
			ClosestDistance = Distance;
			ClosestNPC = NPC;
		}
	}

	// Interagir avec le NPC le plus proche
	if (ClosestNPC)
	{
		UE_LOG(LogTemp, Log, TEXT("Interacting with NPC: %s"), *ClosestNPC->NPCName.ToString());
		IInteractableInterface::Execute_Interact(ClosestNPC, this);
		return;  // Interaction NPC réussie, arrêter
	}

	// ============= SINON, VÉRIFIER LES PICKUPS =============
	if (!NearbyPickup || !NearbyPickup->IsPickupAvailable())
	{
		GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Orange, TEXT("No NPC or pickup nearby"));
		return;
	}

	// Ramasser le pickup
	NearbyPickup->AttemptPickup(this);
	HidePickupInfo();
	NearbyPickup = nullptr;
}

void AAdventureCharacter::UpdatePickupInfoDisplay()
{
	if (!PickupInfoWidget)
	{
		return;
	}

	if (!NearbyPickup || !NearbyPickup->IsPickupAvailable())
	{
		HidePickupInfo();
		return;
	}

	UItemDefinition* ItemDef = NearbyPickup->GetItemDefinition();
	if (ItemDef)
	{
		PickupInfoWidget->UpdatePickupInfo(ItemDef, NearbyPickup->GetItemQuantity());

		UE_LOG(LogTemp, Log, TEXT("Updated pickup info: %s x%d"),
			*ItemDef->Name.ToString(),
			NearbyPickup->GetItemQuantity());
	}
	else
	{
		HidePickupInfo();
	}
}

void AAdventureCharacter::HidePickupInfo()
{
	if (PickupInfoWidget)
	{
		PickupInfoWidget->HideInfo();
	}
}

// ============= NOUVELLE FONCTION: Test de dégâts =============

void AAdventureCharacter::DebugTakeDamage(float Amount)
{
#if UE_BUILD_DEBUG
	if (HealthComponent)
	{
		HealthComponent->TakeDamage(Amount, this, EStaggerType::Medium);
		UE_LOG(LogTemp, Warning, TEXT("DEBUG: Applied %.1f damage to player"), Amount);
	}
#endif
}

void AAdventureCharacter::DebugHeal(float Amount)
{
#if UE_BUILD_DEBUG
	if (HealthComponent)
	{
		HealthComponent->ApplyHealing(Amount);
		UE_LOG(LogTemp, Warning, TEXT("DEBUG: Applied %.1f healing to player"), Amount);
	}
#endif
}

void AAdventureCharacter::DebugKillPlayer()
{
#if UE_BUILD_DEBUG
	if (HealthComponent)
	{
		HealthComponent->TakeDamage(9999.0f, this, EStaggerType::Unblockable);
		UE_LOG(LogTemp, Error, TEXT("DEBUG: Player killed"));
	}
#endif
}

void AAdventureCharacter::DebugToggleInvulnerability()
{
#if UE_BUILD_DEBUG
	if (HealthComponent)
	{
		auto PlayerHealth = Cast<UPlayerHealthComponent>(HealthComponent);
		if (PlayerHealth->IsInvulnerable())
		{
			PlayerHealth->EndInvulnerability();
		}
		else
		{
			PlayerHealth->StartInvulnerability(5.0f);
		}
	}
#endif
}