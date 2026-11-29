#include "Zones/ZoneGraphData.h"

#include "Data/BookCatalogSubsystem.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Shelfwright.h"

namespace
{
	bool ZoneGraphReadFile(const FString& Path, FString& OutText)
	{
		if (!FFileHelper::LoadFileToString(OutText, *Path))
		{
			UE_LOG(LogShelfwright, Error, TEXT("Zones: cannot read %s"), *Path);
			return false;
		}
		return true;
	}

	bool ZoneGraphParseObject(const FString& Path, TSharedPtr<FJsonObject>& OutObject)
	{
		FString Text;
		if (!ZoneGraphReadFile(Path, Text))
		{
			return false;
		}
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
		if (!FJsonSerializer::Deserialize(Reader, OutObject) || !OutObject.IsValid())
		{
			UE_LOG(LogShelfwright, Error, TEXT("Zones: %s is not a JSON object"), *Path);
			return false;
		}
		return true;
	}

	bool ZoneGraphParseArray(const FString& Path, TArray<TSharedPtr<FJsonValue>>& OutArray)
	{
		FString Text;
		if (!ZoneGraphReadFile(Path, Text))
		{
			return false;
		}
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
		if (!FJsonSerializer::Deserialize(Reader, OutArray))
		{
			UE_LOG(LogShelfwright, Error, TEXT("Zones: %s is not a JSON array"), *Path);
			return false;
		}
		return true;
	}

	bool ZoneGraphReadVector(const TSharedPtr<FJsonObject>& Object, const TCHAR* Field, FVector& Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
		if (!Object.IsValid() || !Object->TryGetArrayField(Field, Values) || !Values || Values->Num() < 3)
		{
			return false;
		}
		double X = 0.0;
		double Y = 0.0;
		double Z = 0.0;
		if (!(*Values)[0]->TryGetNumber(X) || !(*Values)[1]->TryGetNumber(Y) || !(*Values)[2]->TryGetNumber(Z))
		{
			return false;
		}
		Out = FVector(X, Y, Z);
		return true;
	}

	FString ZoneGraphWriteObject(const TSharedPtr<FJsonObject>& Object)
	{
		FString Text;
		if (!Object.IsValid())
		{
			return TEXT("null");
		}
		const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Text);
		FJsonSerializer::Serialize(Object.ToSharedRef(), Writer);
		return Text;
	}

	TArray<TSharedPtr<FJsonValue>> ZoneGraphMakeVector(const FVector& Value)
	{
		TArray<TSharedPtr<FJsonValue>> Out;
		Out.Add(MakeShared<FJsonValueNumber>(Value.X));
		Out.Add(MakeShared<FJsonValueNumber>(Value.Y));
		Out.Add(MakeShared<FJsonValueNumber>(Value.Z));
		return Out;
	}

	void ZoneGraphReadInts(const TSharedPtr<FJsonObject>& Object, const TCHAR* Field, TArray<int32>& Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
		if (!Object->TryGetArrayField(Field, Values) || !Values)
		{
			return;
		}
		for (const TSharedPtr<FJsonValue>& Value : *Values)
		{
			double Number = 0.0;
			if (Value.IsValid() && Value->TryGetNumber(Number))
			{
				Out.Add(static_cast<int32>(Number));
			}
		}
	}

	void ZoneGraphReadFloats(const TSharedPtr<FJsonObject>& Object, const TCHAR* Field, TArray<float>& Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
		if (!Object->TryGetArrayField(Field, Values) || !Values)
		{
			return;
		}
		for (const TSharedPtr<FJsonValue>& Value : *Values)
		{
			double Number = 0.0;
			if (Value.IsValid() && Value->TryGetNumber(Number))
			{
				Out.Add(static_cast<float>(Number));
			}
		}
	}

	bool ZoneGraphBool(const TSharedPtr<FJsonObject>& Object, const TCHAR* Field)
	{
		bool bValue = false;
		Object->TryGetBoolField(Field, bValue);
		return bValue;
	}
}

FString FZoneGraphData::GetDefaultDataDirectory()
{
	return UBookCatalogSubsystem::GetDefaultDataDirectory();
}

