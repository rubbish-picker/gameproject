#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CampusDoorComponent.generated.h"

class UCampusInteractableComponent;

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

	UPROPERTY(BlueprintReadOnly, Category = "Campus Horror|Door")
	bool bIsOpen;

	UPROPERTY(BlueprintAssignable, Category = "Campus Horror|Door")
	FCampusDoorActorSignature OnDoorOpened;

	UPROPERTY(BlueprintAssignable, Category = "Campus Horror|Door")
	FCampusDoorActorSignature OnDoorLocked;

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Door")
	bool TryOpen(AActor* InteractingActor);

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Door")
	void SetOpen(bool bNewOpen);

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleInteracted(AActor* InteractingActor, UCampusInteractableComponent* Interactable);

	void RefreshInteractionText() const;

	UPROPERTY()
	TObjectPtr<UCampusInteractableComponent> BoundInteractable;
};
