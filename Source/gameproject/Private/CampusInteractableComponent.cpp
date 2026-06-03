#include "CampusInteractableComponent.h"

#include "Engine/GameInstance.h"

UCampusInteractableComponent::UCampusInteractableComponent()
	: InteractionText(NSLOCTEXT("CampusHorror", "DefaultInteractionText", "Interact"))
	, bCanInteract(true)
	, bRequiresHold(false)
	, HoldDurationSeconds(2.0f)
	, bRequireDirectTrace(false)
	, NearbyInteractionRadiusOverride(0.0f)
	, NearbyInteractionPriority(0)
	, bRestrictToLoopState(false)
	, RequiredLoopState(ECampusLoopState::Loop1_Normal)
{
	PrimaryComponentTick.bCanEverTick = false;
}

bool UCampusInteractableComponent::CanInteract(AActor* InteractingActor) const
{
	if (!bCanInteract || !InteractingActor)
	{
		return false;
	}

	if (!bRestrictToLoopState)
	{
		return true;
	}

	const UWorld* World = GetWorld();
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	const UCampusLoopStateSubsystem* LoopSubsystem = GameInstance ? GameInstance->GetSubsystem<UCampusLoopStateSubsystem>() : nullptr;
	return LoopSubsystem && LoopSubsystem->IsInLoopState(RequiredLoopState);
}

bool UCampusInteractableComponent::Interact(AActor* InteractingActor)
{
	if (!CanInteract(InteractingActor))
	{
		return false;
	}

	OnInteracted.Broadcast(InteractingActor, this);
	return true;
}
