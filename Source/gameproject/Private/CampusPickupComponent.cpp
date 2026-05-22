#include "CampusPickupComponent.h"

#include "CampusInteractableComponent.h"
#include "CampusInventoryComponent.h"

UCampusPickupComponent::UCampusPickupComponent()
	: ItemId(NAME_None)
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
		if (UCampusInteractableComponent* Interactable = GetOwner()->FindComponentByClass<UCampusInteractableComponent>())
		{
			Interactable->OnInteracted.AddDynamic(this, &UCampusPickupComponent::HandleInteracted);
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
