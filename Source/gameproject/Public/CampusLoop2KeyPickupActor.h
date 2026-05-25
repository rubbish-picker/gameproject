#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CampusLoop2KeyPickupActor.generated.h"

class UCampusInteractableComponent;
class UCampusPickupComponent;
class UStaticMeshComponent;

UCLASS()
class GAMEPROJECT_API ACampusLoop2KeyPickupActor : public AActor
{
	GENERATED_BODY()

public:
	ACampusLoop2KeyPickupActor();
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Campus Horror|Pickup")
	TObjectPtr<UStaticMeshComponent> KeyMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Campus Horror|Pickup")
	TObjectPtr<UCampusInteractableComponent> Interactable;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Campus Horror|Pickup")
	TObjectPtr<UCampusPickupComponent> PickupComponent;
};
