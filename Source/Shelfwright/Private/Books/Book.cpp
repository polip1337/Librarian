#include "Books/Book.h"

#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Core/BookLook.h"
#include "Core/ShelfwrightVisuals.h"
#include "Data/BookCatalogSubsystem.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Shelfwright.h"
#include "UObject/ConstructorHelpers.h"

const FVector ABook::BookSize(20.0, 4.0, 28.0);

namespace
{
	/** Greedy word wrap into lines of at most MaxChars characters, joined with newlines. */
	FString WrapTitle(const FString& Title, int32 MaxChars)
	{
		TArray<FString> Words;
		Title.ParseIntoArray(Words, TEXT(" "), true);
		FString Result;
		FString Line;
		for (const FString& Word : Words)
		{
			if (!Line.IsEmpty() && Line.Len() + 1 + Word.Len() > MaxChars)
			{
				Result += Line + TEXT("\n");
				Line.Reset();
			}
			Line += (Line.IsEmpty() ? TEXT("") : TEXT(" ")) + Word;
		}
		Result += Line;
		return Result;
	}
}

ABook::ABook()
{
	PrimaryActorTick.bCanEverTick = false;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeFinder.Succeeded())
	{
		Mesh->SetStaticMesh(CubeFinder.Object);
	}
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetRelativeScale3D(BookSize / 100.0);
	Mesh->SetCastShadow(true);

	// Texts are children of the non-uniformly scaled cube, so offsets and scale are divided by the cube scale
	// to give them a world scale of one. Offsets below are in centimetres in the book's own frame.
	const double FaceGap = 0.05;
	SpineVolumeText = MakeText(TEXT("SpineVolumeText"), FVector(BookSize.X * 0.5 + FaceGap, 0.0, 0.0), 0.f, 2.0f);
	FrontVolumeText = MakeText(TEXT("FrontVolumeText"), FVector(0.0, BookSize.Y * 0.5 + FaceGap, 5.0), 90.f, 8.0f);
	FrontTitleText = MakeText(TEXT("FrontTitleText"), FVector(0.0, BookSize.Y * 0.5 + FaceGap, -6.0), 90.f, 1.6f);
	BackVolumeText = MakeText(TEXT("BackVolumeText"), FVector(0.0, -BookSize.Y * 0.5 - FaceGap, 5.0), -90.f, 8.0f);
	BackTitleText = MakeText(TEXT("BackTitleText"), FVector(0.0, -BookSize.Y * 0.5 - FaceGap, -6.0), -90.f, 1.6f);
}

UTextRenderComponent* ABook::MakeText(const FName Name, const FVector& WorldOffset, float YawDegrees, float WorldSize)
{
	const FVector CubeScale = BookSize / 100.0;
	UTextRenderComponent* Text = CreateDefaultSubobject<UTextRenderComponent>(Name);
	Text->SetupAttachment(Mesh);
	Text->SetRelativeLocationAndRotation(WorldOffset / CubeScale, FRotator(0.0, YawDegrees, 0.0));
	Text->SetRelativeScale3D(FVector::OneVector / CubeScale);
	Text->SetWorldSize(WorldSize);
	Text->SetHorizontalAlignment(EHTA_Center);
	Text->SetVerticalAlignment(EVRTA_TextCenter);
	Text->SetTextRenderColor(FColor(20, 20, 20));
	Text->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Text->SetCastShadow(false);
	return Text;
}

void ABook::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RefreshText();
}

void ABook::BeginPlay()
{
	Super::BeginPlay();

	// A book placed in a level with only a BookId looks up its title and colour in the catalog.
	if (BookId.IsSet() && Title.IsEmpty())
	{
		if (const UBookCatalogSubsystem* Catalog = GetWorld() ? GetWorld()->GetSubsystem<UBookCatalogSubsystem>() : nullptr)
		{
			if (const FShelfwrightSeriesRecord* Series = Catalog->FindSeries(BookId.SeriesId))
			{
				ApplyIdentity(BookId, ShelfwrightVisuals::CoverColorFromName(Series->CoverColor), Series->Title);
			}
		}
	}
	EnsureMaterial();

	// Paperback weight and a little damping so books settle. Set here, not in the constructor: these touch the
	// physical material, which does not exist yet while the class default object is built.
	Mesh->SetMassOverrideInKg(NAME_None, 0.6f, true);
	Mesh->SetLinearDamping(0.2f);
	Mesh->SetAngularDamping(0.6f);

	SetBookState(State);
}

