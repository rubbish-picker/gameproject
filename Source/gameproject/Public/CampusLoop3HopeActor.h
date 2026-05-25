#pragma once

#include "CoreMinimal.h"
#include "CampusLoopStateSubsystem.h"
#include "GameFramework/Actor.h"
#include "CampusLoop3HopeActor.generated.h"

class UCampusInteractableComponent;
class UStaticMeshComponent;

UCLASS()
class GAMEPROJECT_API ACampusLoop3HopeActor : public AActor
{
	GENERATED_BODY()

public:
	ACampusLoop3HopeActor();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Campus Horror|Ending")
	TObjectPtr<UStaticMeshComponent> HopeMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Campus Horror|Ending")
	TObjectPtr<UCampusInteractableComponent> Interactable;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Ending")
	FText EndingNarration;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Ending")
	float ReturnDelaySeconds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Ending")
	FName ReturnLevelName;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleInteracted(AActor* InteractingActor, UCampusInteractableComponent* InteractedComponent);

	UFUNCTION()
	void HandleLoopStateChanged(ECampusLoopState OldState, ECampusLoopState NewState);

	void RefreshLoopVisibility();
	void FinishEnding();

	FTimerHandle ReturnTimerHandle;
};
