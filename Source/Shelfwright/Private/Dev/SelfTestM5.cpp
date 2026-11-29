// M5 scenario (-SWSelfTest=M5) on L_Library. Drives keystones, one spell, waystones and a save round trip.
#include "Dev/SelfTest.h"

#include "Books/BookStoreSubsystem.h"
#include "Engine/World.h"
#include "Player/ShelfwrightCharacter.h"
#include "Progression/ProgressionSubsystem.h"
#include "Shelfwright.h"
#include "Zones/ZoneGraphSubsystem.h"

namespace
{
	void SWLogM5(const FString& Message)
	{
		UE_LOG(LogShelfwright, Display, TEXT("SW_SELFTEST %s"), *Message);
	}
}

void UShelfwrightSelfTestSubsystem::BuildStepsM5()
{
	AddStep(TEXT("progression loaded"), 0.f, [this](FString& Err)
	{
		const UProgressionSubsystem* Progression = GetWorld()->GetSubsystem<UProgressionSubsystem>();
		if (!Progression || !Progression->IsLoaded())
		{
			Err = TEXT("progression data did not load");
			return false;
		}
		SWLogM5(FString::Printf(TEXT("rewards=%d spells=%d"), Progression->GetRules().RewardCount(), Progression->GetRules().SpellCount()));
		if (Progression->GetRules().RewardCount() != 26 || Progression->GetRules().SpellCount() != 5)
		{
			Err = TEXT("expected 26 rewards and 5 spells");
			return false;
		}
		return true;
	});

	AddStep(TEXT("keystone once"), 0.f, [this](FString& Err)
	{
		UProgressionSubsystem* Progression = GetWorld()->GetSubsystem<UProgressionSubsystem>();
		const bool bFirst = Progression->NotifyBookcaseComplete(FName(TEXT("Z1-1L-B01")));
		const bool bOwns = Progression->GetRules().HasAbility(FName(TEXT("high_jump")));
		const bool bSecond = Progression->NotifyBookcaseComplete(FName(TEXT("Z1-1L-B01")));
		SWLogM5(FString::Printf(TEXT("keystone first=%d owns=%d second=%d grants=%d"), bFirst ? 1 : 0, bOwns ? 1 : 0, bSecond ? 1 : 0, Progression->GetRules().GrantCount()));
		if (!bFirst || !bOwns || bSecond || Progression->GetRules().GrantCount() != 1)
		{
			Err = TEXT("high jump keystone was not granted exactly once");
			return false;
		}
		return true;
	});

	AddStep(TEXT("spell cooldown"), 0.f, [this](FString& Err)
	{
		UProgressionSubsystem* Progression = GetWorld()->GetSubsystem<UProgressionSubsystem>();
		AShelfwrightCharacter* Player = GetPlayer();
		if (!Player || !Progression->NotifyBookcaseComplete(FName(TEXT("Z1-1A-B01"))))
		{
			Err = TEXT("sort keystone did not grant");
			return false;
		}
		const bool bFirst = Player->CastSpellHotkey(1);
		const bool bSecond = Player->CastSpellHotkey(1);
		SWLogM5(FString::Printf(TEXT("sort first=%d second=%d level=%d"), bFirst ? 1 : 0, bSecond ? 1 : 0, Progression->GetRules().SpellLevel(FName(TEXT("sort")))));
		if (!bFirst || bSecond || Progression->GetRules().SpellLevel(FName(TEXT("sort"))) != 1)
		{
			Err = TEXT("sort cooldown or unlock failed");
			return false;
		}
		return true;
	});

	AddStep(TEXT("assemble leaves shelves"), 0.f, [this](FString& Err)
	{
		UProgressionSubsystem* Progression = GetWorld()->GetSubsystem<UProgressionSubsystem>();
		if (!Progression->NotifyBookcaseComplete(FName(TEXT("Z2-1M-B01"))))
		{
			Err = TEXT("assemble keystone did not grant");
			return false;
		}
		TArray<FSpellSubject> Books;
		FSpellSubject Shelved;
		Shelved.Id = FBookId(FName(TEXT("S9")), 1);
		Shelved.State = EBookState::Shelved;
		Shelved.Location = FVector(40.f, 0.f, 0.f);
		Books.Add(Shelved);
		FSpellSubject Loose;
		Loose.Id = FBookId(FName(TEXT("S9")), 2);
		Loose.State = EBookState::Loose;
		Loose.Location = FVector(10.f, 0.f, 0.f);
		Books.Add(Loose);
		TArray<FSpellShelf> Shelves;
		FSpellCastResult Result;
		Progression->GetRules().Tick(10.f);
		const bool bCast = Progression->GetRules().Cast(FName(TEXT("assemble")), Books, Shelves, FName(TEXT("S9")), FVector::ZeroVector, FVector(500.f, 0.f, 0.f), Result);
		SWLogM5(FString::Printf(TEXT("assemble cast=%d skipped=%d shelved_moved=%d"), bCast ? 1 : 0, Result.SkippedShelved, Books[0].Location.Equals(FVector(40.f, 0.f, 0.f), 0.1f) ? 0 : 1));
		if (!bCast || Result.SkippedShelved != 1 || !Books[0].Location.Equals(FVector(40.f, 0.f, 0.f), 0.1f))
		{
			Err = TEXT("assemble moved a shelved book");
			return false;
		}
		return true;
	});

	AddStep(TEXT("gates persist"), 0.5f, [this](FString& Err)
	{
		UZoneGraphSubsystem* Zones = GetWorld()->GetSubsystem<UZoneGraphSubsystem>();
		UProgressionSubsystem* Progression = GetWorld()->GetSubsystem<UProgressionSubsystem>();
		UBookStoreSubsystem* Store = GetWorld()->GetSubsystem<UBookStoreSubsystem>();
		if (!Zones || !Progression || !Store)
		{
			Err = TEXT("zones, progression or store missing");
			return false;
		}
		Zones->SetValidRowCountForTest(135);
		const bool bOpen = Zones->IsZoneOpen(FName(TEXT("Z5")));
		const bool bSaved = Store->SaveToSlot(TEXT("SelfTestM5"));
		Zones->ResetOpenZonesForTest();
		Progression->GetRules().ClearOwnedForTest();
		const bool bLoaded = Store->LoadFromSlot(TEXT("SelfTestM5"));
		const bool bStill = Zones->IsZoneOpen(FName(TEXT("Z5")));
		const bool bAbility = Progression->GetRules().HasAbility(FName(TEXT("high_jump")));
		const int32 SortLevel = Progression->GetRules().SpellLevel(FName(TEXT("sort")));
		SWLogM5(FString::Printf(TEXT("Z5 open=%d saved=%d loaded=%d still=%d ability=%d sort=%d"), bOpen ? 1 : 0, bSaved ? 1 : 0, bLoaded ? 1 : 0, bStill ? 1 : 0, bAbility ? 1 : 0, SortLevel));
		if (!bOpen || !bSaved || !bLoaded || !bStill || !bAbility || SortLevel != 1)
		{
			Err = TEXT("gates or rewards did not survive save and load");
			return false;
		}
		return true;
	});

	AddShot(TEXT("01_ceremony.png"), [this](FString& Err)
	{
		UProgressionSubsystem* Progression = GetWorld()->GetSubsystem<UProgressionSubsystem>();
		AShelfwrightCharacter* Player = GetPlayer();
		if (!Progression || !Player)
		{
			Err = TEXT("no progression or player");
			return false;
		}
		Progression->NotifyBookcaseComplete(FName(TEXT("Z3-1H-B01")));
		PlacePlayer(FVector(200.f, -400.f, 0.f), 0.f, FVector(200.f, 200.f, 80.f));
		SWLogM5(FString::Printf(TEXT("ceremony=%s"), *Progression->GetRules().GetCeremonyText()));
		if (!Progression->GetRules().GetCeremonyText().Contains(TEXT("waystone_network")))
		{
			Err = TEXT("waystone ceremony did not run");
			return false;
		}
		return true;
	});
}
