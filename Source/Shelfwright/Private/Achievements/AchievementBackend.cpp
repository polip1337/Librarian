#include "Achievements/AchievementBackend.h"

void FLocalAchievementBackend::Unlock(const FString& Id)
{
	Ids.AddUnique(Id);
}

bool FLocalAchievementBackend::IsUnlocked(const FString& Id) const
{
	return Ids.Contains(Id);
}

void FLocalAchievementBackend::Replace(const TArray<FString>& InIds)
{
	Ids = InIds;
}

#if SHELFWRIGHT_WITH_STEAM
void FSteamAchievementBackend::Unlock(const FString& Id)
{
	Ids.AddUnique(Id);
}

bool FSteamAchievementBackend::IsUnlocked(const FString& Id) const
{
	return Ids.Contains(Id);
}

void FSteamAchievementBackend::Replace(const TArray<FString>& InIds)
{
	Ids = InIds;
}
#endif
