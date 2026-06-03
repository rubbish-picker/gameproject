#include "CampusLoopStateSubsystem.h"

UCampusLoopStateSubsystem::UCampusLoopStateSubsystem()
	: CurrentLoopState(ECampusLoopState::Loop1_Normal)
	, bHasStartedGame(false)
{
}

int32 UCampusLoopStateSubsystem::GetLoopNumber() const
{
	switch (CurrentLoopState)
	{
	case ECampusLoopState::Loop1_Normal:
		return 1;
	case ECampusLoopState::Loop2_StealthChase:
		return 2;
	case ECampusLoopState::Loop3_DreamBreak:
		return 3;
	default:
		return 1;
	}
}

void UCampusLoopStateSubsystem::SetLoopState(ECampusLoopState NewState)
{
	if (CurrentLoopState == NewState)
	{
		return;
	}

	const ECampusLoopState OldState = CurrentLoopState;
	CurrentLoopState = NewState;
	OnLoopStateChanged.Broadcast(OldState, CurrentLoopState);
}

void UCampusLoopStateSubsystem::AdvanceLoop()
{
	switch (CurrentLoopState)
	{
	case ECampusLoopState::Loop1_Normal:
		SetLoopState(ECampusLoopState::Loop2_StealthChase);
		break;
	case ECampusLoopState::Loop2_StealthChase:
		SetLoopState(ECampusLoopState::Loop3_DreamBreak);
		break;
	case ECampusLoopState::Loop3_DreamBreak:
	default:
		SetLoopState(ECampusLoopState::Loop3_DreamBreak);
		break;
	}
}

void UCampusLoopStateSubsystem::ResetToFirstLoop()
{
	SetLoopState(ECampusLoopState::Loop1_Normal);
}

void UCampusLoopStateSubsystem::MarkGameStarted()
{
	bHasStartedGame = true;
}
