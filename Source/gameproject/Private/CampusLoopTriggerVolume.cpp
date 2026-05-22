#include "CampusLoopTriggerVolume.h"

#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

ACampusLoopTriggerVolume::ACampusLoopTriggerVolume()
	: TriggerMode(ECampusLoopTriggerMode::AdvanceLoop)
	, SpecificLoopState(ECampusLoopState::Loop1_Normal)
	, bOnlyPlayerPawn(true)
	, bTriggerOnce(true)
	, bHasTriggered(false)
{
}

void ACampusLoopTriggerVolume::BeginPlay()
{
	Super::BeginPlay();
	OnActorBeginOverlap.AddDynamic(this, &ACampusLoopTriggerVolume::HandleBeginOverlap);
}

void ACampusLoopTriggerVolume::HandleBeginOverlap(AActor* OverlappedActor, AActor* OtherActor)
{
	if (bTriggerOnce && bHasTriggered)
	{
		return;
	}

	if (!OtherActor)
	{
		return;
	}

	if (bOnlyPlayerPawn && OtherActor != UGameplayStatics::GetPlayerPawn(this, 0))
	{
		return;
	}

	UGameInstance* GameInstance = GetGameInstance();
	UCampusLoopStateSubsystem* LoopSubsystem = GameInstance ? GameInstance->GetSubsystem<UCampusLoopStateSubsystem>() : nullptr;
	if (!LoopSubsystem)
	{
		return;
	}

	switch (TriggerMode)
	{
	case ECampusLoopTriggerMode::AdvanceLoop:
		LoopSubsystem->AdvanceLoop();
		break;
	case ECampusLoopTriggerMode::ResetToLoop1:
		LoopSubsystem->ResetToFirstLoop();
		break;
	case ECampusLoopTriggerMode::SetSpecificLoop:
		LoopSubsystem->SetLoopState(SpecificLoopState);
		break;
	default:
		break;
	}

	bHasTriggered = true;
	OnLoopTriggered.Broadcast(OtherActor, LoopSubsystem->GetLoopState());
}
