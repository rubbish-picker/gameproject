#include "CampusInventoryComponent.h"

UCampusInventoryComponent::UCampusInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UCampusInventoryComponent::AddItem(FName ItemId, int32 Count)
{
	if (ItemId.IsNone() || Count <= 0)
	{
		return;
	}

	const int32 NewCount = GetItemCount(ItemId) + Count;
	ItemCounts.Add(ItemId, NewCount);
	OnItemCountChanged.Broadcast(ItemId, NewCount);
}

bool UCampusInventoryComponent::RemoveItem(FName ItemId, int32 Count)
{
	if (ItemId.IsNone() || Count <= 0 || !HasItem(ItemId, Count))
	{
		return false;
	}

	const int32 NewCount = GetItemCount(ItemId) - Count;
	if (NewCount <= 0)
	{
		ItemCounts.Remove(ItemId);
	}
	else
	{
		ItemCounts.Add(ItemId, NewCount);
	}

	OnItemCountChanged.Broadcast(ItemId, NewCount);
	return true;
}

bool UCampusInventoryComponent::HasItem(FName ItemId, int32 Count) const
{
	return !ItemId.IsNone() && Count > 0 && GetItemCount(ItemId) >= Count;
}

int32 UCampusInventoryComponent::GetItemCount(FName ItemId) const
{
	const int32* FoundCount = ItemCounts.Find(ItemId);
	return FoundCount ? *FoundCount : 0;
}

void UCampusInventoryComponent::ClearInventory()
{
	const TArray<FName> ExistingItems = [&]()
	{
		TArray<FName> Keys;
		ItemCounts.GetKeys(Keys);
		return Keys;
	}();

	ItemCounts.Reset();
	for (const FName ItemId : ExistingItems)
	{
		OnItemCountChanged.Broadcast(ItemId, 0);
	}
}
