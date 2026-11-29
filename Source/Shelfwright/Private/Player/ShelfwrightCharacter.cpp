#include "Player/ShelfwrightCharacter.h"

#include "Books/Book.h"
#include "Books/BookStoreSubsystem.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Framework/ShelfwrightHUD.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/InputSettings.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Player/HandStackComponent.h"
#include "Progression/ProgressionSubsystem.h"
#include "Player/InteractionComponent.h"
#include "Shelfwright.h"
#include "Shelving/LibraryStateSubsystem.h"
#include "Shelving/ShelfRow.h"
#include "Flow/FlowRules.h"
#include "Flow/ShelfwrightFlowSubsystem.h"
#include "Flow/ShelfwrightUserSettings.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float CapsuleRadius = 34.f;
	constexpr float CapsuleHalfHeight = 88.f;
}

AShelfwrightCharacter::AShelfwrightCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(CapsuleRadius, CapsuleHalfHeight);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = true;
	bUseControllerRotationRoll = false;
	BaseEyeHeight = EyeHeight - CapsuleHalfHeight;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetRelativeLocation(FVector(0.f, 0.f, EyeHeight - CapsuleHalfHeight));
	Camera->bUsePawnControlRotation = true;

	HandStack = CreateDefaultSubobject<UHandStackComponent>(TEXT("HandStack"));
	Interaction = CreateDefaultSubobject<UInteractionComponent>(TEXT("Interaction"));

	PlacementGhost = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlacementGhost"));
	PlacementGhost->SetupAttachment(GetCapsuleComponent());
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Cube.Succeeded())
	{
		PlacementGhost->SetStaticMesh(Cube.Object);
	}
	PlacementGhost->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PlacementGhost->SetCastShadow(false);
	PlacementGhost->SetVisibility(false);

	// First person: no body mesh.
	GetMesh()->SetVisibility(false);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->MaxWalkSpeed = WalkSpeed;
	Movement->JumpZVelocity = 450.f;
	Movement->AirControl = 0.35f;
}

// ---------------------------------------------------------------------------------------------------------------
// Aim and hints
// ---------------------------------------------------------------------------------------------------------------

FVector AShelfwrightCharacter::GetEyeLocation() const
{
	return GetActorLocation() + FVector(0.f, 0.f, EyeHeight - GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
}

FRotator AShelfwrightCharacter::GetAimRotation() const
{
	return Controller ? Controller->GetControlRotation() : GetActorRotation();
}

void AShelfwrightCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (const UProgressionSubsystem* Progression = GetWorld() ? GetWorld()->GetSubsystem<UProgressionSubsystem>() : nullptr)
	{
		if (Progression->IsLoaded())
		{
			const FProgressionRules& Rules = Progression->GetRules();
			if (HandStack)
			{
				HandStack->Capacity = Rules.CarryCapacity();
			}
			if (UCharacterMovementComponent* Movement = GetCharacterMovement())
			{
				Movement->JumpZVelocity = Rules.JumpZ();
				if (!Rules.HasAbility(FName(TEXT("sprint"))))
				{
					Movement->MaxWalkSpeed = Rules.WalkSpeed();
				}
			}
		}
	}
	UpdateHints();
	UpdateGhost();
	if (const UShelfwrightFlowSubsystem* Flow = GetWorld() ? GetWorld()->GetSubsystem<UShelfwrightFlowSubsystem>() : nullptr)
	{
		if (const UShelfwrightUserSettings* Settings = Flow->GetSettings())
		{
			if (Camera)
			{
				Camera->SetFieldOfView(Settings->FieldOfView);
				const float BaseZ = EyeHeight - GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
				BobTime += Settings->HeadBobActive() ? DeltaSeconds : 0.f;
				const float Bob = Settings->HeadBobActive() ? FMath::Sin(BobTime * 8.f) * 1.5f : 0.f;
				Camera->SetRelativeLocation(FVector(0.f, 0.f, BaseZ + Bob));
			}
		}
	}
}

