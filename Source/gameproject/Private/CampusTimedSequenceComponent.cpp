#include "CampusTimedSequenceComponent.h"

#include "TimerManager.h"

UCampusTimedSequenceComponent::UCampusTimedSequenceComponent()
	: RequiredStepCount(8)
	, TimeLimitSeconds(20.0f)
	, bResetProgressOnWrongStep(true)
	, bIsRunning(false)
	, CurrentStepIndex(0)
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UCampusTimedSequenceComponent::StartSequence()
{
	ResetSequence();
	bIsRunning = true;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(SequenceTimerHandle, this, &UCampusTimedSequenceComponent::FailSequence, TimeLimitSeconds, false);
	}

	OnSequenceStarted.Broadcast();
	OnSequenceProgress.Broadcast(CurrentStepIndex, RequiredStepCount);
}

void UCampusTimedSequenceComponent::CancelSequence()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SequenceTimerHandle);
	}

	bIsRunning = false;
}

void UCampusTimedSequenceComponent::ResetSequence()
{
	CancelSequence();
	CurrentStepIndex = 0;
}

bool UCampusTimedSequenceComponent::SubmitStep(int32 StepIndex)
{
	if (!bIsRunning)
	{
		return false;
	}

	if (StepIndex != CurrentStepIndex)
	{
		if (bResetProgressOnWrongStep)
		{
			CurrentStepIndex = 0;
			OnSequenceProgress.Broadcast(CurrentStepIndex, RequiredStepCount);
		}
		return false;
	}

	++CurrentStepIndex;
	OnSequenceProgress.Broadcast(CurrentStepIndex, RequiredStepCount);

	if (CurrentStepIndex >= RequiredStepCount)
	{
		CompleteSequence();
	}

	return true;
}

bool UCampusTimedSequenceComponent::SubmitNextStep()
{
	return SubmitStep(CurrentStepIndex);
}

float UCampusTimedSequenceComponent::GetRemainingTime() const
{
	const UWorld* World = GetWorld();
	if (!World || !bIsRunning)
	{
		return 0.0f;
	}

	return World->GetTimerManager().GetTimerRemaining(SequenceTimerHandle);
}

void UCampusTimedSequenceComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	CancelSequence();
	Super::EndPlay(EndPlayReason);
}

void UCampusTimedSequenceComponent::CompleteSequence()
{
	CancelSequence();
	OnSequenceCompleted.Broadcast();
}

void UCampusTimedSequenceComponent::FailSequence()
{
	if (!bIsRunning)
	{
		return;
	}

	bIsRunning = false;
	CurrentStepIndex = 0;
	OnSequenceFailed.Broadcast();
}
