#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/EngineTypes.h"
#include "CampusVisionDetectorComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCampusTargetSpottedSignature, AActor*, TargetActor);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCampusTargetLostSignature, AActor*, TargetActor);

UCLASS(ClassGroup = (CampusHorror), meta = (BlueprintSpawnableComponent))
class GAMEPROJECT_API UCampusVisionDetectorComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCampusVisionDetectorComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Vision")
	float DetectionDistance;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Vision", meta = (ClampMin = "1.0", ClampMax = "179.0"))
	float HorizontalAngleDegrees;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Vision")
	float EyeHeightOffset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Vision")
	float DetectionInterval;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Vision")
	bool bRequireLineOfSight;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Vision")
	TEnumAsByte<ECollisionChannel> TraceChannel;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Vision")
	bool bAutoStart;

	UPROPERTY(BlueprintAssignable, Category = "Campus Horror|Vision")
	FCampusTargetSpottedSignature OnTargetSpotted;

	UPROPERTY(BlueprintAssignable, Category = "Campus Horror|Vision")
	FCampusTargetLostSignature OnTargetLost;

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Vision")
	void StartDetection();

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Vision")
	void StopDetection();

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Vision")
	bool IsTargetVisible(AActor* TargetActor) const;

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Vision")
	AActor* GetVisibleTarget() const { return VisibleTarget; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void EvaluatePlayerPawn();
	FVector GetEyeLocation() const;

	FTimerHandle DetectionTimerHandle;

	UPROPERTY()
	TObjectPtr<AActor> VisibleTarget;
};
