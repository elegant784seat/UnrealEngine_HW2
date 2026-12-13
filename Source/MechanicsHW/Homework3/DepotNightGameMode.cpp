#include "DepotNightGameMode.h"

#include "DepotBeacon.h"
#include "DepotTorch.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "MechanicsHWCharacter.h"
#include "UObject/ConstructorHelpers.h"

ADepotNightGameMode::ADepotNightGameMode()
{
	static ConstructorHelpers::FClassFinder<APawn> Player(TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter"));
	static ConstructorHelpers::FClassFinder<APlayerController> Controller(TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonPlayerController"));
	DefaultPawnClass = Player.Class;
	PlayerControllerClass = Controller.Class;
	HUDClass = ADepotNightHUD::StaticClass();
}

void ADepotNightHUD::DrawHUD()
{
	Super::DrawHUD();

	const auto* Player = Cast<AMechanicsHWCharacter>(GetOwningPawn());
	const auto* Torch = Player ? Player->GetDepotTorch() : nullptr;
	if (!Torch || !Canvas)
	{
		return;
	}

	const FLinearColor Ink(0.012, 0.020, 0.028, 0.93);
	const FLinearColor Ivory(0.88, 0.90, 0.92);
	const FLinearColor Amber(1.0, 0.58, 0.23);
	const FLinearColor Teal(0.31, 0.82, 0.86);
	const float X = 24;
	const float Y = Canvas->ClipY - 122;
	DrawRect(Ink, X, Y, 282, 98);
	DrawRect(Torch->IsLit() ? Amber : Teal, X, Y, 3, 98);
	UFont* Font = GEngine->GetSmallFont();
	DrawText(TEXT("NIGHT DEPOT"), Ivory, X + 14, Y + 10, Font, 1.3f);
	DrawText(Torch->IsLit() ? TEXT("F   Torch on") : TEXT("F   Torch off"), Amber, X + 14, Y + 34, Font, 1.1f);
	DrawText(TEXT("Sprint"), Teal, X + 14, Y + 53, Font, 1.1f);
	DrawRect(FLinearColor(0.10, 0.13, 0.16), X + 115, Y + 39, 151, 6);
	DrawRect(FLinearColor(0.10, 0.13, 0.16), X + 115, Y + 58, 151, 6);
	DrawRect(Amber, X + 115, Y + 39, 151 * Torch->GetFuelRatio(), 6);
	DrawRect(Teal, X + 115, Y + 58, 151 * FMath::Clamp(Player->Stamina / 100.0f, 0.0f, 1.0f), 6);

	const bool bInWard = ADepotBeacon::FindProtecting(GetWorld(), Player->GetActorLocation()) != nullptr;
	const FString Hint = bInWard
		? (Torch->CanRefuel() ? TEXT("SAFE ZONE   |   E  Refuel") : TEXT("SAFE ZONE   |   Torch full"))
		: (Torch->GetFuelRatio() == 0.0f ? TEXT("Find a brazier to refuel") : TEXT("Brazier light keeps ghosts away"));
	DrawText(Hint, bInWard ? Amber : Ivory, X + 14, Y + 74, Font, 1.1f);
}
