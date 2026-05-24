#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CampusPickupComponent.generated.h"

class UCampusInteractableComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCampusPickupSignature, AActor*, Picker, FName, ItemId);

UCLASS(ClassGroup = (CampusHorror), meta = (BlueprintSpawnableComponent))
class GAMEPROJECT_API UCampusPickupComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCampusPickupComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Pickup")
	FText InteractionText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Pickup")
	FName ItemId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Pickup", meta = (ClampMin = "1"))
	int32 Count;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Pickup")
	bool bDestroyOwnerAfterPickup;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Pickup")
	bool bAutoBindInteractable;

	UPROPERTY(BlueprintAssignable, Category = "Campus Horror|Pickup")
	FCampusPickupSignature OnPickedUp;

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Pickup")
	bool Pickup(AActor* Picker);

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleInteracted(AActor* InteractingActor, UCampusInteractableComponent* Interactable);

	void RefreshInteractionText();

	UPROPERTY()
	TObjectPtr<UCampusInteractableComponent> BoundInteractable;
};
