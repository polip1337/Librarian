#include "Player/InteractionComponent.h"

#include "Books/Book.h"
#include "Engine/World.h"
#include "Player/HandStackComponent.h"
#include "Player/ShelfwrightCharacter.h"
#include "Shelving/ShelfRow.h"

namespace
{
	FString BookLabel(const ABook* Book)
	{
		if (!Book)
		{
			return FString();
		}
		return Book->GetTitle().IsEmpty()
			? Book->BookId.ToString()
			: FString::Printf(TEXT("%s, volume %d"), *Book->GetTitle(), Book->BookId.Volume);
	}
}

UInteractionComponent::UInteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

void UInteractionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	UpdateTrace();
}

void UInteractionComponent::UpdateTrace()
{
	TargetKind = EAimTargetKind::None;
	HitActor = nullptr;
	AimedBook = nullptr;
	AimedRow = nullptr;
	AimedSlot = INDEX_NONE;
	HitLocation = FVector::ZeroVector;
	PromptText = FText::GetEmpty();

	const AShelfwrightCharacter* Character = Cast<AShelfwrightCharacter>(GetOwner());
	UWorld* World = GetWorld();
	if (!Character || !World)
	{
		return;
	}

	const FVector Start = Character->GetEyeLocation();
	const FVector End = Start + Character->GetAimRotation().Vector() * TraceDistance;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(ShelfwrightInteract), false, Character);
	FHitResult Hit;
	if (!World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params) || !Hit.GetActor())
	{
		return;
	}

	HitActor = Hit.GetActor();
	HitLocation = Hit.ImpactPoint;

	if (ABook* Book = Cast<ABook>(Hit.GetActor()))
	{
		if (Book->State == EBookState::Loose)
		{
			TargetKind = EAimTargetKind::LooseBook;
			AimedBook = Book;
		}
		else if (Book->State == EBookState::Shelved && Book->OwnerRow)
		{
			TargetKind = EAimTargetKind::ShelvedBook;
			AimedBook = Book;
			AimedRow = Book->OwnerRow;
			AimedSlot = Book->OwnerSlot;
		}
	}
	else if (AShelfRow* Row = Cast<AShelfRow>(Hit.GetActor()))
	{
		AimedRow = Row;
		AimedSlot = Row->SlotFromWorldPoint(Hit.ImpactPoint);
		AimedBook = Row->GetBookInSlot(AimedSlot);
		TargetKind = AimedBook ? EAimTargetKind::ShelvedBook : EAimTargetKind::EmptySlot;
	}

	const UHandStackComponent* Hands = Character->HandStack;
	const bool bCanTake = Hands && !Hands->IsFull();
	const ABook* HeldTop = Hands ? Hands->Top() : nullptr;

	switch (TargetKind)
	{
	case EAimTargetKind::LooseBook:
		PromptText = bCanTake
			? FText::FromString(FString::Printf(TEXT("E: pick up %s"), *BookLabel(AimedBook)))
			: FText::FromString(TEXT("Hands full"));
		break;
	case EAimTargetKind::ShelvedBook:
		PromptText = bCanTake
			? FText::FromString(FString::Printf(TEXT("E: take %s from the shelf"), *BookLabel(AimedBook)))
			: FText::FromString(TEXT("Hands full"));
		break;
	case EAimTargetKind::EmptySlot:
		PromptText = HeldTop
			? FText::FromString(FString::Printf(TEXT("E: shelve %s in slot %d"), *BookLabel(HeldTop), AimedSlot + 1))
			: FText::GetEmpty();
		break;
	default:
		break;
	}
}
