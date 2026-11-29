#include "Core/BookLook.h"

#include "Misc/Crc.h"

namespace
{
	/** Murmur3 32-bit finaliser: spreads every input bit over the output. */
	uint32 Mix32(uint32 H)
	{
		H ^= H >> 16;
		H *= 0x85EBCA6Bu;
		H ^= H >> 13;
		H *= 0xC2B2AE35u;
		H ^= H >> 16;
		return H;
	}

	/** Maps 16 bits to [-1, 1]. */
	float SignedUnit(uint32 Bits16)
	{
		return static_cast<float>(Bits16 & 0xFFFFu) / 32767.5f - 1.f;
	}
}

namespace ShelfwrightLook
{
	uint32 StableHash(const FBookId& Id)
	{
		const uint32 SeriesHash = FCrc::StrCrc32(*Id.SeriesId.ToString());
		return Mix32(SeriesHash ^ (static_cast<uint32>(Id.Volume) * 0x9E3779B1u));
	}

	FLinearColor JitteredColor(const FBookId& Id, FLinearColor Base)
	{
		const float Factor = 1.f + SignedUnit(StableHash(Id)) * JitterFraction;
		return FLinearColor(Base.R * Factor, Base.G * Factor, Base.B * Factor, Base.A);
	}

	float HeightScale(const FBookId& Id)
	{
		const uint32 H = Mix32(StableHash(Id) + 0x7F4A7C15u);
		return 1.f + SignedUnit(H >> 8) * JitterFraction;
	}
}
