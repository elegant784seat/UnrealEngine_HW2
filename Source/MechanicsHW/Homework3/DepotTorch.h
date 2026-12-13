#pragma once

#include "Components/ActorComponent.h"
#include "DepotTorch.generated.h"

class UEnhancedInputComponent;
class UInputAction;
class UInputMappingContext;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UStaticMeshComponent;

UCLASS()
class UDepotTorch : public UActorComponent
{
	GENERATED_BODY()

public:
	UDepotTorch();

	void BindInput(UEnhancedInputComponent& Input);
	bool IsAvailable() const;
	bool Illuminates(const AActor& Actor, float RangeMultiplier = 1.0f) const;
	bool CanRefuel() const;
	float GetFuelRatio() const { return Fuel / MaxFuel; }
	bool IsLit() const { return bLit; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction) override;

private:
	void Toggle();
	void UpdateLight();

	UFUNCTION()
	void Refill();

	static constexpr float MaxFuel = 45.0f;
	float Fuel = MaxFuel;
	bool bLit = false;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Grip;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Tip;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> Light;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> Flame;

	UPROPERTY()
	TObjectPtr<UInputAction> ToggleAction;

	UPROPERTY()
	TObjectPtr<UInputMappingContext> Mapping;

	TWeakObjectPtr<class UEnhancedInputLocalPlayerSubsystem> InputSubsystem;
};