void AShelfwrightCharacter::UpdateHints()
{
	const ABook* Top = HandStack ? HandStack->Top() : nullptr;
	const bool bHasTop = Top && Top->BookId.IsSet();
	const FBookId TopId = bHasTop ? Top->BookId : FBookId();

	// Hint strips only exist on rows near the player (400 rows would otherwise own thousands of components), so while
	// a book is held the set of near rows is refreshed a few times per second as well as on every change.
	const double Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	const bool bUnchanged = bHintStatePrimed && bLastHintsEnabled == bHintsEnabled && bLastHadTop == bHasTop && LastHintTop == TopId;
	const bool bRefreshNearRows = bHasTop && bHintsEnabled && ((Now - LastHintRefreshTime) >= 0.25 || bHintBuildPending);
	if (bUnchanged && !bRefreshNearRows)
	{
		return;
	}
	bHintStatePrimed = true;
	bLastHintsEnabled = bHintsEnabled;
	bLastHadTop = bHasTop;
	LastHintTop = TopId;
	LastHintRefreshTime = Now;

	if (ULibraryStateSubsystem* State = GetWorld() ? GetWorld()->GetSubsystem<ULibraryStateSubsystem>() : nullptr)
	{
		const FVector Here = GetActorLocation();
		constexpr double HintRadius = 1200.0;
		// Building a row's strips creates a component per slot; a few rows per pass keeps the pick-up frame short.
		constexpr int32 MaxRowsBuiltPerPass = 3;
		int32 BuiltRows = 0;
		bHintBuildPending = false;
		State->ForEachRow([this, bHasTop, &TopId, &Here, &BuiltRows](AShelfRow& Row)
		{
			const bool bNear = FVector::DistSquared2D(Row.GetActorLocation(), Here) <= HintRadius * HintRadius;
			if (bHintsEnabled && bNear && bHasTop && !Row.HasHintStrips())
			{
				if (BuiltRows >= MaxRowsBuiltPerPass)
				{
					bHintBuildPending = true;
					return;
				}
				++BuiltRows;
			}
			Row.SetHintsEnabled(bHintsEnabled && bNear, (bHasTop && bNear) ? &TopId : nullptr);
		});
	}
}

void AShelfwrightCharacter::ToggleHints()
{
	bHintsEnabled = !bHintsEnabled;
	UpdateHints();
}

// ---------------------------------------------------------------------------------------------------------------
// Actions
// ---------------------------------------------------------------------------------------------------------------

bool AShelfwrightCharacter::PickUpAimed()
{
	if (!HandStack || !Interaction || HandStack->IsFull())
	{
		return false;
	}
	Interaction->UpdateTrace();

	switch (Interaction->TargetKind)
	{
	case EAimTargetKind::LooseBook:
	{
		ABook* Book = Interaction->AimedBook;
		if (!HandStack->Push(Book))
		{
			return false;
		}
		RememberUndo(true, Book, NAME_None, INDEX_NONE);
		if (UBookStoreSubsystem* Store = GetBookStore())
		{
			Store->NotifyPickedUp(Book);
		}
		return true;
	}

	case EAimTargetKind::ShelvedBook:
	{
		AShelfRow* Row = Interaction->AimedRow;
		const int32 Slot = Interaction->AimedSlot;
		ABook* Book = Row ? Row->TakeFromSlot(Slot) : nullptr;
		if (!Book)
		{
			return false;
		}
		if (!HandStack->Push(Book))
		{
			Row->TryPlace(Book, Slot);
			return false;
		}
		RememberUndo(true, Book, Row->RowId, Slot);
		if (UBookStoreSubsystem* Store = GetBookStore())
		{
			Store->NotifyPickedUp(Book);
		}
		return true;
	}

	default:
		return false;
	}
}

bool AShelfwrightCharacter::PlaceAimed()
{
	if (!HandStack || !Interaction || !HandStack->Top())
	{
		return false;
	}
	Interaction->UpdateTrace();
	if (Interaction->TargetKind != EAimTargetKind::EmptySlot || !Interaction->AimedRow)
	{
		return false;
	}

	AShelfRow* Row = Interaction->AimedRow;
	const int32 Slot = Interaction->AimedSlot;
	ABook* Book = HandStack->Pop();
	if (Row->TryPlace(Book, Slot))
	{
		RememberUndo(false, Book, Row->RowId, Slot);
		if (UBookStoreSubsystem* Store = GetBookStore())
		{
			Store->NotifyPlaced(Book, Row->RowId, Slot);
		}
		return true;
	}
	HandStack->Push(Book);
	return false;
}

