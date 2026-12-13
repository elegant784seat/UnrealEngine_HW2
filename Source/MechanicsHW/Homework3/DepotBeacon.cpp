#include "DepotBeacon.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "UObject/ConstructorHelpers.h"

ADepotBeacon::ADepotBeacon()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere"));

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Plinth = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Plinth"));
	Plinth->SetupAttachment(RootComponent);
	Plinth->SetStaticMesh(Cylinder.Object);
	Plinth->SetRelativeLocation(FVector(0, 0, 32));
	Plinth->SetRelativeScale3D(FVector(0.65, 0.65, 0.64));
	Plinth->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);

	Brazier = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Brazier"));
	Brazier->SetupAttachment(RootComponent);
	Brazier->SetStaticMesh(Cylinder.Object);
	Brazier->SetRelativeLocation(FVector(0, 0, 69));
	Brazier->SetRelativeScale3D(FVector(0.84, 0.84, 0.15));
	Brazier->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);

	Ember = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Ember"));
	Ember->SetupAttachment(RootComponent);
	Ember->SetStaticMesh(Sphere.Object);
	Ember->SetRelativeLocation(FVector(0, 0, 95));
	Ember->SetRelativeScale3D(FVector(0.38, 0.38, 0.55));
	Ember->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Ember->SetCastShadow(false);

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("BeaconLight"));
	Light->SetupAttachment(RootComponent);
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetRelativeLocation(FVector(0, 0, 128));
	Light->SetLightColor(FLinearColor(1.0, 0.42, 0.11));
	Light->SetIntensity(2600.0f);
	Light->SetAttenuationRadius(740.0f);
	Light->SetSourceRadius(24.0f);
}

bool ADepotBeacon::Protects(const FVector& Position) const
{
	const FVector Offset = Position - GetActorLocation();
	return FMath::Abs(Offset.X) <= SafeHalfWidth && FMath::Abs(Offset.Y) <= SafeHalfWidth
		&& FMath::Abs(Offset.Z) <= 235.0;
}

const ADepotBeacon* ADepotBeacon::FindProtecting(const UWorld* World, const FVector& Position)
{
	for (const ADepotBeacon* Beacon : TActorRange<ADepotBeacon>(World))
	{
		if (Beacon->Protects(Position))
		{
			return Beacon;
		}
	}
	return nullptr;
}
