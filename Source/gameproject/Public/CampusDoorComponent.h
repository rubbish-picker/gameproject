#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CampusDoorComponent.generated.h"

class UCampusInteractableComponent;
class USoundBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCampusDoorActorSignature, AActor*, InteractingActor);

UCLASS(ClassGroup = (CampusHorror), meta = (BlueprintSpawnableComponent))
class GAMEPROJECT_API UCampusDoorComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCampusDoorComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Door")
	FText InteractionText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Door")
	FText LockedInteractionText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Door")
	FName RequiredItemId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Door")
	bool bConsumeRequiredItem;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Door")
	bool bAutoBindInteractable;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Door")
	bool bDisableCollisionOnOpen;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Door")
	bool bAnimateOwnerOnOpen;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Door")
	float OpenYawDegrees;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Door")
	bool bUseMeshBoundsAsOpenPivot;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Door")
	float BoundsOpenPivotSide;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Door")
	FVector OpenPivotLocalOffset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Door", meta = (ClampMin = "0.0"))
	float OpenTravelDelaySeconds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Door")
	FName TravelLevelName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Door")
	TObjectPtr<USoundBase> OpenSoundOverride;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Door", meta = (ClampMin = "0.0"))
	float OpenSoundVolume;

	UPROPERTY(BlueprintReadOnly, Category = "Campus Horror|Door")
	bool bIsOpen;

	UPROPERTY(BlueprintAssignable, Category = "Campus Horror|Door")
	FCampusDoorActorSignature OnDoorOpened;

	UPROPERTY(BlueprintAssignable, Category = "Campus Horror|Door")
	FCampusDoorActorSignature OnDoorLocked;

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Door")
	bool TryOpen(AActor* InteractingActor);

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Door")
	FText GetInteractionTextFor(AActor* InteractingActor) const;

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Door")
	void SetOpen(bool bNewOpen);

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Door")
	void BindInteractable(UCampusInteractableComponent* Interactable);

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	UFUNCTION()
	void HandleInteracted(AActor* InteractingActor, UCampusInteractableComponent* Interactable);

	void TravelToLevel();
	void PlayDoorOpenSound();
	bool HasRequiredItem(AActor* InteractingActor) const;
	void RefreshInteractionText(AActor* InteractingActor = nullptr) const;
	FVector ResolveOpenPivotLocalOffset() const;
	void MakeOwnerMovable() const;

	UPROPERTY()
	TObjectPtr<UCampusInteractableComponent> BoundInteractable;

	UPROPERTY()
	TObjectPtr<USoundBase> DoorOpenSound;

	FVector ClosedOwnerLocation;
	FRotator ClosedOwnerRotation;
	FVector CachedOpenPivotLocalOffset;
	float OpenElapsedSeconds;
	bool bOpeningOwner;
	bool bTravelQueued;
};
