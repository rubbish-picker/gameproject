#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CampusLoop2TeacherActor.generated.h"

class UCampusVisionDetectorComponent;
class USceneComponent;
class UStaticMeshComponent;

UCLASS()
class GAMEPROJECT_API ACampusLoop2TeacherActor : public AActor
{
	GENERATED_BODY()

public:
	ACampusLoop2TeacherActor();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Campus Horror|Teacher")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Campus Horror|Teacher")
	TObjectPtr<UStaticMeshComponent> TeacherMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Campus Horror|Teacher")
	TObjectPtr<UCampusVisionDetectorComponent> VisionDetector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Teacher")
	bool bResetPlayerOnSpotted;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Teacher")
	float ResetDelaySeconds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Teacher")
	FVector ResetLocation;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Teacher")
	FRotator ResetRotation;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleTargetSpotted(AActor* TargetActor);

	UFUNCTION()
	void HandleTargetLost(AActor* TargetActor);

	void ResetPlayerPawn();

	FTimerHandle ResetTimerHandle;

	UPROPERTY()
	bool bResetQueued;
};