bool AShelfwrightCharacter::Interact()
{
	if (!Interaction)
	{
		return false;
	}
	Interaction->UpdateTrace();
	switch (Interaction->TargetKind)
	{
	case EAimTargetKind::LooseBook:
	case EAimTargetKind::ShelvedBook:
		return PickUpAimed();
	case EAimTargetKind::EmptySlot:
		return PlaceAimed();
	default:
		return false;
	}
}

ABook* AShelfwrightCharacter::ThrowTop()
{
	ABook* Book = HandStack ? HandStack->Pop() : nullptr;
	if (!Book)
	{
		return nullptr;
	}

	const FRotator Aim = GetAimRotation();
	const FVector Direction = Aim.Vector();
	Book->SetActorLocationAndRotation(GetEyeLocation() + Direction * ThrowSpawnDistance, FRotator(0.0, Aim.Yaw, 0.0),
		false, nullptr, ETeleportType::TeleportPhysics);
	Book->Throw(Direction * ThrowSpeed + FVector(0.f, 0.f, ThrowLift));
	if (const UShelfwrightFlowSubsystem* Flow = GetWorld() ? GetWorld()->GetSubsystem<UShelfwrightFlowSubsystem>() : nullptr)
	{
		if (const UShelfwrightUserSettings* Settings = Flow->GetSettings())
		{
			if (Settings->CameraShakeScale() > 0.f && Controller)
			{
				FRotator View = Controller->GetControlRotation();
				View.Pitch += 0.4f;
				Controller->SetControlRotation(View);
			}
		}
	}
	if (UBookStoreSubsystem* Store = GetBookStore())
	{
		Store->NotifyThrown(Book);
	}
	return Book;
}

void AShelfwrightCharacter::RotateStack()
{
	if (HandStack)
	{
		HandStack->RotateStack();
	}
}

// ---------------------------------------------------------------------------------------------------------------
// Input (assets built in code)
// ---------------------------------------------------------------------------------------------------------------

void AShelfwrightCharacter::BuildInputAssets()
{
	if (MappingContext)
	{
		return;
	}

	auto MakeAction = [this](const TCHAR* Name, EInputActionValueType Type) -> UInputAction*
	{
		UInputAction* Action = NewObject<UInputAction>(this, Name);
		Action->ValueType = Type;
		return Action;
	};
	MoveAction = MakeAction(TEXT("IA_Move"), EInputActionValueType::Axis2D);
	LookAction = MakeAction(TEXT("IA_Look"), EInputActionValueType::Axis2D);
	JumpAction = MakeAction(TEXT("IA_Jump"), EInputActionValueType::Boolean);
	SprintAction = MakeAction(TEXT("IA_Sprint"), EInputActionValueType::Boolean);
	InteractAction = MakeAction(TEXT("IA_Interact"), EInputActionValueType::Boolean);
	ThrowAction = MakeAction(TEXT("IA_Throw"), EInputActionValueType::Boolean);
	RotateStackAction = MakeAction(TEXT("IA_RotateStack"), EInputActionValueType::Boolean);
	ToggleHintsAction = MakeAction(TEXT("IA_ToggleHints"), EInputActionValueType::Boolean);
	ToggleHelpAction = MakeAction(TEXT("IA_ToggleHelp"), EInputActionValueType::Boolean);
	InspectAction = MakeAction(TEXT("IA_Inspect"), EInputActionValueType::Boolean);

	UndoAction = MakeAction(TEXT("IA_Undo"), EInputActionValueType::Boolean);
	WholeRowAction = MakeAction(TEXT("IA_WholeRow"), EInputActionValueType::Boolean);
	PauseAction = MakeAction(TEXT("IA_Pause"), EInputActionValueType::Boolean);
	SpellActions.Reset();
	for (int32 Index = 0; Index < 5; ++Index)
	{
		SpellActions.Add(MakeAction(*FString::Printf(TEXT("IA_Spell%d"), Index + 1), EInputActionValueType::Boolean));
	}

	MappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_Shelfwright"));
	MapChords();
}

