#pragma once

#include "CoreMinimal.h"
#include "Core/BookId.h"

/**
 * Deterministic per-book look variation (M3). Pure functions of the book id, so a book looks the same as a far
 * instanced-mesh instance and as a near ABook actor, in every session.
 */
namespace ShelfwrightLook
{
	/** Largest relative change of brightness and of height: +-8 percent. */
	constexpr float JitterFraction = 0.08f;

	/** Hash of the id that is stable between sessions (FName hashes are not): CRC of the series text mixed with the volume. */
	SHELFWRIGHT_API uint32 StableHash(const FBookId& Id);

	/** The base cover colour with RGB scaled by a factor in [0.92, 1.08] chosen from the id. Alpha is unchanged. */
	SHELFWRIGHT_API FLinearColor JitteredColor(const FBookId& Id, FLinearColor Base);

	/** Height multiplier in [0.92, 1.08] chosen from the id. Thickness and depth are never scaled. */
	SHELFWRIGHT_API float HeightScale(const FBookId& Id);
}