bool FZoneGraphData::Load(const FString& DataDir)
{
	Zones.Reset();
	Bookcases.Reset();
	Rows.Reset();
	Connectors.Reset();
	Plaques.Reset();
	Gates.Reset();
	KeystoneBookcases.Reset();

	TSharedPtr<FJsonObject> Layout;
	if (!ZoneGraphParseObject(FPaths::Combine(DataDir, TEXT("layout_graph.json")), Layout))
	{
		return false;
	}
	const TSharedPtr<FJsonObject>* Placement = nullptr;
	if (!Layout->TryGetObjectField(TEXT("placement"), Placement) || !Placement || !Placement->IsValid())
	{
		UE_LOG(LogShelfwright, Error, TEXT("Zones: layout_graph.json has no placement object"));
		return false;
	}
	const TSharedPtr<FJsonObject> Place = *Placement;

	bool bOk = true;
	const TArray<TSharedPtr<FJsonValue>>* ZoneValues = nullptr;
	if (Place->TryGetArrayField(TEXT("zones"), ZoneValues) && ZoneValues)
	{
		for (const TSharedPtr<FJsonValue>& Value : *ZoneValues)
		{
			const TSharedPtr<FJsonObject>* Object = nullptr;
			if (!Value.IsValid() || !Value->TryGetObject(Object) || !Object)
			{
				continue;
			}
			FPlacedZone& Zone = Zones.AddDefaulted_GetRef();
			FString Id;
			(*Object)->TryGetStringField(TEXT("id"), Id);
			Zone.Id = FName(*Id);
			(*Object)->TryGetStringField(TEXT("name"), Zone.Name);
			ZoneGraphReadInts(*Object, TEXT("levels"), Zone.Levels);
			ZoneGraphReadFloats(*Object, TEXT("floors"), Zone.FloorZ);
			if (!ZoneGraphReadVector(*Object, TEXT("anchor"), Zone.Anchor))
			{
				UE_LOG(LogShelfwright, Error, TEXT("Zones: %s is missing an anchor"), *Id);
				bOk = false;
			}
			const TSharedPtr<FJsonObject>* Box = nullptr;
			if ((*Object)->TryGetObjectField(TEXT("aabb"), Box) && Box)
			{
				ZoneGraphReadVector(*Box, TEXT("min"), Zone.AabbMin);
				ZoneGraphReadVector(*Box, TEXT("max"), Zone.AabbMax);
			}
			else
			{
				UE_LOG(LogShelfwright, Error, TEXT("Zones: %s is missing an aabb"), *Id);
				bOk = false;
			}
		}
	}

	const TArray<TSharedPtr<FJsonValue>>* BookcaseValues = nullptr;
	if (Place->TryGetArrayField(TEXT("bookcases"), BookcaseValues) && BookcaseValues)
	{
		for (const TSharedPtr<FJsonValue>& Value : *BookcaseValues)
		{
			const TSharedPtr<FJsonObject>* Object = nullptr;
			if (!Value.IsValid() || !Value->TryGetObject(Object) || !Object)
			{
				continue;
			}
			FPlacedBookcase& Bookcase = Bookcases.AddDefaulted_GetRef();
			FString Id;
			FString Zone;
			(*Object)->TryGetStringField(TEXT("id"), Id);
			(*Object)->TryGetStringField(TEXT("zone"), Zone);
			Bookcase.Id = FName(*Id);
			Bookcase.Zone = FName(*Zone);
			ZoneGraphReadVector(*Object, TEXT("position"), Bookcase.Position);
		}
	}

	const TArray<TSharedPtr<FJsonValue>>* RowValues = nullptr;
	if (Place->TryGetArrayField(TEXT("rows"), RowValues) && RowValues)
	{
		for (const TSharedPtr<FJsonValue>& Value : *RowValues)
		{
			const TSharedPtr<FJsonObject>* Object = nullptr;
			if (!Value.IsValid() || !Value->TryGetObject(Object) || !Object)
			{
				continue;
			}
			FPlacedRow& Row = Rows.AddDefaulted_GetRef();
			FString Id;
			FString Zone;
			FString Bookcase;
			(*Object)->TryGetStringField(TEXT("id"), Id);
			(*Object)->TryGetStringField(TEXT("zone"), Zone);
			(*Object)->TryGetStringField(TEXT("bookcase"), Bookcase);
			Row.Id = FName(*Id);
			Row.Zone = FName(*Zone);
			Row.Bookcase = FName(*Bookcase);
			ZoneGraphReadVector(*Object, TEXT("position"), Row.Position);
		}
	}

	const TArray<TSharedPtr<FJsonValue>>* ConnectorValues = nullptr;
	if (Place->TryGetArrayField(TEXT("connectors"), ConnectorValues) && ConnectorValues)
	{
		for (const TSharedPtr<FJsonValue>& Value : *ConnectorValues)
		{
			const TSharedPtr<FJsonObject>* Object = nullptr;
			if (!Value.IsValid() || !Value->TryGetObject(Object) || !Object)
			{
				continue;
			}
			FPlacedConnector& Connector = Connectors.AddDefaulted_GetRef();
			FString Id;
			FString From;
			FString To;
			(*Object)->TryGetStringField(TEXT("id"), Id);
			(*Object)->TryGetStringField(TEXT("from"), From);
			(*Object)->TryGetStringField(TEXT("to"), To);
			(*Object)->TryGetStringField(TEXT("kind"), Connector.Kind);
			Connector.Id = FName(*Id);
			Connector.From = FName(*From);
			Connector.To = FName(*To);
			ZoneGraphReadVector(*Object, TEXT("position"), Connector.Position);
			Connector.bOneWay = ZoneGraphBool(*Object, TEXT("one_way"));
			Connector.bBooksOnly = ZoneGraphBool(*Object, TEXT("books_only"));
			Connector.bInternal = ZoneGraphBool(*Object, TEXT("internal"));
			Connector.bShortcut = ZoneGraphBool(*Object, TEXT("shortcut"));
			Connector.bFastTravel = ZoneGraphBool(*Object, TEXT("fast_travel"));
			Connector.bCarryLimited = ZoneGraphBool(*Object, TEXT("carry_limited"));
			if (!(*Object)->TryGetStringField(TEXT("requires"), Connector.Requires))
			{
				Connector.Requires.Reset();
			}
			const TSharedPtr<FJsonObject>* Opens = nullptr;
			if ((*Object)->TryGetObjectField(TEXT("opens_when"), Opens) && Opens)
			{
				Connector.OpensWhenJson = ZoneGraphWriteObject(*Opens);
			}
			else
			{
				Connector.OpensWhenJson = TEXT("null");
			}
		}
	}

	const TArray<TSharedPtr<FJsonValue>>* PlaqueValues = nullptr;
	if (Place->TryGetArrayField(TEXT("plaques"), PlaqueValues) && PlaqueValues)
	{
		for (const TSharedPtr<FJsonValue>& Value : *PlaqueValues)
		{
			const TSharedPtr<FJsonObject>* Object = nullptr;
			if (!Value.IsValid() || !Value->TryGetObject(Object) || !Object)
			{
				continue;
			}
			FPlacedPlaque& Plaque = Plaques.AddDefaulted_GetRef();
			FString Zone;
			(*Object)->TryGetStringField(TEXT("zone"), Zone);
			Plaque.Zone = FName(*Zone);
			ZoneGraphReadVector(*Object, TEXT("position"), Plaque.Position);
		}
	}

	TArray<TSharedPtr<FJsonValue>> GateValues;
	if (ZoneGraphParseArray(FPaths::Combine(DataDir, TEXT("gates.json")), GateValues))
	{
		for (const TSharedPtr<FJsonValue>& Value : GateValues)
		{
			const TSharedPtr<FJsonObject>* Object = nullptr;
			if (!Value.IsValid() || !Value->TryGetObject(Object) || !Object)
			{
				continue;
			}
			FPlacedGate& Gate = Gates.AddDefaulted_GetRef();
			FString Zone;
			(*Object)->TryGetStringField(TEXT("zone"), Zone);
			Gate.Zone = FName(*Zone);
			const TSharedPtr<FJsonObject>* Condition = nullptr;
			if ((*Object)->TryGetObjectField(TEXT("condition"), Condition) && Condition)
			{
				Gate.ConditionJson = ZoneGraphWriteObject(*Condition);
			}
		}
	}
	else
	{
		bOk = false;
	}

	TArray<TSharedPtr<FJsonValue>> RewardValues;
	if (ZoneGraphParseArray(FPaths::Combine(DataDir, TEXT("rewards.json")), RewardValues))
	{
		for (const TSharedPtr<FJsonValue>& Value : RewardValues)
		{
			const TSharedPtr<FJsonObject>* Object = nullptr;
			if (!Value.IsValid() || !Value->TryGetObject(Object) || !Object)
			{
				continue;
			}
			FString Bookcase;
			if ((*Object)->TryGetStringField(TEXT("bookcase"), Bookcase) && !Bookcase.IsEmpty())
			{
				KeystoneBookcases.Add(FName(*Bookcase));
			}
		}
	}

	if (Zones.Num() != 10 || Rows.Num() != 400 || Bookcases.Num() != 85)
	{
		UE_LOG(LogShelfwright, Error, TEXT("Zones: placement counts zones=%d bookcases=%d rows=%d"),
			Zones.Num(), Bookcases.Num(), Rows.Num());
		bOk = false;
	}
	return bOk;
}