void AShelfwrightCharacter::MapChords()
{
	if (!MappingContext)
	{
		return;
	}
	UInputMappingContext* Context = MappingContext;
	TArray<FActionChord> Chords;
	if (const UShelfwrightFlowSubsystem* Flow = GetWorld() ? GetWorld()->GetSubsystem<UShelfwrightFlowSubsystem>() : nullptr)
	{
		Chords = Flow->GetChords();
	}
	if (Chords.Num() == 0)
	{
		ShelfFlow::DefaultChords(Chords);
	}
	auto KeyOf = [&Chords](const TCHAR* Name, bool bPad, const FKey& Fallback) -> FKey
	{
		const FActionChord* Chord = ShelfFlow::FindChord(Chords, FName(Name));
		if (!Chord)
		{
			return Fallback;
		}
		const FKey& Key = bPad ? Chord->Gamepad : Chord->Keyboard;
		return Key.IsValid() ? Key : Fallback;
	};

	auto Swizzle = [Context]() -> UInputModifierSwizzleAxis*
	{
		UInputModifierSwizzleAxis* Modifier = NewObject<UInputModifierSwizzleAxis>(Context);
		Modifier->Order = EInputAxisSwizzle::YXZ;
		return Modifier;
	};
	auto Negate = [Context]() -> UInputModifierNegate*
	{
		return NewObject<UInputModifierNegate>(Context);
	};
	auto Scalar = [Context](double Value) -> UInputModifierScalar*
	{
		UInputModifierScalar* Modifier = NewObject<UInputModifierScalar>(Context);
		Modifier->Scalar = FVector(Value, Value, 1.0);
		return Modifier;
	};

	// Move: W/S go through a swizzle so they drive Y; S and A are negated.
	Context->MapKey(MoveAction, EKeys::W).Modifiers.Add(Swizzle());
	{
		FEnhancedActionKeyMapping& Back = Context->MapKey(MoveAction, EKeys::S);
		Back.Modifiers.Add(Swizzle());
		Back.Modifiers.Add(Negate());
	}
	Context->MapKey(MoveAction, EKeys::D);
	Context->MapKey(MoveAction, EKeys::A).Modifiers.Add(Negate());
	Context->MapKey(MoveAction, EKeys::Gamepad_Left2D);

	// Look: raw mouse values (the 0.07 axis sensitivity comes from the project input settings). The stick is scaled by
	// delta time to about 120 degrees per second; the project enables legacy input scales (x2.5), hence 48 there.
	Context->MapKey(LookAction, EKeys::Mouse2D);
	{
		const double StickScale = GetDefault<UInputSettings>()->bEnableLegacyInputScales ? 48.0 : 120.0;
		FEnhancedActionKeyMapping& Stick = Context->MapKey(LookAction, EKeys::Gamepad_Right2D);
		Stick.Modifiers.Add(Scalar(StickScale));
		Stick.Modifiers.Add(NewObject<UInputModifierScaleByDeltaTime>(Context));
	}

	Context->MapKey(JumpAction, KeyOf(TEXT("Jump"), false, EKeys::SpaceBar));
	Context->MapKey(JumpAction, KeyOf(TEXT("Jump"), true, EKeys::Gamepad_FaceButton_Bottom));
	Context->MapKey(SprintAction, KeyOf(TEXT("Sprint"), false, EKeys::LeftShift));
	Context->MapKey(SprintAction, KeyOf(TEXT("Sprint"), true, EKeys::Gamepad_LeftThumbstick));
	Context->MapKey(InteractAction, KeyOf(TEXT("Interact"), false, EKeys::E));
	Context->MapKey(InteractAction, KeyOf(TEXT("Interact"), true, EKeys::Gamepad_FaceButton_Left));
	Context->MapKey(ThrowAction, KeyOf(TEXT("Throw"), false, EKeys::LeftMouseButton));
	Context->MapKey(ThrowAction, KeyOf(TEXT("Throw"), true, EKeys::Gamepad_RightTrigger));
	Context->MapKey(RotateStackAction, KeyOf(TEXT("RotateStack"), false, EKeys::Q));
	Context->MapKey(RotateStackAction, KeyOf(TEXT("RotateStack"), true, EKeys::Gamepad_FaceButton_Top));
	Context->MapKey(ToggleHintsAction, KeyOf(TEXT("Hints"), false, EKeys::H));
	Context->MapKey(ToggleHintsAction, KeyOf(TEXT("Hints"), true, EKeys::Gamepad_DPad_Up));
	Context->MapKey(ToggleHelpAction, EKeys::F1);
	Context->MapKey(InspectAction, KeyOf(TEXT("Inspect"), false, EKeys::I));
	Context->MapKey(InspectAction, KeyOf(TEXT("Inspect"), true, EKeys::Gamepad_RightShoulder));
	Context->MapKey(UndoAction, KeyOf(TEXT("Undo"), false, EKeys::Z));
	Context->MapKey(UndoAction, KeyOf(TEXT("Undo"), true, EKeys::Gamepad_FaceButton_Right));
	Context->MapKey(WholeRowAction, KeyOf(TEXT("WholeRow"), false, EKeys::G));
	Context->MapKey(WholeRowAction, KeyOf(TEXT("WholeRow"), true, EKeys::Gamepad_DPad_Down));
	Context->MapKey(PauseAction, KeyOf(TEXT("Pause"), false, EKeys::Escape));
	Context->MapKey(PauseAction, KeyOf(TEXT("Pause"), true, EKeys::Gamepad_Special_Right));

	const TCHAR* SpellNames[] = {TEXT("Spell1"), TEXT("Spell2"), TEXT("Spell3"), TEXT("Spell4"), TEXT("Spell5")};
	const FKey SpellFallback[] = {EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five};
	const FKey SpellPad[] = {EKeys::Gamepad_DPad_Left, EKeys::Gamepad_DPad_Right, EKeys::Gamepad_LeftShoulder, EKeys::Gamepad_LeftTrigger, EKeys::Gamepad_RightThumbstick};
	for (int32 Index = 0; Index < SpellActions.Num() && Index < UE_ARRAY_COUNT(SpellNames); ++Index)
	{
		Context->MapKey(SpellActions[Index], KeyOf(SpellNames[Index], false, SpellFallback[Index]));
		Context->MapKey(SpellActions[Index], KeyOf(SpellNames[Index], true, SpellPad[Index]));
	}
}

