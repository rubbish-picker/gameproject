#include "CampusDoorComponent.h"

#include "CampusInteractableComponent.h"
#include "CampusInventoryComponent.h"

UCampusDoorComponent::UCampusDoorComponent()
	: RequiredItemId(NAME_None)
	, bConsumeRequiredItem(false)
	, bAutoBindInteractable(true)
	, bDisableCollisionOnOpen(true)
	, bIsOpen(false)
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UCampusDoorComponent::BeginPlay()
{
	Super::BeginPlay();

	if (bAutoBindInteractable)
	{
		if (UCampusInteractableComponent* Interactable = GetOwner()->FindComponentByClass<UCampusInteractableComponent>())
		{
			Interactable->OnInteracted.AddDynamic(this, &UCampusDoorComponent::HandleInteracted);
		}
	}
}

bool UCampusDoorComponent::TryOpen(AActor* InteractingActor)
{
	if (bIsOpen)
	{
		return true;
	}

	if (!RequiredItemId.IsNone())
	{
		UCampusInventoryComponent* Inventory = InteractingActor ? InteractingActor->FindComponentByClass<UCampusInventoryComponent>() : nullptr;
		if (!Inventory || !Inventory->HasItem(RequiredItemId))
		{
			OnDoorLocked.Broadcast(InteractingActor);
			return false;
		}

		if (bConsumeRequiredItem)
		{
			Inventory->RemoveItem(RequiredItemId);
		}
	}

	SetOpen(true);
	OnDoorOpened.Broadcast(InteractingActor);
	return true;
}

void UCampusDoorComponent::SetOpen(bool bNewOpen)
{
	bIsOpen = bNewOpen;

	if (bDisableCollisionOnOpen)
	{
		if (AActor* Owner = GetOwner())
		{
			Owner->SetActorEnableCollision(!bIsOpen);
		}
	}
}

void UCampusDoorComponent::HandleInteracted(AActor* InteractingActor, UCampusInteractableComponent* Interactable)
{
	TryOpen(InteractingActor);
}
