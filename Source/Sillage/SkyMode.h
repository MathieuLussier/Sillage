#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "SkyMode.generated.h"

UCLASS()
class ASkyMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ASkyMode();
};

UCLASS()
class ASkyHud : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};

struct FSky;
UCLASS()
class ASkyHelm : public APlayerController
{
    GENERATED_BODY()
public:
    TSharedPtr<FSky> Sky;
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void PlayerTick(float DeltaTime) override;
    virtual bool InputKey(const FInputKeyEventArgs& KeyArgs) override;
    virtual void CalcCamera(float DeltaTime,FMinimalViewInfo& View) override;
};