void AShelfwrightCharacter::RebuildMapping()
{
	if (const APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		if (const ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer())
		{
			if (UEnhancedInputLocalPlayerSubsystem* Subsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
			{
				if (MappingContext)
				{
					Subsystem->RemoveMappingContext(MappingContext);
				}
			}
		}
	}
	MappingContext = NewObject<UInputMappingContext>(this);
	MapChords();
	ApplyMappingContext();
}

void AShelfwrightCharacter::ApplyMappingContext()
{
	BuildInputAssets();
	if (const APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		if (const ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer())
		{
			if (UEnhancedInputLocalPlayerSubsystem* Subsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
			{
				Subsystem->AddMappingContext(MappingContext, 0);
			}
		}
	}
}

void AShelfwrightCharacter::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();
	ApplyMappingContext();
}

void AShelfwrightCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	ApplyMappingContext();

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!Input)
	{
		UE_LOG(LogShelfwright, Error, TEXT("Player input component is not an EnhancedInputComponent; check DefaultInputComponentClass."));
		return;
	}

	Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AShelfwrightCharacter::OnMove);
	Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &AShelfwrightCharacter::OnLook);
	Input->BindAction(JumpAction, ETriggerEvent::Started, this, &AShelfwrightCharacter::OnJumpStarted);
	Input->BindAction(JumpAction, ETriggerEvent::Completed, this, &AShelfwrightCharacter::OnJumpCompleted);
	Input->BindAction(SprintAction, ETriggerEvent::Started, this, &AShelfwrightCharacter::OnSprintStarted);
	Input->BindAction(SprintAction, ETriggerEvent::Completed, this, &AShelfwrightCharacter::OnSprintCompleted);
	Input->BindAction(InteractAction, ETriggerEvent::Started, this, &AShelfwrightCharacter::OnInteract);
	Input->BindAction(ThrowAction, ETriggerEvent::Started, this, &AShelfwrightCharacter::OnThrow);
	Input->BindAction(RotateStackAction, ETriggerEvent::Started, this, &AShelfwrightCharacter::OnRotateStack);
	Input->BindAction(ToggleHintsAction, ETriggerEvent::Started, this, &AShelfwrightCharacter::OnToggleHints);
	Input->BindAction(ToggleHelpAction, ETriggerEvent::Started, this, &AShelfwrightCharacter::OnToggleHelp);
	Input->BindAction(UndoAction, ETriggerEvent::Started, this, &AShelfwrightCharacter::OnUndo);
	Input->BindAction(WholeRowAction, ETriggerEvent::Started, this, &AShelfwrightCharacter::OnWholeRow);
	Input->BindAction(PauseAction, ETriggerEvent::Started, this, &AShelfwrightCharacter::OnPause);
	Input->BindAction(InspectAction, ETriggerEvent::Started, this, &AShelfwrightCharacter::OnInspectStarted);
	for (const TObjectPtr<UInputAction>& Action : SpellActions)
	{
		Input->BindAction(Action, ETriggerEvent::Started, this, &AShelfwrightCharacter::OnSpellAction);
	}
	Input->BindAction(InspectAction, ETriggerEvent::Completed, this, &AShelfwrightCharacter::OnInspectCompleted);
}

