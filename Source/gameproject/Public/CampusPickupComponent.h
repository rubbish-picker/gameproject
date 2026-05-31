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

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Pickup")
	bool bAnimatePickupToPicker;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Pickup", meta = (ClampMin = "0.05"))
	float PickupFlyDuration;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Pickup")
	float PickupFlyArcHeight;

	UPROPERTY(BlueprintAssignable, Category = "Campus Horror|Pickup")
	FCampusPickupSignature OnPickedUp;

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Pickup")
	bool Pickup(AActor* Picker);

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Pickup")
	void CancelPickup();

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Pickup")
	void BindInteractable(UCampusInteractableComponent* Interactable);

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	UFUNCTION()
	void HandleInteracted(AActor* InteractingActor, UCampusInteractableComponent* Interactable);

	void RefreshInteractionText();
	void CompletePickup();
	FVector ResolvePickupTargetVisualCenter(AActor* Picker) const;
	FVector ResolvePickupVisualCenter(AActor* PickupOwner) const;
	void MakeOwnerMovable() const;

	UPROPERTY()
	TObjectPtr<UCampusInteractableComponent> BoundInteractable;

	UPROPERTY()
	TObjectPtr<AActor> PendingPicker;

	FVector PickupStartLocation;
	FVector PickupStartVisualCenter;
	FVector PickupTargetVisualCenter;
	FVector PickupStartScale;
	float PickupElapsedSeconds;
	bool bPickupInProgress;
};