bool FZoneGraphData::WriteExport(const FString& Path) const
{
	TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();

	TArray<TSharedPtr<FJsonValue>> ZoneValues;
	for (const FPlacedZone& Zone : Zones)
	{
		TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
		Object->SetStringField(TEXT("id"), Zone.Id.ToString());
		Object->SetStringField(TEXT("name"), Zone.Name);
		TArray<TSharedPtr<FJsonValue>> Levels;
		for (int32 Level : Zone.Levels)
		{
			Levels.Add(MakeShared<FJsonValueNumber>(static_cast<double>(Level)));
		}
		Object->SetArrayField(TEXT("levels"), Levels);
		Object->SetArrayField(TEXT("anchor"), ZoneGraphMakeVector(Zone.Anchor));
		TArray<TSharedPtr<FJsonValue>> Floors;
		for (float Floor : Zone.FloorZ)
		{
			Floors.Add(MakeShared<FJsonValueNumber>(static_cast<double>(Floor)));
		}
		Object->SetArrayField(TEXT("floors"), Floors);
		TSharedRef<FJsonObject> Box = MakeShared<FJsonObject>();
		Box->SetArrayField(TEXT("min"), ZoneGraphMakeVector(Zone.AabbMin));
		Box->SetArrayField(TEXT("max"), ZoneGraphMakeVector(Zone.AabbMax));
		Object->SetObjectField(TEXT("aabb"), Box);
		ZoneValues.Add(MakeShared<FJsonValueObject>(Object));
	}
	Root->SetArrayField(TEXT("zones"), ZoneValues);

	TArray<TSharedPtr<FJsonValue>> BookcaseValues;
	for (const FPlacedBookcase& Bookcase : Bookcases)
	{
		TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
		Object->SetStringField(TEXT("id"), Bookcase.Id.ToString());
		Object->SetStringField(TEXT("zone"), Bookcase.Zone.ToString());
		Object->SetArrayField(TEXT("position"), ZoneGraphMakeVector(Bookcase.Position));
		BookcaseValues.Add(MakeShared<FJsonValueObject>(Object));
	}
	Root->SetArrayField(TEXT("bookcases"), BookcaseValues);

	TArray<TSharedPtr<FJsonValue>> RowValues;
	for (const FPlacedRow& Row : Rows)
	{
		TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
		Object->SetStringField(TEXT("id"), Row.Id.ToString());
		Object->SetStringField(TEXT("zone"), Row.Zone.ToString());
		Object->SetStringField(TEXT("bookcase"), Row.Bookcase.ToString());
		Object->SetArrayField(TEXT("position"), ZoneGraphMakeVector(Row.Position));
		RowValues.Add(MakeShared<FJsonValueObject>(Object));
	}
	Root->SetArrayField(TEXT("rows"), RowValues);

	TArray<TSharedPtr<FJsonValue>> ConnectorValues;
	for (const FPlacedConnector& Connector : Connectors)
	{
		TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
		Object->SetStringField(TEXT("id"), Connector.Id.ToString());
		Object->SetStringField(TEXT("from"), Connector.From.ToString());
		Object->SetStringField(TEXT("to"), Connector.To.ToString());
		Object->SetStringField(TEXT("kind"), Connector.Kind);
		Object->SetArrayField(TEXT("position"), ZoneGraphMakeVector(Connector.Position));
		Object->SetBoolField(TEXT("one_way"), Connector.bOneWay);
		Object->SetBoolField(TEXT("books_only"), Connector.bBooksOnly);
		Object->SetBoolField(TEXT("internal"), Connector.bInternal);
		Object->SetBoolField(TEXT("shortcut"), Connector.bShortcut);
		Object->SetBoolField(TEXT("fast_travel"), Connector.bFastTravel);
		Object->SetBoolField(TEXT("carry_limited"), Connector.bCarryLimited);
		if (Connector.Requires.IsEmpty())
		{
			Object->SetField(TEXT("requires"), MakeShared<FJsonValueNull>());
		}
		else
		{
			Object->SetStringField(TEXT("requires"), Connector.Requires);
		}
		if (Connector.OpensWhenJson.IsEmpty() || Connector.OpensWhenJson == TEXT("null"))
		{
			Object->SetField(TEXT("opens_when"), MakeShared<FJsonValueNull>());
		}
		else
		{
			TSharedPtr<FJsonObject> Opens;
			const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Connector.OpensWhenJson);
			if (FJsonSerializer::Deserialize(Reader, Opens) && Opens.IsValid())
			{
				Object->SetObjectField(TEXT("opens_when"), Opens);
			}
			else
			{
				Object->SetField(TEXT("opens_when"), MakeShared<FJsonValueNull>());
			}
		}
		ConnectorValues.Add(MakeShared<FJsonValueObject>(Object));
	}
	Root->SetArrayField(TEXT("connectors"), ConnectorValues);

	TArray<TSharedPtr<FJsonValue>> PlaqueValues;
	for (const FPlacedPlaque& Plaque : Plaques)
	{
		TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
		Object->SetStringField(TEXT("zone"), Plaque.Zone.ToString());
		Object->SetArrayField(TEXT("position"), ZoneGraphMakeVector(Plaque.Position));
		PlaqueValues.Add(MakeShared<FJsonValueObject>(Object));
	}
	Root->SetArrayField(TEXT("plaques"), PlaqueValues);

	FString Text;
	const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Text);
	FJsonSerializer::Serialize(Root, Writer);
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true);
	if (!FFileHelper::SaveStringToFile(Text, *Path, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		UE_LOG(LogShelfwright, Error, TEXT("Zones: could not write %s"), *Path);
		return false;
	}
	return true;
}

bool FZoneGraphData::LoadAndWriteExport(const FString& DataDir, const FString& OutPath)
{
	FZoneGraphData Data;
	return Data.Load(DataDir) && Data.WriteExport(OutPath);
}

const FPlacedZone* FZoneGraphData::FindZone(FName Id) const
{
	for (const FPlacedZone& Zone : Zones)
	{
		if (Zone.Id == Id)
		{
			return &Zone;
		}
	}
	return nullptr;
}

int32 FZoneGraphData::CountConnectorKinds() const
{
	TSet<FString> Kinds;
	for (const FPlacedConnector& Connector : Connectors)
	{
		Kinds.Add(Connector.Kind);
	}
	return Kinds.Num();
}

void FZoneGraphData::GetConnectorKinds(TArray<FString>& OutKinds) const
{
	TSet<FString> Kinds;
	for (const FPlacedConnector& Connector : Connectors)
	{
		Kinds.Add(Connector.Kind);
	}
	OutKinds = Kinds.Array();
	OutKinds.Sort();
}
