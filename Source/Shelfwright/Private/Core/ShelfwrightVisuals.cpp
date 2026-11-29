#include "Core/ShelfwrightVisuals.h"

#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Shelfwright.h"
#include "UObject/UObjectGlobals.h"

namespace ShelfwrightVisuals
{
	const TCHAR* const BookMaterialPath = TEXT("/Game/Shelfwright/Books/M_Book_Basic");
	const FName ColorParameterName(TEXT("Color"));

	UMaterialInterface* LoadBaseMaterial()
	{
		static bool bLoggedFallback = false;

		if (UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, BookMaterialPath, nullptr, LOAD_Quiet | LOAD_NoWarn))
		{
			return Material;
		}

		if (!bLoggedFallback)
		{
			bLoggedFallback = true;
			UE_LOG(LogShelfwright, Warning,
				TEXT("Material %s did not load; falling back to /Engine/BasicShapes/BasicShapeMaterial (no Color parameter). Create the material with a vector parameter named Color."),
				BookMaterialPath);
		}
		return LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	}

	UMaterialInstanceDynamic* MakeColorMaterial(UObject* Outer, const FLinearColor& Color)
	{
		UMaterialInterface* Base = LoadBaseMaterial();
		if (!Base)
		{
			return nullptr;
		}
		UMaterialInstanceDynamic* Instance = UMaterialInstanceDynamic::Create(Base, Outer);
		if (Instance)
		{
			Instance->SetVectorParameterValue(ColorParameterName, Color);
		}
		return Instance;
	}

	bool EnsureInstancedMeshUsage(UMaterialInterface* Material)
	{
		UMaterial* Base = Material ? Material->GetMaterial() : nullptr;
		if (!Base)
		{
			return false;
		}
		if (Base->GetUsageByFlag(MATUSAGE_InstancedStaticMeshes))
		{
			return true;
		}
#if WITH_EDITOR
		UE_LOG(LogShelfwright, Warning, TEXT("Material %s lacks the InstancedStaticMeshes usage flag; setting it in memory and recompiling. Save the asset with the flag (Tools/create_slice_assets.py) so cooked builds render it."), *Base->GetPathName());
		Base->SetUsageByFlag(MATUSAGE_InstancedStaticMeshes, true);
		Base->PostEditChange();
		return Base->GetUsageByFlag(MATUSAGE_InstancedStaticMeshes);
#else
		UE_LOG(LogShelfwright, Error, TEXT("Material %s lacks the InstancedStaticMeshes usage flag; instanced meshes will render with the default material. Save the asset with the flag."), *Base->GetPathName());
		return false;
#endif
	}

	FLinearColor CoverColorFromName(const FString& Name)
	{
		struct FNamedColor
		{
			const TCHAR* Word;
			FLinearColor Color;
		};
		static const FNamedColor Table[] =
		{
			{ TEXT("white"), FLinearColor(0.80f, 0.78f, 0.72f) },
			{ TEXT("black"), FLinearColor(0.02f, 0.02f, 0.025f) },
			{ TEXT("grey"), FLinearColor(0.20f, 0.20f, 0.22f) },
			{ TEXT("green"), FLinearColor(0.04f, 0.28f, 0.08f) },
			{ TEXT("brown"), FLinearColor(0.20f, 0.09f, 0.03f) },
			{ TEXT("blue"), FLinearColor(0.04f, 0.10f, 0.45f) },
			{ TEXT("red"), FLinearColor(0.50f, 0.04f, 0.04f) },
			{ TEXT("gold"), FLinearColor(0.75f, 0.50f, 0.06f) },
			{ TEXT("orange"), FLinearColor(0.70f, 0.24f, 0.03f) },
			{ TEXT("purple"), FLinearColor(0.25f, 0.06f, 0.40f) },
			{ TEXT("teal"), FLinearColor(0.03f, 0.35f, 0.35f) },
		};
		for (const FNamedColor& Entry : Table)
		{
			if (Name.Equals(Entry.Word, ESearchCase::IgnoreCase))
			{
				return Entry.Color;
			}
		}
		return FLinearColor(0.20f, 0.20f, 0.22f);
	}
}
