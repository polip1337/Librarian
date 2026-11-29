#include "Shelving/LibraryStateSubsystem.h"

#include "Engine/World.h"
#include "Flow/ShelfwrightFlowSubsystem.h"
#include "Shelving/ShelfRow.h"

bool ULibraryStateSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return Super::ShouldCreateSubsystem(Outer) && World && World->IsGameWorld();
}

void ULibraryStateSubsystem::RegisterRow(AShelfRow* Row)
{
	if (Row)
	{
		Rows.AddUnique(Row);
	}
}

void ULibraryStateSubsystem::UnregisterRow(AShelfRow* Row)
{
	Rows.Remove(Row);
}

void ULibraryStateSubsystem::NotifyRowValidityChanged(AShelfRow* Row, bool bNowValid)
{
	if (bNowValid)
	{
		OnRowValid.Broadcast(Row);
		if (UShelfwrightFlowSubsystem* Flow = GetWorld()->GetSubsystem<UShelfwrightFlowSubsystem>())
		{
			Flow->QueueAutosave();
		}
	}
}

int32 ULibraryStateSubsystem::GetRowCount() const
{
	int32 Count = 0;
	for (const TWeakObjectPtr<AShelfRow>& Row : Rows)
	{
		Count += Row.IsValid() ? 1 : 0;
	}
	return Count;
}

int32 ULibraryStateSubsystem::GetValidRowCount() const
{
	int32 Count = 0;
	for (const TWeakObjectPtr<AShelfRow>& Row : Rows)
	{
		if (const AShelfRow* Live = Row.Get())
		{
			Count += Live->IsRowValid() ? 1 : 0;
		}
	}
	return Count;
}

int32 ULibraryStateSubsystem::GetShelvedBookCount() const
{
	int32 Count = 0;
	for (const TWeakObjectPtr<AShelfRow>& Row : Rows)
	{
		if (const AShelfRow* Live = Row.Get())
		{
			Count += Live->GetFilledCount();
		}
	}
	return Count;
}

void ULibraryStateSubsystem::ForEachRow(TFunctionRef<void(AShelfRow&)> Visitor) const
{
	for (const TWeakObjectPtr<AShelfRow>& Row : Rows)
	{
		if (AShelfRow* Live = Row.Get())
		{
			Visitor(*Live);
		}
	}
}
