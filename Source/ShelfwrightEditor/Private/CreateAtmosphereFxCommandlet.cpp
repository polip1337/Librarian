#include "CreateAtmosphereFxCommandlet.h"

#include "NiagaraEditorUtilities.h"
#include "NiagaraEmitter.h"
#include "NiagaraSystem.h"
#include "ShelfwrightEditor.h"
#include "UObject/SavePackage.h"

UCreateAtmosphereFxCommandlet::UCreateAtmosphereFxCommandlet()
{
	IsClient = false;
	IsEditor = true;
	IsServer = false;
	LogToConsole = true;
	HelpDescription = TEXT("Add a generated sprite emitter to NS_RowGlow, NS_Dust, NS_FloorReveal and NS_ZoneRestore.");
}

namespace
{
	bool Dress(const TCHAR* ObjectPath)
	{
		UNiagaraSystem* System = LoadObject<UNiagaraSystem>(nullptr, ObjectPath);
		if (!System)
		{
			UE_LOG(LogShelfwrightEditor, Error, TEXT("CreateAtmosphereFx missing %s"), ObjectPath);
			return false;
		}
		if (System->GetEmitterHandles().Num() > 0)
		{
			UE_LOG(LogShelfwrightEditor, Display, TEXT("CreateAtmosphereFx %s already has %d emitters"), *System->GetName(), System->GetEmitterHandles().Num());
			return true;
		}
		UNiagaraEmitter* Template = LoadObject<UNiagaraEmitter>(nullptr, TEXT("/Niagara/DefaultAssets/Templates/Emitters/Minimal.Minimal"));
		if (!Template)
		{
			UE_LOG(LogShelfwrightEditor, Error, TEXT("CreateAtmosphereFx could not load the engine Minimal emitter"));
			return false;
		}
		// InitializeEmitter plus AddEmitterHandle crashes: the new emitter has no GraphSource (NiagaraEmitter.cpp:812).
		FNiagaraEditorUtilities::AddEmitterToSystem(*System, *Template, Template->GetExposedVersion().VersionGuid, true);
		const FNiagaraTypeDefinition FloatType = FNiagaraTypeDefinition::GetFloatDef();
		FNiagaraUserRedirectionParameterStore& Users = System->GetExposedParameters();
		Users.AddParameter(FNiagaraVariable(FloatType, TEXT("User.SpawnRate")), true, true);
		Users.AddParameter(FNiagaraVariable(FloatType, TEXT("User.Reveal")), true, true);
		Users.AddParameter(FNiagaraVariable(FloatType, TEXT("User.Dust")), true, true);
		Users.AddParameter(FNiagaraVariable(FloatType, TEXT("User.Light")), true, true);
		Users.AddParameter(FNiagaraVariable(FNiagaraTypeDefinition::GetColorDef(), TEXT("User.Color")), true, true);
		System->RequestCompile(false);
		System->WaitForCompilationComplete();
		System->MarkPackageDirty();
		UPackage* Package = System->GetOutermost();
		const FString Filename = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());
		FSavePackageArgs SaveArgs;
		SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
		SaveArgs.SaveFlags = SAVE_NoError;
		const bool bSaved = UPackage::SavePackage(Package, System, *Filename, SaveArgs);
		UE_LOG(LogShelfwrightEditor, Display, TEXT("CreateAtmosphereFx %s emitters=%d saved=%d"), *System->GetName(), System->GetEmitterHandles().Num(), bSaved ? 1 : 0);
		return bSaved && System->GetEmitterHandles().Num() > 0;
	}
}

int32 UCreateAtmosphereFxCommandlet::Main(const FString& Params)
{
	UE_LOG(LogShelfwrightEditor, Display, TEXT("CreateAtmosphereFx args=%s"), *Params);
	const TCHAR* Paths[] = {
		TEXT("/Game/Shelfwright/FX/NS_RowGlow.NS_RowGlow"),
		TEXT("/Game/Shelfwright/FX/NS_Dust.NS_Dust"),
		TEXT("/Game/Shelfwright/FX/NS_FloorReveal.NS_FloorReveal"),
		TEXT("/Game/Shelfwright/FX/NS_ZoneRestore.NS_ZoneRestore"),
	};
	bool bOk = true;
	for (const TCHAR* Path : Paths)
	{
		bOk = Dress(Path) && bOk;
	}
	return bOk ? 0 : 1;
}
