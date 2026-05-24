#include "CampusDoorComponent.h"

#include "CampusInteractableComponent.h"
#include "CampusInventoryComponent.h"

UCampusDoorComponent::UCampusDoorComponent()
	: InteractionText(NSLOCTEXT("CampusHorror", "DoorInteractionText", "开门"))
	, LockedInteractionText(NSLOCTEXT("CampusHorror", "DoorLockedInteractionText", "需要钥匙"))
	, RequiredItemId(NAME_None)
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
		BoundInteractable = GetOwner()->FindComponentByClass<UCampusInteractableComponent>();
		if (BoundInteractable)
		{
			BoundInteractable->OnInteracted.AddDynamic(this, &UCampusDoorComponent::HandleInteracted);
			RefreshInteractionText();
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
			RefreshInteractionText();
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

	if (BoundInteractable)
	{
		BoundInteractable->bCanInteract = !bIsOpen;
		BoundInteractable->InteractionText = bIsOpen ? FText::GetEmpty() : InteractionText;
	}
}

void UCampusDoorComponent::HandleInteracted(AActor* InteractingActor, UCampusInteractableComponent* Interactable)
{
	TryOpen(InteractingActor);
}

void UCampusDoorComponent::RefreshInteractionText() const
{
	if (!BoundInteractable)
	{
		return;
	}

	BoundInteractable->bCanInteract = !bIsOpen;
	BoundInteractable->InteractionText = bIsOpen ? FText::GetEmpty() : (RequiredItemId.IsNone() ? InteractionText : LockedInteractionText);
}
