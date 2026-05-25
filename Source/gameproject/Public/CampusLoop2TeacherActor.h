#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CampusLoop2TeacherActor.generated.h"

class UCampusVisionDetectorComponent;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;
class USpotLightComponent;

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

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Campus Horror|Teacher")
	TObjectPtr<USpotLightComponent> VisionBeam;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Teacher")
	bool bResetPlayerOnSpotted;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Teacher")
	float ResetDelaySeconds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Teacher")
	FVector ResetLocation;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Teacher")
	FRotator ResetRotation;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Teacher")
	float SweepYawDegrees;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Teacher")
	float SweepSpeedDegreesPerSecond;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Teacher")
	float InitialGraceSeconds;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

private:
	UFUNCTION()
	void HandleTargetSpotted(AActor* TargetActor);

	UFUNCTION()
	void HandleTargetLost(AActor* TargetActor);

	void ResetPlayerPawn();
	void UpdateSweep(float DeltaTime);
	void ConfigureVisionCone();
	bool IsLoop2Active() const;

	FTimerHandle ResetTimerHandle;
	FRotator BaseRotation;
	float CurrentSweepYaw;
	float SweepDirection;
	float SpawnedWorldTime;

	UPROPERTY()
	bool bResetQueued;
};
