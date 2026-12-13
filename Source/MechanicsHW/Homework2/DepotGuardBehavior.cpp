#include "DepotGuardBehavior.h"

#include "BehaviorTree/BlackboardComponent.h"
#include "DepotGuard.h"
#include "Homework3/DepotBeacon.h"
#include "Homework3/DepotGhost.h"
#include "Homework3/DepotTorch.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "MechanicsHWCharacter.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"

UBTService_DepotAwareness::UBTService_DepotAwareness()
{
	NodeName = TEXT("Sense player and remember sprint noise");
	Interval = 0.2f;
	RandomDeviation = 0.0f;
	bCreateNodeInstance = true;
}

void UBTService_DepotAwareness::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

	AAIController* Controller = OwnerComp.GetAIOwner();
	ADepotGuard* Guard = Controller ? Cast<ADepotGuard>(Controller->GetPawn()) : nullptr;
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	if (!Guard || !Blackboard)
	{
		return;
	}

	auto* Player = Cast<AMechanicsHWCharacter>(UGameplayStatics::GetPlayerPawn(Guard, 0));
	const bool bWasChasing = Blackboard->GetValueAsObject(DepotGuardKeys::TargetActor) != nullptr;
	const double Distance = Player ? Guard->GetDistanceTo(Player) : TNumericLimits<double>::Max();

	if (auto* Ghost = Cast<ADepotGhost>(Guard))
	{
		const auto* Torch = Player ? Player->GetDepotTorch() : nullptr;
		const bool bPlayerInWard = Player && ADepotBeacon::FindProtecting(Guard->GetWorld(), Player->GetActorLocation());
		const bool bTorchThreat = Torch && Torch->Illuminates(*Guard, 0.85f);
		const bool bRetreat = bTorchThreat || (bPlayerInWard && Distance <= 820.0);
		Blackboard->SetValueAsBool(DepotGuardKeys::LightThreat, bRetreat);

		if (bRetreat || bPlayerInWard)
		{
			Blackboard->ClearValue(DepotGuardKeys::TargetActor);
			Blackboard->ClearValue(DepotGuardKeys::NoiseLocation);
			if (bRetreat)
			{
				Guard->SetBehaviorState(INVTEXT("FLEE"), FColor(118, 230, 242), 310.0f, Player);
				if (Torch && Torch->Illuminates(*Guard, 0.64f))
				{
					Ghost->ApplyTorchExposure(FMath::Min(DeltaSeconds, Interval));
				}
			}
			else
			{
				Guard->SetBehaviorState(INVTEXT("PATROL"), FColor::Cyan, 250.0f, Player);
			}
			return;
		}
	}

	const double SightRange = bWasChasing ? 1650.0 : 1200.0;
	if (Player && Distance <= SightRange && Controller->LineOfSightTo(Player))
	{
		Blackboard->ClearValue(DepotGuardKeys::NoiseLocation);
		Blackboard->SetValueAsObject(DepotGuardKeys::TargetActor, Player);
		Guard->SetBehaviorState(INVTEXT("CHASE"), FColor::Red, 560.0f, Player);
		return;
	}

	if (bWasChasing)
	{
		Blackboard->ClearValue(DepotGuardKeys::TargetActor);
	}

	// Sprint footfalls travel farther than sight and can be heard behind a prop.
	const double Now = Guard->GetWorld()->GetTimeSeconds();
	if (!bWasChasing && Player && Distance <= 2400.0 && Player->bIsSprinting
		&& Player->GetVelocity().SizeSquared2D() >= FMath::Square(520.0)
		&& Player->GetCharacterMovement()->IsMovingOnGround())
	{
		const UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(Guard->GetWorld());
		FNavLocation Noise;
		if (Nav && Nav->ProjectPointToNavigation(Player->GetActorLocation(), Noise, FVector(170.0, 170.0, 250.0)))
		{
			LastNoiseTime = Now;
			if (!Blackboard->IsVectorValueSet(DepotGuardKeys::NoiseLocation)
				|| FVector::DistSquared2D(Blackboard->GetValueAsVector(DepotGuardKeys::NoiseLocation), Noise.Location)
					>= FMath::Square(150.0))
			{
				Blackboard->SetValueAsVector(DepotGuardKeys::NoiseLocation, Noise.Location);
			}
		}
	}

	if (!Player || Now - LastNoiseTime >= 6.0)
	{
		Blackboard->ClearValue(DepotGuardKeys::NoiseLocation);
	}

	if (Blackboard->IsVectorValueSet(DepotGuardKeys::NoiseLocation))
	{
		Guard->SetBehaviorState(INVTEXT("INVESTIGATE"), FColor(255, 175, 30), 380.0f, Player);
	}
	else
	{
		Guard->SetBehaviorState(INVTEXT("PATROL"), FColor::Cyan, 250.0f, Player);
	}
}

