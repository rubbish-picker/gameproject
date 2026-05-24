#include "CampusPickupComponent.h"

#include "CampusInteractableComponent.h"
#include "CampusInventoryComponent.h"

UCampusPickupComponent::UCampusPickupComponent()
	: InteractionText(NSLOCTEXT("CampusHorror", "PickupInteractionText", "拾取"))
	, ItemId(NAME_None)
	, Count(1)
	, bDestroyOwnerAfterPickup(true)
	, bAutoBindInteractable(true)
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UCampusPickupComponent::BeginPlay()
{
	Super::BeginPlay();

	if (bAutoBindInteractable)
	{
		BoundInteractable = GetOwner()->FindComponentByClass<UCampusInteractableComponent>();
		if (BoundInteractable)
		{
			BoundInteractable->OnInteracted.AddDynamic(this, &UCampusPickupComponent::HandleInteracted);
			RefreshInteractionText();
		}
	}
}

bool UCampusPickupComponent::Pickup(AActor* Picker)
{
	if (!Picker || ItemId.IsNone() || Count <= 0)
	{
		return false;
	}

	UCampusInventoryComponent* Inventory = Picker->FindComponentByClass<UCampusInventoryComponent>();
	if (!Inventory)
	{
		return false;
	}

	Inventory->AddItem(ItemId, Count);
	OnPickedUp.Broadcast(Picker, ItemId);

	if (BoundInteractable)
	{
		BoundInteractable->bCanInteract = false;
		BoundInteractable->InteractionText = FText::GetEmpty();
	}

	if (bDestroyOwnerAfterPickup)
	{
		if (AActor* Owner = GetOwner())
		{
			Owner->Destroy();
		}
	}

	return true;
}

void UCampusPickupComponent::HandleInteracted(AActor* InteractingActor, UCampusInteractableComponent* Interactable)
{
	Pickup(InteractingActor);
}

void UCampusPickupComponent::RefreshInteractionText()
{
	if (BoundInteractable)
	{
		BoundInteractable->InteractionText = InteractionText;
		BoundInteractable->bCanInteract = true;
	}
}
