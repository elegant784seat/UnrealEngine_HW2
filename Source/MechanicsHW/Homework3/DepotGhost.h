#pragma once

#include "../Homework2/DepotGuard.h"
#include "DepotGhost.generated.h"

class UMaterialInstanceDynamic;

UCLASS()
class ADepotGhost : public ADepotGuard
{
	GENERATED_BODY()

public:
	ADepotGhost();
	void ApplyTorchExposure(float Seconds);
	float GetHealth() const { return Health; }

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	static constexpr float MaxHealth = 100.0f;
	static constexpr float DissolveDuration = 1.45f;
	float Health = MaxHealth;
	float DamageFlash = 0.0f;
	float DissolveElapsed = 0.0f;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> GhostMaterials;
};