UBTTask_DepotPatrolPoint::UBTTask_DepotPatrolPoint()
{
	NodeName = TEXT("Pick reachable point near spawn");
	BlackboardKey.AddVectorFilter(this, GET_MEMBER_NAME_CHECKED(UBTTask_DepotPatrolPoint, BlackboardKey));
}

EBTNodeResult::Type UBTTask_DepotPatrolPoint::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	const auto* Controller = Cast<ADepotGuardController>(OwnerComp.GetAIOwner());
	const auto* Guard = Controller ? Cast<ADepotGuard>(Controller->GetPawn()) : nullptr;
	const UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(OwnerComp.GetWorld());
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	if (!Guard || !Nav || !Blackboard)
	{
		return EBTNodeResult::Failed;
	}

	const FVector& Origin = Controller->GetPatrolOrigin();
	FNavLocation Start;
	FNavLocation Destination;
	if (!Nav->ProjectPointToNavigation(Origin, Start, FVector(170.0, 170.0, 250.0))
		|| !Nav->GetRandomReachablePointInRadius(Start.Location, Guard->PatrolRadius, Destination))
	{
		return EBTNodeResult::Failed;
	}

	Blackboard->SetValueAsVector(GetSelectedBlackboardKey(), Destination.Location);
	return EBTNodeResult::Succeeded;
}

UBTTask_DepotRetreatPoint::UBTTask_DepotRetreatPoint()
{
	NodeName = TEXT("Pick a reachable retreat away from light");
	BlackboardKey.AddVectorFilter(this, GET_MEMBER_NAME_CHECKED(UBTTask_DepotRetreatPoint, BlackboardKey));
}

EBTNodeResult::Type UBTTask_DepotRetreatPoint::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	const auto* Controller = OwnerComp.GetAIOwner();
	const APawn* Guard = Controller ? Controller->GetPawn() : nullptr;
	const auto* Player = UGameplayStatics::GetPlayerPawn(OwnerComp.GetWorld(), 0);
	const auto* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(OwnerComp.GetWorld());
	auto* Blackboard = OwnerComp.GetBlackboardComponent();
	if (!Guard || !Player || !Nav || !Blackboard)
	{
		return EBTNodeResult::Failed;
	}

	const FVector Start = Guard->GetActorLocation();
	const FVector Threat = Player->GetActorLocation();
	const FVector Away = (Start - Threat).GetSafeNormal2D(SMALL_NUMBER, Guard->GetActorForwardVector());
	const double Distance = FVector::Dist2D(Start, Threat);
	for (const float Angle : {0.0f, 38.0f, -38.0f, 72.0f, -72.0f, 115.0f, -115.0f})
	{
		FNavLocation Destination;
		const FVector Candidate = Start + 560.0 * Away.RotateAngleAxis(Angle, FVector::UpVector);
		if (!Nav->ProjectPointToNavigation(Candidate, Destination, FVector(135, 135, 230))
			|| FVector::Dist2D(Destination.Location, Threat) < Distance + 90.0
			|| ADepotBeacon::FindProtecting(OwnerComp.GetWorld(), Destination.Location))
		{
			continue;
		}

		const auto* Path = Nav->FindPathToLocationSynchronously(OwnerComp.GetWorld(), Start, Destination.Location);
		if (Path && Path->IsValid() && !Path->IsPartial() && Path->GetPathLength() < 1000.0)
		{
			Blackboard->SetValueAsVector(GetSelectedBlackboardKey(), Destination.Location);
			return EBTNodeResult::Succeeded;
		}
	}

	// At a dead end, hold position and stay on the retreat branch.
	Blackboard->SetValueAsVector(GetSelectedBlackboardKey(), Start);
	return EBTNodeResult::Succeeded;
}
