#include "DepotGhost.h"

#include "BrainComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

ADepotGhost::ADepotGhost()
{
	PrimaryActorTick.bCanEverTick = true;
}

void ADepotGhost::BeginPlay()
{
	Super::BeginPlay();
	GetMesh()->SetCastShadow(false);
	for (int32 Slot = 0; Slot < GetMesh()->GetNumMaterials(); ++Slot)
	{
		if (auto* Material = GetMesh()->CreateDynamicMaterialInstance(Slot))
		{
			GhostMaterials.Add(Material);
		}
	}
}

void ADepotGhost::ApplyTorchExposure(float Seconds)
{
	if (Health <= 0.0f || Seconds <= 0.0f)
	{
		return;
	}

	Health = FMath::Max(0.0f, Health - 22.0f * Seconds);
	DamageFlash = 1.0f;
	if (Health == 0.0f)
	{
		if (auto* AI = Cast<AAIController>(GetController()))
		{
			AI->StopMovement();
			if (UBrainComponent* Brain = AI->GetBrainComponent())
			{
				Brain->StopLogic(TEXT("Banished"));
			}
		}
		GetCharacterMovement()->DisableMovement();
		SetActorEnableCollision(false);
		SetBehaviorState(INVTEXT("BANISHED"), FColor(247, 181, 111), 0.0f, nullptr);
	}
}

void ADepotGhost::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float PreviousFlash = DamageFlash;
	DamageFlash = FMath::Max(0.0f, DamageFlash - 2.15f * DeltaSeconds);
	if (PreviousFlash > 0.0f || Health == 0.0f)
	{
		for (UMaterialInstanceDynamic* Material : GhostMaterials)
		{
			Material->SetScalarParameterValue(TEXT("Damage"), DamageFlash);
		}
	}

	if (Health == 0.0f)
	{
		DissolveElapsed += DeltaSeconds;
		const float Progress = FMath::Clamp(DissolveElapsed / DissolveDuration, 0.0f, 1.0f);
		for (UMaterialInstanceDynamic* Material : GhostMaterials)
		{
			Material->SetScalarParameterValue(TEXT("Dissolve"), Progress);
		}
		if (DissolveElapsed >= DissolveDuration)
		{
			Destroy();
		}
	}
}