void AShelfwrightCharacter::OnInspectStarted()
{
	SetInspecting(true);
}

void AShelfwrightCharacter::OnInspectCompleted()
{
	SetInspecting(false);
}

void AShelfwrightCharacter::SetInspecting(bool bInInspecting)
{
	bInspecting = bInInspecting;
}

UBookStoreSubsystem* AShelfwrightCharacter::GetBookStore() const
{
	return GetWorld() ? GetWorld()->GetSubsystem<UBookStoreSubsystem>() : nullptr;
}

void AShelfwrightCharacter::OnMove(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	AddMovementInput(GetActorForwardVector(), Axis.Y);
	AddMovementInput(GetActorRightVector(), Axis.X);
}

void AShelfwrightCharacter::OnLook(const FInputActionValue& Value)
{
	// Mouse and stick Y are positive when pushed up. With legacy input scales on, the player controller multiplies pitch
	// by -2.5, so the sign is flipped here to keep "up looks up" in both settings.
	const FVector2D Axis = Value.Get<FVector2D>();
	float Pitch = GetDefault<UInputSettings>()->bEnableLegacyInputScales ? -Axis.Y : Axis.Y;
	if (const UShelfwrightFlowSubsystem* Flow = GetWorld() ? GetWorld()->GetSubsystem<UShelfwrightFlowSubsystem>() : nullptr)
	{
		if (const UShelfwrightUserSettings* Settings = Flow->GetSettings())
		{
			if (Settings->bInvertMouse)
			{
				Pitch = -Pitch;
			}
		}
	}
	AddControllerYawInput(Axis.X);
	AddControllerPitchInput(Pitch);
}

void AShelfwrightCharacter::OnJumpStarted()
{
	Jump();
}

void AShelfwrightCharacter::OnJumpCompleted()
{
	StopJumping();
}

void AShelfwrightCharacter::OnSprintStarted()
{
	const UProgressionSubsystem* Progression = GetWorld() ? GetWorld()->GetSubsystem<UProgressionSubsystem>() : nullptr;
	if (!Progression || !Progression->IsLoaded() || !Progression->GetRules().HasAbility(FName(TEXT("sprint"))))
	{
		return;
	}
	const UShelfwrightFlowSubsystem* Flow = GetWorld()->GetSubsystem<UShelfwrightFlowSubsystem>();
	const bool bToggle = Flow && Flow->GetSettings() && Flow->GetSettings()->bSprintToggle;
	if (bToggle)
	{
		bSprintLatched = !bSprintLatched;
		GetCharacterMovement()->MaxWalkSpeed = bSprintLatched ? Progression->GetRules().SprintSpeed() : Progression->GetRules().WalkSpeed();
		return;
	}
	GetCharacterMovement()->MaxWalkSpeed = Progression->GetRules().SprintSpeed();
}

