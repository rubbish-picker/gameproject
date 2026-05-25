#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CampusLoop2DoorActor.generated.h"

class UCampusDoorComponent;
class UCampusInteractableComponent;
class UStaticMeshComponent;

UCLASS()
class GAMEPROJECT_API ACampusLoop2DoorActor : public AActor
{
	GENERATED_BODY()

public:
	ACampusLoop2DoorActor();
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Campus Horror|Door")
	TObjectPtr<UStaticMeshComponent> DoorMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Campus Horror|Door")
	TObjectPtr<UCampusInteractableComponent> Interactable;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Campus Horror|Door")
	TObjectPtr<UCampusDoorComponent> DoorComponent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Door")
	FName HallwayLevelName;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleDoorOpened(AActor* InteractingActor);
};
