#include "Player/ShelfwrightCharacter.h"

#include "Books/Book.h"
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
	UpdateHints();
}

void AShelfwrightCharacter::UpdateHints()
{
	const ABook* Top = HandStack ? HandStack->Top() : nullptr;
	const bool bHasTop = Top && Top->BookId.IsSet();
	const FBookId TopId = bHasTop ? Top->BookId : FBookId();

	if (bHintStatePrimed && bLastHintsEnabled == bHintsEnabled && bLastHadTop == bHasTop && LastHintTop == TopId)
	{
		return;
	}
	bHintStatePrimed = true;
	bLastHintsEnabled = bHintsEnabled;
	bLastHadTop = bHasTop;
	LastHintTop = TopId;

	if (ULibraryStateSubsystem* State = GetWorld() ? GetWorld()->GetSubsystem<ULibraryStateSubsystem>() : nullptr)
	{
		State->ForEachRow([this, bHasTop, &TopId](AShelfRow& Row)
		{
			Row.SetHintsEnabled(bHintsEnabled, bHasTop ? &TopId : nullptr);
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
		return HandStack->Push(Interaction->AimedBook);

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
	GetCharacterMovement()->MaxWalkSpeed = SprintSpeed;
}

void AShelfwrightCharacter::OnSprintCompleted()
{
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
}

void AShelfwrightCharacter::OnInteract()
{
	Interact();
}

void AShelfwrightCharacter::OnThrow()
{
	ThrowTop();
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
