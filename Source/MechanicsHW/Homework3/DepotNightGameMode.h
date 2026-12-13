#pragma once

#include "GameFramework/HUD.h"
#include "MechanicsHWGameMode.h"
#include "DepotNightGameMode.generated.h"

UCLASS()
class ADepotNightHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
};

UCLASS()
class ADepotNightGameMode : public AMechanicsHWGameMode
{
	GENERATED_BODY()

public:
	ADepotNightGameMode();
};