void ABook::EnsureMaterial()
{
	if (!Material)
	{
		Material = ShelfwrightVisuals::MakeColorMaterial(this, CoverColor);
		if (Material)
		{
			Mesh->SetMaterial(0, Material);
		}
	}
}

void ABook::ApplyColorToMaterial()
{
	if (Material)
	{
		Material->SetVectorParameterValue(ShelfwrightVisuals::ColorParameterName, CoverColor);
	}
}

void ABook::ApplyIdentity(FBookId InBookId, FLinearColor InCoverColor, const FString& InTitle)
{
	if (Material && BookId == InBookId && Title == InTitle && BaseCoverColor.Equals(InCoverColor, 1.e-6f))
	{
		return;
	}

	BookId = InBookId;
	BaseCoverColor = InCoverColor;
	CoverColor = BookId.IsSet() ? ShelfwrightLook::JitteredColor(BookId, InCoverColor) : InCoverColor;
	HeightScale = BookId.IsSet() ? ShelfwrightLook::HeightScale(BookId) : 1.f;
	Title = InTitle;

	const FVector Scale(BookSize.X / 100.0, BookSize.Y / 100.0, BookSize.Z * HeightScale / 100.0);
	if (!FMath::IsNearlyEqual(Mesh->GetRelativeScale3D().Z, Scale.Z, 1.e-6))
	{
		Mesh->SetRelativeScale3D(Scale);
	}

	EnsureMaterial();
	ApplyColorToMaterial();
	RefreshText();
}

void ABook::RefreshText()
{
	const FString VolumeLabel = BookId.IsSet() ? FString::Printf(TEXT("V%d"), BookId.Volume) : FString();
	const FString TitleLabel = WrapTitle(Title, 14);
	const FColor TextColor = (CoverColor.GetLuminance() < 0.12f) ? FColor(235, 235, 235) : FColor(20, 20, 20);

	UTextRenderComponent* VolumeTexts[] = { SpineVolumeText, FrontVolumeText, BackVolumeText };
	for (UTextRenderComponent* Text : VolumeTexts)
	{
		if (Text)
		{
			Text->SetText(FText::FromString(VolumeLabel));
			Text->SetTextRenderColor(TextColor);
		}
	}
	UTextRenderComponent* TitleTexts[] = { FrontTitleText, BackTitleText };
	for (UTextRenderComponent* Text : TitleTexts)
	{
		if (Text)
		{
			Text->SetText(FText::FromString(TitleLabel));
			Text->SetTextRenderColor(TextColor);
		}
	}
}

void ABook::SetBookState(EBookState NewState)
{
	State = NewState;

	switch (State)
	{
	case EBookState::Loose:
		SetActorHiddenInGame(false);
		Mesh->SetCollisionProfileName(UCollisionProfile::PhysicsActor_ProfileName);
		// The player walks through loose books instead of being blocked or launched by them.
		Mesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		Mesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Mesh->SetEnableGravity(true);
		Mesh->SetSimulatePhysics(true);
		Mesh->WakeAllRigidBodies();
		break;

	case EBookState::Held:
		Mesh->SetSimulatePhysics(false);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		SetActorHiddenInGame(true);
		break;

	case EBookState::Shelved:
		Mesh->SetSimulatePhysics(false);
		SetActorHiddenInGame(false);
		Mesh->SetCollisionObjectType(ECC_WorldDynamic);
		Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
		Mesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		break;

	case EBookState::Pooled:
		Mesh->SetSimulatePhysics(false);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		SetActorHiddenInGame(true);
		break;

	case EBookState::Staged:
	default:
		Mesh->SetSimulatePhysics(false);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		SetActorHiddenInGame(false);
		break;
	}
}

void ABook::Throw(FVector Impulse)
{
	SetBookState(EBookState::Loose);
	Mesh->AddImpulse(Impulse, NAME_None, true);
	Mesh->SetPhysicsAngularVelocityInDegrees(FVector(0.0, 540.0, 90.0));
}
