#pragma once

#include "Commandlets/Commandlet.h"
#include "CreateAtmosphereFxCommandlet.generated.h"

/** -run=CreateAtmosphereFx. Adds a generated sprite emitter to each M7b Niagara system. */
UCLASS()
class UCreateAtmosphereFxCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	UCreateAtmosphereFxCommandlet();
	virtual int32 Main(const FString& Params) override;
};
