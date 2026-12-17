#pragma once
#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "SkyBakeCommandlet.generated.h"

UCLASS()
class USkyBakeCommandlet final : public UCommandlet
{
    GENERATED_BODY()
public:
    USkyBakeCommandlet();
    virtual int32 Main(const FString& Params) override;
};
