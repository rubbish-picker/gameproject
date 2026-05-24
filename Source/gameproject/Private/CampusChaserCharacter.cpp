#include "CampusChaserCharacter.h"

#include "AIController.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Navigation/PathFollowingComponent.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

ACampusChaserCharacter::ACampusChaserCharacter()
	: ChaseSpeed(560.0f)
	, RepathInterval(0.2f)
	, AcceptanceRadius(60.0f)
	, bAutoStartChase(true)
	, bOnlyCatchPlayerPawn(true)
{
	PrimaryActorTick.bCanEverTick = false;
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	AIControllerClass = AAIController::StaticClass();

	GetCharacterMovement()->MaxWalkSpeed = ChaseSpeed;
	GetCapsuleComponent()->OnComponentBeginOverlap.AddDynamic(this, &ACampusChaserCharacter::HandleCapsuleBeginOverlap);
}

void ACampusChaserCharacter::BeginPlay()
{
	Super::BeginPlay();

	GetCharacterMovement()->MaxWalkSpeed = ChaseSpeed;
	if (bAutoStartChase)
	{
		StartChasingPlayer();
	}
}

void ACampusChaserCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopChase();
	Super::EndPlay(EndPlayReason);
}

void ACampusChaserCharacter::StartChase(AActor* NewTarget)
{
	ChaseTarget = NewTarget;
	if (!ChaseTarget)
	{
		StopChase();
		return;
	}

	UpdateChasePath();
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(RepathTimerHandle, this, &ACampusChaserCharacter::UpdateChasePath, RepathInterval, true);
	}
}

void ACampusChaserCharacter::StartChasingPlayer()
{
	StartChase(UGameplayStatics::GetPlayerPawn(this, 0));
}

void ACampusChaserCharacter::StopChase()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RepathTimerHandle);
	}

	if (AAIController* AIController = Cast<AAIController>(GetController()))
	{
		AIController->StopMovement();
	}

	ChaseTarget = nullptr;
}

void ACampusChaserCharacter::HandleCapsuleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!OtherActor || OtherActor == this)
	{
		return;
	}

	if (bOnlyCatchPlayerPawn && OtherActor != UGameplayStatics::GetPlayerPawn(this, 0))
	{
		return;
	}

	OnCaughtActor.Broadcast(OtherActor);
}

void ACampusChaserCharacter::UpdateChasePath()
{
	if (!ChaseTarget)
	{
		StopChase();
		return;
	}

	AAIController* AIController = Cast<AAIController>(GetController());
	if (!AIController)
	{
		const FVector ToTarget = ChaseTarget->GetActorLocation() - GetActorLocation();
		const FVector Direction = ToTarget.GetSafeNormal();
		if (!Direction.IsNearlyZero())
		{
			AddMovementInput(Direction, 1.0f);
			SetActorRotation(Direction.Rotation());
		}
		return;
	}

	const EPathFollowingRequestResult::Type MoveResult = AIController->MoveToActor(ChaseTarget, AcceptanceRadius, true, true, true);
	if (MoveResult != EPathFollowingRequestResult::RequestSuccessful)
	{
		const FVector ToTarget = ChaseTarget->GetActorLocation() - GetActorLocation();
		const FVector Direction = ToTarget.GetSafeNormal();
		if (!Direction.IsNearlyZero())
		{
			AddMovementInput(Direction, 1.0f);
			SetActorRotation(Direction.Rotation());
		}
	}
}