void AShelfwrightCharacter::OnSprintCompleted()
{
	const UShelfwrightFlowSubsystem* Flow = GetWorld() ? GetWorld()->GetSubsystem<UShelfwrightFlowSubsystem>() : nullptr;
	if (Flow && Flow->GetSettings() && Flow->GetSettings()->bSprintToggle)
	{
		return;
	}
	const UProgressionSubsystem* Progression = GetWorld() ? GetWorld()->GetSubsystem<UProgressionSubsystem>() : nullptr;
	const float Speed = (Progression && Progression->IsLoaded()) ? Progression->GetRules().WalkSpeed() : WalkSpeed;
	GetCharacterMovement()->MaxWalkSpeed = Speed;
}

void AShelfwrightCharacter::OnInteract()
{
	if (Interact())
	{
		if (UShelfwrightFlowSubsystem* Flow = GetWorld()->GetSubsystem<UShelfwrightFlowSubsystem>())
		{
			if (UShelfwrightUserSettings* Settings = Flow->GetSettings())
			{
				if (Settings->bTutorialPrompts && Settings->TutorialStep < 2)
				{
					++Settings->TutorialStep;
				}
			}
		}
	}
}

void AShelfwrightCharacter::OnThrow()
{
	ThrowTop();
}

void AShelfwrightCharacter::OnSpellAction(const FInputActionInstance& Instance)
{
	const UInputAction* Action = Instance.GetSourceAction();
	const int32 Index = SpellActions.IndexOfByKey(Action);
	if (Index != INDEX_NONE)
	{
		CastSpellHotkey(Index + 1);
	}
}

bool AShelfwrightCharacter::CastSpellHotkey(int32 Hotkey)
{
	UProgressionSubsystem* Progression = GetWorld() ? GetWorld()->GetSubsystem<UProgressionSubsystem>() : nullptr;
	if (!Progression || !Progression->IsLoaded())
	{
		return false;
	}
	const FName SpellId = Progression->GetRules().SpellForHotkey(Hotkey);
	TArray<FSpellSubject> Books;
	if (const UBookStoreSubsystem* Store = GetBookStore())
	{
		for (const FBookRecord& Record : Store->GetRecords())
		{
			FSpellSubject& Subject = Books.AddDefaulted_GetRef();
			Subject.Id = Record.Id;
			Subject.State = Record.State;
			Subject.Location = Record.Rest.GetLocation();
			Subject.RowId = Record.RowId;
			Subject.Slot = Record.Slot;
		}
	}
	TArray<FSpellShelf> Shelves;
	FSpellCastResult Result;
	const FName Aimed = (HandStack && HandStack->Top()) ? HandStack->Top()->BookId.SeriesId : NAME_None;
	const bool bCast = Progression->GetRules().Cast(SpellId, Books, Shelves, Aimed, GetEyeLocation(), GetEyeLocation() + GetAimRotation().Vector() * 200.f, Result);
	UE_LOG(LogShelfwright, Display, TEXT("SW_SPELL %s cast=%d moved=%d skipped_shelved=%d highlighted=%d valid=%d reason=%s"),
		*SpellId.ToString(), bCast ? 1 : 0, Result.MovedLoose, Result.SkippedShelved, Result.Highlighted, Result.bRowValid ? 1 : 0, *Result.Reason);
	return bCast;
}

void AShelfwrightCharacter::OnRotateStack()
{
	RotateStack();
}

void AShelfwrightCharacter::OnToggleHints()
{
	ToggleHints();
}

void AShelfwrightCharacter::OnToggleHelp()
{
	if (const APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		if (AShelfwrightHUD* HUD = Cast<AShelfwrightHUD>(PlayerController->GetHUD()))
		{
			HUD->ToggleHelp();
		}
	}
}

void AShelfwrightCharacter::OnUndo()
{
	UndoLast();
}

void AShelfwrightCharacter::OnWholeRow()
{
	PickUpWholeRow();
}

void AShelfwrightCharacter::OnPause()
{
	if (UShelfwrightFlowSubsystem* Flow = GetWorld() ? GetWorld()->GetSubsystem<UShelfwrightFlowSubsystem>() : nullptr)
	{
		if (Flow->GetScreen() == EFlowScreen::Playing)
		{
			Flow->ShowMenu();
		}
		else
		{
			Flow->HideMenu();
		}
	}
}

void AShelfwrightCharacter::RememberUndo(bool bWasPickup, ABook* Book, FName RowId, int32 Slot)
{
	bUndoValid = Book != nullptr;
	bUndoWasPickup = bWasPickup;
	UndoBook = Book;
	UndoRow = RowId;
	UndoSlot = Slot;
	UndoLoose = Book ? Book->GetActorTransform() : FTransform::Identity;
}

