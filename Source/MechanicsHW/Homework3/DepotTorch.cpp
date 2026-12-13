#include "DepotTorch.h"

#include "DepotBeacon.h"
#include "DepotNightGameMode.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/CollisionProfile.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/WorldSettings.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MechanicsHWCharacter.h"

UDepotTorch::UDepotTorch()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

bool UDepotTorch::IsAvailable() const
{
	const UWorld* World = GetWorld();
	const UClass* Mode = World && World->GetWorldSettings() ? World->GetWorldSettings()->DefaultGameMode.Get() : nullptr;
	return Mode && Mode->IsChildOf(ADepotNightGameMode::StaticClass());
}

void UDepotTorch::BeginPlay()
{
	Super::BeginPlay();
	if (!IsAvailable())
	{
		return;
	}

	auto* Character = CastChecked<AMechanicsHWCharacter>(GetOwner());
	auto MakeMesh = [Character](const TCHAR* Name, const TCHAR* Asset, FVector Location, FVector Scale)
	{
		auto* Mesh = NewObject<UStaticMeshComponent>(Character, Name);
		Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, Asset));
		Mesh->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		Mesh->SetCastShadow(false);
		Mesh->SetRelativeLocation(Location);
		Mesh->SetRelativeScale3D(Scale);
		return Mesh;
	};

	Grip = MakeMesh(TEXT("TorchGrip"), TEXT("/Engine/BasicShapes/Cylinder.Cylinder"),
		FVector::ZeroVector, FVector(0.081, 0.081, 0.55));
	static const FName HandSocket(TEXT("hand_r"));
	if (Character->GetMesh()->DoesSocketExist(HandSocket))
	{
		Grip->SetupAttachment(Character->GetMesh(), HandSocket);
		Grip->SetAbsolute(false, true, false);
	}
	else
	{
		Grip->SetupAttachment(Character->GetRootComponent());
		Grip->SetRelativeLocation(FVector(15, 33, -10));
	}
	Grip->RegisterComponent();
	Grip->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Homework3/M_Brazier.M_Brazier")));

	Tip = MakeMesh(TEXT("TorchTip"), TEXT("/Engine/BasicShapes/Sphere.Sphere"),
		FVector(0, 0, 56), FVector(1.9, 1.9, 0.38));
	Tip->SetupAttachment(Grip);
	Tip->RegisterComponent();
	if (auto* Parent = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Homework3/M_Ember.M_Ember")))
	{
		Flame = Tip->CreateDynamicMaterialInstance(0, Parent);
	}

	Light = NewObject<UPointLightComponent>(Character, TEXT("TorchLight"));
	Light->SetupAttachment(Grip);
	Light->SetRelativeLocation(FVector(0, 0, 86));
	Light->SetLightColor(FLinearColor(1.0, 0.54, 0.20));
	Light->SetSourceRadius(14.0f);
	Light->RegisterComponent();
	UpdateLight();
	Character->OnInteraction.AddUniqueDynamic(this, &UDepotTorch::Refill);
}

void UDepotTorch::BindInput(UEnhancedInputComponent& Input)
{
	if (!IsAvailable())
	{
		return;
	}
	const auto* Controller = Cast<APlayerController>(CastChecked<APawn>(GetOwner())->GetController());
	auto* Subsystem = Controller ? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Controller->GetLocalPlayer()) : nullptr;
	if (!Subsystem)
	{
		return;
	}
	if (!Mapping)
	{
		ToggleAction = NewObject<UInputAction>(this, TEXT("IA_ToggleTorch"));
		Mapping = NewObject<UInputMappingContext>(this, TEXT("IMC_Torch"));
		Mapping->MapKey(ToggleAction, EKeys::F);
	}
	InputSubsystem = Subsystem;
	Subsystem->AddMappingContext(Mapping, 1);
	Input.BindAction(ToggleAction, ETriggerEvent::Started, this, &UDepotTorch::Toggle);
}

void UDepotTorch::EndPlay(const EEndPlayReason::Type Reason)
{
	if (InputSubsystem.IsValid() && Mapping)
	{
		InputSubsystem->RemoveMappingContext(Mapping);
	}
	Super::EndPlay(Reason);
}

void UDepotTorch::Toggle()
{
	if (Light && Fuel > 0.0f)
	{
		bLit = !bLit;
		SetComponentTickEnabled(bLit);
		UpdateLight();
	}
}

void UDepotTorch::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction)
{
	Super::TickComponent(DeltaTime, TickType, TickFunction);
	Fuel = FMath::Max(0.0f, Fuel - DeltaTime);
	bLit = Fuel > 0.0f;
	SetComponentTickEnabled(bLit);
	UpdateLight();
}

void UDepotTorch::UpdateLight()
{
	const float FuelRatio = GetFuelRatio();
	Light->SetVisibility(bLit);
	Light->SetIntensity(FMath::Lerp(460.0f, 3400.0f, FuelRatio));
	Light->SetAttenuationRadius(FMath::Lerp(430.0f, 1020.0f, FuelRatio));
	if (Flame)
	{
		Flame->SetScalarParameterValue(TEXT("Glow"), bLit ? FMath::Lerp(2.0f, 11.0f, FuelRatio) : 0.05f);
	}
}

bool UDepotTorch::CanRefuel() const
{
	return Fuel < MaxFuel && ADepotBeacon::FindProtecting(GetWorld(), GetOwner()->GetActorLocation());
}

void UDepotTorch::Refill()
{
	if (CanRefuel())
	{
		Fuel = MaxFuel;
		UpdateLight();
	}
}

bool UDepotTorch::Illuminates(const AActor& Actor, float RangeMultiplier) const
{
	if (!bLit || !Light)
	{
		return false;
	}
	const FVector Start = Light->GetComponentLocation();
	const FVector End = Actor.GetActorLocation() + FVector(0, 0, 28);
	if (FVector::DistSquared(Start, End) > FMath::Square(Light->AttenuationRadius * RangeMultiplier))
	{
		return false;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DepotTorch), false, GetOwner());
	Params.AddIgnoredActor(&Actor);
	return !GetWorld()->LineTraceTestByChannel(Start, End, ECC_Visibility, Params);
}
