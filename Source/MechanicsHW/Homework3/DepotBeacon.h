#pragma once

#include "GameFramework/Actor.h"
#include "DepotBeacon.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;

UCLASS()
class ADepotBeacon : public AActor
{
	GENERATED_BODY()

public:
	ADepotBeacon();

	// Keep the NavArea_Null volume in the level aligned with this footprint.
	static constexpr double SafeHalfWidth = 270.0;
	bool Protects(const FVector& Position) const;
	static const ADepotBeacon* FindProtecting(const UWorld* World, const FVector& Position);

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Plinth;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Brazier;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Ember;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UPointLightComponent> Light;
};
