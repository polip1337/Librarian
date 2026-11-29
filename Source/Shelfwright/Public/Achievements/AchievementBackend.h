#pragma once

#include "CoreMinimal.h"

/** Local now. A Steam backend can sit behind SHELFWRIGHT_WITH_STEAM without a login in this build. */
class SHELFWRIGHT_API IAchievementBackend
{
public:
	virtual ~IAchievementBackend() = default;
	virtual void Unlock(const FString& Id) = 0;
	virtual bool IsUnlocked(const FString& Id) const = 0;
	virtual void Replace(const TArray<FString>& Ids) = 0;
	virtual int32 Count() const = 0;
	virtual FString Name() const = 0;
};

class SHELFWRIGHT_API FLocalAchievementBackend : public IAchievementBackend
{
public:
	virtual void Unlock(const FString& Id) override;
	virtual bool IsUnlocked(const FString& Id) const override;
	virtual void Replace(const TArray<FString>& Ids) override;
	virtual int32 Count() const override { return Ids.Num(); }
	virtual FString Name() const override { return TEXT("local"); }

private:
	TArray<FString> Ids;
};

#if SHELFWRIGHT_WITH_STEAM
/** Compiled only when the Steam flag is on. This build leaves the flag at 0. */
class SHELFWRIGHT_API FSteamAchievementBackend : public IAchievementBackend
{
public:
	virtual void Unlock(const FString& Id) override;
	virtual bool IsUnlocked(const FString& Id) const override;
	virtual void Replace(const TArray<FString>& Ids) override;
	virtual int32 Count() const override { return Ids.Num(); }
	virtual FString Name() const override { return TEXT("steam"); }

private:
	TArray<FString> Ids;
};
#endif
