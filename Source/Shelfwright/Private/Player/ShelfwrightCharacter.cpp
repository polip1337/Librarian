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

	MappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_Shelfwright"));
	UInputMappingContext* Context = MappingContext;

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

	Context->MapKey(JumpAction, EKeys::SpaceBar);
	Context->MapKey(JumpAction, EKeys::Gamepad_FaceButton_Bottom);
	Context->MapKey(SprintAction, EKeys::LeftShift);
	Context->MapKey(SprintAction, EKeys::Gamepad_LeftThumbstick);
	Context->MapKey(InteractAction, EKeys::E);
	Context->MapKey(InteractAction, EKeys::Gamepad_FaceButton_Left);
	Context->MapKey(ThrowAction, EKeys::LeftMouseButton);
	Context->MapKey(ThrowAction, EKeys::Gamepad_RightTriggerAxis);
	Context->MapKey(RotateStackAction, EKeys::Q);
	Context->MapKey(RotateStackAction, EKeys::Gamepad_FaceButton_Top);
	Context->MapKey(ToggleHintsAction, EKeys::H);
	Context->MapKey(ToggleHelpAction, EKeys::F1);
	Context->MapKey(InspectAction, EKeys::I);
	Context->MapKey(InspectAction, EKeys::Gamepad_RightShoulder);

	SpellActions.Reset();
	const FKey SpellKeys[] = {EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five};
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(SpellKeys); ++Index)
	{
		UInputAction* Action = MakeAction(*FString::Printf(TEXT("IA_Spell%d"), Index + 1), EInputActionValueType::Boolean);
		SpellActions.Add(Action);
		Context->MapKey(Action, SpellKeys[Index]);
	}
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
	AddControllerYawInput(Axis.X);
	AddControllerPitchInput(GetDefault<UInputSettings>()->bEnableLegacyInputScales ? -Axis.Y : Axis.Y);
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
	GetCharacterMovement()->MaxWalkSpeed = Progression->GetRules().SprintSpeed();
}

void AShelfwrightCharacter::OnSprintCompleted()
{
	const UProgressionSubsystem* Progression = GetWorld() ? GetWorld()->GetSubsystem<UProgressionSubsystem>() : nullptr;
	const float Speed = (Progression && Progression->IsLoaded()) ? Progression->GetRules().WalkSpeed() : WalkSpeed;
	GetCharacterMovement()->MaxWalkSpeed = Speed;
}

void AShelfwrightCharacter::OnInteract()
{
	Interact();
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
