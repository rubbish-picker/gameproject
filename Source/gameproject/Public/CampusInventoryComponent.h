#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CampusInventoryComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCampusInventoryItemChangedSignature, FName, ItemId, int32, NewCount);

UCLASS(ClassGroup = (CampusHorror), meta = (BlueprintSpawnableComponent))
class GAMEPROJECT_API UCampusInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCampusInventoryComponent();

	UPROPERTY(BlueprintAssignable, Category = "Campus Horror|Inventory")
	FCampusInventoryItemChangedSignature OnItemCountChanged;

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Inventory")
	void AddItem(FName ItemId, int32 Count = 1);

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Inventory")
	bool RemoveItem(FName ItemId, int32 Count = 1);

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Inventory")
	bool HasItem(FName ItemId, int32 Count = 1) const;

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Inventory")
	int32 GetItemCount(FName ItemId) const;

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Inventory")
	void ClearInventory();

private:
	UPROPERTY()
	TMap<FName, int32> ItemCounts;
};
