#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CampusLoop1ExamManager.generated.h"

class UCampusLoop1ExamWidget;
class UDirectionalLightComponent;
class UPointLightComponent;

UCLASS()
class GAMEPROJECT_API ACampusLoop1ExamManager : public AActor
{
	GENERATED_BODY()

public:
	ACampusLoop1ExamManager();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1")
	int32 StepCount;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1")
	float TimeLimitSeconds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1")
	float StartDelaySeconds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1")
	FVector Loop1StartLocation;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop2")
	bool bApplyLoop2Lighting;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop2")
	FLinearColor Loop2LightColor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop2")
	float Loop2LightIntensityMultiplier;

protected:
	virtual void BeginPlay() override;

private:
	void StartExam();

	UFUNCTION()
	void HandleExamCompleted();

	UFUNCTION()
	void HandleExamFailed();

	void ResetPlayerToStart();
	void ApplyLoop2State();

	UPROPERTY()
	TObjectPtr<UCampusLoop1ExamWidget> ActiveWidget;
};
