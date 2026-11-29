#include "Data/BookCatalogSubsystem.h"

#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Shelfwright.h"

namespace
{
	bool ReadJsonArray(const FString& Path, TArray<TSharedPtr<FJsonValue>>& OutArray)
	{
		FString Text;
		if (!FFileHelper::LoadFileToString(Text, *Path))
		{
			UE_LOG(LogShelfwright, Error, TEXT("Catalog: cannot read %s"), *Path);
			return false;
		}
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
		if (!FJsonSerializer::Deserialize(Reader, OutArray))
		{
			UE_LOG(LogShelfwright, Error, TEXT("Catalog: %s is not a JSON array"), *Path);
			OutArray.Reset();
			return false;
		}
		return true;
	}

	FName NameField(const FJsonObject& Object, const TCHAR* Field)
	{
		FString Value;
		return Object.TryGetStringField(Field, Value) ? FName(*Value) : NAME_None;
	}

	FString StringField(const FJsonObject& Object, const TCHAR* Field)
	{
		FString Value;
		Object.TryGetStringField(Field, Value);
		return Value;
	}

	int32 IntField(const FJsonObject& Object, const TCHAR* Field)
	{
		int32 Value = 0;
		Object.TryGetNumberField(Field, Value);
		return Value;
	}

	bool BoolField(const FJsonObject& Object, const TCHAR* Field)
	{
		bool bValue = false;
		Object.TryGetBoolField(Field, bValue);
		return bValue;
	}
}

bool UBookCatalogSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return Super::ShouldCreateSubsystem(Outer) && World && World->IsGameWorld();
}

FString UBookCatalogSubsystem::GetDefaultDataDirectory()
{
	return FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT("Data")));
}

bool UBookCatalogSubsystem::LoadFromDirectory(const FString& DataDir, FShelfwrightCatalogData& OutData)
{
	OutData.Reset();
	bool bAllOk = true;

	TArray<TSharedPtr<FJsonValue>> Values;

	if (ReadJsonArray(FPaths::Combine(DataDir, TEXT("series.json")), Values))
	{
		for (const TSharedPtr<FJsonValue>& Value : Values)
		{
			const TSharedPtr<FJsonObject>* Object = nullptr;
			if (!Value.IsValid() || !Value->TryGetObject(Object) || !Object)
			{
				continue;
			}
			FShelfwrightSeriesRecord& Record = OutData.Series.AddDefaulted_GetRef();
			Record.Id = NameField(**Object, TEXT("id"));
			Record.Title = StringField(**Object, TEXT("title"));
			Record.Section = NameField(**Object, TEXT("section"));
			Record.Volumes = IntField(**Object, TEXT("volumes"));
			Record.CoverColor = StringField(**Object, TEXT("cover_color"));
			Record.bStarter = BoolField(**Object, TEXT("starter"));
			Record.DecoySection = NameField(**Object, TEXT("decoy_section"));
		}
	}
	else
	{
		bAllOk = false;
	}

	if (ReadJsonArray(FPaths::Combine(DataDir, TEXT("books.json")), Values))
	{
		for (const TSharedPtr<FJsonValue>& Value : Values)
		{
			const TSharedPtr<FJsonObject>* Object = nullptr;
			if (!Value.IsValid() || !Value->TryGetObject(Object) || !Object)
			{
				continue;
			}
			FShelfwrightBookRecord& Record = OutData.Books.AddDefaulted_GetRef();
			Record.Id = FBookId(NameField(**Object, TEXT("series")), IntField(**Object, TEXT("volume")));
			Record.HomeZone = NameField(**Object, TEXT("home_zone"));
			Record.StartZone = NameField(**Object, TEXT("start_zone"));
			Record.bStray = BoolField(**Object, TEXT("stray"));
		}
	}
	else
	{
		bAllOk = false;
	}

	if (ReadJsonArray(FPaths::Combine(DataDir, TEXT("rows.json")), Values))
	{
		for (const TSharedPtr<FJsonValue>& Value : Values)
		{
			const TSharedPtr<FJsonObject>* Object = nullptr;
			if (!Value.IsValid() || !Value->TryGetObject(Object) || !Object)
			{
				continue;
			}
			FShelfwrightRowRecord& Record = OutData.Rows.AddDefaulted_GetRef();
			Record.Id = NameField(**Object, TEXT("id"));
			Record.Code = StringField(**Object, TEXT("code"));
			Record.Section = NameField(**Object, TEXT("section"));
			Record.Zone = NameField(**Object, TEXT("zone"));
			Record.Bookcase = NameField(**Object, TEXT("bookcase"));
			Record.Capacity = IntField(**Object, TEXT("capacity"));
			const TArray<TSharedPtr<FJsonValue>>* Expected = nullptr;
			if ((*Object)->TryGetArrayField(TEXT("expected_series"), Expected) && Expected)
			{
				for (const TSharedPtr<FJsonValue>& SeriesValue : *Expected)
				{
					FString SeriesId;
					if (SeriesValue.IsValid() && SeriesValue->TryGetString(SeriesId))
					{
						Record.ExpectedSeries.Add(FName(*SeriesId));
					}
				}
			}
		}
	}
	else
	{
		bAllOk = false;
	}

	return bAllOk;
}

void UBookCatalogSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	const FString DataDir = GetDefaultDataDirectory();
	LoadFromDirectory(DataDir, Data);
	BuildIndices();

	UE_LOG(LogShelfwright, Log, TEXT("Catalog: %d series, %d books, %d rows loaded from %s"),
		Data.Series.Num(), Data.Books.Num(), Data.Rows.Num(), *DataDir);
}

void UBookCatalogSubsystem::BuildIndices()
{
	SeriesIndex.Reset();
	RowIndex.Reset();
	for (int32 i = 0; i < Data.Series.Num(); ++i)
	{
		SeriesIndex.Add(Data.Series[i].Id, i);
	}
	for (int32 i = 0; i < Data.Rows.Num(); ++i)
	{
		RowIndex.Add(Data.Rows[i].Id, i);
	}
}

const FShelfwrightSeriesRecord* UBookCatalogSubsystem::FindSeries(FName SeriesId) const
{
	const int32* Index = SeriesIndex.Find(SeriesId);
	return Index ? &Data.Series[*Index] : nullptr;
}

const FShelfwrightRowRecord* UBookCatalogSubsystem::FindRow(FName RowId) const
{
	const int32* Index = RowIndex.Find(RowId);
	return Index ? &Data.Rows[*Index] : nullptr;
}

bool UBookCatalogSubsystem::GetRowSpec(FName RowId, TArray<ShelfwrightRules::FSeriesSpec>& OutSpec) const
{
	OutSpec.Reset();
	const FShelfwrightRowRecord* Row = FindRow(RowId);
	if (!Row)
	{
		return false;
	}
	for (const FName SeriesId : Row->ExpectedSeries)
	{
		const FShelfwrightSeriesRecord* Series = FindSeries(SeriesId);
		if (!Series)
		{
			OutSpec.Reset();
			return false;
		}
		OutSpec.Emplace(Series->Id, Series->Volumes);
	}
	return true;
}

TArray<FBookId> UBookCatalogSubsystem::GetBooksOfSeries(FName SeriesId) const
{
	TArray<FBookId> Result;
	for (const FShelfwrightBookRecord& Book : Data.Books)
	{
		if (Book.Id.SeriesId == SeriesId)
		{
			Result.Add(Book.Id);
		}
	}
	Result.Sort([](const FBookId& A, const FBookId& B) { return A.Volume < B.Volume; });
	return Result;
}
