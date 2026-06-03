#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/EngineTypes.h"
#include "CampusInteractionTraceComponent.generated.h"

class UCampusInteractableComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FFocusedInteractableChangedSignature, UCampusInteractableComponent*, OldInteractable, UCampusInteractableComponent*, NewInteractable);

UCLASS(ClassGroup = (CampusHorror), meta = (BlueprintSpawnableComponent))
class GAMEPROJECT_API UCampusInteractionTraceComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCampusInteractionTraceComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Interaction")
	float TraceDistance;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Interaction")
	TEnumAsByte<ECollisionChannel> TraceChannel;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Interaction")
	bool bAllowNearbyFallback;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Interaction", meta = (ClampMin = "0.0"))
	float NearbyInteractionRadius;

	UPROPERTY(BlueprintAssignable, Category = "Campus Horror|Interaction")
	FFocusedInteractableChangedSignature OnFocusedInteractableChanged;

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Interaction")
	UCampusInteractableComponent* GetFocusedInteractable() const { return FocusedInteractable; }

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Interaction")
	bool IsDirectlyTracingFocusedInteractable() const { return bFocusedInteractableIsDirectTrace; }

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Interaction")
	FText GetFocusedInteractionText() const;

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Interaction")
	bool TryInteract();

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void UpdateFocusedInteractable();
	UCampusInteractableComponent* FindNearbyInteractable(AActor* Owner) const;
	void SetFocusedInteractable(UCampusInteractableComponent* NewInteractable);
	bool GetTraceView(FVector& OutLocation, FRotator& OutRotation) const;

	UPROPERTY()
	TObjectPtr<UCampusInteractableComponent> FocusedInteractable;

	bool bFocusedInteractableIsDirectTrace = false;
};
