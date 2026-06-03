#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CampusLoopStateSubsystem.h"
#include "CampusInteractableComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCampusInteractedSignature, AActor*, InteractingActor, UCampusInteractableComponent*, Interactable);

UCLASS(ClassGroup = (CampusHorror), meta = (BlueprintSpawnableComponent))
class GAMEPROJECT_API UCampusInteractableComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCampusInteractableComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Interaction")
	FText InteractionText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Interaction")
	bool bCanInteract;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Interaction")
	bool bRequiresHold;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Interaction", meta = (ClampMin = "0.1", EditCondition = "bRequiresHold"))
	float HoldDurationSeconds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Interaction")
	bool bRequireDirectTrace;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Interaction", meta = (ClampMin = "0.0"))
	float NearbyInteractionRadiusOverride;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Interaction")
	int32 NearbyInteractionPriority;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Interaction")
	bool bRestrictToLoopState;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Interaction", meta = (EditCondition = "bRestrictToLoopState"))
	ECampusLoopState RequiredLoopState;

	UPROPERTY(BlueprintAssignable, Category = "Campus Horror|Interaction")
	FCampusInteractedSignature OnInteracted;

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Interaction")
	bool CanInteract(AActor* InteractingActor) const;

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Interaction")
	bool Interact(AActor* InteractingActor);
};