bool AShelfwrightCharacter::PickUpWholeRow()
{
	if (!HandStack || !Interaction)
	{
		return false;
	}
	Interaction->UpdateTrace();
	AShelfRow* Row = Interaction->AimedRow;
	if (!Row)
	{
		return false;
	}
	int32 Picked = 0;
	for (int32 Slot = 0; Slot < Row->Capacity && !HandStack->IsFull(); ++Slot)
	{
		if (!Row->IsSlotFilled(Slot))
		{
			continue;
		}
		ABook* Book = Row->TakeFromSlot(Slot);
		if (!Book)
		{
			continue;
		}
		if (!HandStack->Push(Book))
		{
			Row->TryPlace(Book, Slot);
			break;
		}
		RememberUndo(true, Book, Row->RowId, Slot);
		if (UBookStoreSubsystem* Store = GetBookStore())
		{
			Store->NotifyPickedUp(Book);
		}
		++Picked;
	}
	return Picked > 0;
}

bool AShelfwrightCharacter::UndoLast()
{
	ABook* Book = UndoBook.Get();
	if (!bUndoValid || !Book || !HandStack)
	{
		return false;
	}
	bUndoValid = false;
	if (bUndoWasPickup)
	{
		if (HandStack->Top() == Book)
		{
			HandStack->Pop();
		}
		if (!UndoRow.IsNone() && UndoSlot != INDEX_NONE)
		{
			if (ULibraryStateSubsystem* State = GetWorld()->GetSubsystem<ULibraryStateSubsystem>())
			{
				AShelfRow* Found = nullptr;
				State->ForEachRow([&Found, this](AShelfRow& Row)
				{
					if (Row.RowId == UndoRow)
					{
						Found = &Row;
					}
				});
				if (Found && Found->TryPlace(Book, UndoSlot))
				{
					if (UBookStoreSubsystem* Store = GetBookStore())
					{
						Store->NotifyPlaced(Book, UndoRow, UndoSlot);
					}
					return true;
				}
			}
		}
		Book->SetActorTransform(UndoLoose);
		return true;
	}
	if (ULibraryStateSubsystem* State = GetWorld()->GetSubsystem<ULibraryStateSubsystem>())
	{
		AShelfRow* Found = nullptr;
		State->ForEachRow([&Found, this](AShelfRow& Row)
		{
			if (Row.RowId == UndoRow)
			{
				Found = &Row;
			}
		});
		if (Found)
		{
			ABook* Taken = Found->TakeFromSlot(UndoSlot);
			if (Taken && HandStack->Push(Taken))
			{
				if (UBookStoreSubsystem* Store = GetBookStore())
				{
					Store->NotifyPickedUp(Taken);
				}
				return true;
			}
		}
	}
	return false;
}

void AShelfwrightCharacter::UpdateGhost()
{
	if (!PlacementGhost)
	{
		return;
	}
	const UShelfwrightFlowSubsystem* Flow = GetWorld() ? GetWorld()->GetSubsystem<UShelfwrightFlowSubsystem>() : nullptr;
	const UShelfwrightUserSettings* Settings = Flow ? Flow->GetSettings() : nullptr;
	const bool bShow = Settings && Settings->bPlacementGhost && HandStack && HandStack->Top() && Interaction;
	if (!bShow)
	{
		PlacementGhost->SetVisibility(false);
		return;
	}
	Interaction->UpdateTrace();
	if (Interaction->TargetKind != EAimTargetKind::EmptySlot || !Interaction->AimedRow)
	{
		PlacementGhost->SetVisibility(false);
		return;
	}
	const FTransform Slot = Interaction->AimedRow->GetSlotWorldTransform(Interaction->AimedSlot);
	PlacementGhost->SetWorldLocation(Slot.GetLocation());
	PlacementGhost->SetWorldRotation(Slot.Rotator());
	PlacementGhost->SetWorldScale3D(FVector(0.04f, 0.18f, 0.28f));
	PlacementGhost->SetVisibility(true);
	PlacementGhost->SetRenderCustomDepth(Settings->bHighContrast);
}
